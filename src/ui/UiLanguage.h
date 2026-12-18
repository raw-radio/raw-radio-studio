// raw-radio-studio - UI language model + setting (P0.5, pure header).
//
// EN/RU only:
//   * `LanguageSetting` is what `ui.language` stores in the app PropertiesFile
//     (`system|en|ru`, default `system`), parsed leniently (empty/garbage ->
//     System);
//   * `resolveLanguage(setting, systemTag)` applies the explicit choice, or for
//     System uses the OS locale tag: `ru`/`ru-RU`/`ru_RU` (case-insensitive) ->
//     Ru, anything else -> En;
//   * `currentLanguage()`/`setCurrentLanguage()` is the process-wide atomic the
//     UI reads through `tr(...)`; it defaults to En, so library/tests stay
//     English unless the GUI startup resolves the setting.
//
// P0.5 boundary: engine/validation messages from `src/studio` (Session::
// getLastError() and friends) remain English in v1; translating them is P0.5b
// (after P1-2). CLI flags/logs stay English too.

#pragma once

#include <juce_core/juce_core.h>

#include <atomic>

namespace rrs
{
    enum class UiLanguage
    {
        En,
        Ru
    };

    enum class LanguageSetting
    {
        System,
        En,
        Ru
    };

    /** App PropertiesFile key holding the language setting (never the project,
        scenes or recipes). */
    inline constexpr const char* languageSettingKey = "ui.language";

    /** Lenient parse: empty, `system` or any garbage -> System; `en` -> En;
        `ru` -> Ru (trimmed, case-insensitive). */
    inline LanguageSetting parseLanguageSetting (const juce::String& raw)
    {
        const auto value = raw.trim().toLowerCase();

        if (value == "ru")
            return LanguageSetting::Ru;

        if (value == "en")
            return LanguageSetting::En;

        return LanguageSetting::System;
    }

    /** Canonical stored form: `system` / `en` / `ru`. */
    inline juce::String languageSettingToString (LanguageSetting setting)
    {
        switch (setting)
        {
            case LanguageSetting::En: return "en";
            case LanguageSetting::Ru: return "ru";
            case LanguageSetting::System:
            default:                  return "system";
        }
    }

    /** Explicit En/Ru wins; System consults the OS locale tag (only the primary
        language subtag counts): `ru`, `ru-RU`, `ru_RU` -> Ru, otherwise En. */
    inline UiLanguage resolveLanguage (LanguageSetting setting, const juce::String& systemTag)
    {
        if (setting == LanguageSetting::Ru)
            return UiLanguage::Ru;

        if (setting == LanguageSetting::En)
            return UiLanguage::En;

        const auto tag = systemTag.trim().toLowerCase();
        const auto primary = tag.upToFirstOccurrenceOf ("-", false, false)
                                .upToFirstOccurrenceOf ("_", false, false);

        return primary == "ru" ? UiLanguage::Ru : UiLanguage::En;
    }

    /** Process-wide current language (atomic; defaults to English). */
    inline std::atomic<int>& currentLanguageStorage() noexcept
    {
        static std::atomic<int> value { (int) UiLanguage::En };
        return value;
    }

    inline UiLanguage currentLanguage() noexcept
    {
        return (UiLanguage) currentLanguageStorage().load (std::memory_order_relaxed);
    }

    inline void setCurrentLanguage (UiLanguage language) noexcept
    {
        currentLanguageStorage().store ((int) language, std::memory_order_relaxed);
    }
} // namespace rrs
