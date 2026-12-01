using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Automation;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormInput : UserControl, UDK.WinUI.Grid.IGridNavigationTarget {
        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridArea Bounds => this.Item.Bounds;

        public bool IsSide => this.Item.Group?.Placement is Scheme.FormPlacement.Left or Scheme.FormPlacement.Right;

        public bool IsPrimary => this.Item.Group?.Placement == Scheme.FormPlacement.Primary;

        internal bool IsEditing { get; private set; }

        private void SetEditing(bool editing) {
            this.IsEditing = editing;
            VisualStateManager.GoToState(this.Editor, editing ? "EditText" : "QuickInput", false);
        }

        private PlacedFormField Item => this.DataContext is PlacedFormField item ? item : default;

        public FormInput() {
            this.InitializeComponent();
            this.Editor.LostFocus += (_, _) => this.SetEditing(false);
            this.DataContextChanged += (_, args) => {
                this.Bindings.Update();
                this.Editor.DataContext = this.Item.Field;
                if (args.NewValue is PlacedFormField item) {
                    string name = $"{Localization.UiStrings.Get(item.Group.LabelKey)} {item.Field.Id}";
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
        internal bool HandleEditKey(Windows.System.VirtualKey key) {
            if (key == Windows.System.VirtualKey.F2 && !this.Editor.IsReadOnly) {
                if (!this.IsEditing) {
                    this.SetEditing(true);
                    this.Editor.Select(this.Editor.Text.Length, 0);
                }
                return true;
            }
            if (this.IsEditing && key == Windows.System.VirtualKey.Enter) {
                this.SetEditing(false);
                return true;
            }
            return false;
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