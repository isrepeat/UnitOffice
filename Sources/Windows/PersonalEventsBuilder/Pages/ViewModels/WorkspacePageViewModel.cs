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
        private readonly Dictionary<string, (UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Form, UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Candidates)> modeLayouts =
            new Dictionary<string, (UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Form, UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Candidates)>();

        public XamlUICommand OnSelectModeCommand { get; } = new XamlUICommand();
        public XamlUICommand OnAddDocumentCommand { get; } = new XamlUICommand();
        public XamlUICommand OnApplyCandidateCommand { get; } = new XamlUICommand();

        public WorkspacePageViewModel() {
            this.OnAddDocumentCommand.ExecuteRequested += this.OnAddDocument;
            this.OnApplyCandidateCommand.ExecuteRequested += this.OnApplyCandidate;
            this.OnSelectModeCommand.ExecuteRequested += this.OnSelectMode;
            this.UpdateLayouts();
        }

        private void OnAddDocument(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            this.FormLayoutData = this.nt_eventBuilder.AddDocument().ex_ToWinUI(this.SelectedModeId, this.nt_eventBuilder);
            this.modeLayouts[this.SelectedModeId] = (this.FormLayoutData, this.CandidateLayoutData);
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }

        private void OnApplyCandidate(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is int index) {
                this.nt_eventBuilder.ApplyCandidate(index);
                foreach (var region in this.FormLayoutData.Regions) {
                    if (region.Data is Interop.FormFieldBinding formFieldBinding) {
                        formFieldBinding.Refresh();
                    }
                }
            }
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
                layouts = (
                    this.nt_eventBuilder.GetFormLayout().ex_ToWinUI(mode, this.nt_eventBuilder),
                    this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI(mode)
                );
                this.modeLayouts.Add(mode, layouts);
            }
            this.FormLayoutData = layouts.Form;
            this.CandidateLayoutData = layouts.Candidates;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.CandidateLayoutData)));
        }
    }
}