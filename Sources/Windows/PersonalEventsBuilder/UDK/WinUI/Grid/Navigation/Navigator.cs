using System;

namespace UDK.WinUI.Grid.Navigation {
    public sealed class Navigator {
        public INavigationTarget? Current { get; private set; }

        private long? preferredX;
        private long? preferredY;
        private readonly INavigationSurface navigationSurface;

        public Navigator(INavigationSurface navigationSurface) {
            this.navigationSurface = navigationSurface;
        }

        public bool Move(enums.NavigationDirection navigationDirection) {
            bool horizontal = navigationDirection == enums.NavigationDirection.Left || navigationDirection == enums.NavigationDirection.Right;
            bool forward = navigationDirection == enums.NavigationDirection.Right || navigationDirection == enums.NavigationDirection.Down;
            INavigationTarget? nextNavigationTarget = this.FindTarget(horizontal, forward);
            if (nextNavigationTarget == null || !nextNavigationTarget.TryActivate()) {
                return false;
            }

            this.Current?.Deactivate();
            this.Current = nextNavigationTarget;
            GridArea gridArea = nextNavigationTarget.GetNavigationBounds();
            this.preferredX = horizontal || this.preferredX == null ? gridArea.X : Math.Clamp(this.preferredX.Value, gridArea.X, (long)gridArea.X + gridArea.Width - 1);
            this.preferredY = !horizontal || this.preferredY == null ? gridArea.Y : Math.Clamp(this.preferredY.Value, gridArea.Y, (long)gridArea.Y + gridArea.Height - 1);
            return true;
        }

        private INavigationTarget? FindTarget(bool horizontal, bool forward) {
            GridArea currentGridArea = this.Current?.GetNavigationBounds() ?? default;
            long index = horizontal ? this.preferredY ?? currentGridArea.Y : this.preferredX ?? currentGridArea.X;
            long edge = horizontal ? currentGridArea.X : currentGridArea.Y;
            if (forward) {
                edge += horizontal ? currentGridArea.Width : currentGridArea.Height;
            }

            INavigationTarget? bestNavigationTarget = null;
            (long Offset, long Gap) bestScore = (long.MaxValue, long.MaxValue);
            foreach (INavigationTarget navigationTarget in this.navigationSurface.Targets) {
                GridArea gridArea = navigationTarget.GetNavigationBounds();
                if (gridArea.IsEmpty || ReferenceEquals(navigationTarget, this.Current)) {
                    continue;
                }
                if (currentGridArea.IsEmpty) {
                    return navigationTarget;
                }

                long start = horizontal ? gridArea.X : gridArea.Y;
                long end = start + (horizontal ? gridArea.Width : gridArea.Height);
                long gap = forward ? start - edge : edge - end;
                if (gap < 0) {
                    continue;
                }

                long crossStart = horizontal ? gridArea.Y : gridArea.X;
                long crossEnd = crossStart + (horizontal ? gridArea.Height : gridArea.Width) - 1;
                long offset = Math.Max(0L, Math.Max(crossStart - index, index - crossEnd));
                if ((offset, gap).CompareTo(bestScore) < 0) {
                    bestScore = (offset, gap);
                    bestNavigationTarget = navigationTarget;
                }
            }
            return bestNavigationTarget;
        }
    }
}