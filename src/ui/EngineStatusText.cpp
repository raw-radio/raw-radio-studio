// raw-radio-studio — engine error localisation boundary (P0.5b).
// See EngineStatusText.h for the contract. All literals come from the UiText
// catalogue; this file only carries the structural matching.

#include "ui/EngineStatusText.h"

#include <vector>

namespace rrs
{
    namespace
    {
        constexpr int maxEngineMessageDepth = 3;

        struct TemplatePattern
        {
            std::vector<juce::String> literals; // names.size() + 1
            std::vector<juce::String> names;
        };

        bool isPlaceholderName (const juce::String& name)
        {
            if (name.isEmpty())
                return false;

            for (auto c : name)
                if (! juce::CharacterFunctions::isLetterOrDigit (c) && c != '_')
                    return false;

            return true;
        }

        TemplatePattern parseTemplate (const juce::String& pattern)
        {
            TemplatePattern parsed;
            juce::String literal;
            const int length = pattern.length();
            int pos = 0;

            while (pos < length)
            {
                if (pattern[pos] == '{')
                {
                    const int close = pattern.indexOfChar (pos + 1, '}');

                    if (close > pos + 1)
                    {
                        const auto name = pattern.substring (pos + 1, close);

                        if (isPlaceholderName (name))
                        {
                            parsed.literals.push_back (literal);
                            literal.clear();
                            parsed.names.push_back (name);
                            pos = close + 1;
                            continue;
                        }
                    }
                }

                literal << pattern[pos];
                ++pos;
            }

            parsed.literals.push_back (literal);
            return parsed;
        }

        bool matchTemplate (const TemplatePattern& pattern, const juce::String& input,
                            std::vector<juce::String>& captures)
        {
            captures.clear();

            if (pattern.names.empty() || pattern.literals.size() != pattern.names.size() + 1)
                return false;

            const auto& literals = pattern.literals;

            if (! input.startsWith (literals.front()))
                return false;

            int pos = literals.front().length();
            const int end = input.length();

            for (size_t i = 0; i < pattern.names.size(); ++i)
            {
                const auto& next = literals[i + 1];
                int limit = -1;

                if (i + 1 == pattern.names.size())
                {
                    if (next.isNotEmpty())
                    {
                        if (! input.endsWith (next))
                            return false;

                        limit = end - next.length();
                    }
                    else
                    {
                        limit = end;
                    }
                }
                else
                {
                    if (next.isEmpty())
                        return false;

                    limit = input.indexOf (pos, next);

                    if (limit < 0)
                        return false;
                }

                if (limit <= pos) // arguments are captured non-empty
                    return false;

                captures.push_back (input.substring (pos, limit));
                pos = limit + next.length();
            }

            return pos == end;
        }

        juce::String localizeEngineMessageInternal (const juce::String& canonicalEn,
                                                    UiLanguage language, int depth);

        /** True for any non-ASCII character: in the localisation boundary that
            means RU text already produced by an earlier pass (the RU table is
            ASCII + Cyrillic only). */
        bool containsNonAscii (const juce::String& text)
        {
            for (auto c : text)
                if (c > 0x7E)
                    return true;

            return false;
        }

        /** Argument dictionary at the UI boundary (RU): well-known engine
            argument values (parameter/label names, action phrases, the
            `track ` owner prefix, `N input(s)` counts, the take-duration limit
            phrase) are translated; names, paths, ids and numbers stay verbatim. */
        juce::String localizeEngineArgument (const juce::String& name,
                                             const juce::String& value,
                                             UiLanguage language)
        {
            if (language != UiLanguage::Ru || value.isEmpty())
                return value;

            return detail::russianEngineArgument (name, value);
        }

        juce::String substituteTemplate (const TemplatePattern& localizedPattern,
                                         const juce::String& localizedText,
                                         const std::vector<juce::String>& sourceNames,
                                         const std::vector<juce::String>& captures,
                                         UiLanguage language, int depth)
        {
            if (localizedPattern.literals.size() != localizedPattern.names.size() + 1)
                return localizedText;

            juce::String result;

            for (size_t i = 0; i < localizedPattern.names.size(); ++i)
            {
                result << localizedPattern.literals[i];

                const auto& name = localizedPattern.names[i];
                int index = -1;

                for (size_t j = 0; j < sourceNames.size(); ++j)
                    if (sourceNames[j] == name)
                    {
                        index = (int) j;
                        break;
                    }

                if (index < 0 || (size_t) index >= captures.size())
                {
                    result << "{" << name << "}";
                    continue;
                }

                auto value = captures[(size_t) index];

                // Only nested errors/reasons are localised; names, paths and
                // numbers stay verbatim; known argument values go through the
                // RU argument dictionary.
                if (depth < maxEngineMessageDepth
                    && (name == "error" || name == "reason"))
                    value = localizeEngineMessageInternal (value, language, depth + 1);
                else if (name != "error" && name != "reason")
                    value = localizeEngineArgument (name, value, language);

                result << value;
            }

            result << localizedPattern.literals.back();
            return result;
        }

        template <typename Fn>
        void forEachEngineKey (Fn&& fn)
        {
#define RRS_VISIT_ENGINE_KEY(name) fn (TextKey::name);
            RRS_ENGINE_TEXT_KEYS(RRS_VISIT_ENGINE_KEY)
#undef RRS_VISIT_ENGINE_KEY
        }

        int templateSpecificity (const TemplatePattern& pattern)
        {
            int score = 0;

            for (const auto& literal : pattern.literals)
                score += literal.length();

            return score;
        }

        juce::String localizeEngineMessageInternal (const juce::String& canonicalEn,
                                                    UiLanguage language, int depth)
        {
            if (canonicalEn.isEmpty() || language == UiLanguage::En)
                return canonicalEn;

            // 1) Exact canonical strings (keys without placeholders).
            bool exactFound = false;
            juce::String exactResult;

            forEachEngineKey ([&] (TextKey key)
            {
                if (exactFound)
                    return;

                const auto en = uiText (key, UiLanguage::En);

                if (en == canonicalEn && ! en.containsChar ('{'))
                {
                    exactResult = uiText (key, language);
                    exactFound = true;
                }
            });

            if (exactFound)
                return exactResult;

            // 2) Leading `warning: ` / `error: ` prefix: the rest of the message
            //    is localised recursively and the prefix gets its RU display
            //    form (`предупреждение: ` / `ошибка: `); already-RU prefixes do
            //    not match and stay untouched.
            if (depth < maxEngineMessageDepth && language == UiLanguage::Ru)
            {
                for (const char* englishPrefix : { "warning: ", "error: " })
                {
                    const juce::String prefix (englishPrefix);

                    if (! canonicalEn.startsWith (prefix)
                        || canonicalEn.length() <= prefix.length())
                        continue;

                    const auto rest = canonicalEn.substring (prefix.length());
                    const auto localizedRest = localizeEngineMessageInternal (rest, language, depth + 1);

                    if (localizedRest == rest)
                        continue;

                    const auto localizedPrefix = detail::russianEnginePrefix (prefix);

                    if (localizedPrefix.isNotEmpty())
                        return localizedPrefix + localizedRest;
                }
            }

            // 3) Templates: pick the most specific (longest literal segments).
            bool templateFound = false;
            int bestScore = -1;
            juce::String bestLocalized;
            TemplatePattern bestLocalizedPattern;
            TemplatePattern bestSourcePattern;
            std::vector<juce::String> bestCaptures;

            forEachEngineKey ([&] (TextKey key)
            {
                const auto en = uiText (key, UiLanguage::En);

                if (! en.containsChar ('{'))
                    return;

                const auto sourcePattern = parseTemplate (en);

                if (sourcePattern.names.empty())
                    return;

                const int score = templateSpecificity (sourcePattern);

                if (score <= bestScore)
                    return;

                std::vector<juce::String> captures;

                if (! matchTemplate (sourcePattern, canonicalEn, captures))
                    return;

                const auto localizedText = uiText (key, language);
                const auto localizedPattern = parseTemplate (localizedText);

                if (localizedPattern.names.size() != sourcePattern.names.size())
                    return;

                bestScore = score;
                bestLocalized = localizedText;
                bestLocalizedPattern = localizedPattern;
                bestSourcePattern = sourcePattern;
                bestCaptures = captures;
                templateFound = true;
            });

            if (templateFound)
                return substituteTemplate (bestLocalizedPattern, bestLocalized,
                                           bestSourcePattern.names, bestCaptures,
                                           language, depth);

            // 4) "where: reason" fallback: path/prefix stays verbatim, only a
            //    known engine reason after ": " is localised. A prefix that
            //    already contains non-ASCII (Cyrillic) text was produced by an
            //    earlier localisation pass, so the suffix is left alone to keep
            //    the pass idempotent (e.g. `Could not create plugin: No such
            //    track.` -> `Не удалось создать плагин: No such track.` must not
            //    localise the `name` argument on a second call).
            if (depth < maxEngineMessageDepth)
            {
                std::vector<int> separators;

                for (int i = 0; i + 1 < canonicalEn.length(); ++i)
                    if (canonicalEn[i] == ':' && canonicalEn[i + 1] == ' ')
                        separators.push_back (i);

                for (auto it = separators.rbegin(); it != separators.rend(); ++it)
                {
                    const int pos = *it;
                    const auto prefix = canonicalEn.substring (0, pos);
                    const auto suffix = canonicalEn.substring (pos + 2);

                    if (prefix.isEmpty() || suffix.isEmpty())
                        continue;

                    if (containsNonAscii (prefix))
                        continue;

                    const auto localizedSuffix = localizeEngineMessageInternal (suffix, language, depth + 1);

                    if (localizedSuffix != suffix)
                        return prefix + ": " + localizedSuffix;
                }
            }

            return canonicalEn;
        }
    } // namespace

    juce::String localizeEngineMessage (const juce::String& canonicalEn, UiLanguage language)
    {
        return localizeEngineMessageInternal (canonicalEn, language, 0);
    }

    juce::String localizeEngineMessages (const juce::StringArray& canonicalEn, UiLanguage language)
    {
        juce::StringArray localized;

        for (const auto& message : canonicalEn)
            localized.add (localizeEngineMessage (message, language));

        return localized.joinIntoString ("  ");
    }

    juce::String sessionStatusText (const juce::String& lastError, UiLanguage language)
    {
        return localizeEngineMessage (lastError, language);
    }
}
