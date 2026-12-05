using Microsoft.UI.Xaml.Input;

using static PersonalEventsBuilder.Interop.Ex.GridLayoutDataEx;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel {
        private readonly WinRt.EventBuilder nt_eventBuilder = new();

        internal string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;

        public UDK.WinUI.Grid.GridLayoutData FormLayoutData { get; } = new UDK.WinUI.Grid.GridLayoutData(
            rowCount: 3,
            columnCount: 18,
            regions: new UDK.WinUI.Grid.GridRegionData[] {
                new UDK.WinUI.Grid.GridRegionData(new UDK.WinUI.Grid.GridArea(0, 0, 2, 1)),
                new UDK.WinUI.Grid.GridRegionData(new UDK.WinUI.Grid.GridArea(3, 0, 1, 2)),
                new UDK.WinUI.Grid.GridRegionData(new UDK.WinUI.Grid.GridArea(1, 2, 3, 1)),
            }
        );

        public UDK.WinUI.Grid.GridLayoutData CandidateLayoutData { get; }

        public XamlUICommand SelectModeCommand { get; } = new();

        public WorkspacePageViewModel() {
            this.SelectModeCommand.ExecuteRequested += (_, args) => {
                if (args.Parameter is string mode && this.SelectedModeId != mode) {
                    this.nt_eventBuilder.SelectMode(mode);
                }
            };
            this.CandidateLayoutData = this.nt_eventBuilder.ResolveCandidateLayout().st_ex_ToWinUI();
        }
    }
}