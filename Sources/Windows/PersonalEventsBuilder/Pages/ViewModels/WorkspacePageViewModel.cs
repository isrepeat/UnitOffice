using System;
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

        public string SourceStatus { get; private set; }
        public string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;
        public States.OperationState CandidatesOperationState { get; }
        public States.OperationState LoadSourcesOperationState { get; }
        public Model.WordPreviewModel WordPreviewModel { get; }
        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> FormLayoutData { get; private set; }
        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> CandidateLayoutData { get; private set; }

        private readonly WinRt.EventBuilder nt_eventBuilder;
        private readonly Dictionary<string, ModeLayouts> modeLayouts;

        public XamlUICommand OnSelectModeCommand { get; }
        public XamlUICommand OnAddDocumentCommand { get; }
        public XamlUICommand OnLoadSourcesCommand { get; }
        public XamlUICommand OnConfirmFieldCommand { get; }
        public XamlUICommand OnApplyCandidateCommand { get; }

        public WorkspacePageViewModel() {
            var operations = States.AppData.st_AppSessionState.Operations;
            this.nt_eventBuilder = new WinRt.EventBuilder(
                @"C:\WORK\Windows\Projects\ExcelPrototype\PROJECTS_EXCEL\workbook\Dependencies\ШПО.xlsx",
                operations.nt_OperationManager,
                Localization.UiStrings.st_GetDocumentResource
            );
            this.LoadSourcesOperationState = operations.GetOperationState(WinRt.enums.OperationType.LoadSources);
            this.CandidatesOperationState = operations.GetOperationState(WinRt.enums.OperationType.SearchCandidates);

            this.modeLayouts = new Dictionary<string, ModeLayouts>();
            (this.FormLayoutData, this.CandidateLayoutData) = this.GetModeLayouts();
            this.WordPreviewModel = new Model.WordPreviewModel(this.nt_eventBuilder);

            this.SourceStatus = Localization.UiStrings.st_Get("Tr_SourcesMissing");
            this.OnLoadSourcesCommand = new XamlUICommand {
                Label = Localization.UiStrings.st_Get("Tr_LoadButton"),
            };
            this.OnSelectModeCommand = new XamlUICommand();
            this.OnAddDocumentCommand = new XamlUICommand();
            this.OnConfirmFieldCommand = new XamlUICommand();
            this.OnApplyCandidateCommand = new XamlUICommand();

            this.nt_eventBuilder.CandidatesChanged += this.OnCandidatesChanged;
            this.OnLoadSourcesCommand.ExecuteRequested += this.OnLoadSources;
            this.OnAddDocumentCommand.ExecuteRequested += this.OnAddDocument;
            this.OnConfirmFieldCommand.ExecuteRequested += this.OnConfirmField;
            this.OnApplyCandidateCommand.ExecuteRequested += this.OnApplyCandidate;
            this.OnSelectModeCommand.ExecuteRequested += this.OnSelectMode;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.nt_eventBuilder.CandidatesChanged -= this.OnCandidatesChanged;
            this.OnLoadSourcesCommand.ExecuteRequested -= this.OnLoadSources;
            this.OnAddDocumentCommand.ExecuteRequested -= this.OnAddDocument;
            this.OnConfirmFieldCommand.ExecuteRequested -= this.OnConfirmField;
            this.OnApplyCandidateCommand.ExecuteRequested -= this.OnApplyCandidate;
            this.OnSelectModeCommand.ExecuteRequested -= this.OnSelectMode;
            ((UDK.IDisposableBase)this.WordPreviewModel).Dispose();
            this.modeLayouts.Clear();
        }

        //
        // Internal
        //
        private async void OnLoadSources(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (this.LoadSourcesOperationState.IsBusy) {
                return;
            }
            var previousStatus = this.SourceStatus;

            this.SourceStatus = Localization.UiStrings.st_Get("Tr_SourcesLoading");
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.SourceStatus)));
            try {
                var loaded = await this.nt_eventBuilder.LoadSourcesAsync();
                if (((UDK.IDisposableBase)this).IsDisposed) {
                    return;
                }
                if (loaded) {
                    this.SourceStatus = DateTime.Now.ToString("HH:mm:ss");
                    this.OnLoadSourcesCommand.Label = Localization.UiStrings.st_Get("Tr_RefreshButton");
                } else {
                    this.SourceStatus = previousStatus;
                }
            } catch (Exception exception) {
                App.st_LogError(exception);
                if (((UDK.IDisposableBase)this).IsDisposed) {
                    return;
                }
                this.SourceStatus = Localization.UiStrings.st_Get("Tr_SourceLoadError");
            }
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.SourceStatus)));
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
            if (this.CandidatesOperationState.IsAvailable && args.Parameter is int index) {
                this.nt_eventBuilder.ApplyCandidate(index);
            }
        }

        private void OnSelectMode(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is string mode && this.SelectedModeId != mode) {
                this.nt_eventBuilder.SelectMode(mode);
                this.UpdateLayouts();
            }
        }

        private void OnCandidatesChanged(object? sender, object args) {
            var mode = this.SelectedModeId;
            this.CandidateLayoutData = this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI(mode);
            this.modeLayouts[mode] = (this.FormLayoutData, this.CandidateLayoutData);
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.CandidateLayoutData)));
        }

        private ModeLayouts GetModeLayouts() {
            var mode = this.SelectedModeId;
            if (!this.modeLayouts.TryGetValue(mode, out var layouts)) {
                layouts = (
                    this.nt_eventBuilder.GetFormLayout().ex_ToWinUI(mode),
                    this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI(mode)
                );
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