using Microsoft.Windows.Globalization;

namespace PersonalEventsBuilder.Localization {
    internal static class UiLanguage {
        public static string st_Current => ApplicationLanguages.PrimaryLanguageOverride;

        public const string st_Russian = "ru-RU";
        public const string st_Ukrainian = "uk-UA";
        private const string st_LanguageValue = "Language";

        public static bool st_IsSupported(string language) => language is st_Ukrainian or st_Russian;

        public static void st_Initialize() {
            var stored = Helpers.UserSettings.st_Read(st_LanguageValue, st_Ukrainian);
            ApplicationLanguages.PrimaryLanguageOverride = stored is st_Russian ? st_Russian : st_Ukrainian;
        }

        public static void st_Save(string language) {
            Helpers.UserSettings.st_Write(st_LanguageValue, language);
        }
    }
}