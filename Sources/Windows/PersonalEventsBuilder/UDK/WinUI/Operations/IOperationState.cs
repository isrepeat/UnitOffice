using System.ComponentModel;

namespace UDK.WinUI.Operations {
    public interface IOperationState : INotifyPropertyChanged {
        int ActiveCount { get; }
        bool IsBusy { get; }
        bool IsAvailable { get; }
        string Description { get; }
        bool IsCancellationRequested { get; }
        double? Progress { get; }
    }
}