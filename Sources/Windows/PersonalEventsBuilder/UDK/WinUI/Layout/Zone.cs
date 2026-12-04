using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Markup;

namespace UDK.WinUI.Layout {
    public enum ZoneDirection {
        Rows,
        Columns
    }

    [ContentProperty(Name = nameof(Items))]
    public sealed class Zone : DependencyObject {
        public bool IsExpanded {
            get => (bool)this.GetValue(st_IsExpandedProperty);
            set => this.SetValue(st_IsExpandedProperty, value);
        }
        public static readonly DependencyProperty st_IsExpandedProperty = DependencyProperty.Register(
            nameof(IsExpanded), typeof(bool), typeof(Zone), new PropertyMetadata(true));

        public bool IsAvailable {
            get => (bool)this.GetValue(st_IsAvailableProperty);
            set => this.SetValue(st_IsAvailableProperty, value);
        }
        public static readonly DependencyProperty st_IsAvailableProperty = DependencyProperty.Register(
            nameof(IsAvailable), typeof(bool), typeof(Zone), new PropertyMetadata(true));

        public IScrollBehavior? ScrollBehavior {
            get => (IScrollBehavior?)this.GetValue(st_ScrollBehaviorProperty);
            set => this.SetValue(st_ScrollBehaviorProperty, value);
        }
        public static readonly DependencyProperty st_ScrollBehaviorProperty = DependencyProperty.Register(
            nameof(ScrollBehavior), typeof(IScrollBehavior), typeof(Zone), new PropertyMetadata(null));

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


        public IList<DependencyObject> Items { get; } = new List<DependencyObject>();

        public Microsoft.UI.Xaml.Controls.StackPanel? NavigationPanel { get; set; }
    }
}