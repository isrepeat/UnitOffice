using Microsoft.Win32;

namespace PersonalEventsBuilder.Helpers {
    internal static class UserSettings {
        private const string st_SettingsKey = @"HKEY_CURRENT_USER\" + st_SettingsPath;
        private const string st_SettingsPath = @"Software\UnitOffice\PersonalEventsBuilder";

        internal static string[] st_Names(string folder) {
            using var key = Registry.CurrentUser.OpenSubKey($@"{st_SettingsPath}\{folder}");
            return key?.GetValueNames() ?? [];
        }

        internal static string st_Read(string folder, string name, string fallback) =>
            Registry.GetValue($@"{st_SettingsKey}\{folder}", name, fallback) as string ?? fallback;

        internal static void st_Write(string folder, string name, string value) =>
            Registry.SetValue($@"{st_SettingsKey}\{folder}", name, value);

        internal static T st_Read<T>(string name, T fallback) =>
            Registry.GetValue(st_SettingsKey, name, fallback) is T value ? value : fallback;

        internal static void st_Write(string name, object value) {
            Registry.SetValue(st_SettingsKey, name, value);
        }
    }
}