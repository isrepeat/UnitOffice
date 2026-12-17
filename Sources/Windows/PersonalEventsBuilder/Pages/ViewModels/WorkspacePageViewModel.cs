using System.Collections.Generic;
using System.ComponentModel;

using Microsoft.UI.Xaml.Input;

using static PersonalEventsBuilder.Interop.Ex.GridLayoutDataEx;

using FormLayout = UDK.WinUI.Grid.GridLayoutData<PersonalEventsBuilder.WinRt.RegionKey>;

namespace PersonalEventsBuilder.Pages.ViewModels {
    public sealed class WorkspacePageViewModel : INotifyPropertyChanged, UDK.IDisposableBase {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public string SelectedModeId => this.nt_eventBuilder.SelectedMode.Id;
        public FormLayout FormLayoutData { get; private set; }

        private readonly WinRt.EventBuilder nt_eventBuilder;
        private readonly Dictionary<string, FormLayout> modeLayouts;

        public XamlUICommand OnSelectModeCommand { get; }
        public XamlUICommand OnAddDocumentCommand { get; }

        public WorkspacePageViewModel() {
            this.nt_eventBuilder = new WinRt.EventBuilder();

            this.modeLayouts = new Dictionary<string, FormLayout>();
            this.FormLayoutData = this.GetFormLayout();

            this.OnSelectModeCommand = new XamlUICommand();
            this.OnAddDocumentCommand = new XamlUICommand();

            this.OnAddDocumentCommand.ExecuteRequested += this.OnAddDocument;
            this.OnSelectModeCommand.ExecuteRequested += this.OnSelectMode;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.OnSelectModeCommand.ExecuteRequested -= this.OnSelectMode;
            this.OnAddDocumentCommand.ExecuteRequested -= this.OnAddDocument;
            this.modeLayouts.Clear();
        }

        //
        // Internal
        //
        private void OnAddDocument(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            this.FormLayoutData = this.nt_eventBuilder.AddDocument().ex_ToWinUI(this.SelectedModeId);
            this.modeLayouts[this.SelectedModeId] = this.FormLayoutData;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
        }

        private void OnSelectMode(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is string mode && this.SelectedModeId != mode) {
                this.nt_eventBuilder.SelectMode(mode);
                this.FormLayoutData = this.GetFormLayout();
                this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.FormLayoutData)));
            }
        }

        private FormLayout GetFormLayout() {
            var mode = this.SelectedModeId;
            if (!this.modeLayouts.TryGetValue(mode, out var layout)) {
                layout = this.nt_eventBuilder.GetFormLayout().ex_ToWinUI(mode);
                this.modeLayouts.Add(mode, layout);
            }
            return layout;
        }
    }
}