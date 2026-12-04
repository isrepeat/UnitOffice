using System.ComponentModel;
using Microsoft.UI.Xaml.Input;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel : INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        internal string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;

        public WinRt.IGridLayout CandidateLayout { get; }

        public XamlUICommand SelectModeCommand { get; } = new();

        public XamlUICommand AddAdditionalDocumentCommand { get; } = new();

        private XamlUICommand RemoveAdditionalDocumentCommand { get; } = new();

        public UDK.WinUI.Grid.GridNavigation EventNavigation { get; } = new();

        public Views.EventFormParts.EventLayout EventLayout {
            get => this.eventLayout;
            private set => Helpers.PropertyChange.Set(this, ref this.eventLayout, value, this.PropertyChanged);
        }

        private readonly WinRt.EventBuilder nt_eventBuilder = new();
        private Views.EventFormParts.EventLayout eventLayout = new();

        public WorkspacePageViewModel(Views.EventFormParts.Scheme.FormScheme formScheme) {
            this.AddAdditionalDocumentCommand.CanExecuteRequested += (_, args) => {
                args.CanExecute = this.nt_eventBuilder.CanAddAdditionalDocument;
            };
            this.AddAdditionalDocumentCommand.ExecuteRequested += (_, _) => {
                if (this.nt_eventBuilder.AddAdditionalDocument()) {
                    this.RebuildLayout();
                }
            };
            this.RemoveAdditionalDocumentCommand.ExecuteRequested += (_, args) => {
                if (args.Parameter is int documentId && this.nt_eventBuilder.RemoveAdditionalDocument(documentId)) {
                    this.RebuildLayout();
                }
            };
            this.SelectModeCommand.ExecuteRequested += (_, args) => {
                this.SelectMode(args.Parameter as string);
            };
            var (nt_groups, nt_fields) = Views.EventFormParts.FormTemplateMapper.Map(formScheme);
            this.nt_eventBuilder.SetFormTemplate(nt_groups, nt_fields);
            this.CandidateLayout = this.nt_eventBuilder.ResolveCandidateLayout();
            this.RebuildLayout();
        }

        public void SelectMode(string? mode) {
            if (mode is not null && this.SelectedModeId != mode) {
                this.nt_eventBuilder.SelectMode(mode);
                this.RebuildLayout();
            }
        }

        private void RebuildLayout() {
            this.AddAdditionalDocumentCommand.NotifyCanExecuteChanged();
            this.EventLayout = new Views.EventFormParts.EventLayout(this.nt_eventBuilder.ResolveFormLayout(), this.RemoveAdditionalDocumentCommand);
        }
    }
}