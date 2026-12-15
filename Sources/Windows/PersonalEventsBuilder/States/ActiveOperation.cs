using System;
using System.Diagnostics;
using System.ComponentModel;

namespace PersonalEventsBuilder.States {
    public sealed class CompletedOperation {
        public string Title { get; }
        public string Status { get; }
        public string Duration { get; }

        public CompletedOperation(ActiveOperation activeOperation, double seconds, bool failed) {
            this.Title = activeOperation.Title;
            var statusKey = failed ? "Tr_OperationFailed" : "Tr_OperationCompleted";
            if (activeOperation.IsCancellationRequested) {
                statusKey = "Tr_OperationCancelled";
            }
            this.Status = Localization.UiStrings.st_Get(statusKey);
            this.Duration = TimeSpan.FromSeconds(seconds).ToString(@"hh\:mm\:ss\.fff");
        }
    }

    public sealed class ActiveOperation : INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public bool CanCancel { get; }
        public long StartedAt { get; }
        public bool IsIndeterminate => !this.Progress.HasValue;
        public bool IsCancellationRequested { get; }
        public ulong Id { get; }
        public string Title { get; }
        public string Detail { get; }
        public string Elapsed => Stopwatch.GetElapsedTime(this.StartedAt).ToString(@"hh\:mm\:ss\.f");
        public double Percent => 100 * this.Progress.GetValueOrDefault();
        public string PercentText => this.Progress?.ToString("P0") ?? string.Empty;
        public double? Progress { get; }
        public WinRt.enums.OperationType nt_OperationType { get; }

        public ActiveOperation(WinRt.OperationInfo nt_operationInfo, ActiveOperation? previousOperation) {
            this.StartedAt = previousOperation?.StartedAt ?? Stopwatch.GetTimestamp();
            this.Id = nt_operationInfo.Id;
            this.nt_OperationType = nt_operationInfo.OperationType;
            this.Title = Localization.UiStrings.st_Get(this.nt_OperationType switch {
                WinRt.enums.OperationType.SearchCandidates => "Tr_SearchCandidates",
                WinRt.enums.OperationType.LoadSources => "Tr_LoadSources",
                WinRt.enums.OperationType.RenderPreview => "Tr_RenderPreview",
                _ => "Tr_OperationsTitle",
            });
            this.IsCancellationRequested = nt_operationInfo.CancellationRequested;
            this.CanCancel = nt_operationInfo.Cancellable && !nt_operationInfo.CancellationRequested;
            this.Detail = nt_operationInfo.CancellationRequested ? Localization.UiStrings.st_Get("Tr_Cancelling") : nt_operationInfo.Detail;
            this.Progress = nt_operationInfo.Progress >= 0 ? nt_operationInfo.Progress : null;
        }

        //
        // Api
        //
        public void UpdateElapsed() {
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Elapsed)));
        }
    }
}