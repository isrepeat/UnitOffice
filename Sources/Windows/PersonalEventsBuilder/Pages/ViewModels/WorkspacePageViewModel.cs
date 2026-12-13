using System;
using System.ComponentModel;
using System.Collections.Generic;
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

        private readonly WinRt.EventBuilder nt_eventBuilder = new WinRt.EventBuilder(
            @"C:\WORK\Windows\Projects\ExcelPrototype\PROJECTS_EXCEL\workbook\Dependencies\ШПО.xlsx"
        );
        private readonly Dictionary<string, (UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Form, UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Candidates)> modeLayouts =
            new Dictionary<string, (UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Form, UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> Candidates)>();

        public XamlUICommand OnSelectModeCommand { get; } = new XamlUICommand();
        public XamlUICommand OnAddDocumentCommand { get; } = new XamlUICommand();
        public XamlUICommand OnConfirmFieldCommand { get; } = new XamlUICommand();
        public XamlUICommand OnApplyCandidateCommand { get; } = new XamlUICommand();

        public WorkspacePageViewModel() {
            var owner = new WeakReference<WorkspacePageViewModel>(this);
            this.nt_eventBuilder.CandidatesChanged += (_, _) => {
                if (owner.TryGetTarget(out var viewModel)) {
                    viewModel.UpdateCandidates();
                }
            };
            this.OnAddDocumentCommand.ExecuteRequested += this.OnAddDocument;
            this.OnConfirmFieldCommand.ExecuteRequested += this.OnConfirmField;
            this.OnApplyCandidateCommand.ExecuteRequested += this.OnApplyCandidate;
            this.OnSelectModeCommand.ExecuteRequested += this.OnSelectMode;
            this.UpdateLayouts();
        }

        private void OnAddDocument(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            this.FormLayoutData = this.nt_eventBuilder.AddDocument().ex_ToWinUI(this.SelectedModeId);
            this.modeLayouts[this.SelectedModeId] = (this.FormLayoutData, this.CandidateLayoutData);
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }

        private async void OnConfirmField(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is not WinRt.IFormField nt_formField) {
                return;
            }
            try {
                await this.nt_eventBuilder.ConfirmFieldAsync(nt_formField);
            } catch (Exception error) {
                WinRt.EventBuilder.st_LogError(error.Message);
            }
        }

        private void OnApplyCandidate(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is int index) {
                this.nt_eventBuilder.ApplyCandidate(index);
            }
        }

        private void OnSelectMode(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is string mode && this.SelectedModeId != mode) {
                this.nt_eventBuilder.SelectMode(mode);
                this.UpdateLayouts();
            }
        }

        private void UpdateCandidates() {
            var mode = this.SelectedModeId;
            this.CandidateLayoutData = this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI(mode);
            this.modeLayouts[mode] = (this.FormLayoutData, this.CandidateLayoutData);
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.CandidateLayoutData)));
        }

        private void UpdateLayouts() {
            var mode = this.SelectedModeId;
            if (!this.modeLayouts.TryGetValue(mode, out var layouts)) {
                layouts = (
                    this.nt_eventBuilder.GetFormLayout().ex_ToWinUI(mode),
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