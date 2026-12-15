using System;

using Microsoft.Windows.ApplicationModel.Resources;

namespace PersonalEventsBuilder.Localization {
    internal static class UiStrings {
        private static readonly ResourceManager st_resourceManager = new();
        private static readonly ResourceMap st_strings = st_resourceManager.MainResourceMap.GetSubtree("Resources");

        internal static object st_GetDocumentResource(string culture, string key) {
            var resourceContext = st_resourceManager.CreateResourceContext();
            resourceContext.QualifierValues["Language"] = culture;
            var candidate = st_strings.TryGetValue(key, resourceContext);
            return candidate is { Kind: ResourceCandidateKind.String } ? candidate.ValueAsString : null!;
        }

        public static string st_Get(string text) {
            if (!text.StartsWith("Tr_", StringComparison.Ordinal)) {
                return text;
            }
            var key = text;
            if (text.Contains(':')) {
                var segments = text.Split("::", StringSplitOptions.None);
                if (Array.Exists(segments, segment => segment.Length == 0 || segment.Contains(':'))) {
                    return text;
                }
                key = string.Join('_', segments);
            }
            var candidate = UiStrings.st_strings.TryGetValue(key);
            return candidate is { Kind: ResourceCandidateKind.String } ? candidate.ValueAsString : text;
        }
    }
}