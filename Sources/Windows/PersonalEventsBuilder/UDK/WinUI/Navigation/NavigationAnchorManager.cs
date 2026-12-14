using System;
using System.Collections.Generic;

namespace UDK.WinUI.Navigation {
    public sealed class NavigationAnchorManager {
        private readonly Dictionary<(KeyboardShortcut, IKeyboardNavigationArea?), Action> anchors;

        public NavigationAnchorManager() {
            this.anchors = new Dictionary<(KeyboardShortcut, IKeyboardNavigationArea?), Action>();
        }

        public void Register(KeyboardShortcut keyboardShortcut, Action navigate, IKeyboardNavigationArea? area = null) {
            this.anchors.Add((keyboardShortcut, area), navigate);
        }

        public bool TryExecute(KeyboardShortcut keyboardShortcut, bool isRepeat, IKeyboardNavigationArea? activeArea = null) {
            // Привязка области имеет приоритет перед общей привязкой владельца.
            if (!this.anchors.TryGetValue((keyboardShortcut, activeArea), out var navigate) &&
                (activeArea == null || !this.anchors.TryGetValue((keyboardShortcut, null), out navigate))) {
                return false;
            }
            if (!isRepeat) {
                navigate();
            }
            return true;
        }
    }
}