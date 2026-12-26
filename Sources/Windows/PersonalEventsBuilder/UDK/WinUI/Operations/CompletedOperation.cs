using System;

namespace UDK.WinUI.Operations {
    public sealed class CompletedOperation {
        public string Title { get; }
        public string Status { get; }
        public string Duration { get; }

        internal CompletedOperation(ActiveOperation activeOperation, double seconds, bool failed, OperationLabels labels) {
            this.Title = activeOperation.Title;
            this.Status = activeOperation.IsCancellationRequested ? labels.Cancelled : failed ? labels.Failed : labels.Completed;
            this.Duration = TimeSpan.FromSeconds(seconds).ToString(@"hh\:mm\:ss\.fff");
        }
    }
}