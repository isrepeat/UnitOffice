using System;
using System.Linq;
using System.Collections.Generic;

namespace PersonalEventsBuilder.States {
    internal sealed class Operations : UDK.IDisposableBase {
        internal OperationState GlobalOperationState { get; }
        internal WinRt.OperationManager nt_OperationManager { get; }

        private readonly Dictionary<WinRt.enums.OperationResource, OperationState> operationStatesByResource;

        internal Operations() {
            this.nt_OperationManager = new WinRt.OperationManager();
            this.GlobalOperationState = new OperationState();
            this.operationStatesByResource = new Dictionary<WinRt.enums.OperationResource, OperationState>();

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
        internal OperationState GetOperationState(WinRt.enums.OperationResource nt_operationResource) {
            if (!this.operationStatesByResource.TryGetValue(nt_operationResource, out var operationState)) {
                operationState = new OperationState();
                this.operationStatesByResource.Add(nt_operationResource, operationState);
                this.UpdateResourceOperationState(nt_operationResource, operationState);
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
            // Пустой массив структур WinRT может проецироваться в null.
            var activeOperations = this.nt_OperationManager.GetActiveOperations()?.Select(nt_operationInfo => {
                return new ActiveOperation(nt_operationInfo);
            }).ToArray() ?? Array.Empty<ActiveOperation>();
            this.GlobalOperationState.Update(activeOperations);
            foreach (var (nt_operationResource, operationState) in this.operationStatesByResource) {
                this.UpdateResourceOperationState(nt_operationResource, operationState);
            }
        }

        private void UpdateResourceOperationState(WinRt.enums.OperationResource nt_operationResource, OperationState operationState) {
            operationState.Update(this.GlobalOperationState.ActiveOperations.Where(activeOperation => {
                return (activeOperation.nt_OperationResources & nt_operationResource) != 0;
            }).ToArray());
        }
    }
}