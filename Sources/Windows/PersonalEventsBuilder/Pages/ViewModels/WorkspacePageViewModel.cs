using System;
using System.ComponentModel;
using System.Threading.Tasks;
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
        public Model.WordPreviewModel WordPreviewModel { get; }
        public UDK.WinUI.Operations.OperationState CandidatesOperationState { get; }
        public UDK.WinUI.Operations.OperationState LoadSourcesOperationState { get; }
        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> FormLayoutData { get; private set; }
        public UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> CandidateLayoutData { get; private set; }

        private int revision;
        private bool sourcesLoaded;
        private readonly WinRt.EventBuilder nt_eventBuilder;
        private (WinRt.enums.RegionId Field, string Text)? pendingSearch;

        public XamlUICommand OnSelectModeCommand { get; }
        public XamlUICommand OnAddDocumentCommand { get; }
        public XamlUICommand OnLoadSourcesCommand { get; }
        public XamlUICommand OnConfirmFieldCommand { get; }
        public XamlUICommand OnApplyCandidateCommand { get; }

        public WorkspacePageViewModel() {
            var operations = States.AppData.st_AppSessionState.Operations;
            this.nt_eventBuilder = new WinRt.EventBuilder(
                operations.nt_OperationManager,
                Localization.UiStrings.st_GetDocumentResource
            );
            this.WordPreviewModel = new Model.WordPreviewModel(this.nt_eventBuilder);
            this.CandidatesOperationState = operations.GetState(WinRt.enums.OperationType.SearchCandidates);
            this.LoadSourcesOperationState = operations.GetState(WinRt.enums.OperationType.LoadSources);
            this.SourceStatus = Localization.UiStrings.st_Get("Tr_SourcesMissing");
            (this.FormLayoutData, this.CandidateLayoutData) = this.GetModeLayouts();

            this.OnSelectModeCommand = new XamlUICommand();
            this.OnAddDocumentCommand = new XamlUICommand();
            this.OnLoadSourcesCommand = new XamlUICommand { Label = Localization.UiStrings.st_Get("Tr_LoadButton") };
            this.OnConfirmFieldCommand = new XamlUICommand();
            this.OnApplyCandidateCommand = new XamlUICommand();

            this.OnSelectModeCommand.ExecuteRequested += this.OnSelectMode;
            this.OnAddDocumentCommand.ExecuteRequested += this.OnAddDocument;
            this.OnLoadSourcesCommand.ExecuteRequested += this.OnLoadSources;
            this.OnConfirmFieldCommand.ExecuteRequested += this.OnConfirmField;
            this.OnApplyCandidateCommand.ExecuteRequested += this.OnApplyCandidate;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            ((UDK.IDisposableBase)this.WordPreviewModel).Dispose();
            this.OnApplyCandidateCommand.ExecuteRequested -= this.OnApplyCandidate;
            this.OnConfirmFieldCommand.ExecuteRequested -= this.OnConfirmField;
            this.OnLoadSourcesCommand.ExecuteRequested -= this.OnLoadSources;
            this.OnAddDocumentCommand.ExecuteRequested -= this.OnAddDocument;
            this.OnSelectModeCommand.ExecuteRequested -= this.OnSelectMode;

            this.CancelSearch();
            States.AppData.st_AppSessionState.Operations.Registry.Cancel(this.LoadSourcesOperationState);
        }

        //
        // Internal
        //
        private async void OnConfirmField(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            this.WordPreviewModel.UpdatePreview();
            if (args.Parameter is not WinRt.IFieldContent nt_fieldContent || !nt_fieldContent.FormFieldDesc.TriggersCandidateSearch) {
                return;
            }
            if (!this.sourcesLoaded) {
                this.pendingSearch = (nt_fieldContent.FormFieldDesc.Id, nt_fieldContent.Value);
                return;
            }
            await this.SearchAsync(nt_fieldContent.FormFieldDesc.Id, nt_fieldContent.Value);
        }

        private void CancelSearch() {
            ++this.revision;
            States.AppData.st_AppSessionState.Operations.Registry.Cancel(this.CandidatesOperationState);
        }

        private void SetStatus(string status) {
            this.SourceStatus = status;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.SourceStatus)));
        }

        private async void OnLoadSources(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (this.LoadSourcesOperationState.IsBusy) {
                return;
            }
            var previous = this.SourceStatus;
            this.SetStatus(Localization.UiStrings.st_Get("Tr_SourcesLoading"));
            try {
                var loaded = await this.nt_eventBuilder.LoadSourcesAsync();
                if (((UDK.IDisposableBase)this).IsDisposed) {
                    return;
                }
                if (!loaded) {
                    this.SetStatus(previous);
                    return;
                }
                this.sourcesLoaded = true;
                this.WordPreviewModel.UpdatePreview();
                this.OnLoadSourcesCommand.Label = Localization.UiStrings.st_Get("Tr_RefreshButton");
                this.SetStatus(DateTime.Now.ToString("HH:mm:ss"));
                if (this.pendingSearch is { } pending) {
                    this.pendingSearch = null;
                    await this.SearchAsync(pending.Field, pending.Text);
                }
            } catch (Exception exception) {
                App.st_LogError(exception);
                this.SetStatus(Localization.UiStrings.st_Get("Tr_SourceLoadError"));
            }
        }

        private async Task SearchAsync(WinRt.enums.RegionId nt_regionId, string text) {
            this.CancelSearch();
            var request = this.revision;
            try {
                if (await this.nt_eventBuilder.SearchCandidatesAsync(nt_regionId, text) && request == this.revision) {
                    this.CandidateLayoutData = this.nt_eventBuilder.GetCandidateLayout().ex_ToWinUI(nameof(this.CandidateLayoutData));
                    this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.CandidateLayoutData)));
                }
            } catch (Exception exception) {
                App.st_LogError(exception);
                if (request == this.revision) {
                    this.SetStatus(Localization.UiStrings.st_Get("Tr_SearchFailed"));
                }
            }
        }

        private void OnApplyCandidate(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (!this.CandidatesOperationState.IsBusy && args.Parameter is int index && index >= 0) {
                this.nt_eventBuilder.ApplyCandidate((uint)index);
                this.WordPreviewModel.UpdatePreview();
            }
        }

        private void OnAddDocument(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            this.FormLayoutData = this.nt_eventBuilder.AddDocument().ex_ToWinUI(nameof(this.FormLayoutData));
            this.WordPreviewModel.UpdatePreview();
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }

        private void OnSelectMode(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is string mode && this.SelectedModeId != mode) {
                this.CancelSearch();
                this.nt_eventBuilder.SelectMode(mode);
                this.WordPreviewModel.UpdatePreview();
                this.UpdateLayouts();
                this.pendingSearch = null;
            }
        }

        private ModeLayouts GetModeLayouts() {
            var nt_workspaceLayout = this.nt_eventBuilder.GetWorkspaceLayout();
            return (nt_workspaceLayout.Form.ex_ToWinUI(nameof(this.FormLayoutData)), nt_workspaceLayout.Candidates.ex_ToWinUI(nameof(this.CandidateLayoutData)));
        }

        private void UpdateLayouts() {
            (this.FormLayoutData, this.CandidateLayoutData) = this.GetModeLayouts();
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.CandidateLayoutData)));
        }
    }
}