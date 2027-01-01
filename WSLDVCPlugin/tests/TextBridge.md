# Experimental Windows text input bridge

The default plugin build excludes this code. For a local x64 test build use `/p:EnableWslgTextBridge=true` when building `WSLDVCPlugin.vcxproj` with a recent Windows SDK. The Windows side needs a matching Weston implementation of the two text channels, such as [baiiiii's feature/IME Weston](https://github.com/baiiiii/weston-mirror/tree/2b0487044c69260603cd0338c1d3dc0113ab0675). Stock Weston does not supply that counterpart.

This draft carries [baiiiii's Windows bridge](https://github.com/baiiiii/wslg/commit/f22007562f3b509b3913ad69ddf32c2205756645) as a separate commit. The direct-commit change handles standalone punctuation and text inserted outside composition. The experimental integration removes file logging of input. The [recording-channel test](README.md) exercises the sender without installing the plugin. It does not exercise the RDP transport or Wayland delivery.

Before enabling the feature in a distribution, review listener lifetime and teardown, focus and composition transitions, channel negotiation, interaction with third-party input methods, and behavior against a server without these channels. Validate a real destination with two applications and an explicit focus change during dictation. Keep the feature disabled while this work is in progress.
