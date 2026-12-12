using System.Collections.Generic;
using System.ComponentModel;

using Microsoft.UI.Xaml.Input;

using static PersonalEventsBuilder.Interop.Ex.GridLayoutDataEx;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel : INotifyPropertyChanged, UDK.IDisposableBase {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        internal string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;

        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> FormLayoutData { get; private set; } = null!;

        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> CandidateLayoutData { get; private set; } = null!;

        private readonly WinRt.EventBuilder nt_eventBuilder = new WinRt.EventBuilder();
        private readonly Dictionary<string, (UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Form, UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Candidates)> modeLayouts = new();

        public XamlUICommand OnAddDocumentCommand { get; } = new XamlUICommand();
        public XamlUICommand OnSelectModeCommand { get; } = new XamlUICommand();

        public WorkspacePageViewModel() {
            this.OnAddDocumentCommand.ExecuteRequested += this.OnAddDocument;
            this.OnSelectModeCommand.ExecuteRequested += this.OnSelectMode;
            this.UpdateLayouts();
        }

        private void OnAddDocument(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            this.FormLayoutData = this.nt_eventBuilder.AddDocument().ex_ToWinUI(this.FormLayoutData);
            this.modeLayouts[this.SelectedModeId] = (this.FormLayoutData, this.CandidateLayoutData);
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }

        private void OnSelectMode(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is string mode && this.SelectedModeId != mode) {
                this.nt_eventBuilder.SelectMode(mode);
                this.UpdateLayouts();
            }
        }

        private void UpdateLayouts() {
            var mode = this.SelectedModeId;
            if (!this.modeLayouts.TryGetValue(mode, out var layouts)) {
                layouts = (this.nt_eventBuilder.GetFormLayout().ex_ToWinUI(), this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI());
                this.modeLayouts.Add(mode, layouts);
            }
            this.FormLayoutData = layouts.Form;
            this.CandidateLayoutData = layouts.Candidates;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.CandidateLayoutData)));
        }
    }
}