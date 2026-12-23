namespace UDK.WinUI.Layout {
    public interface IWeightedTrack {
        // Без явного смещения элемент располагается следом за предыдущим.
        int? Offset => null;
        int Units { get; }
    }
}