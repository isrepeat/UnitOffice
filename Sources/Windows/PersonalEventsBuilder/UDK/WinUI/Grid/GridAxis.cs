using System;
using Microsoft.UI.Xaml;

namespace UDK.WinUI.Grid {
    public sealed class GridAxis : DependencyObject {
        public double Step {
            get => (double)this.GetValue(st_StepProperty);
            set {
                if (!double.IsFinite(value) || value < 8) {
                    throw new ArgumentOutOfRangeException(nameof(value));
                }
                this.SetValue(st_StepProperty, value);
            }
        }
        public static readonly DependencyProperty st_StepProperty = DependencyProperty.Register(
            nameof(Step),
            typeof(double),
            typeof(GridAxis),
            new PropertyMetadata(48.0, (sender, _) => {
                ((GridAxis)sender).Changed?.Invoke();
            })
        );

        internal event Action? Changed;
    }
}