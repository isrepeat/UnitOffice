using System;
using System.Diagnostics;
using System.ComponentModel;

namespace UDK.WinUI.Operations {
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
        public int TypeId { get; }

        internal ActiveOperation(OperationInfo operationInfo, ActiveOperation? previousOperation, OperationLabels labels) {
            this.StartedAt = previousOperation?.StartedAt ?? Stopwatch.GetTimestamp();
            this.Id = operationInfo.Id;
            this.TypeId = operationInfo.TypeId;
            this.Title = operationInfo.Title;
            this.IsCancellationRequested = operationInfo.CancellationRequested;
            this.CanCancel = operationInfo.Cancellable && !operationInfo.CancellationRequested;
            this.Detail = operationInfo.CancellationRequested ? labels.Cancelling : operationInfo.Detail;
            this.Progress = operationInfo.Progress;
        }

        //
        // Api
        //
        public void UpdateElapsed() {
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Elapsed)));
        }
    }
}