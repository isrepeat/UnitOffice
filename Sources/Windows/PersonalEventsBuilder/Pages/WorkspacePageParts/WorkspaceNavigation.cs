using System;

using Windows.System;
using Windows.UI.Core;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Input;

namespace PersonalEventsBuilder.Pages.WorkspacePageParts {
    internal sealed class WorkspaceNavigation : UDK.IDisposableBase {
        private bool attached;
        private bool frameUpdatePending;
        private readonly FrameworkElement root;
        private readonly PointerEventHandler navigationPointerPressed;
        private UDK.WinUI.Navigation.IKeyboardNavigationArea? activeArea;
        private readonly UDK.WinUI.Grid.Navigation.Navigator navigator;
        private readonly UDK.WinUI.Grid.Controls.GridFocusFrame gridFocusFrame;
        private readonly UDK.WinUI.Navigation.IKeyboardNavigationArea commandArea;

        public WorkspaceNavigation(
            FrameworkElement root,
            UDK.WinUI.Grid.GridComposition gridComposition,
            UDK.WinUI.Navigation.IKeyboardNavigationArea commandArea,
            UDK.WinUI.Grid.Controls.GridFocusFrame gridFocusFrame
        ) {
            this.root = root;
            this.commandArea = commandArea;
            this.gridFocusFrame = gridFocusFrame;
            this.navigator = new UDK.WinUI.Grid.Navigation.Navigator(gridComposition);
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
            UDK.WinUI.Navigation.IKeyboardNavigationArea destination = ReferenceEquals(this.GetFocusedArea(), this.navigator) ? this.commandArea : this.navigator;
            destination.FocusArea();
        }

        //
        // Internal
        //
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
            this.root.LostFocus -= this.OnWorkspaceLostFocus;
            this.root.GotFocus -= this.OnWorkspaceGotFocus;
            this.SetActiveArea(null);
            this.gridFocusFrame.Follow(null);
            this.navigator.TrackFocus(null);
        }

        private UDK.WinUI.Navigation.IKeyboardNavigationArea? GetFocusedArea() {
            var element = FocusManager.GetFocusedElement(this.root.XamlRoot) as DependencyObject;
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
            var focused = FocusManager.GetFocusedElement(this.root.XamlRoot) as FrameworkElement;
            var target = st_FindTarget(focused);
            this.SetActiveArea(this.GetFocusedArea());
            this.navigator.TrackFocus(target);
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
            this.ScheduleFrameUpdate();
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

        private void OnWorkspaceKeyDown(object sender, KeyRoutedEventArgs args) {
            UDK.WinUI.Grid.Navigation.enums.NavigationDirection? direction = args.Key switch {
                VirtualKey.Up => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Up,
                VirtualKey.Down => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Down,
                VirtualKey.Left => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Left,
                VirtualKey.Right => UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Right,
                _ => null,
            };
            if (direction == null || this.GetFocusedArea() is not UDK.WinUI.Navigation.IKeyboardNavigationArea area) {
                return;
            }

            var focusedElement = FocusManager.GetFocusedElement(this.root.XamlRoot);
            var formFieldEditor = focusedElement as Views.EventFormParts.Controls.FormFieldEditor;
            if (formFieldEditor != null && formFieldEditor.IsEditing) {
                return;
            }

            bool controlPressed = InputKeyboardSource.GetKeyStateForCurrentThread(VirtualKey.Control).HasFlag(CoreVirtualKeyStates.Down);
            bool altPressed = InputKeyboardSource.GetKeyStateForCurrentThread(VirtualKey.Menu).HasFlag(CoreVirtualKeyStates.Down);
            if (controlPressed || altPressed) {
                return;
            }
            area.Move(direction.Value);
            args.Handled = true;
        }

        private void OnNavigationPointerPressed(object sender, PointerRoutedEventArgs args) {
            var source = args.OriginalSource as DependencyObject;
            while (source != null && source is not UDK.WinUI.Grid.Navigation.INavigationSurface) {
                if (source is Microsoft.UI.Xaml.Controls.Primitives.ButtonBase) {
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
            if (target != null) {
                this.navigator.TryActivate(target);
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