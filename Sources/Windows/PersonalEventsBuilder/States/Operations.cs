using System;
using System.Linq;


namespace PersonalEventsBuilder.States {
    internal sealed class Operations : UDK.IDisposableBase {
        internal WinRt.Udk.Operations.OperationManager nt_OperationManager { get; } = new();
        internal UDK.WinUI.Operations.OperationRegistry Registry { get; }

        public Operations() {
            var labels = new UDK.WinUI.Operations.OperationLabels(
                Localization.UiStrings.st_Get("Tr_OperationsTitle"),
                Localization.UiStrings.st_Get("Tr_Cancelling"),
                Localization.UiStrings.st_Get("Tr_OperationCompleted"),
                Localization.UiStrings.st_Get("Tr_OperationCancelled"),
                Localization.UiStrings.st_Get("Tr_OperationFailed")
            );
            this.Registry = new UDK.WinUI.Operations.OperationRegistry(labels, this.nt_OperationManager.CancelOperation);
            this.nt_OperationManager.Changed += this.OnChanged;
        }

        void UDK.IDisposableBase.DisposeCore() {
            this.nt_OperationManager.Changed -= this.OnChanged;
            this.Registry.CancelAll();
        }

        internal UDK.WinUI.Operations.OperationState GetState(WinRt.enums.OperationType nt_operationType) {
            return this.Registry.GetState((int)nt_operationType);
        }

        private void OnChanged(object? sender, object args) {
            try {
                var active = this.nt_OperationManager.GetActiveOperations() ?? Array.Empty<WinRt.Udk.Operations.OperationInfo>();
                this.Registry.Update(active.Select(st_ToOperationInfo), this.nt_OperationManager.LastDuration, this.nt_OperationManager.LastFailed);
            } catch (Exception exception) {
                App.st_LogError(exception);
            }
        }

        private static UDK.WinUI.Operations.OperationInfo st_ToOperationInfo(WinRt.Udk.Operations.OperationInfo nt_info) {
            var titleKey = ((WinRt.enums.OperationType)nt_info.OperationTypeId) switch {
                WinRt.enums.OperationType.RenderPreview => "Tr_RenderPreview",
                WinRt.enums.OperationType.SearchCandidates => "Tr_SearchCandidates",
                WinRt.enums.OperationType.LoadSources => "Tr_LoadSources",
                _ => "Tr_OperationsTitle",
            };
            return new UDK.WinUI.Operations.OperationInfo(
                nt_info.Id,
                nt_info.OperationTypeId,
                Localization.UiStrings.st_Get(titleKey),
                nt_info.Detail,
                nt_info.Cancellable,
                nt_info.CancellationRequested,
                nt_info.Progress >= 0 ? nt_info.Progress : null
            );
        }
    }
}