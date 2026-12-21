using System.Collections.Generic;
using System.ComponentModel;

using Microsoft.UI.Xaml.Input;

using static PersonalEventsBuilder.Interop.Ex.GridLayoutDataEx;

using ModeLayouts = (UDK.WinUI.Grid.GridLayoutData<PersonalEventsBuilder.WinRt.RegionKey> Form, UDK.WinUI.Grid.GridLayoutData<PersonalEventsBuilder.WinRt.RegionKey> Candidates);

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel : INotifyPropertyChanged, UDK.IDisposableBase {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;
        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> FormLayoutData { get; private set; }
        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> CandidateLayoutData { get; private set; }

        private readonly WinRt.EventBuilder nt_eventBuilder;
        private readonly Dictionary<string, ModeLayouts> modeLayouts;

        public XamlUICommand OnSelectModeCommand { get; }
        public XamlUICommand OnAddDocumentCommand { get; }

        public WorkspacePageViewModel() {
            this.nt_eventBuilder = new WinRt.EventBuilder();

            this.modeLayouts = new Dictionary<string, ModeLayouts>();
            (this.FormLayoutData, this.CandidateLayoutData) = this.GetModeLayouts();

            this.OnSelectModeCommand = new XamlUICommand();
            this.OnAddDocumentCommand = new XamlUICommand();

            this.OnAddDocumentCommand.ExecuteRequested += this.OnAddDocument;
            this.OnSelectModeCommand.ExecuteRequested += this.OnSelectMode;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.OnSelectModeCommand.ExecuteRequested -= this.OnSelectMode;
            this.OnAddDocumentCommand.ExecuteRequested -= this.OnAddDocument;
            this.modeLayouts.Clear();
        }

        //
        // Internal
        //
        private void OnAddDocument(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            this.FormLayoutData = this.nt_eventBuilder.AddDocument().ex_ToWinUI(this.SelectedModeId);
            this.modeLayouts[this.SelectedModeId] = (this.FormLayoutData, this.CandidateLayoutData);
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }

        private void OnSelectMode(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is string mode && this.SelectedModeId != mode) {
                this.nt_eventBuilder.SelectMode(mode);
                this.UpdateLayouts();
            }
        }

        private ModeLayouts GetModeLayouts() {
            var mode = this.SelectedModeId;
            if (!this.modeLayouts.TryGetValue(mode, out var layouts)) {
                var nt_workspace = this.nt_eventBuilder.GetWorkspaceLayout();
                layouts = (nt_workspace.Form.ex_ToWinUI(mode), nt_workspace.Candidates.ex_ToWinUI(mode));
                this.modeLayouts.Add(mode, layouts);
            }
            return layouts;
        }

        private void UpdateLayouts() {
            (this.FormLayoutData, this.CandidateLayoutData) = this.GetModeLayouts();
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.CandidateLayoutData)));
        }
    }
}