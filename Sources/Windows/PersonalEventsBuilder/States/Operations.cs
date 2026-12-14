using System;
using System.Linq;
using System.Collections.Generic;
using System.Collections.ObjectModel;

namespace PersonalEventsBuilder.States {
    internal sealed class Operations : UDK.IDisposableBase {
        internal ObservableCollection<CompletedOperation> CompletedOperations { get; }
        internal OperationState GlobalOperationState { get; }
        internal WinRt.OperationManager nt_OperationManager { get; }

        private readonly Dictionary<WinRt.enums.OperationType, OperationState> operationStatesByType;

        internal Operations() {
            this.CompletedOperations = new ObservableCollection<CompletedOperation>();
            this.nt_OperationManager = new WinRt.OperationManager();
            this.GlobalOperationState = new OperationState();
            this.operationStatesByType = new Dictionary<WinRt.enums.OperationType, OperationState>();

            this.nt_OperationManager.Changed += this.OnChanged;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.nt_OperationManager.Changed -= this.OnChanged;
            this.CancelAll();
        }

        //
        // Internal
        //
        internal OperationState GetOperationState(WinRt.enums.OperationType nt_operationType) {
            if (!this.operationStatesByType.TryGetValue(nt_operationType, out var operationState)) {
                operationState = new OperationState();
                this.operationStatesByType.Add(nt_operationType, operationState);
                this.UpdateOperationState(nt_operationType, operationState);
            }
            return operationState;
        }

        internal void CancelAll() {
            foreach (var activeOperation in this.GlobalOperationState.ActiveOperations) {
                if (activeOperation.CanCancel) {
                    this.nt_OperationManager.CancelOperation(activeOperation.Id);
                }
            }
        }

        private void OnChanged(object? sender, object args) {
            try {
                this.RefreshOperationStates();
            } catch (Exception exception) {
                App.st_LogError(exception);
            }
        }

        private void RefreshOperationStates() {
            var previousOperations = this.GlobalOperationState.ActiveOperations.ToDictionary(activeOperation => activeOperation.Id);

            // Пустой массив структур WinRT может проецироваться в null.
            var activeOperations = this.nt_OperationManager.GetActiveOperations()?.Select(nt_operationInfo => {
                previousOperations.Remove(nt_operationInfo.Id, out var previousOperation);
                return new ActiveOperation(nt_operationInfo, previousOperation);
            }).ToArray() ?? Array.Empty<ActiveOperation>();

            // Core синхронно уведомляет о завершении каждой отдельной области операции.
            foreach (var activeOperation in previousOperations.Values) {
                this.CompletedOperations.Insert(0, new CompletedOperation(
                    activeOperation,
                    this.nt_OperationManager.LastDuration,
                    this.nt_OperationManager.LastFailed
                ));
                if (this.CompletedOperations.Count > 20) {
                    this.CompletedOperations.RemoveAt(this.CompletedOperations.Count - 1);
                }
            }
            this.GlobalOperationState.Update(activeOperations);
            foreach (var (nt_operationType, operationState) in this.operationStatesByType) {
                this.UpdateOperationState(nt_operationType, operationState);
            }
        }

        private void UpdateOperationState(WinRt.enums.OperationType nt_operationType, OperationState operationState) {
            operationState.Update(this.GlobalOperationState.ActiveOperations.Where(activeOperation => {
                // Вытесненная операция остаётся в общей панели до фактического завершения.
                return activeOperation.nt_OperationType == nt_operationType;
            }).ToArray());
        }
    }
}