using System;
using System.Runtime.CompilerServices;

namespace UDK {
    public interface IDisposibleBase : IDisposable {
        internal bool IsDisposed {
            get {
                return st_disposedInstances.TryGetValue(this, out _);
            }
        }

        private static readonly object st_disposedMarker = new object();
        private static readonly ConditionalWeakTable<IDisposibleBase, object> st_disposedInstances = new ConditionalWeakTable<IDisposibleBase, object>();

        //
        // IDisposable
        //
        void IDisposable.Dispose() {
            if (st_disposedInstances.TryAdd(this, st_disposedMarker)) {
                this.DisposeCore();
            }
        }

        protected virtual void DisposeCore() { }
    }
}