using System;
using System.Linq;
using System.Collections.Generic;

namespace UDK.WinUI.Grid.Navigation {
    public sealed class Navigator {
        public INavigationTarget? Current { get; private set; }

        private bool activating;
        private long? preferredX;
        private long? preferredY;
        private INavigationSurface? currentSurface;
        private readonly IEnumerable<INavigationSurface> surfaces;

        public Navigator(INavigationSurface navigationSurface) : this(new[] { navigationSurface }) {
        }

        public Navigator(GridComposition gridComposition) : this(gridComposition.Sections.Select(canvas => {
            return canvas.Section;
        }).OfType<INavigationSurface>()) {
        }

        private Navigator(IEnumerable<INavigationSurface> surfaces) {
            this.surfaces = surfaces;
        }

        public bool Move(enums.NavigationDirection navigationDirection) {
            bool horizontal = navigationDirection == enums.NavigationDirection.Left || navigationDirection == enums.NavigationDirection.Right;
            bool forward = navigationDirection == enums.NavigationDirection.Right || navigationDirection == enums.NavigationDirection.Down;
            var sections = this.surfaces.ToArray();
            if (sections.Length == 0) {
                return false;
            }
            int index = Array.IndexOf(sections, this.currentSurface);
            if (index < 0) {
                this.TrackFocus(null);
                index = 0;
            }
            var next = this.FindTarget(sections[index], horizontal, forward);
            if (next != null) {
                return this.Activate(sections[index], next, horizontal);
            }
            if (horizontal) {
                return false;
            }
            int step = forward ? 1 : -1;
            for (index += step; index >= 0 && index < sections.Length; index += step) {
                next = this.FindEntryTarget(sections[index], forward);
                if (next != null) {
                    return this.Activate(sections[index], next, false);
                }
            }
            return false;
        }

        public bool TryActivate(INavigationTarget navigationTarget) {
            var surface = this.FindSurface(navigationTarget);
            return surface != null && this.Activate(surface, navigationTarget, null);
        }

        public void TrackFocus(INavigationTarget? navigationTarget) {
            if (this.activating || ReferenceEquals(this.Current, navigationTarget)) {
                return;
            }
            this.Current?.Deactivate();
            this.currentSurface = navigationTarget == null ? null : this.FindSurface(navigationTarget);
            this.Current = this.currentSurface == null ? null : navigationTarget;
            GridArea? bounds = this.Current?.GetNavigationBounds();
            this.preferredX = bounds?.X;
            this.preferredY = bounds?.Y;
        }

        private bool Activate(INavigationSurface surface, INavigationTarget nextNavigationTarget, bool? horizontal) {
            if (ReferenceEquals(this.Current, nextNavigationTarget)) {
                return true;
            }
            this.activating = true;
            bool activated;
            try {
                activated = nextNavigationTarget.TryActivate();
            } finally {
                this.activating = false;
            }
            if (!activated) {
                return false;
            }

            this.Current?.Deactivate();
            this.currentSurface = surface;
            this.Current = nextNavigationTarget;
            GridArea gridArea = nextNavigationTarget.GetNavigationBounds();
            this.preferredX = horizontal != false || this.preferredX == null ? gridArea.X : Math.Clamp(this.preferredX.Value, gridArea.X, (long)gridArea.X + gridArea.Width - 1);
            this.preferredY = horizontal != true || this.preferredY == null ? gridArea.Y : Math.Clamp(this.preferredY.Value, gridArea.Y, (long)gridArea.Y + gridArea.Height - 1);
            return true;
        }

        private INavigationSurface? FindSurface(INavigationTarget target) {
            foreach (var surface in this.surfaces) {
                if (surface.EnumerateNavigationTargets().Contains(target)) {
                    return surface;
                }
            }
            return null;
        }

        private INavigationTarget? FindEntryTarget(INavigationSurface surface, bool forward) {
            INavigationTarget? best = null;
            (long Edge, long Offset) bestScore = (long.MaxValue, long.MaxValue);
            foreach (var target in surface.EnumerateNavigationTargets()) {
                GridArea area = target.GetNavigationBounds();
                if (area.IsEmpty) {
                    continue;
                }
                long edge = forward ? area.Y : -((long)area.Y + area.Height);
                long column = this.preferredX ?? area.X;
                long offset = Math.Max(0L, Math.Max(area.X - column, column - ((long)area.X + area.Width - 1)));
                if ((edge, offset).CompareTo(bestScore) < 0) {
                    best = target;
                    bestScore = (edge, offset);
                }
            }
            return best;
        }

        private INavigationTarget? FindTarget(INavigationSurface surface, bool horizontal, bool forward) {
            var targets = surface.EnumerateNavigationTargets();
            GridArea currentGridArea = this.Current?.GetNavigationBounds() ?? default;
            long index = horizontal ? this.preferredY ?? currentGridArea.Y : this.preferredX ?? currentGridArea.X;
            long edge = horizontal ? currentGridArea.X : currentGridArea.Y;
            if (forward) {
                edge += horizontal ? currentGridArea.Width : currentGridArea.Height;
            }

            INavigationTarget? bestNavigationTarget = null;
            (long Offset, long Gap) bestScore = (long.MaxValue, long.MaxValue);
            foreach (INavigationTarget navigationTarget in targets) {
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