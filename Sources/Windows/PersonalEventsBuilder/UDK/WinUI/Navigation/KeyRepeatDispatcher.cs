using System;

using Windows.System;
using Windows.UI.Core;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Input;

namespace UDK.WinUI.Navigation {
    internal sealed class KeyRepeatDispatcher {
        private VirtualKey repeatKey;
        private Func<bool>? move;
        private readonly TimeSpan repeatDelay;
        private readonly TimeSpan repeatInterval;
        private readonly DispatcherTimer repeatTimer = new DispatcherTimer();
        private InputActivationListener? inputActivationListener;

        internal KeyRepeatDispatcher(TimeSpan repeatDelay, TimeSpan repeatInterval) {
            this.repeatDelay = repeatDelay;
            this.repeatInterval = repeatInterval;
            this.repeatTimer.Tick += this.OnRepeatTick;
        }

        internal void Attach(FrameworkElement owner) {
            owner.PreviewKeyDown += this.OnKeyDown;
            owner.PreviewKeyUp += this.OnKeyUp;
            this.inputActivationListener = InputActivationListener.GetForWindowId(owner.XamlRoot.ContentIslandEnvironment.AppWindowId);
            this.inputActivationListener.InputActivationChanged += this.OnInputActivationChanged;
        }

        internal void Detach(FrameworkElement owner) {
            this.Stop();
            if (this.inputActivationListener != null) {
                this.inputActivationListener.InputActivationChanged -= this.OnInputActivationChanged;
                this.inputActivationListener = null;
            }
            owner.PreviewKeyUp -= this.OnKeyUp;
            owner.PreviewKeyDown -= this.OnKeyDown;
        }

        internal void Start(VirtualKey key, Func<bool> move) {
            this.repeatKey = key;
            this.move = move;
            this.repeatTimer.Interval = this.repeatDelay;
            this.repeatTimer.Start();
        }

        internal void Stop() {
            this.repeatTimer.Stop();
            this.repeatKey = VirtualKey.None;
            this.move = null;
        }

        internal static bool st_IsDown(VirtualKey key) {
            return InputKeyboardSource.GetKeyStateForCurrentThread(key).HasFlag(CoreVirtualKeyStates.Down);
        }

        private void OnRepeatTick(object? sender, object args) {
            if (this.move is not { } dispatch || !st_IsDown(this.repeatKey)) {
                this.Stop();
                return;
            }
            this.repeatTimer.Interval = this.repeatInterval;
            if (!dispatch()) {
                this.Stop();
            }
        }

        private void OnKeyDown(object sender, KeyRoutedEventArgs args) {
            if (!args.KeyStatus.WasKeyDown && this.repeatKey != VirtualKey.None) {
                this.Stop();
            }
        }

        private void OnKeyUp(object sender, KeyRoutedEventArgs args) {
            if (args.Key == this.repeatKey) {
                this.Stop();
            }
        }

        private void OnInputActivationChanged(InputActivationListener sender, InputActivationListenerActivationChangedEventArgs args) {
            if (sender.State == InputActivationState.Deactivated) {
                this.Stop();
            }
        }
    }
}