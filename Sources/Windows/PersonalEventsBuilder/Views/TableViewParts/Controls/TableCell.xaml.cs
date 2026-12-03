using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.TableViewParts.Controls {
    public sealed partial class TableCell : UserControl {
        public TableCell() {
            this.InitializeComponent();
        }

        internal void SetContent(string value, bool header, bool showPlaceholder) {
            // Повторная компоновка часто меняет только размеры ячейки. Сохраняем DataContext, чтобы не запускать привязки заново.
            if (this.DataContext is TableCellContent content && content.Value == value && content.ShowPlaceholder == showPlaceholder &&
                this.Surface.Background == (Brush)Application.Current.Resources[header ? "CommandBrush" : "PanelBrush"]) {
                return;
            }
            this.DataContext = new TableCellContent(value, showPlaceholder);
            this.Surface.Background = (Brush)Application.Current.Resources[header ? "CommandBrush" : "PanelBrush"];
        }
    }
}