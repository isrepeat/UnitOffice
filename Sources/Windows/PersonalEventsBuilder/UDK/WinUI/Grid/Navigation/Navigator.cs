using System;
using System.Linq;
using System.Collections.Generic;

using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Navigation {
    public sealed class Navigator : UDK.WinUI.Navigation.IKeyboardNavigationArea {
        //
        // IKeyboardNavigationArea
        //
        public event EventHandler? CurrentFocusElementChanged;
        public FrameworkElement? CurrentFocusElement => this.Current?.FocusElement;

        public INavigationTarget? Current { get; private set; }

        private bool activating;
        private long? preferredX;
        private long? preferredY;
        private INavigationTarget? lastNavigationTarget;
        private INavigationSurface? currentSurface;
        private readonly Orientation sectionOrientation;
        private readonly IEnumerable<INavigationSurface> surfaces;

        public Navigator(INavigationSurface navigationSurface) : this(new[] { navigationSurface }, Orientation.Vertical) {
        }

        public Navigator(GridComposition gridComposition) : this(gridComposition.Sections.Select(canvas => {
            return canvas.Section;
        }).OfType<INavigationSurface>(), gridComposition.SectionOrientation) {
        }

        private Navigator(IEnumerable<INavigationSurface> surfaces, Orientation sectionOrientation) {
            this.surfaces = surfaces;
            this.sectionOrientation = sectionOrientation;
        }

        //
        // IKeyboardNavigationArea
        //
        public bool FocusArea() {
            if (this.lastNavigationTarget != null && this.TryActivate(this.lastNavigationTarget)) {
                return true;
            }
            foreach (var surface in this.surfaces) {
                foreach (var target in surface.EnumerateNavigationTargets()) {
                    if (!target.GetNavigationBounds().IsEmpty && this.Activate(surface, target, null)) {
                        return true;
                    }
                }
            }
            return false;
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
            var origin = this.Current?.GetNavigationBounds() ?? default;
            long? preferred = horizontal ? this.preferredY : this.preferredX;
            bool canCrossSections = horizontal == (this.sectionOrientation == Orientation.Horizontal);
            int step = forward ? 1 : -1;
            int currentIndex = index;
            INavigationTarget? best = null;
            INavigationSurface? bestSurface = null;
            long bestEntryIndex = 0;
            (long Gap, long Offset, long Index) bestScore = (long.MaxValue, long.MaxValue, long.MaxValue);

            for (; index >= 0 && index < sections.Length; index += step) {
                var surface = sections[index];
                int distance = Math.Abs(index - currentIndex);
                foreach (var target in surface.EnumerateNavigationTargets()) {
                    GridArea area = target.GetNavigationBounds();
                    if (area.IsEmpty || ReferenceEquals(target, this.Current)) {
                        continue;
                    }
                    long start = horizontal ? area.X : area.Y;
                    long end = start + (horizontal ? area.Width : area.Height);
                    long entryIndex = forward ? start : end - 1;
                    long gap = forward ? entryIndex : -entryIndex;
                    if (distance == 0 && !origin.IsEmpty) {
                        long originStart = horizontal ? origin.X : origin.Y;
                        long originEnd = originStart + (horizontal ? origin.Width : origin.Height);
                        if (forward ? end <= originEnd : start >= originStart) {
                            continue;
                        }
                        entryIndex = forward ? Math.Max(start, originEnd) : Math.Min(end, originStart) - 1;
                        gap = forward ? entryIndex - originEnd : originStart - 1 - entryIndex;
                    }

                    long crossStart = horizontal ? area.Y : area.X;
                    long crossEnd = crossStart + (horizontal ? area.Height : area.Width) - 1;
                    long line = preferred ?? crossStart;
                    long offset = Math.Max(0L, Math.Max(crossStart - line, line - crossEnd));
                    if (!surface.AllowsMove(navigationDirection, offset)) {
                        continue;
                    }
                    if (origin.IsEmpty) {
                        return this.Activate(surface, target, horizontal, entryIndex);
                    }
                    var score = (gap, offset, crossStart);
                    if (score.CompareTo(bestScore) < 0) {
                        bestScore = score;
                        bestEntryIndex = entryIndex;
                        bestSurface = surface;
                        best = target;
                    }
                }
                if (!canCrossSections || best != null) {
                    break;
                }
            }
            return best != null && this.Activate(bestSurface!, best, horizontal, bestEntryIndex);
        }

        //
        // API
        //
        public bool HandleKey(VirtualKey key) {
            return this.Current is { } target && this.currentSurface?.HandleKey(target, key) == true;
        }

        public bool HandleCharacter(char character) {
            return this.Current is { } target && this.currentSurface?.HandleCharacter(target, character) == true;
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
            this.lastNavigationTarget = this.Current ?? this.lastNavigationTarget;
            GridArea? bounds = this.Current?.GetNavigationBounds();
            this.preferredX = bounds?.X;
            this.preferredY = bounds?.Y;
            this.CurrentFocusElementChanged?.Invoke(this, EventArgs.Empty);
        }

        //
        // Internal
        //
        private bool Activate(INavigationSurface surface, INavigationTarget nextNavigationTarget, bool? horizontal, long? entryIndex = null) {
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
            this.lastNavigationTarget = nextNavigationTarget;
            GridArea gridArea = nextNavigationTarget.GetNavigationBounds();
            if (horizontal != false || this.preferredX == null) {
                this.preferredX = horizontal == true ? entryIndex ?? gridArea.X : gridArea.X;
            }
            if (horizontal != true || this.preferredY == null) {
                this.preferredY = horizontal == false ? entryIndex ?? gridArea.Y : gridArea.Y;
            }
            this.CurrentFocusElementChanged?.Invoke(this, EventArgs.Empty);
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
    }
}