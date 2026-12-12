using System.ComponentModel;

namespace PersonalEventsBuilder.Interop {
    public sealed class FormFieldBinding : INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public string Value {
            get => this.nt_eventBuilder.GetFieldValue(this.mode, this.nt_regionKey);
            set {
                if (this.FormFieldDesc.IsReadOnly || this.Value == value) {
                    return;
                }
                this.nt_eventBuilder.SetFieldValue(this.mode, this.nt_regionKey, value);
                this.Refresh();
            }
        }

        public WinRt.FormFieldDesc FormFieldDesc { get; }

        private readonly string mode;
        private readonly WinRt.RegionKey nt_regionKey;
        private readonly WinRt.EventBuilder nt_eventBuilder;

        internal FormFieldBinding(WinRt.EventBuilder nt_eventBuilder, string mode, WinRt.RegionKey nt_regionKey, WinRt.FormFieldDesc nt_formFieldDesc) {
            this.nt_eventBuilder = nt_eventBuilder;
            this.mode = mode;
            this.nt_regionKey = nt_regionKey;
            this.FormFieldDesc = nt_formFieldDesc;
        }

        internal void Refresh() {
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Value)));
        }
    }
}