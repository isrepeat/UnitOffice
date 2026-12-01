using System;
using System.IO;
using System.Linq;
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

        public Views.EventFormParts.Scheme.FormDefinition FormDefinition {
            get => this.formDefinition;
            set => this.RebuildLayout(value, this.eventBuilder.SelectedMode);
        }

        private bool isTestTableAvailable;
        private readonly WinRt.EventBuilder eventBuilder = new();
        private Views.EventFormParts.EventLayout eventLayout = Views.EventFormParts.Scheme.FormDefinition.CreateLayout([]);
        private Views.EventFormParts.Scheme.FormDefinition formDefinition = new();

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
                this.RebuildLayout(this.FormDefinition, this.eventBuilder.SelectedMode);
            }
        }

        private void RebuildLayout(Views.EventFormParts.Scheme.FormDefinition formDefinition, WinRt.EventModeDefinition selectedMode) {
            var profile = formDefinition.Profiles
                .SingleOrDefault(profile => profile.Name == selectedMode.FormProfileName);
            if (profile is null) {
                App.LogError(new InvalidDataException($"Unknown form profile '{selectedMode.FormProfileName}' for mode '{selectedMode.Id}'. Using Primary."));
                profile = formDefinition.Profiles.Single(profile => profile.Name == "Primary");
            }

            // Include the primary group and extensions that require at least one feature and have all their required features enabled.
            var formGroups = formDefinition.Groups
                 .Where(formGroup =>
                        formGroup.Placement == Views.EventFormParts.Scheme.FormPlacement.Primary ||
                        formGroup.RequiredFeatures != Views.EventFormParts.Scheme.FormFeature.None && (profile.Features & formGroup.RequiredFeatures) == formGroup.RequiredFeatures)
                 .ToArray();

            var eventLayout = Views.EventFormParts.Scheme.FormDefinition.CreateLayout(formGroups);
            this.formDefinition = formDefinition;
            this.IsTestTableAvailable = selectedMode.Id == "unitoffice.arrival.from-annual-leave";
            this.EventLayout = eventLayout;
        }
    }
}