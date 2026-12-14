using System;

using Windows.System;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Pages.WorkspacePageParts {
    internal sealed class WorkspaceNavigation : UDK.IDisposableBase {
        internal UDK.WinUI.Navigation.NavigationAnchorManager NavigationAnchorManager { get; }

        private bool attached;
        private bool frameUpdatePending;
        private readonly Control root;
        private readonly PointerEventHandler navigationPointerPressed;
        private readonly UDK.WinUI.Grid.Navigation.Navigator navigator;
        private UDK.WinUI.Navigation.IKeyboardNavigationArea? activeArea;
        private readonly UDK.WinUI.Grid.Controls.GridFocusFrame gridFocusFrame;
        private readonly UDK.WinUI.Navigation.KeyRepeatDispatcher keyRepeatDispatcher;
        private readonly UDK.WinUI.Navigation.IKeyboardNavigationArea commandArea;

        public WorkspaceNavigation(
            Control root,
            UDK.WinUI.Grid.GridComposition gridComposition,
            UDK.WinUI.Navigation.IKeyboardNavigationArea commandArea,
            UDK.WinUI.Grid.Controls.GridFocusFrame gridFocusFrame
        ) {
            this.NavigationAnchorManager = new UDK.WinUI.Navigation.NavigationAnchorManager();
            this.root = root;
            this.commandArea = commandArea;
            this.gridFocusFrame = gridFocusFrame;
            this.navigator = new UDK.WinUI.Grid.Navigation.Navigator(gridComposition);
            this.keyRepeatDispatcher = new UDK.WinUI.Navigation.KeyRepeatDispatcher(TimeSpan.FromMilliseconds(120), TimeSpan.FromMilliseconds(50));
            this.navigationPointerPressed = new PointerEventHandler(this.OnNavigationPointerPressed);
            this.root.Loaded += this.OnLoaded;
            this.root.Unloaded += this.OnUnloaded;
            if (this.root.IsLoaded) {
                this.Attach();
            }
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.root.Unloaded -= this.OnUnloaded;
            this.root.Loaded -= this.OnLoaded;
            this.Detach();
        }

        //
        // API
        //
        public void SwitchArea() {
            this.keyRepeatDispatcher.Stop();
            if (ReferenceEquals(this.GetFocusedArea(), this.navigator)) {
                this.commandArea.FocusArea();
            } else if (this.root.Focus(FocusState.Keyboard)) {
                this.navigator.FocusArea();
            }
        }

        //
        // Internal
        //
        internal bool TryExecuteAnchor(UDK.WinUI.Navigation.KeyboardShortcut keyboardShortcut, bool isRepeat) {
            return this.attached && this.NavigationAnchorManager.TryExecute(keyboardShortcut, isRepeat, this.GetFocusedArea());
        }

        internal void NavigateTo<TKey>(UDK.WinUI.Grid.Navigation.INavigationAnchorProvider<TKey> provider, TKey key) {
            if (provider.PrepareAnchor(key) is not { } target) {
                return;
            }
            this.keyRepeatDispatcher.Stop();
            if (this.root.Focus(FocusState.Keyboard)) {
                this.SetActiveArea(this.navigator);
                if (ReferenceEquals(this.navigator.Current, target)) {
                    target.FocusElement.StartBringIntoView();
                } else {
                    this.navigator.TryActivate(target);
                }
            }
        }

        private void OnLoaded(object sender, RoutedEventArgs args) {
            this.Attach();
        }

        private void OnUnloaded(object sender, RoutedEventArgs args) {
            this.Detach();
        }

        private void Attach() {
            if (this.attached) {
                return;
            }
            this.attached = true;
            this.root.GotFocus += this.OnWorkspaceGotFocus;
            this.root.LostFocus += this.OnWorkspaceLostFocus;
            this.root.CharacterReceived += this.OnWorkspaceCharacterReceived;
            this.keyRepeatDispatcher.Attach(this.root);
            this.root.PreviewKeyDown += this.OnWorkspaceKeyDown;
            this.root.AddHandler(UIElement.PointerPressedEvent, this.navigationPointerPressed, true);
        }

        private void Detach() {
            if (!this.attached) {
                return;
            }
            this.attached = false;
            this.root.RemoveHandler(UIElement.PointerPressedEvent, this.navigationPointerPressed);
            this.root.PreviewKeyDown -= this.OnWorkspaceKeyDown;
            this.keyRepeatDispatcher.Detach(this.root);
            this.root.CharacterReceived -= this.OnWorkspaceCharacterReceived;
            this.root.LostFocus -= this.OnWorkspaceLostFocus;
            this.root.GotFocus -= this.OnWorkspaceGotFocus;
            this.SetActiveArea(null);
            this.gridFocusFrame.Follow(null);
            this.navigator.TrackFocus(null);
        }

        private UDK.WinUI.Navigation.IKeyboardNavigationArea? GetFocusedArea() {
            var element = FocusManager.GetFocusedElement(this.root.XamlRoot) as DependencyObject;
            if (ReferenceEquals(element, this.root)) {
                return this.navigator;
            }
            while (element != null && element != this.root) {
                if (element is UDK.WinUI.Navigation.IKeyboardNavigationArea area) {
                    return area;
                }
                if (element is UDK.WinUI.Grid.Navigation.INavigationTarget) {
                    return this.navigator;
                }
                element = VisualTreeHelper.GetParent(element);
            }
            return null;
        }

        private void OnWorkspaceGotFocus(object sender, RoutedEventArgs args) {
            var area = this.GetFocusedArea();
            this.SetActiveArea(area);
            if (!ReferenceEquals(area, this.navigator)) {
                this.navigator.TrackFocus(null);
            }
            this.ScheduleFrameUpdate();
        }

        private void OnWorkspaceLostFocus(object sender, RoutedEventArgs args) {
            this.ScheduleFrameUpdate();
        }

        private void SetActiveArea(UDK.WinUI.Navigation.IKeyboardNavigationArea? area) {
            if (ReferenceEquals(this.activeArea, area)) {
                return;
            }
            if (this.activeArea != null) {
                this.activeArea.CurrentFocusElementChanged -= this.OnCurrentFocusElementChanged;
            }
            this.activeArea = area;
            if (area != null) {
                area.CurrentFocusElementChanged += this.OnCurrentFocusElementChanged;
            }
        }

        private void OnCurrentFocusElementChanged(object? sender, EventArgs args) {
            if (ReferenceEquals(this.activeArea, this.navigator)) {
                var element = this.navigator.CurrentFocusElement;
                this.gridFocusFrame.Follow(element);
                element?.StartBringIntoView();
            } else {
                this.ScheduleFrameUpdate();
            }
        }

        private void ScheduleFrameUpdate() {
            if (!this.frameUpdatePending) {
                this.frameUpdatePending = this.root.DispatcherQueue.TryEnqueue(this.UpdateFocusFrame);
            }
        }

        private void UpdateFocusFrame() {
            this.frameUpdatePending = false;
            if (!this.attached) {
                return;
            }
            if (this.activeArea != null) {
                this.SetActiveArea(this.GetFocusedArea());
            }
            this.gridFocusFrame.Follow(this.activeArea?.CurrentFocusElement);
        }

        private bool HasGridInput() {
            return ReferenceEquals(FocusManager.GetFocusedElement(this.root.XamlRoot), this.root);
        }

        private void OnWorkspaceCharacterReceived(UIElement sender, CharacterReceivedRoutedEventArgs args) {
            if (this.HasGridInput()) {
                if (UDK.WinUI.Navigation.KeyRepeatDispatcher.st_IsDown(VirtualKey.Control) &&
                    !UDK.WinUI.Navigation.KeyRepeatDispatcher.st_IsDown(VirtualKey.Menu)) {
                    return;
                }
                args.Handled = this.navigator.HandleCharacter(args.Character);
            }
        }

        private void OnWorkspaceKeyDown(object sender, KeyRoutedEventArgs args) {
            UDK.WinUI.Grid.Navigation.enums.NavigationDirection? direction = args.Key switch {
                VirtualKey.Up => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Up,
                VirtualKey.Down => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Down,
                VirtualKey.Left => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Left,
                VirtualKey.Right => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Right,
                _ => null,
            };
            var area = this.GetFocusedArea();
            if (area == null) {
                return;
            }

            bool controlPressed = UDK.WinUI.Navigation.KeyRepeatDispatcher.st_IsDown(VirtualKey.Control);
            bool altPressed = UDK.WinUI.Navigation.KeyRepeatDispatcher.st_IsDown(VirtualKey.Menu);
            if (controlPressed || altPressed) {
                return;
            }
            bool gridChildFocused = ReferenceEquals(area, this.navigator) && !this.HasGridInput();
            if (direction is { } moveDirection) {
                if (gridChildFocused && args.OriginalSource is not Views.EventFormParts.Controls.FormFieldEditor { IsQuickInput: true }) {
                    return;
                }
                args.Handled = true;
                if (args.KeyStatus.WasKeyDown || !area.Move(moveDirection)) {
                    return;
                }
                if (gridChildFocused && !this.root.Focus(FocusState.Keyboard)) {
                    return;
                }
                this.keyRepeatDispatcher.Start(args.Key, () => {
                    return ReferenceEquals(this.GetFocusedArea(), area) && area.Move(moveDirection);
                });
            } else if (ReferenceEquals(area, this.navigator) && !gridChildFocused) {
                args.Handled = this.navigator.HandleKey(args.Key);
            }
        }

        private void OnNavigationPointerPressed(object sender, PointerRoutedEventArgs args) {
            this.keyRepeatDispatcher.Stop();
            var source = args.OriginalSource as DependencyObject;
            while (source != null && source is not UDK.WinUI.Grid.Navigation.INavigationSurface) {
                if (source is Microsoft.UI.Xaml.Controls.Primitives.ButtonBase or TextBox) {
                    return;
                }
                source = VisualTreeHelper.GetParent(source);
            }
            if (source is not FrameworkElement surface || source is not UDK.WinUI.Grid.Navigation.INavigationSurface navigationSurface) {
                return;
            }
            var pointer = args.GetCurrentPoint(surface);
            if (!pointer.Properties.IsLeftButtonPressed) {
                return;
            }

            var targets = navigationSurface.EnumerateNavigationTargets();
            var target = st_FindTarget(args.OriginalSource as DependencyObject);
            if (target == null) {
                double bestDistance = double.PositiveInfinity;
                foreach (var candidate in targets) {
                    if (candidate is not FrameworkElement element) {
                        continue;
                    }
                    var bounds = element.TransformToVisual(surface).TransformBounds(new Rect(0, 0, element.ActualWidth, element.ActualHeight));
                    double dx = Math.Max(0, Math.Max(bounds.Left - pointer.Position.X, pointer.Position.X - bounds.Right));
                    double dy = Math.Max(0, Math.Max(bounds.Top - pointer.Position.Y, pointer.Position.Y - bounds.Bottom));
                    double distance = dx * dx + dy * dy;
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        target = candidate;
                    }
                }
            }
            if (target != null && this.navigator.TryActivate(target)) {
                if (!this.HasGridInput() && !this.root.Focus(FocusState.Programmatic)) {
                    this.navigator.TrackFocus(null);
                    return;
                }
                this.SetActiveArea(this.navigator);
                this.gridFocusFrame.Follow(this.navigator.CurrentFocusElement);
            }
        }

        private static UDK.WinUI.Grid.Navigation.INavigationTarget? st_FindTarget(DependencyObject? element) {
            while (element != null) {
                if (element is UDK.WinUI.Grid.Navigation.INavigationTarget navigationTarget) {
                    return navigationTarget;
                }
                element = VisualTreeHelper.GetParent(element);
            }
            return null;
        }
    }
}