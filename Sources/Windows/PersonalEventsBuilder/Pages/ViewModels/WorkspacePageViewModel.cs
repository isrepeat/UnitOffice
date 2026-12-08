using System.ComponentModel;
using Microsoft.UI.Xaml.Input;

using static PersonalEventsBuilder.Interop.Ex.GridLayoutDataEx;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel : INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        internal string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;

        public XamlUICommand SelectModeCommand { get; } = new XamlUICommand();

        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> FormLayoutData { get; private set; } = null!;

        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> CandidateLayoutData { get; }

        private readonly WinRt.EventBuilder nt_eventBuilder = new WinRt.EventBuilder();

        public WorkspacePageViewModel() {
            this.CandidateLayoutData = this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI();
            this.SelectModeCommand.ExecuteRequested += (_, args) => {
                if (args.Parameter is string mode && this.SelectedModeId != mode) {
                    this.nt_eventBuilder.SelectMode(mode);
                    this.UpdateFormLayout();
                }
            };
            this.UpdateFormLayout();
        }

        private void UpdateFormLayout() {
            this.FormLayoutData = this.nt_eventBuilder.GetFormLayout().ex_ToWinUI();
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }
    }
}