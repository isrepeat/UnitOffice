using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Automation;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormInput : UserControl, UDK.WinUI.Grid.IGridNavigationTarget, UDK.WinUI.Grid.IGridRegionOverlay {
        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridArea Bounds => this.Item.Bounds;

        public bool IsSide => this.Item.NativeField is not null && this.Item.Position.Placement is WinRt.Model.FormPlacement.Left or WinRt.Model.FormPlacement.Right;

        public bool IsPrimary => this.Item.NativeField is not null && this.Item.Position.Placement == WinRt.Model.FormPlacement.Primary;

        private WinRt.IPlacedFormField? activeField;

        internal bool IsEditing { get; private set; }

        private void SetEditing(bool editing) {
            this.IsEditing = editing;
            VisualStateManager.GoToState(this.Editor, editing ? "EditText" : "QuickInput", false);
        }

        public System.Windows.Input.ICommand? RemoveDocumentCommand => this.Item.RemoveDocumentCommand;

        public object DocumentId => this.Item.NativeField?.RemovableDocumentId ?? 0;

        public Visibility RemoveDocumentVisibility => this.Item.NativeField?.RemovableDocumentId > 0
            ? Visibility.Visible : Visibility.Collapsed;

        FrameworkElement? UDK.WinUI.Grid.IGridRegionOverlay.EndOverlay =>
            this.RemoveDocumentVisibility == Visibility.Visible ? this.RemoveDocumentButton : null;

        private PlacedFormField Item => this.DataContext is PlacedFormField item ? item : default;

        public FormInput() {
            this.InitializeComponent();
            this.FieldContent.Children.Remove(this.RemoveDocumentButton);
            this.Editor.GotFocus += (_, _) => this.activeField = this.Item.NativeField;
            this.Editor.LostFocus += (_, _) => {
                this.ApplyInput();
                this.activeField = null;
            };
            this.DataContextChanged += (_, args) => {
                this.activeField = this.Editor.FocusState == FocusState.Unfocused ? null : this.Item.NativeField;
                this.Editor.Text = this.Item.NativeField?.Value ?? "";
                this.Bindings.Update();
                if (args.NewValue is PlacedFormField item) {
                    string name = Localization.UiStrings.Get(item.NativeField.CaptionResourceKey);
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
            if (key == Windows.System.VirtualKey.Escape && this.activeField is { } field) {
                this.Editor.Text = field.Value;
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
            if (this.activeField is { } field && !this.Editor.IsReadOnly) {
                field.Value = this.Editor.Text;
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