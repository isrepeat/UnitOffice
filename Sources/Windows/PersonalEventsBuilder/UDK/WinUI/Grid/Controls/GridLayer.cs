using System;
using System.Collections.Generic;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    internal sealed class GridLayer : UDK.IDisposableBase {
        internal Canvas Surface { get; } = new Canvas();
        internal object LayoutIdentity => this.layout.LayoutIdentity;

        private GridLayoutData layout;

        private RealizedRegion[] realizedRegions = [];
        private Dictionary<object, RealizedRegion> realizedRegionsByIdentity = new();

        internal GridLayer(GridLayoutData layout, DataTemplate? template, DataTemplateSelector? selector) {
            this.layout = layout;
            this.Realize(layout, template, selector);
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.realizedRegionsByIdentity.Clear();
            this.Surface.Children.Clear();
            foreach (UDK.IDisposableBase region in this.realizedRegions) {
                region.Dispose();
            }
            this.realizedRegions = [];
        }

        //
        // Internal
        //
        internal IEnumerable<(GridArea Bounds, FrameworkElement Element)> GetRealizedRegions() {
            for (int index = 0; index < this.realizedRegions.Length; index++) {
                yield return (this.layout.Regions[index].Bounds, this.realizedRegions[index].Element);
            }
        }

        internal void Update(GridLayoutData layout, DataTemplate? template, DataTemplateSelector? selector) {
            if (!Equals(this.LayoutIdentity, layout.LayoutIdentity)) {
                throw new ArgumentException("A grid layer cannot change its identity.", nameof(layout));
            }
            if (!ReferenceEquals(this.layout, layout)) {
                this.Realize(layout, template, selector);
            }
        }

        private void Realize(GridLayoutData layout, DataTemplate? template, DataTemplateSelector? selector) {
            // Resolve identities and templates before changing the visual tree.
            var next = new Dictionary<object, RealizedRegion>();
            var ordered = new RealizedRegion[layout.Regions.Count];
            var retained = new HashSet<RealizedRegion>();
            var created = new List<UDK.IDisposableBase>();
            try {
                for (int index = 0; index < ordered.Length; index++) {
                    var key = layout.GetRegionIdentity(index);
                    var data = layout.Regions[index].Data;
                    var selected = selector?.SelectTemplate(data) ?? template
                        ?? throw new InvalidOperationException("No template for grid region.");
                    if (key != null && next.ContainsKey(key)) {
                        throw new InvalidOperationException("Duplicate region identity in grid layout.");
                    }
                    if (key != null && this.realizedRegionsByIdentity.TryGetValue(key, out var existing) && existing.CanReuse(selected)) {
                        ordered[index] = existing;
                        retained.Add(existing);
                    } else {
                        ordered[index] = new RealizedRegion(selected);
                        created.Add(ordered[index]);
                    }
                    if (key != null) {
                        next.Add(key, ordered[index]);
                    }
                }
            } catch {
                foreach (var region in created) {
                    region.Dispose();
                }
                throw;
            }

            // Release removed regions and incompatible templates.
            var children = this.Surface.Children;
            for (int index = this.realizedRegions.Length - 1; index >= 0; index--) {
                var region = this.realizedRegions[index];
                if (!retained.Contains(region)) {
                    children.RemoveAt(index);
                    ((UDK.IDisposableBase)region).Dispose();
                }
            }

            // Keep visual order and navigation order consistent with the new snapshot.
            for (int index = 0; index < ordered.Length; index++) {
                var region = ordered[index];
                var source = layout.Regions[index];
                region.UpdateData(source.Data);
                if (region.Element is Control control) {
                    control.IsEnabled = source.Presentation.IsEnabled;
                } else {
                    region.Element.IsHitTestVisible = source.Presentation.IsEnabled;
                }
                var element = region.Element;
                if (index < children.Count && ReferenceEquals(children[index], element)) {
                    continue;
                }
                if (retained.Contains(region)) {
                    children.Remove(element);
                }
                children.Insert(index, element);
            }
            this.realizedRegions = ordered;
            this.realizedRegionsByIdentity = next;
            this.layout = layout;
        }
    }
}