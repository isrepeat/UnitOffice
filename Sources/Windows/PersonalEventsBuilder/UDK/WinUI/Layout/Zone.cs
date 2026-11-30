using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Markup;

namespace UDK.WinUI.Layout {
    public enum ZoneDirection {
        Rows,
        Columns
    }

    public sealed class Splitter : DependencyObject {
        public double Thickness { get; set; } = double.NaN;
        public double HitTestSize { get; set; } = double.NaN;
        public int CollapsePriority { get; set; }
        public Style? Style { get; set; }
    }

    [ContentProperty(Name = nameof(Items))]
    public sealed class Zone : DependencyObject {
        public bool IsExpanded {
            get => (bool)this.GetValue(IsExpandedProperty);
            set => this.SetValue(IsExpandedProperty, value);
        }
        public static readonly DependencyProperty IsExpandedProperty = DependencyProperty.Register(
            nameof(IsExpanded), typeof(bool), typeof(Zone), new PropertyMetadata(true));

        public bool SequentialScroll { get; set; }

        public Style? Style { get; set; }

        public string Title { get; set; } = string.Empty;

        public double MaxSize { get; set; } = double.PositiveInfinity;

        public double MinSize { get; set; }

        public double Spacing { get; set; } = 5;

        public Brush? Background { get; set; }

        public GridLength Size { get; set; } = new(1, GridUnitType.Star);

        public ZoneDirection Direction { get; set; }

        public FrameworkElement? ContentOverlay { get; set; }

        public IScrollAxisBehavior? HorizontalScrollBehavior { get; set; }

        public IList<DependencyObject> Items { get; } = new List<DependencyObject>();
    }
}