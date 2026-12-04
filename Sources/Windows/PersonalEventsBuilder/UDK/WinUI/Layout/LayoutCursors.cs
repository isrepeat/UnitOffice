using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.UI.Input;

namespace UDK.WinUI.Layout {
    public static class LayoutCursors {
        public static InputCursor st_Load(CursorName name, InputSystemCursorShape fallback = InputSystemCursorShape.Arrow) =>
            st_LoadCursor(name.ToString(), fallback);

        [DllImport("user32.dll", EntryPoint = "LoadImageW", ExactSpelling = true, CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern nint st_LoadImageW(nint module, string name, uint type, int width, int height, uint flags);

        [DllImport("user32.dll", EntryPoint = "DestroyCursor", ExactSpelling = true)]
        private static extern bool st_DestroyCursor(nint handle);

        private static InputCursor st_LoadCursor(string name, InputSystemCursorShape fallback) {
            // IMAGE_CURSOR, LR_LOADFROMFILE и LR_DEFAULTSIZE выбирают вариант под системный размер указателя.
            nint handle = st_LoadImageW(0, Path.Combine(AppContext.BaseDirectory, "Cursors", name + ".cur"), 2, 0, 0, 0x50);
            if (handle == 0) {
                return InputSystemCursor.Create(fallback);
            }
            try {
                return st_CreateInputCursorFromHandle(handle);
            } catch (COMException) {
                return InputSystemCursor.Create(fallback);
            } finally {
                st_DestroyCursor(handle);
            }
        }

        private static InputCursor st_CreateInputCursorFromHandle(nint handle) {
            // У IInputCursorStaticsInterop первый метод после шести методов IInspectable создаёт InputCursor из HCURSOR.
            using var factory = WinRT.ActivationFactory.Get("Microsoft.UI.Input.InputCursor", new Guid("AC6F5065-90C4-46CE-BEB7-05E138E54117"));
            nint method = Marshal.ReadIntPtr(Marshal.ReadIntPtr(factory.ThisPtr), 6 * IntPtr.Size);
            var create = Marshal.GetDelegateForFunctionPointer<CreateFromHCursor>(method);
            Marshal.ThrowExceptionForHR(create(factory.ThisPtr, handle, out nint result));
            try {
                return InputCursor.FromAbi(result);
            } finally {
                Marshal.Release(result);
            }
        }

        private delegate int CreateFromHCursor(nint factory, nint cursor, out nint result);
    }
}