using System;
using System.IO;
using System.ComponentModel;

using Microsoft.UI.Xaml.Input;

namespace PersonalEventsBuilder.Model {
    public sealed class WordPreviewModel : INotifyPropertyChanged, UDK.IDisposableBase {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public bool HasPreview { get; private set; }
        public string PreviewText { get; private set; }

        private long revision;
        private readonly WinRt.EventBuilder nt_eventBuilder;

        public XamlUICommand OnReloadCommand { get; }

        public WordPreviewModel(WinRt.EventBuilder nt_eventBuilder) {
            this.nt_eventBuilder = nt_eventBuilder;
            this.PreviewText = string.Empty;
            this.OnReloadCommand = new XamlUICommand {
                Label = Localization.UiStrings.st_Get("Tr_ReloadTemplate"),
            };
            this.OnReloadCommand.ExecuteRequested += this.OnReload;
            this.nt_eventBuilder.PreviewChanged += this.OnPreviewChanged;
            this.UpdatePreview();
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.nt_eventBuilder.PreviewChanged -= this.OnPreviewChanged;
            this.OnReloadCommand.ExecuteRequested -= this.OnReload;
            this.CancelPreview();
        }

        //
        // Internal
        //
        private void OnReload(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (this.HasPreview) {
                this.Refresh(true);
            }
        }

        private void OnPreviewChanged(object? sender, object args) {
            this.UpdatePreview();
        }

        private void UpdatePreview() {
            var hasPreview = this.nt_eventBuilder.HasPreview;
            if (this.HasPreview != hasPreview) {
                this.HasPreview = hasPreview;
                this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.HasPreview)));
            }
            if (hasPreview) {
                this.Refresh(false);
            } else {
                this.CancelPreview();
                this.SetText(Localization.UiStrings.st_Get("Tr_NoPreviewTemplate"));
            }
        }

        private void CancelPreview() {
            ++this.revision;
            var operations = States.AppData.st_AppSessionState.Operations;
            operations.Registry.Cancel(operations.GetState(WinRt.enums.OperationType.RenderPreview));
        }

        private async void Refresh(bool reload) {
            this.CancelPreview();
            var request = this.revision;
            string text;
            try {
                text = await this.nt_eventBuilder.RenderPreviewAsync(Path.Combine(AppContext.BaseDirectory, "Templates"), reload);
            } catch (OperationCanceledException) {
                return;
            } catch (Exception exception) {
                text = Localization.UiStrings.st_Get("Tr_PreviewError") + Environment.NewLine + exception.Message;
            }
            if (request == this.revision && !((UDK.IDisposableBase)this).IsDisposed) {
                this.SetText(text);
            }
        }

        private void SetText(string text) {
            this.PreviewText = text;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.PreviewText)));
        }
    }
}