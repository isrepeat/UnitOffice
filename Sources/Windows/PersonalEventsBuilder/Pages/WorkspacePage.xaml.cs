using System;

using Windows.System;
using Windows.UI.Core;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Input;

namespace PersonalEventsBuilder.Pages {
    public sealed partial class WorkspacePage :
        Page,
        IPageKeyHandler,
        UDK.IDisposibleBase {
        public UDK.WinUI.Grid.GridComposition EventGrids { get; }

        public ViewModels.WorkspacePageViewModel WorkspacePageViewModel { get; }

        private readonly PointerEventHandler navigationPointerPressed;
        private readonly UDK.WinUI.Grid.Navigation.Navigator navigator;

        public WorkspacePage() {
            this.InitializeComponent();
            this.EventGrids = new UDK.WinUI.Grid.GridComposition(
                columnAxis: new UDK.WinUI.Grid.SharedGridAxis { Step = 90 },
                rowAxis: new UDK.WinUI.Grid.SharedGridAxis()
            );
            this.navigator = new UDK.WinUI.Grid.Navigation.Navigator(this.EventGrids);
            this.WorkspacePageViewModel = new ViewModels.WorkspacePageViewModel();
            this.DataContext = this.WorkspacePageViewModel;
            this.GotFocus += this.OnWorkspaceGotFocus;
            this.PreviewKeyDown += this.OnWorkspaceKeyDown;
            this.navigationPointerPressed = new PointerEventHandler(this.OnNavigationPointerPressed);
            this.AddHandler(UIElement.PointerPressedEvent, this.navigationPointerPressed, true);
            this.Loaded += this.OnInitialLoad;
            this.Unloaded += this.OnWorkspaceUnloaded;
        }

        //
        // UDK.IDisposibleBase
        //
        void UDK.IDisposibleBase.DisposeCore() {
            this.Unloaded -= this.OnWorkspaceUnloaded;
            this.Loaded -= this.OnInitialLoad;
            this.RemoveHandler(UIElement.PointerPressedEvent, this.navigationPointerPressed);
            this.PreviewKeyDown -= this.OnWorkspaceKeyDown;
            this.GotFocus -= this.OnWorkspaceGotFocus;
            this.NavigationFrame.Follow(null);
            this.navigator.TrackFocus(null);
        }

        //
        // IPageKeyHandler
        //
        void IPageKeyHandler.OnPageKeyDown(VirtualKey key) {
            if (key != VirtualKey.Tab) {
                return;
            }
            UDK.WinUI.Navigation.IKeyboardNavigationArea destination = ReferenceEquals(this.GetFocusedArea(), this.navigator) ? this.Commands : this.navigator;
            destination.FocusArea();
        }

        //
        // Internal
        //
        private void OnWorkspaceUnloaded(object sender, RoutedEventArgs args) {
            this.NavigationFrame.Follow(null);
            this.navigator.TrackFocus(null);
        }

        private void OnInitialLoad(object sender, RoutedEventArgs args) {
            this.Loaded -= this.OnInitialLoad;
            this.Commands.FocusMode(this.WorkspacePageViewModel.SelectedModeId);
        }

        private UDK.WinUI.Navigation.IKeyboardNavigationArea? GetFocusedArea() {
            var element = FocusManager.GetFocusedElement(this.XamlRoot) as DependencyObject;
            while (element != null && element != this) {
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
            var focused = FocusManager.GetFocusedElement(this.XamlRoot) as FrameworkElement;
            var target = st_FindTarget(focused);
            this.NavigationFrame.Follow(target == null ? null : focused);
            this.navigator.TrackFocus(target);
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

            var focusedElement = FocusManager.GetFocusedElement(this.XamlRoot);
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