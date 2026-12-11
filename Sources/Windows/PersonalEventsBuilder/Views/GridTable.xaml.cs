using System.Windows.Input;
using System.Collections.Generic;

using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable :
        UDK.WinUI.Grid.Controls.GridSectionBase,
        UDK.WinUI.Grid.Navigation.INavigationSurface {
        public UDK.WinUI.Grid.GridLayoutData? GridLayoutData {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(st_GridLayoutDataProperty);
            set => this.SetValue(st_GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty st_GridLayoutDataProperty = DependencyProperty.Register(
            nameof(GridLayoutData),
            typeof(UDK.WinUI.Grid.GridLayoutData),
            typeof(GridTable),
            new PropertyMetadata(null)
        );

        public ICommand? OnAcceptRowCommand {
            get => (ICommand?)this.GetValue(OnAcceptRowCommandProperty);
            set => this.SetValue(OnAcceptRowCommandProperty, value);
        }
        public static readonly DependencyProperty OnAcceptRowCommandProperty = DependencyProperty.Register(
            nameof(OnAcceptRowCommand),
            typeof(ICommand),
            typeof(GridTable),
            new PropertyMetadata(null)
        );

        public GridTable() {
            this.InitializeComponent();
            this.KeyDown += this.OnTableKeyDown;
        }

        //
        // INavigationSurface
        //
        public IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets() {
            foreach (var (bounds, element) in this.TableCanvas.GetRealizedRegions()) {
                if (element is GridTableParts.Controls.GridTableRegion gridTableRegion) {
                    foreach (var navigationTarget in gridTableRegion.EnumerateNavigationTargets(bounds.X, bounds.Y)) {
                        yield return navigationTarget;
                    }
                }
            }
        }

        //
        // Internal
        //
        private void OnTableKeyDown(object sender, KeyRoutedEventArgs args) {
            if (args.Key != VirtualKey.Enter || this.OnAcceptRowCommand is not { } command
                || FocusManager.GetFocusedElement(this.XamlRoot) is not GridTableParts.Controls.GridTableCell { DataContext: GridTableParts.GridTableCellData cell }) {
                return;
            }
            foreach (var (bounds, element) in this.TableCanvas.GetRealizedRegions()) {
                if (element is GridTableParts.Controls.GridTableRegion region && region.FindDataRow(cell) is { } row) {
                    var values = new Dictionary<int, string>();
                    foreach (var item in row.Cells) {
                        values.Add(bounds.X + item.Bounds.X, item.Text);
                    }
                    if (command.CanExecute(values)) {
                        command.Execute(values);
                        args.Handled = true;
                    }
                    return;
                }
            }
        }
    }
}