using System;
using Microsoft.UI.Xaml;

namespace UDK.WinUI.Grid {
    public sealed class GridAxesDesc : DependencyObject {
        private GridAxis rowAxis = new();
        public GridAxis RowAxis {
            get => this.rowAxis;
            set => this.Replace(ref this.rowAxis, value);
        }

        private GridAxis columnAxis = new();
        public GridAxis ColumnAxis {
            get => this.columnAxis;
            set => this.Replace(ref this.columnAxis, value);
        }

        internal event Action? AxesChanged;

        private void Replace(ref GridAxis axis, GridAxis value) {
            ArgumentNullException.ThrowIfNull(value);
            if (axis != value) {
                axis = value;
                this.AxesChanged?.Invoke();
            }
        }
    }
}