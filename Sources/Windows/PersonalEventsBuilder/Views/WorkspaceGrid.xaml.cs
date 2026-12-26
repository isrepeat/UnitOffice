using System.Windows.Input;
using System.Collections.Generic;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;

namespace PersonalEventsBuilder.Views {
    public sealed partial class WorkspaceGrid :
        UDK.WinUI.Grid.Controls.GridSectionBase,
        UDK.WinUI.Grid.Navigation.INavigationAnchorProvider<WinRt.RegionKey>,
        UDK.WinUI.Grid.Navigation.INavigationSurface {
        public UDK.WinUI.Grid.GridLayoutData? GridLayoutData {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(GridLayoutDataProperty);
            set => this.SetValue(GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty GridLayoutDataProperty = DependencyProperty.Register(
            nameof(GridLayoutData),
            typeof(UDK.WinUI.Grid.GridLayoutData),
            typeof(WorkspaceGrid),
            new PropertyMetadata(null)
        );

        private readonly DoubleTappedEventHandler doubleTappedEventHandler;
        private readonly EventFormParts.Controls.FormFieldEditor formFieldEditor;

        public ICommand? OnAcceptRowCommand {
            get => (ICommand?)this.GetValue(OnAcceptRowCommandProperty);
            set => this.SetValue(OnAcceptRowCommandProperty, value);
        }
        public static readonly DependencyProperty OnAcceptRowCommandProperty = DependencyProperty.Register(
            nameof(OnAcceptRowCommand),
            typeof(ICommand),
            typeof(WorkspaceGrid),
            new PropertyMetadata(null)
        );

        public ICommand? OnAddDocumentCommand {
            get => (ICommand?)this.GetValue(OnAddDocumentCommandProperty);
            set => this.SetValue(OnAddDocumentCommandProperty, value);
        }
        public static readonly DependencyProperty OnAddDocumentCommandProperty = DependencyProperty.Register(
            nameof(OnAddDocumentCommand), typeof(ICommand), typeof(WorkspaceGrid), new PropertyMetadata(null));

        public ICommand? OnConfirmFieldCommand {
            get => (ICommand?)this.GetValue(OnConfirmFieldCommandProperty);
            set => this.SetValue(OnConfirmFieldCommandProperty, value);
        }
        public static readonly DependencyProperty OnConfirmFieldCommandProperty = DependencyProperty.Register(
            nameof(OnConfirmFieldCommand), typeof(ICommand), typeof(WorkspaceGrid), new PropertyMetadata(null));

        public WorkspaceGrid() {
            this.formFieldEditor = new EventFormParts.Controls.FormFieldEditor();
            this.doubleTappedEventHandler = new DoubleTappedEventHandler(this.OnDoubleTapped);
            this.InitializeComponent();
            this.Loaded += this.OnLoaded;
            this.Unloaded += this.OnUnloaded;
        }

        //
        // INavigationAnchorProvider
        //
        public UDK.WinUI.Grid.Navigation.INavigationTarget? PrepareAnchor(WinRt.RegionKey nt_regionKey) {
            if (this.GridLayoutData is not UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> layout ||
                layout.FindRegion(nt_regionKey)?.Data is not WinRt.IFieldContent nt_fieldContent) {
                return null;
            }
            foreach (var target in this.EnumerateNavigationTargets()) {
                if (target is EventFormParts.Controls.FormField { IsLoaded: true, IsEnabled: true } formField &&
                    ReferenceEquals(formField.DataContext, nt_fieldContent)) {
                    this.ConfirmInput();
                    return formField;
                }
            }
            return null;
        }

        //
        // INavigationSurface
        //
        public bool HandleKey(UDK.WinUI.Grid.Navigation.INavigationTarget target, VirtualKey key) {
            if (target is EventFormParts.Controls.FormField formField) {
                return formField.HandleKey(this.formFieldEditor, key);
            }
            if (!this.IsEnabled || key != VirtualKey.Enter || this.OnAcceptRowCommand is not { } command
                || target is not GridTableParts.Controls.GridTableCell { DataContext: GridTableParts.GridTableCellData cell }
                || !command.CanExecute(cell.Row.SourceIndex)) {
                return false;
            }
            command.Execute(cell.Row.SourceIndex);
            return true;
        }

        public bool HandleCharacter(UDK.WinUI.Grid.Navigation.INavigationTarget target, char character) {
            return target is EventFormParts.Controls.FormField formField && formField.HandleCharacter(this.formFieldEditor, character);
        }

        public bool AllowsMove(UDK.WinUI.Grid.Navigation.enums.NavigationDirection direction, long axisOffset) {
            if (direction == UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Left || direction == UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Right) {
                return axisOffset == 0;
            }
            return true;
        }

        public IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets() {
            if (!this.IsEnabled) {
                yield break;
            }
            foreach (var (bounds, element) in this.RegionCanvas.GetRealizedRegions()) {
                if (element is EventFormParts.Controls.FormField { IsReadOnly: false } formField) {
                    formField.NavigationBounds = bounds;
                    yield return formField;
                } else if (element is GridTableParts.Controls.GridTableRegion table) {
                    foreach (var cell in table.EnumerateNavigationTargets(bounds.X, bounds.Y)) {
                        yield return cell;
                    }
                }
            }
        }

        //
        // Internal
        //
        private void OnLoaded(object sender, RoutedEventArgs args) {
            this.AddHandler(UIElement.DoubleTappedEvent, this.doubleTappedEventHandler, true);
        }

        private void OnUnloaded(object sender, RoutedEventArgs args) {
            this.RemoveHandler(UIElement.DoubleTappedEvent, this.doubleTappedEventHandler);
        }

        private void ConfirmInput() {
            // При переходе по якорю сохраняем также текст редактора, открытого через F2.
            var element = this.formFieldEditor.Parent;
            while (element != null && element != this) {
                if (element is EventFormParts.Controls.FormField formField) {
                    formField.ConfirmInput();
                    return;
                }
                element = VisualTreeHelper.GetParent(element);
            }
        }

        private void OnDoubleTapped(object sender, DoubleTappedRoutedEventArgs args) {
            var source = args.OriginalSource as DependencyObject;
            while (source != null && source != this) {
                if (source is GridTableParts.Controls.GridTableCell cell) {
                    args.Handled = this.HandleKey(cell, VirtualKey.Enter);
                    return;
                }
                if (source is EventFormParts.Controls.FormField formField) {
                    if (formField.BeginEditing(this.formFieldEditor, FocusState.Pointer)) {
                        args.Handled = true;
                    }
                    return;
                }
                source = VisualTreeHelper.GetParent(source);
            }
        }
    }
}