# Direct commit regression test

This test runs real Text Services Framework edit sessions in a temporary window on Windows. It records the plugin's outgoing `UPDATE_TEXT` packets in memory instead of sending text to a Linux application. Input is synthetic; it does not use the clipboard or a microphone.

Run from the repository root in an x64 Visual Studio developer prompt with a recent Windows SDK:

```bat
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /Gy /DUNICODE /D_UNICODE /I. WSLDVCPlugin\tests\DirectCommit.cpp /Fo%TEMP%\DirectCommit.obj /Fe%TEMP%\DirectCommit.exe /link /OPT:REF windowsapp.lib ole32.lib user32.lib uuid.lib shlwapi.lib advapi32.lib shell32.lib gdi32.lib
%TEMP%\DirectCommit.exe
```

Expected: 19 passing checks, exit code zero. Cases include standalone punctuation, consecutive identical commits, multiline text, UTF-16 surrogate pairs across a chunk boundary, a 2,048-unit edit, focus loss and return, preedit cancellation, composition completion followed by polling, and an insertion query that must not mutate the store. A real target application is still needed to validate the remote end of the channel.

Background: [Windows IME integration](https://github.com/microsoft/wslg/issues/9), [baiiiii's MS-RDPETXT bridge](https://github.com/microsoft/wslg/issues/9#issuecomment-6055617339), and [the standalone punctuation report](https://github.com/baiiiii/wslg-build/issues/1).
