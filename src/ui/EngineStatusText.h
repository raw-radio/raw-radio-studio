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
//   * EN template match -> RU template with the captured arguments verbatim;
//     only `{error}` / `{reason}` arguments are localised recursively (bounded
//     depth, nested engine errors);
//   * "where: reason" (e.g. `region 12: No such region.`) -> the prefix before
//     the last matching `": "` stays verbatim, a known reason is localised;
//   * anything unknown -> the input unchanged (fallback is idempotent).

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
