using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    public class GridSectionBase : UserControl, UDK.IDisposableBase {
        public int CompositionOrder {
            get => (int)this.GetValue(CompositionOrderProperty);
            set => this.SetValue(CompositionOrderProperty, value);
        }
        public static readonly DependencyProperty CompositionOrderProperty = DependencyProperty.Register(
            nameof(CompositionOrder), typeof(int), typeof(GridSectionBase), new PropertyMetadata(0, st_OnCompositionChanged));

        public GridAxis? RowAxis {
            get => (GridAxis?)this.GetValue(RowAxisProperty);
            set => this.SetValue(RowAxisProperty, value);
        }
        public static readonly DependencyProperty RowAxisProperty = DependencyProperty.Register(
            nameof(RowAxis), typeof(GridAxis), typeof(GridSectionBase), new PropertyMetadata(null, st_OnCompositionChanged));

        public GridAxesDesc GridAxesDesc {
            get => (GridAxesDesc)this.GetValue(GridAxesDescProperty);
            set => this.SetValue(GridAxesDescProperty, value);
        }
        public static readonly DependencyProperty GridAxesDescProperty = DependencyProperty.Register(
            nameof(GridAxesDesc), typeof(GridAxesDesc), typeof(GridSectionBase), new PropertyMetadata(null));

        public GridComposition? Composition {
            get => (GridComposition?)this.GetValue(CompositionProperty);
            set => this.SetValue(CompositionProperty, value);
        }
        public static readonly DependencyProperty CompositionProperty = DependencyProperty.Register(
            nameof(Composition), typeof(GridComposition), typeof(GridSectionBase), new PropertyMetadata(null, st_OnCompositionChanged));

        internal event Action? CompositionChanged;

        public GridSectionBase() {
            this.GridAxesDesc = new GridAxesDesc();
        }

        protected override void OnPointerPressed(PointerRoutedEventArgs args) {
            base.OnPointerPressed(args);
            // Навигацию завершает обработчик области. Не даём ScrollViewer перехватить фокус по пути к нему.
            if (this is Navigation.INavigationSurface && args.GetCurrentPoint(this).Properties.IsLeftButtonPressed) {
                args.Handled = true;
            }
        }

        private static void st_OnCompositionChanged(DependencyObject sender, DependencyPropertyChangedEventArgs args) {
            ((GridSectionBase)sender).CompositionChanged?.Invoke();
        }
    }
}