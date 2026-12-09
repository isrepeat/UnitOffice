using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Pages {
    public sealed partial class WorkspacePage : Page {
        public ViewModels.WorkspacePageViewModel WorkspacePageViewModel { get; }

        public WorkspacePage() {
            this.InitializeComponent();
            this.WorkspacePageViewModel = new ViewModels.WorkspacePageViewModel();
            this.DataContext = this.WorkspacePageViewModel;
            this.Loaded += this.OnInitialLoad;
        }

        private void OnInitialLoad(object sender, RoutedEventArgs args) {
            this.Loaded -= this.OnInitialLoad;
            this.Commands.FocusMode(this.WorkspacePageViewModel.SelectedModeId);
        }

    }
}