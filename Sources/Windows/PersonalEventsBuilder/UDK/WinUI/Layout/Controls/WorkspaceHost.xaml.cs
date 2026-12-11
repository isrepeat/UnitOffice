using System;
using System.Linq;
using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Data;
using Microsoft.UI.Xaml.Markup;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;

namespace UDK.WinUI.Layout.Controls {
    [ContentProperty(Name = nameof(Root))]
    public sealed partial class WorkspaceHost : UserControl, UDK.IDisposableBase {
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

            var grid = this.CreateElement<Microsoft.UI.Xaml.Controls.Grid>("ZoneGrid");
            var columns = zone.Direction == enums.ZoneDirection.Columns;
            var autoSize = new WorkspaceHostParts.AutoSizeTransition(grid, columns);
            bool scrollingRows = zone.SequentialScroll && !columns;
            Splitter? pending = null;
            var sections = new List<(Zone Zone, int Track)>();
            var priorities = new Dictionary<int, int>();
            var hitAreas = new List<(SplitterHandle Handle, int Track)>();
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
                    double thickness = pending is null || double.IsNaN(pending.Thickness) ? zone.Spacing : pending.Thickness;
                    if (!double.IsFinite(thickness) || thickness < 0) {
                        throw new ArgumentOutOfRangeException(nameof(Splitter.Thickness));
                    }
                    st_AddTrack(grid, columns, new GridLength(thickness), 0, double.PositiveInfinity);
                    FrameworkElement separator;
                    if (pending is null) {
                        separator = this.CreateElement<Border>("Gap");
                    } else {
                        priorities[index] = pending.CollapsePriority;
                        var handle = this.CreateSplitter(grid, columns, index, sections, scrollingRows, autoSize);
                        if (double.IsNaN(pending.HitTestSize) || pending.HitTestSize == thickness) {
                            if (pending.Style is { } style) {
                                handle.SetGripStyle(style);
                            }
                            separator = handle;
                        } else {
                            ArgumentOutOfRangeException.ThrowIfNegative(pending.HitTestSize);
                            if (!double.IsFinite(pending.HitTestSize)) {
                                throw new ArgumentOutOfRangeException(nameof(Splitter.HitTestSize));
                            }
                            var visual = this.CreateElement<Thumb>("SplitterVisual");
                            if (pending.Style is { } visualStyle) {
                                visual.Style = visualStyle;
                            }
                            handle.ConfigureHitArea(visual, (ControlTemplate)this.ZonePresenter.Resources["SplitterHitArea"]);
                            double margin = (thickness - pending.HitTestSize) / 2;
                            handle.Margin = columns ? new Thickness(margin, 0, margin, 0) : new Thickness(0, margin, 0, margin);
                            handle.SetBinding(VisibilityProperty, new Binding { Source = visual, Path = new PropertyPath(nameof(Visibility)), Mode = BindingMode.OneWay });
                            hitAreas.Add((handle, index));
                            separator = visual;
                        }
                        pending = null;
                    }
                    st_Place(grid, separator, columns, index++);
                }

                st_AddTrack(grid, columns, child.Size, child.MinSize, child.MaxSize);
                sections.Add((child, index));
                if (scrollingRows) {
                    child.RegisterPropertyChangedCallback(Zone.IsAvailableProperty, (_, _) => autoSize.Finish());
                    child.RegisterPropertyChangedCallback(Zone.IsExpandedProperty, (_, _) => autoSize.Finish());
                    var sectionContent = new Border {
                        Child = new WorkspaceHostParts.SectionContent(grid.RowDefinitions[index], new SectionPresenter {
                            Zone = child,
                            SectionContent = this.Build(child),
                        })
                    };
                    st_Place(grid, new Border { Child = sectionContent }, false, index);
                } else {
                    var presenter = new SectionPresenter { Zone = child, SectionContent = this.Build(child) };
                    st_Place(grid, presenter, columns, index);
                    st_ObserveZoneTrack(grid, columns, index, child, presenter);
                }
            }
            if (pending is not null) {
                throw new InvalidOperationException("A splitter must be followed by a zone.");
            }
            // Добавляем области захвата поверх обеих соседних зон, сохраняя индексы треков.
            foreach (var (handle, track) in hitAreas) {
                st_Place(grid, handle, columns, track);
            }
            if (zone.ContentOverlay is { } overlay) {
                Microsoft.UI.Xaml.Controls.Grid.SetColumnSpan(overlay, Math.Max(1, grid.ColumnDefinitions.Count));
                Microsoft.UI.Xaml.Controls.Grid.SetRowSpan(overlay, Math.Max(1, grid.RowDefinitions.Count));
                grid.Children.Add(overlay);
            }
            if (!scrollingRows || sections.Count == 0) {
                return grid;
            }
            var separators = new WorkspaceHostParts.SectionSeparators(grid, sections, priorities);
            var expansions = sections.Select(s => new WorkspaceHostParts.SectionExpansion(
                s.Zone, (Border)grid.Children[s.Track], grid.RowDefinitions[s.Track], separators.Update)).ToArray();
            return this.CreateScrollingRows(grid, sections, expansions);
        }

        private FrameworkElement CreateScrollingRows(Microsoft.UI.Xaml.Controls.Grid grid, List<(Zone Zone, int Track)> sections,
            WorkspaceHostParts.SectionExpansion[] expansions) {
            var container = this.CreateElement<Microsoft.UI.Xaml.Controls.Grid>("ScrollingRows");
            var viewer = (ScrollViewer)container.Children[0];
            var headers = (StackPanel)container.Children[1];
            viewer.Content = grid;
            var sectionHeaders = new WorkspaceHostParts.SectionHeaders(grid, viewer, headers, sections);
            for (int i = 0; i < sections.Count; i++) {
                var (zone, track) = sections[i];
                var expansion = expansions[i];
                zone.RevealRequested += () => expansion.Reveal(() => sectionHeaders.ScrollTo(track));
                var button = this.CreateElement<Button>("SectionHeader");
                button.Content = zone.Title;
                sectionHeaders.Add(button);
            }
            return container;
        }

        private static void st_ObserveZoneTrack(Microsoft.UI.Xaml.Controls.Grid grid, bool columns, int index, Zone zone, SectionPresenter presenter) {
            var size = zone.Size;
            bool shown = true;
            void UpdateTrack() {
                if (shown == zone.IsShown) {
                    return;
                }
                shown = zone.IsShown;
                if (columns) {
                    var track = grid.ColumnDefinitions[index];
                    if (!shown) {
                        size = track.Width;
                    }
                    track.MinWidth = shown ? zone.MinSize : 0;
                    track.Width = shown ? size : new GridLength(0);
                } else {
                    var track = grid.RowDefinitions[index];
                    if (!shown) {
                        size = track.Height;
                    }
                    track.MinHeight = shown ? zone.MinSize : 0;
                    track.Height = shown ? size : new GridLength(0);
                }
                presenter.Visibility = shown ? Visibility.Visible : Visibility.Collapsed;
            }
            zone.RegisterPropertyChangedCallback(Zone.IsExpandedProperty, (_, _) => UpdateTrack());
            zone.RegisterPropertyChangedCallback(Zone.IsAvailableProperty, (_, _) => UpdateTrack());
            zone.RevealRequested += () => {
                zone.IsExpanded = true;
                presenter.StartBringIntoView();
            };
            UpdateTrack();
        }

        private static void st_AddTrack(Microsoft.UI.Xaml.Controls.Grid grid, bool columns, GridLength size, double min, double max) {
            if (columns) {
                grid.ColumnDefinitions.Add(new ColumnDefinition { Width = size, MinWidth = min, MaxWidth = max });
            } else {
                grid.RowDefinitions.Add(new RowDefinition { Height = size, MinHeight = min, MaxHeight = max });
            }
        }

        private static void st_Place(Microsoft.UI.Xaml.Controls.Grid grid, FrameworkElement element, bool columns, int index) {
            if (columns) {
                Microsoft.UI.Xaml.Controls.Grid.SetColumn(element, index);
            } else {
                Microsoft.UI.Xaml.Controls.Grid.SetRow(element, index);
            }
            grid.Children.Add(element);
        }

        private T CreateElement<T>(string key) where T : FrameworkElement =>
            (T)((DataTemplate)this.ZonePresenter.Resources[key]).LoadContent();

        private SplitterHandle CreateSplitter(Microsoft.UI.Xaml.Controls.Grid grid, bool columns, int index, List<(Zone Zone, int Track)> sections, bool scrollingRows, WorkspaceHostParts.AutoSizeTransition autoSize) {
            var handle = this.CreateElement<SplitterHandle>("DragHandle");
            handle.SetDirection(columns);
            if (scrollingRows) {
                st_ConfigureScrollingSplitter(handle, grid, index, sections, autoSize);
                return handle;
            }
            double[] initial = [];
            GridLength[] sizes = [];
            double offset = 0;
            int left = index - 1, right = index + 1;
            handle.ResetRequested += () => {
                autoSize.Start(
                    sections.Last(s => s.Track < index),
                    sections.First(s => s.Track > index));
            };
            handle.ResizeStarted += () => {
                autoSize.Stop();
                initial = columns ? grid.ColumnDefinitions.Select(d => d.ActualWidth).ToArray()
                                  : grid.RowDefinitions.Select(d => d.ActualHeight).ToArray();
                sizes = columns ? grid.ColumnDefinitions.Select(d => d.Width).ToArray()
                                : grid.RowDefinitions.Select(d => d.Height).ToArray();
                offset = 0;
            };
            handle.ResizeDelta += change => {
                if (initial.Length == 0) {
                    return;
                }
                offset += change;
                // При перераспределении места допустимый сдвиг зависит от пределов обеих соседних зон.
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
            return handle;
        }

        private static void st_ConfigureScrollingSplitter(SplitterHandle handle, Microsoft.UI.Xaml.Controls.Grid grid, int index,
            List<(Zone Zone, int Track)> sections, WorkspaceHostParts.AutoSizeTransition autoSize) {
            // После сворачивания между разделителем и ближайшей раскрытой зоной могут остаться скрытые строки.
            (Zone Zone, int Track) UpperSection() => sections.LastOrDefault(s => s.Track < index && s.Zone.IsShown);

            RowDefinition? row = null;
            double requestedHeight = 0;
            handle.ResetRequested += () => autoSize.Start(UpperSection());
            handle.ResizeStarted += () => {
                // Завершаем плавный возврат к Auto и берём фактическую высоту после пересчёта компоновки.
                autoSize.Finish();
                var section = UpperSection();
                row = section.Zone is null ? null : grid.RowDefinitions[section.Track];
                if (row is not null) {
                    grid.UpdateLayout();
                    requestedHeight = row.ActualHeight;
                }
            };
            handle.ResizeDelta += change => {
                if (row is not null) {
                    // Меняем высоту только верхней зоны. Строки ниже сдвигаются, и ScrollViewer получает новую высоту содержимого.
                    requestedHeight += change;
                    row.Height = new GridLength(Math.Clamp(requestedHeight, row.MinHeight, row.MaxHeight));
                }
            };
        }
    }
}