using Windows.System;

namespace PersonalEventsBuilder.Pages {
    internal interface IPageKeyHandler {
        void OnPageKeyDown(VirtualKey key);
    }
}