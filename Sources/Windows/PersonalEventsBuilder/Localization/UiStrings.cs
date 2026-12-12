using System;

using Microsoft.Windows.ApplicationModel.Resources;

namespace PersonalEventsBuilder.Localization {
    internal static class UiStrings {
        private static readonly ResourceMap st_strings = new ResourceManager().MainResourceMap.GetSubtree("Resources");

        public static string st_Get(string text) {
            if (!text.StartsWith("Tr_", StringComparison.Ordinal)) {
                return text;
            }
            var candidate = UiStrings.st_strings.TryGetValue(text);
            return candidate is { Kind: ResourceCandidateKind.String } ? candidate.ValueAsString : text;
        }
    }
}