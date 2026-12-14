namespace PersonalEventsBuilder.States {
    public sealed class ActiveOperation {
        public bool CanCancel { get; }
        public bool IsIndeterminate => !this.Progress.HasValue;
        public bool IsCancellationRequested { get; }
        public ulong Id { get; }
        public string Title { get; }
        public string Detail { get; }
        public double Percent => 100 * this.Progress.GetValueOrDefault();
        public string PercentText => this.Progress?.ToString("P0") ?? string.Empty;
        public double? Progress { get; }
        internal WinRt.enums.OperationResource nt_OperationResources { get; }

        internal ActiveOperation(WinRt.OperationInfo nt_operationInfo) {
            this.Id = nt_operationInfo.Id;
            this.nt_OperationResources = nt_operationInfo.Resources;
            this.Title = Localization.UiStrings.st_Get(nt_operationInfo.TitleKey);
            this.IsCancellationRequested = nt_operationInfo.CancellationRequested;
            this.CanCancel = nt_operationInfo.Cancellable && !nt_operationInfo.CancellationRequested;
            this.Detail = nt_operationInfo.CancellationRequested ? Localization.UiStrings.st_Get("Tr_Cancelling") : nt_operationInfo.Detail;
            this.Progress = nt_operationInfo.Progress >= 0 ? nt_operationInfo.Progress : null;
        }
    }
}