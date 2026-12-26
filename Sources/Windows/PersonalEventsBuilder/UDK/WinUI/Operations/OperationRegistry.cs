using System;
using System.Linq;
using System.Collections.Generic;
using System.Collections.ObjectModel;

namespace UDK.WinUI.Operations {
    public sealed class OperationRegistry {
        private readonly OperationLabels labels;
        private readonly Action<ulong> cancel;
        private readonly Dictionary<int, OperationState> states = new();
        private readonly ObservableCollection<CompletedOperation> history = new();

        public OperationState GlobalState { get; }
        public ReadOnlyObservableCollection<CompletedOperation> History { get; }

        public OperationRegistry(OperationLabels labels, Action<ulong> cancel) {
            this.labels = labels;
            this.cancel = cancel;
            this.GlobalState = new OperationState(labels);
            this.History = new ReadOnlyObservableCollection<CompletedOperation>(this.history);
        }

        public OperationState GetState(int typeId) {
            if (!this.states.TryGetValue(typeId, out var state)) {
                state = new OperationState(this.labels);
                this.states.Add(typeId, state);
                this.UpdateState(typeId, state);
            }
            return state;
        }

        public void Cancel(ulong id) {
            if (this.GlobalState.ActiveOperations.Any(operation => operation.Id == id && operation.CanCancel)) {
                this.cancel(id);
            }
        }

        public void CancelAll() => this.Cancel(this.GlobalState);

        public void Cancel(OperationState state) {
            foreach (var operation in state.ActiveOperations) {
                if (operation.CanCancel) {
                    this.cancel(operation.Id);
                }
            }
        }

        // Источник уведомляет синхронно при каждом изменении и завершении операции.
        public void Update(IEnumerable<OperationInfo> operations, double lastDuration, bool lastFailed) {
            var previous = this.GlobalState.ActiveOperations.ToDictionary(operation => operation.Id);
            var active = operations.Select(info => {
                previous.Remove(info.Id, out var existing);
                return new ActiveOperation(info, existing, this.labels);
            }).ToArray();

            // В истории остаются последние 20 завершённых операций сеанса.
            foreach (var operation in previous.Values) {
                this.history.Insert(0, new CompletedOperation(operation, lastDuration, lastFailed, this.labels));
                if (this.history.Count > 20) {
                    this.history.RemoveAt(this.history.Count - 1);
                }
            }

            this.GlobalState.Update(active);
            foreach (var (typeId, state) in this.states) {
                this.UpdateState(typeId, state);
            }
        }

        private void UpdateState(int typeId, OperationState state) {
            state.Update(this.GlobalState.ActiveOperations.Where(operation => operation.TypeId == typeId).ToArray());
        }
    }
}