using System.Windows.Input;
using System.Collections.Generic;
using Windows.System;
using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UDK.WinUI.Grid.Controls.GridSectionBase, UDK.WinUI.Grid.Navigation.INavigationSurface {
        public UDK.WinUI.Grid.GridLayoutData? GridLayoutData {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(GridLayoutDataProperty);
            set => this.SetValue(GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty GridLayoutDataProperty = DependencyProperty.Register(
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
        }

        //
        // INavigationSurface
        //
        public IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets() {
            if (!this.IsEnabled) {
                yield break;
            }
            foreach (var (bounds, element) in this.TableCanvas.GetRealizedRegions()) {
                if (element is GridTableParts.Controls.GridTableRegion gridTableRegion) {
                    foreach (var navigationTarget in gridTableRegion.EnumerateNavigationTargets(bounds.X, bounds.Y)) {
                        yield return navigationTarget;
                    }
                }
            }
        }

        public bool HandleKey(UDK.WinUI.Grid.Navigation.INavigationTarget target, VirtualKey key) {
            if (!this.IsEnabled || key != VirtualKey.Enter || this.OnAcceptRowCommand is not { } command
                || target is not GridTableParts.Controls.GridTableCell { DataContext: GridTableParts.GridTableCellData cell }
                || !command.CanExecute(cell.Row.SourceIndex)) {
                return false;
            }
            command.Execute(cell.Row.SourceIndex);
            return true;
        }
    }
}