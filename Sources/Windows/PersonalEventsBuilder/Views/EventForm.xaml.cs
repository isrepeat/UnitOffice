using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class EventForm : UserControl {
        public UDK.WinUI.Grid.GridLayout? GridLayout {
            get => (UDK.WinUI.Grid.GridLayout?)this.GetValue(GridLayoutProperty);
            set => this.SetValue(GridLayoutProperty, value);
        }
        public static readonly DependencyProperty GridLayoutProperty = DependencyProperty.Register(
            nameof(GridLayout),
            typeof(UDK.WinUI.Grid.GridLayout),
            typeof(EventForm),
            new PropertyMetadata(null, (sender, _) => ((EventForm)sender).UpdateGridSize())
        );

        public EventFormParts.EventLayout? Layout {
            get => (EventFormParts.EventLayout?)this.GetValue(LayoutProperty);
            set => this.SetValue(LayoutProperty, value);
        }

        public static readonly DependencyProperty LayoutProperty = DependencyProperty.Register(
            nameof(Layout), typeof(EventFormParts.EventLayout), typeof(EventForm),
            new PropertyMetadata(null, (sender, _) => ((EventForm)sender).UpdateGridSize()));

        public EventForm() {
            this.InitializeComponent();
        }

        private void UpdateGridSize() {
            if (this.GridLayout is { } layout) {
                layout.Rows.Count = this.Layout?.RowCount ?? 1;
            }
        }
    }
}