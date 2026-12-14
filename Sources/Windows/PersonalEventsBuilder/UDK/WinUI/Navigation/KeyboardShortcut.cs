using Windows.System;

namespace UDK.WinUI.Navigation {
    public readonly struct KeyboardShortcut {
        public VirtualKey Key { get; }
        public VirtualKeyModifiers Modifiers { get; }

        public KeyboardShortcut(VirtualKey key, VirtualKeyModifiers modifiers) {
            this.Key = key;
            this.Modifiers = modifiers;
        }

        internal static KeyboardShortcut st_FromKey(VirtualKey key) {
            var modifiers = VirtualKeyModifiers.None;
            if (KeyRepeatDispatcher.st_IsDown(VirtualKey.Control)) {
                modifiers |= VirtualKeyModifiers.Control;
            }
            if (KeyRepeatDispatcher.st_IsDown(VirtualKey.Shift)) {
                modifiers |= VirtualKeyModifiers.Shift;
            }
            if (KeyRepeatDispatcher.st_IsDown(VirtualKey.Menu)) {
                modifiers |= VirtualKeyModifiers.Menu;
            }
            if (KeyRepeatDispatcher.st_IsDown(VirtualKey.LeftWindows) || KeyRepeatDispatcher.st_IsDown(VirtualKey.RightWindows)) {
                modifiers |= VirtualKeyModifiers.Windows;
            }
            return new KeyboardShortcut(key, modifiers);
        }
    }
}