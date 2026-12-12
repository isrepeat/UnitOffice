using System.Collections.Generic;

namespace UDK.WinUI.Grid {
    public class GridLayoutData {
        public object LayoutIdentity { get; }
        public GridArea GridBounds { get; }
        public GridArea ContentBounds { get; }
        public IReadOnlyList<GridRegion> Regions { get; }

        public GridLayoutData(GridArea gridBounds, GridArea contentBounds, IReadOnlyList<GridRegion> regions, object? layoutIdentity = null) {
            this.LayoutIdentity = layoutIdentity ?? this;
            this.GridBounds = gridBounds;
            this.ContentBounds = contentBounds;
            this.Regions = regions;
        }

        public virtual object? GetRegionIdentity(int index) => null;
    }

    public sealed class GridLayoutData<TKey> : GridLayoutData, ILookupScope where TKey : struct {
        private readonly IReadOnlyList<TKey?>? regionKeys;
        private readonly System.Func<object, object, object?>? findChild;

        public override object? GetRegionIdentity(int index) => this.GetRegionKey(index);

        public TKey? GetRegionKey(int index) {
            return this.regionKeys?[index];
        }

        public object? Find(object key) {
            return key is TKey regionKey ? this.FindRegion(regionKey) : null;
        }

        public object? FindPath(TKey firstKey, params object[] remainingKeys) {
            object? current = this.FindRegion(firstKey);
            foreach (object key in remainingKeys) {
                while (current is GridRegion region) {
                    current = region.Data;
                }
                if (current is null) {
                    return null;
                }
                current = current is ILookupScope scope ? scope.Find(key) : this.findChild?.Invoke(current, key);
            }
            return current;
        }

        public GridRegion? FindRegion(TKey key) {
            for (int index = 0; index < this.Regions.Count; index++) {
                if (this.GetRegionKey(index) is TKey stored && EqualityComparer<TKey>.Default.Equals(stored, key)) {
                    return this.Regions[index];
                }
            }
            return null;
        }

        public GridLayoutData(
            GridArea gridBounds,
            GridArea contentBounds,
            IReadOnlyList<GridRegion> regions,
            IReadOnlyList<TKey?>? regionKeys = null,
            System.Func<object, object, object?>? findChild = null,
            object? layoutIdentity = null
        ) : base(gridBounds, contentBounds, regions, layoutIdentity) {
            if (regionKeys != null && regionKeys.Count != regions.Count) {
                throw new System.ArgumentException("Each region must have a corresponding key slot.", nameof(regionKeys));
            }
            this.regionKeys = regionKeys;
            this.findChild = findChild;
        }
    }
}