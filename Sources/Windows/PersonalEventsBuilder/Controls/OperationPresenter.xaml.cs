using System;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;


namespace PersonalEventsBuilder.Controls {
    public sealed partial class OperationPresenter : UserControl, UDK.IDisposableBase {
        public UDK.WinUI.Operations.IOperationState? OperationState {
            get => (UDK.WinUI.Operations.IOperationState?)this.GetValue(OperationStateProperty);
            set => this.SetValue(OperationStateProperty, value);
        }
        public static readonly DependencyProperty OperationStateProperty = DependencyProperty.Register(
            nameof(OperationState), typeof(UDK.WinUI.Operations.IOperationState), typeof(OperationPresenter), new PropertyMetadata(null));

        public FrameworkElement? Child {
            get => (FrameworkElement?)this.GetValue(ChildProperty);
            set => this.SetValue(ChildProperty, value);
        }
        public static readonly DependencyProperty ChildProperty = DependencyProperty.Register(
            nameof(Child), typeof(FrameworkElement), typeof(OperationPresenter), new PropertyMetadata(null));

        private Rect viewport;

        public OperationPresenter() {
            this.InitializeComponent();
            this.EffectiveViewportChanged += this.OnViewportChanged;
            this.SizeChanged += this.OnContentSizeChanged;
        }

        private void OnViewportChanged(FrameworkElement sender, EffectiveViewportChangedEventArgs args) {
            this.viewport = args.EffectiveViewport;
            this.CenterBadge();
        }

        private void OnContentSizeChanged(object sender, SizeChangedEventArgs args) {
            this.CenterBadge();
        }

        private void CenterBadge() {
            // В длинной таблице центрируем индикатор в видимой части области прокрутки.
            var visible = new Rect(0, 0, this.ActualWidth, this.ActualHeight);
            if (!this.viewport.IsEmpty && this.viewport.Width > 0 && this.viewport.Height > 0) {
                visible.Intersect(this.viewport);
            }
            if (!visible.IsEmpty) {
                Canvas.SetLeft(this.Badge, Math.Max(0, visible.X + (visible.Width - this.Badge.ActualWidth) / 2));
                Canvas.SetTop(this.Badge, Math.Max(0, visible.Y + (visible.Height - this.Badge.ActualHeight) / 2));
            }
        }
    }
}