using System;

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
}