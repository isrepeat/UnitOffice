using System;

using Microsoft.UI.Xaml;

namespace UDK.WinUI.Grid.Controls {
    internal sealed class RealizedRegion : UDK.IDisposableBase {
        internal FrameworkElement Element { get; }

        private readonly DataTemplate dataTemplate;

        internal RealizedRegion(DataTemplate dataTemplate) {
            this.dataTemplate = dataTemplate;
            this.Element = dataTemplate.LoadContent() as FrameworkElement
                ?? throw new InvalidOperationException("RegionTemplate must create a FrameworkElement.");
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            (this.Element as IDisposable)?.Dispose();
        }

        //
        // Internal
        //
        internal bool CanReuse(DataTemplate dataTemplate) {
            return ReferenceEquals(this.dataTemplate, dataTemplate);
        }

        internal void UpdateData(object? data) {
            if (data == null || !ReferenceEquals(this.Element.DataContext, data)) {
                this.Element.DataContext = data;
            }
        }
    }
}