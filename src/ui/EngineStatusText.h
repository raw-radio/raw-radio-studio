// raw-radio-studio — engine error localisation boundary (P0.5b, architecture b).
//
// `src/studio` (Session::getLastError(), out-`error` strings, warning lists)
// stays canonical English: CLI, logs, RenderReport JSON and raw Tracktion/JUCE
// messages are never translated. The UI localises at display time through the
// `Engine_*` keys of UiText (EN table = verbatim engine strings, RU table =
// localised text, placeholders `{name}`, `{path}`, `{n}`, `{error}`, `{reason}`).
//
// Rules (all data-driven from the EN catalogue, no duplicated literals here):
//   * English UI -> the input is returned unchanged (no-op);
//   * exact EN match -> the RU entry of the same key;
//   * EN template match -> RU template with captured arguments; names, paths,
//     ids and numbers stay verbatim (`{name}`, `{path}`, `{n}`, `{m}`, `{k}`,
//     `{list}`, `{file}`, `{value}`, `{clip}`, `{where}`, `{vendor}`,
//     `{plugin}`, `{scope}`, `{param}`, `{limit}`, ...); only `{error}` /
//     `{reason}` arguments are localised recursively (bounded depth, nested
//     engine errors);
//   * RU argument dictionary (UiTranslationsRu.cpp::russianEngineArgument):
//     well-known argument VALUES of a captured template are translated at the
//     boundary - `{parameter}` / `{label}` (volume/pan), `{action}` (the known
//     `rejectAbMeasurementMutation` phrases), `{owner}` (`track ...` prefix ->
//     `трек ...`, the name stays verbatim), `{scope}` (`track N` / `bus "X"` /
//     `master` / `clip "X" on track N` -> `трек N` / `шина "X"` / `мастер` /
//     `клип "X" на треке N`), `{inputs}` (`N input(s)` -> `N вх`), `{limit}`
//     (`of N min` / `(no duration limit: reserving N min)`, incl. 1..9 min);
//     any unknown value is left verbatim;
//   * leading `warning: ` / `error: ` prefix: the remainder is localised
//     recursively and the prefix becomes `предупреждение: ` / `ошибка: `
//     (exact catalog keys that already carry a prefix still win);
//   * "where: reason" (e.g. `region 12: No such region.`, `tracks[1]: must be
//     an object`) -> the prefix before the last matching `": "` stays verbatim,
//     a known reason is localised. If the prefix already contains non-ASCII
//     (Cyrillic) text it came from an earlier localisation pass and the suffix
//     is NOT touched, so a second pass is idempotent even for a template whose
//     `{name}` argument looks like an engine message;
//   * anything unknown -> the input unchanged (fallback is idempotent).
//
// The boundary is display-only: CLI, logs, JSON reports and `Session`
// `lastError` stay canonical English, and classifiers compare EN before
// localisation.

#pragma once

#include <juce_core/juce_core.h>

#include "ui/UiLanguage.h"
#include "ui/UiText.h"

namespace rrs
{
    /** Localises one canonical English engine message for `language`
        (defaults to `currentLanguage()`). Never throws, never allocates on the
        audio thread (UI/message usage only). */
    juce::String localizeEngineMessage (const juce::String& canonicalEn,
                                        UiLanguage language = currentLanguage());

    /** Localises each entry of an engine warning list and joins the results
        with two spaces (the status-line separator used by MainComponent). */
    juce::String localizeEngineMessages (const juce::StringArray& canonicalEn,
                                         UiLanguage language = currentLanguage());

    /** Localises a stored `lastError` string for display. `SessionStatusText.h`
        wraps this for `Session` (the engine-free unit binary does not include
        `Session.h`). */
    juce::String sessionStatusText (const juce::String& lastError,
                                    UiLanguage language = currentLanguage());
}
