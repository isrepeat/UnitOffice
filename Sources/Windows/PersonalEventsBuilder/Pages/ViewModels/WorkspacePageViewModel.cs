using System;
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

        public UDK.WinUI.Grid.ColumnRange Columns { get; private set; }

        public UDK.WinUI.Grid.GridLayoutData FormLayoutData { get; private set; } = null!;

        public UDK.WinUI.Grid.GridLayoutData CandidateLayoutData { get; }

        private readonly WinRt.EventBuilder nt_eventBuilder = new WinRt.EventBuilder();

        public WorkspacePageViewModel() {
            this.SelectModeCommand.ExecuteRequested += (_, args) => {
                if (args.Parameter is string mode && this.SelectedModeId != mode) {
                    this.nt_eventBuilder.SelectMode(mode);
                    this.UpdateForm();
                }
            };
            this.CandidateLayoutData = this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI();
            this.UpdateForm();
        }

        private void UpdateForm() {
            var nt_form = this.nt_eventBuilder.GetFormLayout();
            var nt_size = nt_form.Size;
            this.FormLayoutData = nt_form.ex_ToWinUI();
            var form = this.FormLayoutData.Bounds;
            var candidates = this.CandidateLayoutData.Bounds;
            int first = Math.Min(form.X, candidates.X);
            int end = Math.Max(form.X + form.Width, candidates.X + candidates.Width);
            this.Columns = new UDK.WinUI.Grid.ColumnRange(end - first, nt_size.CenterColumn, nt_size.CenterWidth, first);
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Columns)));
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }
    }
}