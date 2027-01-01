#include "WSLDVCPlugin/TextBridge.cpp"
#include <vector>

struct Recorder final : IWTSVirtualChannel {
    std::vector<std::wstring> commits;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override {return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
    ULONG STDMETHODCALLTYPE Release() override {return 1;}
    HRESULT STDMETHODCALLTYPE Close() override {return S_OK;}
    HRESULT STDMETHODCALLTYPE Write(ULONG len, BYTE* data, IUnknown*) override {
        if (len >= 38 && data[8] == 0 && data[9] == 2)
            commits.emplace_back(reinterpret_cast<wchar_t*>(data+38),(len-38)/2);
        return S_OK;
    }
};
struct Insert final : ITfEditSession {
    std::wstring value;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override {return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
    ULONG STDMETHODCALLTYPE Release() override {return 1;}
    HRESULT STDMETHODCALLTYPE DoEditSession(TfEditCookie ec) override {
        winrt::com_ptr<ITfInsertAtSelection> insert;
        winrt::check_hresult(g_context->QueryInterface(IID_PPV_ARGS(insert.put())));
        winrt::com_ptr<ITfRange> range;
        HRESULT hr=insert->InsertTextAtSelection(ec,0,value.data(),(LONG)value.size(),range.put());
        if (FAILED(hr) || !range) return hr;
        range->Collapse(ec,TF_ANCHOR_END);
        TF_SELECTION selection={range.get(),{TF_AE_END,FALSE}};
        return g_context->SetSelection(ec,1,&selection);
    }
};
int main() {
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    g_railHwnd=CreateWindowW(L"STATIC",L"TSF test",WS_POPUP,
        0,0,1,1,nullptr,nullptr,nullptr,nullptr);
    SetFocus(g_railHwnd);
    if (!RailWindowFocused()) return 3;
    static Recorder rec;
    g_spC2SChannel.copy_from(&rec);
    ITfThreadMgr *tm=nullptr;
    winrt::check_hresult(CoCreateInstance(CLSID_TF_ThreadMgr,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&tm)));
    winrt::check_hresult(tm->Activate(&g_clientId));
    ITfDocumentMgr *doc=nullptr;
    winrt::check_hresult(tm->CreateDocumentMgr(&doc));
    TfEditCookie cookie;
    g_owner=new BridgeContextOwner();
    winrt::check_hresult(doc->CreateContext(g_clientId,0,static_cast<ITfContextOwner*>(g_owner),&g_context,&cookie));
    winrt::check_hresult(doc->Push(g_context));
    winrt::com_ptr<ITfSource> source;
    winrt::check_hresult(g_context->QueryInterface(IID_PPV_ARGS(source.put())));
    DWORD advice;
    winrt::check_hresult(source->AdviseSink(IID_ITfTextEditSink,static_cast<ITfTextEditSink*>(new BridgeTsfSink()),&advice));
    winrt::check_hresult(tm->SetFocus(doc));
    std::vector<std::wstring> samples={L"，",L"。",L"（）",L"……",L"语音输入 OpenLess 123",L"hello",L"hello",L"一行\r\n第二行",std::wstring(63,L'x')+L"😀",std::wstring(2048,L'a')};
    int errors=0;
    for(auto &sample:samples) {
        Insert op;
        op.value=sample;
        HRESULT result=E_FAIL;
        rec.commits.clear();
        HRESULT hr=g_context->RequestEditSession(g_clientId,&op,TF_ES_SYNC|TF_ES_READWRITE,&result);
        bool ok=SUCCEEDED(hr)&&SUCCEEDED(result)&&rec.commits.size()==1&&rec.commits[0]==sample;
        printf("units=%zu hr=%lx result=%lx commits=%zu actual=%zu %s\n",sample.size(),hr,result,rec.commits.size(),rec.commits.empty()?0:rec.commits[0].size(),ok?"pass":"FAIL");
        errors+=!ok;
    }
    auto check = [&](bool pass, const char* name) {
        printf("%s %s\n",name,pass?"pass":"FAIL");
        errors += !pass;
    };
    rec.commits.clear();
    HWND other=CreateWindowW(L"STATIC",L"Other",WS_POPUP,0,0,1,1,nullptr,nullptr,nullptr,nullptr);
    SetActiveWindow(other);
    SetFocus(other);
    check(!RailWindowFocused(),"different focused window");
    Insert unfocused;
    unfocused.value=L"wrong focus";
    HRESULT result=E_FAIL;
    HRESULT hr=g_context->RequestEditSession(g_clientId,&unfocused,TF_ES_SYNC|TF_ES_READWRITE,&result);
    check(SUCCEEDED(hr)&&SUCCEEDED(result)&&rec.commits.empty(),"unfocused edit");
    SetFocus(g_railHwnd);
    rec.commits.clear();
    for (int length : {209,304,2048}) {
        Insert op;
        op.value=L"Readme 语音输入 A 1\r\n第二段 B 2 ";
        op.value.resize(length-5,L'中');
        op.value+=L"顺序错乱。";
        SetActiveWindow(other);
        SetFocus(other);
        SetActiveWindow(g_railHwnd);
        SetFocus(g_railHwnd);
        hr=g_context->RequestEditSession(g_clientId,&op,TF_ES_SYNC|TF_ES_READWRITE,&result);
        check(SUCCEEDED(hr)&&SUCCEEDED(result)&&rec.commits.size()==1&&rec.commits.front()==op.value,"focus round trip and multiline commit");
        rec.commits.clear();
    }
    CaptureCompositionState(true,L"ni",L"ni",nullptr,0,L"test");
    check(rec.commits.empty(),"preedit");
    CaptureCompositionState(false,L"",L"",nullptr,0,L"test");
    check(rec.commits.empty(),"cancel");
    CaptureCompositionState(true,L"ni",L"ni",nullptr,0,L"test");
    CaptureCompositionState(false,L"",L"你",L"你",1,L"test");
    PollCapture(false,L"",L"你");
    check(rec.commits.size()==1 && rec.commits.front()==L"你","composition plus poll");
    BridgeTextStore store;
    LONG start=0,end=0;
    hr=store.InsertTextAtSelection(TS_IAS_QUERYONLY,L"probe",5,&start,&end,nullptr);
    check(SUCCEEDED(hr)&&store.inserted.empty(),"query only");
    g_spC2SChannel=nullptr;
    return errors;
}
