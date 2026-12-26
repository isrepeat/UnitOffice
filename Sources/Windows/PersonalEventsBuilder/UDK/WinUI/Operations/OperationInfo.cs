namespace UDK.WinUI.Operations {
    public readonly record struct OperationInfo(
        ulong Id,
        int TypeId,
        string Title,
        string Detail,
        bool Cancellable,
        bool CancellationRequested,
        double? Progress
    );
}