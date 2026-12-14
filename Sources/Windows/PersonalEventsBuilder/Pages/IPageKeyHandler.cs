using Windows.System;

namespace PersonalEventsBuilder.Pages {
    internal interface IPageKeyHandler {
        bool TryExecuteAnchor(UDK.WinUI.Navigation.KeyboardShortcut keyboardShortcut, bool isRepeat);
        void OnPageKeyDown(VirtualKey key);
    }
}