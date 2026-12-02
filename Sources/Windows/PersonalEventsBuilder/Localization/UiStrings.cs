using Microsoft.Windows.ApplicationModel.Resources;

namespace PersonalEventsBuilder.Localization {
    internal static class UiStrings {
        private static readonly ResourceLoader st_resourceLoader = new();
        private static readonly ResourceMap st_strings = new ResourceManager().MainResourceMap.GetSubtree("Resources");

        public static string Get(string key) => UiStrings.st_resourceLoader.GetString(key);

        public static string GetFieldCaption(string fieldKey) {
            var resource = UiStrings.st_strings.TryGetValue("Tr_Field_" + fieldKey.Replace('.', '_'));
            return resource?.ValueAsString is { Length: > 0 } caption ? caption : fieldKey;
        }
    }
}