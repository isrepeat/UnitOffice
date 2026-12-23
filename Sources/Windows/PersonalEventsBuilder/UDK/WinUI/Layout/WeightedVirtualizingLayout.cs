using System;
using System.Collections.Generic;

using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Layout {
    // Размер области задаёт внешняя сетка. По вертикали создаём только нужные строки,
    // по горизонтали сохраняем все столбцы для навигации внутри строки.
    public sealed class WeightedVirtualizingLayout : VirtualizingLayout {
        public Orientation Orientation { get; set; }

        private int activeIndex;
        private readonly List<(UIElement Element, Rect Bounds)> realizedTracks;

        public WeightedVirtualizingLayout() {
            this.Orientation = Orientation.Vertical;
            this.activeIndex = -1;
            this.realizedTracks = new List<(UIElement Element, Rect Bounds)>();
        }

        public void SetActiveIndex(int index) {
            if (this.activeIndex != index) {
                this.activeIndex = index;
                this.InvalidateMeasure();
            }
        }

        protected override Size MeasureOverride(VirtualizingLayoutContext context, Size availableSize) {
            // Геометрию всей области вычисляем по данным без создания контролов.
            this.realizedTracks.Clear();
            int totalUnits = 0;
            for (int index = 0; index < context.ItemCount; index++) {
                var track = (IWeightedTrack)context.GetItemAt(index);
                totalUnits = (track.Offset ?? totalUnits) + track.Units;
            }
            bool horizontal = this.Orientation == Orientation.Horizontal;
            double step = (horizontal ? availableSize.Width : availableSize.Height) / Math.Max(1, totalUnits);
            var viewport = context.RealizationRect;
            int start = 0;

            // Крайние строки обеспечивают вход с обеих сторон, соседние — переход стрелками.
            for (int index = 0; index < context.ItemCount; index++) {
                var track = (IWeightedTrack)context.GetItemAt(index);
                start = track.Offset ?? start;
                var bounds = horizontal
                    ? new Rect(start * step, 0, track.Units * step, availableSize.Height)
                    : new Rect(0, start * step, availableSize.Width, track.Units * step);
                start += track.Units;
                bool pinned = index == 0 || index == context.ItemCount - 1 || Math.Abs(index - this.activeIndex) <= 1;
                if (!horizontal && !pinned && (bounds.Bottom < viewport.Top - step || bounds.Top > viewport.Bottom + step)) {
                    continue;
                }

                // После замены ItemsSource контейнер с тем же индексом может хранить прежние данные.
                var element = context.GetOrCreateElementAt(index);
                if (element is FrameworkElement frameworkElement && !ReferenceEquals(frameworkElement.DataContext, track)) {
                    frameworkElement.DataContext = track;
                }
                element.Measure(new Size(bounds.Width, bounds.Height));
                this.realizedTracks.Add((element, bounds));
            }
            return availableSize;
        }

        protected override Size ArrangeOverride(VirtualizingLayoutContext context, Size finalSize) {
            foreach (var (element, bounds) in this.realizedTracks) {
                element.Arrange(bounds);
            }
            return finalSize;
        }
    }
}