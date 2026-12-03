using System.ComponentModel;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Automation;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormInput :
        UserControl,
        INotifyPropertyChanged,
        UDK.WinUI.Grid.IGridNavigationTarget,
        UDK.WinUI.Grid.IGridRegionOverlay {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridArea Bounds => this.Item.Bounds;

        public bool IsSide => this.Item.nt_placedFormField is not null && this.Item.nt_position.Placement is WinRt.Model.FormPlacement.Left or WinRt.Model.FormPlacement.Right;

        public bool IsPrimary => this.Item.nt_placedFormField is not null && this.Item.nt_position.Placement == WinRt.Model.FormPlacement.Primary;

        private WinRt.IPlacedFormField? nt_activeField;

        internal bool IsEditing { get; private set; }

        private void SetEditing(bool editing) {
            this.IsEditing = editing;
            VisualStateManager.GoToState(this.Editor, editing ? "EditText" : "QuickInput", false);
        }

        public System.Windows.Input.ICommand? RemoveDocumentCommand => this.Item.RemoveDocumentCommand;

        public object DocumentId => this.Item.nt_placedFormField?.RemovableDocumentId ?? 0;

        public Visibility RemoveDocumentVisibility => this.Item.nt_placedFormField?.RemovableDocumentId > 0
            ? Visibility.Visible : Visibility.Collapsed;

        FrameworkElement? UDK.WinUI.Grid.IGridRegionOverlay.EndOverlay =>
            this.RemoveDocumentVisibility == Visibility.Visible ? this.RemoveDocumentButton : null;

        private PlacedFormField Item => this.DataContext is PlacedFormField item ? item : default;

        public FormInput() {
            this.InitializeComponent();
            this.FieldContent.Children.Remove(this.RemoveDocumentButton);
            this.Editor.GotFocus += (_, _) => this.nt_activeField = this.Item.nt_placedFormField;
            this.Editor.LostFocus += (_, _) => {
                this.ApplyInput();
                this.nt_activeField = null;
            };
            this.DataContextChanged += (_, args) => {
                this.nt_activeField = this.Editor.FocusState == FocusState.Unfocused ? null : this.Item.nt_placedFormField;
                this.Editor.Text = this.Item.nt_placedFormField?.Value ?? "";
                this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(string.Empty));
                if (args.NewValue is PlacedFormField item) {
                    string name = Localization.UiStrings.Get(item.nt_placedFormField.CaptionResourceKey);
                    this.Caption.Text = name;
                    AutomationProperties.SetName(this, name);
                    AutomationProperties.SetName(this.Editor, name);
                }
            };
            this.PointerEntered += (_, _) => this.HoverLayer.Opacity = 1;
            this.PointerExited += (_, _) => this.HoverLayer.Opacity = 0;
        }

        //
        // IGridNavigationTarget
        //
        internal bool InsertLineBreak() {
            if (!this.IsEditing || this.Editor.IsReadOnly) {
                return false;
            }
            int caret = this.Editor.SelectionStart;
            this.Editor.SelectedText = "\r";
            this.Editor.Select(caret + 1, 0);
            return true;
        }

        internal bool HandleEditKey(Windows.System.VirtualKey key) {
            if (key == Windows.System.VirtualKey.F2 && !this.Editor.IsReadOnly) {
                if (!this.IsEditing) {
                    this.SetEditing(true);
                    this.Editor.Select(this.Editor.Text.Length, 0);
                }
                return true;
            }
            if (key == Windows.System.VirtualKey.Escape && this.nt_activeField is { } nt_field) {
                this.Editor.Text = nt_field.Value;
                this.SetEditing(false);
                this.Editor.SelectAll();
                return true;
            }
            if (key == Windows.System.VirtualKey.Enter) {
                this.ApplyInput();
                return true;
            }
            return false;
        }

        private void ApplyInput() {
            if (this.nt_activeField is { } nt_field && !this.Editor.IsReadOnly) {
                nt_field.Value = this.Editor.Text;
            }
            this.SetEditing(false);
        }

        public void SetActiveAddress(UDK.WinUI.Grid.GridAddress? address) {
            this.IsTabStop = address.HasValue && this.Editor.IsReadOnly;
            this.Editor.IsTabStop = address.HasValue && !this.Editor.IsReadOnly;
            if (address.HasValue) {
                if (!this.Editor.IsReadOnly) {
                    this.Editor.Focus(FocusState.Programmatic);
                    this.Editor.SelectAll();
                } else {
                    this.Focus(FocusState.Programmatic);
                }
            }
        }

        public UDK.WinUI.Grid.GridArea FocusArea(UDK.WinUI.Grid.GridAddress address) => this.Bounds;

        public FrameworkElement FocusElement(UDK.WinUI.Grid.GridAddress address) => this.Editor;

        public UDK.WinUI.Grid.GridAddress FocusAddress(UDK.WinUI.Grid.GridAddress address) => new(this.Bounds.Column, this.Bounds.Bottom - 1);
    }
}