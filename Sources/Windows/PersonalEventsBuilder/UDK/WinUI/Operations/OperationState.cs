using System;
using System.Linq;
using System.ComponentModel;
using System.Collections.Generic;

namespace UDK.WinUI.Operations {
    public sealed class OperationState : IOperationState {
        private readonly OperationLabels labels;

        //
        // IOperationState
        //
        public int ActiveCount => this.ActiveOperations.Count;
        public bool IsBusy => this.ActiveCount != 0;
        public bool IsAvailable => !this.IsBusy;
        public bool IsCancellationRequested => this.IsBusy && this.ActiveOperations.All(activeOperation => {
            return activeOperation.IsCancellationRequested;
        });

        public string Description {
            get {
                if (this.IsCancellationRequested) {
                    return this.labels.Cancelling;
                }
                if (this.ActiveCount == 1) {
                    return this.ActiveOperations[0].Title;
                }
                return this.labels.Active;
            }
        }

        public double? Progress => this.ActiveCount == 1 ? this.ActiveOperations[0].Progress : null;

        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public bool CanCancel => this.ActiveOperations.Any(activeOperation => {
            return activeOperation.CanCancel;
        });
        public IReadOnlyList<ActiveOperation> ActiveOperations { get; private set; }

        internal OperationState(OperationLabels labels) {
            this.labels = labels;
            this.ActiveOperations = Array.Empty<ActiveOperation>();
        }

        internal void Update(ActiveOperation[] activeOperations) {
            this.ActiveOperations = activeOperations;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(string.Empty));
        }
    }
}