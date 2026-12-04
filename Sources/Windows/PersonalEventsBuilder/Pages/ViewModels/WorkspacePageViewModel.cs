using Microsoft.UI.Xaml.Input;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel {
        private readonly WinRt.EventBuilder nt_eventBuilder = new();

        internal string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;

        public WinRt.IGridLayout CandidateLayout { get; }

        public XamlUICommand SelectModeCommand { get; } = new();

        public UDK.WinUI.Grid.GridNavigation EventNavigation { get; } = new();

        public WorkspacePageViewModel() {
            this.SelectModeCommand.ExecuteRequested += (_, args) => {
                if (args.Parameter is string mode && this.SelectedModeId != mode) {
                    this.nt_eventBuilder.SelectMode(mode);
                }
            };
            this.CandidateLayout = this.nt_eventBuilder.ResolveCandidateLayout();
        }
    }
}