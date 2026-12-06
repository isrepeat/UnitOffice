using System.ComponentModel;
using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.States {
    public sealed class WorkspaceContentMode : INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public Visibility DataVisibility => this.ShowPlaceholders ? Visibility.Collapsed : Visibility.Visible;
        public Visibility PlaceholderVisibility => this.ShowPlaceholders ? Visibility.Visible : Visibility.Collapsed;

#if DEBUG
        public Visibility DebugControlsVisibility => Visibility.Visible;
        private bool showGridDebugLayer = true;
#else
        public Visibility DebugControlsVisibility => Visibility.Collapsed;
        private bool showGridDebugLayer;
#endif
        public bool ShowGridDebugLayer {
            get => this.showGridDebugLayer;
            set => Helpers.PropertyChange.st_Set(this, ref this.showGridDebugLayer, value, this.PropertyChanged);
        }

        private bool showPlaceholders;
        public bool ShowPlaceholders {
            get => this.showPlaceholders;
            set {
                if (Helpers.PropertyChange.st_Set(this, ref this.showPlaceholders, value, this.PropertyChanged)) {
                    this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(DataVisibility)));
                    this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(PlaceholderVisibility)));
                }
            }
        }
    }
}