using Microsoft.UI.Xaml.Input;

using static PersonalEventsBuilder.Interop.Ex.GridLayoutDataEx;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel {
        private readonly WinRt.EventBuilder nt_eventBuilder = new();

        internal string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;

        public UDK.WinUI.Grid.GridLayoutData FormLayoutData { get; }

        public UDK.WinUI.Grid.GridLayoutData CandidateLayoutData { get; }

        public XamlUICommand SelectModeCommand { get; } = new();

        public WorkspacePageViewModel() {
            this.SelectModeCommand.ExecuteRequested += (_, args) => {
                if (args.Parameter is string mode && this.SelectedModeId != mode) {
                    this.nt_eventBuilder.SelectMode(mode);
                }
            };
            this.FormLayoutData = this.nt_eventBuilder.GetFormLayout().st_ex_ToWinUI();
            this.CandidateLayoutData = this.nt_eventBuilder.GetCandidateLayout().st_ex_ToWinUI();
        }
    }
}