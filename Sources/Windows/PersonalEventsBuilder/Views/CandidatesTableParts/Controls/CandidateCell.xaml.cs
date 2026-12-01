using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.CandidatesTableParts.Controls {
    public sealed partial class CandidateCell : UserControl {
        public CandidateCell() {
            this.InitializeComponent();
        }

        internal void SetContent(WinRt.ICandidateCell? cell, bool header, bool showPlaceholder) {
            // Повторная компоновка часто меняет только размеры ячейки. Сохраняем DataContext, чтобы не запускать привязки заново.
            if (this.DataContext is CandidateCellContent content && content.Cell == cell && content.ShowPlaceholder == showPlaceholder &&
                this.Surface.Background == (Brush)Application.Current.Resources[header ? "CommandBrush" : "PanelBrush"]) {
                return;
            }
            this.DataContext = new CandidateCellContent(cell, showPlaceholder);
            this.Surface.Background = (Brush)Application.Current.Resources[header ? "CommandBrush" : "PanelBrush"];
        }
    }
}