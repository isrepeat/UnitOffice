using System;
using System.IO;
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

        public XamlUICommand SelectModeCommand { get; } = new();

        public WinRt.ICandidateTable Candidates { get; }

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
            this.Candidates = this.eventBuilder.GetCandidateTable();
            string configPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "UnitOffice", "PersonalEventsBuilder", "modes.json");
            try {
                if (File.Exists(configPath)) {
                    this.eventBuilder.AddModesFromJson(File.ReadAllText(configPath));
                }
            } catch (Exception exception) {
                App.LogError(new InvalidDataException($"Cannot load {configPath}", exception));
            }
            this.SelectModeCommand.ExecuteRequested += (_, args) => this.SelectMode(args.Parameter as string);
        }

        public void SelectMode(string? mode) {
            if (mode is not null && this.SelectedModeId != mode) {
                this.eventBuilder.SelectMode(mode);
                this.RebuildLayout();
            }
        }

        private void RebuildLayout() {
            this.EventLayout = new(this.eventBuilder.ResolveFormLayout());
            this.IsTestTableAvailable = this.SelectedModeId == "unitoffice.arrival.from-annual-leave";
        }
    }
}