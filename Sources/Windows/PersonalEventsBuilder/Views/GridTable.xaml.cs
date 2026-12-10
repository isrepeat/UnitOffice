using System.Collections.Generic;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UDK.WinUI.Grid.Controls.GridSectionBase, UDK.WinUI.Grid.Navigation.INavigationSurface {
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

        public GridTable() {
            this.InitializeComponent();
        }

        public IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets() {
            foreach (var (bounds, element) in this.TableCanvas.GetRealizedRegions()) {
                if (element is GridTableParts.Controls.GridTableRegion gridTableRegion) {
                    foreach (var navigationTarget in gridTableRegion.EnumerateNavigationTargets(bounds.X, bounds.Y)) {
                        yield return navigationTarget;
                    }
                }
            }
        }
    }
}