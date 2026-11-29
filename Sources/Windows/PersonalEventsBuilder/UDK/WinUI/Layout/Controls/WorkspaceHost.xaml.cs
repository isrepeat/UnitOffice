using System;
using System.Linq;
using System.Collections.Generic;
using System.Diagnostics;
using Windows.Foundation;
using Windows.UI.ViewManagement;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Markup;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;

using XamlGrid = Microsoft.UI.Xaml.Controls.Grid;

namespace UDK.WinUI.Layout.Controls {
    [ContentProperty(Name = nameof(Root))]
    public sealed partial class WorkspaceHost : UserControl {
        public Zone? Root { get; set; }

        public WorkspaceHost() {
            this.InitializeComponent();
            this.Loaded += (_, _) => {
                if (this.ZonePresenter.Child is null && this.Root is { } root) {
                    this.ZonePresenter.Child = this.Build(root);
                }
            };
        }

        private FrameworkElement Build(Zone zone) {
            if (zone.Style is { } || zone.Background is { } || zone.Items.Count == 1 && zone.Items[0] is FrameworkElement) {
                var border = this.CreateElement<Border>("ZoneFrame");
                if (zone.Style is { } style) {
                    border.Style = style;
                }
                if (zone.Background is { } background) {
                    border.Background = background;
                }
                border.Child = this.BuildContent(zone);
                return border;
            }
            return this.BuildContent(zone);
        }

        private FrameworkElement BuildContent(Zone zone) {
            if (zone.Items.Count == 1 && zone.Items[0] is FrameworkElement content) {
                return content;
            }

            var grid = this.CreateElement<XamlGrid>("ZoneGrid");
            var columns = zone.Direction == ZoneDirection.Columns;
            bool scrollingRows = zone.SequentialScroll && !columns;
            Splitter? pending = null;
            var sections = new List<(Zone Zone, int Track)>();
            var priorities = new Dictionary<int, int>();
            foreach (var item in zone.Items) {
                if (item is Splitter splitter) {
                    if (grid.Children.Count == 0 || pending is not null) {
                        throw new InvalidOperationException("A splitter must be placed between two zones.");
                    }
                    pending = splitter;
                    continue;
                }
                if (item is not Zone child) {
                    throw new InvalidOperationException("A zone accepts child zones or a single view.");
                }

                int index = grid.Children.Count;
                if (index > 0) {
                    AddTrack(grid, columns, new GridLength(zone.Spacing), 0, double.PositiveInfinity);
                    FrameworkElement separator;
                    if (pending is null) {
                        separator = this.CreateElement<Border>("Gap");
                    } else {
                        priorities[index] = pending.CollapsePriority;
                        var thumb = this.CreateSplitter(grid, columns, index, sections, scrollingRows);
                        if (pending.Style is { } style) {
                            thumb.Style = style;
                        }
                        separator = thumb;
                        pending = null;
                    }
                    Place(grid, separator, columns, index++);
                }

                AddTrack(grid, columns, child.Size, child.MinSize, child.MaxSize);
                sections.Add((child, index));
                if (scrollingRows) {
                    Place(grid, new Border { Child = this.Build(child) }, false, index);
                } else {
                    Place(grid, this.Build(child), columns, index);
                }
            }
            if (pending is not null) {
                throw new InvalidOperationException("A splitter must be followed by a zone.");
            }
            if (zone.ContentOverlay is { } overlay) {
                XamlGrid.SetColumnSpan(overlay, Math.Max(1, grid.ColumnDefinitions.Count));
                XamlGrid.SetRowSpan(overlay, Math.Max(1, grid.RowDefinitions.Count));
                grid.Children.Add(overlay);
            }
            if (!scrollingRows || sections.Count == 0) {
                return grid;
            }
            var separators = new SectionSeparators(grid, sections, priorities, zone.Spacing);
            foreach (var (section, track) in sections) {
                new SectionExpansion(section, (Border)grid.Children[track], grid.RowDefinitions[track], separators.Update);
            }
            return CreateScrollingRows(grid, sections, zone.HorizontalScrollBehavior);
        }

        private FrameworkElement CreateScrollingRows(XamlGrid grid, List<(Zone Zone, int Track)> sections, IScrollAxisBehavior? horizontalBehavior) {
            var container = this.CreateElement<XamlGrid>("ScrollingRows");
            var viewer = (ScrollViewer)container.Children[0];
            var headers = (StackPanel)container.Children[1];
            viewer.Content = grid;
            if (horizontalBehavior is not null) {
                viewer.HorizontalScrollMode = ScrollMode.Disabled;
                viewer.HorizontalScrollBarVisibility = ScrollBarVisibility.Disabled;
                var context = new ScrollAxisContext((ScrollBar)container.Children[2], grid, container);
                IDisposable? connection = null;
                container.Loaded += (_, _) => connection ??= horizontalBehavior.Attach(context);
                container.Unloaded += (_, _) => {
                    connection?.Dispose();
                    connection = null;
                };
            }
            var sectionHeaders = new SectionHeaders(grid, viewer, headers, sections, horizontalBehavior is not null);
            foreach (var (zone, _) in sections) {
                var button = this.CreateElement<Button>("SectionHeader");
                button.Content = zone.Title;
                sectionHeaders.Add(button);
            }
            return container;
        }

        private static void AddTrack(XamlGrid grid, bool columns, GridLength size, double min, double max) {
            if (columns) {
                grid.ColumnDefinitions.Add(new ColumnDefinition { Width = size, MinWidth = min, MaxWidth = max });
            } else {
                grid.RowDefinitions.Add(new RowDefinition { Height = size, MinHeight = min, MaxHeight = max });
            }
        }

        private static void Place(XamlGrid grid, FrameworkElement element, bool columns, int index) {
            if (columns) {
                XamlGrid.SetColumn(element, index);
            } else {
                XamlGrid.SetRow(element, index);
            }
            grid.Children.Add(element);
        }

        private T CreateElement<T>(string key) where T : FrameworkElement =>
            (T)((DataTemplate)this.ZonePresenter.Resources[key]).LoadContent();

        private static void ResetAutoSize(XamlGrid grid, bool columns, (Zone Zone, int Track) section) {
            if (section.Zone?.Size.IsAuto != true) {
                return;
            }
            if (columns) {
                grid.ColumnDefinitions[section.Track].Width = GridLength.Auto;
            } else {
                grid.RowDefinitions[section.Track].Height = GridLength.Auto;
            }
        }

        private Thumb CreateSplitter(XamlGrid grid, bool columns, int index, List<(Zone Zone, int Track)> sections, bool scrollingRows) {
            var thumb = this.CreateElement<Thumb>("DragHandle");
            double[] initial = [];
            GridLength[] sizes = [];
            double offset = 0;
            int left = index - 1, right = index + 1;
            thumb.IsDoubleTapEnabled = true;
            thumb.AddHandler(UIElement.DoubleTappedEvent, new DoubleTappedEventHandler((_, args) => {
                ResetAutoSize(grid, columns, sections.LastOrDefault(s => s.Track < index && (!scrollingRows || s.Zone.IsExpanded)));
                ResetAutoSize(grid, columns, sections.FirstOrDefault(s => s.Track > index && (!scrollingRows || s.Zone.IsExpanded)));
                args.Handled = true;
            }), true);
            thumb.DragStarted += (_, _) => {
                if (scrollingRows) {
                    left = sections.Where(s => s.Track < index && s.Zone.IsExpanded).Select(s => s.Track).DefaultIfEmpty(-1).Last();
                    right = sections.Where(s => s.Track > index && s.Zone.IsExpanded).Select(s => s.Track).DefaultIfEmpty(-1).First();
                }
                initial = columns ? grid.ColumnDefinitions.Select(d => d.ActualWidth).ToArray()
                                  : grid.RowDefinitions.Select(d => d.ActualHeight).ToArray();
                sizes = columns ? grid.ColumnDefinitions.Select(d => d.Width).ToArray()
                                : grid.RowDefinitions.Select(d => d.Height).ToArray();
                offset = 0;
            };
            thumb.DragDelta += (_, args) => {
                if (initial.Length == 0 || left < 0 || right < 0) {
                    return;
                }
                offset += columns ? args.HorizontalChange : args.VerticalChange;
                double minLeft = columns ? grid.ColumnDefinitions[left].MinWidth : grid.RowDefinitions[left].MinHeight;
                double maxLeft = columns ? grid.ColumnDefinitions[left].MaxWidth : grid.RowDefinitions[left].MaxHeight;
                double minRight = columns ? grid.ColumnDefinitions[right].MinWidth : grid.RowDefinitions[right].MinHeight;
                double maxRight = columns ? grid.ColumnDefinitions[right].MaxWidth : grid.RowDefinitions[right].MaxHeight;
                var delta = Math.Clamp(offset, Math.Min(0, Math.Max(minLeft - initial[left], initial[right] - maxRight)),
                    Math.Max(0, Math.Min(maxLeft - initial[left], initial[right] - minRight)));

                // Сохраняем пропорции остальных звёздных треков при перераспределении места.
                for (int i = 0; i < sizes.Length; i++) {
                    if (i != left && i != right && !sizes[i].IsStar) {
                        continue;
                    }
                    double length = initial[i] + (i == left ? delta : i == right ? -delta : 0);
                    var size = new GridLength(length, sizes[i].IsStar ? GridUnitType.Star : GridUnitType.Pixel);
                    if (columns) {
                        grid.ColumnDefinitions[i].Width = size;
                    } else {
                        grid.RowDefinitions[i].Height = size;
                    }
                }
            };
            return thumb;
        }
    }

    internal sealed class SectionSeparators {
        private readonly XamlGrid grid;
        private readonly List<(Zone Zone, int Track)> sections;
        private readonly Dictionary<int, int> priorities;
        private readonly double spacing;

        internal SectionSeparators(XamlGrid grid, List<(Zone Zone, int Track)> sections, Dictionary<int, int> priorities, double spacing) {
            this.grid = grid;
            this.sections = sections;
            this.priorities = priorities;
            this.spacing = spacing;
        }

        internal void Update() {
            var keep = new HashSet<int>();
            int previous = -1;
            foreach (var (section, track) in sections) {
                if (!section.IsExpanded) {
                    continue;
                }
                if (previous >= 0) {
                    // Один исходный разделитель обслуживает пару ближайших раскрытых зон.
                    int winner = Enumerable.Range(previous + 1, track - previous - 1).Where(i => i % 2 == 1)
                        .OrderByDescending(priorities.ContainsKey).ThenByDescending(i => priorities.GetValueOrDefault(i)).First();
                    keep.Add(winner);
                }
                previous = track;
            }
            for (int i = 1; i < sections[^1].Track; i += 2) {
                grid.RowDefinitions[i].Height = new GridLength(keep.Contains(i) ? spacing : 0);
                grid.Children[i].Visibility = keep.Contains(i) ? Visibility.Visible : Visibility.Collapsed;
            }
        }
    }

    internal sealed class SectionHeaders {
        private readonly XamlGrid grid;
        private readonly ScrollViewer viewer;
        private readonly StackPanel headers;
        private readonly List<(Zone Zone, int Track)> sections;
        private readonly bool customHorizontalScroll;

        internal SectionHeaders(XamlGrid grid, ScrollViewer viewer, StackPanel headers, List<(Zone Zone, int Track)> sections, bool customHorizontalScroll) {
            this.grid = grid;
            this.viewer = viewer;
            this.headers = headers;
            this.sections = sections;
            this.customHorizontalScroll = customHorizontalScroll;
            viewer.ViewChanged += this.OnViewChanged;
            grid.LayoutUpdated += this.OnLayoutUpdated;
            grid.BringIntoViewRequested += this.OnBringIntoView;
        }

        internal void Add(Button button) {
            button.Click += this.OnHeaderClick;
            this.headers.Children.Add(button);
        }

        private void OnHeaderClick(object sender, RoutedEventArgs args) {
            int index = this.headers.Children.IndexOf((Button)sender);
            double covered = this.headers.Children.Take(index).Cast<Button>().Sum(header => header.ActualHeight);
            this.viewer.ChangeView(null, Math.Max(0, this.TopOf(this.sections[index].Track) - covered), null, true);
        }

        private double TopOf(int track) => this.grid.RowDefinitions.Take(track).Sum(row => row.ActualHeight);

        private void OnViewChanged(object? sender, ScrollViewerViewChangedEventArgs args) => this.UpdateHeaders();

        private void OnLayoutUpdated(object? sender, object args) => this.UpdateHeaders();

        private void UpdateHeaders() {
            double covered = 0;
            for (int i = 0; i < this.sections.Count; i++) {
                var row = this.grid.RowDefinitions[this.sections[i].Track];
                var visibility = this.sections[i].Zone.IsExpanded && row.ActualHeight > 0 && this.TopOf(this.sections[i].Track) + row.ActualHeight <= this.viewer.VerticalOffset + covered
                    ? Visibility.Visible : Visibility.Collapsed;
                if (this.headers.Children[i].Visibility != visibility) {
                    this.headers.Children[i].Visibility = visibility;
                }
                if (visibility == Visibility.Visible) {
                    covered += ((Button)this.headers.Children[i]).ActualHeight;
                }
            }
        }

        private void OnBringIntoView(UIElement sender, BringIntoViewRequestedEventArgs args) {
            if (!args.AnimationDesired || !this.customHorizontalScroll && this.viewer.ScrollableWidth > 0) {
                return;
            }
            var bounds = args.TargetElement.TransformToVisual(this.grid).TransformBounds(args.TargetRect);
            double offset = this.viewer.VerticalOffset;
            double covered = this.headers.ActualHeight;
            if (bounds.Top < offset + covered || bounds.Height > this.viewer.ViewportHeight - covered) {
                offset = bounds.Top - covered;
            } else if (bounds.Bottom > offset + this.viewer.ViewportHeight) {
                offset = bounds.Bottom - this.viewer.ViewportHeight;
            }
            args.Handled = true;
            if (offset != this.viewer.VerticalOffset) {
                this.viewer.ChangeView(null, Math.Clamp(offset, 0, this.viewer.ScrollableHeight), null, false);
            }
        }
    }

    internal sealed class SectionExpansion {
        private readonly Zone zone;
        private readonly Border frame;
        private readonly UIElement content;
        private readonly RowDefinition row;
        private readonly Action updateSeparators;
        private readonly Stopwatch animation = new();
        private GridLength expandedHeight;
        private bool measureOnLoad;
        private double from;
        private double to;

        internal SectionExpansion(Zone zone, Border frame, RowDefinition row, Action updateSeparators) {
            this.zone = zone;
            this.frame = frame;
            this.content = frame.Child;
            this.row = row;
            this.updateSeparators = updateSeparators;
            this.expandedHeight = row.Height;
            zone.RegisterPropertyChangedCallback(Zone.IsExpandedProperty, (_, _) => this.Start());
            frame.Unloaded += (_, _) => {
                if (this.animation.IsRunning) {
                    this.Finish();
                }
            };
            if (!zone.IsExpanded) {
                this.Finish();
                updateSeparators();
            }
        }

        private void Start() {
            if (!this.zone.IsExpanded && !this.animation.IsRunning) {
                this.expandedHeight = this.row.Height;
            }
            this.from = this.frame.Visibility == Visibility.Collapsed ? 0 : this.row.ActualHeight;
            this.frame.Visibility = Visibility.Visible;
            this.frame.Child = this.content;
            this.row.MinHeight = 0;
            this.to = 0;
            this.measureOnLoad = this.zone.IsExpanded && !this.expandedHeight.IsAbsolute;
            if (this.zone.IsExpanded && this.expandedHeight.IsAbsolute) {
                this.to = Math.Clamp(this.expandedHeight.Value, this.zone.MinSize, this.zone.MaxSize);
            }
            this.updateSeparators();
            if (!this.frame.IsLoaded || !new UISettings().AnimationsEnabled) {
                this.Finish();
                return;
            }
            if (!this.animation.IsRunning) {
                CompositionTarget.Rendering += this.OnFrame;
            }
            this.row.Height = new GridLength(this.from);
            this.animation.Restart();
        }

        private void OnFrame(object? sender, object args) {
            // После возврата в дерево дочерние сетки подключают оси в Loaded.
            // Измеряем полную высоту перед первым шагом анимации.
            if (this.measureOnLoad) {
                if (this.content is FrameworkElement element && !element.IsLoaded) {
                    return;
                }
                this.content.Measure(new Size(((FrameworkElement)this.frame.Parent).ActualWidth, double.PositiveInfinity));
                this.to = Math.Clamp(this.content.DesiredSize.Height, this.zone.MinSize, this.zone.MaxSize);
                this.measureOnLoad = false;
                this.animation.Restart();
            }
            double progress = Math.Min(1, this.animation.Elapsed.TotalMilliseconds / 180);
            this.row.Height = new GridLength(this.to + (this.from - this.to) * Math.Pow(1 - progress, 3));
            if (progress >= 1) {
                this.Finish();
            }
        }

        private void Finish() {
            CompositionTarget.Rendering -= this.OnFrame;
            this.animation.Reset();
            this.frame.Visibility = this.zone.IsExpanded ? Visibility.Visible : Visibility.Collapsed;
            this.frame.Child = this.zone.IsExpanded ? this.content : null;
            this.row.MinHeight = this.zone.IsExpanded ? this.zone.MinSize : 0;
            this.row.Height = this.zone.IsExpanded ? this.expandedHeight : new GridLength(0);
        }
    }
}