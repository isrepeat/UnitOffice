using System.ComponentModel;
using Microsoft.UI.Xaml.Input;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel : INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public bool IsTestTableAvailable {
            get => this.isTestTableAvailable;
            set => Helpers.PropertyChange.Set(this, ref this.isTestTableAvailable, value, this.PropertyChanged);
        }

        internal string SelectedModeId => this.eventBuilder.SelectedMode.Id;

        public XamlUICommand AddAdditionalDocumentCommand { get; } = new();

        private XamlUICommand RemoveAdditionalDocumentCommand { get; } = new();

        public XamlUICommand SelectModeCommand { get; } = new();

        public UDK.WinUI.Grid.GridNavigation EventNavigation { get; } = new();

        public Views.EventFormParts.EventLayout EventLayout {
            get => this.eventLayout;
            private set => Helpers.PropertyChange.Set(this, ref this.eventLayout, value, this.PropertyChanged);
        }

        internal void SetFormTemplate(Views.EventFormParts.Scheme.FormDefinition formDefinition) {
            formDefinition.ApplyTemplate(this.eventBuilder);
            this.RebuildLayout();
        }

        private bool isTestTableAvailable;
        private readonly WinRt.EventBuilder eventBuilder = new();
        private Views.EventFormParts.EventLayout eventLayout = new();

        public WorkspacePageViewModel() {
            this.AddAdditionalDocumentCommand.CanExecuteRequested += (_, args) =>
                args.CanExecute = this.eventBuilder.CanAddAdditionalDocument;
            this.AddAdditionalDocumentCommand.ExecuteRequested += (_, _) => {
                if (this.eventBuilder.AddAdditionalDocument()) {
                    this.RebuildLayout();
                }
            };
            this.RemoveAdditionalDocumentCommand.ExecuteRequested += (_, args) => {
                if (args.Parameter is int documentId && this.eventBuilder.RemoveAdditionalDocument(documentId)) {
                    this.RebuildLayout();
                }
            };
            this.SelectModeCommand.ExecuteRequested += (_, args) => this.SelectMode(args.Parameter as string);
        }

        public void SelectMode(string? mode) {
            if (mode is not null && this.SelectedModeId != mode) {
                this.eventBuilder.SelectMode(mode);
                this.RebuildLayout();
            }
        }

        private void RebuildLayout() {
            this.AddAdditionalDocumentCommand.NotifyCanExecuteChanged();
            this.EventLayout = new(this.eventBuilder.ResolveFormLayout(), this.RemoveAdditionalDocumentCommand);
            this.IsTestTableAvailable = this.SelectedModeId == "unitoffice.arrival.from-annual-leave";
        }
    }
}