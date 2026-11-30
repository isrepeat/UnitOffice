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
        public int CollapsePriority { get; set; }
        public Style? Style { get; set; }
        public double Thickness { get; set; } = double.NaN;
        public double HitTestSize { get; set; } = double.NaN;
    }

    [ContentProperty(Name = nameof(Items))]
    public sealed class Zone : DependencyObject {
        public bool IsExpanded {
            get => (bool)this.GetValue(IsExpandedProperty);
            set => this.SetValue(IsExpandedProperty, value);
        }
        public static readonly DependencyProperty IsExpandedProperty = DependencyProperty.Register(
            nameof(IsExpanded), typeof(bool), typeof(Zone), new PropertyMetadata(true));

        public bool IsAvailable {
            get => (bool)this.GetValue(IsAvailableProperty);
            set => this.SetValue(IsAvailableProperty, value);
        }
        public static readonly DependencyProperty IsAvailableProperty = DependencyProperty.Register(
            nameof(IsAvailable), typeof(bool), typeof(Zone), new PropertyMetadata(true));

        public bool CanClose { get; set; }

        public bool CanCollapse { get; set; } = true;

        public bool SequentialScroll { get; set; }

        public Style? Style { get; set; }

        public string Title { get; set; } = string.Empty;

        internal bool IsShown => this.IsAvailable && (!this.CanCollapse || this.IsExpanded);

        public double MaxSize { get; set; } = double.PositiveInfinity;

        public double MinSize { get; set; }

        public double Spacing { get; set; } = 5;

        public Brush? Background { get; set; }

        public GridLength Size { get; set; } = new(1, GridUnitType.Star);

        public ZoneDirection Direction { get; set; }

        public FrameworkElement? ContentOverlay { get; set; }

        public IScrollAxisBehavior? HorizontalScrollBehavior { get; set; }

        public IList<DependencyObject> Items { get; } = new List<DependencyObject>();

        public Microsoft.UI.Xaml.Controls.StackPanel? NavigationPanel { get; set; }
    }
}