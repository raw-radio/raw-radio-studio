# HANDOFF — эпик 9: разметка концерта → сведение и мастеринг

> **Снимок на 2026-12-30 (новый): 0.1.9 (`d27e1e4`, тег `v0.1.9-alpha`) собрана, dmg/AppImage
> выпущены, 0.1.9 установлена — awaiting owner acceptance.**
> `main` HEAD **`d27e1e4`** (`chore(release): bump version to 0.1.9 and add changelog entry`;
> содержит merge `d12f43c` — 0.1.9 polish: punch close/coverage safety N1–N6, reopen B1–B4,
> automation nits C1–C8, loop m1/m2/Alt-hover, MP3/CI LAME guard; ветка `fix/post-0.1.8-polish`
> от `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` + `6826b2f`; **14 файлов, +1634/−164**;
> ревью `approve with comments` → `6826b2f` → дельта `approve`; ASan 12/12 на `6826b2f`).
> **Установленная 0.1.9 (devops 2026-12-30, чистый снимок `d27e1e4`):** бинарь `2e384078…`
> 33 559 936 B, `--version` 0.1.9; dmg `dist/raw-radio-studio-0.1.9-macos-arm64.dmg` 15 646 771 B,
> mtime 2026-12-30 02:12:01 MSK, sha256 `5fae52d4c812984a2c08fed810df0ebfb665c2088c8998b5e0b1ac758622cd94`,
> `hdiutil verify` VALID, guard OK; AppImage 0.1.9 (105) `raw-radio-studio-0.1.9-x86_64.AppImage`
> 17 422 840 B sha256 `402ea15b…` (`--version` 0.1.9), `.deb` 14 042 278 B sha256 `25f39d42…`.
> **installed — awaiting owner acceptance**; **остаётся владельцу:** приёмка 0.1.9
> (`MANUAL_TEST_EPIC8.md` `[5]` 0.1.9-блок, `MANUAL_TEST_P2.md` §3d `[2-1d]`). Очередь: приёмка
> 0.1.9 → хвосты (FR-MX-4 pair, B4 name-ветка, C7/disabled-курсоры, `check-lame-bundle.sh`
> утилиты, CI-шаг LAME в Actions) → Epic 10 отложен. Детали: §1 «Артефакт установки», §7.48.
>
> **Снимок на 2026-12-28 (previous): automation lane Bézier handles fix (0.1.8, merge
> `3b8f2a5`) доставлен в `main`; 0.1.8 установлена — awaiting owner acceptance.**
> `main` HEAD **`3b8f2a5`** (`merge: automation lane Bezier handles — incoming + outgoing per
> point (TE single-scalar segment shape)`; ветка `fix/automation-bezier-handles` от `main`
> `97e0e59`: `53bac24` `fix(ui): two Bezier handles (in/out) per selected automation point`;
> **6 файлов, +691/−58**; ревью `approve with comments` — блокеров/мажоров нет; Mac fast-set 3/3
> (unit 323 / 280 851); Linux Release `ctest` 12/12 (501.98 s), ASan 12/12 (635.41 s),
> `automation:*` 45/2480; `add_test=12`; `--i18n` OK). Спека **1.47.0** (FR-AUT-6 note; changelog
> `[1.47.0]`). **Решения владельца (2026-12-27/28):** 0.1.6 и 0.1.7 **приняты** на установленных
> сборках; **Epic 10 / внешние устройства отложены** (FR-RTM-15 остаётся отменённым); **loop-record
> отложен**; XR18 — **two-pass** (4 FX при записи + 4 FX при работе/экспорте). Очередь: приёмка
> 0.1.8 (`MANUAL_TEST_P2.md` §3d `[2-1d]` «Два уса Безье») → хвосты (FR-MX-4 pair, 5c N1–N6,
> automation-ниты) → Epic 10 отложен.
>
> **Снимок на 2026-12-27 (новый): 0.1.7 (`bdafaf5`, тег `v0.1.7-alpha`) собрана, dmg/AppImage
> выпущены, 0.1.7 установлена — приёмка `MANUAL_TEST_MP3.md` у владельца.** `main` HEAD
> `bdafaf5` (`chore(release): bump version to 0.1.7 and add changelog entry`; содержит merge
> `fe4632f` — MP3-экспорт в студии: LAME 3.100 shared lib, ID3v2.3, verified 320 kbps
> companion для микса; ветка `feat/mp3-export` от `a9415cd`: `25f56aa` + `f13d01a` +
> `ac9902d` + `ef4bff4`; **90 файлов, +33122/−118**; ревью раунд 1 `changes requested` →
> дельта `approve`; Linux Release/ASan `ctest` 12/12, unit 322 / 280 794, integration 500;
> Mac fast-set 3/3; deb+guard OK). **Установленная 0.1.7 (`bdafaf5`, бинарь `cc27772a…`,
> dmg `d56a348a…`) содержит MP3-экспорт; AppImage 0.1.7 (105) пересобран с guard.** Очередь:
> приёмка `MANUAL_TEST_MP3.md` `[M0]`–`[M6]` → ранее pending приёмки → далее Epic 10
> devices. Спека **1.46.0**; ADR 0007; D35; NG11 переписан; FR-MST-8, NFR-L-6.
>
> **Снимок на 2026-12-26 (previous): 0.1.5 (`v0.1.5-alpha`) собрана, установлена, оба концерта
> восстановлены и проверены (§7.44).** `main` HEAD **`c0e30bd`** (`chore(release): bump version
> to 0.1.5 and add changelog entry`, тег `v0.1.5-alpha` запушен; содержит merge `7577cca` —
> recording-session reopen fix). **Установленная сборка 0.1.5**: `scripts/local-macos-build.sh
> --jobs 4 --test` — fast-set **3/3**, полная пересборка 5636 s (смена версии в CMake →
> все compile-флаги новые → ccache мимо), ccache 1425/3893 (36.60 %); бинарь sha256
> `17c660aa4cd66df4e40a53f5f0f489eb97cec8eca031b1e29b18f022fcfc598f` (33 387 632 B);
> dmg `dist/raw-radio-studio-0.1.5-macos-arm64.dmg` (15 416 212 B, sha256
> `3ee00f4b0e6362b33e2df5da7eb50ec13bab0da23a9295c39cf35fb0fbb0a8dc`, `hdiutil verify` VALID);
> atomic swap, quarantine снят, `--version` 0.1.5, Info.plist 0.1.5; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261226T162146Z/`
> (0.1.4 `aed06c0`, бинарь `b90c55e0…`). **Восстановление (headless, без `--rebuild-from-record`):**
> `concert-19-12-2026` — open: `repaired 12 concert clip(s)…`, verify **`ok:true`**, `tracks:13`,
> clips 13/13; `concert-19-12-2026-full` — verify **`ok:true`**, `tracks:10`, clips 10/10, бэкап
> `session.tracktionedit.bak-20261226T192153Z`; сырьё не изменилось. **installed — awaiting
> owner acceptance**; **остаётся владельцу:** перезапуск GUI и приёмка `MANUAL_TEST_0.1.4.md`;
> `rap-*`/`lissa-day-041226`/`concert-2026-12-12` — по желанию открыть после установки
> (`concert-2026-12-12` — с `cp -R studio studio.before-fix`), `studio.before-fix` не трогать.
> Детали: §7.44/§7.43.
>
> **Снимок на 2026-12-26 (previous): recording-session reopen fix (баг 0.1.4) — доставлено
> merge `7577cca` (§7.43).** `main` HEAD **`7577cca`** (`merge: recording-session reopen fix —
> clip offsets, stale input model, legacy rails (reconcile/remap)`; ветка
> `fix/recording-session-reopen` от `main` `3409c12`: `0a4f7cc` + `259d1fa` + `e348ba7`;
> **8 файлов, +2541/−146**; `src/studio/InputTrackModel.{h,cpp}`, `Session.{h,cpp}`,
> `src/main.cpp`, `tests/test_integration.cpp`, `tests/test_studio.cpp`, `tests/check_rebuild.py`)
> + текущий docs-коммит (локально, не запушен). Ревью `code-reviewer`: раунд 1 `changes
> requested` (M1 + миноры) → `259d1fa` → дельта changes (M1 residual) → `e348ba7` → дельта #2
> **`approve`** (5 миноров-не-блокеров). **Гейт 2 ASan на `e348ba7` (105):** сборка `rc=0`,
> полный `ctest` **12/12**, **612.22 s**; integration **492** кейса, targeted 15 кейсов passed;
> Mac fast-set 3/3 (10.23 s), unit `--count` 316, `check_ui_ascii.py src --i18n` OK,
> `add_test=12`. **Установленная сборка 0.1.4 (`aed06c0`, бинарь `b90c55e0…`, dmg `c42ec699…`)
> содержит баг — требуется новая сборка с фиксом (`7577cca`+) и переустановка** (решение о
> версии/теге — владелец/оркестратор). **Восстановление данных владельца** — §7.43 (бэкапов
> `.bak*` в `studio/` нет; оба `studio/` перезаписаны 0.1.4 26.12 11:02–11:08; открыть обе
> сессии сборкой с фиксом — чинит на месте; перед открытием ценных `~/concerts` — `cp -R studio
> studio.before-fix`, в т.ч. `concert-2026-12-12`). **Очередь:** новая сборка с фиксом →
> переустановка → восстановление/verify концертов → приёмка `MANUAL_TEST_0.1.4.md` (pending у
> владельца) → финальная приёмка Epic 8 фаза 5d. Детали: `HANDOFF_MIX_MASTERING.md` §7.43.
>
> **Снимок на 2026-12-25 (обновлён, previous): Epic 8 фаза 5c (punch-in/out) — код доставлен (§7.42).**
> `main` HEAD **`e7781fd`** (`merge: Epic 8 phase 5c — punch-in/out (plan, Session API,
> recording, auto-stop, loop-band UI)`; `--no-ff --signoff`; ветка `feat/e8-5c-punch` от `main`
> `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210` `feat(studio): E8-5c punch-in/out plan,
> Session API, recording, auto-stop and loop-band UI` + `6a4c58e` (tests/probe adaptation) +
> `cf3b768` `fix(studio): E8-5c review — effective punch window, prep auto-restore, overlapping
> clips, raw engine probes` + `6b0f693` `fix(studio): E8-5c delta review — partial-take punch
> restore, plan cleanup, test stability`; **10 файлов, +4401/−17**; новый `src/studio/PunchPlan.h`
> 256 строк). Ревью `code-reviewer`: раунд 1 **`changes requested`** (B1 partial punch оставлял
> немую дыру `[in,cursor)`; B2 стоп/отказ до захвата звука оставлял окно замьюченным; B3 два
> перекрывающихся клипа на armed-треке — второй мьютился целиком; B4 потеряны сырые
> engine-probe факты P5/P6/P10b/P11b; миноры) → `cf3b768` → дельта #1 **`changes requested`**
> (R1 ручной stop внутри окна оставлял немой хвост; M1–M6) → `6b0f693` → **дельта #2
> `approve`** (N1–N6 — не блокирующие follow-up'ы). **ASan-гейт на `6b0f693` (105):** сборка
> `rc=0`, полный `ctest` **12/12**, **602.32 s** (integration 543.69 s, unit 7.59 s); unit
> **316 / 278 897**; integration **481** кейс; targeted `punch*,loop band*,loop range*,record
> refused*,WavExport*` **51/51 (1380 asserts)**; Release targeted **51/51**, регресс
> `timeline:*,engine self-stop*,loop points survive*,WavExport*` **21/21 (477)**. Mac fast-set
> **3/3**; `python3 tools/check_ui_ascii.py src --i18n` → OK; `add_test=12`; 5a/5b-тесты не
> изменены (дифф аддитивный). **Epic 8 фаза 5c — delivered in code; фаза 5 (5a/5b/5c) code
> complete** (`PunchPlan.h` pure: min window 1.0 s / dead zone 0.5 s / rewind 1.0 s / threshold
> 0.1 s / eps 1e-6, effective window, split+mute plan, usable/cursor zones, auto-stop predicate,
> menu state/label rect; `Session` punch API flag `Edit::recordingPunchInOut`, mutual exclusion
> with looping, guards, open reset; `record()` punch guards range/short window/dead zone/
> concert/legacy-MIDI; prep split+mute in **one undo "Punch in/out"** + auto-restore on
> incomplete coverage; **full auto-stop** at punch-out, 10 Hz, eps 1e-6; band menu Arm/Disarm +
> `brand::error` 1 px frame/end posts + `PUNCH` 7 px + tooltip, click body while armed → error;
> 7 engine + 5 `Timeline_Loop*` keys EN/RU; unit 316, integration 481; review delta #2
> `approve`, N1–N6 follow-ups); **loop-record отложен (decision A)**; **остаток: 5d —
> docs (этот sync) / manual `[5]` / финальная приёмка / опц. финальный dmg**; per-phase dmg
> нет; **переустановка обязательна**. Ранее merge **`cc9cc0c`** (5b, `2d86720` + `831676a`; 11
> файлов, +2038/−54; `TimelineLoopBand.h`), merge **`116a4dd`** (5a, `0bdd55c` + `6d69c9c`; 8
> файлов, +1825/−8; `src/studio/LoopRangeMath.h`), merge **`e82514c`** (4, `0c521f6`; 12 файлов,
> +1272/−46; `TimeGridSnap.h`, `TimelineRulerControls.h`), merge **`6a80bec`** (3b, `9949f5e`;
> `InputMeterPairs.h`), **`678374a`** (3a, `ab6ed79` + `05aaa7b`; `RuntimeDiagnostics.h`),
> `e319528` (docs R7), `338ca03` (merge R7).
> **Установленная сборка (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) НЕ содержит
> E8-3/E8-4/E8-5 и R7** (собрана до них; installed — awaiting owner acceptance; **переустановка
> обязательна**; финальная dmg — по решению владельца; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/`).
> **Очередь: 5d** (manual `[5]` → финальная приёмка → опц. финальный dmg/переустановка по
> решению владельца); ручные приёмки `[3]`/`[4]`/`[5]` — pending; R7 acceptance — ручной;
> **in-app Assistant — отдельным решением владельца (правка NG12)**. Спека **1.44.0**.
> Детали: `EPIC8_GAPS.md` (фаза 5c), `MANUAL_TEST_EPIC8.md` `[5]`, `EPIC8_UX_SPEC.md`,
> `STUDIO_SPEC.md` 1.44.0, `HANDOFF_MIX_MASTERING.md` §7.42.
>
> **Снимок на 2026-12-25 (previous): Epic 8 фаза 5b (loop band в ruler, record-while-looping
> guard) — код доставлен (§7.41).** `main` HEAD **`cc9cc0c`** (`merge: Epic 8 phase 5b — loop
> band gestures/UI and record-while-looping guard (E8-5b)`; `--no-ff --signoff`; ветка
> `feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720` `feat(studio): Epic 8 phase 5b — loop
> band in ruler + record guard while looping` + фикс ревью `831676a` `fix(studio): Epic 8 phase
> 5b review — rollback tests, band/marker priority, minors`; **11 файлов, +2038/−54**; новый
> `src/ui/TimelineLoopBand.h` 341 строка). Ревью `code-reviewer`: 1-й раунд **`changes
> requested`** (M1 потеряно покрытие rollback-веток Defect 1 после guard; M2 конфликт band с
> маркерами в 6 px полосе; миноры) → `831676a` → **дельта-ревью `approve`** (нит-ы
> косметические). **ASan-гейт на `831676a` (105):** сборка `rc=0`, полный `ctest` **12/12**,
> **553.41 s** (integration 495.64 s, unit 7.69 s); unit **310 / 276 895**; integration **448**
> кейсов; targeted новых/затронутых **11/283** passed. Mac fast-set 3/3;
> `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12`.
> **Установленная сборка (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) НЕ содержит
> E8-3/E8-4/E8-5 и R7**; новая dmg — по решению владельца; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/`.
> Спека **1.43.0**. Детали: `EPIC8_GAPS.md` (фаза 5), `MANUAL_TEST_EPIC8.md` `[5]`,
> `EPIC8_UX_SPEC.md`, `STUDIO_SPEC.md` 1.43.0, `HANDOFF_MIX_MASTERING.md` §7.41.
>
> **Снимок на 2026-12-24: R7 mentor v1 (out-of-app) — доставлено merge `338ca03`
> (§7.37).** `main` HEAD `338ca03` (`merge: R7 mentor v1 — context export, opencode skill/agent,
> verifier (FR-MM-16, NG12)`; `feat/r7-mentor` от `main` `2a525b6`: `5d190fd` + фикс ревью
> `130db15`; 17 файлов, +3 445/−4) + текущий docs-коммит (локально, не запушен). **Установленная
> сборка (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) R7 НЕ содержит** (собрана до
> него; installed — awaiting owner acceptance; новая dmg — по решению владельца). **R7 статус:
> код доставлен; ручной прогон 5 acceptance A1–A5 с реальной Ollama/tool-calling моделью —
> pending у владельца** (`MANUAL_TEST_AGENT.md`). **Очередь: Epic 8 фаза 3 → фаза 4 (остаток) →
> фаза 5** (планы готовы, per-phase dmg не делать); R7 acceptance — ручной; **in-app Assistant —
> отдельным решением владельца (правка NG12)**. **P5-1 on-site — выполнено на 105 + macOS scan
> (кандидаты НЕ утверждены; pending: редактор LV2 в GUI, `ffmpeg ebur128`, −13.5 LUFS end-to-end,
> LSP mac); P5-2 — локальный репо `raw-radio-studio-stereo` (`543f279`, macOS 16/119 329,
> VST3/AU; remote/Linux/приёмка pending); пакет R — reclaim не нужен (хвоста нет, 218 014 B
> over-alloc), очистка кандидатов 12.22 GiB — решение владельца; P5-4 — приёмка pending у
> владельца.** Спека **1.39.0**. Детали: `EPIC9_GAPS.md` §5.6/§5.7, `MANUAL_TEST_AGENT.md`,
> `mentor/opencode/`, `PLUGIN_SET.md` §4/§4.5, `MANUAL_TEST_P5.md`, `EPIC8_GAPS.md` (E8-0.1),
> `MANUAL_TEST_EPIC8.md`, `STUDIO_SPEC.md` 1.39.0, `HANDOFF_MIX_MASTERING.md` §7.37.
>
> **Снимок на 2026-12-24 (обновлён): P0.5b — локализация ошибок/сообщений движка на границе UI
> — доставлено (merge `bcf2837` / `5c937d1` / `a922bbe`; P0.5b-1/2/3; архитектура (b), 395
> `Engine_*`; см. §7.34).** Ветка `feat/p0-5b-engine-i18n` от `main` `1dc1682`: `17c2f65` →
> **merge `bcf2837`**; `feat/p0-5b-engine-coverage` от `bcf2837`: `8434a64` → **merge `5c937d1`**
> (17 файлов, +1 202/−85); `feat/p0-5b-engine-rest` от `5c937d1`: `e78bde0` + фикс ревью `2af7021`
> → **merge `a922bbe`** (14 файлов, +1 354/−29). Ревью `code-reviewer`: **`approve with comments`**
> на каждом пакете (в 3 — m1 `{limit}` баг, m2 `{scope}`, m3 guard, m4 грамматика, m5 кэш, m6
> тесты; m1/m2/m4/m6 закрыты `2af7021`; m3/m5 — follow-up). **ASan-гейты (105, инкрементально):**
> `17c2f65` — сборка 1 394 s, `ctest` **12/12**, **`526.00 s`**; `8434a64` — сборка 1 386 s,
> `ctest` **12/12**, **`526.64 s`** (targeted ASan `ui engine text*,ui text*` 16/98 062;
> `engine status i18n*,automation:*` 43/2 329); `2af7021` — сборка 1 403 s, `ctest` **12/12**,
> **`531.32 s`** (integration 476.40 s; targeted ASan `ui engine text*,ui text*` 17/17 (141 422),
> integration `engine status i18n*` 1/1 (98)). **Числа (Release, 105):** unit **282 / 272 100**;
> integration `engine status i18n: UI surfaces localise engine errors under RU and stay canonical
> under EN` 1/1 (98); targeted 63/63 (2 543) после `2af7021`; Mac fast-set 3/3; `--i18n` OK;
> `add_test=12`. **Доставлено:** движок (`src/studio/**`) остаётся канонически **EN**; UI
> переводит при отображении через `src/ui/EngineStatusText.{h,cpp}` (`localizeEngineMessage`/
> `localizeEngineMessages`/`sessionStatusText`; inline `sessionStatusText(Session)` в
> `SessionStatusText.h`, алиас `sessionRefusalText`, `isConcertChannelLockRefusal` по EN) по **395
> ключам `Engine_*`** в каталоге `UiText` (`RRS_ENGINE_TEXT_KEYS` первым в `RRS_UI_TEXT_KEYS`;
> всего 1 347 = 952 + 395; EN-таблица = дословно строки движка, RU в `UiTranslationsRu.cpp`,
> fallback EN, EN-режим no-op); проводка в `MainComponent`, `FxPanel`, `MarkerListPanel`,
> `MixerPanel`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`, `AbReferenceUiModel`,
> `MasteringSettingsDialog`, `DevicePanel`, `ConcertRecordDialog`, `MixFileModel.h`,
> `PluginTransferUiModel.h`; классификаторы до локализации, `lastError`/out-`error`/JSON
> `RenderReport`/CLI/логи — EN; RU-словарь аргументов (`{parameter}`/`{label}`, `{action}` 23/23,
> `{owner}`, `{inputs}`, `{limit}` вкл. 1..9 мин, `{scope}`), `where: reason` + guard
> идемпотентности, префиксы `warning:`/`error:` → «предупреждение:»/«ошибка:», рекурсия только
> `{error}`/`{reason}` (глубина ≤ 3); `applyPlaceholders` single-pass; `check_ui_ascii.py`
> раскрывает вложенные key-макросы. **Не переводятся:** CLI, JSON-отчёт (`measureError`/
> `warnings`/`ok:false`), логи/диагностика, undo-имена, Tracktion/JUCE/ALSA/плагинные сырые
> тексты, технические коды/пути/имена; не все ~190 причин `MixRecipe` (частые фрагменты +
> where-путь verbatim; непокрытые/составные ` (skipped)` — fallback EN); `rollback
> incomplete:`/`unknown restore error`; лог-строки рекордера/составное xrun-warning; where-префикс
> с кириллицей. **Статус:** P0.5b (1/2/3) — код доставлен; ручная приёмка по
> [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md) §8 — **pending у владельца** (нужна сборка из
> `main` `a922bbe`+); установленная `f52f156` не менялась; новая dmg — по решению владельца.
> Спека **1.37.0**. **Очередь: P5-1 on-site проверка/выбор кандидатов (`PLUGIN_SET.md` §4) +
> P5-3.4 гайд/примеры → P5-2 свой плагин → пакет R → агент; приёмка P0.5b/P2/P4/`[5-3]` у
> владельца; фикс macOS-раннера отдельной строкой.** Детали — `EPIC9_GAPS.md` §5.4z11,
> `HANDOFF_MIX_MASTERING.md` §7.34, `PLAN_STUDIO_LEVEL.md` §1.5b, `STUDIO_SPEC.md` 1.37.0.
>
> Ранее — снимок на **2026-12-24** (**P5-3.1 mono-check measurement — доставлено merge `3f0acce`**:
> FR-MM-17/NG9; `--measure`/`.report.json` `measured` — аддитивные `monoSumIntegratedLufs`,
> `monoSumTruePeakDb`, `deltaStereoMonoLu`; движковый **2-канальный** метр на свёрнутом моно,
> дублированном в L/R (dual-mono); см. §7.33; ранее — **P5-0 docs — доставлено, docs-only:**
> ADR 0006 Accepted, `MONO_CHECK.md`, `MANUAL_TEST_P5.md`, `STUDIO_SPEC.md` 1.35.0 — §7.32).
> Ветка `feat/p5-3-mono-check` от `main` `45054a5` (P5-0 docs): `51962f8`
> (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) + `3284b4c`
> (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`) → **merge `3f0acce`**
> (`merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report
> (FR-MM-17, NG9)`; `--no-ff --signoff`; **8 файлов, +362/−1**; новый `src/studio/MonoSum.h`).
> Ревью `code-reviewer`: **`approve with comments`** на `3284b4c` (блокеров/мажоров нет; F1 —
> док-рассинхрон `MONO_CHECK.md` §2/§3/§4/§5/§7 (описывал 1-канальный метр, код — 2-канальный
> dual-mono) → закрыт этим docs-коммитом; m1 — нет автотеста CLI `--measure` (ручная проверка
> ок); m2 — `monoBuffer` аллоцируется и для моно-файла (безвредно, follow-up)). **ASan-гейт на
> `3284b4c` (105, инкрементально):** сборка `1 366 s`, `ctest` **12/12**, **`527.53 s`**
> (integration `473.45 s`, unit `7.43 s`); targeted ASan `mono check:*`, `mastering render*`,
> `WavExport*`, `render report*`, `region export*`, `stems export*`, `A/B reference:*` —
> **41/5 376**. Числа (Release, 105): unit **272 / 193 325** (Mac 272 / 193 312); targeted
> 41 cases (5 374 assertions); Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Что вошло:**
> `MonoSum.h` (pure inline: `foldGain = 0.5f`, `foldSample(L,R) = 0.5*(L+R)`,
> `foldStereoToMono`, `computeDeltaStereoMonoLu` — неконечное → 0); `WavFileMeasurements`
> (`Measurements`) аддитивно `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`
> (`= monoSumIntegratedLufs − integratedLufs`); `measureFileControlled` (общий путь `--measure`
> и фонового замера отчёта): один потоковый проход (`blockSize = 16384`, без загрузки в
> память), **второй `te::LoudnessMeter` (2 канала)** на свёрнутом моно: `mono = 0.5*(L+R)`
> **дублируется в L и R** (dual-mono → BS.1770 суммирует каналы как у стерео-файла; correlated
> `L=R` → delta 0, wide ≈ −3 LU, антифаза — коллапс); моно-файл — второй метр не создаётся,
> поля копируются из `integratedLufs`/`truePeakDb`, `delta = 0`; `>2` каналов — сворачиваются
> только первые L/R (стерео-`integratedLufs` при >2 каналах по-прежнему считает все);
> `monoSumTruePeakDb` — TP свёрнутого сигнала (дублирование TP не меняет); существующие
> поля/`valid`/`error`/cancel не тронуты; NG9 — только движковый метр. `RenderReport` — те же
> 3 поля в JSON `measured` аддитивно; при `measureError` — `measured:null`, `ok:false`,
> `measureError`, новых ключей нет. `main.cpp` `--measure` печатает 3 поля аддитивно
> (пользовательского `--help` по полям нет — только шапка-комментарий). **Тесты:** unit
> `mono check: fold-down arithmetic and stereo/mono delta` (17), `render report:*` (81, вкл.
> failure без новых ключей); integration `mono check: engine meter on folded mono and delta
> contract` (реальные WAV: correlated / anti-phase / wide / mono / 4 канала / тишина /
> отсутствующий файл), `mastering render:*` расширен; регресс 41/5 374; существующие тесты не
> ослаблены. **Фактические значения** (48 кГц/24 бит, 1.5 с, амплитуда 0.5; движковый метр):
> correlated `L=R` (440 Гц) → `delta = 0.0`, `monoSumIntegratedLufs = −6.7036` (=
> `integratedLufs`), `monoSumTruePeakDb = −6.0206` (= TP); wide (L 440 / R 660) → `delta =
> −3.0104`, `monoSum = −9.6367` (стерео `−6.6263`), TP `−6.439`; anti-phase (`L=−R`) →
> `monoSum = −100` (floor), `monoSumTruePeakDb = −100`, `delta = −93.2964`; моно-файл → поля =
> существующим, `delta = 0.0`; hard-panned/односторонний стерео → `delta ≈ −3.01 LU` (важно
> для интерпретации); 4 канала → `monoSum` не зависит от ch3/ch4 (равен correlated
> stereo-измерению); тишина → `−100/−100`, `delta = 0`; отсутствующий файл → invalid (как
> раньше). **Follow-up'ы (не блокеры):** F1 docs-синк (этот коммит); m1 — автотест/смоук CLI
> `--measure`; m2 — не аллоцировать `monoBuffer` для моно-файла; P5-1 on-site внешних плагинов;
> P5-2 свой плагин; P5-3.4 гайд/примеры `MIXING_GUIDE §6.1`; ручная приёмка `[5-3]` на новой
> сборке. Спека **1.36.0**. **Очередь: P5-1 on-site проверка/выбор кандидатов
> (`PLUGIN_SET.md` §4) + P5-3.4 гайд/примеры → P5-2 свой плагин → P0.5b → пакет R → агент;
> приёмка P2/P4/`[5-3]` у владельца; фикс macOS-раннера отдельной строкой.** Детали —
> `EPIC9_GAPS.md` §5.5/§5.6, `HANDOFF_MIX_MASTERING.md` §7.33, `PLAN_STUDIO_LEVEL.md` §5.5,
> `MONO_CHECK.md`, `MANUAL_TEST_P5.md`, `MIXING_GUIDE.md` §6.1/§10.2.
> Ранее — снимок на **2026-12-24** (**P4-4 per-session mastering settings and dialog — доставлено merge
> `804fac8`**; **P4 (P4-1..P4-4) полностью доставлен в части кода**; ветка
> `feat/p4-4-mastering` от `main` `b707f37` (UX-спека `docs/UX_MASTERING_SETTINGS.md`): `40a3902`
> (`feat(studio): P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`) +
> фиксы ревью `075f7c4` (M1 + m1–m4), `57a6f4d` (M-new + m-a–m-e) → **merge `804fac8`** (`--no-ff
> --signoff`; **21 файл, +3 459/−121**; новые `src/studio/MasteringTargets.h`,
> `src/ui/MasteringSettingsModel.h`, `src/ui/MasteringSettingsDialog.{h,cpp}`,
> `src/ui/ActionRowLayout.h`, `assets/icons/sliders-horizontal.svg`). Ревью `code-reviewer`: 1-й
> раунд **`changes requested`** (M1 — `--true-peak` на plain-сессии не включал
> `normaliseByLUFS`, флаг инертен; m1 — rollback при ошибке `save()` оставлял failed-транзакцию в
> redo; m2 — callback диалога без `sessionSerial`; m3 — тест-гэпы/точность/CLI-бинарник; m4 —
> locale-зависимый `strtod` в `parseNumeric`) → `075f7c4` → дельта `changes requested`
> (M-new — `saveInternal(false)` без лифта monitoring bypass/bus-listen → временное состояние
> утекало в `.tracktionedit` + bypass оставался; m-a — порядок проверок в callback; m-b —
> тест silent-rename-fail; m-c — fallback текста ошибки; m-d — CLI-парсер `strtod`; m-e — ниты)
> → `57a6f4d` → дельта **`approve with comments`** (блокеров/мажоров нет; follow-up'ы ниже).
> **Гейт ASan на `57a6f4d` (105, инкрементально):** сборка `1 377 s`, `ctest` **12/12**,
> **`513.82 s`** (integration `463.77 s`); targeted ASan `mastering settings:*`,
> `mastering render*`, `WavExport*`, `A/B reference:*` — 40/40 (5 513). Числа (Release, 105):
> unit **271 / 193 303** (Mac 271 / 193 290); `mastering settings:*` **10/10 (454)**; регресс
> **150/150 (10 131)** (`mastering render*`, `WavExport*`, `region export*`, `stems export*`,
> `A/B reference*`, `reference A/B UI panel*`, `mix recipe*`, `mix scenes*`, `automation:*`,
> `markup:*`, `meters:*`, `concert session:*`); Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
> **Доставлено:** `MasteringTargets.h` (pure: `WavExportMastering`/`defaultMastering()` перенесены
> из `WavExport.h`, `MasteringSettings`, `validate`/`parseNumeric`/`canonicalize`/`toJson`/
> `fromJson`/`sameSettings`/`toWavExportMastering`/`applyCliOverrides`; диапазоны target
> **−70.0…0.0**, ceiling **−30.0…0.0**, дефолты `{true, −13.5, true, −1.0, false}`; `parseNumeric`
> — ручной ASCII decimal-парсер без locale, принимает `,`/`.`, отвергает экспоненту/ведущую
> точку/мусор; JSON 5 ключей, per-field default, `dither` всегда false; stored-цели квантуются к
> **0.1 дБ**; `--true-peak [ceiling]` → `normaliseByLUFS=true` + `limitTruePeak=true` + ceiling,
> `--plain-render` → оба false, конфликт → exit 2). Session: корневое свойство `.tracktionedit`
> **`rrsMasteringTargets`** (JSON; не recipe/scene/notes/app-settings; переживает save/open);
> `getMasteringSettings()`/`setMasteringSettings(settings, error)` (+ алиасы
> `get/setMasteringTargets`, `masteringForSession`); валидация до мутации; одна undo-транзакция
> `"Mastering settings"` + save; равное значение — no-op; A/B guard
> (`rejectAbMeasurementMutation("change mastering targets", &error)`); **тихое сохранение**
> `saveInternalQuietLiftingTransients()` — снимает monitoring bypass и bus-listen до записи, без
> модалок, подтверждает запись (timestamp/probe + clean); откат при ошибке через
> `undoCurrentTransactionOnly()` (без redo-мусора) + восстановление dirty (`resetChangedStatus`,
> если было clean); fallback-ошибка `"Could not save the session."`. CLI (`main.cpp`): база =
> `session.getMasteringSettings()` если Edit открыт, иначе `defaultMastering()`;
> `applyCliOverrides` поверх; флаги в сессию не пишутся; значения — `parseNumeric`; проверено
> бинарём на 105: plain-сессия (`false/-15/false/-2`) + `--true-peak -0,5` → отчёт
> `normaliseByLUFS:true, normaliseToLevelDb:-15.0, limitTruePeak:true, truePeakCeilingDb:-0.5,
> dither:false`; `--plain-render` → оба false; `--normalise-lufs -14,5` → `-14.5`;
> `.tracktionedit` md5 не изменился. GUI: `exportSession`/`exportRegion`/Markup `Export mix`
> используют `masteringForSession(session)`; `beginWavExport` больше не подставляет
> `defaultMastering()`; стемы/multitrack/raw — без mastering; отчёт `targets.*` = фактические
> значения рендера; `dither` всегда false. UI: `MasteringSettingsDialog` — модальный 440×330
> (`DialogWindow::LaunchOptions`, native title bar, Esc=Cancel, Enter=OK, root-focus, explicit
> Tab 1..7): `[x] Normalise by LUFS` (слот 190) + `Target (LUFS)` (96) + TextEditor 72×22 + hint
> −70…0; `[x] Limit true peak` + `Ceiling (dBTP)` + TextEditor + hint −30…0; статичная строка
> `Dither: off (24-bit)` без тумблера + тултип; caveat hold-back (gain hold-back, не brickwall) +
> CLI-override note; строка сообщения; `Reset to defaults` | `Cancel` | `OK`; состояния
> default/dirty/plain/invalid/saving-failed/no-change; валидация (`,`→`.`, строгий парсинг,
> диапазон, фокус в проблемное поле, диалог открыт); OK → `setMasteringSettings` → Close +
> статусы (`Mst_SavedStatus`/`Mst_SavedNoCeilingStatus`/`Mst_SavedPlainStatus`/
> `Mst_SaveFailed{error}` — диалог открыт); Reset — только поля; Cancel/Esc — ничего; stored
> канонизируется в ctor. Точки входа: icon-only `masteringButton`
> (`assets/icons/sliders-horizontal.svg`) в тулбаре `MainComponent` после `stemsButton`, тултип
> `Main_MasteringTip`; пункт `Mastering settings...` (`Marker_MenuMastering`, id 4) в
> `MarkerListPanel::showExportMenu` через `onOpenMasteringSettings`; disabled при
> `anyExportBusy()` (вкл. A/B-замер) и без сессии; `openMasteringSettings()` захватывает
> `sessionSerial` + `SafePointer` в callback (serial проверяется первым → тихий отказ при
> смене/закрытии сессии, затем `Common_NoOpenSession`); `ActionRowLayout.h` — адаптивный gap
> (8→6), чтобы 5-я кнопка группы не давала второй ряд на 1100×820 (EN/RU). i18n: **28 новых
> ключей** EN/RU (`Main_BtnMastering`, `Main_MasteringTip`, `Marker_MenuMastering`, `Mst_*`),
> `Common_Ok`/`Common_Cancel` переиспользованы; `--i18n` OK. Тесты: unit 271 / 193 303 (+4
> cases), integration `mastering settings:*` 10/10 (454) (per-session targets save/open и не в
> recipe/scene/notes, GUI-рендер/отчёт, CLI override вкл. plain+`--true-peak`, invalid без
> мутации, undo/no-op, A/B guard, rollback при ошибке save вкл. silent rename fail,
> bypass/bus-listen lift перед quiet save, dialog phase/precision/no-change), регресс 150/150
> (10 131). **Решения:** R6-9 dither — подтверждено **off at 24-bit** (фиксировано, без
> тумблера/CLI v1; `targets.dither=false`); brickwall/−13.5 LUFS — свой DSP не пишем (NG9/D34),
> внешний лимитер в мастер-цепи через существующий хост или `cm`/ffmpeg вне студии;
> per-session targets — в свойстве Edit `rrsMasteringTargets`; **precedence CLI > session >
> defaults**; stored-цели квантуются 0.1 дБ, CLI override и отчёт рендера — точные. PLUGIN_SET
> (FR-MM-15): конкретные VST-кандидаты **не утверждены** (research `scout` в работе; имена не
> выдумывать), создан `docs/PLUGIN_SET.md` (цели, критерии допуска, процедура проверки,
> кандидаты TBD, установка/скан, путь без плагина через `cm`/ffmpeg; бинарники не бандлятся).
> **P4 (P4-1..P4-4) полностью доставлен в коде**; ручная приёмка P4 (`MANUAL_TEST_P4.md`
> `[4-1]`–`[4-4]`, вкл. визуал диалога/тулбара/RU) — pending у владельца; новая dmg — по решению
> владельца. Установленная `f52f156` не менялась. **Follow-up'ы P4-4 (не блокеры):** свести
> лифт bypass/bus-listen в один приватный хелпер (`save()`/`saveAs()`/quiet; `saveVerified()`
> pre-existing без лифта); в `USAGE` отметить CLI-формат чисел (`,`/`.`, без экспоненты/ведущей
> точки); убрать мёртвую ветку `editFile == File()` в helper / ранний выход
> `isWriteSuppressed()` до probe; pre-existing флейка `bypass: autosave lifts and restores the
> monitoring bypass` (2/8 прогонов на Mac под нагрузкой — не P4-4); реальный запуск
> диалога/модальность — ручной пункт; silent-fail тест на root/Windows пропускается
> (`MESSAGE`); Windows-ветка не собиралась. Ранее открытые follow-up'ы P4-1..P4-3 —
> сохраняются (§7.25–§7.28). `main` HEAD `804fac8`.
>
> Ранее — **снимок на **2026-12-24** (**P4-3c reference A/B panel UI — доставлено merge `922a110`**; **P4-3
> полностью доставлен в части кода (P4-3a `d94d6c8` + P4-3b `bf40b03` + P4-3c `922a110`)**;
> ветка `feat/p4-3c-ab-ui` от `main` `cd0da4f` (UX-спека `docs/UX_AB_REFERENCE.md`): `6de5706`
> (`feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)`) + фиксы ревью
> `c4384e9`, `9996aad`, `c5bd920` → **merge `922a110`** (`merge: P4-3c reference A/B panel UI,
> model and i18n (FR-AB-1…5)`; `--no-ff --signoff`; **16 файлов, +4 053/−6**; новые
> `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`). Ревью `code-reviewer`:
> 1-й раунд **`changes requested`** (M1 selection pin не сбрасывался; M2 `composeRows` терял meta
> в measuring/cancelling; M3 raw-`this` в асинхронном `FileChooser`-callback `chooseAbReference`;
> M4 selection-span без clamp по длине Edit; m1 `Ctrl+T` на Mac; m2 repaint при смене только
> имени/пути эталона; m3 loader failure без `onStatus`; m4 прямые load-методы без проверки
> lock/`exportBusy`) → `c4384e9` (найден и исправлен LevelMeasurer UAF в `buildConcertEdit`) →
> дельта `changes requested` (B1 UAF оставался в `beginConcertRecording`/`removeAudioTrack`/
> `removeCueMix`/`discardNewInstrumentTrack`; M1 смена `pinned` без repaint; m1 stale
> `localLoadError`; m2 hotkey-тест) → `9996aad` → дельта `changes requested` (B1 early-failure
> `buildConcertEdit` + `openConcertSession` `edit.reset()` без detach; M1 тест attach метра до
> удаления; m1 submix move; m2 master-meter identity) → `c5bd920` → дельта **`approve with
> comments`** (блокеров/мажоров нет; follow-up'ы ниже). **Гейт ASan на `c5bd920` (105,
> инкрементальная сборка 1276 s):** `ctest` **12/12**, **`503.35 s`** (integration `453.07 s`);
> targeted ASan `meters:*`, `concert session:*`, `A/B reference:*`, `reference A/B UI panel:*` —
> 30/5 221 (на `9996aad` `501.68 s` — не канон). Числа (Release, 105): unit **267 / 189 349**
> (Mac 267 / 189 336); targeted **104 / 8 740** (`meters:*`, `concert session:*`, `A/B
> reference:*`, `reference A/B UI panel:*`, `master loudness:*`, `master chain:*`, `WavExport*`,
> `automation:*`, `clipEdits:*`, `markup:*`); B1-тесты **2 / 43**; `concert session:*` 10/181;
> Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Доставлено:** панель **`ReferenceAbPanel`** —
> компактный бар **56 px** (3 строки 22+14+14, padding 10×3) в правой колонке над нижней панелью
> (не внутри `MixerPanel`; master-бюджет 220/22/25 и пресеты не тронуты); видим
> `!concertMode && hasEdit && (tracks>0 || hasAbReference()) && height ≥ 142 (56+6+80)`; скрыт в
> concert-recording/без треков/малой высоте; контент ≥684 px с overflow-тирами (name ellipsis →
> скрытие scope-группы → icon-only load → клиппинг); row1: `[A/B] [source] filename…` +
> `[Session][Selection] [MIX][REF] [Measure|Cancel] [Clear] [Load default] [WAV...]` (painted-чипы
> 22 px, hover/disabled/active/pressed, hit = rect, тултипы), row2 статус
> (hint/notMeasured/measuring NN%/measuredLine/cancelling/error/loadError), row3 deltas + meta
> (rate kHz / ch / dur / дата UTC), 2 px accent-прогресс; timer 15 Гц + `ChangeListener` (кэш
> строк, paint без чтения Session), `TooltipClient`. Состояния `abrefui` (pure
> `AbReferenceUiModel.h`): приоритет `locked > exportBusy > loadError > empty/loaded/measured(+error)`;
> `classifyMeasurementDone` (`ok==true` → success; иначе точный `err=="Cancelled"` → cancelled;
> иначе error); measuring/cancelling по `isEditLockedByAbMeasurement()` + локальный
> `cancelRequested`; span: `Selection` если `hasSelection()`, иначе `Session` (0..длина Edit) с
> clamp `[0, editLength]`, нормализация; pin Selection сбрасывается при исчезновении выделения и
> не «воскресает»; scope-подпись фиксируется на успехе; пустой `comparison.evaluated.label` →
> scope-подпись панели; loader failure (`!hasAbReference() && info.error`) → `loadError` (не
> empty); ошибка поверх валидного эталона — старый остаётся, ошибка в row2; stale `localLoadError`
> не маскирует новый async loader failure (приоритет `info.error`, `onStatus` один раз, без
> спама). Контролы: `Load default` — `getStudioProject()->getRoot()` +
> `rrs::ab_reference::findDefaultAbReference` + `loadAbReference` (disabled без cm-корня +
> `Ab_NoProjectTip`); `WAV...` — `FileChooser *.wav`/`Kind::reference` +
> `LastDirectoryStore::Kind::reference`, callback с `SafePointer<MainComponent>` + `serialAtOpen` +
> `actionEnabled(chooseFile)`; `Clear` → `clearAbReference()` (не сохраняется); `MIX↔REF` →
> `setAbMonitorMode`/`toggleAbReference`; `Measure` → `startAbMeasurement(start,end,error,done)`;
> `Cancel` → `cancelAbMeasurement()` + `Ab_Cancelling`; `T`-хоткей MIX↔REF (после
> `anyExportBusy()`, под transport-gate, без модификаторов — `abHotkeyModifiersClear` вкл. `Ctrl`
> на macOS, repeat-guard, без эталона не потребляет); `setExportBusy` на чужие экспорт/стем/регион;
> собственный lock — панель активна (только Cancel), остальные панели/транспорт заблокированы
> `anyExportBusy()`; `editlock::lockedPanels` остаётся **7**; ошибки движка EN под i18n-префиксами
> `Ab_Failed`/`Ab_LoadFailed`. **i18n:** 38 новых ключей `Ab_*` EN/RU (EN ASCII, RU в
> `UiTranslationsRu.cpp`, бюджеты; `Common_Cancel`/`Fx_BusyText` переиспользованы);
> `last directory: reference`. **Session (bonus P4-3c, LevelMeasurer UAF):** причина «спина»
> `LevelMeasurer::removeClient` в `Session::close()` — dangling meter-клиенты при
> удалении/пересборке треков: `detachMeters()` перед **каждым** `edit->deleteTrack`
> (`removeAudioTrack`, `buildConcertEdit`, `beginConcertRecording`, `discardNewInstrumentTrack`,
> `removeCueMix`), early-failure `buildConcertEdit` больше не привязывает метры (detached,
> `metersTrackCount==-1`), `openConcertSession` failure-ветки (`persist=false && !reopen` —
> `detachMeters()` + partial Edit; `persist=true` — `detachMeters()` перед reset),
> `beginConcertRecording` failure `track==nullptr` — defensive detach до reset;
> `refreshMetersIfNeeded()` сверяет `metersMatchCurrentTracks()` (размер/порядок/`measurer ==
> &track->getLevelMeterPlugin()->measurer` + master identity `masterMeterPlugin` в master list),
> refresh после `addTrackToSubmix`/`removeTrackFromSubmix`; defensive `detachMeters()` (removeClient
> только для живого measurer); test-hook `setConcertBuildFailForTests`; ASan-регрессы (`meters:
> track deletion paths detach and re-attach meter clients (P4-3c B1)` 1/10, `concert session:
> build failure leaves meters detached and close is safe (P4-3c B1)`). **Тесты:** unit `A/B UI
> model:*` (8 `TEST_CASE` — grep `tests/test_studio.cpp`), i18n-бюджеты 38 ключей, `last directory:
> reference`, `mixer layout` регресс; integration `reference A/B UI panel:*` (3 `TEST_CASE`:
> load default/choose/clear/measure/cancel/error/loader fail/export busy/visibility, pin/meta/
> repaint/`Ctrl+T`/span clamp), `A/B reference:*` 16/4 753, `meters:*`, `concert session:*`;
> регресс `master loudness*`, `master chain*`, `WavExport*`, `region export*`, `mastering render*`,
> `automation:*`, `clipEdits:*`, `markup:*` — зелёные. **Ручная приёмка `[4-3c]`** (визуал/RU/
> click-free MIX↔REF/T на реальном устройстве, `lissa-day-041226` read-only) — pending у
> владельца; новая dmg — по решению владельца. **Follow-up'ы (не блокеры):** B1-тесты на
> фиксированных 150 ms (polling до условия/дедлайн или хук refresh); `hasTrackMeterClientForTests()`
> проверяет непустой measurer, не identity с живым плагином; defensive `detachMeters()` — fallback,
> не строгая гарантия; `metersMatchCurrentTracks()` не проверяет master при `masterMeter==nullptr`;
> `decideAbHotkey`/`keyPressed` e2e тест; Session-мутаторы без guard (`storeMonitorLimiterState`/
> `loadMonitorLimiterState`/`ensureAudioDeviceOpen`, editor-хелперы); слабые cue/convert guard-тесты;
> `close()` при активном замере + `routingSavePending` edge; `ab`-блок в отчёте из GUI v1 не
> пишется (`WavExportRange::abReport` не передаётся); `getAbReferenceInfo().measured` не
> заполняется; Windows-ветка не собиралась; ручной звук/click-free — вручную. Установленная
> `f52f156` не менялась. `main` HEAD `922a110`.

> Ранее — снимок на **2026-12-23** (**P4-3b reference A/B core — доставлено merge `bf40b03`**; модель
> P4-3a — `d94d6c8`; ветка `feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5` (`feat(studio):
> P4-3b reference A/B plugin, streaming sync, session API and report`) + фиксы ревью `a755850`,
> `858b600`, `b3642ec` → **merge `bf40b03`** (`merge: P4-3b reference A/B plugin, streaming sync,
> session API and report (FR-AB-1…5)`; `--no-ff --signoff`; **17 файлов, +5 173/−34**; новые
> `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`). Ревью `code-reviewer`:
> 1-й раунд **`changes requested`** (M1 offline isolation/restore; M2 master gain/pan; M3
> sample-rate race; M4 Edit not guarded; миноры) → `a755850` → дельта **`changes requested`**
> (M2 блокер: master-автоматизация/побочные эффекты `setParameter`; M4 неполный; `error`
> out-параметр; ложноположительный `mutError`; тесты) → `858b600` → дельта **`changes requested`**
> (M4: остались `setMonitoringBypass`/`removeInstrument`/`convertTrackToMidi`/cue/submix/send/
> `setTrackMakeupDb`/метроном/presets/routing persist; `&error`; тесты) → `b3642ec` → дельта
> **`approve with comments`** (блокеров/мажоров нет; follow-up'ы ниже). **Гейт ASan на `b3642ec`
> (105, инкрементальная сборка):** сборка 1140 s, `ctest` **12/12**, **492.68 s** (integration
> 442.46 s, unit 3.45 s; на `858b600` 490 s — не канон). Targeted ASan: `A/B reference:*`
> 16/4 753, `master chain*` 3/111, `master loudness*` 1/549, unit `A/B *` 6/2 258. Числа (Release,
> 105): unit **258 / 185 834**; `A/B reference:*` **16 / 4 753**; регресс зелёный (`master
> loudness*` 1/549, `master chain*` 3/111, `bypass: monitoring bypass*` 2/58, `WavExport*` 7/138,
> `mastering render*` 7/168, `region export*` 6/184, `mix recipe*` 24/1 292, `mix scenes*` 13/441,
> `automation:*` 37/2 011, `markup:*` 23/612, `clip plugins*` 8/597, `Epic 4*` 6/169, `offline
> export restores*` 1/15); Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Доставлено
> (FR-AB-1…5 core):** `AbReferencePlugin` (`te::Plugin` `xmlTypeName="rrsAbReference"`,
> system-insert в master-цепи после loudness meter/до master volume, без undo; read-only
> стриминг: loader thread — join в деструкторе/`stop`, `AudioFormatReader`, линейный ресемпл в
> session rate, mono→L/R/first two, bounded SPSC ring 65536/backpressure; синхронизация по
> `rc.editTime` (`t→t`; короче — тишина, длиннее — обрезка), equal-gain crossfade ~10 мс,
> fade-out→resync→fade-in на seek/loop/stop-start/underrun; bypass в `rc.isRendering ||
> edit.isRendering()`; master mute глушит и эталон; attenuation-only match gains (`<=0`);
> атомарные счётчики; sample-rate epoch/`streamRate`; loader failure state
> `hasReferenceLoadError()`/`getAbReferenceInfo().error`), `AbCrossfade.h` (чистая equal-gain
> математика; unit `A/B crossfade math…`), `AudioEngine.cpp` (`createCustomPlugin`);
> `Session`: `ensureMasterAbPlugin()` на open (fail-closed «master chain is full…»; старый
> 16-plugin проект открывается с warning; A/B — постоянный system-slot → user slots 12), API
> `loadAbReference`/`clearAbReference`/`hasAbReference`/`getAbReferenceInfo`/`setAbMonitorMode`/
> `getAbMonitorMode`/`toggleAbReference`/`getAbComparison`/`startAbMeasurement`/
> `cancelAbMeasurement`/`isAbMeasuring`/`getAbMeasurementProgress`/`getAbReportSnapshot(range)`/
> `stopAbForRender`/`clearAbForRender`; A/B transient (ValueTree плагина нейтральный/без
> пути/измерений; reopen → Mix/без эталона; не в recipe/scene/notes); исключён из
> `getMasterPlugins`/`getMasterBuiltinPlugins`/`isProtectedPluginForAutomation`/recipe/scene/
> `pluginsExact`/master move/remove/automation/bypass/`masterChain` отчёта; late-install
> получает `setMasterMuted`; master mute sync глушит эталон. Фоновый замер
> (`startAbMeasurement`): offline-isolation как у экспорта (`captureTransportForOfflineRender`,
> `clearCueMixListening`, `clearMonitoringBypass`, `setSoloBypassForRender(true)`,
> `stopAbForRender`) + restore на success/cancel/ошибке старта (shutdown — Edit заменяется, не
> восстанавливает); temp mix — offline plain render без monitor limiter во временный файл ОС (не
> `studio/Renders`, не deliverable) + `measureFile`; reference — потоково `te::LoudnessMeter` по
> span (`t→t`, короче — тишина) с **post-master transform** статических master volume/pan
> (`te::getGainsFromVolumeFaderPositionAndPan`, gainL/gainR к каналам reference — без мутации
> живых master-параметров); отказ до мутаций при master vol/pan automation points/recording/
> mode≠read (`"Disable master volume/pan automation before an A/B measurement."`) и при
> `masterMuted` (`"The master is muted: unmute it before an A/B measurement."`);
> `getAbReportSnapshot` non-finite range → invalid, `label` NFC; `loadAbReference` валидирует
> файл до `cancelAbMeasurement()`; cancel/progress ≤1 с (кроме длинного прохода `measureFile`);
> temp cleanup; `callAsync` (shared state); autosave/save пропускаются; Edit lock:
> `isEditLockedByAbMeasurement()`, `anyExportBusy()`/`editlock::editActionsLocked` (4-арг.
> перегрузка), единый `rejectAbMeasurementMutation` в **207** местах (save/saveAs/createNew/open/
> undo/redo/клипы/маркеры/сцены/автоматизация/плагины/MIDI/routing/input/cues/submix/метроном/
> transport/presets/service-мутаторы; out-`error` передаётся `&error`; `lastError` совпадает;
> `"Cannot modify the session while an A/B measurement is running."`); осознанно разрешены
> `cancelAbMeasurement`/`close`/A-B-управление/const-getters/`setSelectionSeconds`/
> `clearSelection`/`setAutosaveIntervalSeconds`/`setPresetDirectory`. `WavExportRange::abReport`
> (optional) → `RenderReport` пишет `"ab"` только при явно переданном валидном snapshot (иначе
> поля нет; не из глобального состояния); `RegionExport`/`MainComponent` —
> `stopAbForRender()`/`clearAbForRender()` до/после экспорта (+ bypass плагина). Тесты: unit +1
> (`A/B crossfade math`); integration +8 базовых +8 review (`A/B reference: load is read-only and
> leaves cm root untouched`, `…switching mix/reference is sample-aligned and click-free`,
> `…matched loudness equalises integrated readings and reports deltas`, `…never enters render,
> stems, recipe or scene`, `…state is not persisted across save/open`, `…render report includes ab
> block only for matching scope`, `…master chain full refuses A/B loading cleanly`, `…cancel/timeout
> of measurement leaves no temporary deliverable` + review: offline playback/Solo/bypass isolation,
> ±6 dB/pan/asymmetric stereo/mono + automation/mute refusals, sample-rate 44.1/96 + reverse order,
> edit lock guard sweep incl. clip/marker/automation/undo/cue/submix/setMonitoringBypass/
> setTrackMakeupDb/metronome, late mute, loader failure, NaN range/NFC). **Follow-up'ы (не
> блокеры):** `storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen` (+
> editor-хелперы `showPluginEditor`/`acquire*PluginEditor`) ещё без guard или private; часть
> cue/convert guard-тестов слабая (создавать cue/input до lock + проверять `lastError`); `close()`
> во время активного замера при `routingSavePending` может потерять отложенный routing; опц.
> M2-кейс с разными mix/ref уровнями; guard на transport-мутаторах (play/pause/stop/…)
> fail-closed — UI P4-3c учитывать; manual audio/click-free проверка на реальном устройстве —
> P4-3c; Windows-ветка не собиралась (POSIX); `stopAbForRender()`→Mix (Reference после экспорта
> не восстанавливается). **P4-3c** (UI A/B: панель/переключатель/provenance/дельта/measuring-
> состояния, i18n, manual checklist) — pending. **P4-3a + P4-3b доставлены, next P4-3c → P4-4**;
> установленная сборка `f52f156` не менялась; новая dmg — по решению владельца; `main` HEAD
> `bf40b03`); ранее — **P4-2 render hardening — доставлено merge `36f2f9a`**; ветка
> `feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` + фиксы ревью `2d63dde`, `99b3a66`,
> `e0f07df`, `fa5f1be` → merge `36f2f9a` (`merge: P4-2 render hardening — CLI validation, selected
> tracks, progress/Cancel, NFC and ±1 ms (FR-MST-3/4/5)`; `--no-ff --signoff`; 22 файла; новые
> `src/studio/ExportCli.h`, `src/studio/UnicodeNfc.h`, `src/studio/WavRenderStage.h`,
> `src/ui/RegionExportOutcomeUi.h`; `src/studio/ExportSelection.h` изменён, не новый); ревью
> `code-reviewer`: 1-й раунд `approve with comments` → `changes requested` ×3 (NFC CCC не по
> `UnicodeData`; post-join `failed` race в `MainComponent`; классификация отмены региона в
> `MarkerListPanel` по флагу вместо `Outcome`) → финал **`approve with comments`** на `fa5f1be`;
> гейт ASan на `fa5f1be`: **12/12 `466.22 s`** (105; инкрементальная сборка `569 s`); unit Mac
> **252 / 183 560**, 105 Release **252 / 183 573**; targeted `region export*, WavExport*` **13/13
> (322)**; регресс **95/95 (4 843)**; Mac fast-set 3/3, `--i18n` OK, `add_test=12`; **CLI
> validation** (`ExportCli.h`; mastering-флаги без `--export-session`/`--export-regions` → exit 2
> до `--version`/`--measure`/`--list-plugins`/selftests); **selected tracks** для
> `--export-session`/`--export-regions` (`ExportSelection.h` `mapTrackSelection`, `params.tracksToDo`,
> отчёт `selection: { kind: "tracks", trackNumbers }`, stale-список → ошибка до `createDirectory()`);
> **progress/Cancel** одиночного session-экспорта и региона (модальный `AlertWindow`, стадии
> `rendering`/`measuring`, `cancelAndWait()`, `WavRenderStage.h`, `RegionExport::ExportControl`,
> `RegionExportOutcomeUi.h`, ключи `Main_ExportRendering`/`Main_ExportMeasuring`/
> `Main_ExportCancelled`); **`UnicodeNfc.h`** (`nfc::normalize`, CCC по `unicodedata` 13.0) для
> region/scene labels и имён; тест ±1 мс; follow-up'ы P4-1 m2/m4/m6; **P4-2 delivered, next
> P4-3 → P4-4**; установленная сборка `f52f156` не менялась; dmg — после P4/решения владельца;
> `EPIC9_GAPS.md` §5.6, §7.26; спека **1.30.0**); ранее — **P4-1 master meter LUFS-M and
> background render report — доставлено merge `efd5a36`**; ветка `feat/p4-1-meter-report` от `main` `0c91e0c`: `db548c0` (`feat(studio):
> P4-1 master LUFS-M meter, report plugin versions and background render measurement`) + `c6f3813`
> (фиксы ревью) + `bd0a231` (test minors) → merge `efd5a36` (`merge: P4-1 master meter LUFS-M and
> background render report`; 13 файлов; новый `src/studio/RenderReport.{h,cpp}`); ревью: 1-й раунд
> `approve with comments` на `db548c0` → фикс `c6f3813` → дельта-ревью `approve with comments` →
> тест-миноры `bd0a231`; гейт ASan на `c6f3813` **12/12 `454.67 s`**, на финальном `bd0a231`
> **12/12 `457.68 s`** (105; инкрементальная сборка); unit **246 / 183 268**; Release targeted
> **103/103 (5 043)**, вкл. `mastering render*` **7/7 (168)**; Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`; **LUFS-M** — 5-я строка master-метра (I/S/M/TP/LRA), блок 45 px (5×9),
> `formatMomentaryLufs`, ключ `Master_MeterMomentary`; **`masterChain[].version`**; **фоновый
> замер/отчёт** (temp WAV → worker-thread `te::LoudnessMeter` → temp JSON + атомарный rename;
> `Handle::getStage()/getReportProgress()/cancelAndWait()`; ошибка замера → `ok:false`/`measured:
> null`/`measureError`; транзакционная пара WAV+report `installPairAtomically`); **P4-1 delivered,
> next P4-2 → P4-3 → P4-4**; установленная сборка `f52f156` не менялась; dmg — после P4/решения
> владельца; `EPIC9_GAPS.md` §5.6, §7.25; спека **1.29.0**); ранее — **P2-2 review dedup —
> доставлено merge `0c91e0c`** (ветка `refactor/p2-2-dedup` от `main` `584ca0c`: `26c772c` +
> фикс `330ea2e` → merge `0c91e0c`; 14 файлов, новый `src/studio/AutomationCurveMatch.h`; ревью
> `approve with comments`, миноры m1–m5 закрыты `330ea2e`; ASan на `330ea2e` **12/12 `449.78 s`**
> (105); unit 244 / 183 172; `automation:*` 37/2 012, `fx panel*` 2/174, `automation fx picker:*`
> 1/39, `mix recipe v5:*` 5/368, `plugin transfer*` 13/462; Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`; поведение не менялось; `EPIC9_GAPS.md` §5.4z9, §7.24); ранее — **P2-2d plugin
> parameter UI — доставлено merge `4735bd4`**
> ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4` (UX-спека `docs/UX_AUTOMATION.md`): `added2b`
> + `a727faf` + `e9cd17a` + `e9184eb` → merge `4735bd4` (`merge: P2-2d plugin parameter UI —
> lane FX picker, FX ParamRow, AUTO/WR badges (FR-AUT-6/8)`; `--no-ff --signoff`); ревью: 1-й
> раунд **`changes requested`** на `a727faf` (B1 — отказ `beginPluginAutomationWrite` в FX-строке
> проваливался в static/ломал `Automation pass`; M1 — порог `AUTO` 62 px vs канон 54; миноры) →
> фикс `e9cd17a` → дельта **`approve with comments`** (B1/M1 закрыты; миноры в follow-up) →
> гейт ASan выявил over-constrained тест B1 (`flushPluginStateToValueTree` добавляет пустое
> undo-действие — pre-existing) → фикс теста `e9184eb` → гейт 2 на `e9184eb` (Linux-105): Release
> 12/12 `387.21 s` + ASan 12/12 `448.98 s` (ASan-сборка полная 1309 s; Release build 146 s);
> unit **245 / 185 437**, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx
> picker:*` 1/1 (41), `mix recipe v5:*` 5/5 (368), `plugin transfer*` 13/13 (462), `mix recipe*,mix
> scenes*,clipEdits:*` 40/40 (1 831); Mac fast-set 3/3, `--i18n` OK, `add_test=12`; 19 файлов
> (новые `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`); 10 новых ключей
> #40–#49 (всего **49** `Auto_*`); `STUDIO_SPEC.md` **1.28.0**, `EPIC9_GAPS.md` §5.4z8, §7.24;
> установленная `f52f156` не менялась — P2-2 (2a–2d) в неё не входит, awaiting owner acceptance;
> новая dmg — по решению владельца (после 2d/2e); **P2-2a–2d доставлены, 2e — этот docs-пакет**);
> ранее — **P2-2b plugin parameter write-on-move — доставлено merge `8ea56b9`**;
> ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee` (`feat(studio): plugin parameter
> write-on-move (P2-2b, FR-AUT-8)`) → merge `8ea56b9` (`merge: P2-2b plugin parameter write-on-move
> (FR-AUT-8)`; `--no-ff --signoff`); ревью `approve with comments` на `c355aee` (блокеров и
> мажоров нет; миноры в follow-up); гейт 2 на `c355aee` (Linux-105): Release 12/12 `385.04 s`
> (build 132 s) + ASan 12/12 `444.56 s` (configure→build ~1046 s; первичный локальный ssh оборвался
> по 900-секундному лимиту инструмента во время ASan-сборки, удалённый процесс продолжился и лог
> `ctest` подтвердил 12/12, exit 0 — не падение гейта); unit 244 / 184 132, `automation:*` 33/33
> (1 741), `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,
> clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`; `STUDIO_SPEC.md` 1.27.0, `EPIC9_GAPS.md` §5.4z7, §7.23; установленная `f52f156`
> не менялась — P2-2b в неё не входит, awaiting owner acceptance; новая dmg — после 2d / решения);
> ранее — **P2-2c recipe v5 `pluginAutomation[]` — доставлено merge `56ca1ba`**;
> ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс
> `1fdba0d`; ревью `approve with comments` на `985aac9` → дельта-ревью `approve with comments`
> на `1fdba0d` (блокеров/мажоров нет; M1/M2 закрыты, миноры в follow-up); гейт 2 на `1fdba0d`
> (Linux-105): Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe
> v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40
> (1 831), `automation:*` 29/29 (1 451), `plugin transfer*` 13/13 (462); Mac fast-set 3/3,
> `--i18n` OK, `add_test=12`; `STUDIO_SPEC.md` 1.26.0, `EPIC9_GAPS.md` §5.4z6, §7.22;
> установленная `f52f156` не менялась — P2-2c в неё не входит, awaiting owner acceptance; новая
> dmg — после 2b–2d/решения); ранее — **P2-2a plugin parameter automation core — доставлено merge
> `a666dee`** (ветка `feat/p2-2a-plugin-automation-core` от `main` `becd934`: `0ee88b9` core +
> test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75`:
> Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; ASan на `0ee88b9`/`dcb3063` — UAF в тесте,
> не прод-код; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846);
> `STUDIO_SPEC.md` 1.25.0, `EPIC9_GAPS.md` §5.4z5, §7.21); ранее — **P2-1d lane UI — доставлено
> merge `f52f156`** (ветка `feat/p2-1d-lane-ui` от `main` `689e42c`: `ef80e71` + фикс `553e40c`;
> дельта-ревью `approve with comments` на `553e40c` — M1/M2 закрыты; гейт 2 на `553e40c`: Release
> 12/12 `370.91 s` + ASan 12/12 `427.92 s`; **P2-1 (1a+1b+1c+1d) в `main`**; **dmg/установка из
> `main` `f52f156` (P2 1a–1d) — DONE (devops, 2026-12-21)**: dmg `3335bcd6…` 15 024 934 B, бинарь
> `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — **installed — awaiting owner
> acceptance**; rollback `…20261221T151534Z/` = прежняя `5bec73a` `f1a69853…`); ранее — **P2-1b modes/write-on-move — доставлено merge `1fdc21e`**; ветка
> `feat/p2-1b-modes-write` от `main` `03f9712`: `110f773` + фикс `5e77759`; дельта-ревью
> `approve with comments` на `5e77759` (M1/M2 закрыты; minors/nit'ы); гейт 2 на `5e77759`: Release
> 12/12 `371.60 s` + ASan 12/12 `421.95 s`; unit 233 / 84 450, `automation:*` 20/20 (737),
> регресс 47/47/13/13; `STUDIO_SPEC.md` 1.23.0, `EPIC9_GAPS.md` §5.4z3, §7.19); ранее — **P2-1c recipe v4 — доставлено merge `08f37c4`** (ветка `feat/p2-1c-recipe-v4` от `main`
> `f7e73a7`: `85f0e63`; ревью `approve with comments`; гейт 2 на `85f0e63`: Release 12/12
> `363.30 s` + ASan 12/12 `415.24 s`; unit 231 / 84 201, `mix recipe v4:*` 2/2 (196),
> `automation:*` 12/12 (472); `STUDIO_SPEC.md` 1.22.0, `EPIC9_GAPS.md` §5.4z2, §7.18); ранее — **P2-1a automation core — доставлено merge
> `f95bbd2`** (ветка `feat/p2-1a-automation-core` от `main` `2c21da3`: `8e5cad0` + фикс
> `b8fd611`; дельта-ревью `approve with comments` на `b8fd611`; гейт 2 на `b8fd611`: Release
> 12/12 `361.49 s` + ASan 12/12 `413.34 s`; локально unit 230 / 84 016, integration
> `automation:*` 10/10 (422); `STUDIO_SPEC.md` 1.21.0, `EPIC9_GAPS.md` §5.4z, §7.17);
> ранее 2026-12-20
> (инцидент записи `concert-19-12-2026` 2026-12-19: prealloc-tail ~170 GiB на macOS + остановка 4/13 каналов → обрезка активных до 1:42:15; rescue-клоны и полная сессия `concert-19-12-2026-full` 10 ch 3:18:44 verify ok; очистка 96G→49G, 172 GiB free; **hotfix рекордера (FR-CAP-30/31) — доставлено merge `5bec73a`** (`d1a2588` + фикс `6de3bc3`; дельта-ревью `approve with comments` на `6de3bc3`; гейт 2 на `6de3bc3` Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`); **установлено devops 2026-12-20** — сборка `5bec73a`: dmg `76a148de…` (14 936 030 B), бинарь `f1a69853…` (32 225 024 B, `--version` 0.1.3), installed — awaiting owner acceptance; rollback `…20261220T185225Z/` = прежняя `061a89e` (`4ce12769…`); после C1+C2+C3 «внешние плагины как встроенные», финального релиза
> 30 песен и его **итога** — релиз откопирован владельцем и удалён из `studio/Renders/`, очистка
> ~65.5 GiB; **P0** — fit-or-hide FX/окна/persist сцен, **P0.5** — локализация EN/RU, **P1** —
> MixRecipe v3/точные сцены/bypass/multi-clip/перенос, **FX-фикс** `0d6f930` — живые значения
> слайдеров; **P3** — шины/посылы/return, мастер-секция + live LUFS/TP, `mix.json` GUI, pure
> бейджи сцен; **P3-3/P3-4 UI** — ветка `feat/p3-3-p3-4-ui`, `14d4f7c` + фикс `0f4b37d`, дельта-ревью
> **`approve with comments` на `0f4b37d`**, **смержен `76cbf02`** — P3 полностью закрыт,
> гейт 2 на `0f4b37d` Release 12/12 `334.23 s` + ASan 12/12 `384.92 s`; **concert-prep** —
> ветка `feat/concert-prep` @ `d390741` + фикс `2caa5d0` (`approve` на `2caa5d0`), **смержен
> `4f71621`** — FR-CAP-28/FR-MX-9/FR-MET-1 **delivered**, гейт 2 на `2caa5d0` Release 12/12
> `341.26 s` + ASan 12/12 `390.72 s`; **установлено** `P3+concert-prep` — dmg `da877660…` /
> бинарь `1538df7d…`, `installed — awaiting owner acceptance`), `main` HEAD **`be80300`** (код
> `4f71621`).
> **Доставлено (`5bec73a`):** recorder hotfix — `feat/recorder-hotfix` (`d1a2588` + фикс `6de3bc3`)
> → merge `5bec73a`: FR-CAP-30 (prealloc delta + tail reclaim) + FR-CAP-31 (concert channel lock +
> undo/redo под lock); дельта-ревью `approve with comments` на `6de3bc3`, гейт 2 на `6de3bc3`
> Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`. **Dmg/установка — DONE (devops, 2026-12-20):**
> dmg `76a148de…` (14 936 030 B, mtime 21:52:15 MSK, verify VALID), бинарь `f1a69853…` (32 225 024 B,
> `--version` 0.1.3), quarantine снят, GUI не запускался — **installed — awaiting owner acceptance**;
> rollback — `Applications-raw-radio-studio.app.20261220T185225Z/` (бинарь `4ce12769…`, сборка
> `061a89e`). В установленной сборке: P3 + concert-prep + retake/collapse + recorder hotfix.
> **Доставлено (`061a89e`):** `feat/concert-retake-collapse` @ `be13c87` — retake
> финализированного тейка (FR-CAP-29) + сворачивание Inputs/Tracks (FR-MX-10); ревью
> `approve with comments` на `be13c87` (блокеров нет), гейт 2 на `be13c87` Release 12/12
> `350.12 s` + ASan 12/12 `397.84 s`; `main` HEAD `061a89e`. **Dmg/установка новой сборки —
> DONE (devops, 2026-12-19):** dmg `134cceae…` (14 932 721 B, mtime 15:46:47 MSK), бинарь
> `4ce12769…` (30.7M, `--version` 0.1.3), quarantine снят, GUI не запускался — **installed —
> awaiting owner acceptance**; rollback — `Applications-raw-radio-studio.app.20261219T124659Z/`
> (бинарь `1538df7d…`).
> Компактный handoff для новой сессии — [`HANDOFF_NEXT_SESSION.md`](HANDOFF_NEXT_SESSION.md).
> Источник истины по **требованиям** —
> [`STUDIO_SPEC.md`](STUDIO_SPEC.md) (1.28.0), по **статусам** — [`EPIC9_GAPS.md`](EPIC9_GAPS.md),
> по **процессу** — [`DEVELOPMENT.md`](DEVELOPMENT.md) §1. Этот файл — оперативный снимок «где мы
> сейчас»; он устаревает быстрее обоих и не пересказывает спеку.
> **План следующей стадии** (GUI-инструменты, R6, агент) — [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md);
> **план студийного уровня** (P0, P0.5, P1–P4) — [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md).
>
> **Пометки источника у чисел:** `[файл]` — прочитано в репозитории/на диске, `[git]` — `git log`/
> `git show`, `[прогон]` — отчёт агента о прогоне гейтов (здесь не перепроверялся), `[отчёт]` —
> данные владельца/ревьюера. Число без пометки — вывод из арифметики, который так и назван.

## 1. Где мы

| Что | Значение |
|-----|----------|
| Ветка / HEAD кода (2026-12-29) | **`main` HEAD `d12f43c`** (`merge: 0.1.9 polish — punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard`; ветка `fix/post-0.1.8-polish` от `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` + `6826b2f`; **14 файлов, +1634/−164**: `src/studio/Session.{h,cpp}`, `WavExport.{h,cpp}`, `src/ui/AutomationLaneLayout.h`, `MainComponent.{h,cpp}`, `Timeline.{h,cpp}`, `packaging/linux/make-deb.sh`, `scripts/check-lame-bundle.sh`, `.github/workflows/ci.yml`, `tests/test_integration.cpp`, `tests/test_studio.cpp`; ревью раунд 1 `approve with comments` → `6826b2f` → дельта `approve`; Mac fast-set 3/3 (unit 324); Linux Release 12/12 (534.29 s; unit 324, integration 513), ASan 12/12 (649.07 s); `add_test=12`; `--i18n` OK) + docs-коммит и release-bump **0.1.9** (локально, не запушены) |
| Ветка / HEAD кода (2026-12-28, history) | **`main` HEAD `3b8f2a5`** (`merge: automation lane Bezier handles — incoming + outgoing per point (TE single-scalar segment shape)`; ветка `fix/automation-bezier-handles` от `main` `97e0e59`: `53bac24` `fix(ui): two Bezier handles (in/out) per selected automation point`; **6 файлов, +691/−58**: `src/ui/AutomationLaneLayout.h`, `AutomationLaneModel.h`, `MainComponent.{h,cpp}`, `tests/test_studio.cpp`, `tests/test_integration.cpp`; ревью `approve with comments`; Mac fast-set 3/3 (unit 323 / 280 851); Linux Release 12/12 (501.98 s), ASan 12/12 (635.41 s), `automation:*` 45/2480; `add_test=12`; `--i18n` OK) + docs-коммит и release-bump **0.1.8** (локально, не запушены); ранее **`main` HEAD `bdafaf5`** (`chore(release): bump version to 0.1.7 and add changelog entry`, тег `v0.1.7-alpha`; содержит merge `fe4632f` — `merge: MP3 export in the studio — LAME 3.100 (LGPL, shared lib), ID3v2.3, verified 320 kbps companion for mix renders`; ветка `feat/mp3-export` от `a9415cd`: `25f56aa` + `f13d01a` + `ac9902d` + `ef4bff4`; **90 файлов, +33122/−118**; ревью раунд 1 `changes requested` → дельта `approve`; Linux Release/ASan `ctest` 12/12, unit 322 / 280 794, integration 500) + docs-коммит и release-bump **0.1.7** (локально, не запушены); ранее **`main` HEAD `a9415cd`** (`chore(release): bump version to 0.1.6 and add changelog entry`, тег `v0.1.6-alpha` запушен; содержит merge `8b836d4`) (`merge: automation lane UX fix (baseline/readout, value snap, Bezier handle drag, linked-pair fader trim)`; ветка `fix/automation-lane-ux` от `main` `bf29413`: `53f274e` (lane UX) + `0dce37b` (pair fader trim, FR-MX-4) + `44ef266` (review fix); **10 файлов, +1480/−165**; ревью раунд 1 `changes requested` → дельта `approve`; ASan на `44ef266` `ctest` 12/12 `612.06 s`, unit 318 / 278 962, `automation:*` 44/44) + текущий docs-коммит (локально, не запушен); ранее **`main` HEAD `c0e30bd`** (`chore(release): bump version to 0.1.5 and add changelog entry`, тег `v0.1.5-alpha`), ранее **`main` HEAD `7577cca`** (`merge: recording-session reopen fix — clip offsets, stale input model, legacy rails (reconcile/remap)`; ветка `fix/recording-session-reopen` от `main` `3409c12`: `0a4f7cc` + `259d1fa` + `e348ba7`; **8 файлов, +2541/−146**) + текущий docs-коммит (локально, не запушен); ранее **`main` HEAD `e7781fd`** (`merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording, auto-stop, loop-band UI)`; `--no-ff --signoff`; ветка `feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210` + `6a4c58e` + `cf3b768` + `6b0f693`; **10 файлов, +4401/−17**; новый `src/studio/PunchPlan.h`) + текущий docs-коммит (локально, не запушен); ранее merge **`cc9cc0c`** (`merge: Epic 8 phase 5b — loop band gestures/UI and record-while-looping guard (E8-5b)`; `--no-ff --signoff`; ветка `feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720` + фикс `831676a`; **11 файлов, +2038/−54**; новый `src/ui/TimelineLoopBand.h`) + текущий docs-коммит (локально, не запушен); ранее merge **`116a4dd`** (5a; `feat/e8-5a-loop-core` от `main` `7b58035`: `0bdd55c` + фикс `6d69c9c`; **8 файлов, +1825/−8**; `src/studio/LoopRangeMath.h`), merge **`e82514c`** (4; `feat/e8-4-timeline` от `main` `7cc1c11`: `0c521f6`; **12 файлов, +1272/−46**; `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`), далее merge **`6a80bec`** (3b; ветка `feat/e8-3b-input-meters` от `678374a`: `9949f5e`; **4 файла, +648/−51**; `src/ui/InputMeterPairs.h`), merge **`678374a`** (3a; `feat/e8-3a-runtime-diagnostics` от `e319528`: `ab6ed79` + фикс `05aaa7b`; **11 файлов, +1463/−8**; `src/ui/RuntimeDiagnostics.h`), docs `e319528`, merge R7 `338ca03`. Ранее в строке: `main` HEAD `338ca03` (R7 mentor v1; ветка `feat/r7-mentor` от `2a525b6`: `5d190fd` + фикс `130db15`; 17 файлов, +3 445/−4); ранее: docs `a1dbdf4` (`9dc75ca` + docs Epic 8), код `a922bbe` (P0.5b-3), `bcf2837` (P0.5b-1), `5c937d1` (P0.5b-2), `3f0acce` (P5-3.1), `45054a5` (P5-0 docs), `fdf16e6` (P2-1e), `804fac8` (P4-4), `f52f156` (P2-1d), `1fdc21e` (P2-1b), `08f37c4` (P2-1c), `f95bbd2` (P2-1a), `76cbf02` (P3), `4f71621` (concert-prep), `061a89e` (retake/collapse), `5bec73a` (recorder hotfix) — **P4 (P4-1..P4-4), P2-1 (1a–1e), P2-2 (2a–2e), P0.5b (1/2/3), P5-3.1, R7 — доставлены в коде; Epic 8 фазы 1a/1b/2/input/3a/3b/4/5a/5b/5c — доставлены в коде** [git] |
| MP3 export in the studio (delivered) | **Merge `fe4632f`** (`feat/mp3-export` от `a9415cd`: `25f56aa` + `f13d01a` + `ac9902d` + `ef4bff4`; **90 files, +33122/−118**; новые `Id3Tags`, `LameEncoder`, `Mp3Export`, `ExportSettings`, `ExportSettingsDialog`, `third_party/lame`, `scripts/check-lame-bundle.sh`; FR-MST-8, D35, ADR 0007, NFR-L-6). **LAME 3.100 encoder-only** (LGPL-2.0-or-later, `gain_analysis` LGPL-2.1-or-later) отдельной shared-библиотекой (`raw_radio_lame`: `libmp3lame.0.dylib` в `.app/Contents/Frameworks`, `.deb` `/usr/lib/raw-radio-studio/`, AppImage `usr/lib/`), dynamic link, `mpglib/`/`frontend/` исключены; лицензии `LICENSES/LAME-*` + `LGPL-2.1.txt`, `NOTICE`, `DEPENDENCIES.md`, `docs/REBUILD_WITH_LAME.md`, guard, About-строка; lawyer GO (все условия закрыты). **ID3v2.3** свой writer/reader (`TIT2,TPE1,TPE2,TALB,TRCK,TYER,TCON,COMM`; Latin-1/UTF-16LE+BOM; заголовок synchsafe, размеры кадров plain BE). **MP3 320 kbps CBR** joint stereo, quality 2, без Xing/Info, из mastered WAV; verify = decode `juce::MP3AudioFormat` + скан всех фреймов + окно длительности `[WAV, WAV+2 кадра]` + round-trip тега; ошибка → ничего не ставится; WAV+report+MP3 атомарно с rollback. **`rrsExportSettings`** (`mp3Enabled` default true + 7 тегов), `Export settings…` (Markup, 440×384, тумблер default ON), CLI `--mp3`/`--no-mp3`/`--mp3-tags` (title только session), отчёт `mp3{…}` + TP-warning при активном потолке; stems/multitrack/A-B WAV only. Ревью: раунд 1 `changes requested` (B1 synchsafe frame size; B2 GUI одиночный регион №2+; M1 `--mp3-tags title` с `--export-regions`; миноры) → `ef4bff4` → дельта **`approve`**. Гейты: Mac fast-set 3/3; Linux Release 12/12 (529.46 s), unit 322 / 280 794, integration 500; ASan 12/12 (637.80 s); deb+guard OK; AppImage smoke до wiring guard (пересборка до релиза — `devops`). **Installed 0.1.6 lacks MP3 export — build 0.1.7 + reinstall required.** §7.46 |
| Automation lane UX fix + pair fader trim (delivered) | **Merge `8b836d4`** (`fix/automation-lane-ux` от `main` `bf29413`: `53f274e` `fix(ui): automation lane baseline, value snap/readout and Bezier handle drag` + `0dce37b` `fix(mixer): trim linked-pair curve from member fader/pan/wheel (FR-MX-4)` + `44ef266` `fix(review): pair gesture in-place from base, lane hover/readout and hit-test cleanups`; `--no-ff --signoff`; **10 files, +1480/−165**). Owner bugs on 0.1.5: (1) empty lane → dashed baseline of the current static level + value pill (track/master/pair/plugin, cached, hidden while busy/target missing, `Auto_EmptyLane` kept); (2) value snap volume 0.5 dB / `Shift` 0.1 dB, pan 0.05 / 0.01, normalized 0.01 / 0.001, baseline magnet ±2 px, `Alt` disables grid+snap+magnet, `Shift` drag ×0.1, horizontal-only drag keeps value; cached hover-readout `time  value`; (3) Bézier handle drag fixed (`selectTrack` only on track change, hit test against the selection before the click, shared `hitTestCurveBand`/`automationCurveHitAt`, pure `decideCurveBandMouseDown`; handle drag `c` −1…+1 one undo `Curve shape`, double-click Linear, `Esc` cancels; one point — no handle); (4) pair fader/pan/wheel in Read+play trims the pair curve (`beginPairAutomationOffsetGesture`/`offsetPairAutomation`/`endPairAutomationOffsetGesture`, in-place `setPointValue` from `pairBasePoints` + `pairRequestedDelta`, one undo `Offset pair volume|pan automation`, one save, empty gesture no-op; refusals recording/rendering/open pass/no group/no curve; without a curve static path stays; generic track API still refuses; write-on-move for a pair member still refused; FR-MX-4 partial). Review round 1 `changes requested` (M1 clear+add per move → in-place; minors) → `44ef266` → delta `approve` (residual nits: double `getPairAutomation`, readout cache key identity, double hit-test, clamped-pan fallback, docs). Gates on `44ef266`: Mac fast-set 3/3 (build 569 s); `check_ui_ascii.py src --i18n` OK; `add_test=12`; ASan 105 full `ctest` **12/12** `612.06 s`; unit **318 / 278 962**; `automation:*` **44/44 (2423)** ×3; unit `automation*` 13/13; pair gesture 118/118, lane mouse flow 33/33. Flake: one `automation:*` run 43/44 (case name not recovered, log truncated) → 3×44/44 after; `playback_selftest` known flake. **Installed 0.1.5 lacks the fix — build 0.1.6 + reinstall required.** §7.45 |
| Automation lane Bezier handles (delivered) | **Merge `3b8f2a5`** (`fix/automation-bezier-handles` от `main` `97e0e59`: `53bac24`; **6 файлов, +691/−58**; ревью `approve with comments` — ниты: мёртвый `shapeHandleSideName`, вакуумные координаты «1 точка» в integration, проводка `MainComponent` без теста, hover-подсветка не сверяет selectedPoint, tie-break in/out = incoming). Баг владельца 0.1.7: у выбранной точки один ус, правую точку нельзя согнуть → **два уса (in/out) у выбранной точки**: in правит `curve` предыдущей точки (сегмент слева), out — своей (справа); first — только out, last — только in, 1 точка — усов нет; позиция = движковый `getBezierHandle` сегмента; `shapeHandleHitInfoAxis` (ближайший in/out), `hitTestCurveBand`/`decideCurveBandMouseDown` несут `shapeSelectedPoint`/`shapeSide`, приоритет точка → ус → полоса (hover/mouse-down/double-click/cursor/tooltip); `curveForShapeHandleDrag` (50 px = 1.0, −1…+1); одна undo `Curve shape`, double-click по любому усу = Linear; `Esc`/клик-вне/смена выделения чистят drag; pair/plugin/master лейны — общим путём. **Ограничение движка:** TE `AutomationCurve` — один скаляр `curve` на точку; усы одного сегмента синхронны (независимых in/out-касательных нет). Тесты: unit (1/2/3 точки, края, hit-приоритеты, drag-маппинг, симметрия/клэмп, синхронность, Linear) + integration (3 точки: выделение правой/средней, in-drag меняет `curve` предыдущей, `valueAt`, Linear, undo/redo, 1 точка — усов нет). Гейты на `53bac24`: Mac fast-set **3/3** (unit **323 / 280 851**); Linux 105 Release **12/12** (501.98 s); ASan **12/12** (635.41 s), targeted `automation:*` 45/2480, новый integration ASan 56/56; `check_ui_ascii.py src --i18n` OK (новых строк нет — `Auto_ShapeHandleTip`). **Installed 0.1.8 — awaiting owner acceptance.** §7.47 |
| 0.1.9 polish (delivered) | **Merge `d12f43c`** (`fix/post-0.1.8-polish` от `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` + `6826b2f`; 14 файлов, +1634/−164; ревью `approve with comments` → `6826b2f` → дельта `approve`; гейты на `6826b2f`: Mac fast-set 3/3 (unit 324), Linux Release 12/12 (534.29 s, unit 324, integration 513), ASan 12/12 (649.07 s, 0 ASan/LSan), targeted `punch*` 37/1052, `recording session reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312). Закрытие ревью-хвостов: **5c N1–N6** (`close()` во время punch сохраняет take, per-track coverage, junk-политика punch/non-punch, сброс pending-транзакции, `stopRecording` teardown тест), **reopen B1–B4** (per-track поля manifest-ряда; hardware-only матч — имя сбрасывается на роль манифеста, `armed` не переносится, `engineItemID` — только живой трек того же hardware; `enabled/armed/role` только для не-манифестных входов; fail-closed скоуп; stale-имя seed только по строке stale-модели), **automation C1–C8** (один `getPairAutomation`, сброс кэша readout, один hit-test на клик, pair fallback/bypass, удалён `shapeHandleSideName`, tie-break in/out задокументирован+unit, hover сверяет `selectedPoint`, чистые drag-хелперы), **loop m1/m2/Alt-hover**, **MP3/CI** (один `REPO_ROOT` в make-deb, TP-warning после успешного старта рендера, `setMp3TruePeakCeilingOverrideForTests`, LAME-гвард в CI, `grep -c`). Follow-up: B4 name-ветка, C7/disabled-курсоры, проверка наличия утилит в `check-lame-bundle.sh`, CI-шаг LAME не проверялся в реальном Actions, FR-MX-4 pair write-on-move/mode/strip, playback continues/hotkey/MIDI punch/pre-roll. **0.1.9 собрана и установлена (devops 2026-12-30) — awaiting owner acceptance.** §7.48 |
| P0.5b engine error localisation (delivered) | Ветка `feat/p0-5b-engine-i18n` от `main` `1dc1682`: `17c2f65` → **merge `bcf2837`** (P0.5b-1: `src/ui/EngineStatusText.{h,cpp}` — `localizeEngineMessage`/`localizeEngineMessages`/`sessionStatusText(String)`; inline `sessionStatusText(Session)` в `SessionStatusText.h`, алиас `sessionRefusalText`, `isConcertChannelLockRefusal` по EN, `Concert_ChannelLockedStatus` сохранён; `RRS_ENGINE_TEXT_KEYS` первым в `RRS_UI_TEXT_KEYS`; 13 пилотных `Engine_*`; `applyPlaceholders` single-pass; `check_ui_ascii.py` раскрывает вложенные key-макросы; `EngineStatusText.cpp` в CMake app/unit/integration; 7 unit-тестов; ревью `approve with comments` (m1–m5); ASan на `17c2f65`: сборка 1 394 s, `ctest` 12/12, `526.00 s`). Ветка `feat/p0-5b-engine-coverage` от `bcf2837`: `8434a64` → **merge `5c937d1`** (P0.5b-2; 17 файлов, +1 202/−85; +177 `Engine_*` = 190; Session guards/inputs/MIDI/clips/submix/cue/insert/presets/warnings, A/B, mastering, automation, export/render (`Cancelled` → «Отменено» классификацией по EN), plugins/FX; проводка `MainComponent`/`FxPanel`/`MarkerListPanel`/`MixerPanel`/`InputsTracksPanel`/`PluginBrowser`/`RoutingPanel`/`AbReferenceUiModel`/`MasteringSettingsDialog`/`MixFileModel.h`/`PluginTransferUiModel.h`; classifiers до локализации; `lastError`/out-`error`/JSON/CLI/логи EN; unit 281 / 228 727 (`ui engine text:*` 8/8), integration `engine status i18n` (57); ревью `approve with comments`; ASan на `8434a64`: сборка 1 386 s, `ctest` 12/12, `526.64 s`, targeted `ui engine text*,ui text*` 16/98 062, `engine status i18n*,automation:*` 43/2 329). Ветка `feat/p0-5b-engine-rest` от `5c937d1`: `e78bde0` + фикс `2af7021` → **merge `a922bbe`** (P0.5b-3; 14 файлов, +1 354/−29; +205 `Engine_*` = 395, всего `RRS_UI_TEXT_KEYS` 1 347; trim-шаблоны, `No mix scene for this region.`, `No input assigned…`/`No input device is open…`/`Arm a track before recording.`, `RenderReport`/`WavExport`/`Stems` (`Could not remove the new destination file: {path}`/`Backup is missing: {path}`/…), `\n`-шаблоны, `Engine_CouldNotStartOfflineRender`, Device (`AudioEngine`/`DeviceError.h` + `DevicePanel`), `ConcertRecordDialog`, `MixRecipe` ~55 частых причин + where-путь verbatim, `PluginSettingsTransfer`, `StudioProject` (ошибки + 15 warnings), `AudioImport`, `ConcertRecordSetup`, `ConcertRecording` UI-warnings, `InputTrackModel`/`InputGrouping`, A/B measure, WAV export; RU-словарь аргументов `localizeEngineArgument`/`russianEngineArgument` (`{parameter}`/`{label}` volume/pan, `{action}` 23/23, `{owner}`, `{inputs}`, `{limit}` вкл. 1..9 мин, `{scope}`), where-гард идемпотентности, `Engine_NotEnoughDiskForTake` «({n} кан.)»; ревью `approve with comments` (m1–m6) → `2af7021` закрыл m1/m2/m4/m6; m3/m5 — follow-up; числа: unit **282 / 272 100**, `engine status i18n` 1/1 (98), targeted 63/63 (2 543), Mac fast-set 3/3, `--i18n` OK, `add_test=12`; ASan на `2af7021`: сборка 1 403 s, `ctest` 12/12, `531.32 s` (integration 476.40 s), targeted ASan `ui engine text*,ui text*` 17/17 (141 422), integration `engine status i18n*` 1/1 (98)). **Ручная приёмка `MANUAL_TEST_I18N.md` §8 — pending у владельца** (нужна сборка из `main` `a922bbe`+). §7.34 |
| R7 mentor v1 (out-of-app) (delivered) | **Доставлено merge `338ca03`** (`feat/r7-mentor` от `main` `2a525b6`: `5d190fd` `feat(studio): R7-1/R7-2/R7-3 mentor v1 — context.json export, opencode skill/agent, verifier` + фикс `130db15` → merge `338ca03`; `--no-ff --signoff`; **17 файлов, +3 445/−4**; новые `src/studio/MentorContext.h`, `MentorContextExport.{h,cpp}`, `src/studio/ExportCli.h`, `mentor/opencode/{skills/studio-mentor/SKILL.md,agents/studio-mentor.md,README.md}`, `scripts/check-mentor-context.py`, `mentor/acceptance/{README.md,sample-context.json,test_verifier.py}`; `.gitignore` + `.opencode/`/`__pycache__/`/`*.pyc`). Ревью `code-reviewer`: 1-й раунд `changes requested` (M1 canonical ordering `compareNatural`+ignore-case vs Python code-point — `Bus 2/Bus 10`, `Song 2/Song 10`, mixed-case warnings; M2 verifier `-60..12` vs движок `-100`; M3 `guide.sha256` пуст у установленной сборки/абс. путь docs в бинаре; миноры: конфликты с headless-флагами, скраб всех абс. путей, verifier-паттерны, тесты buses/sends/return/warnings, deny `execute`/`.env*` + `.opencode/` в `.gitignore`, README v2-пути, CLI-ошибки) → `130db15` → дельта **`approve with comments`** (блокеров/мажоров нет). **ASan на `130db15` (105, инкрементально):** сборка **1 637 s**, `ctest` **12/12**, **539.44 s** (unit 11.49 s, integration 477.93 s); targeted ASan `mentor context*,concert session:*` **12/12 (310)**. **Числа:** Mac fast-set **3/3**; unit Mac **285 / 272 291**, 105 **285 / 272 304**; targeted `mentor context*,export CLI*` **4/235**; integration 105 `mentor context*,concert session:*` **12/12 (310)**; `mentor/acceptance/test_verifier.py` **21 tests OK**; CLI `check_mentor_context` Mac+105 **rc 0** (fresh/repeat/custom/write-fail exit 1/raw-guard exit 2/early-flag exit 2/buses+sends+verifier/compiled guide hash); `--i18n` OK; `add_test=12`. **Что вошло:** R7-1 `context.json` схема v1 (`session`/`tracks[]` `gainDb` −100..12, плагины без `state`/base64, return-треки исключены/`buses[]`/`sends[]`/`master{gainDb,plugins[],masteringTargets}` `dither=false`/`regions[]`+`hasScene`/`markers[]`/`metrics[]` только `measured` из `studio/Renders/**/*.report.json`, без LRA/`warnings[]` со скрабом абс. путей/`guide{path,sha256}`; plain code-point порядок; повтор байт-в-байт кроме `generatedAt`; read-only `persist=false`; атомарная запись), `--open-project <dir> --export-context [<file>]` (конфликты → exit 2 до `--version`; guard `raw/`/`audiofiles/`/`record.json`/`journal.jsonl`/`report/` → exit 2; ошибка записи → exit 1, старый файл цел), compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256` (`file(SHA256 docs/MIXING_GUIDE.md)`); R7-2 `mentor/opencode/` (skill `SKILL.md`, read-only агент v2 permissions deny `edit`/`shell`/`execute`/`subagent`/`webfetch`/`websearch`/read `.env*`/`*.env*`, README v2-пути/placeholder/`ollama list|pull`); R7-3 `scripts/check-mentor-context.py` (stdlib, без сети; схема/типы/диапазоны/порядок/дубли/запрещённые ключи и значения; `guide.sha256`; **21 unittest**), `mentor/acceptance/` (5 кейсов A1–A5 — pending, `sample-context.json` sha `840f92b4…bc0c9` = реальный SHA256 `docs/MIXING_GUIDE.md`), `tests/check_open_project_verify.py` → `check_mentor_context`. **Решения:** v1 = R7 out-of-app; in-app Assistant/`--agent` — отдельным решением (NG12); `JUCE_USE_CURL=0`; на 105 `qwen2.5vl:7b` без tool-calling — модель/адрес вне репо, выбирает владелец. **Ручной прогон 5 acceptance с реальной моделью — pending у владельца** (`MANUAL_TEST_AGENT.md`). Follow-up'ы — §7.37. §7.37 |
| Epic 8 фаза 3 (3a/3b) (delivered) | **3a — merge `678374a`** (`feat/e8-3a-runtime-diagnostics` от `e319528`: `ab6ed79` + фикс `05aaa7b`; **11 файлов, +1463/−8**; новый `src/ui/RuntimeDiagnostics.h`): триада LAT/XRUN/CPU + статус-строка **28 px** + компактный вход-метр; `AudioEngine::getCpuUsagePercent()` и **`getXRunCount()`** (JUCE `getCurrentAudioDevice()->getXRunCount()`, CoreAudio/ALSA, без патча Tracktion; `<0`/нет устройства → `-1` → `--`); CPU пороги на квантованном int `<70 ok / 70–90 warn / >90 overload`; XRUN окно **2 с** (0 / 1–9 / ≥10, re-baseline, cap 9999); offline ≠ 0; blink 1 Гц; 9 ключей `Diag_*`; ревью 1-й раунд `changes requested` (M1 CPU/`diagState`, M2 XRUN не подключён, m1–m10) → `05aaa7b` → дельта `approve with comments`; **ASan на `05aaa7b`: сборка 1477 s, `ctest` 12/12, 538.47 s**; unit Mac 293 / 273 037, 105 293 / 273 050; `runtime diagnostics*` 8/8 (384); 105 targeted 1/15 и `compact meters*,master meter*,runtime diagnostics*` 3/3 (88); Mac fast-set 3/3, `--i18n` OK, `add_test=12`. **3b — merge `6a80bec`** (`feat/e8-3b-input-meters` от `678374a`: `9949f5e`; **4 файла, +648/−51**; новый `src/ui/InputMeterPairs.h`): `MeterPanel` IN на фиксированных аппаратных парах (активные = `enabled + (track-bound || armed)` в пределах `activeChannelCount`, fallback на `enabledInputs()`, оба активны → stereo L/R, один → mono, неактивные скрыты, стабильные id `(h-1)/2`); XR18 14/15/16 → mono `14` + stereo `15/16`; ревью `approve with comments` (блокеров/мажоров нет); **ASan на `9949f5e`: сборка 1473 s, `ctest` 12/12, 533.89 s** (unit 7.53 s, integration 476.21 s); unit **296 / 273 162** (`input meters*` 3/112); 105 targeted integration 4/4 (95) + 5/5 (107); targeted ASan unit 11/496, integration 4/95. **Статус:** код доставлен; ручная приёмка `MANUAL_TEST_EPIC8.md` `[3]` — pending у владельца; живой XRUN под нагрузкой headless не проверялся; per-phase dmg нет. §7.38 |
| Epic 8 фаза 4 (E8-4.1/4.2a/4.2b/4.3) (code complete) | **Merge `e82514c`** (`feat/e8-4-timeline` от `main` `7cc1c11`: `0c521f6`; `--no-ff --signoff`; **12 файлов, +1272/−46**; новые `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`; база R3-5 `d91b3b2`). Ревью `code-reviewer`: **`approve with comments`** (блокеров/мажоров нет). **E8-4.1:** `TimelineViewState.h` `shouldFollowTransport(isPlaying, isRecording, followFlag)` + `followPlayheadIfRolling(...)`; `MainComponent::refreshTimelineWindow` — follow только при play/record; остановленный seek/драг playhead окно не двигает; take-tracker не изменён. **E8-4.2a `TimeGridSnap.h`:** `nearestGrid` O(1) (`floor(t/step+0.5+1e-9)*step`, half tie → вверх); шаги 0.1/0.25/1 (default 0.25, enabled=false); `snapTime(candidate,gridStep,edges,threshold)` (сетка квантует при включённом шаге; edge в пределах порога побеждает если ближе/равно, tie→edge; внутри edges tie→меньшему времени; grid off = исторический edge-snap); `hairlinesReadable(px/s,step,minSpacingPx=6)`; `stepFromSetting` строго `"0.1"/"0.25"/"1"` (off/мусор→0.25); `stepForSetting`. **E8-4.2b:** persist `ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25` (валидация при чтении; `persistTimeSnap`/`persistUiState`); `snapEdgesFor` больше не генерирует все секунды O(length) — края клипов + `0` + playhead; move/trim — `snapTime`, split — `nearestGrid` (только сетка; на границе клипа — raw playhead); `Alt` обходит всё; hairline-сетка в `paint` по `trackLaneArea` (alpha 0.55 `brand::border`) при `hairlinesReadable`, скрыта только при Alt-drag; snap-чип в ruler `Snap off/0.1/0.25/1` (левый клик — цикл, правый — меню, статус при смене); **16 ключей `Timeline_*`** EN/RU (+ unit-бюджеты). **E8-4.3 `TimelineRulerControls.h`:** `[-] 24×20 · [Fit] 32×20 · [+] 24×20` + snap-чип 76×20 в правом кластере (gap 4/8/8, inset 8; на узком ruler чип опускается, кластер валиден с 104 px); paint/hover/disabled/tooltips/hit-test; клики не seek/scrubbing/selecting; disabled-кнопки потребляют клик без callback; ПКМ по чипу → меню; `TimelineViewState`: `zoomButtonStep=1.25`, `fitSpanSeconds` (floor 10 s / cap 6 h), `maxSpanSeconds=min(6h,1.05×session)`, `canZoomIn/Out`, `isFitView`, `pixelsPerSecond`; общие `zoomTimelineBy`/`timelineZoomIn/Out`/`timelineFit`; `pushTimelineControls` из `refreshTimelineWindow`; якорь zoom — playhead если в окне, иначе центр; клавиатура `Cmd/Ctrl+wheel`, `+/-` (1.5×), `F/Home`, `Z` сохранены; Fit 56-мин сессии работает. **Отклонения от UX §7:** лимит 4–400 px/s не вводился (span-модель R3: min span 1 s ≈ 1000 px/s; max `min(6h,1.05×session)`; на Fit `[-]` активна до 1.05× длины, `[+]` стоп на 1 s); порог hairlines 6 px (спека 8); alpha 0.55 (@60 %); split только к сетке; шаг кнопок 1.25× vs клавиатура 1.5×; якорь zoom; клип-кластер перекрывает крайние тики/маркеры; сетка поверх клипов; при `timeSnapEnabled=false` (дефолт) прежней целосекундной привязки нет (края/0/playhead; 1 s только явно). **ASan на `0c521f6` (105, инкрементально):** сборка 1451 s, `ctest` **12/12**, **537.07 s** (unit 8.53 s, integration 478.34 s); targeted ASan `timeline*,clip snap*,Epic 4 clip editing*` — unit 15/21 (431), integration 5/111. **Числа:** Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit **304 / 273 813** (105; Mac 273 800); targeted integration `timeline*,Epic 4 clip editing*,clip edits:*` 6/6 (167); `automation:*,markup:*,timeline seek*` 66/66 (2 894); targeted unit 8/134; integration `timeline: ruler zoom buttons…` 1/16. **Follow-up'ы (не блокеры):** клики в gap'ах внутри `clusterBounds()` проваливаются в scrub/seek (consume-без-callback); hairlines поверх name-overlay (рисовать до/клипать); disabled-вид/hover при `!isEnabled()`; `tr()` в `Timeline::paint` каждый кадр (кэш); `pixelsPerSecond` helper не используется (дубль формулы); тест-гэпы (`snapTime` negative/NaN/edge boundary, cycle/persist settings, Alt-drag hairline hide, follow integration); ручной визуал/приёмка `[4]` pending. **Статус:** code complete; ручная приёмка `MANUAL_TEST_EPIC8.md` `[4]` — pending у владельца; per-phase dmg нет. §7.39 |
| Epic 8 фаза 5a (loop-range/playback core, record-pass safety) (delivered) | **Merge `116a4dd`** (`feat/e8-5a-loop-core` от `main` `7b58035`: `0bdd55c` `feat(studio): loop range/playback core + record-pass safety (E8-5a)` + фикс ревью `6d69c9c` `fix(studio): E8-5a review — mark loop edits dirty, sanitise loop maths, guards/tests`; `--no-ff --signoff`; **8 файлов, +1825/−8**; новый `src/studio/LoopRangeMath.h` 226 строк). Ревью `code-reviewer`: 1-й раунд **`changes requested`** (M1 dirty) → `6d69c9c` (M1 dirty + миноры); **дельта-ревью `approve`** (нит-ы m1–m3 необязательные). **Session loop API:** `setLoopRange`/`clearLoopRange`/`getLoopRange`/`hasLoopRange`/`setLoopEnabled`/`isLoopEnabled`; диапазон в TRANSPORT-состоянии Edit (`loopPoint1`/`loopPoint2`, переживает save/open, не undo), `looping` — флаг; `edit->markAsChanged()` только при фактическом изменении (CachedValue `um=nullptr`; без undo; неизменённые значения не пачкают). **Guards:** нет сессии; запись / record pass; concert RECORDING-сессия; A/B measurement; enable без диапазона — `"Set a loop range first."`; `clearLoopRange` сбрасывает точки и `looping` (идемпотентно); non-finite/вне таймлайна — отказ. **Open reset:** loop-точки переживают reopen, транзитные `looping` и `recordingPunchInOut` сбрасываются. Сохранённый loop за укороченным таймлайном не клампится (свежий `setLoopRange` клампит). **`LoopRangeMath.h` (pure, `juce_core`):** ordered range, min 0.1 s (UX-пол, не engine-лимит 2 с), clamp `[0, maxEnd]`, не-инвертирующие `resizeStart`/`resizeEnd`, `move`, `hitTest` (`none`/`start`/`end`/`move`), non-finite санитайз. **Defect 1:** `record()` проверяет `isRecording()` после движка; откат mutes/gate/automation write/`modelTakeActive`; канонические EN-ошибки из публичного `describeEngineRecordRefusal()`: `Engine_LoopNoRange`/`LoopRangeNotFinite`/`LoopRangeOutside`/`LoopWhileRecording`/`LoopInConcertTake`/`RecordLoopTooShort`/`RecordLoopPunchConflict`/`RecordRefused` + RU. **Defect 2:** self-stop движка в `pollModelRecording` разбирает pass до capture/save; `withRecordPassMutesLifted` только при записи; `beginRecordPassMutes` пропускает `pendingTakeFiles`; гигиена `pendingTakeFiles`. Loop не влияет на `WavExport`. **Решение A:** v1 = loop playback + punch; **loop-record отложен** (TE 3.5.0: 1 клип + скрытые `_take_`/дубли/`<Deleted>` — recovery-риски); guard по `record()` при `looping` реализован в 5b (`Engine_RecordWhileLooping`). **Гейт 2 ASan на `6d69c9c`:** сборка 1492.21 s, `ctest` **12/12**, **557.05 s** (integration 494.31 s); unit **307 / 275 906**; targeted **13/13 (301)**, регресс **41/41 (5266)**, **12/12 (280)**; Mac fast-set 3/3; `--i18n` OK; `add_test=12`. §7.40 |
| Epic 8 фаза 5b (loop band в ruler, record-while-looping guard) (delivered) | **Merge `cc9cc0c`** (`feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720` `feat(studio): Epic 8 phase 5b — loop band in ruler + record guard while looping` + фикс ревью `831676a` `fix(studio): Epic 8 phase 5b review — rollback tests, band/marker priority, minors`; `--no-ff --signoff`; **11 файлов, +2038/−54**; новый `src/ui/TimelineLoopBand.h` 341 строка). Ревью `code-reviewer`: 1-й раунд **`changes requested`** (M1 потеряно покрытие rollback-веток Defect 1 после guard; M2 конфликт band с маркерами в 6 px полосе; миноры) → `831676a` (M1 reachable rollback-тесты model/legacy + хуки `getRecordSerialForTest()`/`hasPendingTakeFilesForTest()`, ветки `describeEngineRecordRefusal()` помечены defensive; M2 маркер выигрывает у body/create/toggle, handle-зоны выше маркеров, band рисуется до маркеров; handle hit-строки y1..8, short-range split resize без toggle, ПКМ-меню скрыто при пустом состоянии, единая `dragThreshold`, hover/Esc/disabled/меню-тесты) → **дельта-ревью `approve`** (нит-ы косметические: Alt-hover-курсор handle показывает resize, маркер ровно на границе рисуется поверх handle, disabled-курсор маркеров в Normal). **`src/ui/TimelineLoopBand.h` (pure, `juce_graphics`):** band 6 px высотой, отступ 2 px сверху (`bandInsetTop=2`, строки y 2..7), жесты body/create/toggle только в 6 px полосе; handles `▼` **8×8** (визуал y1..9), hit-зоны ±8 px по x от края, hit-строки **y 1..8** (`inHandleRows()`); `resolveGesture()` — приоритет: controls (`[-][Fit][+]`/snap-чип) → `Shift`-выбор → loop handle-зоны (resize; `Alt` = move) → marker → band body (toggle / `Alt`-move / create на пустой полосе) → scrub; disabled/no-edit → `none`; `Alt` вне полосы не меняет поведение; `loopMenuState()`; `loopband::dragThresholdPx = 3` (дубль из `Timeline.h` удалён). **Короткий диапазон:** ширина `< 16 px` → зона делится пополам (левая = `resizeStart`, правая = `resizeEnd`, toggle недоступен); ровно 16 px — ветка «ближний край». **`Timeline.{h,cpp}`:** band paint — idle `accent`@18 %, активный loop playback `accent`@30 % + 2 px accent-полоса по низу band; handles `accent` full; **band под маркерами**; подписи тиков/маркеров сдвинуты на `y+9` (подписи y 9..21, тики y 21..25); жесты: drag handle → resize (`LoopRangeMath`, `Session::setLoopRange`), `Alt`+drag band/handle → move, drag по пустой полосе → create, клик по телу range → toggle loop playback (`setLoopEnabled`), ПКМ → меню «Turn loop playback on/off» + «Clear loop range» (`clearLoopRange`; скрыто при `!hasRange && !looping`, пункты enabled при `hasRange || looping`); `Esc` отменяет незавершённый press (применённые live-изменения не откатываются); курсоры/тултип; hover — тот же `resolveGesture`; ошибки/статусы через `onLoopStatus` → `showStatus` (EN-ошибки движка локализуются); `MainComponent.cpp` подписывает `onLoopStatus`, `timeline.repaint()` после open. **`Session.{h,cpp}` — guard `record()` при loop playback:** отказ ДО любых изменений pass-state (mutes/gate/automation write/model flag/`pendingTakeFiles`/`recordSerial`), общий для model и legacy; EN `"Stop loop playback before recording. Loop recording is not available yet."` (`Engine_RecordWhileLooping`), RU «Остановите воспроизведение по кругу перед записью. Запись в loop-режиме пока недоступна.»; ветки `describeEngineRecordRefusal()` — defensive/diagnostic mirror (недостижимы через `record()`). **i18n:** 1 engine-ключ + 8 `Timeline_Loop*` (EN/RU). **Тесты:** unit — геометрия band/handles, приоритет всех владельцев (граница 6 px, y=1/8 handle, body 2..7, overlapping handles, controls/snap поверх band, disabled/no-edit → none, Alt), short-range split, `loopMenuState`, EN/RU; integration — create/resize/Alt-move/clamp/toggle + «Set a loop range first.» → callback; приоритет вне полосы (scrub/Shift/marker drag/zoom/snap/Alt); open с сохранённым range → band виден; marker flag выигрывает у band body, loop handle — у маркера; hover/Esc/disabled mid-drag/ПКМ-меню; **M1-фикс:** `record refused by engine with an open pass rolls back (model)`/`(legacy)` — реально достижимый движковый отказ (model merge mode «Don't make recordings from this device», legacy MIDI `recordingEnabled=false`), rollback + recovery; три 5a-теста guard переведены на studio-guard; model self-stop → seek. **Гейт 2 ASan на `831676a` (105):** сборка `rc=0`; полный `ctest` **12/12**, **553.41 s** (integration 495.64 s, unit 7.69 s); unit **310 / 276 895**; integration **448** кейсов; targeted **11/283** passed. **Числа:** Mac fast-set **3/3**; `check_ui_ascii.py src --i18n` → `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12`. **Отклонения от `EPIC8_UX_SPEC.md` §7:** active fill 30 % + 2 px accent-полоса (idle 18 %); клик по телу range = toggle (отмена `Esc`); ПКМ-меню (toggle/clear; скрыто при `!hasRange && !looping`); подписи тиков/маркеров на `y+9`; нет текстовых подписей `loop-in`/`loop-out` (только `▼` 8×8); приоритет handle → marker → body (маркер выигрывает у body/create/toggle, handle-зона — у маркера; band под маркерами); hit-строки handle y 1..8 (body/create/toggle только 6 px, y 2..7); короткий диапазон (<16 px) — split без toggle; горизонтальная hit-зона handle ±8 px; `Esc` отменяет незавершённый press без отката применённых live-изменений. **Остаток фазы 5:** 5c punch (`recordingPunchInOut`, `looping=false` на punch, split старых клипов по in/out + мьют окна, опц. авто-стоп, отказы concert/legacy, UI, i18n, тесты), 5d docs/приёмка/финальный dmg; ручная приёмка `[5]` pending; per-phase dmg нет; установленная сборка (`c167ee3d…`/`d0d09ea9…`) E8-3/E8-4/E8-5 и R7 не содержит; rollback `…20261224T165747Z/` (prior `f52f156`). §7.41 |
| Epic 8 фаза 5c (punch-in/out) (delivered) | **Merge `e7781fd`** (`merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording, auto-stop, loop-band UI)`; `--no-ff --signoff`; ветка `feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210` `feat(studio): E8-5c punch-in/out plan, Session API, recording, auto-stop and loop-band UI` + `6a4c58e` (tests/probe adaptation) + `cf3b768` `fix(studio): E8-5c review — effective punch window, prep auto-restore, overlapping clips, raw engine probes` + `6b0f693` `fix(studio): E8-5c delta review — partial-take punch restore, plan cleanup, test stability`; **10 файлов, +4401/−17**; новый `src/studio/PunchPlan.h`). Ревью `code-reviewer`: раунд 1 **`changes requested`** (B1 partial punch оставлял немую дыру `[in,cursor)`; B2 стоп/отказ до захвата звука оставлял окно замьюченным; B3 два перекрывающихся клипа на armed-треке — второй мьютился целиком; B4 потеряны сырые engine-probe факты P5/P6/P10b/P11b; миноры) → `cf3b768` → дельта #1 **`changes requested`** (R1 ручной stop внутри окна оставлял немой хвост окна; M1–M6) → `6b0f693` → **дельта #2 `approve`** (N1–N6 не блокирующие follow-up'ы). **`src/studio/PunchPlan.h` (pure, `juce_core`):** `minWindowSeconds=1.0`, `engineDeadZoneSeconds=0.5`, `engineRewindSeconds=1.0`, `engineRewindThresholdSeconds=0.1`, `autoStopEpsilonSeconds=1e-6`; `ClipSpan`, `SplitPoint{clipIndex,time}`, `Plan{splitPoints, muteClipIndices}` (per clip); `effectivePunchWindow(cursor, window)` = `[max(window.start, punchResolvedStart(cursor,window)), window.end]` (partial из курсора внутри окна → `[cursor,out]`; dead-zone курсор → `[cursor,end]`-кламп); `planPunchWindow` (резы строго внутри клипа с margin, касание — не overlap; уже muted не включаются; все перекрывающиеся клипы); `punchWindowUsable(range, min=1.0)`; `punchCursorZone`/`punchDeadZone`/`punchResolvedStart`; `shouldAutoStopPunchRecording`; `clipOverlapsWindow`; `loopband::LoopMenuState` расширен (`punchArmed`, `punchToggleEnabled`), `loopMenuState(hasRange, looping, punchArmed, punchUsable)`, `punchLabelMinWidth=32`, `punchLabelRect`. **Session API:** `setPunchInOutEnabled(bool, String& error)` / `isPunchInOutEnabled()`; флаг = `Edit::recordingPunchInOut` (TRANSPORT state, persist, `markAsChanged()` только при фактической смене, без undo); guards: нет сессии / запись+pass / A-B (действие `"change punch in/out"` + RU) / concert RECORDING; `setPunchInOutEnabled(true)` при `looping` выключает looping; `setLoopEnabled(true)` при armed punch → отказ `Engine_LoopWhilePunch`; `clearLoopRange` сбрасывает и punch; `setLoopRange` при armed punch разрешён (окно <1 с — отказ на `record()`); open reset сбрасывает флаг (точки сохраняются). **`record()` с punch armed** (guard'ы до любых мутаций pass-state; первым — 5b-guard `Engine_RecordWhileLooping`): concert → range (`Engine_PunchRangeRequired`) → окно <1 с (`Engine_PunchRangeTooShort`) → мёртвая зона `[loopEnd−0.5, loopEnd+0.1)` (`Engine_PunchBeforePunchOut`) → legacy/MIDI-armed (`Engine_PunchLegacyUnsupported`; MIDI-only → legacy-путь, MIDI+model → отказ всего прохода). **Prep** (model audio armed): `preparePunchTracks` по эффективному окну — split в in/out + mute окна, **одна undo-транзакция «Punch in/out»** (лениво, один `commitStructural` до roll), без pass-мьютов (`beginRecordPassMutes` не вызывается — pre/post звучат), трекинг собственных мьютов (`punchPrepMutedClips`); при `≥ loopEnd+0.1` — `setPosition(loopStart−1.0)` (прежняя позиция восстанавливается при отказе движка); отказ движка после prep → откат pass-state + восстановление prep-мьютов. **Восстановление при неполном покрытии** (`finishPunchPrep`): полное покрытие тейком — мьюты остаются; иначе (early stop до/внутри окна, отказ движка, self-stop/device-loss, stop в середине окна) tracked prep-клипы: без пересечения с тейком → размьют целиком; частичное → разрез по границам тейка (с `minClipSeconds`) + размьют незакрытых кусков, покрытый остаётся muted; пользовательские mute не трогаются; zero-length take (`≤1e-6`) отбрасывается (клип снимается, take-запись не создаётся); `close()` восстанавливает/сохраняет через `finishPunchPrep`; `createOrOpenEdit` сбрасывает prep-состояние; live-клип и `getActiveTake()` клампятся к `[max(punchIn,loopStart), min(pos,loopEnd)]`. Prep — undoable (детерминированно 2 шага), флаг — не undo. **Авто-стоп:** `pollPunchRecording()` в `timerCallback` (10 Hz, message thread) перед `pollModelRecording()`: armed && recording && !rendering && `livePosition ≥ loopEnd` (eps 1e-6) → полный `Session::stop()` (идемпотентно; тихо, без статус-ключа); отклонение v1 — транспорт на punch-out не продолжает играть (follow-up), без пользовательского тумблера. **UI:** ПКМ-меню band — loop toggle (disabled при armed punch) / `Arm punch in/out` (disabled, если окно <1 с) / `Disarm punch in/out` / Clear; индикация armed punch — заливка как active + рамка и торцы `brand::error` 1 px + подпись `PUNCH` (7 px mono, ширина ≥32 px, all-caps токен как `REC`) + tooltip; клик по телу band при armed → ошибка в `onLoopStatus`; жесты/приоритеты 5b, scrub/Shift/marker/zoom/snap не тронуты; кнопки в transport-row и хоткея нет (follow-up). **i18n:** `Engine_PunchWhileRecording`, `Engine_PunchInConcertTake`, `Engine_PunchRangeRequired`, `Engine_PunchRangeTooShort`, `Engine_LoopWhilePunch`, `Engine_PunchBeforePunchOut`, `Engine_PunchLegacyUnsupported`; `Timeline_LoopMenuPunchEnable`/`Disable`, `Timeline_LoopStatusPunchOn`/`Off`, `Timeline_LoopBandPunchTooltip` EN/RU (+ RU-словарь A/B). **Тесты:** unit **316** (было 310), integration **481** (было 448); новые unit (punch plan splits/mute/effective window/overlapping clips, cursor zones, menu state, label rect, EN/RU); integration 13+ кейсов (set/guards/mutual exclusion/clear/dirty/open reset; writes only window + undo/redo; partial from inside; cursor beyond → rewind; count-in; multi-track; legacy/MIDI/concert отказы; engine refusal rollback + restore; manual stop mid-window tail audible + `WavExport`; stop на punch-in без zero-length; already-muted no empty transaction; overlapping clips both split; auto-stop at punch-out; stopping before punch-in no clip; second tick no double-insert; punch+`WavExport`); raw probe-кейсы 5 + Session-path P1–P11. **Гейт 2 ASan на `6b0f693` (105):** сборка `rc=0`; полный `ctest` **12/12**, **602.32 s** (integration 543.69 s, unit 7.59 s); unit **316 / 278 897**; integration **481** кейс; targeted `punch*,loop band*,loop range*,record refused*,WavExport*` **51/51 (1380 asserts)**; Release targeted **51/51**, регресс `timeline:*,engine self-stop*,loop points survive*,WavExport*` **21/21 (477)**. **Числа:** Mac fast-set **3/3**; `python3 tools/check_ui_ascii.py src --i18n` → OK; `add_test=12`; 5a/5b-тесты не изменены (дифф аддитивный). **Follow-up'ы (не блокеры):** N1 `close()` при активном punch-roll оставляет замьюченное окно на диске (нет capture/save); N2 `close()` между `stop()` и тиком `pollModelRecording` → возможен дубль old+take при save; N3 глобальный `fullCoverage` (любой take) вместо per-track на multi-track; N4 порог junk `1e-6` vs margin `1e-3`; N5 junk-drop для всех model-теков (вне 5c) + сиротский файл; N6 `ensureTransaction` до вставки; ранее: playback continues на punch-out, хоткей/кнопка punch, MIDI punch, pre-roll отдельно от count-in, undo-transaction границы (350 ms), 5a/5b nit-ы, `pendingTakeFiles`, teardown `stopRecording` на играющем транспорте. **Статус:** Epic 8 фаза 5c — **delivered in code** (merge `e7781fd`); **фаза 5 (5a/5b/5c) — code complete**; остаток — **5d** docs/manual `[5]`/финальная приёмка/опц. финальный dmg; ручная приёмка `[5]` pending у владельца; per-phase dmg нет; **переустановка обязательна** — установленная сборка (`c167ee3d…`/`d0d09ea9…`) не содержит E8-3/E8-4/E8-5 и R7; rollback `…20261224T165747Z/` (prior `f52f156`). §7.42 |
| P2-1e verification (delivered) | Ветка `feat/p2-1e-verification` от `main` `762f4da`: `e9672f3` + фикс `2c9a180` → **merge `fdf16e6`** (`merge: P2-1e verification — render, relocation, orphan and mute/solo audio tests (FR-AUT-7)`; `--no-ff --signoff`; только `tests/test_integration.cpp`, **+655**). Ревью `code-reviewer`: **`approve with comments`** на `e9672f3` (блокеров/мажоров нет; миноры m1–m4 закрыты `2c9a180`: структурная проверка `notes.json`, повторный reopen orphan-ghost'ов, комментарий pair-pan margin ~7.2 дБ, pair volume `Approx(12.0).epsilon(0.15)`). **ASan-гейт на `2c9a180` (105, инкрементально):** `ctest` 12/12, `521.51 s` (integration 471.41 s, unit 3.50 s); targeted ASan `automation:*` 42/42 (2 272). Числа (Release, 105): unit 271 / 193 303; новые P2-1e 5/5 (262 assertions); `automation:*` 42/42 (2 273); регресс 80/80 (7 497); Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **5 новых тестов:** рендеры с track/pair-кривыми (12.00/12.00/7.23 дБ RMS); reopen + перемещённый каталог сессии (без второй копии в `notes.json`); master/pair orphan-ghost'ы (warn, `count==2`, переживают третий reopen); master mute при master pan curve; замьюченный трек с volume curve + solo. Аудит: прод-багов нет; SIGSEGV в новом тесте — удержание `VolumeAndPanPlugin::Ptr` через `session.close()` (исправлено тестовым скоупом). **P2-1 (1a–1e) полностью в коде; ручная приёмка P2 (`MANUAL_TEST_P2.md`) на установленной `f52f156` — pending у владельца; новая dmg — по решению владельца.** |
| P5-3.1 mono-check measurement (delivered) | Ветка `feat/p5-3-mono-check` от `main` `45054a5` (P5-0 docs): `51962f8` (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) + `3284b4c` (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`) → **merge `3f0acce`** (`merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report (FR-MM-17, NG9)`; `--no-ff --signoff`; **8 файлов, +362/−1**; новый `src/studio/MonoSum.h`). Ревью `code-reviewer`: **`approve with comments`** на `3284b4c` (блокеров/мажоров нет; F1 — док-рассинхрон `MONO_CHECK.md` (писал 1-канальный метр, код — 2-канальный dual-mono) → закрыт этим docs-коммитом; m1 — нет автотеста CLI `--measure`; m2 — `monoBuffer` для моно-файла). **ASan-гейт на `3284b4c` (105, инкрементально):** сборка 1 366 s, `ctest` **12/12**, **527.53 s** (integration 473.45 s, unit 7.43 s); targeted ASan `mono check:*`, `mastering render*`, `WavExport*`, `render report*`, `region export*`, `stems export*`, `A/B reference:*` — **41/5 376**. Числа (Release, 105): unit **272 / 193 325** (Mac 272 / 193 312); targeted 41 (5 374); Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Доставлено:** `MonoSum.h` (`foldGain = 0.5f`, `foldSample`, `foldStereoToMono`, `computeDeltaStereoMonoLu` — неконечное → 0); аддитивные `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` в `WavExport::Measurements`, `--measure` JSON и `.report.json` `measured`; `measureFileControlled` — один потоковый проход (`blockSize = 16384`), **второй 2-канальный `te::LoudnessMeter`** на `mono = 0.5*(L+R)`, **дублированном в L/R** (dual-mono; mono-файл — второй метр не создаётся, поля копируются, `delta = 0`; `>2` каналов — только первые L/R); `RenderReport` — 3 поля в `measured` аддитивно (`measureError` → `measured:null`, `ok:false`, без новых ключей); `main.cpp` `--measure` печатает 3 поля аддитивно (пользовательского `--help` по полям нет). **Тесты:** unit `mono check: fold-down arithmetic and stereo/mono delta` (17), `render report:*` (81); integration `mono check: engine meter on folded mono and delta contract` (реальные WAV: correlated / anti-phase / wide / mono / 4 канала / тишина / missing), `mastering render:*` расширен; регресс 41/5 374. **Факты** (48 кГц/24 бит, 1.5 с, амплитуда 0.5): correlated `L=R` → `delta = 0.0`, `monoSum = −6.7036`, TP `−6.0206`; wide (440/660) → `delta = −3.0104`, `monoSum = −9.6367` (стерео `−6.6263`), TP `−6.439`; антифаза → `−100` floor, `delta = −93.2964`; моно-файл → `delta = 0.0`; hard-panned стерео → `delta ≈ −3.01 LU`; 4 канала → независимо от ch3/ch4; тишина → `−100/−100`, `delta = 0`. **Доки синхронизированы:** `MONO_CHECK.md` (dual-mono), `MANUAL_TEST_P5.md` `[5-3]`, `MIXING_GUIDE.md` §6.1/§10.2, `USAGE_RU.md`/`USAGE.md`, `PLAN_STUDIO_LEVEL.md` §5.5, `EPIC9_GAPS.md` §5.6, `STUDIO_SPEC.md` 1.36.0, `docs/README.md`. **Follow-up'ы (не блокеры):** m1 — автотест CLI `--measure`; m2 — `monoBuffer` только для стерео; P5-1 on-site; P5-2 свой плагин; P5-3.4 гайд/примеры; ручная приёмка `[5-3]` на новой сборке. §7.33 |
| P5-0 docs (delivered) | **docs-only (2026-12-24), кода нет:** `docs/adr/0006-stereo-spread-and-own-plugins.md` (**Accepted**, D34/FR-MM-17/NG9/FR-MM-2/NFR-L-5; свой плагин — отдельный репозиторий, AGPLv3, JUCE 9.0.3, VST3 macOS arm64 + Linux x86_64, AU macOS, LV2 не экспортируется, не бандлится; `NOTICE`/`LICENSES`/`DEPENDENCIES` студии не меняются); `docs/MONO_CHECK.md` (измерение движковым `te::LoudnessMeter` на свёрнутом моно `0.5*(L+R)`; аддитивные поля `monoSumIntegratedLufs`/`monoSumTruePeakDb`/`deltaStereoMonoLu` в `--measure` JSON и `.report.json` `measured`; CLI/отчёт v1, UI-контрола нет; **P5-3.1 measurement — доставлен `3f0acce`, см. строку выше и §7.33**); `docs/MANUAL_TEST_P5.md` (скелет `[5-0]`–`[5-4]`; `[5-3]` заполнен); `STUDIO_SPEC.md` **1.35.0** → **1.36.0**; `PLAN_STUDIO_LEVEL.md` §5.5; `EPIC9_GAPS.md` §5.6; `docs/README.md`; §7.32. **P5-1/P5-2/P5-3.4/P5-4 pending.** |
| Очередь (2026-12-26, обновлено) | **Новая сборка с recording-session reopen fix (`7577cca`+) → переустановка → восстановление/verify концертов владельца (§7.43) → приёмка `MANUAL_TEST_0.1.4.md`** (pending у владельца); **Epic 8 фаза 5d** (manual `[5]` → финальная приёмка → опц. финальный dmg/переустановка по решению владельца; per-phase dmg не делать); **Epic 8 фаза 5c — delivered in code** (`e7781fd`: `feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` + `9cf3210` + `6a4c58e` + `cf3b768` + `6b0f693`; 10 файлов, +4401/−17; `src/studio/PunchPlan.h`; ревью 1-й раунд `changes requested` → `cf3b768` → дельта #1 `changes requested` → `6b0f693` → дельта #2 `approve`; ASan на `6b0f693` 12/12 `602.32 s`, unit 316 / 278 897, integration 481; **фаза 5 (5a/5b/5c) code complete**); loop-record — **deferred (decision A)**; **Epic 8 фаза 5b — delivered in code** (`cc9cc0c`: `feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720` + `831676a`; 11 файлов, +2038/−54; `src/ui/TimelineLoopBand.h`; loop band/жесты в ruler + record-while-looping guard `Engine_RecordWhileLooping`; ревью 1-й раунд `changes requested` → `831676a` → дельта `approve`; ASan на `831676a` 12/12 `553.41 s`, unit 310 / 276 895; ручная приёмка `[5]` pending; per-phase dmg нет); **Epic 8 фаза 5a — delivered in code** (`116a4dd`; дельта-ревью `approve`; ASan на `6d69c9c` 12/12 `557.05 s`; unit 307 / 275 906); **Epic 8 фаза 4 (E8-4.1/4.2a/4.2b/4.3) — code complete** (`e82514c`), ручная приёмка `[4]` pending у владельца; **фаза 3 (3a/3b) — код доставлен** (`678374a`/`6a80bec`), ручная приёмка `[3]` pending у владельца; установленная dmg (`c167ee3d…`/`d0d09ea9…`) не содержит E8-3/E8-4/E8-5/R7; **R7 acceptance — ручной прогон 5 кейсов A1–A5 с реальной Ollama/tool-calling моделью у владельца** (`MANUAL_TEST_AGENT.md`); **in-app Assistant — отдельным решением владельца (правка NG12)**; P5-1/P5-2/P5-4 — приёмка владельца (`MANUAL_TEST_P5.md`), remote/Linux для P5-2 — владелец; **R — reclaim закрыт (no-op), очистка кандидатов 12.22 GiB — только по решению владельца**; приёмка установленной сборки (`c167ee3d…`/`d0d09ea9…`, installed — awaiting owner acceptance): `MANUAL_TEST_P2.md`/`P4`/`I18N §8`/`P5 [5-3]`/`CONCERT_PREP`/`C4`/`P1`/`C3`/`FX_WINDOWS`; фикс macOS-раннера — отдельной строкой |
| P4-4 per-session mastering settings (delivered) | Ветка `feat/p4-4-mastering` от `main` `b707f37` (UX-спека `docs/UX_MASTERING_SETTINGS.md`): `40a3902` + фиксы ревью `075f7c4`, `57a6f4d` → **merge `804fac8`** (`merge: P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`; `--no-ff --signoff`; **21 файл, +3 459/−121**; новые `src/studio/MasteringTargets.h`, `src/ui/MasteringSettingsModel.h`, `src/ui/MasteringSettingsDialog.{h,cpp}`, `src/ui/ActionRowLayout.h`, `assets/icons/sliders-horizontal.svg`). Ревью `code-reviewer`: 1-й раунд `changes requested` (M1 `--true-peak` на plain-сессии не включал `normaliseByLUFS` — флаг инертен; m1 rollback при ошибке `save()` оставлял failed-транзакцию в redo; m2 callback диалога без `sessionSerial`; m3 тест-гэпы/точность/CLI-бинарник; m4 locale-зависимый `strtod` в `parseNumeric`) → `075f7c4` → дельта `changes requested` (M-new `saveInternal(false)` без лифта monitoring bypass/bus-listen → временное состояние утекало в `.tracktionedit` + bypass оставался; m-a порядок проверок в callback; m-b тест silent-rename-fail; m-c fallback текста ошибки; m-d CLI-парсер `strtod`; m-e ниты) → `57a6f4d` → дельта **`approve with comments`** (блокеров/мажоров нет). **ASan на `57a6f4d` (105, инкрементально):** сборка 1 377 s, `ctest` **12/12**, **513.82 s** (integration 463.77 s); targeted ASan `mastering settings:*`, `mastering render*`, `WavExport*`, `A/B reference:*` — 40/40 (5 513). Числа (Release, 105): unit **271 / 193 303** (Mac 271 / 193 290); `mastering settings:*` **10/10 (454)**; регресс **150/150 (10 131)**; Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Доставлено:** `MasteringTargets.h` (pure; `WavExportMastering`/`defaultMastering()` перенесены, `MasteringSettings`, `validate/parseNumeric/canonicalize/toJson/fromJson/sameSettings/toWavExportMastering/applyCliOverrides`; диапазоны −70.0…0.0 / −30.0…0.0, дефолты `{true, −13.5, true, −1.0, false}`; `parseNumeric` без locale, `,`/`.`, без экспоненты/ведущей точки; JSON 5 ключей, per-field default, `dither` false; stored-цели квантуются к 0.1 дБ; `--true-peak` включает `normaliseByLUFS`; `--plain-render` → оба false; конфликт → exit 2); Session: свойство Edit `rrsMasteringTargets`, `get/setMasteringSettings(settings, error)` + алиасы, одна undo `Mastering settings` + save, no-op равного, A/B guard, тихое сохранение `saveInternalQuietLiftingTransients()` (лифт bypass/bus-listen без модалок, подтверждение записи, откат `undoCurrentTransactionOnly()` без redo-мусора, восстановление dirty, fallback `Could not save the session.`); CLI: база = session (если Edit открыт) иначе `defaultMastering()`, `applyCliOverrides` поверх, в сессию не пишется, `parseNumeric`; GUI: `masteringForSession(session)` для session/region/Markup `Export mix`, `beginWavExport` без `defaultMastering()`, стемы/multitrack/raw — без mastering, отчёт `targets.*` = фактические значения, `dither` false; UI: `MasteringSettingsDialog` 440×330 (native title bar, Esc/Enter/Tab, поля target/ceiling + валидация `,`→`.`, диапазоны, `Dither: off (24-bit)` без тумблера, caveat hold-back/CLI, `Reset to defaults`/`Cancel`/`OK`, статусы `Mst_Saved*`/`Mst_SaveFailed`), icon-only `masteringButton` в тулбаре после `stemsButton` + пункт `Mastering settings...` (`Marker_MenuMastering`) в меню Markup, disabled при `anyExportBusy()`/без сессии, `sessionSerial` + `SafePointer` в callback, `ActionRowLayout.h` gap 8→6 (5-я кнопка не переносится на 1100×820); i18n: **28 новых ключей** EN/RU; тесты: unit 271 / 193 303 (+4), `mastering settings:*` 10/10 (454), регресс 150/150 (10 131). **Решения:** R6-9 dither — **off at 24-bit** (фиксировано, без тумблера/CLI v1); brickwall/−13.5 LUFS — свой DSP не пишем (NG9/D34), внешний лимитер/`cm`/ffmpeg; precedence CLI > session > defaults. Follow-up'ы — §7.29. **P4 (P4-1..P4-4) полностью доставлен в коде; ручная приёмка P4 — pending у владельца; next P5 → P0.5b → R → агент; P2-1e** |
| Recorder hotfix (delivered) | Ветка `feat/recorder-hotfix`, `d1a2588` + фикс `6de3bc3` → **merge `5bec73a`**: **FR-CAP-30** — `reserveFileSpace(file, reservedBefore, deltaBytes)` (macOS `F_PREALLOCATE`+`F_PEOFPOSMODE`, `fst_length=delta`, `F_ALLOCATEALL`; Linux `fallocate(KEEP_SIZE,0,reservedBefore+delta)` идемпотентный total), low-water `step/4` + top-up до `written+step` (5 мин), `reclaimFilePrealloc()` в `assembleChannel` (`ftruncate(size+1)`→`ftruncate(size)`, SHA не меняется; Windows no-op); замеры: mac до finalize `allocated=8 658 944` → после `16 384`, Linux `16 384`; 2 ч симуляция — max хвост 15 мин/канал (`129 600 000 B`), 13 каналов ≈ 1.569 GiB. **FR-CAP-31** — lock активного `concertRecorder` (`begin`/Open → finalize), guard'ы на `setInputTrackModel` (diff enabled/armed/role/hardwareInput, add/remove input/track), `setTrackArmed(false)`, `setTrackInputMapping`, `removeInput`, `removeUnusedInputs`, `removeAudioTrack`, `addAudioTrack`, `createTrackFromInput`, `convertTrackToMidi`, `updateRoutingSend(REC)`; разрешены Stop/trim/mute/solo/pan/gain/markers/MON/MAIN/rename/model volume-pan; ключи `Concert_ChannelLockedStatus`; файлы `src/studio/ConcertGuards.h`, `src/ui/SessionStatusText.h`. Тесты: unit 4× prealloc + `concert guards: lock lifetime…`; integration lock 88 assertions + UI lock 29 assertions. Локально/105: Mac fast-set 3/3, `--i18n` OK, `add_test=12`; Linux 105 Release — unit **226 / 83 969**, полный `ctest -C Release` **12/12 (353.89 s)**; ASan — в гейте 2. **Дельта-ревью `approve with comments` на `6de3bc3` (блокеров/мажоров нет; Nit/Info + follow-up `setRoutingModel`/submix под lock); гейт 2 на `6de3bc3`: Release 12/12 `352.61 s` + ASan 12/12 `401.86 s` (первый ASan — stale `test_studio.cpp.o` со старым enum, не код); DELIVERED.** **Dmg/установка новой сборки — DONE (devops, 2026-12-20):** dmg `76a148de…` (14 936 030 B, mtime 21:52:15 MSK), бинарь `f1a69853…` (32 225 024 B, `--version` 0.1.3, quarantine снят), GUI не запускался — installed — awaiting owner acceptance; rollback `…20261220T185225Z/` = `061a89e` (`4ce12769…`). **Фикс `6de3bc3`:** Major — `Session::undo()/redo()` под channel-lock → false + locked-ошибка (стек не тронут); `beginConcertRecording` после setup делает `clearUndoHistory()` + `beginNewTransaction()`; `MainComponent::undoEdit()/redoEdit()` показывают локализованный `Concert_ChannelLockedStatus`; тест channel-lock расширен до **108 assertions** (canUndo==false после begin, undo/redo false под lock, транспорт не остановлен, после finalize без потери треков/mapping). Minor — `reclaimFilePrealloc` best-effort: сбой `open()/fstat()/первого ftruncate` → warning, канал остаётся `completed` (байты целы), fail-closed только если size остался `size+1`; новый тест `concert finalize keeps the channel when the prealloc tail cannot be reclaimed (best effort)`; комментарий `ConcertGuards.h` исправлен; nit'ы тестов (`== want`, `<= 900s*rate=129 600 000 B`, `*13 <= bytesForSeconds(13,900)`, SHA с эталоном до prealloc/finalize, порог `size + 64 KiB`). Прежний ключ-заголовок удалён — остаётся только `Concert_ChannelLockedStatus`. Числа `6de3bc3`: Mac fast-set 3/3; unit prealloc/guard 5/183; channel-lock 108/108; panel 29/29; Linux Release unit **227 / 83 921**, `--i18n` OK, `add_test=12`; полный гейт 2/ASan — будет. Follow-up: `setRoutingModel` не блокируется (REC-ячейки — аудит; diff-guard при функциональном REC); `reclaim` меняет `size→size+1→size` (APFS/Linux ок); полный integration на Mac невозможен (CoreAudio headless). `EPIC9_GAPS.md` §5.4y [отчёт] |
| P3.6a/b (delivered) | `feat/concert-retake-collapse` @ `be13c87` (от `f616862`) → **merge `061a89e`** в `main`: **retake** (FR-CAP-29 — Record/`R` после финализированного тейка → `Start recording again?`/«Начать запись заново?», `Old clips will be overwritten.`/«Старые клипы будут перезаписаны.»; OK → предпроверки до удаления (устройство/каналы, план, `checkFreeSpace`, `hasWriteAccess`), удаляются только `record.json`/`journal.jsonl`/плановые `audiofiles/NN_<role>.wav`/`audiofiles/.take/` (чужие файлы целы), `beginConcertRecording(storedRequest)` → Edit без клипов/курсор 0, общий `startConcertTakeWhenReady(false)`; `Open`/студийные — без диалога; hash-pass guard по `sessionId`) и **сворачивание Inputs/Tracks** (FR-MX-10 — шеврон, 30 px `collapsedPanelHeight`, `inputsPanelHeight()` в `InputTrackLayout.h`, `ui.inputsCollapsed`, оба режима). **Ревью `approve with comments` на `be13c87` (блокеров нет); гейт 2 на `be13c87`: Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`. DELIVERED**; open follow-up'ы — §7.15; локально: fast-set 3/3, `--i18n` OK, `add_test=12`; integration на 105: `concert retake*` 2 passed/89 assertions, `Inputs/Tracks panel: manual collapse*` 1 passed/13 assertions. `EPIC9_GAPS.md` §5.4x [git + отчёт] |.

| P3-3/P3-4 UI (delivered) | `feat/p3-3-p3-4-ui` (`14d4f7c` + фикс `0f4b37d`) → **merge `76cbf02`** в `main`: Copy/Paste settings/chain в FX (2-я строка, нижняя зона 124 px, отдельная кнопка `To track...` + меню, без шеврона `▾`), пикер `TrackPickDialog` и диалог `RegionApplyDialog` — модальные top-level `juce::DialogWindow`; меню региона Apply to same group / selected regions (источник — текущий микс, диалог/отчёт/одна undo); бейджи сцены через `SceneBadgeModel` (dirty через `hasUnsavedSceneEdits()` + fallback base-сравнение), предупреждения apply в статус, restored-бейдж `Marker_ScenesRestoredBadge`; +8 ключей EN/RU, −6. **Ревью:** 1-й раунд `changes requested` (B1 wrong-scope Clip/Master paste, M1–M8) → фикс `0f4b37d` → дельта **`approve with comments`** на `0f4b37d`. **Гейт 2 на `0f4b37d`:** Release **12/12** (`334.23 s`), ASan **12/12** (`384.92 s`). Follow-up'ы (M-A пустая цепь-очистка и др.) — **open** (§7.13); `docs/UX_FX_WINDOW.md` §8 синхронизирован с кодом; ручная приёмка — `MANUAL_TEST_C4.md` §3a. `EPIC9_GAPS.md` §5.4v [git + отчёт] |
| P2-1a automation core (delivered) | Ветка `feat/p2-1a-automation-core` от `2c21da3`: `8e5cad0` (core) + фикс `b8fd611` → **merge `f95bbd2`**: **дельта-ревью `approve with comments` на `b8fd611`** (блокеров/мажоров нет; minor follow-ups — §7.17); **гейт 2 на `b8fd611`:** Release **12/12** (`361.49 s`) + ASan **12/12** (`413.34 s`) на 105 (на `8e5cad0` до фикса `359.71 s`/`410.05 s` — не канон); локально unit **230 / 84 016**, integration `automation:*` **10/10 (422)**, регресс 59/59 (2 088) / 67/67 (2 421), Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-AUT-1/2/5/7 (partial, extended):** `AutomationMap.h` (one converter); Session API track volume/pan + master volume/pan + linked pair (set/clear/offset/get, одна undo-транзакция, `persist=false` без записи; legacy wrappers; generic API отклоняет участника пары; legacy volume — совместимость до v4); **master mute wins** (`MonitorLimiterPlugin` `rrsMasterMuted` zeroing, monitoring + offline render, FR-LIM-5 note; fail-closed); static setter guards + `MixRecipeApply` pre-pass; orphan warning (`warning: ignored orphan automation curve for missing parameter '<paramID>'`); undo/redo fix. Corrections: FR-AUT-2 (`getCurve()`, one curve per param), FR-AUT-3 per-track (реализация 1b). **Install новой сборки — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance** (`5bec73a` не менялась; приёмка pending). Далее: **1c** рецепт v4 → **1b** modes/write-on-move → **1d** lane UI → **1e** → P2-2. Детали — §7.17, `EPIC9_GAPS.md` §5.4z |
| P2-1c recipe v4 (delivered) | Ветка `feat/p2-1c-recipe-v4` от `f7e73a7`: `85f0e63` → **merge `08f37c4`**: ревью **`approve with comments`** (блокеров/мажоров нет; minor follow-ups — §7.18); **гейт 2 на `85f0e63`:** Release **12/12** (`363.30 s`) + ASan **12/12** (`415.24 s`) на 105; локально unit **231 / 84 201**, `mix recipe v4:*` **2/2 (196)**, `automation:*` **12/12 (472)**, регресс passed; Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **`MixRecipe` v4 (FR-AUT-1/2/7 partial):** `panAutomation[]`, `masterAutomation` (volume/pan), `pairAutomation[]` по `pairId`; v4-поля в `<4` отвергаются (`requires version 4`, `expected 1 .. 4`); writer минимальный (v1–v3 байт-в-байт; `needsVersion4`/`effectiveVersion`); **дубли `automation[]`/`panAutomation[]`/`pairAutomation[]` запрещены** (`automation[]` — ужесточение и для v1–v3, было last-wins); **capture:** пара один раз в `pairAutomation[]` (`pairId`, `optional:true`), участники не дублируются; легаси volume пары — только если нет volume-кривой; мастер — только непустые; старые сцены/`mix.json` остаются v3; **apply:** phase 1 — `panAutomation` участника link-group всегда ошибка, member `automation[]` + pair `volume` — ошибка (FR-AUT-1), unknown `pairId` optional → warning+skip, иначе ошибка, дубли — ошибка; phase 2 через P2-1a API (`persist=false`), один save, same-curve no-op, идемпотентно; `automationChanged`/`anythingChanged`/`exactFormChanged`/`onlyExternalRecipe` учитывают новые поля; `Outcome` счётчики `panAutomation`/`masterAutomation`/`pairAutomation` (не в тосте — follow-up); `--apply-mix`/`MixFileModel.h` v1..v4; сцены работают. **Cheap P2-1a fixes:** `offsetPairAutomation` no-op при зажатом shift; дубли `automation[]` (parser+apply); reopen/`loadMonitorLimiterState` fail-closed (`masterMuted` сброс + warning); комментарий `Session.h:3024`. **Install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance** (`5bec73a` не менялась; приёмка pending). Далее: **1b** modes/write-on-move → **1d** lane UI → **1e** → P2-2. Детали — §7.18, `EPIC9_GAPS.md` §5.4z2 |
| P2-1b modes/write-on-move (delivered) | Ветка `feat/p2-1b-modes-write` от `03f9712`: `110f773` + фикс `5e77759` → **merge `1fdc21e`**: дельта-ревью **`approve with comments`** на `5e77759` (M1/M2 закрыты; minors/nit'ы); **гейт 2 на `5e77759`:** Release **12/12** (`371.60 s`) + ASan **12/12** (`421.95 s`) на 105 (на `110f773` до фикса `366.91`/`421.01 s` — не канон); локально unit **233 / 84 450**, `automation:*` **20/20 (737)**, регресс 47/47 (2454)/13/13 (553); Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-AUT-3/4/5:** per-track режимы `read/touch/latch/write` (`AutomationModes.h`; `AutomationScope{track,master}`; Session API; default `read`; persist в Edit; `persist=false`; no-op равного; одна undo `Automation mode`; точки не удаляются; отказ во время пасса; на open `setReadingAutomation(true)`+`setWritingAutomation(true)`); write-on-move (`begin/update/endAutomationWrite`: пасс = одна undo `Automation pass`, save в конце при `persist=true` и `dirty` по `um.getNumActionsInCurrentTransaction()>0`, пустой пасс без undo/save; движок `parameterChangeGestureBegin/End`+`setParameter`, flush 10 Гц; `AutomationRecordManager::setParameter` в Tracktion 3.5 нет — факт; touch/write punch-out, latch до stop; `write→latch` мастер — только если писал (`masterPunchedIn`); undo/redo/close/open сбрасывают пасс; offline render resume; `isRecording()` guard; после пасса `refreshAutomationAfterUndoRedo`); read+play+curve: track volume — trim, pan/master — обобщённый offset-жест (`begin/offset/endAutomationOffsetGesture`, одна undo, один save на drag, от точки нажатия; legacy обёртки), вне playback/`isRecording` — static setter (+`Auto_NotPlayingHint`); pair participant: write/offset отказ (`Track belongs to a linked pair; use the pair automation API.`), legacy `offsetTrackVolumeAutomation` не тронут, pair-стрип — FR-MX-4 (1d); MixerPanel: drag+wheel (debounce 400 мс) → write/trim/offset/static; double-click в write — через жест; WR-бейдж `Auto_BadgeWrite`; stop во время drag — успех; master mute/limiter/ceiling/send/trim/pan не задеты. **Ключи (4):** `Auto_BadgeWrite`, `Auto_NotPlayingHint`, `Auto_WriteFailed`, `Auto_PassRecorded` (остальные `Auto_*` — 1d). **Follow-ups:** `performSingleAutomationWrite` double toast on stop; stale comment; conditional offline test; `!edit->isRendering()` guard в finish-таймере; pair write/offset + pair-стрип (FR-MX-4, 1d); offset pan/мастера от точки нажатия; playback в обход `Session::play()`; GUI WR/live-область и pair-тесты — 1d; M1/M2 nit'ы. **Install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance** (`5bec73a` не менялась; приёмка pending). Далее: **1d** lane UI → **1e** → P2-2. Детали — §7.19, `EPIC9_GAPS.md` §5.4z3 |
| P2-1d lane UI (delivered) | Ветка `feat/p2-1d-lane-ui` от `689e42c`: `ef80e71` + фикс `553e40c` → **merge `f52f156`**: дельта-ревью **`approve with comments`** на `553e40c` (M1/M2 закрыты — engine-parity 75 assertions; minors/nit'ы); **гейт 2 на `553e40c`:** Release **12/12** (`370.91 s`) + ASan **12/12** (`427.92 s`) на 105 (гейт на `ef80e71` до фикса: Release 12/12 `370.24 s`, ASan 11/12 — флейк `playback_selftest`, на `553e40c` прошёл — не канон); локально unit **241 / 183 835**, `automation:*` **24/24 (1006)**, регресс **75/75 (2702)**; Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-AUT-6:** `AutomationLaneLayout.h` (64 px + master-лейн + gutter 112 + hit 9/Bézier 8 + engine-compatible Bézier + регресс геометрии), `AutomationSnap.h`, `AutomationLaneModel.h` (настройки `ui.automation*`), Session point API (`AutomationCurveTarget`, add/move/setCurve/delete/clear/get, `hasAutomationTarget`, `getIgnoredOrphanAutomationCount()`, `getAutomationPassStartSeconds()`), лейн в `MainComponent` (AUTO/×, следование, точки/Bézier/Linear/Clear, Vol/Pan/режимы, snap/Alt, live-пасс `WR`, orphan hint, empty state, `EditActionLock` 6→7 `"automation"`, busy scrim, `isRecording()` guard, pair-лейн через pair API без режима/live), `AUTO`/`WR`-бейджи (`Auto_Badge`, `Auto_BadgeTip`), **39 ключей `Auto_*`** (4 из 1b + 35). **Fix `553e40c`:** M1 engine Bézier parity (`curve*2` в `bezierPoint`, parity-тест `autocurve::valueAt` vs `te::AutomationCurve::getValueAt`, `shapeHandle` vs `getBezierHandle`, ±0.25/±0.5/±0.75/±1 — 75 assertions); M2 `mixer_layout::layoutTrackFxRow` (`MixerLayout.h`: резерв `bypassMin 12 + fxMin 14 + gaps`, `AUTO` скрыт <16 px, B/FX минимумы на 38/46/50/60/70/100 — unit, P3-2 регресс закрыт); minors (bounds `selectedTrackIndex` после undo/redo, no-op move/setCurve, кэш `AutomationCacheKey`/`automationCacheDirty`, `pointAt`/без копии вектора, один `AUTO→WR` бейдж, readout reset after mouseUp, `nextIndexAfter >=`, удалены `laneEmpty`/`isValidGrid`, тултипы не на disabled/orphan, hover без `refreshTimelineWindow`). **P2-1 (1a–1d) в `main`.** **Dmg/install — DONE (devops, 2026-12-21):** сборка `f52f156` (P2 1a–1d + всё ранее) — build `scripts/local-macos-build.sh --jobs 4` (`build ok in 2206s`, configure 10 s, всего 36:57; ccache 527 hits / 865 misses = 37.86 %, cache 0.8/5.0 GB); dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **15 024 934 B**, mtime **2026-12-21 18:37:34 MSK**, sha256 `3335bcd6418876c426e315aa3bb492e9a072204f6ac0fd7650c8a5c8011c54f6` (`hdiutil verify` exit 0 VALID); бинарь **32 420 704 B**, mtime Dec 21 18:34:40 2026, sha256 `51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b` (= сборка = dmg = установленный), `--version` 0.1.3, Info.plist 0.1.3/0.1.3, quarantine снят, том отмонтирован, **GUI не запускался — installed — awaiting owner acceptance**; rollback `…20261221T151534Z/` = прежняя `5bec73a` (`f1a69853…`, 32 225 024 B). Далее: **1e** приёмка/верификация (`MANUAL_TEST_P2.md` `[1a]`–`[1d]`) → P2-2. Follow-ups (ревью): порог `AUTO` 16–23 px может обрезать текст (проще 24/скрывать), на стрипах <54 px бейдж скрыт и входа в лейн нет; `automationCacheDirty` после смены сцены только с automation — низкий риск; косметика статуса/hover; `curveValueAt`-обёртка не используется в src; pair-лейн mode/live + pair-стрип FR-MX-4; `paint` всё ещё строит `juce::Path`; GUI-визуал/статус после drag/undo — ручная проверка. Детали — §7.20, `EPIC9_GAPS.md` §5.4z4 |
| P2-2a plugin parameter automation core (delivered) | Ветка `feat/p2-2a-plugin-automation-core` от `becd934`: `0ee88b9` core + test fixes `dcb3063`/`2b07f75` → **merge `a666dee`**: ревью **`approve with comments`** на `0ee88b9` (блокеров/мажоров нет; minor follow-ups — §7.21); **гейт 2 на `2b07f75`:** Release **12/12** (`375.97 s`) + ASan **12/12** (`434.23 s`) на 105 (ASan-прогоны `0ee88b9`/`dcb3063` падали из-за UAF в тесте — не прод-код); локально unit **243 / 183 904**, `automation:*` **29/29 (1450)**, регресс **100/100 (4846)**; Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-AUT-8 фаза 2, ядро (partial):** `PluginParameterMap.h` (normalized↔native через `NormalisableRange`, `validatePoints`, лимит 10 000 точек); `Session::PluginParameterTarget`/`PluginParameterInfo`; listing builtin/external эффектов на треках (вкл. return/bus) и мастере (`getTrackPluginAutomatableParameters`/`getMasterPluginAutomatableParameters`, inactive/дубли пропускаются, защищённые `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter`, инструменты/clip-плагины исключены); `get/set/clearPluginParameterAutomation` (normalized 0..1, undo `Plugin parameter automation`/`Clear plugin parameter automation`, `persist=false`, `bypass=false`, `updateToFollowCurve`, `restartPlayback`, save); point CRUD через plugin-kind `AutomationCurveTarget` (те же undo-имена); static guards builtin/master/generic `setPluginParameterValue` + `ExternalPluginParameterUndoAction`; трек-плагин делит `Track::automationMode` с volume/pan, master-плагин — кривые/read/recipe без write/режима (**2b**); orphan-тесты (paramID исчез/плагин удалён/clip-plugin ghost); ошибки EN (`No such plugin parameter.`, clip/instrument/protected not supported); render builtin/external/master ≥ 1 дБ RMS (факт ~8.5/8.5/9.54 dB); state+curve/reopen/relocation. **Scope v1:** эффекты на треках/bus/мастере; clip-плагины и инструменты вне v1; write-on-move (**2b**), recipe v5 (**2c**), UI lane picker/FX ParamRow (**2d**) — следующие. **Install:** установленная `f52f156` (`51fd6e04…`/dmg `3335bcd6…`) не менялась — awaiting owner acceptance; новая dmg — после 2b–2d/решения. Детали — §7.21, `EPIC9_GAPS.md` §5.4z5 |
| P2-2c recipe v5 (`pluginAutomation[]`) (delivered) | Ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс `1fdba0d` → **merge `56ca1ba`**: 1-й раунд ревью **`approve with comments`** на `985aac9` (блокеров нет; 2 мажора — M1 контракт/тест deferred `paramId` планового external, M2 keep-set для skipped-optional в `pluginsExact` — + миноры) → дельта-ревью **`approve with comments`** на `1fdba0d` (блокеров/мажоров нет; M1/M2 закрыты, миноры в follow-up); **гейт 2 на `1fdba0d` (Linux-105):** Release **12/12** (`381.80 s`) + ASan **12/12** (`438.99 s`); локально unit **244 / 184 132**, integration `mix recipe v5:*` **5/5 (368)**, `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `automation:*` 29/29 (1 451), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test=12` | **FR-AUT-7/8 phase 2 recipe v5:** `MixRecipe` v5 поле `pluginAutomation[]` (корень и сцены) — `scope` `track`/`bus`/`master` (`trackIndex` 1-based, возвратный трек допустим как track; `bus` exact cue-mix имя; `master` — без них), идентификация плагина ровно одна ветка — **builtin** (`builtin` + `index` ≥ 0, 0-based среди того же `typeId`, default 0) **или** **external** (`vendor`+`name` trim non-empty + `ordinal` ≥ 0, 0-based среди hosted external, default 0), `params`/`state`/`enabled` запрещены; `paramId` non-empty; `points` обязателен (пустой = clear): `time` ≥ 0 finite non-decreasing, `value` normalized 0..1 finite, `curve` −1..1 finite default 0; лимиты **10 000 точек / 1000 entries**; неизвестные ключи и дубли ключа `(scope, trackIndex|bus, identity, paramId)` → ошибка; `optional` bool default false; `version < 5` с `pluginAutomation` → `requires version 5`, версия 6 → `expected 1 .. 5`. Writer минимальный (v1–v4 байт-в-байт; `pluginAutomation` только при непустом; пустые `points` → `[]`; `index`/`ordinal` только >0; `needsVersion5`/`effectiveVersion`). Capture: только непустые кривые; track builtin/external (не return), cue-return → `scope:"bus"` (без дубля как track), master; `optional:true`; пустые vendor/name → warning+skip; protected/instrument/clip не листятся. Apply: phase 1 (до мутаций) — валидация/резолв, учёт плановых инсертов (`plugins[]`/`buses[].plugins`/`masterPlugins`) и exact removals, keep-set `pluginsExact` только для достижимых целей с существующим параметром, кап 1000 и для hand-built `Recipe`; missing plugin/parameter: `optional` → warning+skip, required → ошибка; protected/instrument/clip → ошибка (instrument — даже optional). Плановый **external** `paramId` проверяется отложенно сразу после блока вставки плагинов; structural-записи подавлены (`writesSuppressed`) до успеха, при провале этой проверки файл/аудит не пишутся; в памяти до проверки применены формы и вставка плагина (исключение задокументировано в `MixRecipeApply.h`). Phase 2: `sameCurve`-skip только при `pluginsExact` (sparse-повтор идентичной кривой применяется как форма-рекорд), clear/set с `persist=false`, `++Outcome::pluginAutomation`, `pluginAutomationChanged` в `anythingChanged`, `onlyExternalRecipe` учитывает `pluginAutomation`; sparse-рецепт с только-optional пропусками делает один save; `persist=false`/no-op — без записи. Сцены v5 и region snapshot/restore (`RegionSceneGuard`) работают через тот же parse/apply; `--apply-mix` понимает v1..v5; `MixFileModel` парсит v5. **Next:** 2b write-on-move → 2d UI lane picker/FX ParamRow → 2e. **Install:** установленная `f52f156` не менялась; P2-2c в неё не входит; новая dmg — после 2b–2d/решения. Детали — §7.22, `EPIC9_GAPS.md` §5.4z6 |
| P2-2b plugin parameter write-on-move (delivered) | Ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee` (`feat(studio): plugin parameter write-on-move (P2-2b, FR-AUT-8)`) → **merge `8ea56b9`** (`merge: P2-2b plugin parameter write-on-move (FR-AUT-8)`; `--no-ff --signoff`): ревью **`approve with comments`** на `c355aee` (блокеров/мажоров нет; миноры в follow-up — §7.23); **гейт 2 на `c355aee` (Linux-105):** Release **12/12** (`385.04 s`, build 132 s) + ASan **12/12** (`444.56 s`) (configure→build ~1046 s; первичный локальный ssh оборвался по 900-секундному лимиту инструмента во время ASan-сборки, удалённый процесс продолжился, лог `ctest` подтвердил 12/12, exit 0 — не падение гейта); локально unit **244 / 184 132**, integration `automation:*` **33/33 (1 741)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-AUT-8 фаза 2, write-on-move plugin-параметров:** Session API `beginPluginAutomationWrite(target, error, persist=true)` / `updatePluginAutomationWrite(target, normalisedValue, error)` / `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`, `getPluginParameterAutomationValue(target)` (normalised 0..1); `AutomationWritePass` расширен plugin-целью, один пасс = одна undo-транзакция `Automation pass`, dirty по `getNumActionsInCurrentTransaction() > 0` + `sawRecording`, пустой пасс (движок ничего не записал) — без undo/save, `persist=false` — без записи, один save в конце; запись через движок (`parameterChangeGestureBegin/End` + `setParameter(pluginparam::normalisedToNative(valueRange, v), sendNotification)`, flush 10 Hz движка); валидация NaN/±Inf и выход за 0..1 — отказ с EN-ошибкой (не clamp). Режим: трек-плагин делит `Track::automationMode` с volume/pan; `read`/не-playing/`isRecording`/`isRendering` — отказ; смена режима точки не удаляет; **master plugin write запрещён** (`Master plugin parameters do not support write-on-move.`), master-кривые read/recipe работают без write. Punch-in/out: touch/write — punch-out на gesture end (`write→latch` движком); latch — пасс до stop; plugin-carrying play-start punch-in в `beginAutomationPassForPlayStart`; расширены `recordAutomationPassActivity`, `endAutomationPassEngineGestures`, `finishAutomationPassAfterTransportStop`, `abortAutomationPassForUndoRedo`/`EditReplacement`, `suspend/restoreAutomationWriteForRecording`, offline-render resume; `!edit->isRendering()` в finish-таймере и guard'ах begin/update. Refusals: master/clip (`clipIndex>=0`)/instrument/protected/inactive/missing/no param (ошибки резолва 2a), второй target при открытом пассе, volume/pan↔plugin пасс взаимоисключение, mutation API (`set/clearPluginParameterAutomation`, point CRUD) при открытом пассе отказывают. **Linked-pair member plugin write разрешён** (решение: pair-API покрывает только volume/pan, plugin-кривые трековые; отдельный тест), volume/pan pair-refusal сохранён. 4 новых integration-кейса (33 `automation:*` всего; старые тесты не изменены/не ослаблены — 0 удалённых строк). **Next:** 2d UI lane picker/FX ParamRow → 2e. **Install:** установленная `f52f156` не менялась; P2-2b в неё не входит; новая dmg — после 2d/решения. Детали — §7.23, `EPIC9_GAPS.md` §5.4z7 |
| P2-2d plugin parameter UI (delivered) | Ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4` (UX-спека `docs/UX_AUTOMATION.md`): `added2b` (`backend follow-ups and lane target model`) + `a727faf` (`FX parameter lane picker, FX ParamRow AUTO/WR badges and mixer plugin badges`) + `e9cd17a` (`P2-2d review — refuse FX-row gesture fallback, mixer AUTO 54 px threshold, minors`) + `e9184eb` (`test(studio): isolate P2-2d FX-row refusal test from external plugin state-flush undo stray`) → **merge `4735bd4`** (`merge: P2-2d plugin parameter UI — lane FX picker, FX ParamRow, AUTO/WR badges (FR-AUT-6/8)`; `--no-ff --signoff`): ревью 1-й раунд **`changes requested`** на `a727faf` (B1 — отказ `beginPluginAutomationWrite` в FX-строке проваливался в static/ломал `Automation pass`; M1 — порог `AUTO` 62 px vs канон 54; миноры) → фикс `e9cd17a` → дельта **`approve with comments`** (B1/M1 закрыты; миноры в follow-up) → гейт ASan выявил over-constrained тест B1 (`getUndoDescription` после `save()` с external-кривой: `ExternalPlugin::flushPluginStateToValueTree` добавляет пустое undo-действие — pre-existing) → фикс теста `e9184eb` (разделение builtin/external сессий) → **гейт 2 на `e9184eb` (Linux-105):** Release **12/12** (`387.21 s`) + ASan **12/12** (`448.98 s`) (ASan-сборка полная 1309 s; Release build 146 s); локально (Release) unit **245 / 185 437**, integration `automation:*` **37/37 (2 032)**, `fx panel*` **2/2 (174)**, `automation fx picker:*` **1/1 (41)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-AUT-6/8 фаза 2, plugin parameter UI:** 19 файлов — новые `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`; изменены `src/studio/Session.{h,cpp}`, `src/ui/{AutomationLaneLayout,AutomationLaneModel,MixerLayout,FxWindowModel}.h`, `src/ui/MainComponent.{h,cpp}`, `src/ui/FxPanel.{h,cpp}`, `src/ui/MixerPanel.{h,cpp}`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`, `tests/test_studio.cpp`, `tests/test_integration.cpp`. Backend: no-op set/clear (ε time 1e-9/value,curve 1e-6) без undo/save/restart; ε `valuesClose` в `setPluginParameterValue`/builtin/master setter; external identity trim+case-insensitive; `ExternalPluginParameterUndoAction::perform == false` → ошибка; `formatPluginParameterValue`; `serializePluginParameterTarget`/`resolvePersistedPluginParameterTarget` (строгий percent-кодек `%FF`/`%00`/invalid UTF-8 → отказ); `curveTargetForLane`; mixer-хелперы; `!isRendering()` guard в `pause()/stop()/suspendAutomationWriteForRecording()`; double-toast throttle 300 мс (`shouldReportPassRecorded`); `sceneChangeInvalidatesLaneCache`. UI: чип `FX ▾` (трек/master; pair — нет; overflow `FX→Pan→Vol`), поповер 280×≤320 (группы builtin/external, `(k)`, галочка, скролл, клавиатура, Esc/клик-вне, empty; bypassed/inactive/missing/instrument отфильтрованы); normalized-ось 0..1 (сетка 0/0.5/1), 2-строк. gutter, readout с кэшем; жесты/undo plugin-kind; live `WR`/30 Hz poll только при записи/пассе; persist `ui.automationFxTarget`/`ui.automationMasterFxTarget` (старые `ui.automationParam`/`ui.automationMasterParam` совместимы; нерезолв → fallback `Vol` без перезаписи ключей); master-plugin — кривые/точки можно, режим disabled + тултип `Auto_MasterPluginNoWrite`, `WR` нет; track-plugin делит `Track::automationMode`. FX-окно: builtin `ParamRow` 54 px + бейджи `AUTO`/`WR` под label (клик → лейн; write-on-move drag через `begin/update/endPluginAutomationWrite`, иначе статика + `Auto_NotPlayingHint`; master — статика + тултип); external — view-toggle `[Editor][Automation]` в right header (редактор hide, не destroy), строки 28 px, `Auto_FxParamsEmpty`; master-plugin — без `WR`/записи; микшер `AUTO` min **24 px**, скрыт на стрипах **< 54 px** (`autoBadgeMinStripWidth = 24+2+12+2+14`), armed при plugin-кривой/режиме трека, `WR` при plugin-записи трека (мастер — только vol/pan); 10 новых ключей #40–#49 (всего 49 `Auto_*`, 39 не тронуты). Фикс `e9cd17a`: B1 — `RowGestureStart { write, staticPath, refused }` (отказ не проваливается в static, пасс A жив, 70 assertions); M1 — `autoBadgeMinStripWidth = 54`; миноры m1–m9, m11. **P2-2a–2d доставлены, 2e — docs-пакет.** Установленная `f52f156` не менялась; новая dmg — по решению (после 2d/2e). Детали — §7.24, `EPIC9_GAPS.md` §5.4z8 |
| P4-2 render hardening (delivered) | Ветка `feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` (`feat(studio): P4-2 render scope, CLI validation, progress+cancel, NFC and ±1 ms (FR-MST-3/4)`) + фиксы ревью `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be` → **merge `36f2f9a`** (`merge: P4-2 render hardening — CLI validation, selected tracks, progress/Cancel, NFC and ±1 ms (FR-MST-3/4/5)`; `--no-ff --signoff`; 22 файла): ревью `code-reviewer` 1-й раунд `approve with comments` → `changes requested` ×3 → финал **`approve with comments`** на `fa5f1be`; **гейт ASan на `fa5f1be`:** **12/12 `466.22 s`** (105; инкрементальная сборка `569 s`; integration `416.24 s`, unit `3.42 s`; промежуточные `2d63dde`/`99b3a66`/`e0f07df` — `467.33`/`467.86`/`468.45 s`, не канон); unit Mac **252 / 183 560**, 105 Release **252 / 183 573**; targeted `region export*, WavExport*` **13/13 (322)**; регресс **95/95 (4 843)**; Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-MST-3/4/5/7:** `ExportCli.h` (мастеринг-флаги без `--export-session`/`--export-regions` → `error: <flags> need --export-session or --export-regions`, exit 2; проверка после `--PluginScan`, до `--version`/`--measure`/`--list-plugins`/selftests; конфликт `--plain-render` сохранён); **selected tracks** (`ExportSelection.h` `mapTrackSelection`, `WavExportRange::{trackIndices, selectionTrackNumbers}`, `te::toBitSet` → `params.tracksToDo`, `useMasterPlugins=true`; `--export-session`/`--export-regions`; отчёт `selection: { kind: "tracks", trackNumbers }` только при выборе; stale/out-of-range список → `The selected tracks do not exist in this session.` до `createDirectory()`; CLI out-of-range → exit 2); **progress/Cancel** (`MainComponent::beginWavExport` модальный `AlertWindow`, стадии `rendering`/`measuring`, Cancel → `cancelAndWait()` → общий `finishWavExport`, `requestId`-guard; `WavRenderStage.h` `wavCancelDecisionFor`/`wavCancelDecisionAfterJoin` — `failed` приоритетнее, `done` → success; `RegionExport::ExportControl {shouldCancel, onProgress}`, отмена чистит temps/не трогает старый destination/report/останавливает батч; `MarkerListPanel::exportRegion` диалог; `RegionExportOutcomeUi.h` классификация по фактическому `Outcome`; ключи `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`; диалог только при `getPeer()!=nullptr`); **NFC/±1 мс** (`UnicodeNfc.h` `nfc::normalize`, CCC по `unicodedata` 13.0 — 0 расхождений; `sanitizeLabel` до trim/разбиения, `baseFileName`/`uniqueFileName`, `region.label`/`scene.label`; тест ±1 мс: кадры ≤48 при 48 кГц, NFC-кириллица в имени/отчёте); **P4-1 follow-up'ы** m2 комментарии `WavExport.h`, m4 `restoreError`/лог backup/Windows-текст ошибки в `installPairAtomically`/`installAtomically`, m6 crash между rename задокументирован в `RenderReport.h`. **Follow-up'ы P4-2 (не блокеры):** `isRegionExportCancelledError` `endsWith("Cancelled")` может ловить `NotCancelled`/`OperationCancelled`; UI-wiring тест `MarkerListPanel::exportRegion` (сейчас только pure-классификатор); `Main_ExportFailed` с пустым `{error}`; Windows-ветка `installAtomically` не собиралась/не тестировалась; ручная GUI-проверка диалогов прогресса/Cancel (headless их не создаёт). Установленная `f52f156` не менялась; P4-2 в неё не входит; dmg — по решению владельца. Детали — §7.26, `EPIC9_GAPS.md` §5.6 |
| P4-3c reference A/B panel UI (delivered) | Ветка `feat/p4-3c-ab-ui` от `main` `cd0da4f` (UX-спека `docs/UX_AB_REFERENCE.md`): `6de5706` (`feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)`) + фиксы ревью `c4384e9`, `9996aad`, `c5bd920` → **merge `922a110`** (`merge: P4-3c reference A/B panel UI, model and i18n (FR-AB-1…5)`; `--no-ff --signoff`; 16 файлов, +4 053/−6; новые `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`): ревью `code-reviewer` 1-й раунд `changes requested` (M1–M4 + m1–m4) → `c4384e9` → дельта `changes requested` (B1 UAF meters в 4 путях; M1 repaint; m1 stale `localLoadError`; m2 hotkey-тест) → `9996aad` → дельта `changes requested` (B1 early-failure `buildConcertEdit` + `openConcertSession` reset без detach; M1 тест attach метра; m1 submix move; m2 master-meter identity) → `c5bd920` → дельта **`approve with comments`** (блокеров/мажоров нет); **гейт ASan на `c5bd920`:** **12/12 `503.35 s`** (105; инкрементальная сборка 1276 s; integration 453.07 s; на `9996aad` `501.68 s` — не канон); unit **267 / 189 349** (Mac 267 / 189 336); targeted **104 / 8 740**; B1-тесты **2 / 43**; `concert session:*` 10/181; Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **FR-AB-1…5 UI (P4-3c; P4-3 полностью доставлен в части кода):** `ReferenceAbPanel` — компактный бар 56 px (3 строки 22+14+14) в правой колонке над нижней панелью (не в `MixerPanel`; master-бюджет 220/22/25 и пресеты не тронуты); видим, когда `!concertMode`, Edit открыт, есть хотя бы один трек или загруженный эталон и высота ≥ 142 (56+6+80); контент ≥684 px с overflow-тирами; row1 `[A/B][source] filename…` + `[Session][Selection] [MIX][REF] [Measure/Cancel] [Clear] [Load default] [WAV...]` (painted-чипы 22 px, тултипы), row2 статус (hint/notMeasured/measuring NN%/measuredLine/cancelling/error/loadError), row3 deltas+meta, 2 px accent-прогресс; timer 15 Гц + `ChangeListener`, `TooltipClient`; `AbReferenceUiModel.h` (pure): приоритет `locked > exportBusy > loadError > empty/loaded/measured(+error)`, `classifyMeasurementDone`, span Session/Selection с clamp `[0, editLength]`, pin Selection сбрасывается и не «воскресает», scope-подпись фиксируется на успехе, loader failure → `loadError`, ошибка поверх валидного эталона не теряет старый; контролы `Load default`/`WAV...` (`Kind::reference`, `SafePointer` + `serialAtOpen`)/`Clear`/`MIX↔REF`/`Measure`/`Cancel`/`T`-хоткей (без модификаторов, вкл. `Ctrl` на macOS, repeat-guard, без эталона не потребляет); `editlock::lockedPanels` остаётся 7; **38 ключей `Ab_*`** EN/RU; **Session (bonus):** LevelMeasurer UAF — `detachMeters()` перед каждым `edit->deleteTrack`, early-failure `buildConcertEdit`, `openConcertSession` failure-ветки, defensive detach, `metersMatchCurrentTracks()` + refresh после submix move; **follow-up'ы (не блокеры):** B1-тесты на фиксированных 150 ms, `hasTrackMeterClientForTests()` не проверяет identity, defensive detach — fallback, `metersMatchCurrentTracks()` при `masterMeter==nullptr`, `decideAbHotkey`/`keyPressed` e2e, Session-мутаторы без guard, слабые cue/convert guard-тесты, `close()` + `routingSavePending`, `ab`-блок GUI-отчётом не пишется, `getAbReferenceInfo().measured` не заполняется, Windows-ветка, ручной звук/click-free. Установленная `f52f156` не менялась. Детали — §7.28, `EPIC9_GAPS.md` §5.6 |
| Следующий шаг / очередь (2026-12-24) | **1. P4-3 полностью доставлен в части кода (P4-3a `d94d6c8`, P4-3b `bf40b03`, P4-3c `922a110`), next P4-4** (−13.5 LUFS/mastering UI/VST/docs) → P5 (стерео-спред/ширина + внешние/свои плагины, ADR 0006) → P0.5b → пакет R → агент (независимые пакеты можно вести параллельно в отдельных worktree); **ручная приёмка `[4-3c]`** (визуал/RU/click-free MIX↔REF/T на реальном устройстве, `lissa-day-041226` read-only) — pending у владельца; **P2-1e** (добор тестов/приёмка P2); новая dmg — после P4 / решения владельца. **Установленная сборка `f52f156` не менялась** (P4-1, P4-2, P4-3a/3b/3c и P2-2 2a–2d в неё не входят; полная приёмка владельцем по чек-листам — pending; владелец 2026-12-22 бегло проверил, всё ок). **Приёмка P4-1/P4-2/P4-3** — по `MANUAL_TEST_P4.md` (`[4-1]`, `[4-2]`, `[4-3b]`, `[4-3c]`; на сборке из `main` `922a110`+ или новой dmg); приёмка P2 — `MANUAL_TEST_P2.md` (`[1a]`–`[1d]`/§4a + `[2-2a]`/`[2-2c]`/`[2-2b]` API/тесты; `[2-2d]` — §4e), `MANUAL_TEST_CONCERT_PREP.md` (base + §3a + §6), `MANUAL_TEST_C4.md` §3a, `MANUAL_TEST_P1.md`/`MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`, `MANUAL_TEST_FX_WINDOWS.md`. **P2-2: 2a `a666dee`, 2c `56ca1ba`, 2b `8ea56b9`, 2d `4735bd4` доставлены; 2e docs — `584ca0c`; review dedup — `0c91e0c`** (follow-up: D4/D6/D10/D11/T7/T8/m10/UI-тесты — `EPIC9_GAPS.md` §5.4z9). **Фикс macOS-раннера** — отдельной строкой; open follow-up'ы: **P4-3c (§7.28: B1-тесты на фиксированных 150 ms, `hasTrackMeterClientForTests()` не проверяет identity, defensive `detachMeters()` — fallback, `metersMatchCurrentTracks()` при `masterMeter==nullptr`, `decideAbHotkey`/`keyPressed` e2e, Session-мутаторы без guard, слабые cue/convert guard-тесты, `close()` + `routingSavePending`, `ab`-блок GUI-отчётом не пишется, `getAbReferenceInfo().measured` не заполняется, Windows-ветка, ручной звук/click-free)**, P4-3b (§7.27: `storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen` + editor-хелперы, слабые cue/convert guard-тесты, `close()` при `routingSavePending`, опц. M2-кейс, transport-guards, manual audio/click-free, Windows-ветка, `stopAbForRender`→Mix), P4-2 (§7.26: `isRegionExportCancelledError` суффикс, UI-wiring тест `MarkerListPanel::exportRegion`, пустой `{error}` в `Main_ExportFailed`, Windows-ветка `installAtomically`, ручная GUI-проверка прогресса/Cancel), P4-1 (§7.25: m2/m4/m6 закрыты в P4-2; Windows-ветка не собиралась), P2-2 dedup (§7.24: D4/D6/D10/D11/T7/T8/m10), P2-2d (§7.24: n1, n3, n4, n5, m10, тесты), P2-2b (§7.23), P2-2c (§7.22), P2-2a (§7.21), P2-1d (§7.20), P2-1b (§7.19), P2-1c (§7.18), P2-1a (§7.17), hotfix (§7.16), retake/collapse (§7.15), concert-prep (§7.14), P3-3/P3-4 UI (§7.13) — отдельной строкой. Кандидаты на доп. очистку (`concert-19-12-2026`, `lissa-day-041226`, `rap-*`) — по решению владельца [git + отчёт] |
| Пакеты 2026-12-15 | R6-рендер: `adb74ea`, `8ea9a25`; экспорт: `b06c660`, `f3ea9fb`; сцены: `be29fa0`, `b22a2af`; FX-панель: `dca0e55`, `3fd93f3` — §6.6, `EPIC9_GAPS.md` §5.4k. **Позже в тот же день:** live-сцены `58f0a49`, `ea6a72a` (merge `e354ccc`); fader trim `e368593`, `bec17cf` (merge `5ef016a`) — `EPIC9_GAPS.md` §5.4l [git] |
| Пакет 2026-12-16 | **C1 пакета (a) «Внешние плагины как встроенные», часть 1/3** — `403a195` (feat), `a0f95d0`, `2ad48e3` (ревью-фиксы), merge `4a82e98`: MixRecipe v2 (`ordinal`/`state`), capture warnings, Session API external state трека/шин/мастера, `MixRecipeApply` фазы 1/2, pre-scan в CLI — §6.6, `EPIC9_GAPS.md` §5.4m [git] |
| C2 пакета (a) (2026-12-16) | **C2 «Внешние плагины как встроенные», часть 2/3 — клип-плагины** — `4cad291` (feat), `189fded`, `5f0e029` (ревью-фиксы), `a70936e` (GCC-фикс тестового helper), `f413652` (UAF-фикс теста), merge `b6ed2b8`: Session API клип-плагинов (`AudioClipBase::pluginList`, лимит 5, адресация `clipId`), `clipPlugins[]` в MixRecipe v2, capture с `optional: true` и warnings, `MixRecipeApply` фазы 1/2 (точная симуляция capacity, `capacitySkip`), сцены/рендеры и pre-scan `main.cpp` — §6.6, `EPIC9_GAPS.md` §5.4n [git] |
| C3 пакета (a) (2026-12-16) | **C3 «Внешние плагины как встроенные», часть 3/3 — объединённое окно FX** — `60bf875` (feat), `0917fb7` (ревью-фиксы), merge `160867c`: `FxWindowModel.h`, `FxPanel` Track/Clip + встроенный редактор VST + встроенный модальный пикер + лимит 5 + busy-lock + persist размера, слот редактора в `Session` (`acquire/release` track/clip, `show*` освобождает embedded, `removeCueMix`/удаления освобождают), `HeadlessPluginWindow` для тестов; `UX_FX_WINDOW.md`, §6.6, `EPIC9_GAPS.md` §5.4o [git] |
| P0 (2026-12-18) | **P0 `PLAN_STUDIO_LEVEL.md` §1** — `ce31589` (feat), `2827807` (ревью-фиксы), merge `c877ab9`: P0-1 fit-or-hide (`fxwin::EditorHostLayout.fit`/`presentEditorHost`, карточка `Editor WxH does not fit`, `editorBoundsFitViewport`), P0-2 `OverlayWindowGeometry.h` — drag/resize FX+Markup, persist `ui.fxWindowX/Y/Width/Height` + `ui.markupWindowX/Y/Width/Height`, `Esc`-отмена; P0-3 persist `ui.scenesFollowRegions` + restore-применение сцены с `persist=false`, busy-дефер, sync preference; ручной чек-лист — [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md), `EPIC9_GAPS.md` §5.4q [git] |
| P0.5 (2026-12-18) | **P0.5 `PLAN_STUDIO_LEVEL.md` §1.5 — локализация UI EN/RU** — `9a3dea4` (feat), `5716431` (тесты), merge `c8c35b7`: `src/ui/UiLanguage.h` (`UiLanguage En/Ru`, `LanguageSetting System/En/Ru`, `ui.language`, lenient parse→System, resolve, atomic `currentLanguage` default En), `src/ui/UiText.{h,cpp}` (`TextKey`, `RRS_UI_TEXT_KEYS` — **713 ключей**, `uiText`/`tr`/`tr(key, placeholders)`/`applyPlaceholders`, EN ASCII = прежние строки), `src/ui/UiTranslationsRu.cpp` (RU UTF-8, единственный allowlist `check_ui_ascii`), миграция всех user-facing строк моделей и панелей; Settings → Язык (`Системный`/`English`/`Русский`) + prompt о перезапуске; `tools/check_ui_ascii.py --i18n`; ошибки `src/studio` остаются EN (P0.5b — после P1-2); ручной чек-лист — [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md), `EPIC9_GAPS.md` §5.4r [git] |
| P1 (2026-12-18) | **P1 `PLAN_STUDIO_LEVEL.md` §2 — данные микса v3, точные сцены, bypass, multi-clip, перенос настроек** — `864029c` (v3), `f2f8a80` (exact scenes), `57b64dc` (bypass), `af4e2f8` (multi-clip/verify/WavExport/headless), `6b915e3` (P1-5 transfer + batch scenes), `d2bb7ea`, `df441ea`, `76cf77b`, `24e326e`, merge `e12d9f2`: MixRecipe v3 (`clipEdits[]`, per-plugin `enabled`, `pluginsExact`, strict parser/minimal writer v1/v2 untouched); `ScopedWriteSuppression` + exact chains (`persist=false` не пишет Edit, rollback, идемпотентность, сироты сцен); bypass per-plugin API + transient monitoring bypass (`trackFx`/`trackInstrument`/`masterFx`/`allFx`; UI FxPanel BYP + MixerPanel B / FX BYP / banner); `remapConcertClipsToCanonical` сохраняет multi-clip, `clipEdits` API+apply, `WavExport` temp+rename, `--verify` multi-clip/return-aware (`relativeSources` информативный), headless скан-recovery; `PluginSettingsTransfer.h`, `setMixScenes`, `applyPluginSettingsToScenes`/`applyChainToScenes`/`applyPluginSettingsToTrack`/`applyChainToTrack`; split/duplicate копируют clip-плагины с новым `clipId`; ручной чек-лист — [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md), `EPIC9_GAPS.md` §5.4s [git] |
| FX-фикс (2026-12-18) | **`0d6f930` (fix), merge `833cf2f`** — слайдеры built-in в окне FX сразу показывают живые значения при открытии (`ParamRow` стартует с `currentValue` через `setRawValue` dontSendNotification+guard), ключ сопоставления `paramID`/`name` (`matchesKey`), `rebuildParameters` → `updateParameterValues`, `pollNeedsRefresh` сверяет `getBuiltinPluginParameters`/`getClipBuiltinPluginParameters` с отображаемыми (5 Гц, видимый built-in FX, drag-строки пропускаются), хук `getDisplayedParametersForTest` под `RRS_STUDIO_TEST_HOOKS`, `FxPanel.cpp` в integration-таргете; тест `fx panel: built-in sliders show the live parameter values on open, refresh, scene switch and undo`; `EPIC9_GAPS.md` §5.4t [git] |
| P3 (2026-12-19) | **P3 `PLAN_STUDIO_LEVEL.md` §4 — шины/посылы/return, мастер + live LUFS/TP, `mix.json` GUI, pure бейджи** — `130fc1c` (P3-1), `423cf1f` (P3-2), `0badcc9` (P3-3 mix.json), `16525ab` (P3-4 pure), `793dca8` (bus-listen lift перед экспортами), `edfc364` (ревью-фиксы), merge `4bc00dc`: `BusModel.h` + `MixerPanel` send-строки (chip/bar/dB/drag/dblclick), return-стрип listen/FX, `RoutingPanel` create/remove undo/listen/return gain/FX; transient bus-listen (return→default out, остальные NONE, не mix mute, по `EditItemID`, снимается save/saveAs/close/New/Open/autosave/экспортами); мастер-цепь (insert/remove/move Up-Down/editor/bypass, лимит 16 через `AudioEngine::getEditLimits`, источник Master в `FxPanel`); `LoudnessMeterPlugin` pass-through на `te::LoudnessMeter` (LUFS-I/S/TP/LRA + GR, lock-free snapshot, открытие без undo, исключён из рецептов/отчёта, bypass в рендере); `MixFileModel.h` + `Mix file` Save/Load `mix.json` (strict v1/v2/v3, скан, подтверждение, `setMixScenes` батчем, safe reparse); `SceneBadgeModel.h` + EN/RU-ключи (без отрисовки); ручной чек-лист — [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md), `EPIC9_GAPS.md` §5.4u [git] |
| Стадия разметки + драг | `7d2bf2a` … `a1e4077` (`9a11826`, `43af003`, `03fb4dd`, `b4fd30a`, `c255fa5`, `7d2bf2a`, `a90782e`, `a1e4077`; `approve` на `7d2bf2a`, драг — `approve` на `a1e4077`) [git] |
| Пакет инструментов C8–C12 | `0f59bf9` (экспорт регионов), `0663c9a` (рецепт микса), `d42eeee` (автоскан), `eadf6fb` (сериализация экспортов, `--list-plugins`), `bd8bb3b`/`bfb5648` (локи рендера), `d79427d`/`a982e20` (встроенные эффекты), `75c4bae` (автоматизация громкости) — §6.1 [git] |
| Стадия R3/R4/R4b (история) | `d91b3b2`, `0a3d9ee`, `0142bac` (R3/R4b), `5a5a04c`/`52dc88a`/`97ecc83`/`d46fa2c`/`cb97db9`/`8ed2175` (S1/P0 Inputs), `7691d63`/`660b3fa`/`915bb86`/`94d5906`/`3c2e925` (R4b) [git] |
| Дерево / пуш | рабочее дерево чисто на `be80300`; docs-коммиты (`1a1a0df`, `be80300`) — локальные в `main`, **не запушены** (push не делался); ветка `feat/concert-prep` смержена `4f71621` [git] |
| Ревью (гейт 3) | **последний записанный вердикт — дельта `approve with comments` на `c5bd920`** (P4-3c: `6de5706` + фиксы `c4384e9`, `9996aad`, `c5bd920`, merge `922a110`; 1-й раунд `changes requested` — M1 selection pin не сбрасывался, M2 `composeRows` терял meta в measuring/cancelling, M3 raw-`this` в async `FileChooser` callback, M4 selection-span без clamp по длине Edit, m1 `Ctrl+T` на Mac, m2 repaint при смене только имени/пути эталона, m3 loader failure без `onStatus`, m4 прямые load-методы без проверки lock/`exportBusy` → `c4384e9` → дельта `changes requested` — B1 UAF meters в `beginConcertRecording`/`removeAudioTrack`/`removeCueMix`/`discardNewInstrumentTrack`, M1 `pinned` без repaint, m1 stale `localLoadError`, m2 hotkey-тест → `9996aad` → дельта `changes requested` — B1 early-failure `buildConcertEdit` + `openConcertSession` `edit.reset()` без detach, M1 тест attach метра до удаления, m1 submix move, m2 master-meter identity → `c5bd920` → дельта `approve with comments`, блокеров/мажоров нет); ранее дельта `approve with comments` на `b3642ec` (P4-3b: `a56a8c5` + `a755850` + `858b600` + `b3642ec`, merge `bf40b03`), **`approve with comments` на `fa5f1be`** (P2-2 review dedup: `26c772c` + `330ea2e`, merge `0c91e0c`; миноры m1–m5 закрыты, блокеров/мажоров нет), дельта `approve with comments` на `e9cd17a` (P2-2d, `4735bd4`), `approve` на `2caa5d0` (concert-prep: `d390741` + фикс `2caa5d0`, merge `4f71621`); ранее дельта `approve with comments` на `0f4b37d` (P3-3/P3-4 UI, merge `76cbf02`; 1-й раунд `changes requested` — B1 wrong-scope Clip/Master paste, M1–M8; follow-up'ы — §7.13 / `EPIC9_GAPS.md` §5.4v), `approve with comments` на `edfc364` (P3 база, §5.4u; §7.12), `approve with comments` на `0d6f930` (§7.11), **`approve` на `24e326e`** (§7.10), `approve with comments` на `5716431`, `2827807`, `0917fb7`, `approve` на `f413652`, `approve with comments` на `2ad48e3`, `approve` на `a1e4077`, `approve with comments` на `46f2549`. **Вердикты по пакетам C8–C12 и 2026-12-15 в доках не записаны — уточнить у владельца/ревьюера** [файл] |
| Гейт 2 (Linux-бокс) | **последний — P0.5b-3 (ASan на `2af7021`, merge `a922bbe`): 12/12 (`531.32 s`, сборка 1 403 s) на 105**; P0.5b-1 `17c2f65` 12/12 (`526.00 s`, сборка 1 394 s); P0.5b-2 `8434a64` 12/12 (`526.64 s`, сборка 1 386 s); ранее — ASan на `c5bd920` (P4-3c, merge `922a110`): 12/12 (`503.35 s`) на 105** (инкрементальная сборка `1276 s`; integration `453.07 s`; targeted ASan `meters:*`, `concert session:*`, `A/B reference:*`, `reference A/B UI panel:*` — 30/5 221; на `9996aad` `501.68 s` — не канон); ранее — ASan на `b3642ec` (P4-3b, merge `bf40b03`): 12/12 (`492.68 s`); **ASan на `fa5f1be` (P4-2, merge `36f2f9a`): 12/12 (`466.22 s`) на 105** (инкрементальная сборка `569 s`; integration `416.24 s`, unit `3.42 s`; промежуточные фиксы `2d63dde`/`99b3a66`/`e0f07df` — `467.33`/`467.86`/`468.45 s`, не канон); ранее — **ASan на `bd0a231` (P4-1, merge `efd5a36`): 12/12 (`457.68 s`) на 105** (на `c6f3813` — ASan 12/12 `454.67 s`); **ASan на `330ea2e` (P2-2 dedup, merge `0c91e0c`): 12/12 (`449.78 s`) на 105**; далее — на `e9184eb` (P2-2d, merge `4735bd4`): Release 12/12 (`387.21 s`) + ASan 12/12 (`448.98 s`) на 105** (ASan-сборка полная 1309 s; Release build 146 s; gate policy 2026-12-22 — ASan+ctest 12/12 обязателен, Release-сборки сейчас не обязательны, см. §8); ранее — на `c355aee` (P2-2b): Release 12/12 (`385.04 s`) + ASan 12/12 (`444.56 s`); `1fdba0d` (P2-2c): `381.80 s`/`438.99 s`; `2b07f75` (P2-2a): `375.97 s`/`434.23 s`; `553e40c` (P2-1d): `370.91 s`/`427.92 s`; `5e77759` (P2-1b): `371.60 s`/`421.95 s`; `85f0e63` (P2-1c): `363.30 s`/`415.24 s`; `b8fd611` (P2-1a): `361.49 s`/`413.34 s`; **на `2caa5d0` (concert-prep, merge `4f71621`): Release 12/12 (`341.26 s`) + ASan 12/12 (`390.72 s`) на 105**; ранее **на `0f4b37d` (P3-3/P3-4 UI, merge `76cbf02`): Release 12/12 (`334.23 s`) + ASan 12/12 (`384.92 s`)**; **P3 база `4bc00dc`**: Release 12/12 (`331.69 s`) + ASan 12/12 (`380.10 s`); на `14d4f7c` был зелёный: Release 12/12 (`331.46 s`), ASan 12/12 (`380.09 s`); **на `d390741`** гейт был запущен (числа не записаны — заменены прогоном на `2caa5d0`); **FX-фикс `833cf2f`**: Release 12/12 (`326.87 s`) + ASan 12/12 (`371.54 s`), P1 (`327.69 s`/`369.75 s`), P0.5, P0, C3 (`307.90 s`/`347.06 s`), C2 (`306.0 s`/`346.1 s`), C1 (`4a82e98`), `a1e4077` и `46f2549`; для пакетов C8–C12 и 2026-12-15 прогон **не записан** — перед приёмкой прогнать [отчёт] |
| CI (необязателен, **рекомендуем**) | политика — local-first (`DEVELOPMENT.md` §1, 2026-12-15): CI **не гейт** мержа/приёмки, но **рекомендуется** один `gh workflow run ci.yml --ref main` (`workflow_dispatch`) на кандидата (~6 мин warm, бесплатно, self-hosted 105 box + Mac; даёт Linux + macOS + упаковку + ASan на чистых окружениях); триггеры только dispatch/`v*`; вопросы CI закрыты — не переоткрывать. **Для P3:** run **`50450653832`** — на момент записи `status: queued`, `conclusion` пуст; джобы: `build + package (ubuntu-24.04)` — `in_progress`, `build + package (macos-latest)` — `queued`, `asan (linux)` — `queued` (**не завершён/не зелёный**, проверить позже) [gh]. **Для FX-фикса:** run **`50373614280`** — на момент записи `status: queued` (ubuntu `in_progress`, macOS/asan `queued`) — перепроверить [gh]. **Для P1:** run **`50354049465`** — **completed / cancelled**: ubuntu/asan success, macOS/publish cancelled (не блок) [gh]. **Для P0.5:** run **`50312197689`** — **completed / cancelled**: ubuntu/asan success, macOS/publish cancelled [gh]. **Для P0:** run **`50287023067`** — `status: queued` (ubuntu `completed/success`, macOS `queued`, asan `in_progress`) — перепроверить [gh]. **Для C3:** run **`49848620280`** — **completed / success** [gh]. Для C2 run `49796371892` — статус в доках не записан |
| CTest | **12** тестов (`grep -c add_test CMakeLists.txt` = 12: 2 бинаря + 10 headless-хелперов) — C3/P0/P0.5/P1/FX-фикс/P3 новых не добавляли [файл] |
| Кейсы | последний замер — **P4-4 (`57a6f4d`, 2026-12-24, доставлено `804fac8`):** автор — unit **271 / 193 303** (Mac 271 / 193 290), `mastering settings:*` **10/10 (454)**, регресс **150/150 (10 131)** (`mastering render*`, `WavExport*`, `region export*`, `stems export*`, `A/B reference*`, `reference A/B UI panel*`, `mix recipe*`, `mix scenes*`, `automation:*`, `markup:*`, `meters:*`, `concert session:*`), Mac fast-set 3/3, `--i18n` OK, `add_test=12`; гейт 2 (ASan на `57a6f4d`, 105, инкрементально): 12/12 `513.82 s` (integration `463.77 s`), сборка 1 377 s; targeted ASan 40/40 (5 513). Ранее — **P4-3c (`c5bd920`, 2026-12-24):** автор — unit **267 / 189 349** (Mac 267 / 189 336), targeted **104 / 8 740** (`meters:*`, `concert session:*`, `A/B reference:*`, `reference A/B UI panel:*`, `master loudness:*`, `master chain:*`, `WavExport*`, `automation:*`, `clipEdits:*`, `markup:*`), B1-тесты **2 / 43** (`meters: track deletion paths…` 1/10, `concert session: build failure…`), `concert session:*` 10/181, Mac fast-set 3/3, `--i18n` OK, `add_test=12`; unit `A/B UI model:*` — 8 `TEST_CASE`, integration `reference A/B UI panel:*` — 3 `TEST_CASE` (grep на `922a110`) [прогон + файл]. Ранее **concert-prep (`2caa5d0`, 2026-12-19):** автор — fast-set **3/3**, unit **219 / 83 231**, integration `concert Open*,concert recording*` **8/172**, `check_ui_ascii.py src --i18n` OK, `add_test` = 12; ревьюер — integration `concert Open*` **4/4 (76)** (на `d390741`: unit 219 / 83 191, `concert Open*` 2/46) [прогон + отчёт]. Ранее **P3-3/P3-4 UI** (`0f4b37d`): автор fast-set 3/3, unit 216 / 82 768, targeted integration 28/28 (1053), `add_test`=12; ревьюер — 216 / 82 768, 8 новых ключей, 6 удалено. Ранее **P3**: fast-set 3/3, unit 214 / 82 434, targeted integration 88/88 (3724); **FX-фикс** 1/1 + 28/28; **P1**: unit 210 / 77 791; **P0.5**: 204 / 77 026; C3: 193 / 27 641. **Канонические числа — гейт 2 (Linux, `ctest` 12/12)** |
| Версия | **0.1.3** (`CMakeLists.txt:23`), имя артефакта `raw-radio-studio-0.1.3-macos` [файл] |
| Спека | `STUDIO_SPEC.md` **1.43.0** (2026-12-25: delivery note Epic 8 phase 5b — loop band in the ruler + record-while-looping guard; merge `cc9cc0c`; `TimelineLoopBand.h`, band paint under markers, create/resize/`Alt`-move/toggle + right-click menu, labels `y+9`, `record()` guard `Engine_RecordWhileLooping` EN/RU; manual `[5]` pending; changelog `[1.43.0]`); ранее 1.42.0 (2026-12-25: delivery note Epic 8 phase 5a — loop-range/playback core + record-pass safety; merge `116a4dd`; `LoopRangeMath.h`, `Session` loop API, guards, open reset, Defects 1/2; delta review `approve`; loop-record deferred; manual `[5]` pending; changelog `[1.42.0]`); ранее 1.41.0 (delivery note Epic 8 phase 4 — follow gate, seconds-grid snap (`TimeGridSnap.h`), ruler zoom controls (`TimelineRulerControls.h`); merge `e82514c`; E8-4.1/4.2a/4.2b/4.3 delivered, manual `[4]` pending; changelog `[1.41.0]`); ранее 1.40.0 (delivery note Epic 8 phase 3a/3b — runtime diagnostics, 28 px status strip, active-channel meters; merges `678374a`/`6a80bec`; manual `[3]` pending; changelog `[1.40.0]`); ранее 1.39.0: R7 mentor v1 out-of-app (FR-MM-16 partial — R7-1/R7-2/R7-3 delivered `338ca03`); ранее 1.38.0 (P5-1 on-site факты/PLUGIN_SET, P5-2 локальный репо `raw-radio-studio-stereo`, R no-op reclaim, новая установка dmg, Epic 8 статус-синк E8-0.1); ранее 1.37.0: **P0.5b engine error localisation доставлено** — `bcf2837`/`5c937d1`/`a922bbe`; архитектура (b): движок EN, перевод на границе UI через `EngineStatusText`/395 `Engine_*`; RU-словарь аргументов, `where: reason`; unit 282 / 272 100; ASan 12/12 `531.32 s`; ручная приёмка pending; ранее 1.36.0: **P5-3.1 mono-check measurement доставлено** `3f0acce`; ранее 1.35.0: **P5-0 docs** — ADR 0006 Accepted, `MONO_CHECK.md`, `MANUAL_TEST_P5.md`, delivery note P5-0 docs; ранее 1.34.0: **P2-1e verification доставлено merge `fdf16e6`** (`feat/p2-1e-verification` от `main` `762f4da`: `e9672f3` + фикс `2c9a180`; только `tests/test_integration.cpp`, +655; ревью `approve with comments`; ASan-гейт на `2c9a180` 12/12 `521.51 s`; 5 новых тестов, `automation:*` 42/42 (2 273), unit 271 / 193 303; **P2-1 1a–1e полностью в коде**); **FR-MM-15 partial** — `PLUGIN_SET.md` §4 кандидаты по докам/пакетам (on-site pending, P5-1); **LV2 включён по умолчанию** (opt-out `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`); ранее 1.33.0: **P4-4 per-session mastering settings и диалог доставлено merge `804fac8`** — `feat/p4-4-mastering` от `main` `b707f37` (UX-спека `docs/UX_MASTERING_SETTINGS.md`): `40a3902` + фиксы ревью `075f7c4`, `57a6f4d`; ревью `changes requested` → `changes requested` → `approve with comments` на `57a6f4d`; ASan на `57a6f4d` 12/12 `513.82 s` (105; сборка 1 377 s); FR-MM-10/FR-MST-2/5/7: `MasteringTargets.h`, per-session `rrsMasteringTargets`, precedence CLI > session > defaults, `--true-peak` включает LUFS-нормализацию, `MasteringSettingsDialog` + тулбар/меню, 28 ключей EN/RU; **R6-9 resolved (dither off at 24-bit)**; `docs/PLUGIN_SET.md` (кандидаты TBD); **P4 (P4-1..P4-4) полностью доставлен в коде, ручная приёмка P4 pending**); ранее — 1.32.0: **P4-3c reference A/B panel UI доставлено merge `922a110`** (`feat/p4-3c-ab-ui` от `main` `cd0da4f` (UX-спека `docs/UX_AB_REFERENCE.md`): `6de5706` + фиксы ревью `c4384e9`, `9996aad`, `c5bd920`; ревью `changes requested` ×3 → `approve with comments` на `c5bd920`; гейт ASan на `c5bd920` 12/12 `503.35 s` (105; сборка 1276 s); FR-AB-1…5 UI: `ReferenceAbPanel` 56 px, `AbReferenceUiModel.h`, `MIX↔REF` + `T`, `Measure`/`Cancel`, deltas/meta, 38 ключей `Ab_*`; Session LevelMeasurer UAF фикс; unit 267 / 189 349, targeted 104 / 8 740, B1 2 / 43; **P4-3 полностью доставлен в части кода, ручная приёмка `[4-3c]` pending**); ранее — 1.31.0: **P4-3b reference A/B core доставлено merge `bf40b03`** (`feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5` + фиксы ревью `a755850`, `858b600`, `b3642ec`; ревью `changes requested` ×3 → `approve with comments` на `b3642ec`; гейт ASan на `b3642ec` 12/12 `492.68 s` (105; сборка 1140 s); FR-AB-1…5 core: `AbReferencePlugin`/`AbCrossfade.h`, read-only streaming sync, attenuation-only match, post-master transform, background measurement с offline isolation/restore, Edit lock `rejectAbMeasurementMutation` (207 мест), `Session` API, `"ab"` в отчёте по явному snapshot; unit 258 / 185 834, `A/B reference:*` 16/4 753; **UI P4-3c pending**); база — P4-3a модель `d94d6c8`; ранее — 1.30.0: **P4-2 render hardening доставлено merge `36f2f9a`** (`feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` + `2d63dde` + `99b3a66` + `e0f07df` + `fa5f1be`; ревью `approve with comments` → `changes requested` ×3 → `approve with comments`; гейт ASan на `fa5f1be` 12/12 `466.22 s`; FR-MST-3/4/5/7: CLI validation `ExportCli.h` (exit 2), `--tracks` для session/regions (`ExportSelection.h`), отчёт `selection`, progress/Cancel (`WavRenderStage.h`, `RegionExportOutcomeUi.h`, ключи `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`), `UnicodeNfc.h` + ±1 мс; unit 252 / 183 573, `region export*, WavExport*` 13/13 (322)); ранее — 1.29.0: **P4-1 master meter LUFS-M and background render report доставлено merge `efd5a36`** (`feat/p4-1-meter-report` от `0c91e0c`: `db548c0` + `c6f3813` + `bd0a231`; ревью 1-й раунд `approve with comments` → дельта `approve with comments` → тест-миноры; гейт ASan на `bd0a231` 12/12 `457.68 s`; FR-MST-1/6/7: LUFS-M 5-я строка master-метра, `Master_MeterMomentary`, `formatMomentaryLufs`, блок 45 px; `masterChain[].version`; фоновый замер/отчёт, `Handle::getStage()/getReportProgress()/cancelAndWait()`, `ok`/`measured:null`/`measureError`, `installPairAtomically`; unit 246 / 183 268, `mastering render*` 7/7 (168)); ранее: P2-2 review dedup `0c91e0c` (refactor, `AutomationCurveMatch.h`; спека не менялась); ранее 1.28.0: P2-2d plugin parameter UI — **delivered** merge `4735bd4` (`feat/p2-2d-plugin-ui` от `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`); ранее 1.27.0: **P2-2b plugin parameter write-on-move доставлено merge `8ea56b9`** (ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee`; ревью `approve with comments` на `c355aee`; гейт 2 на `c355aee` 12/12 `385.04 s`/`444.56 s`; FR-AUT-8 phase 2 write-on-move: Session API begin/update/endPluginAutomationWrite, `isPluginParameterAutomationRecording`, `getPluginParameterAutomationValue`; пасс = одна undo `Automation pass`, один save; трек-плагин делит `Track::automationMode`; master write запрещён; touch/write punch-out, latch до stop, play-start punch-in; refusals master/clip/instrument/protected/inactive/missing/no param, второй target, volume/pan↔plugin, mutation API при пассе; linked-pair member plugin write разрешён; unit 244 / 184 132, `automation:*` 33/33 (1 741), `mix recipe v5:*` 5/5 (368)); ранее: P2-2c recipe v5 (`pluginAutomation[]`) доставлено merge `56ca1ba`** (`feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс `1fdba0d`; ревью `approve with comments` на `985aac9` → дельта `approve with comments` на `1fdba0d`; гейт 2 на `1fdba0d` 12/12 `381.80 s`/`438.99 s`; FR-AUT-7/8 phase 2 recipe v5: `pluginAutomation[]` scope track/bus/master, builtin/external identity, 10 000 точек/1000 entries, minimal writer, capture, apply keep-set/deferred planned-external check, scenes v5, `--apply-mix`/`MixFileModel` v1..v5; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `automation:*` 29/29 (1 451)); ранее: P2-2a plugin parameter automation core доставлено merge `a666dee`** (`0ee88b9` + test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` 12/12 `375.97 s`/`434.23 s`; FR-AUT-8 phase 2 core, scope v1); ранее: P2-1d lane UI доставлено merge `f52f156` (`ef80e71` + фикс `553e40c` от `689e42c`; ревью `approve with comments` на `553e40c`; гейт 2 на `553e40c` 12/12 `370.91 s`/`427.92 s`): FR-AUT-6 delivered, лейн/point API/бейджи/39 ключей `Auto_*` — §3.11/§3.12**; ранее: **P2-1b modes/write-on-move доставлено merge `1fdc21e` (`110f773` + фикс `5e77759` от `03f9712`; ревью `approve with comments` на `5e77759`; гейт 2 на `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`): FR-AUT-3/4/5 delivered — режимы/write-on-move/offset-жесты/WR-бейдж/4 ключа — §3.11/§3.12**; ранее: **P2-1c recipe v4 доставлено merge `08f37c4` (`85f0e63` от `f7e73a7`; ревью `approve with comments`, гейт 2 на `85f0e63` 12/12 `363.30 s`/`415.24 s`): `MixRecipe` v4, дубли запрещены, capture пары, cheap P2-1a fixes — §3.9/§3.12**; ранее: P2-1a automation core доставлено merge `f95bbd2` — FR-AUT-1/2/5/7 partial, FR-AUT-2 correction, FR-AUT-3 per-track; ранее 2026-12-20: FR-CAP-30 prealloc delta/tail reclaim + FR-CAP-31 concert channel lock — delivered merge `5bec73a`; ранее 2026-12-19: **FR-CAP-28** Open, **FR-MX-9** фейдеры 0.1 дБ, **FR-MET-1** моно-VU — **delivered** merge `4f71621` (`d390741` + `2caa5d0`, гейт 2 на `2caa5d0` 12/12), **FR-MM-17** стерео-спред/ширина + свои плагины, **D34**, уточнения NG9/FR-MM-2/FR-MM-15; P3-3/P3-4 UI delivered `76cbf02`; ранее 1.17.0 — delivery note P3 база; **2026-12-21 — P2-1a automation core доставлено merge `f95bbd2` (`8e5cad0` + фикс `b8fd611`; ревью `approve with comments` на `b8fd611`; гейт 2 на `b8fd611` 12/12 `361.49 s` / `413.34 s`): FR-AUT-1/2/5/7 partial, FR-AUT-2 correction (`getCurve()`), FR-AUT-3 per-track, FR-LIM-5 note; версия 1.21.0**) [файл] |
| Сведение концерта | `~/concerts/concert-2026-12-12` — 11 каналов 48k/24, 3:30:49; **30 регионов** в 4 группах: NIDAVELLIR 01–03, Aftershock 04–08 (ранее «Группа 1/Aftershock»; Doob-микс = round10, принят владельцем, 04–08 прошли round dynamics + **owner balance**), **ВОЛЕРУМ 09–18**, **BLOOD DEALERS 19–30**; метки регионов `121226 Doob <Band> - <Title>`; **38 маркеров** = 30 регионов + 8 точек; **live studio (итог 2026-12-19):** `studio/session.tracktionedit` — **объединённый Edit** (30 сцен v3 exact merged Doob+ВОЛЕРУМ/BLOOD, NB sends disabled, `--verify ok`), sha256 **`4773caac…`** (текущий на диске; ранее `6a024dc9…`), `studio/notes.json` sha **`82246dc4…`** (ранее `0e11f6a1…`); `mix/regions/` = 30 audit JSON v3; `studio/` **215M**, `audiofiles/` **19G** (reclaim: prealloc-хвоста нет — `st_blocks=1.82G/файл`, sha 11/11 OK, `mix-work/reclaim/REPORT.md`), `record.json`/`journal.jsonl` (17M)/`report/` на месте; `mix-work/` — рецепты/знания/логи (`final.json` = `final-merged.json`, `final-merged.sha256`, бэкапы `p1-*`, `pre-dynamics-merged.json`, `pre-balance-merged.json`); **очистка:** старые `studio.bak-*` и temp-артефакты удалены вместе с `studio/Renders/` (освобождено ~65.5 GiB → **164 GiB free**); `~/concerts/_acceptance` почищен 687M→**80K** (оставлены `BASELINE_XR18.md`, `baseline-xr18-2026-12-06/`, `ROUTING_XR18.md`); шаблоны `templates/` — см. `mix-work/`/историю; raw 14/14 OK [файл + отчёт] |
| Финальный релиз (2026-12-18; удалён из студии 2026-12-19) | **Релиз откопирован владельцем и удалён из `~/concerts/concert-2026-12-12/studio/Renders/` (2026-12-19)** — в студии файлов релиза больше нет; ранее `studio/Renders/release/`: 30 WAV 24/48 stereo + 30 `.report.json` + `mp3/` (30×MP3 320 CBR 48k stereo ID3v2.3) + `checksums.txt` (60 строк, verify 60/60 OK, sha256 `32d5e545…`); LUFS −13.50 у всех, flat 0, master chain `Compressor + AUPeakLimiter(Apple)`; **Aftershock 04–08 итог (round dynamics + owner balance, 2026-12-19):** comp outputs owner: mic +1.5…+2.07, git +2.2…+3.22, bass +2.44/+2.14/0/0; looser thr/ratio/attack; master comp thr .38 ratio .60 out 0; LRA **2.9 / 2.2 / 2.7 / 7.2 / 3.6**, LUFS **−13.5**, TP **−2.1…−4.1**; песня 17 (`ВОЛЕРУМ - песня 9`) обрезана 446792..902093 кадров (10 мс equal-power) 364.61 → **355.124 s**; ID3-теги всех 30: title/artist/album=`121226 Doob`, genre=`Rock`, date=`2026-12-12`, track 1..30; **владелец принял звук и откопировал релиз** — подробности §6.6, `EPIC9_GAPS.md` §5.4p/§5.4t/§5.4u [файл + отчёт] |
| Recording-session reopen fix (delivered) | **Merge `7577cca`** (`fix/recording-session-reopen` от `main` `3409c12`: `0a4f7cc` + `259d1fa` + `e348ba7`; 8 файлов, +2541/−146; `InputTrackModel.{h,cpp}`, `Session.{h,cpp}`, `src/main.cpp`, `tests/test_integration.cpp`, `tests/test_studio.cpp`, `tests/check_rebuild.py`). Баг 0.1.4: (1) `concert-19-12-2026` — «звук только на tom2»: `remapConcertClipsToCanonical` обрезал клипы через `setEnd(..., preserveSync=false)` → Tracktion сдвигал `offset` на `oldLen−newLen` (9 каналов: 572 487 504 → 294 478 672 ⇒ ≈5791.85 с; tom2 203.669; mic 1.301; bass 2.261; git 0), клип читал хвост/EOF; дефект с R2-A3d `66ea413`, не регрессия 0.1.4. (2) `concert-19-12-2026-full` — `mic_1`/`Track 10`, потеряны `dro`/`efir_mic`, клипы задвоены со сдвигом 1: позиционный маппинг `channels[i]→audioTracks[i]` при 8 playback + 2 stale input из 2-входовой `inputTrackModel`; `createOrOpenEdit` сеял `studioDefault(2)`, модель из манифеста игнорировалась при непустой, legacy 13 треков (`rrsInputTrack`/`rrsInputFirstChannel`) не конвертировались, `restoreLinkGroups` по имени/позиции, `contains` путал `mic` с `efir_mic`. **Фикс:** владелец клипа по `rrsStudioChannel` + exact/имя/стем/роль (NFC/NFD, `efir_mic` > `mic`), misplaced удаляются; `reconcileConcertTracks` (legacy rails → playback, удаление только stale input, вставка playback, бэкап `session.tracktionedit.bak-<UTC>`, fail-closed); модель `adoptConcertInputModel`/`repairLegacyConcertInputs`/`replaceConcertInputModelPreservingUsers` (`Track N` сохраняется); `restoreLinkGroups` по identity/роли; `writeStudioNotes` `leadRole`; `persist=false` без мутаций; `rebuildFromRecordingJson` (бэкапы/откат); CLI `--rebuild-from-record <concert-root>`; GUI Rebuild. Ревью: раунд 1 `changes requested` → `259d1fa` → дельта changes → `e348ba7` → дельта #2 `approve` (5 миноров); ASan на `e348ba7` (105): `ctest` 12/12, 612.22 s, integration 492, targeted 15 passed; Mac fast-set 3/3, unit 316. **Требуется новая сборка с фиксом (`7577cca`+) + переустановка.** §7.43 |
| Артефакт установки | **`d27e1e4` (тег `v0.1.9-alpha`, CMake VERSION 0.1.9: 0.1.9 polish — punch close/coverage safety N1–N6, reopen B1–B4, automation nits C1–C8, loop m1/m2/Alt-hover, MP3/CI LAME guard; merge `d12f43c` = `1c43257`+`f83da62`+`4d89396`+`6826b2f`, ревью `approve with comments` → дельта `approve`, ASan 12/12 на `6826b2f`), devops 2026-12-30:** сборка чистого снимка `d27e1e4` (`git archive` → `$TMPDIR/opencode/rrs-019-clean`, симлинки `third_party/*`), `scripts/local-macos-build.sh --jobs 4 --test` — exit 0, fast-set **3/3** (12 s: unit 5.51 s + concert_check_helpers 0.49 s + ui_ascii 5.15 s; configure 40 s + build 6279 s (342 шага) + tests 12 s, всего ~1:45:31 на throttled Mac; ccache 2325/6182 hits **37.61 %** (direct 709 / preprocessed 1616), misses 3857, cacheable 98.74 %, errors 29, cache 1.8/5.0 GB 36.80 %); версия `raw-radio-studio 0.1.9  (JUCE 9.0.3, Tracktion Engine 3.5.0)`, Info.plist 0.1.9/0.1.9; бинарь sha256 **`2e384078273aab249818746df9ce31b4fd54ca189d5653c660b317c890c8fb48`**, **33 559 936 B**, mtime 2026-12-30 02:09:50 MSK (сборка; в dmg/установленный — 02:11:54 MSK, тот же sha); LAME `Contents/Frameworks/libmp3lame.0.dylib` 256 352 B sha256 `837d68b57b9b59751d3da35ff3b951f1e8328d7e337eafc08d8805c4d8307787`, `otool -L` → `@rpath/libmp3lame.0.dylib`, `nm -gU` без `mpg123_*` (0); **dmg** `dist/raw-radio-studio-0.1.9-macos-arm64.dmg` — **15 646 771 B**, mtime **2026-12-30 02:12:01 MSK**, sha256 **`5fae52d4c812984a2c08fed810df0ebfb665c2088c8998b5e0b1ac758622cd94`**, `hdiutil verify` VALID, guard `scripts/check-lame-bundle.sh` OK (локально и в `make-dmg.sh`); в dmg: бинарь sha == сборке, `Contents/Frameworks/libmp3lame.0.dylib`, `otool -L` → `@rpath/libmp3lame.0.dylib`, `LICENSES/` (LAME-LGPL-2.0/LGPL-2.1/LAME-LICENSE-NOTE), `REBUILD_WITH_LAME.md`, `LICENSE`, `NOTICE`, `INSTALL.txt`, `Applications`; том отмонтирован; атомарная замена (staging `ditto` + `mv`), quarantine снят (`xattr -lr` пуст), sha установленного == `2e384078…`, `--version` 0.1.9, Info.plist 0.1.9/0.1.9, `otool -L` установленного → `@rpath/libmp3lame.0.dylib`; GUI не запускался, GUI-процессов не было (`pgrep -x raw-radio-studio` пуст); **санити-чек строк (установленный бинарь):** `Curve shape` (1), `Drag to bend the segment. Double-click - linear.` (1), `LAME` (6), `0.1.9` (1); `0.1.8` в бинаре отсутствует (0); `Auto_ShapeHandleTip` — compile-time enum-ключ (строкой в бинаре нет ни в 0.1.8, ни в 0.1.9); **AppImage/deb 0.1.9 (105):** sync `d27e1e4` → `~/projects/raw-radio/src`, Release `build/` (exit 0, ~5 мин), `make-appimage.sh` + `make-deb.sh` с guard (`OK: LAME licensing/packaging invariants hold` ×2) → `~/projects/raw-radio/artifacts/raw-radio-studio-0.1.9-x86_64.AppImage` **17 422 840 B**, mtime 2026-12-30 02:12:40 MSK, sha256 **`402ea15b4d8889f5b928d7b42495cbffb95d8ca364ff7ab828c1f66605f011e9`** (`--version` 0.1.9; внутри `usr/bin/raw-radio-studio` 39 672 504 B sha `c9a31e7f…`, `usr/lib/libmp3lame.so.0` 333 688 B sha `7d992169…`, NEEDED `libmp3lame.so.0`, RUNPATH `$ORIGIN/../lib`, `nm` без `mpg123_*`, `usr/share/doc/raw-radio-studio/` с `LICENSES/` (LAME-тексты) + `REBUILD_WITH_LAME.md` + `NOTICE` + `LICENSE` + `INSTALL.txt`) и `.deb` `raw-radio-studio-0.1.9-amd64.deb` **14 042 278 B**, mtime 2026-12-30 02:12:49 MSK, sha256 **`25f39d425d8743858ed91d5ef0bbcfd3d89f969c93f4b79eae8c3ae8b03f0743`** (`usr/lib/raw-radio-studio/libmp3lame.so.0` 344 632 B sha `3c1120ad…`, `LICENSES/LAME-*` + `REBUILD_WITH_LAME.md` + `NOTICE`), оба оставлены на 105 в `~/projects/raw-radio/artifacts/`. **installed — awaiting owner acceptance**. Ранее **`b3591b5` (тег `v0.1.8-alpha`, CMake VERSION 0.1.8: automation lane Bézier handles — in/out усы у выбранной точки, merge `3b8f2a5` = `53bac24`, ревью `approve with comments`, ASan 12/12 на `53bac24`), devops 2026-12-28:** сборка чистого снимка `b3591b5` (`git archive` → `$TMPDIR/opencode/rrs-018-clean`, симлинки `third_party/*`), `scripts/local-macos-build.sh --jobs 4 --test` — exit 0, fast-set **3/3** (15 s: unit 6.98 s + concert_check_helpers 1.17 s + ui_ascii 7.13 s; configure 7 s + build 3668 s, всего 3690 s ≈ 61:30 на throttled Mac; первая фоновая попытка прервана таймаутом 600 s — инкремент продолжен; ccache 2089/5627 hits **37.12 %** (direct 709 / preprocessed 1380), misses 3538, cacheable 98.63 %, errors 29, cache 1.7/5.0 GB 34.92 %); версия `raw-radio-studio 0.1.8  (JUCE 9.0.3, Tracktion Engine 3.5.0)`, Info.plist 0.1.8/0.1.8; бинарь sha256 **`11eca61ec4546b3fb9cb16c5343c393eb4d8a5869c5e922d7a16c1a172fd5b8a`**, **33 559 104 B**, mtime 2026-12-28 15:22 MSK; LAME `Contents/Frameworks/libmp3lame.0.dylib` (256 352 B sha `837d68b5…`), `otool -L` → `@rpath/libmp3lame.0.dylib`; **dmg** `dist/raw-radio-studio-0.1.8-macos-arm64.dmg` — **15 642 590 B**, mtime **2026-12-28 15:25:12 MSK**, sha256 **`68d9ba10000d900cf816f481ef6f08dc34725ff68783cd2444db27aacf621485`**, `hdiutil verify` VALID, guard `check-lame-bundle.sh` OK; в dmg: бинарь sha == сборке, `Contents/Frameworks/libmp3lame.0.dylib`, `otool -L` → `@rpath/libmp3lame.0.dylib`, `LICENSES/` (LAME-LGPL-2.0/LGPL-2.1/LAME-LICENSE-NOTE), `REBUILD_WITH_LAME.md`, `INSTALL.txt`, `Applications`; том отмонтирован; атомарная замена (staging `ditto` + `mv`), quarantine снят (`xattr -lr` пуст), sha установленного == `11eca61e…`, `--version` 0.1.8, Info.plist 0.1.8, `otool -L` установленного → `@rpath/libmp3lame.0.dylib`; GUI не запускался, GUI-процессов не было (`pgrep -x raw-radio-studio` пуст); **санити-чек строк (установленный бинарь):** `Drag to bend the segment. Double-click - linear.` (1), RU `Потяните, чтобы изогнуть сегмент. Двойной клик - линейно.` (1), `Curve shape` (1), `shapeHandle` (3), `0.1.8` (1); `0.1.7` в бинаре отсутствует; **AppImage/deb 0.1.8 (105):** sync `b3591b5` → `~/projects/raw-radio/src`, Release `build/` (exit 0), `make-appimage.sh` + `make-deb.sh` с guard (`OK: LAME licensing/packaging invariants hold` ×2) → `~/projects/raw-radio/artifacts/raw-radio-studio-0.1.8-x86_64.AppImage` **17 426 936 B**, mtime 2026-12-28 14:18:43 MSK, sha256 **`d261477192915b4a5c3e3c741cdcde2d598ad34d216424d9f72d9e10a452e806`** (`--version` 0.1.8; внутри `usr/lib/libmp3lame.so.0` 333 688 B sha `7d992169…`, `usr/bin/raw-radio-studio` 39 667 816 B sha `787df267…`, NEEDED `libmp3lame.so.0`, RUNPATH `$ORIGIN/../lib`, `nm` без `mpg123_*`, `usr/share/doc/raw-radio-studio/` с `LICENSES/` (LAME-тексты) + `REBUILD_WITH_LAME.md`) и `.deb` `raw-radio-studio-0.1.8-amd64.deb` **14 014 464 B**, mtime 2026-12-28 14:18:51 MSK, sha256 **`4865a6d4f724c7431aa71f3942ba9d92a24768cec9a50a3fc132ae1c98261097`** (`usr/lib/raw-radio-studio/libmp3lame.so.0` 344 632 B, `LICENSES/` + `REBUILD_WITH_LAME.md` + `NOTICE`), оба оставлены на 105 в `~/projects/raw-radio/artifacts/`. **installed — awaiting owner acceptance**. Ранее **`bdafaf5` (тег `v0.1.7-alpha`, CMake VERSION 0.1.7: MP3-экспорт в студии `fe4632f` = `25f56aa`+`f13d01a`+`ac9902d`+`ef4bff4`, ревью approve, ASan 12/12 на `ef4bff4`), devops 2026-12-27:** сборка чистого снимка `bdafaf5` (`git archive` → `$TMPDIR/opencode/rrs-017-clean`, симлинки `third_party/*`; основное дерево на старте чисто на `main` `bdafaf5`, снимок — для изоляции от параллельных сессий), `scripts/local-macos-build.sh --jobs 4 --test` — exit 0, fast-set **3/3** (10.55 s: unit 5.01 s + concert_check_helpers 0.34 s + ui_ascii 5.19 s; configure 19 s + build 2417 s (342 шага) + tests 11 s, всего ~40:47 на throttled Mac; ccache 1803/4983 hits **36.18 %** (direct 690 / preprocessed 1113), misses 3180, cacheable 98.48 %, cache 1.7/5.0 GB 33.10%); версия `raw-radio-studio 0.1.7  (JUCE 9.0.3, Tracktion Engine 3.5.0)`, Info.plist 0.1.7/0.1.7; бинарь sha256 **`cc27772a51d0182756ab2c5a18da0deae1817fb65778c298b0dfd420ea5b2be3`**, **33 559 104 B**, mtime 2026-12-27 21:06:20 MSK (сборка; установленный/в dmg — 21:08:08 MSK, тот же sha); LAME `Contents/Frameworks/libmp3lame.0.dylib` 256 352 B sha256 `837d68b57b9b59751d3da35ff3b951f1e8328d7e337eafc08d8805c4d8307787`, `otool -L` бинаря → `@rpath/libmp3lame.0.dylib`, `nm -gU` по dylib без `mpg123_*` (0); **dmg** `dist/raw-radio-studio-0.1.7-macos-arm64.dmg` — **15 641 339 B**, mtime 2026-12-27 21:08:14 MSK, sha256 **`d56a348a817b3b02e1db8373667e07c6e88dbd4fe96ccaeec70ce7c0cdf15b25`**, `hdiutil verify` VALID; guard `scripts/check-lame-bundle.sh` внутри `make-dmg.sh` → `OK: LAME licensing/packaging invariants hold`; в томе: `LICENSE`, `NOTICE`, `LICENSES/` (вкл. `LAME-LGPL-2.0.txt`, `LGPL-2.1.txt`, `LAME-LICENSE-NOTE.txt`), `REBUILD_WITH_LAME.md`, `INSTALL.txt`, `Applications`; бинарь в dmg sha == сборке, `--version` 0.1.7; том отмонтирован; атомарная замена (staging `ditto` + `mv`), quarantine снят (`xattr -lr` пуст), sha установленного == `cc27772a…`, `--version` 0.1.7, `otool -L` установленного → `@rpath/libmp3lame.0.dylib` (dylib рядом в `Contents/Frameworks`); GUI не запускался, GUI-процессов не было (`pgrep` пуст); **smoke MP3 на установленном бинаре (headless, копия `rap-061226-nik-7` в `$TMPDIR/opencode/rrs-017-smoke/rap-mp3`, `~/concerts` только чтение):** `--open-project … --mp3-tags '{"title":"RAW Smoke 0.1.7","artist":"RAW Radio","album":"Smoke 0.1.7","year":"2026","genre":"Test","comment":"smoke 0.1.7 installed binary"}' --export-session …/out/mix.wav` → `exported: session … 231.408s` + `exported: mp3 …/mix.mp3`, `mix.mp3` **9 257 445 B** sha256 `923034542efd644bacd3ed2606180fdb1c49706225c1672931ed2de4235e40f1`, `mix.wav` 66 645 608 B, `mix.report.json` 1 299 B (`mp3`: bitrateKbps 320, cbr true, 48000 Hz, channels 2, tagVersion `ID3v2.3`, sizeBytes 9 257 445, durationSeconds 231.432 = WAV +0.024 s (1 кадр), measured `valid:true` LUFS −14.126 / TP −0.9958 dBTP, `truePeakOverCeilingDb` 0.0042 + TP-warning; WAV measured −14.13 LUFS / −1.000 dBTP; `studioVersion` 0.1.7); `ffprobe`: mp3 48 000 Hz stereo 320 000 b/s 231.432 s; `ffmpeg ebur128`: I −14.1 LUFS LRA 5.8 TP −1.0 dBFS; mutagen 1.48.1: `(2, 3, 0)`, raw кадры `TIT2, TPE1, TALB, TRCK 1/1, TYER 2026, TCON, COMM`, аудио после ID3 (155 B) начинается с `FF FB`, Xing/Info нет; **AppImage 0.1.7 (105):** sync `bdafaf5` → `~/projects/raw-radio/src`, Release `build/`, `make-appimage.sh` + `make-deb.sh` с guard → `~/projects/raw-radio/artifacts/raw-radio-studio-0.1.7-x86_64.AppImage` **17 418 744 B**, mtime 2026-12-27 20:32:39 MSK, sha256 **`dc71aee7ef2ec2ce1567a21cdd334a7c952e1733b00f5f30482ecc77fc83f639`** (внутри `usr/lib/libmp3lame.so.0` 333 688 B sha `7d992169…`, `usr/bin/raw-radio-studio` 39 667 816 B sha `0f43e4d0…`, `usr/share/doc/raw-radio-studio/LICENSES/` с LAME-текстами + `REBUILD_WITH_LAME.md`, `readelf` NEEDED `libmp3lame.so.0` RUNPATH `$ORIGIN/../lib`, `nm` без `mpg123_*`, `--version` 0.1.7) и `.deb` `raw-radio-studio-0.1.7-amd64.deb` 14 023 146 B sha256 `52660c9a8587e18f181d0f96157a1551ca24cdcffec44ee390ea3d0503a9eceb` (оба оставлены на 105 в `~/projects/raw-radio/artifacts/`). **installed — awaiting owner acceptance**. Ранее **`a9415cd` (тег `v0.1.6-alpha`, CMake VERSION 0.1.6: automation lane UX fix + linked-pair fader/pan/wheel trim `8b836d4` = `53f274e`+`0dce37b`+`44ef266`, ревью approve, ASan 12/12 на `44ef266`), devops 2026-12-27:** сборка чистого снимка `a9415cd` (`git archive` — основное рабочее дерево в это время занято параллельной сессией `feat/mp3-export`, см. примечание ниже; снимок в `$TMPDIR/opencode/rrs-016-clean`, симлинки `third_party/*`), `scripts/local-macos-build.sh --jobs 4 --test` — exit 0, fast-set **3/3** (unit + concert_check_helpers + ui_ascii; 13.29 s; configure 123 s + build 5959 s, всего 6099 s ≈ 1:41:39 на throttled Mac; смена версии в CMakeLists → полная пересборка 308 шагов; ccache 1703/4604 hits **36.99 %** (direct 690 / preprocessed 1013), misses 2901, cacheable 98.36 %, errors 28, cache 1.6/5.0 GB 31.65 %); версия `raw-radio-studio 0.1.6  (JUCE 9.0.3, Tracktion Engine 3.5.0)`, Info.plist 0.1.6/0.1.6; бинарь sha256 **`83e48d449a2448aa3651b459d879f08d2a58b578392b6abf64c71b438cf3c1df`**, **33 406 096 B**, mtime 2026-12-27 18:40:21 MSK (сборка; внутри dmg и установленный — 18:41:42 MSK, тот же sha); **dmg** `dist/raw-radio-studio-0.1.6-macos-arm64.dmg` — **15 423 291 B**, mtime 2026-12-27 18:41:47 MSK, sha256 **`5a59c3271e1037e1133968ab5e88ec0bf144b1285f0be1b4c682d3d6bfe1f35a`**, `hdiutil verify` VALID; атомарная замена (staging+mv), quarantine снят (`xattr -lr` пуст), `--version` 0.1.6, sha установленного == `83e48d44…`, том отмонтирован; GUI-инстанс не запускался (`pgrep` пуст). Замечание: первая попытка сборки в основном рабочем дереве (16:10–16:58) упала на линковке `raw_radio_studio_integration_tests` (undefined `rrs::regionexport::exportPlanned` / `rrs::WavExport::start`): параллельная сессия переключила ветку на `feat/mp3-export` и в 16:46–16:52 начала незакоммиченные правки (MP3/LAME-экспорт, 25 modified + 16 untracked) — сборка из чистого снимка `a9415cd` этих правок не содержит. **installed — awaiting owner acceptance**; **санити-чек строк:** `Curve shape`, `Track belongs to a linked pair; use the pair automation API.`, `This linked pair has no {label} automation to trim.`, `Offset`/`pair`/`volume`/`automation` (имя транзакции `automationTransactionName("Pair", parameter, "Offset")` → `Offset pair volume|pan automation` собирается конкатенацией), `0.1.6`; строка `0.1.5` в бинаре отсутствует. Ранее **`c0e30bd` (тег `v0.1.5-alpha`, CMake VERSION 0.1.5: recording-session reopen fix `7577cca` = `0a4f7cc`+`259d1fa`+`e348ba7`, ревью approve, ASan 12/12 на `e348ba7`), devops 2026-12-26:** `scripts/local-macos-build.sh --jobs 4 --test` — exit 0, fast-set **3/3** (unit + concert_check_helpers + ui_ascii; 11.29 s; configure 10 s + build 5636 s, всего ~1:34:19 на throttled Mac; смена версии в CMakeLists изменила compile-дефиниции всех TU → полная пересборка 267 шагов; ccache 1425/3893 hits **36.60 %** (direct 687 / preprocessed 738), misses 2468, cacheable 98.26 %, errors 23, cache 1.4/5.0 GB 28.96 %); версия `raw-radio-studio 0.1.5  (JUCE 9.0.3, Tracktion Engine 3.5.0)`, Info.plist 0.1.5/0.1.5; бинарь sha256 **`17c660aa4cd66df4e40a53f5f0f489eb97cec8eca031b1e29b18f022fcfc598f`**, **33 387 632 B**, mtime 2026-12-26 19:21:17 MSK (сборка = внутри dmg = установленный); **dmg** `dist/raw-radio-studio-0.1.5-macos-arm64.dmg` — **15 416 212 B**, mtime 2026-12-26 19:21:32 MSK, sha256 **`3ee00f4b0e6362b33e2df5da7eb50ec13bab0da23a9295c39cf35fb0fbb0a8dc`**, `hdiutil verify` VALID; атомарная замена (staging+mv), quarantine снят (`xattr -lr` пуст), `--version` 0.1.5, sha установленного == `17c660aa…`, том отмонтирован; старый GUI-инстанс отсутствовал (`pgrep` пуст). Замечание: санити-проба `--help` на установленном бинаре (19:21:52) вместо печати usage запустила приложение без аргументов, которое автоматически открыло последнюю сессию `concert-19-12-2026-full` и выполнило её reconcile (создан `session.tracktionedit.bak-20261226T192153Z`) — процесс убит через секунды; результат совпадает с ожидаемым, последующий headless open/verify — `ok:true` (см. §7.44). **installed — awaiting owner acceptance**; **санити-чек строк:** `no layout changes were applied`, `Session track layout repaired`, ` Preserved ` (рантайм-сообщение `Preserved N user input track(s) in the model`), `--rebuild-from-record` в usage-строках. Ранее **`aed06c0` (тег `v0.1.4-alpha`, CMake VERSION 0.1.4: Epic 8 фазы 3a/3b/4/5a/5b/5c + R7 mentor v1 out-of-app + P2/P4/P5/P0.5b и всё ранее), devops 2026-12-25 — ⚠ содержала баг recording-session reopen (см. §7.43), заменена 0.1.5 2026-12-26:** `scripts/local-macos-build.sh --jobs 4 --test` — exit 0, fast-set 3/3 (configure 6 s + build 2258 s + test 10 s, всего 37:55 на throttled Mac; ccache 1345/3502 hits 38.41 %, cache 1.3/5.0 GB); версия `0.1.4`; бинарь sha256 **`b90c55e08f9eb167aede3d24c08ee09b01c29a9f56c2dcbacf080067ef862e83`**, **33 350 896 B**, mtime 2026-12-25 17:33:34; **dmg** `dist/raw-radio-studio-0.1.4-macos-arm64.dmg` — **15 399 818 B**, mtime 2026-12-25 17:36:17 MSK, sha256 `c42ec69964aaf2141e3b20563c9be6ff8ec43999c6a7782eab8263ba73576220`, `hdiutil verify` VALID; atomic swap, quarantine снят (`xattr -lr` пуст), GUI не запускался, `--version` 0.1.4, sha установленного == `b90c55e0…`; санити-чек: 5b `Stop loop playback before recording` + RU «Остановите воспроизведение по кругу перед записью», 5c `Arm punch in/out` / `Disarm punch in/out` + RU «Punch in/out доступен только для аудиодорожек входа» + «Punch in/out включён: запись врежет диапазон loop», R7 `--export-context` / `studio/mentor/context.json` / `docs/MIXING_GUIDE.md` (+ вшитый sha256 гида `840f92b4…bc0c9`), E8-4 `Snap off`. Старый GUI-инстанс PID 38724 на момент установки не жив (`pgrep` пуст). **installed — awaiting owner acceptance**. Ранее **`a1dbdf4` (код `a922bbe`: P0.5b 1/2/3 + P2-2a–2e + P4-1–4 + P2-1e + P5-3.1 + dedup), devops 2026-12-24:** `scripts/local-macos-build.sh --jobs 4 --test` — fast-set 3/3 (incremental 30.8 s; configure 8 s + build 12 s + test 10 s); версия `0.1.3`; бинарь sha256 **`d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6`**, **33 118 144 B**, mtime 2026-12-24 19:58:03; **dmg** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **15 295 314 B**, mtime 2026-12-24 19:58:35, sha256 `c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7`, `hdiutil verify` VALID; atomic swap, quarantine снят (`xattr -lr` пуст), GUI не запускался, `--version` 0.1.3, sha установленного == `d0d09ea9…`; санити-чек: `EngineStatusText` + 103 RU «Не удалось», `MasteringSettingsDialog`/`WavExportMastering`, `monoSum`, `SignalsmithStretch`/`TimeStretch`. Замечание: старый GUI-инстанс PID 38724 (запущен 10:46) держал старый inode (read-only fd на 8 WAV `concert-19-12-2026-full`), не убивался — новый бинарь подхватится после ручного перезапуска. **installed — awaiting owner acceptance**. Ранее **`f52f156` (P2-1a–1d: automation core/recipe v4/modes+write-on-move/lane UI + P3 `76cbf02` + concert-prep `4f71621` + retake/collapse `061a89e` + recorder hotfix `5bec73a`), docs-состояние — 2026-12-21, devops:** build `scripts/local-macos-build.sh --jobs 4` — exit 0, `build ok in 2206s` (configure 10 s; всего 36:57 на throttled Mac), ccache 527 hits / 865 misses (37.86 %, 97.96 % cacheable, 12 errors), cache 0.8/5.0 GB; бинарь `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio` — **32 420 704 B**, mtime 2026-12-21 18:34:40, sha256 `51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b` (= сборка = внутри dmg = установленный), `--version` 0.1.3, Info.plist 0.1.3/0.1.3; **dmg** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **15 024 934 B**, mtime **2026-12-21 18:37:34 MSK**, sha256 `3335bcd6418876c426e315aa3bb492e9a072204f6ac0fd7650c8a5c8011c54f6` (`hdiutil verify` exit 0 VALID); quarantine снят (`xattr -lr` пуст), том отмонтирован, **GUI не запускался — installed — awaiting owner acceptance** (владелец ещё не принимал) [файл + отчёт]. Ранее **`5bec73a` (P3 `76cbf02` + concert-prep `4f71621` + retake/collapse `061a89e` + recorder hotfix `5bec73a`), docs-состояние — 2026-12-20, devops:** инкрементальная мак-сборка `scripts/local-macos-build.sh --jobs 4`: configure **7 s**, build **7 s** (48 шагов), tests skipped, ccache **509/1003 (50.75 %)**, cache 0.7/5.0 GB; `--version` 0.1.3, Info.plist 0.1.3; dmg `76a148de…` — 14 936 030 B, mtime 2026-12-20 21:52:15 MSK, verify VALID; бинарь `f1a69853…` 32 225 024 B; installed — awaiting owner acceptance; rollback `…20261220T185225Z/` = `061a89e` (`4ce12769…`). P3, concert-prep, retake/collapse и recorder hotfix dmg/install — DONE |
| Откатные сборки | `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261229T231213Z/raw-radio-studio.app`** — прежняя установленная сборка **0.1.8** (`b3591b5`, тег `v0.1.8-alpha`, бинарь sha256 `11eca61ec4546b3fb9cb16c5343c393eb4d8a5869c5e922d7a16c1a172fd5b8a`, 33 559 104 B, `--version` 0.1.8 — подтверждён) перед постановкой 0.1.9 (`d27e1e4`) 2026-12-30; в каталоге оставлены **2 последних** бэкапа (0.1.7 + 0.1.8), самый старый 0.1.6 `Applications-raw-radio-studio.app.20261227T180830Z/` удалён. Откат: вернуть этот `.app` в `/Applications/` и снять quarantine. Ранее `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261228T122533Z/raw-radio-studio.app`** — прежняя установленная сборка **0.1.7** (`bdafaf5`, тег `v0.1.7-alpha`, бинарь sha256 `cc27772a51d0182756ab2c5a18da0deae1817fb65778c298b0dfd420ea5b2be3`, 33 559 104 B, `--version` 0.1.7 — подтверждён) перед постановкой 0.1.8 (`b3591b5`) 2026-12-28; на тот момент в каталоге было 3 бэкапа (0.1.8 + 0.1.6 + 0.1.5); 0.1.6 `20261227T180830Z` удалён при установке 0.1.9, 0.1.7 `20261228T122533Z` оставлен. Откат: вернуть этот `.app` в `/Applications/` и снять quarantine. Ранее `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261227T180830Z/raw-radio-studio.app`** — прежняя установленная сборка **0.1.6** (`a9415cd`, тег `v0.1.6-alpha`, бинарь sha256 `83e48d449a2448aa3651b459d879f08d2a58b578392b6abf64c71b438cf3c1df`, 33 406 096 B, `--version` 0.1.6 — подтверждён) перед постановкой 0.1.7 (`bdafaf5`) 2026-12-27; на тот момент в каталоге было 2 бэкапа (новый + прежний 0.1.5). Откат: вернуть этот `.app` в `/Applications/` и снять quarantine. Ранее `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261227T154212Z/raw-radio-studio.app`** — прежняя установленная сборка `c0e30bd` (тег `v0.1.5-alpha`, бинарь sha256 `17c660aa4cd66df4e40a53f5f0f489eb97cec8eca031b1e29b18f022fcfc598f`, 33 387 632 B, `--version` 0.1.5 — подтверждён) перед постановкой 0.1.6 (`a9415cd`) 2026-12-27; каталог rollback был пересоздан после очистки (на момент установки 0.1.5 директории не было), в нём 1 бэкап. Откат: вернуть этот `.app` в `/Applications/` и снять quarantine. Ранее `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261226T162146Z/raw-radio-studio.app`** — прежняя установленная сборка `aed06c0` (тег `v0.1.4-alpha`, бинарь sha256 `b90c55e08f9eb167aede3d24c08ee09b01c29a9f56c2dcbacf080067ef862e83`, 33 350 896 B, 0.1.4 — содержала баг recording-session reopen) перед постановкой 0.1.5 (`c0e30bd`) 2026-12-26; каталог rollback на момент установки отсутствовал (0 старых бэкапов — вероятно очищен перезагрузкой, uptime 22 ч), ничего не удалялось. Откат: вернуть этот `.app` в `/Applications/` и снять quarantine. Ранее (история, текущего каталога не касается) `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261225T135813Z/raw-radio-studio.app`** — прежняя установленная сборка `a1dbdf4` (код `a922bbe`, бинарь sha256 `d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6`, 33 118 144 B, 0.1.3) перед постановкой `aed06c0` (2026-12-25); старые бэкапы не тронуты. Ранее `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261224T165747Z/raw-radio-studio.app`** — прежняя установленная сборка `f52f156` (бинарь sha256 `51fd6e04…`, 32 420 704 B, 0.1.3) перед постановкой `a1dbdf4`/`a922bbe` (2026-12-24); старые бэкапы не тронуты. Ранее `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261221T151534Z/raw-radio-studio.app`** — прежняя установленная сборка `5bec73a` (бинарь sha256 `f1a698533bd114c16cc541a7b6516df92ea68172b73774ce98fd415fc918d05e`, 32 225 024 B, 0.1.3 — подтверждён) перед постановкой `f52f156` (2026-12-21); ранее `Applications-raw-radio-studio.app.20261220T185225Z/raw-radio-studio.app` — сборка `061a89e` (бинарь sha256 `4ce127696a8cc159eef9c44df38624207122d74dd62e84d11422407386d0bb15`, version 0.1.3, 32 224 704 B, mtime 2026-12-19 15:47:02 — подтверждён) перед постановкой `5bec73a` (2026-12-20); всего бэкапов в каталоге 12, старые не тронуты. Откат: вернуть этот `.app` в `/Applications/` и снять quarantine. Ранее `$TMPDIR/raw-radio-studio-rollback/`: **`Applications-raw-radio-studio.app.20261219T124659Z/raw-radio-studio.app`** — прежняя установленная сборка (P3 `76cbf02` + concert-prep `4f71621`, бинарь sha256 `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91` — подтверждён) перед постановкой `061a89e` (2026-12-19); старые бэкапы не тронуты. Ранее `$TMPDIR/raw-radio-studio-rollback/` (фактический `$TMPDIR` = `/var/folders/l2/shbndxhn0h95mdvn1bh1j6nc0000gn/T`): **`Applications-raw-radio-studio.app.20261219T111459Z/raw-radio-studio.app`** — прежняя установленная сборка перед постановкой P3+concert-prep (2026-12-19); фактический бинарь sha256 **`6d22210f7d25a79517e17b240391deb29383dfd9ada3ef849b6cc8ebb053cef1`** (0.1.3; расхождение с задокументированной `9ba8bdde…` — см. «Артефакт установки»), sha/`--version` 0.1.3 подтверждены; откат: вернуть этот `.app` в `/Applications/` и снять quarantine. Старые бэкапы (9 предыдущих + `app-installed-bd916697/`) не тронуты: `$TMPDIR/raw-radio-studio-rollback/`: `Applications-raw-radio-studio.app.20261218T194343Z/` — сборка P1 (без FX-фикса, бинарь `991fd7f3…`) перед постановкой P1+FX-фикса (2026-12-18); ранее `Applications-raw-radio-studio.app.20261218T182325Z/` — сборка P0.5 (`2db27b28…`) перед постановкой P1 (2026-12-18); ранее `Applications-raw-radio-studio.app.20261218T141128Z/` — сборка P0 перед постановкой P0.5 (2026-12-18, бинарь `c19bf2d5…`); ранее `Applications-raw-radio-studio.app.20261218T113710Z/` — сборка C3 (`81ac5706…`) перед постановкой P0 (2026-12-18); ранее `Applications-raw-radio-studio.app.20261216T164449Z/` — перед постановкой C3 (2026-12-16); ранее `Applications-raw-radio-studio.app.20261216T122905Z/` — перед постановкой C2 (2026-12-16); ранее `Applications-raw-radio-studio.app.20261216T080322Z/` и `app-installed-bd916697/` — перед постановкой C1 (2026-12-16); ранее `0aea96b8…` (13.7M) и `bd25b2405a7e344f15b729b304fab963be3682e922625ba95a64a5d1f95e540e` — сборка `0142bac`, 13.6M [файл] | | | |
| Данные пользователя | `~/Library/raw-radio-studio`, `~/concerts` установкой не тронуты [отчёт] |

Чего **нет** в дереве (на 2026-12-16): `MonitorPanel`, `RoutingTab` (UI-часть R4b), region-as-scope
(фокус/соло/зум-по-региону — R4-5, `FR-MM-4`/`FR-MX-7`), A/B против `cm` (FR-AB-1…5),
HPF/gate/declip, агент — план
[`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) [файл: `ls src/ui`; `EPIC9_GAPS.md` §4.1, §5.4j,
§5.4k, §5.5–5.7]. Что уже есть: **P2-1 (automation core + recipe v4 + modes/write-on-move + lane UI)**, R6-рендер и отчёт (`.report.json`), `--measure`, `--export-session`,
`--export-multitrack`/`--export-stems`, `--region`/`--range`/`--tracks`, сцены регионов, FX-панель
с `EffectGuidance`, мастер built-in эффекты через `masterPlugins[]`, external state плагинов в
сценах/рендерах (MixRecipe v2), **клип-плагины (C2)** — hosted VST и встроенные на
`AudioClipBase::pluginList` (`clipPlugins[]` в сцене, Session API, лимит 5) — §6.6, и
**объединённое окно FX (C3)** — Track/Clip, встроенный редактор VST, встроенный пикер,
`Open in window`/`Embed`, лимит 5, busy-lock, persist размера. **Ограничения C3 (2026-12-16):**
GUI-визуал/ощущения не покрыты автотестами (ручная приёмка по `UX_FX_WINDOW.md` §5); реальный
`PluginEditorWindow` не покрыт интеграционно (тесты через `HeadlessPluginWindow`); undo/redo
освобождает любой embedded-редактор безусловно; `missing→available` — на ближайшем refresh;
`removeCueMix` освобождает embedded безусловно; `insertPluginInternal` дёргает
`ensureTrackGainStagePlugins` по всем трекам; `pickerTargetError` проверяет `trackIndex`, не
идентичность; правки в нативном редакторе не через undo; `clipId` не переживает
split/duplicate/recreate и перенос на другой трек (missing clip → warning/skip); GUI внешней
мастер-цепи нет (FR-MM-8).

> **Обновление 2026-12-19 (P3 `4bc00dc` доставлен):** живой LUFS/TP метр мастера, GUI
> мастер-цепи, GUI шин/посылов и `mix.json` Save/Load теперь **есть** (см. §1, §6.6,
> `EPIC9_GAPS.md` §5.4u). **Остаток P3 доставлен:** **P3-3/P3-4 UI** — merge `76cbf02` (ветка
> `feat/p3-3-p3-4-ui`: `14d4f7c` + `0f4b37d`, дельта-ревью **`approve with comments`**, гейт 2
> на `0f4b37d` Release 12/12 `334.23 s` + ASan 12/12 `384.92 s`; follow-up'ы — §7.13); P3
> полностью закрыт. A/B (FR-AB-1…5), region-as-scope,
> редактор кривой автоматизации, HPF/gate/declip, агент — по-прежнему план.

## 2. Процесс — обязателен, без исключений

| # | Гейт | Кто | Доказательство |
|---|------|-----|----------------|
| 1 | Изменение сделано и самопроверено (один логический пакет, RT-safety) | автор | diff |
| 2 | **Release + ASan `ctest`** на Linux-боксе, 12/12 в обеих конфигурациях — канонические числа | автор | вывод CTest |
| 3 | **Code review `approve`** независимым `code-reviewer` на **конкретный коммит** | ревьюер | вердикт с именем коммита |
| 4 | **CI зелёный на финальном кандидате** (macOS + Ubuntu + asan) — один прогон, до мержа и до приёмки | пайплайн | run кандидата |
| 5 | **Приёмка владельцем** на упакованной сборке / реальном железе | владелец | запись в `EPIC9_GAPS.md` |
| 6 | Коммит/мерж — DCO (`git commit -s`); тег — в конце последовательности стадий | автор | git |

- `approve` выдан на коммит → **любой следующий коммит его аннулирует**; ревью идёт по дельте
  `reviewed..HEAD`.
- **Зелёный CI ≠ ревью**: гейты 2 и 4 не видят контрактных регрессий (история: R2–R4 прошли
  локальные гейты и CI, а ревью нашло блокеры B1–B4 — `EPIC9_GAPS.md` §7 «Why it is now
  mandatory»).
- Итерации — локально: `scripts/local-macos-build.sh --test` (быстрый device-free набор, секунды),
  dmg через `packaging/macos/make-dmg.sh` (такой же неподписанный, как CI). **Mac-сборка — смоук,
  не гейт**: канонические числа только с Linux-бокса.
- Артефакт: кандидат собран локально → ставится локальный dmg, его `sha256` фиксируется здесь и в
  `EPIC9_GAPS.md`; кандидат из CI → ставится артефакт прогона.

**Грабли, которые уже ломали работу:**

1. **Параллельные агенты в одном рабочем дереве** → дубли правок и чужие `reset`. Гейты гонять в
   изолированном каталоге (`~/projects/raw-radio/verify`) либо **сериализовать** пакеты.
2. **`.git/` не попадает в rsync** → HEAD на боксе проверять по содержимому (сверка sha/md5
   файла-маркера), иначе можно «успешно» прогнать гейты на старом дереве.
3. **`rsync -a --no-times`**: не переносить mtime (иначе ninja/ctest путаются в порядке сборки).

## 3. Записанный концерт `~/concerts/concert-2026-12-12`

Боевая сессия, на которой следующая стадия и проверяется.

| Что | Значение |
|-----|----------|
| Статус | `completed`, `summary.durationSec` **12 649.788** (**3:30:49**), `degradedReason: null`, `repair.required: false` [файл: `record.json`] |
| Формат | 11 каналов, **int24 / 48 kHz**, BWF, `channelLayout: mono`, устройство XR18 (CoreAudio, buffer 512) [файл] |
| Каналы | `1 bd · 2 dro · 3 tom1 · 4 tom2 · 5 hat · 6 mic · 7 git · 8 bass · 9 aux_l · 10 aux_r · 11 efir_mic` [файл] |
| Раскладка (от владельца) | **1–8 — первый бэнд** (мультитрек), **9–10 — второй бэнд** (стереопара: `studio/notes.json` → `linkGroups[0] = {id: pair_aux, kind: stereo_pair, roles: [aux_l, aux_r], trackIndices: [8, 9]}`, одна группа), **11 — `efir_mic`** (эфирный микрофон) [файл + отчёт] |
| Длины | 607 189 840 кадров на каждом канале (равны), 1 821 569 520 B на канал [файл] |
| Клипы / разметка | `clips` 11 (по одному на канал, `lengthFrames` = 607 189 840); `record.json` → `edits.markers: []` (импорта нет) — **разметка авторская**: в `studio/notes.json` **8 регионов** (`kind=region`, `importMarkers: []`, `markersWrittenAt 2026-12-14T20:20:05Z`): «Группа 1 — песня 1…3» (3) и «Aftershock — песня 2…6» (5); метки в файле без префикса, полные — `Группа 1 - песня 1` … `Aftershock - песня 6` [файл: `notes.json`] |
| Журнал | `header 1 · frames 24 581 · xrun 23 · stop 1` (24 606 строк) [файл] |
| Телеметрия | `audioXrunCount` 23, `diskWriteErrorCount` 0, `droppedFrames` 1 127 904 (≈ 23.5 с при 48k) [файл] — это **оценка** дефицита payload против стенных часов (`ConcertRecording.cpp:1359`); файлы равной длины, `verify` ok → за доказанную потерю **не выдавать** |
| `cm-record verify` | `ok: true`, `findings: []`, warnings/errors 0 (`report/record-check.json`) [файл] |
| `sha256` файлов | в `record.json` **нет**: `files[]` = `channelIndex/path/format/dataOffset/frames/bytes`. В `rap-061226-nik-7` и `projects/lissa-day-041226/raw/recording.json` ключ `sha256` есть → GUI-путь записи хэши не считает (`buildDocument(..., withHashes)`), открытый пункт [файл] |
| Диск | перемерено **2026-12-15**: логически **20.04 GB** (11 × 1.822 GB = 1 821 570 304 B = 607 189 840 кадров × 3 Б + 784 Б заголовка, int24/48k моно), занято **97.51 GB** (`stat`: `st_blocks × 512`; `du -sh` = 91G): **6 файлов 1.0×** (`01_bd`, `04_tom2`, `06_mic`, `07_git`, `08_bass`, `10_aux_r`) и **5 файлов ~9.4–9.8×** — `02_dro` **17.78**, `03_tom1` **17.44**, `05_hat` **17.12**, `09_aux_l` **17.12**, `11_efir_mic` **17.12 GB** (≈**77.5 GB** «в никуда»). Данные целы: логические размеры и заголовки корректны, `repair.required: false`, `cm-record verify` `ok`. Причина — в коде: `reserveFileSpace()` предрезервирует блоки **за EOF** (`fcntl(F_PREALLOCATE)`/`F_PEOFPOSMODE` на macOS, `fallocate(FALLOC_FL_KEEP_SIZE)` на Linux), а условие обрезки в финализации (`ConcertRecording.cpp:2057`: `targetFrames < info.frames \|\| dataOffset + dataBytes != getSize()`) видит только логические размеры; комментарий там ссылается на `FR-FILE-08` (такого ID в спеке нет) и для этих пяти файлов не верен. **План — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4.2 п. 20; до фикса место планировать по `du`, не по `record.json`** [файл + замер] |
| Что видит студия | **11 треков, 11/11 клипов разрешены**, 8 регионов (авторская разметка) [файл: `studio/notes.json`]; состояние микса — в `studio/session.tracktionedit` (§6.2) |

Следствие: песен размечено **8**; сведение выполнено **не по регионам как scope** (R4-5 открыт), а
рендером размеченных регионов в папку прослушивания (`--export-regions`, §6.2).

## 4. Что уже доставлено (контекст, не задачи)

| Область | Есть в дереве |
|---------|---------------|
| **R1** | read-only импорт cm-сессии (`record.json` v3 → моно-треки, маркеры/именованные регионы, `studio/` как место состояния); приёмка на реальной `lissa-day-041226` |
| **R2-A / R2b** | нативный рекордер в cm-формате (`record.json` + `journal.jsonl` + `audiofiles/NN_role.wav`, equal lengths, RF64-ремонт `WavRepair`); модель Inputs/Tracks, запись с курсора, тейки, trim, Monitor `Console`/`Studio` + гейт (сам не включается) |
| **R3** | пользовательский зум + follow (`TimelineViewState`), персист вью, rebuild из `record.json` с бэкапом, `--bench-project` (тайминги частичные) |
| **R4** | реальные стерео-метры стрипов (`MixerPanel.cpp:225`), solo с bypass в рендере, мастер-лимитер **плагином** (`LIM off` = жёсткий 0 dBFS, `LIM on` = потолок −1.0 dBFS, 0…−6; в оффлайн-рендер не попадает), экспорт сессии/региона/стемов — 24-бит WAV, у стемов есть прогресс-бар и Cancel (`MainComponent.cpp:2117`, `2126`) |
| **R4b + S1** | модель маршрутизации `REC`/`MON`/`MAIN` + tap'ы, персист в Edit-state, пресеты, аудит-копия в `studio/notes.json`; UI-строка Inputs `Rec` / `→ Track` / `Mon` (+ уровень −60…+6 дБ шаг 0.5) |
| **Gain staging** | per-track taps pre-FX / post-FX / post-fader, makeup −12…+24 дБ, подсказки (loss ≥3 dB/2 с, low input −40 dB/3 с) |
| **Классификация записи** | стартовый gap в окне **5.0 с** → `completed` + warning (не деградация), позже окна → `degraded`; `xrun` — телеметрия (HUD/журнал), потеря устройства — один модальный алерт |
| **Метры и пульт** | input-строки метрят **вход**, мастер — post-fader (`OUT L/R`); моно-тейк больше не теряет правый канал (`cda2405`, `getNumOutputChannelsGivenInputs`); `+` объявляет MODEL-трек и спрашивает канал (`3c6cd03`) |
| **Арранжмент** | бин волны клипа привязан к окну (`1950aaf`), Shift+wheel пан по **обеим** осям с видимым шагом и выключением follow (`cda2405`) |
| **Разметка** | отрисовка (`87aa730`: флажок/подпись на линейке, линия/подложка на дорожках, клик в 5 px от флажка двигает плейхед) + **авторство** (стадия разметки, FR-CM-8): панель-список `Markup` (`src/ui/MarkerListPanel.{h,cpp}` над чистым `src/ui/MarkerListModel.h`), API в `Session`, аудит-копия из Edit в `studio/notes.json`; с 2026-12-14 — ещё и **драг на линейке** (`a90782e`, `a1e4077`: флажок, границы региона, тело региона). `MarkerLayout.h` — `RENDERING + HIT-TESTING` (без него драг не знал бы, что ухвачено) |

## 5. СТАДИЯ РАЗМЕТКИ — доставлена (`7d2bf2a` + драг `a90782e`, `a1e4077`)

**Статус:** авторство доставлено серией `9a11826` → `7d2bf2a`, ревью **`approve` на `7d2bf2a`** (блокеров 0),
требование — **FR-CM-8** (`STUDIO_SPEC.md` §3.9.2, версия спеки **1.14.3**); **драг маркеров и
регионов на линейке** доставлен `a90782e`/`a1e4077`, ревью — **`approve` на `a1e4077`** (гейт 3),
гейт 2 — **12/12** (см. §1, §10a). Остаётся **приёмка владельцем** на dmg из `a1e4077` (§5.4, §2
гейт 5) и region-as-scope (R4-5). Разделы 5.1–5.3 ниже оставлены как зафиксированный контракт стадии и
как запись того, что именно реализовано.

**Зачем (было):** `concert-2026-12-12` приходит с `markers: 0`; без разметки нет регионов, а регион —
единица фокуса/сведения/рендера (`FR-MM-4`). Разметка — предусловие мастеринга. Сессия §3 всё ещё
не размечена: авторство теперь **возможно**, но прогон на боевой сессии — часть приёмки (§5.4 п.1).

### 5.1 Контракт (нарушать нельзя)

- **Источник истины — состояние Edit**: маркеры живут в `edit->getMarkerManager()` и уезжают в
  `.tracktionedit` (`<MARKERTRACK>` уже есть в `studio/session.tracktionedit`, `FR-CM-4`). Как у
  маршрутизации (D33): Edit побеждает, копия — аудит.
- **Аудит-копия** — в `<cm-project>/studio/` или `~/concerts/<slug>/studio/` (`studio/notes.json`
  уже существует у концертной записи). Второй правды нет: копия никогда не читается обратно.
- **Запись read-only**: `record.json`, `journal.jsonl`, `audiofiles/` **не трогаются** (`FR-CM-3`).
- **Концертная сессия = сессия студии**: авторство в ней **разрешено** (решение владельца;
  `EPIC9_GAPS.md` §5.4h уже это отражает). Требование — **FR-CM-8** (присвоено 2026-12-13,
  `STUDIO_SPEC.md` §3.9.2).
- Только message thread, никаких аллокаций в аудио-колбэке. Undo — **одна транзакция
  `UndoManager`** на действие (образец — clip-edit, `Session.h:679`).

### 5.2 Поведение — панель `Markup` + драг на линейке (решения владельца 2026-12-13 и 2026-12-14; реализовано)

**Решение (не переоткрывать).** Разметку **авторят двумя способами**, и они сосуществуют:

1. **Панель-список `Markup`** (решение 2026-12-13) — создание, правка имени/времени, удаление,
   клик по строке → плейхед. Она и остаётся основным путём: точное время вводится цифрами.
2. **Драг на линейке** (решение 2026-12-14) — прямое манипулирование тем, что видно: флажок
   point-маркера **двигает** его, у региона тянутся **границы** (resize) и **тело** (move). Только
   на линейке; на дорожках — клипы (жесты Epic 4 не тронуты).

Что при этом **не меняется** (это и есть остаток прежней формулировки «жесты линейки не меняются»):
клик/драг по **пустой** линейке — seek/scrub, `Shift`+drag — выбор диапазона для экспорта
(`FR-EXP-2`), клик **без движения** по флажку — seek (допуск 5 px, срабатывает на отпускании).

**Реализовано:** панель — `src/ui/MarkerListPanel.{h,cpp}` (немодальный оверлей 560×420; в тулбаре —
icon-only кнопка `bookmark-simple` с тултипом «Markers & regions (markup)» рядом с
`Plugins`/`Routing`; подписи кнопок в панели — `Add marker` / `Make region`), чистая часть
(строки, формат/парсинг времени, валидация, предикат Delete) — `src/ui/MarkerListModel.h`. Драг —
`src/ui/Timeline.cpp` (жест) над `src/ui/MarkerLayout.h` (чистый хит-тест) и `Session::beginMarkerDrag`
/ `updateMarkerDrag` / `endMarkerDrag` (состояние и одна транзакция undo).

Состав панели:

- список маркеров и регионов: **время / имя / длительность**;
- **«Добавить маркер»** — point-маркер на позиции плейхеда;
- **«Сделать регион»** — регион из текущего выделения (тот самый `Shift`+drag, `FR-EXP-2`; пустое
  выделение — кнопка недоступна);
- правка **имени** и **времени** в строке, удаление из строки;
- клик по строке → плейхед переходит на это время;
- во время драга на линейке строки показывают **прежнее** время и обновляются **после отпускания**
  мыши (осознанно: живого изменения строк нет, см. §5.3).

Драг на линейке:

- **курсоры** — `↔` над границей региона, `✋` над флажком и телом региона, обычный над остальным;
- **ухват с сохранением смещения** — объект не прыгает под курсор (зона захвата 5 px, порог драга 3 px);
- **один drag = один шаг undo** (`Move marker` / `Resize region`) = **один `save()` и одна запись
  `studio/notes.json`** в конце; во время драга диск и аудит не пишутся;
- **`Esc`** отменяет драг: шаг откатывается, нового шага undo нет (отменённый драг остаётся в
  redo-стеке — известное поведение);
- клампы: начало ≥ 0, у региона ≥ 1 сэмпла, `move` сохраняет длину, point = ровно 1 сэмпл;
- **закрытие сессии / undo / redo** посреди драга не оставляют открытую транзакцию: `Session` помнит
  **id маркера и геометрию на момент нажатия**, не клип, а незавершённый драг сбрасывается.

Эталон для сверки: `~/projects/raw_radio/concert-master/web` (панель списка маркеров и её строки) +
`src/concert_master/server/store.py` (marker API: create/replace/delete с проверкой ревизии).

| # | Действие | Ожидание |
|---|----------|----------|
| P1 | список маркеров и регионов | строки по времени: время / имя / длительность (у маркера длительность пустая) |
| P2 | «Добавить маркер» | point-маркер на позиции плейхеда, имя по умолчанию, новая строка выделена |
| P3 | «Сделать регион» | регион из текущего выделения, сразу запрос имени; вырожденное выделение (< 1 тик) не создаётся |
| P4 | правка в строке: имя и время | **Enter** — применить, **Esc**/потеря фокуса — отмена (образец — `src/ui/RenameModel.h`); правка времени меняет и начало региона |
| P5 | удаление из строки | удаление маркера/региона; `Delete` при выбранной строке списка; при пустом выделении `Delete` не перехватывается у клиповых операций |
| P6 | клик по строке | плейхед переходит на время строки (для региона — на его начало) |
| P7 | undo / redo | **P2–P5 = по одному шагу**, redo возвращает |
| P8 | save → quit → open | набор переживает `.tracktionedit` и повторное открытие (в т.ч. `openConcertSession`) |
| D1 | drag флажка point-маркера | маркер едет за курсором (с сохранением смещения), остаётся **1 сэмплом**, `Esc` — возврат |
| D2 | drag границы региона | двигается только ухваченная граница, противоположная стоит на месте; длина ≥ 1 сэмпла |
| D3 | drag тела региона | регион едет целиком, **длина сохраняется**; у региона уже 10 px тела нет — тянутся только границы |
| D4 | клик по флажку **без движения** | seek на время флажка (как раньше), никакой записи и никакого шага undo |
| D5 | drag за край окна | упирается в край (автоскролла нет) |
| D6 | undo / redo после драга | **один** шаг на весь драг, redo возвращает; `Esc` шага не добавляет |

**Что этим решением заменено (старая версия §5, до 2026-12-13):**

- **A1** «клик по линейке вне флажка → новый маркер» — **заменено** на **P2** («Добавить маркер» на
  плейхеде); клик по линейке остаётся seek/scrub.
- **A5** «`Shift`+drag по линейке → регион» — **заменено** на **P3** («Сделать регион» из готового
  выделения); сам `Shift`+drag не переопределяется.
- **A2** (drag флажка) и **A6** (drag краёв региона) — **возвращены** решением 2026-12-14 (**D1–D3**),
  плюс новое — **drag тела региона** (**D3**), которого в прежнем наброске не было.
- **A3** (двойной клик по флажку/подписи) — не реализован: время правится в строке (**P4**) или драгом;
  **A4** (`Delete`) — в строке списка (**P5**). A7/A8 сохраняются как P7/P8.

### 5.3 Где писать (как сделано)

- **Панель `Markup`** — `src/ui/MarkerListPanel.{h,cpp}` (немодальный оверлей внутри окна, по образцу
  `PluginBrowser`/`RoutingPanel`; `preferredWidth/Height` 560×420), чистая логика — отдельный
  заголовок `src/ui/MarkerListModel.h`, чтобы юнит-тесты шли без GUI. Кнопка — icon-only
  `bookmark-simple` в тулбаре.
- `src/ui/MarkerLayout.h` — чистая геометрия/хит-тест; шапка теперь `Scope: RENDERING + HIT-TESTING`
  (драг обязан знать, что ухвачено). `hitTest` отдаёт `pointFlag` / `regionStart` / `regionEnd` /
  `regionBody`, ближайшее выигрывает; ребро, чьё время вне окна, **не хватает** (иначе правили бы
  вслепую); у региона тоньше **10 px** тела нет — тянутся только границы. Плюс `grabOffsetSeconds` /
  `draggedSeconds` (сохранение смещения) и `markerId` в `MarkerSpan`, чтобы хит вернуть в API.
- **Жест драга живёт в `src/ui/Timeline.cpp`**: `mouseDown` фиксирует `MarkerPress` (хит, id,
  исходные границы, `downX`, `grabOffsetSeconds`), `mouseDrag` после порога 3 px открывает
  `Session::beginMarkerDrag` и зовёт `dragMarkerTo` → `updateMarkerDrag`, `mouseUp` →
  `finishMarkerPress(true)` (клик без движения = seek), `keyPressed(Esc)` → `finishMarkerPress(false)`.
  `Shift` проверяется **первым**, так что экспортное выделение работает всегда; дорожки/клипы не
  тронуты.
- `src/studio/Session.cpp` — `beginMarkerDrag(markerId, fromEnd)` (одна транзакция `Move marker` /
  `Resize region`, хранит id и геометрию нажатия, **не клип**), `updateMarkerDrag(start, end)`
  (применяет геометрию, **без** `save()`, без аудита и **без** change message — только `markerRevision`,
  иначе микшер и строки `Markup` пересобирались бы на каждом движении мыши), `endMarkerDrag(commit)`
  (один `save()` + одна запись аудита; `Esc` откатывает ту же транзакцию и не пишет ничего).
  `cancelMarkerDrag()` зовётся из close/open/undo/redo, поэтому незавершённый драг не переживает
  смену сессии.
- `src/ui/MarkerListPanel.cpp` — обновляется по change message, поэтому во время драга показывает
  прежнее время и перерисовывается на отпускании (осознанно).
- `Session` — операции `addMarker` / `addRegion` / `setMarkerName` / `setMarkerTime` / `removeMarker`
  (не `renameMarker`/`moveMarker` из наброска): `bool` + `getLastError()`, **своя транзакция
  `UndoManager`** на вызов, no-op на «то же имя / то же время» без транзакции и без `save()`.
  Point-маркер — ровно 1 сэмпл; регион несёт свойство `rrsStudioRegion`, гейт «регион ≥ 1 сэмпла»
  один для API и для панели (`markers::isUsableRegionSpan` + `Session::getMarkerSampleRate()`);
  `setMarkerTime` у региона двигает обе границы с сохранением длины. `getMarkerRevision()` —
  отдельно от `sessionSerial` (см. §5.4h в `EPIC9_GAPS.md`).
- ~~**Ловушка аудит-копии**~~ — **закрыта** (`c255fa5`): писатель берёт `markers` из **движка**
  (`Session::getMarkers()`), а снимок импорта (`raw/recording.json` → `edits.markers`) уезжает в
  отдельное поле `importMarkers`; `markersWrittenAt` — настоящий UTC-штамп (`7d2bf2a`), лишняя запись
  при неизменном наборе пропускается (`markerAuditSignature`). Копия по-прежнему только пишется и
  никогда не читается обратно (D27/D33).
- Headless расширен вместо отдельного GUI-теста: `--open-project <dir> --add-marker <seconds>` /
  `--add-region <start:end>`, `--verify` принимает размеченные сессии (§7.3, N2); save/open —
  интеграционные кейсы `markup:*`.

### 5.4 Acceptance

Статус построчно (2026-12-14): **1–4** — по API/GUI/тестам (п.1 — механизм готов, боевая сессия не
размечена; п.2–4 автоматизированы), **п.5** — драг автоматизирован частично (геометрия, undo,
save/аудит, wiring линейки), а его **плавность и ощущения** проверяются **руками**; приёмка владельцем
(п.5, последний шаг) **не поставлена** — её ставит владелец на dmg, собранном из `a1e4077`.

1. На `~/concerts/concert-2026-12-12` размечены песни **обеих команд** (≥ 2 региона, оба набора),
   маркеры/регионы переживают save → quit → open. — **не выполнено**: боевая сессия в этом
   пакете не размечалась (док-пакет правил только `docs/`). Механизм готов и проверен на фикстурах
   (`markup:*`: save/close/reopen, кириллица, `(time, id)`-порядок), сам прогон на
   `concert-2026-12-12` — первый шаг приёмки владельцем.
2. Undo откатывает каждое из P2–P5 **одним** шагом; redo возвращает. — **выполнено**: интеграционный
   кейс «every authoring action is exactly one undo step and redo returns it» + «three adds undo to
   empty and redo restores the same markers» (тот же набор — и для `setMarkerName`/`setMarkerTime`/
   `removeMarker`).
3. Read-only доказан: `stat -f '%m %z' record.json journal.jsonl audiofiles/*` до и после авторства
   не меняется. — **выполнено** тестом «authoring in a concert session never touches record.json or
   audiofiles (read-only)» (снимок байтов файлов до/после); драг пишет только в конце (`endMarkerDrag`)
   и в концертной сессии идёт тем же путём аудита.
4. Тесты — **в существующих бинарях** (`tests/test_studio.cpp` — логика/хит-тест, undo;
   `tests/test_integration.cpp` — save/open + read-only). `grep -c add_test CMakeLists.txt` остаётся
   **12**: новый CTest не добавляем. — **выполнено**: `grep -c add_test` = 12, кейсы `marker list:*`
   (unit) и `markup:*` (integration) + драг (2 unit-кейса, 4 интеграционных); собственный
   headless-чек `--verify` расширен, а не добавлен.
5. Гейты §2: Release + ASan 12/12 → `approve` → один CI на кандидате → приёмка владельцем. —
   **частично**: гейт 2 и `approve` есть и на `7d2bf2a`, и на `a1e4077` (Release/ASan **12/12**, гейт 3
   — `approve`); **CI на кандидате не запускался**, **приёмка владельцем не поставлена**.

**Что проверяется руками при приёмке драга** (автотесты это не ловят):

1. **Плавность на 18 каналах:** драг региона через весь таймлайн на боевой сессии не дёргает
   микшер и не подтормаживает — перерисовка идёт через `markerRevision`, а не через change message.
2. **Курсоры:** `↔` над границами региона, `✋` над флажком и телом, обычный над пустой линейкой.
3. **`Esc` посреди драга:** объект возвращается на исходное место, нового шага undo нет, в
   строке `Markup` остаётся прежнее время.
4. **Grab-offset:** флажок/ребро не «прыгает» под курсор при нажатии в пределах 5 px.
5. **Панель `Markup`:** во время драга время в строке не меняется, после отпускания — меняется.
6. **Край/узкий регион:** драг за край окна упирается в край; регион уже 10 px тянется только за
   границы; регион, начавшийся левее окна, за левое ребро не тянется.
7. **Клик без движения** по флажку — по-прежнему seek, без записи в диск.

**Вне scope этой стадии:** region-as-scope (focus/solo/zoom-to-region/рендер по региону — R4-5,
`FR-MM-4`/`FR-MX-7`), снап/сетка (Epic 8 фаза 4), tempo map (`FR-ED-7`), запись разметки в
`record.json`, MIDI/маркеры в piano roll, автоскролл при драге за край окна.

## 6. Сведение `concert-2026-12-12` выполнено; следующая стадия — GUI, R6, агент

Разметка (FR-CM-8) и пакет headless-инструментов C8–C12 закрыли путь «разметить → нарезать → свести
→ замерить» **без GUI**. Руками, через CLI, сведён боевой концерт (§6.2). Дальше — GUI-инструменты
обработки, R6 и агент; план с пакетами и критериями готовности —
[`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md).

### 6.1 Инструменты пакета C8–C12 (доставлены 2026-12-14)

Задача-метки C8–C12 — из этого handoff; **ID требований в спеке не присвоены** (`EPIC9_GAPS.md`
§5.4j). Все идут через `Session` и JSON-рецепт (`src/studio/MixRecipe.h` + `MixRecipeApply.cpp`) —
тот же слой обязаны использовать GUI и агент.

| # | Флаг / файл | Что делает | Коммиты |
|---|-------------|------------|---------|
| **C8** | `--export-regions [<dir>]` (нужен `--open-project`, несовместим с `--verify`; каталог по умолчанию `<root>/studio/Renders`) + кнопка на строке региона в `Markup` | рендерит **каждый размеченный регион** в 24-бит WAV частоты сессии через существующий `WavExport`; имена — `RegionExportNaming` (`NN_<label>.wav`, кириллица/NFC сохраняется, коллизии `-2`…, пустой регион пропускается с предупреждением); один путь `RegionExport` для CLI и панели; `raw/` не трогает | `0f59bf9` |
| **C9** | `--apply-mix <file.json>` (нужен `--open-project`, несовместим с `--verify`) | применяет рецепт микса v1: фейдеры/пан/mute/solo, шины (cue-микс + return в мастер), посылы, плагины (внешние — по vendor+name, встроенные — `builtin`+`params`), `masterGainDb`, `automation` | `0663c9a` |
| **C9** | автоскан + `--list-plugins` | скан запускается **только** если рецепт называет внешний плагин; `--list-plugins` печатает список identity (`vendor \| name \| format`) без сессии | `d42eeee`, `eadf6fb` |
| **C10** | встроенные эффекты Tracktion (`BuiltinEffects.h`) | 8 типов со стабильными id: `reverb`, `delay`, `chorus`, `phaser`, `eq` (4 полосы), `compressor`, `lowpass`, `pitchshift`; `ir` выкинут (не зарегистрирован в пине); каждый id проверяется тестом на вставку | `d79427d`, `a982e20` |
| **C11** | `automation[]` + `Session::setTrackVolumeAutomation` / `clearTrackVolumeAutomation` / `getTrackVolumeAutomation` | кривая громкости трека: одна транзакция undo на кривую, точки через `decibelsToVolumeFaderPosition`; повторная запись для того же `trackIndex` заменяет кривую | `75c4bae` |
| **C12** | `EditActionLock.h` (`editlock::lockedPanels`, `anyExportBusy()`) | пока любой офлайн-рендер владеет Edit — действия/хоткеи/транспорт отказывают, 5 панелей (Inputs/Tracks, Markup, piano-roll, routing, plugins) блокируются; второй рендер не стартует; таймаут одного региона не роняет остальные и ничего не пишет | `bd8bb3b`, `bfb5648`, `eadf6fb` |

**Схема рецепта v1** (строгий парсер: неизвестный ключ — ошибка; `version` = 1; номера треков
**1-based**, в диапазоне `1..getNumAudioTracks()`; `gainDb`/`masterGainDb`/`returnGainDb` −60…+12,
`levelDb` −100…+12, `pan` −1…+1, automation `db` −60…+12, `curve` −1…+1; `true`/`"0"`/`null` не
числа; валидация **до** первой мутации; идемпотентность — шина ищется по имени, уже вставленный
плагин не дублируется; отсутствующий обязательный плагин → не записано ничего):

```json
{
  "version": 1,
  "masterGainDb": -9.4,
  "tracks":  [ { "index": 6, "gainDb": 0.5, "pan": 0.0, "mute": false, "solo": false } ],
  "buses":   [ { "name": "Reverb", "returnGainDb": -6.0,
                 "plugins": [ { "vendor": "Michael Willis and Rob vd Berg",
                                "name": "Dragonfly Hall Reverb", "optional": false } ] } ],
  "sends":   [ { "trackIndex": 6, "bus": "Reverb", "levelDb": -6.0, "enabled": true } ],
  "plugins": [ { "trackIndex": 6, "builtin": "eq",
                 "params": { "Low-pass freq": 100.0, "Low-pass gain": -4.0 } } ],
  "automation": [ { "trackIndex": 6,
                    "points": [ { "time": 2282.046, "db": 6.5, "curve": 0.0 } ] } ]
}
```

> ⚠️ Пример **иллюстративный** (не сохранённый файл): `builtin` — один из восьми id, `params` —
> объект `{ "id-или-имя": число }` в единицах параметра (у `4bandEq` усиление — в дБ; id полок
> названы `Low-pass …`/`High-pass …`, отображаемые имена — `Low-shelf …`/`High-shelf …`);
> `vendor`/`name` внешнего плагина — ровно из `--list-plugins`. Рецепты самого `concert-2026-12-12`
> — во временном каталоге `$TMPDIR/mix-analysis/` (см. §6.2), не в сессии; итог живёт в
> `studio/session.tracktionedit`.

**Тесты** — в существующих бинарях: `mix recipe: the v1 parser is strict about versions, ranges and
typos`, `mix recipe: only a recipe that names a plugin needs the scan`, `mix recipe: a JSON recipe
applies, repeats without duplicates and spares raw/`, `mix recipe: a required plugin that is missing
writes NOTHING`, `mix recipe: the scan runs only when the recipe names a plugin`, `built-in effects: a
recipe inserts, configures and never duplicates them`, `mix recipe: track volume automation applies,
repeats and survives a reopen`, `region export: the marked regions render into the output folder only`,
`region export: a timed-out render fails alone and writes nothing`, `region export: the Markup panel
refuses while another export owns the Edit`, `edit lock: any render — including a region render — locks
the Edit`, `edit lock: every panel that writes to the Edit is on the lock list` [файл]. Новых CTest нет
(`grep -c add_test CMakeLists.txt` = 12).

**Ограничения (проверено в коде):**
- `solo` в офлайн-рендере **намеренно отключается** (`soloBypassForRender`) — для замеров только `mute`.
- Автоматизация выше **+6 дБ** звучит как +6 дБ: схема принимает до +12, но кривая ведёт параметр
  фейдера `0…1`, а `volumeFaderPositionToDB(1.0) == +6 дБ`.
- Дубли `trackIndex` в `automation[]` — **последняя запись побеждает**.
- Мастер-лимитер в офлайн-рендер **не попадает** (by design, FR-LIM): потолок задаёт `masterGainDb`.
- Headless-экспорта стемов и стемов по регионам **нет** (`StemsExport` — только GUI).
- В Tracktion `4bandEq` — это low shelf + 2 пика + high shelf (**HPF нет**; в id параметров полки
  названы `Low-pass …`/`High-pass …`), а `compressor` хранит `threshold` **линейным усилением**
  (`0.01…1`) и `ratio` **обратной величиной** (`0…0.95`, показывается `1/value : 1`) — сырые значения
  в UI/агенте не читать как дБ/«N:1».

### 6.2 `concert-2026-12-12` — что сделано (2026-12-14)

Боевая сессия `~/concerts/concert-2026-12-12` (11 каналов, 3:30:49 — §3). Сводка по диску:

| Артефакт | Что там | Файл |
|----------|---------|------|
| Разметка | `studio/notes.json` — **8 регионов** (`Группа 1 - песня 1…3`, `Aftershock - песня 2…6`), `importMarkers: []`, `markersWrittenAt 2026-12-14T20:20:05Z`; файл 13.1 K, mtime 23:20 | [файл] |
| Сессия | `studio/session.tracktionedit` (39.0 K, mtime 23:20): 11 входных треков + шина `Reverb` (`rrsCueReturn`, `rrsCueBus=0`); `rrsMasterGainDb = -9.4`; на мастере `rrsMonitorLimiter` (вкл, потолок −1.0) — в рендер не идёт | [файл] |
| Нарезка | `studio/songs/` — **8 папок** (`01_Группа_1_-_песня_1` … `08_Aftershock_-_песня_6`), **64 стема** (8 каналов × 8 песен), моно **24 бит / 48 кГц**, **2.6 ГБ**, `index.csv` (`song, source, file, seconds`) | [файл] |
| Прослушивание | `studio/Renders/listen/` — **8 WAV** (стерео 24/48), перезаписываются каждым раундом (в папке только последние 8, промежуточных версий нет); рабочие файлы сведения — в `$TMPDIR/mix-analysis/` (временный каталог ОС: 147 файлов рецептов/замеров; при необходимости сохранить — скопировать в `studio/`) | [файл] |
| Рецепты финала | `$TMPDIR/mix-analysis/`: `v4-01..03` (+ `tmp4-v4fin-*`) — Группа 1; `v6-04..08` (+ `tmp6-v6fin-*`) — Aftershock; калибровки `tmp*-cal-*--12.0`; скрипты `gen_recipes.py`, `measure.py`, `measure_dir.py`; `levels.csv`, `final-report.csv` | [файл] |
| Бэкап | `studio.bak-20261214-154338/` — копия `studio/` (`notes.json` + `session.tracktionedit`, 56 K). `studio/` целиком — 3.3 ГБ | [файл] |

**Как сводилось** (по отчёту сведения + сверка с сохранённой сессией):

- Значимые каналы для микса — **1–8** (`bd, dro, tom1, tom2, hat, mic, git, bass`); каналы 9–11
  (`aux_l`, `aux_r`, `efir_mic`) в миксе **замьючены** (`mute="1"` в сессии — подтверждено; см. ниже
  про «цифровую тишину»). `studio/songs` содержит только 1–8.
- Панорама (в сессии точно): `tom1` −0.30, `tom2` +0.30, `hat` +0.20, `git` −0.40; `bd, dro, mic,
  bass` — центр [файл].
- **Реверб** — шина `Reverb` на `Dragonfly Hall Reverb` VST3 (`/Library/Audio/Plug-Ins/VST3/
  DragonflyHallReverb.vst3`, издатель «Michael Willis and Rob vd Berg»; версия v3.2.10 и GPLv3 — по
  отчёту, в бандле не проверялись), return **−6 дБ**; посылы (в сессии): `mic` −6, `dro` −14,
  `git` −14, `tom1`/`tom2` −20 дБ; у `bd`, `hat`, `bass` посыла нет [файл].
- На треках — встроенные `4bandEq` + `compressor` (у `hat` только EQ), значения лежат в сессии
  сырыми параметрами Tracktion (напр. `mic`: EQ 100 Гц −4 дБ, 320 Гц −2 дБ, 3 кГц +1.5 дБ; комп
  порог `0.22` = −13.1 дБ, ratio `0.33` ≈ 3:1, attack 15 мс, release 150 мс) [файл].
- **Правки по замечаниям владельца** [отчёт; сверено с рецептами]: Aftershock — бочка −2 дБ и
  «жирнее» (полка +5 дБ @ 80 Гц, −1 дБ @ 4 кГц, комп 2:1 / 25 мс), гитара −2 дБ, бас −2 дБ;
  Группа 1 — вокал −3 дБ относительно первой версии, реверб больше (посыл −4, return −4 — так в
  `v4-*`; у Aftershock в `v6-*` return −6).
- **Финал по песням** — рецепты в `$TMPDIR/mix-analysis/` (калибровочный проход `tmp*-cal-*--12.0`
  с мастером −12.0 дБ, затем финальный `tmp*-fin-*--<master>`; последний применённый —
  `tmp6-v6fin-08_aft_p6--9.4.json`, мастер −9.4 совпадает с `rrsMasterGainDb` в сессии):

  | Песня | Рецепт | Мастер, дБ | return / посыл вокала, дБ | Вокал (трек 6) |
  |-------|--------|-----------|-----------------------------|----------------|
  | 01 Группа 1 — песня 1 | `v4-01` | −7.3 | −4 / −4 | фейдер +0.3 |
  | 02 Группа 1 — песня 2 | `v4-02` | −8.4 | −4 / −4 | фейдер +0.3 |
  | 03 Группа 1 — песня 3 | `v4-03` | −8.6 | −4 / −4 | фейдер +0.3 |
  | 04 Aftershock — песня 2 | `v6-04` | −8.8 | −6 / −6 | фейдер +0.5, кривая: одна точка `+0.5` |
  | 05 Aftershock — песня 3 | `v6-05` | −9.3 | −6 / −6 | то же |
  | 06 Aftershock — песня 4 | `v6-06` | −8.4 | −6 / −6 | то же |
  | 07 Aftershock — песня 5 | `v6-07` | −9.6 | −6 / −6 | **рейд**: 2282.046 → +6.5, 2302.046 → +6.5, 2317.046 → +10.5, 2340.046 → +10.5, 2352.046 → +7.5, 2370.046 → +6.5, 2375.046 → +0.5, 2684.056 → +0.5 (все `curve=0`) |
  | 08 Aftershock — песня 6 | `v6-08` | −9.4 | −6 / −6 | одна точка `+0.5` |

  Гейны треков (финал): Aftershock (v6) — `bd` +6.9, `dro` +1.1, `tom1` +2.0, `tom2` −2.0, `hat`
  −3.2, `mic` +0.5, `git` −0.2, `bass` −5.0; Группа 1 (v4) — `bd` +1.5, `dro` +3.7, `tom1` +0.5,
  `tom2` −4.6, `hat` −2.8, `mic` +0.3, `git` −0.9, `bass` −12.4 (песня 1) / −3.4 (песни 2, 3); 9–11 —
  `mute: true`. EQ/комп — в `plugins` каждого рецепта (`eq`/`compressor`; напр. `mic` — 100 Гц −4 дБ,
  320 Гц −2 дБ, 3 кГц +1.5 дБ; комп `threshold` 0.22, `ratio` 0.33, attack 15 мс, release 150 мс)
  [файл]. Ранние итерации — там же: `mix-g1.json`, `mix-aft.json`, `v2-*`, `v3-*`, `v5-07.json`.
- **Кривая вокала Aftershock №5** — в `v6-07.json` (8 точек выше); в `v6-04..06`/`v6-08` — одна точка
  `+0.5 дБ` (`t=0`). Поэтому **в сохранённой сессии сейчас одна точка** (`t=0`, v=0.7596 → +0.5 дБ):
  последним применён рецепт песни 08. Для повтора №5 брать кривую из `v6-07.json`, не из `.tracktionedit`.

**Замеры финальных файлов** (`ffmpeg -filter_complex ebur128=peak=true`, локально, macOS):

| Файл (`studio/Renders/listen/`) | I, LUFS | TP, dBFS |
|----------------------------------|---------|----------|
| `01_g1_p1_Группа_1_-_песня_1.wav` | −20.3 | −1.0 |
| `02_g1_p2_Группа_1_-_песня_2.wav` | −18.9 | −1.0 |
| `03_g1_p3_Группа_1_-_песня_3.wav` | −20.2 | −1.0 |
| `04_aft_p2_Aftershock_-_песня_2.wav` | −21.5 | −1.0 |
| `05_aft_p3_Aftershock_-_песня_3.wav` | −22.1 | −1.0 |
| `06_aft_p4_Aftershock_-_песня_4.wav` | −22.2 | −1.0 |
| `07_aft_p5_Aftershock_-_песня_5.wav` | −22.9 | −1.0 |
| `08_aft_p6_Aftershock_-_песня_6.wav` | −22.6 | −1.0 |

Все — TP **−1.0 dBTP**; громкость **−18.9…−22.9 LUFS** (до цели R6 −13.5 LUFS не дожата — это и есть
задача R6-2). В отчёте сведения по 02/03 стояли −19.0/−20.3 (расхождение ≤0.1 LU — метры/округление).
Имена файлов содержат префиксы `g1_p1_`/`aft_p2_`, которых нет в текущих метках (`Группа 1 - песня 1`);
похоже, метки были с префиксом на момент рендера (правило `NN_<label>.wav`), при повторе проверить.

**Замеры исходников** (`audiofiles/*.wav`, `ebur128=peak=true`, полный файл):

- True peak **> 0 dBFS** — клиппинг в исходниках: `hat` **+1.1**, `tom1` **+0.8**, `bass` **+0.7**,
  `dro` +0.5, `bd` +0.4, `tom2` +0.4 dBTP (у `mic` −1.1, `git` −5.3). Из-за клиппинга бас «похрипывает»
  [отчёт + замер]. В отчёте сведения были указаны 5 каналов без `dro` и `tom2` +0.2 — мелкое
  расхождение метра.
- Каналы **9–11 не тишина**: RMS −26.3 (`aux_l`), −22.0 (`aux_r`), −38.6 (`efir_mic`) дБ, sample peak
  0.0 dBFS (`volumedetect`/`astats`). Отчёт сведения называл их «цифровая тишина / −inf» — **на диске
  это не подтверждается**; в миксе они именно замьючены.
- Integrated по каналам 1–8 (для ориентира): `bass` −20.4, `dro` −22.4, `tom2` −22.7, `git` −23.5,
  `mic` −23.7, `hat` −25.1, `tom1` −26.3, `bd` −31.3 LUFS [замер].

### 6.3 Что осталось из «звука» и что дальше

- **Звук:** **declip** баса/хэта/томов; **HPF** (у встроенного EQ нет); **гейт** томов/барабанов
  (в Tracktion нет); авто-подрезка итераций — вручную.
- **R6 (громкость/мастер):** LUFS/TP-метр, **лимитер в офлайн-рендере** (сейчас bypass by design),
  нормализация **−13.5 LUFS / −1.0 dBTP** (сейчас −19…−23 при TP −1.0), sidecar-отчёт, A/B против `cm`.
- **GUI:** FX-цепочка и редактор параметров в дБ/«N:1», подсказки-«нормы» (`EffectGuidance`), посылы/
  шины/return в микшере, мастер-секция, Export/Import `mix.json`, кривая автоматизации.
- **Агент:** раннер (панель «Assistant» + `--agent`), инструменты-allowlist, `docs/MIXING_GUIDE.md`,
  `approve` человека перед рендером.
- **Headless:** экспорт стемов (и по регионам).

### 6.4 Чего нет (не выдавать за готовое)

| ID | Не реализовано |
|----|----------------|
| `FR-MM-9` | LUFS (integrated/short-term) и true-peak на мастере — в `CompactMeters.cpp:218` только зарезервированное место под «LUFS» |
| `FR-MM-10` | нормализация рендера: `shouldNormaliseByLUFS`, **−13.5 LUFS / −1.0 dBTP** (дефолт), override на сессию/рендер |
| `FR-MM-11` | A/B с эталоном (`cm`-мастер как референс-трек, переключение на согласованной громкости) |
| `FR-MM-8` | UI мастер-цепочки: `PluginBrowser` целится **только в треки** (`getNumAudioTracks`, цели «Master» нет) |
| `FR-MM-6` | автоматизация фейдера/пана (R5): **частично** — только громкость трека, API + рецепт (`75c4bae`), без пана, режимов и UI; **P2-1a automation core доставлено merge `f95bbd2`** (`feat/p2-1a-automation-core`: `8e5cad0` + фикс `b8fd611`; ревью `approve with comments` на `b8fd611`; гейт 2 на `b8fd611` 12/12 `361.49 s`/`413.34 s`): track pan, master volume/pan, linked-pair (API) — §7.17; режимы/write-on-move — 1b, lane UI — 1d, рецепт v4 — 1c; install новой сборки — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance |
| `FR-MM-4` | регион как scope (R4-5) — см. §5 «вне scope» |

Открытая неясность по `FR-MM-12`: прогресс и Cancel **есть у стемов** (`MainComponent.cpp:2117`,
`2126`), у одиночного экспорта сессии/региона — только `getProgress()`/`cancel()` в API и `cancel()`
на закрытии; регион-экспорт (`--export-regions`) идёт синхронно и от прогресса/Cancel отказался; полную
поверхность (прогресс + отмена) проверить и закрыть при R6.

Уточнение по метрам (`FR-MM-7`) — **два разных места**, не путать: стрипы микшера дают реальные
L/R (`MixerPanel.cpp:225`), а большая правая панель сводит мастер в один бар `max(L, R)`
(`MeterPanel.cpp:133`). `EPIC9_GAPS.md` §4.1 п.2 описывает именно панель; при работе над `FR-MM-7`
уточнять формулировку требования, а не считать его закрытым целиком.

- **`cm master`/`cm mix` — только эталон для A/B**, не рабочий инструмент (D26). Готовый референс:
  `~/concerts/projects/lissa-day-041226/report/master.json` — target −13.5 LUFS / −1.0 dBTP,
  трек «Нико - трек 1» после мастеринга **−13.6 LUFS**, verified TP **−1.93 dBTP**, gain +7.5 дБ [файл].
- **Требует замера:** экспорт 3.5-часовой сессии (12 649.79 s × 11 треков) — время, RSS, отсутствие
  дропов. Цифр нет ни в коде, ни в отчётах; замер — отдельная задача приёмки R6.
- **Диск:** `audiofiles/` `concert-2026-12-12` занимает **97.51 GB при логических 20.04 GB** (5 файлов ~9.4–9.8×, §3; prealloc-хвост — план `EPIC9_GAPS.md` §4.2 п. 20). Место на диске планировать **по `du` / занятым блокам**, не по `record.json`. Оценка объёма рендеров (арифметика, не замер):
  стерео-микс 24/48 ≈ 1.04 GB/ч → ~3.6 GB на 3:30; стемы моно 24/48 ≈ 0.52 GB/ч на трек → ~20 GB
  на 11 треков. Место проверять **до** запуска рендера.

### 6.5 План: [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md)

Пакеты A (GUI: FX-цепочка, `EffectGuidance`, посылы/шины/return, мастер-секция, рецепт в GUI,
автоматизация, доп. DSP), B (R6: метр → нормализация → лимитер → отчёт/доставка), C (агент: внешняя
OpenAI-совместимая LLM / Ollama на Linux-боксе, раннер, allowlist инструментов, `MIXING_GUIDE.md`,
гарантии, риски). **ID требований не присвоены** — отдельный пакет в `STUDIO_SPEC.md` вместе с
текстом требований.

### 6.6 Что доставлено после сведения (2026-12-15)

Пакеты поверх §6.1: подробности и должники — `EPIC9_GAPS.md` §5.4k, статусы требований —
`STUDIO_SPEC.md` **1.14.5**. Общий план (GUI / R6 / агент) — §6.5 и `PLAN_MIX_GUI_AGENT.md`.

| Пакет | Что | Коммиты |
|-------|-----|---------|
| **R6-рендер** | `WavExport::Mastering` → движковые `Renderer::Parameters` (`shouldNormaliseByLUFS`, `normaliseToLevelDb` −13.5, `limitTruePeak`, `truePeakCeilingDb` −1.0, `ditheringEnabled`); `limitTruePeak` = hold-back усиления, не лимитер; отчёт `<name>.report.json` (`measured` от `te::LoudnessMeter`: integrated LUFS / TP / sample peak / duration, `targets`, `masterChain` без `rrsMonitorLimiter`/`level`, `utcDate Z`, `scene`); CLI `--export-session <wav>`, `--normalise-lufs <x>`, `--true-peak <x>`, `--plain-render`, `--measure <file.wav>`; GUI-экспорт сессии/региона — mastering-дефолты; мастер-цепочка `insertMasterBuiltinPlugin` / `getMasterBuiltinPlugins` / `setMasterBuiltinPluginParameter` + `masterPlugins[]` в рецепте (вставка перед монитор-лимитером; FR-LIM-5 — лимитер в офлайн-рендер не попадает, доказано тестами) | `adb74ea`, `8ea9a25` |
| **Мультитрек/стемы по региону/диапазону** | `--export-multitrack <dir>` (побитовая нарезка исходников: int read/write, offset/гэпы/несколько клипов, 24 бит/частота источника, `NN_<trackName>.wav`; дефолт — все треки с wave-клипами, без MIDI/cue-return); `--export-stems <dir>` (`StemsExport::Range` в `RenderSpecification::time`, `--tracks 1,2,7`, `--include-master` по умолчанию off, прогресс, pre-master); общие `--region <index\|label>` / `--range <a:b>` (взаимоисключающие, pure `ExportSelection.h`), `--tracks`; GUI — меню строки региона (`Export mix` / `Export multitrack...` / `Export stems...`), FolderChooser + `LastDirectoryStore::exportStems`, `TrackSelectDialog` (чекбоксы, All/None), busy-локи; fix `PluginBrowser` (`Select a track first`, `statusNotice`, авто-выбор первого аудио-трека без MIDI/cue-return) | `b06c660`, `f3ea9fb` |
| **Сцены микса на регион** | сцена = `MixRecipe`-JSON на регион (по `markerId`) в Edit (свойство `rrsMixScenes`, undo-транзакция) + аудит `<studio>/mix/regions/<markerId>.json` (обратно не читается, D33); API `setMixScene` / `clearMixScene` / `getMixScenes` / `getMixSceneRecipeJson` / `captureMixStateAsRecipeJson` / `applyMixSceneToSession`; `scenes[]` в `--apply-mix` (сохраняются, базу не применяют); рендер `--export-regions` / `--export-stems --region` применяет сцену через RAII-снимок/откат, `--no-scenes`, `scene` в `.report.json`; меню региона в `Markup` (`Store current mix as scene`, `Apply scene`, `Clear scene`, `Copy scene`, `Paste scene here`, `Paste scene to same group` по префиксу label до `" - "` / `" — "`), бейдж scene; `captureMixStateAsRecipeJson` **не снимает** внешние hosted-плагины | `be29fa0`, `b22a2af` |
| **FX-панель + `EffectGuidance`** | `src/ui/FxPanel.{h,cpp}` — оверлей трека (FX-чип на стрипе `MixerPanel` / кнопка тулбара): цепи built-in + hosted, `Add built-in` / `Remove` / `Edit`, слайдеры в человеческих единицах с guidance-bar (typical-зона, красная вне, neutral-тик, reset/двойной клик, tooltip label + hint + typical + default + range); `src/ui/EffectGuidance.h` (pure: 8 типов, шкалы Linear/GainToDb/InverseRatio/Percent, typical/neutral в raw, fallback; диапазоны из живого `getBuiltinEffectParameters`); `Session::removeBuiltinPlugin` (undo), `setBuiltinPluginParameter` / `setMasterBuiltinPluginParameter` — одна undo-транзакция на изменение, drag-gesture (`beginBuiltinParameterGesture` / `joinGesture` / `endBuiltinParameterGesture`) = один undo + один save, `persist=false` уважается; `lockedPanels` = **6** (`fx`) | `dca0e55`, `3fd93f3` |

**Follow-up'ы ревью (не исправлено; полный список — `EPIC9_GAPS.md` §5.4k):**
- **R6:** `version` в `masterChain`; замер отчёта синхронный (~125× realtime → ~100 с на 3.5 ч сессии),
  просится фоновый поток; молчаливый пропуск отчёта при сбое замера; `--normalise-lufs` / `--true-peak`
  без рендер-флага игнорируются.
- **Экспорт:** `MultitrackExport` без блочного стриминга (срез трека целиком в памяти, ~2.4 GB моно за
  3.5 ч); `int`-счётчик > ~12.4 ч; `PluginBrowser` — `statusNotice.clear()` в `insertSelected` / open /
  remove / savePreset.
- **Сцены:** сироты сцен при удалении региона (id переиспользуются → новый регион может унаследовать
  сцену; чистить в `syncMixSceneAuditFiles`); структурные сцены не откатываются (bus/plugin остаётся
  после рендера, структурный шаг пишет проект при `persist=false`); paste-to-group = N undo-транзакций.
- **FX-панель:** Debug `jassertfalse` в `UndoManager::perform` при undo/redo built-in-параметра (Release
  корректен); undo-action адресует плагин по `(track, builtinIndex)`, не по `EditItemID`; мелочи
  (`begin` дважды без `end`, двойной refresh, −14 px на стрипе).

**Что ещё не сделано из плана (2026-12-15):** живой LUFS/TP-метр на мастере (FR-MST-1 partial) и A/B
против `cm` (FR-AB-1…5), GUI мастер-цепи, GUI посылов/шин, Export/Import `mix.json` в GUI, редактор
кривой автоматизации, HPF/gate/declip, агент, рекордер prealloc-tail (§7.4).

**Live-сцены, fader trim и релиз-рендер (2026-12-15, позже в тот же день).**
- **Live region scenes** (`58f0a49`, `ea6a72a`, merge `e354ccc`): `RegionSceneController` —
  режим «Scenes follow regions»: активный регион следует за плейхедом (`regionAt`, полуоткрытый
  `[start, end)`) или за кликом в `Markup`; при переключении предыдущие правки автосохраняются в
  сцену (если микс отличается от применённого), затем применяется сцена нового региона или
  захваченный **базовый микс**; правки автосохраняются через 800 мс debounce; удалённый регион не
  теряет live-состояние сцены, неизменённый микс не перезахватывается каждый тик.
- **Fader trims the track volume automation** (`e368593`, `bec17cf`, merge `5ef016a`):
  `Session::offsetTrackVolumeAutomation(trackIndex, deltaDb, error, persist)` сдвигает все точки
  кривой на один dB (в fader-position, −60…+12 дБ, время и форма сохраняются; одна undo-транзакция);
  drag фейдера при наличии кривой — **один жест** (`beginTrackVolumeAutomationGesture` на mouse-down,
  шаги без save/change message/`restartPlayback()`, `endTrackVolumeAutomationGesture` — один save на
  mouse-up; пустой жест ничего не пишет), работает во время playback; `persist=false` уважается
  clear/set/offset; `automation: [{trackIndex, points: []}]` = **снять** кривую.
- **Состояние концерта после GUI-прохода владельца:** сцены на 8 регионов (`studio/mix/regions/1..8.json`,
  Edit `rrsMixScenes`); **уровни выставлены в GUI (live scenes) — не затирать**; во всех восьми
  сценах `masterPlugins`: встроенный `compressor` (порог `0.3`, `ratio 0.5` = **2:1**, attack 20 мс,
  release 180 мс, output gain 3 дБ); сцены Группы 1 (1–3) несут `automation: [{trackIndex: 6,
  points: []}]` (снять кривую вокала); Aftershock 4–6 — по одной точке, 7–8 (песни 5 и 6) — по 8
  точек; `bd` очищен от лишних reverb/delay (в бэкапе `studio/session.tracktionedit.bak-before-scenes`
  — один `reverb` и один `delay`, в текущем Edit — ни одного); рядом лежит опциональный бэкап
  `studio.bak-20261215-164410` (16:26) и старый `studio.bak-20261214-154338`.
- **Релиз-рендер** (`studio/Renders/release/`, 21:38–21:41; `listen/` пуст — старые прослушивания
  убраны): 8 WAV 24/48 + `<name>.report.json` (R6-дефолты −13.5 / TP −1.0, `scene` 1–8 в отчёте,
  `masterChain: ['Compressor']`) + `mp3/` (MP3 320 + ID3 title/artist/album/track) + `checksums.txt`.
  Измерено (integrated LUFS): 01 −20.1, 02 −18.4, 03 −18.8, 04 −19.7, 05 −18.9, 06 −20.8, 07 −20.0,
  08 −19.2 (−18.4…−20.8); **TP −1.0 dBTP у всех**. **Известное ограничение:** true-peak движка —
  hold-back усиления, не brickwall-лимитер, поэтому −13.5 LUFS при TP −1.0 без лимитера недостижим;
  путь — лимитер (внешний VST или ffmpeg на доставке) — решается в `PLAN_MIX_GUI_AGENT.md` §5b (a).

**C1 пакета (a) — внешние плагины в сценах и рендерах (2026-12-16, `403a195`, `a0f95d0`, `2ad48e3`,
merge `4a82e98`).** `MixRecipe` **v2**: external-записи в `plugins[]` / `buses[].plugins[]` /
`masterPlugins[]` несут `ordinal` (0-based среди external своего scope) и `state` (канонический
base64, декодированный кэп **2 MiB**); `params` — только built-in; v1 строгий (external в
`masterPlugins[]`, `ordinal`/`state` запрещены). Writer пишет version 2 лишь при external со
`state` или явным `ordinal > 0`, иначе v1 — capture без external байт-в-байт прежний.
`captureMixStateAsRecipeJson` снимает external на треках/возвратах шин/мастере (`optional: true`),
пропускает state > 2 MiB и плагины с пустым vendor/name + warning, ошибку чтения state — warning
(новый `StringArray* warnings`; проброшен в `MarkerListPanel::storeCurrentMixAsScene`,
`RegionSceneController`, `RegionSceneExport::Outcome::warnings` / `RegionSceneGuard::prepare` и
`main.cpp`). Session API: `get/setExternalPluginState` (одна undo-транзакция, undo/redo возвращают
state, равные байты — no-op, `persist=false` ничего не пишет), `getMasterPlugins` /
`insertMasterPlugin` / `get/setMasterPluginState`. `MixRecipeApply`: фаза 1 read-only (missing
required → error до мутаций, optional → warning + пропуск state), фаза 2 — позиционная вставка по
`ordinal` (занятый слот → warning без дубля, дыра → clamp + warning), state с `persist=false`,
повтор идемпотентен. CLI: pre-scan для `--export-regions` / `--export-stems --region` при внешнем
плагине в сцене; `--apply-mix` принимает v1/v2. Ревью: `approve with comments` на `2ad48e3`;
гейт 2 — Release/ASan 12/12 на 105; локально unit 184 / 27 297. Подробности и ограничения —
`EPIC9_GAPS.md` §5.4m. **Состояние концерта:** 8 сцен `~/concerts/concert-2026-12-12/studio/mix/
regions/1..8.json` остались **v1** (ленивая миграция; `"version": 1` во всех восьми); «Dragonfly
Hall Reverb» на возврате `Reverb` попадёт в v2-сцену только при явном `Store current mix as scene`
/ новом capture; **релиз-рендер не тронут**. **Позже:** C3 (объединённое окно FX) доставлен —
ниже; brickwall-лимитер / −13.5 LUFS — отдельный пакет.

**C2 пакета (a) — клип-плагины (2026-12-16, `4cad291`, `189fded`, `5f0e029`, `a70936e`, `f413652`,
merge `b6ed2b8`).** Hosted VST и studio built-in эффекты (`reverb`, `delay`, `chorus`, `phaser`,
`eq`, `compressor`, `lowpass`, `pitchshift`) живут на **собственном** списке клипа
(`AudioClipBase::pluginList`, `<PLUGIN>` внутри `<AUDIOCLIP>`), лимит `maxPluginsOnClip = 5`
суммарно; только `AudioClipBase` (не MIDI-клип), нативные `<EFFECTS>/<EFFECT>` не тронуты. Адресация
`clipId = itemID.toString()` (стабилен save/reopen/move/trim; split/duplicate/recreate — новый id;
перенос на другой трек меняет `(trackIndex, clipId)` → missing clip). Workaround движка:
`AudioClipBase::setParent()` сбрасывает `ownerTrack` списка в nullptr → движок считает список
мастер-списком (лимит 4); перед вставкой (после проверок) вызывается `list->setTrackAndClip(track,
clip)` (ownerTrack не персистится). Session API: `getClipId`/`findClipIndexById`,
`getClipPlugins`, `insertClipPlugin`, `insertClipPluginAtExternalOrdinal`, `removeClipPlugin`,
`get/setClipPluginState` (undo одной транзакцией по `EditItemID` клипа/плагина; state+programNum,
без `flushPluginStateToValueTree`; layout/changed-param — известное ограничение),
`showClipPluginEditor`, built-ins: `getClipBuiltinPlugins`, `insertClipBuiltinPlugin`,
`removeClipBuiltinPlugin`, `getClipBuiltinPluginParameters`, `setClipBuiltinPluginParameter` +
`begin/endClipBuiltinPluginParameterGesture` (undo по clipId+pluginId+paramID; drag = 1 undo+save),
`getClipPluginListSize`. `MixRecipe` v2 `clipPlugins[]`: `trackIndex` (1-based), `clipId` + либо
external (`vendor`+`name`, `ordinal`, `optional`, `state` cap 2 MiB), либо builtin (`builtin` +
`params`), mutual exclusion; v1 запрещает `clipPlugins`; `needsPluginScan` учитывает external
clip-плагины; writer пишет v2 при наличии `clipPlugins` и нормализует implicit `ordinal`. Capture:
детерминированный `clipPlugins[]` (трек → клипы по старту → builtin → external), `optional: true`
для обоих видов, warnings с контекстом `track N clip "<clipId>"`. `MixRecipeApply`: фаза 1
read-only (валидация, missing clip required/optional, missing plugin, **точная** симуляция capacity
по `getClipPluginListSize`: required вне лимита → error до мутаций, optional сверх лимита → warning
`is at the plugin limit (5); optional plugin skipped` + `capacitySkip`; phase-2 runtime guard);
фаза 2 вставки/параметры с `persist=false`, external позиционно по C1-сходимости. Сцены и
`--export-regions`/`--export-stems --region` работают через capture/apply (клип-плагины применяются
и откатываются); pre-scan `main.cpp` расширен на external `clipPlugins` (общий предикат в
`MixRecipe.h`; missing/MIDI пропускаются). Ревью: `approve with comments` на `5f0e029`, `approve` на
`f413652`; гейт 2 — Release 12/12 (306.0 s) и ASan 12/12 (346.1 s) на 105; локально unit 186 /
27 431, fast-set 3/3, integration `clip plugins*` 7/7 (575 assertions). **CI:** `workflow_dispatch`
на `main` запущен (run `49796371892`) — статус не записан. Подробности и ограничения —
`EPIC9_GAPS.md` §5.4n. **Состояние концерта:** сцены 1..8 остались **v1** (без `clipPlugins`),
рендер не тронут; клип-плагинов в концерте нет (11 `<AUDIOCLIP>`, 0 с `<PLUGIN>`).

**C3 пакета (a) — объединённое окно FX (2026-12-16, `60bf875`, `0917fb7`, merge `160867c`).**
`FxPanel` переписан: заголовок `FX - TRK n name` + `Track | Clip` + `clipBox` (только аудиоклипы
трека; MIDI disabled; имя + время) + счётчик `N/5`; левая колонка 260 px (цепь built-ins → external,
номера, бейджи `Built-in`/`VST`/`AU`/`LV2`/`Missing`); правая зона — слайдеры+guidance для
built-in (track/clip gesture API, drag = один undo+save), встроенный нативный редактор
(`Viewport` → `AudioProcessorEditor`, рамка 1 px/inset 8; fixed — по центру сверху + скролл,
resizable — в constrainer), состояние «отдельное окно» (`Bring to front` / `Embed`), «нет
редактора», ошибка + `Retry`, missing (Remove доступен), пусто, «нет аудиоклипов»; нижняя строка:
`builtinBox`, `Add built-in`, `Add plugin...` (встроенный модальный пикер: поиск, `Scan`, `Insert`/
`Cancel`, двойной клик, `Esc`, scrim; цель фиксируется при открытии), `Remove`, `Close`, status.
Лимит клипа 5 (`getClipPluginListSize`, `5/5`, Add disabled + tooltip); busy scrim/blocker при
офлайн-рендере (`editlock`, панель `fx`, фокус на blocker); resize 6 px край/12 px угол; `Esc` — в
хроме/пикере, не в редакторе; подсказки про VST («changes are saved … not undoable») и клип
(«applies only while it plays»); 200 мс poll состояния отдельного окна/исчезновения клипа;
`Undo: Cmd/Ctrl+Z` в статусе. `FxWindowModel.h` (pure): геометрия 1000×640 / min 840×560, clamp
к overlay reduced(20), ключи `ui.fxWindowWidth`/`ui.fxWindowHeight` (мусор → default), clip label
`M:SS.s-M:SS.s`, chain/бейджи, `EditorKey`, state-machine, правила enable/limit/picker, layout
editor host, title-row layout, ASCII-строки. `Session`: слот редактора
`acquireTrack/ClipPluginEditor`/`release…`/`is…WindowOpen`/`close…`/`bring…ToFront`/
`hasEmbeddedPluginEditor`/`isAudioClip`; `show*PluginEditor` сначала освобождает embedded;
release на removal/undo/redo/close/open/deleteClip/loop/stretch/remap/removeTrack/removeInstrument/
removeCueMix/`~Session`; `insertPlugin`/`removePlugin` — своя undo-транзакция; `PluginIdentity::format`.
`MainComponent`: `FxPanel{session, pluginHost}`, persist размера через `PropertiesFile`
(`applyLoadedUiState`/`persistUiState`/финал resize), clamp/центрирование, `setLocked(busy)`,
`resetForOpen` = всегда Track, следование за selectTrack/selectClip, скрытие при смене/закрытии
сессии, `keyPressed` не перехватывает клавиши при фокусе в embedded editor. `AudioEngine`:
`StudioUIBehaviour(headless)` → `HeadlessPluginWindow` для тестов/headless; приложение —
прежний `PluginEditorWindow`. Ревью: `changes requested` на `60bf875` (title-row overlap;
`removeCueMix` без release) → `approve with comments` на `0917fb7`; гейт 2 — Release 12/12
(307.90 s) и ASan 12/12 (347.06 s) на 105 (headless-интеграция без X прошла); локально unit 193 /
27 641, fast-set 3/3, integration `fx editor slot*`/`fx window*` 6/6 (162), регресс 23/23 (1295).
CI: run `49848620280` — **completed / success** (`ubuntu-24.04` completed/success,
`macos-latest` completed/success, `asan (linux)` completed/success; `publish GitHub Release`
skipped) [gh]. UX-спека — [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) (статус
обновлён, §1.4.1 — fixed-редактор центрируется по горизонтали сверху). Подробности и ограничения —
`EPIC9_GAPS.md` §5.4o; ручной чек-лист — [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md). **Состояние
концерта:** не тронуто (C3 — GUI/настройки приложения; сцены 1..8 остались v1, без `clipPlugins`,
релиз-рендер не тронут). **Артефакт C3 установлен** (2026-12-16, приложение после установки не
запускалось): `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — 14 514 040 B, mtime 19:44:41,
sha256 `a8588d7a…`, бинарь `/Applications/raw-radio-studio.app` sha256 `81ac5706…` (из кода
`160867c`); rollback — `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261216T164449Z/`;
статус **installed — awaiting owner acceptance** (`HANDOFF_MIX_MASTERING.md` §1).

**Финальный общий релиз `concert-2026-12-12` — 30 песен (2026-12-18).** `studio/Renders/release/`:
**30 WAV 24/48 stereo + 30 `.report.json` + `mp3/` (30×MP3 320 CBR 48k stereo, ID3v2.3) +
`checksums.txt` (60 строк, verify 60/60 OK)**. Группы: **NIDAVELLIR 01–03**, **Aftershock 04–08**
(ранее «Группа 1/Aftershock»; Doob-микс = **round10**, принят владельцем; Doob WAV/report с round10
не менялись, MP3 перетегированы tag-only), **ВОЛЕРУМ 09–18** (10 песен), **BLOOD DEALERS 19–30**
(12 песен). Файлы `NN_121226_Doob_<Band>_-_<Title>.wav` (Doob: `Morning` … `Army of Darkness`;
новые: `песня 1..N`); метки регионов `121226 Doob <Band> - <Title>` — **30 регионов + 8 точек =
38 маркеров** в live notes/session/templates. Измерено: все 30 **−13.50 LUFS** (report
−13.503…−13.496, ffmpeg ±0.01), WAV **TP ≤ −1.0** (−1.03…−3.78), MP3 TP −1.0…−3.6 (песни 20/22/24
ровно −1.0), flat 0, LRA Doob 2.4–6.4 / ВОЛЕРУМ 2.3–7.9 / BLOOD 3.3–7.0, баланс L/R ±0.7
(новые −0.21…+0.56); master chain всех 30 — `Compressor` + `AUPeakLimiter` (Apple). **Цель
−13.5 LUFS / TP −1 достигнута впервые** — за счёт external `AUPeakLimiter` Pre-Gain в сценах +
master-компрессор [файл: reports/measurements]. **ВОЛЕРУМ:** активна только стереопара
`aux_l/aux_r` (1–8/11 шум/тишина), R громче L на 3–5 дБ → per-song баланс-коррекция; pan
−1/+1, gain −6.0206 дБ; round2 — external `AUNBandEQ` на tracks 9/10 (base neutral, state в
сценах): +2.5 дБ @2.5 кГц (BW 1.0) и −1.5 дБ @350 Гц (BW 0.9); limiter Pre-Gain +12 (marker 17 =
`песня 3` +13). **Песня 9 (global 17) cut:** удалены кадры 446792..902093 (9.308–18.794 с от
начала региона; 10 мс equal-power, 480 кадров): 364.6097 → **355.124270833 s**, report
`edits`/duration/measured (`−13.501133 / TP −1.636884 / SP −3.466105`), границы региона
сохранены. **BLOOD DEALERS:** `aux_l/aux_r` без пригодных close-барабанов + drums 1–5:
`AUHipass` 35/100/70/400 Гц, builtin EQ срезы, компрессор 2:1 (hat без комп), pan
−0.3/+0.3/+0.2; round2 — aux −1.5 дБ относительно барабанов (`aux_l −7.5206`, `aux_r` = round1
−1.5) + `AUNBandEQ` −1.5 дБ @2.5 кГц; Pre-Gain: markers 27/28/30/32 +7, 31 +8, остальные +6.
**Артефакты/финалы:** `mix-work/new-bands/{ANALYSIS.md,DECISIONS.md,recipes,measurements,logs,au-states,tools,live-backup}`;
`new-bands/recipes/final.json` = `round2.json` (sha256 `9e8ce9a3…`, 22 сцены; round1 `f891626f…`),
`mix-work/recipes/final.json` = `round10.json` (sha `6e16e418…`), `mix-work/session.final.tracktionedit` —
старый Doob Edit; live studio == `new-bands/session.final.tracktionedit` (`39cf0408…`; base новых
групп + 22 сцены, 38 MARKERCLIP, 11 AUDIOCLIP), notes == `notes.final.json` (`f428ef51…`); старый
live Edit с Doob-сценами — `new-bands/live-backup/` (10/10 OK), старые Doob audit `1..8.json` —
`new-bands/legacy-doob-audit-regions/`; чистые шаблоны 38 маркеров
(`templates/session-clean.tracktionedit` sha `b3ab12e1…`, `notes-clean.json` sha `bd5b87e3…`,
`SHA256SUMS.txt` 4/4 OK), старые 14-маркерные — `*-doob14.*` (`440572f8…`/`aded6fc7…`); raw 14/14
OK, старые `studio.bak-*` не тронуты; бэкапы релиза — `$TMPDIR/release-before-*`. **Публикация:**
ID3 всех 30 — title/artist/album `121226 Doob`, genre `Rock`, date `2026-12-12`, track 1..30,
ID3v2.3, аудио-поток не менялся (tag-only); владелец принял звук и просит публикацию — релиз готов
к публикации. Подробности — `EPIC9_GAPS.md` §5.4p, [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md),
[`MIXING_GUIDE.md`](MIXING_GUIDE.md) §11.1; новые баги/находки — §7.7.

**Обновление состояния (2026-12-18, после P1 `e12d9f2` + round dynamics Aftershock):**

- **Live `studio/` — объединённый Edit:** base union **34 плагина** + **30 сцен v3 exact**
  (`pluginsExact:true`; Doob 1–8 с новыми правками владельца 4–8, ВОЛЕРУМ/BLOOD 9–30; new-bands
  сцены с `sends enabled:false` на Reverb T2/T3/T4/T6/T7); `--verify ok`, **38 маркеров**.
  `studio/session.tracktionedit` sha256 **`6a024dc9a35804573578dd9633a1a4c285502fdd4ca7e6d68976ab3f750496c1`**,
  `studio/notes.json` sha256 **`0e11f6a120efafcddd57e95b2f36b42940c6608f3765fde7c4b96d6404e581a5`**;
  `mix-work/recipes/final.json` = `final-merged.json` sha256
  **`1a583d36fe8892c8664c48fda5c25b54281d65ce7babebcaaaefefc960bd6e46`**; `mix/regions/` = 30 audit
  JSON v3. Бэкапы: `p1-owner-aftershock-backup/`, `p1-dynamics-backup/`,
  `mix-work/recipes/pre-dynamics-merged.json` [файл].
- **Aftershock 04–08 пересобраны ради динамики (round dynamics):** ослаблены трековые
  компрессоры — mic `thr 0.22→0.32`, `ratio 0.33→0.45`, `attack 15→25`; git `thr 0.30→0.36`,
  `ratio 0.60→0.68`, `attack 20→30`; bass `thr→0.36`, `ratio→0.60`, `attack 10→25`; мастер-компрессор
  `thr 0.30→0.38`, `ratio 0.50→0.60`, `output 2→0`; output gains: git/bass к 0 (R5 −2), mic T6
  подняты (R4 +6, R5/R6/R8 +8, R7 +2.5 — иначе сырой предел LRA ~3.2); `AUPeakLimiter` pre-gain
  сохранён; R1–R3 и NB 9–30 не тронуты. Итог release 04–08: LRA **5.4 / 5.8 / 5.7 / 7.2 / 5.4**,
  LUFS **−13.5** (07 −13.499999, 08 −13.49924), TP **−3.10 / −3.53 / −2.60 / −1.54 / −2.08**
  (MP3 TP −3.1/−3.6/−2.6/−1.4/−2.1), flat 0; **остальные 25 WAV/report/MP3 байт-в-байт не
  тронуты**; `checksums.txt` 60/60 OK sha256
  **`32d5e545cb7bf08013e51e0addd758872bdb9a69878aa041f9e44a9aebff0c6f`**; бэкап релиза до
  пересборки — `$TMPDIR/release-before-aftershock-dynamics-backup/`; measurements обновлены 04–08
  [файл: `measurements/release.csv`, `Renders/release/*.report.json` + отчёт].

**Итог концерта и очистка (2026-12-19):**

- **Релиз откопирован владельцем и удалён из студии:** `~/concerts/concert-2026-12-12/studio/Renders/`
  больше не существует; `studio.bak-*` и temp-артефакты удалены; освобождено ~**65.5 GiB** →
  **164 GiB free**; оставлено `studio/` **215M** (`notes.json` — 38 маркеров,
  `session.tracktionedit` — объединённый Edit, 30 сцен v3 exact merged Doob+ВОЛЕРУМ/BLOOD,
  `mix/` — 30 audit JSON, `mix-work/` — рецепты/знания/логи), `audiofiles/` **19G**,
  `record.json`/`journal.jsonl`/`report/`.
- **Live merged (итог):** 30 сцен v3 exact, NB sends disabled, `--verify ok`; текущие sha
  `session.tracktionedit` **`4773caac…`**, `notes.json` **`82246dc4…`** (на диске 2026-12-19) [файл].
- **Reclaim prealloc-хвоста:** проверен — хвоста нет (`st_blocks = 1.82G/файл`, over-allocation
  2 816 B/файл = округление APFS; sha всех 11 WAV after = before; `cm record verify` exit 0;
  `mix-work/reclaim/REPORT.md`, `SHA256SUMS` 15 строк).
- **`~/concerts/_acceptance`** почищен **687M → 80K** (оставлены `BASELINE_XR18.md`,
  `baseline-xr18-2026-12-06/`, `ROUTING_XR18.md`).
- **Aftershock 04–08 итог (round dynamics + owner balance):** comp outputs owner: mic +1.5…+2.07,
  git +2.2…+3.22, bass +2.44/+2.14/0/0; looser thr/ratio/attack; master comp thr .38 ratio .60
  out 0; LRA **2.9 / 2.2 / 2.7 / 7.2 / 3.6**, LUFS **−13.5**, TP **−2.1…−4.1** [отчёт; релиз
  у владельца].

## 7. Открытые пункты и долги

### 7.1 Миноры ревью `cda2405` (не блокеры, но закрыть)

| # | Находка | Проверено |
|---|---------|-----------|
| a | `MainComponent::commitClipDrag()` (`src/ui/MainComponent.cpp:3905`) снимает `dragWindowFrozen`/`dragWindowSpan`, но итоговое окно не усыновляется в `timelineView` → `refreshTimelineWindow()` восстановит вид из `timelineView`, и после move-драга с автоскроллом картинка может «отпрыгнуть» | код [файл] |
| b | Пан/зум во время тейка — тихий no-op: `timelineView` обновляется, но `timelineWindowTracker.updateWithWindow(isRecording=true, …)` держит окно по тейку; сообщения (как «follow: OFF») нет | код [файл] |
| c | Знак горизонтальной оси `Shift`+wheel на железе не проверен: `wheelPanSeconds()` (`src/ui/TimelineViewState.h:145`) кодирует `dx > 0` → позже, `dy > 0` → раньше | код [файл], поведение — приёмка |
| d | Комментарий `src/studio/TrackGainStagePlugin.cpp:124` («the old braces put this inside the branch») описывает **несуществовавший** баг: в `1950aaf` `publish(...)` уже стоял вне `if` (скобок у `if` не было вовсе; `cda2405` добавил только `{ }` вокруг `for`) → переписать формулировку; заявленная в сообщении «заморозка метра на 0 dB» этим изменением не объясняется — проверить, что регресс-тест действительно падает на коде до `cda2405` | `git show cda2405 -- src/studio/TrackGainStagePlugin.cpp` [git] |
| e | Нет гарда на call-site колеса: `MainComponent::mouseWheelMove` (`src/ui/MainComponent.cpp:4030`) проверяет модификатор, `edit != nullptr` и «над осью времени», но не состояние (piano roll/оверлеи) — сейчас совпадает, но хрупко | код [файл] |

### 7.2 Панель Inputs/Tracks и запись

- **P1/P2:** identity-реконсайл без ordinal fallback, **обязательный `engineItemID`**, volume/pan
  модели → движок, `InputSource::armed` (решение владельца) — `EPIC9_GAPS.md` §5.4i.
- **REC → take writer** (`FR-RTM-3`): `REC`-ячейки модель принимает и UI показывает, но рекордер
  пишет по `Arm` / `IN→TRK` — «один источник на канал, `post-trim`» пока контракт модели, не
  поведение рекордера.
- **S2** оверлей Monitor (немодальный) · **S3** общий уровень монитора · **S4** `Monitor on/off` +
  уровень в стрипе трека · **S5** вкладка `Routing` + переименование оверлея Epic 3 в `Outputs` ·
  **S6** пресеты + undo одним шагом.
- Мелкие follow-up'ы того же ревью (`EPIC9_GAPS.md` §5.4i): тест M1 проверяет adopt-ветку, а не
  prune→recreate; `applyInputTrackModelToEngine` не проверяет, что identity-цель — input-трек;
  M4/M7 без тестов; convert→restore теряет non-default sends (`TRK→MON`).

### 7.3 Разметка и эпики

- **ID требования присвоен: FR-CM-8** (`STUDIO_SPEC.md` §3.9.2, документ **1.14.3**) — «ID ещё нет»
  снято. Статус стадии — `EPIC9_GAPS.md` §5.4h.
- **Драг на линейке (`a90782e`, `a1e4077`, решение владельца 2026-12-14)** — часть FR-CM-8:
  флажок / границы и тело региона, один undo-шаг и одна запись на драг, `Esc` — отмена (§5.2, §5.3).
  **Не переоткрывать** вопрос «панель или линейка»: работают оба пути. Гейты: **`approve` на `a1e4077`**
  (⚠1/⚠3/⚠4 из ревью `a90782e` закрыты, ⚠2 — `Esc` оставляет шаг в redo-стеке — принято как известное
  поведение) и **гейт 2 12/12**; открыто — CI (гейт 4) и приёмка владельцем (§5.4, ручной чек-лист).
- **Follow-up ревью `110747d` (открыт):** `repairLegacyConcertInputs` правит только рейлы входов — не
  трогает routing-матрицу и не защищён на окно смены карты устройства (`EPIC9_GAPS.md` §5.4i).
- **N2 (docs) — закрыт этим пакетом:** headless-флаги авторства задокументированы (§5.3 и §11):
  `--open-project <dir> --add-marker <seconds>` / `--add-region <start:end>` — **только секунды**
  (грамматика панели `MM:SS` намеренно не используется), каждая — один вызов Session API и один
  undo-шаг, с `--verify` несовместимы (**exit 2**), мусорное значение — exit 2 **без открытия и
  записи** проекта; `--verify` размеченную сессию принимает (все *импортные* маркеры на месте, kind +
  границы ±1 кадр, подпись не сравнивается).
- **N1 (код, открыт):** ассерт `markersWrittenAt` должен быть независим от TZ — штамп пишется в
  настоящем UTC (`t − offset`, `7d2bf2a`), но тест, сверяющий его с локальным временем, на машине в
  другом поясе даст ложный красный. Не доки-правка.
- `hi-res` волна и глубина зума — `docs/EPIC8_GAPS.md`; снап/сетка — Epic 8 фаза 4.

### 7.4 Надёжность, экспорт, упаковка

- **Prealloc-хвост не освобождается** после записи (§3): на `concert-2026-12-12/audiofiles` занято
  **97.5 GB при логических 20.0 GB** — 5 файлов ~9.4–9.8× (`02_dro` 17.78, `03_tom1` 17.44, `05_hat`
  17.12, `09_aux_l` 17.12, `11_efir_mic` 17.12 GB; остальные 6 — 1.0×), данные целы
  (`cm-record verify` ok). План пакета — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4.2 п. 20 («Recorder
  prealloc tail release»), ближайшие работы — [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) §2a;
  до фикса место на диске планировать по `du`/занятым блокам, а не по `record.json`; one-off
  reclaim старых сессий — только с явного разрешения владельца (sha256 до/после + `cm-record verify`).
- `record.json` без `sha256` на GUI-пути записи (§3).
- **Soak-гейт D31 не пройден**: живые концерты пишутся `cm-record`, а не студией — протокол
  `docs/RECORDING_SOAK.md`, гейт 2 ч × 18 кан. и 3 ч × 32 кан. + `kill -9` drill; операторская
  памятка — `docs/RECORDING_CONCERT_RUNBOOK.md`.
- `packaging/macos/make-dmg.sh`: нет `--help`, версия берётся не из `Info.plist`; фактический вызов — `bash packaging/macos/make-dmg.sh <app-bundle> <version> <output-dir>` (напр. `bash packaging/macos/make-dmg.sh build-macos/raw_radio_studio_artefacts/Release/raw-radio-studio.app 0.1.3 dist`), без аргументов падает (usage: `<app-bundle> <version> <output-dir>`).
- Флейки: `playback_selftest` (integration) и `M2f` — известные, воспроизводятся не всегда.

### 7.5 Follow-up'ы прошлых ревью (не fixed)

**NEW-1…NEW-6** (видимость провала отложенного flush, тест no-op `onInputMon`, `hasWriteAccess()`
вместо `save()`, `saveAs()` без сброса флага, формулировка теста) — `EPIC9_GAPS.md` §5.4b
«Post-approve follow-ups». **N1–N7** — семь hygiene-миноров аудит-копии (`.bak`-политика,
асимметрия `writeStudioNotes`, косметика; нумерация ревьюера — в `EPIC9_GAPS.md` они идут без ID,
пунктами «R4b follow-ups») — там же. **D1–D4** (`db4e99b`: маркеры после `close()`, клик мимо
`isEnabled`, переключение только цвета вместо полного репейнта, показ хвоста вместо начала) —
§5.4b. **D3–D7** ревью гейтов хоткеев (`Cmd+Delete` на широком гейте, prune в концертной сессии
вне `studio/`, guard'ы без тестов, D6 — по вердикту ревью, `updateFrame` используется только
тестами) — §5.4i, без записи закрытыми не считать.

**C1 (2026-12-16, `EPIC9_GAPS.md` §5.4m, не fixed):** undo/redo восстанавливает state-chunk, но не
layout/changed-param маркеры; структурная вставка сцены (новый плагин) сохраняет проект даже при
`persist=false` и не откатывается RAII-снимком; дублированная `earlierSameIdentity`-логика в
`MixRecipeApply` и `main.cpp`; `RegionSceneController` notice может быть перебит; нет тестов
смешанных явных/неявных `ordinal` и round-trip `toJson` v2 с явным `ordinal` 0; `RegionExport`
warnings default; нестабильные байты `getStateInformation` у части VST → лишние undo/change
(гасится baseline после apply); рост сцен на base64 state до 2 MiB/плагин/сцена.

**C2 (2026-12-16, `EPIC9_GAPS.md` §5.4n, не fixed):** структурная вставка клип-плагина (новый
плагин) сохраняет проект даже при `persist=false` и не откатывается RAII-снимком; правки в нативном
редакторе не через undo (зафиксировано в C3); `showClipPluginEditor` без выделенного headless-теста
в C2 (покрыт C3-интеграцией через слот редактора); capacity-skip и неконтигуозные
`ordinal`-рецепты — только hand-written тесты; apply-warnings не доходят до live-scene UI
(`RegionSceneController`); формулировка phase-2 runtime-guard без «maximum»; дубль логики в
`planPlugin`; `clipId` не переживает split/duplicate/recreate и перенос клипа на другой трек
(missing clip → warning/skip, captured `optional: true`); клип-плагины только на `AudioClipBase`
(MIDI-клип не может); состояние клип-плагина в сцене растёт на base64 (до 2 MiB на плагин);
C1-миноры остаются.

**C3 (2026-12-16, `EPIC9_GAPS.md` §5.4o, не fixed):** GUI-визуал/ощущения (реальные VST/AU/LV2
редакторы, пикер-UI, focus/blocker, скролл/constrainer, resize) не покрыты автотестами — ручная
приёмка по `UX_FX_WINDOW.md` §5 (22 критерия); реальный `PluginEditorWindow` (кнопка закрытия,
moved/resized) не покрыт интеграционно (тесты идут через `HeadlessPluginWindow`); undo/redo
освобождает любой embedded-редактор безусловно (пересоздаётся); `missing → available` в `FxPanel`
срабатывает на ближайшем refresh (таймер не опрашивает missing-флаг); `removeCueMix` освобождает
embedded безусловно; `insertPluginInternal` вызывает `ensureTrackGainStagePlugins` по всем трекам
(чужие ленивые taps попали бы в транзакцию — низкий риск); `pickerTargetError` проверяет
`trackIndex`, не идентичность трека (экзотика); title tiny-row (узкое окно обрезает заголовок до
нуля); C1/C2-миноры остаются; brickwall-лимитер / −13.5 LUFS — отдельный пакет/решение.

### 7.6 Известные ограничения (проверено в коде, не переоткрывать)

`TRK→MON` не звучит (send-плагина нет) · дубль-тейк = побайтовая копия файла · RF64-writer для
merged > 4 GiB отсутствует (мультисегментный тейк выше ≈8.28 ч 24/48 моно вне контракта) ·
per-track routing на произвольные пары выходов XR18 — `later` · headless-тест `MON` ограничен
(`AudioEngine(false)`, alias-guard) · нет runtime-восстановления по журналу, `cm-record
verify|repair` не обёрнуты, `record.json` в CI со схемой не сверяется, 32-канальная запись не
замерена · внешний state плагина в сцене/рецепте — до 2 MiB base64 на плагин (сцена растёт);
нестабильные байты `getStateInformation` у части VST; undo/redo внешнего state не пишет
layout/changed-param маркеры (state-chunk — да); клип-плагины (C2) доставлены — hosted VST и
встроенные на `AudioClipBase::pluginList`, лимит 5, `clipPlugins[]` в MixRecipe v2, адресация по
`clipId` (split/duplicate/recreate/перенос на трек меняют адрес); объединённое окно FX (C3)
доставлено — Track/Clip, встроенный редактор VST и пикер, лимит 5, busy-lock, persist размера
только (позиция центрируется); правки в нативном редакторе не через undo; GUI внешней
мастер-цепи нет (FR-MM-8).

### 7.7 Баги и находки финального релиза (2026-12-18; статусы P0/P0.5/P1 обновлены 2026-12-18)

- **Headless reopen сохраняет external-плагины как missing/bypass:** при открытии проекта с уже
  записанными external-плагинами без скана плагин читается как missing и не звучит. Обход:
  применять рецепт и рендерить в одном процессе на свежем шаблоне (`--apply-mix` + `--export`) или
  выполнить скан. **Исправлено в P1 (`af4e2f8`, `76cf77b`):** headless reinit missing external
  после скана (`hasCompletedScan` early-return; заполненный known-list ≠ завершённый скан;
  `EPIC9_GAPS.md` §5.4s).
- **`--verify` падает на return-треке шины:** проверка `oneClipPerTrack`/tracks 12 считает
  return-трек каналом; для концерта с шиной/return-треком `--verify` даёт ложный отказ.
  **Исправлено в P1 (`af4e2f8`, `24e326e`):** multi-clip/return-aware verify (`everyChannelHasClips`,
  `returnTracks`; `relativeSources`/`noRelativeSources` — информативные) (`EPIC9_GAPS.md` §5.4s).
- **`remapConcertClipsToCanonical` схлопывает multi-clip:** при `clipsOnTrack.size() != 1` клипы
  пересоздаются одним с нуля (теряются split/duplicate/offset/fades/clip-плагины/`clipId`).
  **Исправлено в P1 (`af4e2f8`):** каждый клип обновляется in place, сохраняются
  split/dup/offset/fades/gain/pan/pitch/clip-плагины/`clipId` (`EPIC9_GAPS.md` §5.4s).
- **Clip-плагин `AUHipass` давал +6 дБ:** усиление/компенсация (в финальном релизе не
  используется); в P1 отдельно не менялось — остаётся известным ограничением.
- **`WavExport` дописывает RIFF в непустой WAV:** повторный рендер в существующий файл дописывает
  второй RIFF-заголовок; в релизе не рендерить в непустую папку/файл (бэкап + чистая папка).
  **Исправлено в P1 (`af4e2f8`):** рендер в temp-сосед + атомарная замена, при ошибке старый файл
  не портится (`EPIC9_GAPS.md` §5.4s).
- **`Scenes follow regions` не persist:** был рантайм-флаг (терялся после рестарта); **исправлено в P0-3** (`EPIC9_GAPS.md` §5.4q: `ui.scenesFollowRegions`, restore применяет сцену активного региона с `persist=false`).
- **Структурные плагины/шины — глобальные, сцены не откатывают структуру:** структурная вставка
  сцены сохраняет проект даже при `persist=false` и не откатывается снимком. **Исправлено в P1
  (`f2f8a80`, `76cf77b`):** точные структурные сцены (`pluginsExact:true`, удаление лишних/вставка
  недостающих, `ScopedWriteSuppression` — `persist=false` не пишет Edit, rollback guard'а,
  идемпотентность) (`EPIC9_GAPS.md` §5.4s).
- **macOS-редактор VST3/AU рисуется за границами Viewport:** нативные `NSView` не клипуются
  программным `Viewport`; **исправлено в P0-1** (fit-or-hide: редактор скрыт карточкой `Editor WxH
  does not fit`, `Open in window`; `EPIC9_GAPS.md` §5.4q).
- **Слайдеры built-in в окне FX показывали дефолтные значения до первого drag:** `ParamRow` не
  стартовал с `currentValue`, `rebuildParameters` не обновлял значения, матч шёл только по
  `paramID`, poll не видел transient scene apply (`persist=false`); undo выглядел как откат к
  чужому значению. **Исправлено в FX-фиксе** (`0d6f930`, merge `833cf2f`): старт с
  `currentValue` (`setRawValue` без уведомления + guard), ключ `paramID`/`name` (`matchesKey`),
  `updateParameterValues` по ключу, poll 5 Гц для видимого built-in FX (drag-строки
  пропускаются); тест `fx panel: built-in sliders show the live parameter values on open,
  refresh, scene switch and undo` (`EPIC9_GAPS.md` §5.4t).
- **Впереди (P2–P4 / P0.5b):** P0, P0.5, P1 и FX-фикс доставлены (`EPIC9_GAPS.md`
  §5.4q/§5.4r/§5.4s/§5.4t); **P3 доставлен частично** (`4bc00dc`, §5.4u: P3-1 шины/посылы/return,
  P3-2 мастер + live LUFS/TP, P3-3 `mix.json` Save/Load, P3-4 pure `SceneBadgeModel` + EN/RU-ключи);
  остаток P3 — P3-3 UI copy/paste/apply-to-scenes/кросс-трек, P3-4 отрисовка бейджей и статус
  apply-предупреждений, reorder треков/clip drag. Далее — P2 (автоматизация), P4 (R6/A-B/метры,
  VST-набор), **P0.5b** — перевод ошибок `src/studio` (разблокирован); `PluginBrowser`/`Routing`
  drag/resize — P3. Миноры C1/C2/C3/P0/P0.5/P1/FX-фикса/P3 остаются (§7.8–§7.12);
  brickwall-лимитер / −13.5 LUFS как отдельный пакет — цель −13.5 для этого концерта достигнута
  связкой `AUPeakLimiter` Pre-Gain + master-компрессор (`EPIC9_GAPS.md` §5.4p); релиз откопирован
  владельцем и удалён из студии (см. §6.6).

### 7.8 P0 — остаточные миноры ревью (2026-12-18, не fixed; follow-up)

- безусловный hide/show редактора при self-resize (перепроверка `editorBoundsFitViewport` есть;
  возможен лишний кадр скрытия/показа);
- клик по ребру окна без реального drag;
- `switchToRegion`-ретрай.
  (`PluginBrowser`/`Routing` drag/resize — P3; i18n EN/RU — P0.5; P1 — `PLAN_STUDIO_LEVEL.md`.)

### 7.9 P0.5 i18n — остаточные миноры ревью (2026-12-18, не fixed; follow-up)

- EN-строка `Exporting stems` в `MarkerListPanel` стала `Export stems` (нужен отдельный ключ
  `Marker_ExportingStemsTitle`);
- RU-терминология `Guide_Reverb_Mode`/hint (Freeze);
- `Inputs_GainsFormat` оставлен EN;
- слабый integration-тест настроек (отдельный `PropertiesFile`, не `MainComponent`-путь; вынести
  хелпер);
- дубль `PropertiesFile`/конструктора `LanguageSetting`;
- `applyPlaceholders` — последовательная замена (потенциальная повторная подстановка);
- `check_ui_ascii` мелочи: `raw == ""` мёртвая проверка, allowlist одиночных слов, brace-init не
  ловятся, allowlist пути — по суффиксу.

Ошибки движка `src/studio` остаются EN до **P0.5b** (после P1-2); живой переключатель языка без
рестарта не сделан (prompt о перезапуске); `PluginBrowser`/`Routing` drag/resize — P3;
P1 — `PLAN_STUDIO_LEVEL.md`.

### 7.10 P1 — остаточные миноры ревью (2026-12-18, не fixed; follow-up)

- `exact` sends / equal setters: возможен лишний change/undo-шаг при выставлении уже равного
  значения;
- остаточная очистка automation (residual automation cleanup);
- redo после rollback;
- autosave пропускается при активном monitoring bypass во время playback;
- `applyText` (текст/сообщение);
- INFO: `relativeSources` в verify-доках (информативное поле, не входит в `ok`).

Блокеров/мажоров на `24e326e` нет (ревью `approve`); UI-команды/пикер переноса настроек — P3-3
(ключи EN/RU добавлены в P3, UI-команды/wiring — остаток); `PluginBrowser`/`Routing` drag/resize —
P3; P2–P4 — `PLAN_STUDIO_LEVEL.md`.
FX-фикс `833cf2f` (`0d6f930`): follow-up-миноры ревью — §7.11.
P3 `4bc00dc`: follow-up-миноры ревью — §7.12.

### 7.11 FX-фикс (`833cf2f`) — остаточные миноры ревью (2026-12-18, не fixed; follow-up)

- `InverseRatio` ratio < 0.05: возможный clamp-loop;
- size-mismatch refresh;
- мёртвый `currentValue`;
- bypass poll;
- `valueFromText` double-convert;
- слайдерный тест/poll-бюджет.

Ревью `approve with comments` на `0d6f930`; блокеров/мажоров нет; `EPIC9_GAPS.md` §5.4t.

### 7.12 P3 (`4bc00dc`) — остаточные миноры ревью (2026-12-19, не fixed; follow-up)

- double-click send gesture;
- лишний dirty;
- return gain keyboard save;
- 17-й loudness при 16 legacy;
- reload recipe scan;
- `Bus N` нейтрально (название по умолчанию);
- и др. (follow-up раунда 1 → фикс `edfc364`, ревью `approve with comments`).

Остаток P3 (не входил в доставку): P3-3 UI copy/paste настроек/цепей, меню/диалог Apply to same
group/selected regions, кросс-трек live-paste; P3-4 отрисовка бейджей сцены в цепи и вывод
apply-предупреждений в статус; reorder треков/clip drag; docs MANUAL_TEST_C4/UX/SPEC — частично
закрыты этим docs-пакетом. `EPIC9_GAPS.md` §5.4u.

### 7.13 P3-3/P3-4 UI (`14d4f7c` + `0f4b37d`, merge `76cbf02`) — **delivered; `approve with comments` на `0f4b37d`**

- Ветка `feat/p3-3-p3-4-ui` (от `main` `77d15e5`): коммиты **`14d4f7c`** (P3-3/P3-4 UI) и фикс
  **`0f4b37d`** (`fix(ui): B1 scope-targeted paste, warning statuses, Markup dialog scope and scene
  indicators (P3 review)`) → **merge `76cbf02`** в `main` (`merge: P3 remainder — FX copy/paste
  settings and chains, apply to group/regions, scene badges and warnings`; `--no-ff --signoff`).
- Ревью: 1-й раунд `changes requested` (**B1** wrong-scope Clip/Master paste, **M1–M8**) → фикс
  `0f4b37d` → дельта-ревью **`approve with comments`** на `0f4b37d`.
- Локально (автор): fast-set 3/3, unit **216 / 82 768**, targeted integration **28/28 (1053)** на
  Mac, `check_ui_ascii.py --i18n` OK, `add_test = 12` (+4 integration, 3 обновлены); ревьюер: unit
  **216 / 82 768**, **8 новых ключей EN/RU**, **6 удалено**.
- Гейт 2: на `14d4f7c` — Release 12/12 (`331.46 s`), ASan 12/12 (`380.09 s`); на **`0f4b37d`** —
  Release **12/12** (`334.23 s`), ASan **12/12** (`384.92 s`) на 105. **P3 полностью закрыт.**
- Ключевые решения/отклонения: нижняя зона **124 px**; отдельная кнопка **`To track...`**
  (`Fx_TrackTransferMenu`) + меню (шеврона `▾` нет); пикеры/диалоги — модальные **top-level
  `juce::DialogWindow`** (`TrackPickDialog`, `RegionApplyDialog`); источник apply-диалога Markup —
  **текущий микс**; `addedWhileSceneActive` — через `RegionSceneController::hasUnsavedSceneEdits()`
  (fallback — сравнение с base); клипборд — snapshot recipe-JSON во владении `MainComponent`;
  **M-A** (пустая цепь как очистка) — follow-up. UX §8 синхронизирован с кодом
  (`docs/UX_FX_WINDOW.md`); ручная приёмка — `MANUAL_TEST_C4.md` §3a.
- **Открытые follow-up'ы P3-3/P3-4 UI (не блокеры, полный список — `EPIC9_GAPS.md` §5.4v):**
  **M-A** (Major) пустая цепь-очистка (`extractChain`/`collectChainChoices`/`applyChain*`); poll
  по `sceneDirtyProvider`; instrument-фильтр в `collectSettingsChoices`/`isInstrument` у
  `getMasterPlugins`; copy-warnings формулировка/`onNotice`; дубли capture-warnings; тест
  clipboard-clear в `MainComponent`; mid-step rollback тесты clip/master; external на bus/clip;
  `hasUnsavedSceneEdits` e2e; дублирование трёх settings-core/chain-planner; nit'ы
  (`trackIndex<=0` guard, комментарии, `notifyChanged` асимметрия).
- **P3 dmg/установка — выполнено devops (2026-12-19):** установлено `P3 (76cbf02) +
  concert-prep (4f71621)` (dmg sha256 `da877660…`, бинарь `1538df7d…`) — `installed — awaiting
  owner acceptance`; прежняя установленная сборка (бинарь `6d22210f…`; расхождение с
  задокументированной `9ba8bdde…`) — в rollback `Applications-raw-radio-studio.app.20261219T111459Z/`.

### 7.14 concert-prep — доставлено (`4f71621`); P5 — очередь (2026-12-19, вечер)

- **concert-prep — delivered в `main` merge `4f71621`** (`merge: concert-prep — concert session
  Open, 0.1 dB faders, mono input meters`; `--no-ff --signoff`): ветка `feat/concert-prep` от
  `main` `76cbf02` — **`d390741`** (`feat(ui): concert Open, 0.1 dB faders and mono meter
  (concert-prep)`) + фикс **`2caa5d0`** (`fix(studio): keep prepared Open session on device loss;
  wheel/save edge cases`). **Ревью:** `approve with comments` на `d390741` → фикс-раунд (Major
  `deviceLost` на idle-подготовленной сессии + 2 minor) → **`approve` на `2caa5d0`**. **Гейт 2 на
  `2caa5d0`:** Release **12/12** (`341.26 s`), ASan **12/12** (`390.72 s`) на 105. **Локально:**
  автор — fast-set 3/3, unit **219 / 83 231**, integration `concert Open*,concert recording*`
  **8/172**, `check_ui_ascii.py src --i18n` OK, `add_test=12` (на `d390741`: unit 219 / 83 191,
  `concert Open*` 2/46); ревьюер — integration `concert Open*` **4/4 (76 assertions)**.
  **Что доставлено:** **Open** (FR-CAP-28 — `[Open][Record][Cancel]`, подготовка
  `beginConcertRecording` без `session.record()`, статус `Main_ConcertSessionOpened`, старт
  транспортным Record; закрытие без записи → `record.json` `status: planned`, cm DATA-04;
  `cm import` → `recording-planned`; тейк с 0 кадрами → `failed`/`channel-error`), **фейдеры
  0.1 дБ** (FR-MX-9 — `FaderDragMath.h`, колесо 0.1 дБ за щелчок / тачпад ×8 accumulate, тонкий
  drag 0.1 дБ/px, debounced save 400 мс на burst, jump-to-click в микшере сохранён; Inputs
  `WheelSlider` без jump-to-click, sens 1000; `makeup` не тронут), **моно-VU** (FR-MET-1 —
  `MixerMeterModel::meterIsMono`: моно-вход/концертный канал одна колонка, stereo/multi/master
  две; дефект закрыт). **Открытые follow-up'ы (не блокеры):** `Enter`/`Esc` в
  `ConcertRecordDialog::keyPressed` при фокусе в `TextEditor` (JUCE потребляет Return/Esc —
  проверить/`KeyListener`); ранний транспортный Record после Open до
  `isConcertRecordingReady()` даёт «still initialising» (может понадобиться второе нажатие);
  `makeup` слайдер без wheel/шаг 0.5; `concertTakeStartedMs`/`concertLimitMinutes` фактически не
  читаются (nit); `InputsTracksPanel` destructor flush `save()` на закрытой сессии (nit).
  **Dmg/установка — выполнено devops (2026-12-19):** dmg `14 921 825 B`, mtime 14:14:51 MSK,
  sha256 `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220`; бинарь
  `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91` (32 201 984 B), `--version`
  0.1.3; установлено — **installed — awaiting owner acceptance** (GUI не запускался); прежняя
  установленная сборка (бинарь `6d22210f…`, факт vs ранее задокументированная `9ba8bdde…`) в
  rollback `Applications-raw-radio-studio.app.20261219T111459Z/`. Чек-лист —
  `MANUAL_TEST_CONCERT_PREP.md`; план — `PLAN_STUDIO_LEVEL.md` §4.5; статус — `EPIC9_GAPS.md`
  §5.4w.
- **P5 — стерео-спред/ширина (Haas / doubler / widener) + внешние/свои плагины (backlog,
  решение владельца 2026-12-19):** универсально для любого источника (трек/инструмент,
  группа/шина, return, мастер), параметры amount/delay/decay/mono compatibility + моно-проверка;
  пер-секционно — производная от P2-2 автоматизации/редактирования; внешний плагин из
  курируемого набора (кандидаты не утверждены без проверки) + свой плагин отдельным
  плагин-проектом (не бандлится, NFR-L-5); D34/FR-MM-17, NG9/FR-MM-2 уточнены, ADR 0006 planned;
  план — `PLAN_STUDIO_LEVEL.md` §5.5, гайд — `MIXING_GUIDE.md` §6.1; после основных работ.

### 7.15 concert-retake-collapse (`be13c87`, merge `061a89e`) — **delivered; ревью `approve with comments` на `be13c87` (блокеров нет)**

- Ветка `feat/concert-retake-collapse` @ `be13c87` (`feat: collapsible Inputs/Tracks panel and
  concert retake confirmation`), от `main` `f616862` (код `4f71621`) → **merge `061a89e`**
  (`merge: concert retake confirmation and collapsible Inputs/Tracks panel`; `--no-ff --signoff`).
  **Ревью:** `approve with comments` на `be13c87` (блокеров нет). **Гейт 2 на `be13c87`:**
  Release **12/12** (`350.12 s`), ASan **12/12** (`397.84 s`) на 105. **Dmg/установка новой
  сборки — DONE (devops, 2026-12-19):** dmg `134cceae…` (14 932 721 B, mtime 15:46:47 MSK),
  бинарь `4ce12769…` (30.7M) — **installed — awaiting owner acceptance**; rollback
  `…20261219T124659Z/` (бинарь `1538df7d…`).
- **FR-CAP-29 — retake финализированного концертного тейка:** транспортная Record (кнопка/`R`,
  `requestRecord()`) при `isConcertRecordingSession() && hasConcertTake()` показывает
  `AlertWindow::showOkCancelBox` (`Concert_RetakeTitle` `Start recording again?` / «Начать запись
  заново?», `Concert_RetakeBody` `Old clips will be overwritten.` / «Старые клипы будут
  перезаписаны.», `Common_Ok`/`Common_Cancel`). `Cancel` ничего не меняет; `OK` →
  `Session::retakeConcertRecording(error)`: предпроверки **до** удаления (устройство/каналы,
  `ConcertSessionPlan::fromRequest` по сохранённому `concertRequest`, `checkFreeSpace`,
  `root.hasWriteAccess()`), затем stop + `endConcertRecording()`, удаляются только свои
  артефакты (`record.json`, `journal.jsonl`, плановые `audiofiles/NN_<role>.wav`,
  `audiofiles/.take/`; чужие файлы сохраняются), `beginConcertRecording(storedRequest)` (новый
  Edit без клипов, курсор 0, треки/роли/арм/консоль, свежие `record.json`/`journal.jsonl`,
  `concertTakeFinalized=false`), старт через общий `startConcertTakeWhenReady(false)` (poll
  150×200 мс → `session.record()` → `Main_RecordingConcert`; таймаут `Main_TakeNotStarted`).
  `Open`-сессия и обычные студийные сессии — без диалога; hash-pass `ConcertRecording.cpp`
  проверяет `sessionId` актуального `record.json` перед перезаписью.
- **FR-MX-10 — сворачивание панели Inputs/Tracks:** шеврон в заголовке (`Inputs_CollapseTip` /
  `Inputs_ExpandTip`), свёрнутая — полоса **30 px** (`inputpanel::collapsedPanelHeight`; pure
  `inputsPanelHeight()` в `src/studio/InputTrackLayout.h`: expanded concert `min(preferred,
  max(80, bottom/2))`, studio `min(preferred, max(80, bottom − 120))`; collapsed 30 px без
  резерва 8 px), контролы/списки скрыты, 20 Гц-обновление строк пропускается; `ui.inputsCollapsed`
  (app `PropertiesFile`, default `false`); концертный и студийный режимы.
- **Тесты и числа (локально, `[прогон]`):** fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
  `add_test = 12`; unit `Inputs/Tracks bottom-panel height: expanded rules and collapsed header
  strip`, `ui text: concert retake and inputs collapse strings`; integration (targeted на 105):
  `concert retake*` **2 passed / 89 assertions**, `Inputs/Tracks panel: manual collapse*`
  **1 passed / 13 assertions** (новые кейсы: `Inputs/Tracks panel: manual collapse hides the
  lists and notifies`, `concert retake: replaces the finalized take in the same folder and keeps
  foreign files`, `concert retake: device loss refusal keeps the finalized take intact`).
- **Открытые риски/follow-up (не блокеры; ревью `approve with comments` на `be13c87`,
  блокеров нет):**
  - `startConcertTakeWhenReady` не проверяет `session.isRecording()` перед `session.record()`
    (после retake двойной Record в 200-мс окне до тика может вызвать `record()` дважды —
    дешёвый guard `if (session.isRecording()) return;`);
  - `ConcertRecording.cpp` hash-pass: узкое TOCTOU-окно между проверкой `sessionId` и
    атомарной записью `record.json` (follow-up: мьютекс/джойн hash-pass при retake);
  - `Session.h` комментарий «On any failure … old take/files stay untouched» верен только для
    префлайтов (после `endConcertRecording()` фаза необратима) — поправить формулировку;
  - `InputsTracksPanel`: `addInputButton`/`addTrackButton` явно скрывать в
    `applyCollapsedVisibility` (сейчас скрыты через viewport'ы);
  - тест-гэп: hash-pass `sessionId`-гард не покрыт тестом (`synchronousHashes=false` +
    устаревший проход); MainComponent `AlertWindow`/`requestRecord` автотестом не покрыт
    (ручная проверка);
  - Nit: `Concert_RetakeBody` EN `Old clips will be overwritten.` — фактически файлы тейка
    удаляются/заменяются (формулировка; оставить как решение владельца);
  - маркеры старого тейка в `studio/notes.json` перезаписываются пустым набором нового Edit —
    ожидаемо при замене тейка;
  - disk-guard нехватка места не сымитирована интеграционно (валидация до удаления через
    `plan.checkFreeSpace`; отказ по устройству покрыт);
  - редкий сбой удаления файла после `endConcertRecording` оставит сессию не-концертной
    (диск/write проверены заранее);
  - реальный `AlertWindow` в headless не автоматизирован — ручная проверка; ручной чек-лист —
    `MANUAL_TEST_CONCERT_PREP.md` §3a.
- **Dmg/установка hotfix-сборки — DONE (devops, 2026-12-20):** dmg `76a148de…` (14 936 030 B,
  mtime 21:52:15 MSK), бинарь `f1a69853…` (32 225 024 B, `--version` 0.1.3), quarantine снят, GUI
  не запускался — installed — awaiting owner acceptance; rollback `…20261220T185225Z/` =
  бинарь `4ce12769…`. Далее: P2-1a automation core доставлено merge `f95bbd2` (§7.17); следующие
  подпакеты — 1c → 1b → 1d → 1e → P2-2; приёмка владельцем установленной `5bec73a` (pending);
  затем P4 → P5 → P0.5b → R → агент; фикс macOS-раннера — после концерта отдельной строкой; open
  follow-up'ы — отдельной строкой.

### 7.16 2026-12-19 incident `concert-19-12-2026` — prealloc-tail, stopped-channel trim, rescue/full session, cleanup; **hotfix delivered (merge `5bec73a`, FR-CAP-30/31)**

- **Инструмент/сборка:** на момент инцидента установленная сборка — `061a89e` (`4ce12769…`, dmg
  `134cceae…`); после доставки hotfix установлена сборка `5bec73a` (`f1a69853…` 32 225 024 B,
  `--version` 0.1.3; dmg `76a148de…` 14 936 030 B, mtime 2026-12-20 21:52:15 MSK, verify VALID;
  installed — awaiting owner acceptance, GUI не запускался; rollback `…20261220T185225Z/` =
  `4ce12769…`).
- **Запись:** 19:00:??–22:19:25 (3:18:40–3:18:44), 13 каналов; в 20:42–20:48 владелец остановил
  4 канала: `04_tom2` (1:45:38) и неиспользованные `06_mic`/`07_git`/`08_bass` (файлы ~−110/−110/
  −92 dBFS, шумовой пол); 9 каналов (`01_bd,02_dro,03_tom1,05_tom3,09_aux_l,10_aux_r,11_hat_l,
  12_hat_r,13_efir_mic`) писались до Stop.
- **Баг prealloc (FR-CAP-30, open):** `ConcertRecorder::reserveFileSpace` (`ConcertRecording.cpp:305-340`)
  + рост (`grown = reservedBytes + 300 s`, `:1207-1234`): macOS `fcntl(F_PREALLOCATE)` +
  `F_PEOFPOSMODE` **добавляет `grown` поверх уже выделенного** → 13 каналов за ~2 ч накопили
  ~**170 GiB** хвоста при ~13 GB данных; диск 330–390 MiB free, HUD `LOW DISK`. Временное
  сдерживание оператора: `chmod 400` на `.take/*.wav` (блокирует `reserveFileSpace` open O_RDWR;
  движок пишет через открытые fd) + удаление APFS-клонов/guarded space; после Stop `finalize`
  освободил хвост (172 GiB free). Linux `fallocate(0, KEEP_SIZE, bytes)` не накапливает —
  проверить/покрыть тестом.
- **Остановка каналов (FR-CAP-31, open):** `finalize` выравнивает все каналы по самому короткому
  (`minTotal`, `trimWavInPlace` in-place truncate; `ConcertRecording.cpp:2062-2100, 2240+`) →
  официальная сессия `concert-19-12-2026` финализирована `status: completed`, 13 WAV ×
  **1:42:15** (294 478 672 кадра, 883 436 016 B; `take.trimmed` 278 008 832 кадра = **1:36:32**
  срезано с активных), `durationSec 6134.972`; `record.json`/`journal.jsonl`/`studio` сохранены
  (Edit при закрытии сохранён).
- **Rescue (APFS-клоны до Stop):** 9 активных каналов — 572 349 264 кадра = 11923.94 s =
  **3:18:43.94** (~2.9 с короче max raw 572 487 504); `04_tom2` 304 254 800 (6338.64 s),
  `06_mic` 294 541 136, `07_git` 294 478 672, `08_bass` 294 587 216.
- **Полная сессия `~/concerts/concert-19-12-2026-full/`** (собрана `python-audio-dev`): 10 каналов
  (`01_bd,02_dro,03_tom1,04_tom2` [304 254 800 + 268 094 464 нуля тишины до 572 349 264; до
  границы байт-в-байт], `05_tom3,06_aux_l,07_aux_r,08_hat_l,09_hat_r,10_efir_mic`), все WAV
  mono/48k/24-bit 572 349 264 кадра (1 717 048 576 B, dataOffset 784); `record.json` v3
  `completed` (новый sessionId, slug `concert-19-12-2026-full`, `files[]` sha256, `clips[]` 10,
  `durationSec 11923.943`), `degradedReason: null`; headless `--open-project
  ~/concerts/concert-19-12-2026-full --verify` → exit 0, `ok: true`, tracks 10, clips 10/10
  resolved, 1 warning (bare recording root). Оригиналы `concert-19-12-2026` и
  `concert-2026-12-12` не менялись (sha/mtime). `efir_mic` оставлен как канал (почти тишина;
  решение владельца — оставлен).
- **Очистка (2026-12-20):** удалены `_rescue_concert-19-12-2026-{2056,final-221922,live,live.new}`,
  `.DS_Store` в `concerts`, temp guard/watcher-скрипты, старые `$TMPDIR` probe-out/`r5-stem*`/
  `r6-pg-stems`/`raw-radio-studio`; освобождено ~4 GiB фактически (APFS-клоны делили экстенты);
  `~/concerts` **96G → 49G**, free **172 GiB**. Осталось: `concert-19-12-2026-full` 16G,
  `concert-19-12-2026` 11G (кандидат на удаление после решения владельца),
  `concert-2026-12-12` 19G (**не трогать**), `lissa-day-041226` 1.8G, `rap-061226-*` ~1.2G
  (старые тесты, кандидаты), `_acceptance` 80K, `projects`, `.record-studio`, `studio`, `_trash`.
- **Hotfix — доставлено в `main` merge `5bec73a`** (`merge: recorder hotfix — prealloc delta, tail
  reclaim, concert channel lock (FR-CAP-30/31)`; `--no-ff --signoff`), ветка `feat/recorder-hotfix`
  от `main` `2fa9068`: `d1a2588` + фикс `6de3bc3`. **Ревью:** дельта-ревью `approve with
  comments` на `6de3bc3` (блокеров/мажоров нет; Nit/Info + follow-up `setRoutingModel`/submix
  под lock). **Гейт 2 на `6de3bc3`:** Release **12/12** (`352.61 s`), ASan **12/12** (`401.86 s`)
  (первый ASan — stale `test_studio.cpp.o` со старым enum `Concert_ChannelLocked`, не код;
  после пересборки 12/12). **Dmg/установка новой сборки — DONE (devops, 2026-12-20):** dmg
  `76a148de…` (14 936 030 B, mtime 21:52:15 MSK, `hdiutil verify` VALID), бинарь `f1a69853…`
  (32 225 024 B, `--version` 0.1.3, `--version`/Info.plist 0.1.3, quarantine снят), GUI не
  запускался — installed — awaiting owner acceptance; rollback `…20261220T185225Z/` = `4ce12769…`.
  Сборка macOS `scripts/local-macos-build.sh --jobs 4`: configure 7 s, build 7 s (48 шагов),
  tests skipped, ccache 509/1003 (50.75 %), cache 0.7/5.0 GB. Детали реализации: FR-CAP-30 — prealloc delta
  (`reserveFileSpace(file, reservedBefore, deltaBytes)`: macOS `F_PREALLOCATE`+`F_PEOFPOSMODE`,
  `fst_length=delta`, `F_ALLOCATEALL`; Linux `fallocate(FALLOC_FL_KEEP_SIZE,0,reservedBefore+delta)`
  идемпотентный total; low-water `step/4` + top-up до `written+step` (5 мин);
  `reclaimFilePrealloc()` в `assembleChannel` — `ftruncate(size+1)`→`ftruncate(size)`, SHA не
  меняется; Windows no-op) + FR-CAP-31 — channel lock активного `concertRecorder`
  (`begin`/Open → finalize), `Session::isConcertChannelLocked()`/`concertChannelLockedMessage()`,
  guard'ы (`setInputTrackModel` diff enabled/armed/role/hardwareInput, add/remove input/track;
  `setTrackArmed(false)`, `setTrackInputMapping`, `removeInput`, `removeUnusedInputs`,
  `removeAudioTrack`, `addAudioTrack`, `createTrackFromInput`, `convertTrackToMidi`,
  `updateRoutingSend(REC)`); разрешены Stop/trim/mute/solo/pan/gain/markers/MON/MAIN/rename/model
  volume-pan; **undo/redo под lock (`6de3bc3`):** `Session::undo()/redo()` false + locked-ошибка
  (стек не тронут), `beginConcertRecording` → `clearUndoHistory()` + `beginNewTransaction()`,
  `MainComponent::undoEdit()/redoEdit()` → локализованный `Concert_ChannelLockedStatus`;
  `reclaimFilePrealloc` best-effort (сбой → warning, канал `completed`; fail-closed только при
  `size+1`); ключ `Concert_ChannelLockedStatus` (единственный; прежний заголовок удалён);
  файлы
  `src/studio/ConcertGuards.h`, `src/ui/SessionStatusText.h`. Замеры/тесты (автор): mac
  2×60 s `allocated 8 658 944` → после finalize `16 384`, Linux `16 384`; 2 ч симуляция — max
  хвост 15 мин/канал (13 каналов ≈ 1.569 GiB); unit 4× prealloc + `concert guards: lock
  lifetime…`; integration `concert recording: the channel lock…` 88 assertions, UI lock
  29 assertions (на `6de3bc3` channel-lock **108/108**, panel 29/29, unit prealloc/guard 5/183);
  Mac fast-set 3/3, `--i18n` OK, `add_test=12`; на `d1a2588` Linux 105 Release unit 226 / 83 969,
  `ctest -C Release` 12/12 (353.89 s); на `6de3bc3` Linux Release unit **227 / 83 921**; гейт 2
  на `6de3bc3` — Release 12/12 (`352.61 s`) + ASan 12/12 (`401.86 s`). **Follow-up:** `setRoutingModel` не
  блокируется (REC-ячейки — аудит; diff-guard при функциональном REC); `reclaim` `size→size+1→
  size`; полный integration на Mac невозможен. Детали — `EPIC9_GAPS.md` §5.4y,
  `PLAN_STUDIO_LEVEL.md` §2b, `STUDIO_SPEC.md` `[Unreleased]`, `RECORDING_CONCERT_RUNBOOK.md`
  §6.5, `MANUAL_TEST_CONCERT_PREP.md` §6.

### 7.17 2026-12-21 P2-1a automation core — **delivered (merge `f95bbd2`, FR-AUT-1/2/5/7 partial)**

- **Ветка/ревью/гейт/мерж:** `feat/p2-1a-automation-core` от `main` `2c21da3` — `8e5cad0`
  (`feat(studio): automation core — track pan, master volume/pan, linked-pair curves, master mute
  wins, orphan curve warning (P2-1a)`) + фикс `b8fd611` (`fix(studio): P2-1a review fixes —
  invertible pair pan, shift-space pair offset, static setter curve guards, pair member
  rejection`) → **merged `f95bbd2`** (`merge: P2-1a automation core — track pan, master volume/pan,
  linked-pair curves, master mute, orphan warning`; `--no-ff --signoff`). Дельта-ревью на
  `b8fd611` — **`approve with comments`** (блокеров/мажоров нет; minor follow-ups ниже). **Гейт 2
  на `b8fd611`:** Release **12/12** (`361.49 s`), ASan **12/12** (`413.34 s`) на 105 (гейт на
  `8e5cad0` до фикса: `359.71 s`/`410.05 s` — не канон). **Установка новой сборки — pending
  dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance** (`5bec73a` не менялась; приёмка `5bec73a` владельцем pending).
- **Что в ветке (FR-AUT-1/2/5/7 partial):** `src/studio/AutomationMap.h` (pure: `Parameter{Volume,
  Pan}`, `Point{timeSeconds,value,curve}`, `decibelsToFaderPosition`/`faderPositionToDecibels`
  бит-в-бит `AudioUtilities` (`volScaleFactor=20`), `valueToCurveValue`/`curveValueToValue`,
  `valueToNormalised`/`normalisedToValue`, `clampValue`/`clampCurve`, `validatePoints`,
  `pairPanBase`/`expandPairPan`/`collapsePairPan`); Session API `set/clear/offset/getTrackAutomation`
  (track volume/pan), `set/clear/offset/getMasterAutomation` (master volume/pan), `set/clear/offset/
  getPairAutomation` (linked pair: volume — одна dB-кривая у всех, pan — shift/balance
  `clamp(base_i + shift)`, collapse по ненасыщенному участнику, lead `leadTrackIndex`); legacy
  `*TrackVolumeAutomation` + gesture-методы — обёртки; generic API для участника пары отклоняется
  (`Track belongs to a linked pair; use the pair automation API.`), legacy volume участникам
  оставлен (конфликт рецепта закроет v4 в P2-1c); `setLinkGroupGainDb/Pan` при активной кривой —
  no-op; одна undo-транзакция на set/clear/offset (`Track pan automation`, `Clear track pan
  automation`, `Offset track pan automation`, `Master volume automation`, `Master pan automation`,
  `Pair volume automation`, `Pair pan automation`), `persist=false` — без записи; **master mute
  wins:** `masterMuted` (`idMasterGain`/`idMasterMuted`) — source of truth, `applyMasterGain` не
  пишет −100 dB; mute zeroing master-буфера в `MonitorLimiterPlugin` (`rrsMasterMuted`,
  `FloatVectorOperations::clear` до render/enabled, RT-safe) — monitoring и offline render;
  FR-LIM-5 не нарушен (без mute limiter/0 dBFS clamp по-прежнему bypass; mute и раньше попадал в
  render через −100 dB); `setMasterMute(true)` fail-closed (нет node → false +
  `Could not create the master mute node in the master chain.`, `masterMuted=false`);
  `syncMasterMuteToPlugin`/`loadMonitorLimiterState`; static setter guards (`setTrackPan`/
  `setMasterPan`/`setTrackGainDb` → `updateToFollowCurve(playhead)` без undo/save при
  `hasAutomationPoints()`); `MixRecipeApply` pre-pass пустых `automation[]` до `tracks[].gainDb`;
  orphan scan `warnAboutOrphanAutomationCurves()` в `createOrOpenEdit` → `warning: ignored orphan
  automation curve for missing parameter '<paramID>'` (не удаляет/не падает, ghost сохраняется);
  `refreshAutomationAfterUndoRedo()` в undo/redo (без stray explicit-value транзакции и потери
  redo).
- **Решения:** режим — **per-track** (`Track::automationMode`; volume и pan трека делят один; у
  мастера свой) — FR-AUT-3 уточнён в спеке, реализация P2-1b; рецепт **v4** — P2-1c
  (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`, pair по `pairId`); lane 64 px фикс,
  master-лейн, snap `ui.automationSnap` off/0.1/0.25/1 s — P2-1d; write-on-move/modes — P2-1b;
  P2-2 plugin-параметры — вне P2-1. Ключи `Auto_*` (`UX_AUTOMATION.md` §5) — все 39 в коде (4 из
  1b + 35 из 1d, доставлено `f52f156`).
- **Тесты/числа (автор, `[прогон]`):** unit **230 / 84 016** (`automation map: volume…`, `…pan…`,
  `…validation and linked-pair pan expansion…`); integration `automation:*` **10/10 (422)**,
  регресс 59/59 (2 088) / 67/67 (2 421); round-trip/undo/redo/persist=false/offset/clamp/ошибки
  track pan & master; linked pair (lead=второй, offset у краёв); master mute render + reopen/unmute
  + fail-closed; orphan (legacy name/clip); static setters preserve curves; stray undo; рендер
  pan/master ≥ 1 дБ RMS; legacy volume/recipe/scenes зелёные; `check_ui_ascii --i18n` OK;
  `add_test=12`; Mac fast-set 3/3. Чек-лист — `MANUAL_TEST_P2.md`; UX-спека — `UX_AUTOMATION.md`.
- **Open follow-up'ы (ревью `approve with comments`, не блокеры):** `offsetPairAutomation` no-op
  пишет undo/save (сравнивать `shifted == canonical` до транзакции); дубли `automation[]` на трек
  (late empty pre-pass — сравнивать с текущей кривой/запретить дубли); static gain под кривой не
  хранится → capture/`exactFormChanged` по curve-driven `getTrackGainDb` (решить в v4/1c);
  legacy volume-расхождение пары (канон с lead; offset по не-lead — ошибка, 1c); reopen
  `idMasterMuted=true` без limiter — fail-open (сброс/предупреждение); `Session.h:3024`
  формулировка; pan-collapse по индексу без сверки времён; orphan-агрегат/`Auto_OrphanIgnored`
  (1b/1d); `setTrackGainDb/pan` guard меняет trim под кривой (trim только через offset) —
  задокументировано в `USAGE`/`MIXING_GUIDE`; `MixRecipeApply` pre-pass дубли.
- Детали — `EPIC9_GAPS.md` §5.4z/§5.5, `STUDIO_SPEC.md` §3.12, `PLAN_STUDIO_LEVEL.md` §3/§7.

### 7.18 2026-12-21 P2-1c recipe v4 — **delivered (merge `08f37c4`, FR-AUT-1/2/7 partial)**

- **Ветка/ревью/гейт/мерж:** `feat/p2-1c-recipe-v4` от `main` `f7e73a7` — `85f0e63`
  (`feat(studio): recipe v4 — pan, master and pair automation (P2-1c, FR-AUT-1/7)`) → **merged
  `08f37c4`** (`merge: P2-1c recipe v4 — pan, master and pair automation`; `--no-ff --signoff`).
  Ревью — **`approve with comments`** (блокеров/мажоров нет; minor follow-ups ниже). **Гейт 2 на
  `85f0e63`:** Release **12/12** (`363.30 s`), ASan **12/12** (`415.24 s`) на 105. Установленная
  сборка `5bec73a` (`f1a69853…`/`76a148de…`) не менялась; install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance; приёмка `5bec73a` владельцем pending.
- **Схема v4 (`MixRecipe.h`):** `schemaVersion = 4`; parser 1..4 (v4-поля в `<4` отвергаются —
  `requires version 4`, `expected 1 .. 4`); writer минимальный (v1/v2/v3 байт-в-байт; v4 только
  при новых полях — `needsVersion4`/`effectiveVersion`). Поля: `panAutomation[]` `{trackIndex,
  points[{time, pan −1..+1, curve −1..+1}]}` (пустой `points` = снять); `masterAutomation
  { volume: {points[{time, db, curve}]}, pan: {points[{time, pan, curve}]} }` (пустой `{}`
  отвергается; отсутствующий подобъект = не трогать; `points: []` = снять); `pairAutomation[]`
  `{pairId, optional?: bool, volume?: {points db}, pan?: {points pan}}` (`pairId` непустой trim,
  дубли запрещены, `optional` строго bool, ≥1 `volume`/`pan`; общие хелперы валидации точек —
  finite/NaN/Inf/`time >= 0`/non-decreasing/ranges; strict unknown keys). **Дубли
  `automation[]` (trackIndex), `panAutomation[]` (trackIndex), `pairAutomation[]` (pairId)
  запрещены** — для `automation[]` ужесточение и для v1–v3 (было last-wins; фикстур с дублями
  нет).
- **Capture (`Session::captureMixStateAsRecipeJson`):** пара пишет volume/pan один раз в
  `pairAutomation[]` (`pairId`, `optional: true`); участники НЕ дублируются в `automation[]`/
  `panAutomation[]`; легаси per-member volume в `automation[]` — если у пары нет volume-кривой;
  не-парные: volume → `automation[]`, pan → `panAutomation[]`; мастер → `masterAutomation`
  (только непустые); пары без кривых не пишутся; старые сцены/`mix.json` без новых кривых
  остаются v3 (не переписываются).
- **Apply (`MixRecipeApply`):** phase 1 до любых мутаций — `panAutomation` участника link-group
  всегда ошибка; `automation[]` участника + `pairAutomation[].volume` его пары — ошибка
  (FR-AUT-1; без pair-volume легаси разрешён — v3-совместимость); unknown `pairId`:
  `optional: true` → warning+skip, иначе ошибка; дубли — ошибка; phase 2 после volume automation
  через P2-1a API (`setTrackAutomation` Pan / `setMasterAutomation` / `setPairAutomation`,
  `persist=false`), один save в конце при изменении; exact same-curve no-op;
  `automationChanged`/`anythingChanged`/`exactFormChanged`/`onlyExternalRecipe` учитывают новые
  поля; `Outcome` — новые счётчики `panAutomation`/`masterAutomation`/`pairAutomation` (в
  `mix applied:`/тосте не выводятся — опционально follow-up); повтор идемпотентен;
  `--apply-mix`/`MixFileModel.h` принимают v1..v4; сцены работают.
- **Cheap fixes P2-1a (включены):** `offsetPairAutomation` no-op при зажатом shift (без undo/
  save/notify); дубли `automation[]` запрещены (parser+apply); `loadMonitorLimiterState`/open
  fail-closed: `masterMuted == true` без mute-node → `masterMuted` сбрасывается + studio warning
  (не fail-open); комментарий `Session.h:3024`/capture; `sameAutomationPoints` допуск 1e-4 vs
  `MixRecipeApply` 1e-6 — follow-up (или 1b).
- **Тесты/числа (автор, `[прогон]`):** unit **231 / 84 201** (новый `mix recipe v4` unit — **185
  assertions**: parse/write/reject в `<4`/minimal version/NaN/`MixFileModel` v4); integration 4
  новых (`v4 pan/master`; `pair+конфликты`; `offset no-op + дубли`; `reopen mute fail-closed`) —
  `mix recipe v4:*` **2/2 (196)**, `automation:*` **12/12 (472)**, регресс recipe v1–v3/scenes/
  `clipEdits`/plugin transfer passed; Mac fast-set 3/3, `--i18n` OK, `add_test=12`.
  Предсуществующее Mac-падение `bypass: autosave lifts and restores the monitoring bypass`
  (`test_integration.cpp:27295`) — не регресс (падает и на базе/старом 105). **Гейт 2 на
  `85f0e63`:** Release **12/12** (`363.30 s`), ASan **12/12** (`415.24 s`) на 105.
- **Open follow-up'ы (ревью `approve with comments`, не блокеры):** capture пары канон с lead —
  при расхождении легаси per-member volume/non-lead pan кривой молча теряется без warning
  (легаси fader-trim на участнике пары всё ещё двигает только его кривую; guard/warning —
  1b/следующий); допуски `sameAutomationPoints` 1e-4 vs 1e-6; `Outcome` счётчики не в
  `mix applied`/тосте; sparse optional unknown pair всё равно save (как clip-поля — ок);
  `pairAutomation` до фильтрации cue return (экзотика); стиль `MixRecipeApply.h`; устаревшие
  комментарии «v1/v2 recipe» в `MixRecipe.h`.
- Детали — `EPIC9_GAPS.md` §5.4z2/§5.5, `STUDIO_SPEC.md` §3.9/§3.12, `PLAN_STUDIO_LEVEL.md`
  §3/§7; чек-лист — `MANUAL_TEST_P2.md` `[1c]`, UX — `UX_AUTOMATION.md` §8.

### 7.19 2026-12-21 P2-1b modes/write-on-move — **delivered (merge `1fdc21e`, FR-AUT-3/4/5)**

- **Ветка/ревью/гейт:** `feat/p2-1b-modes-write` от `main` `03f9712` — `110f773`
  (`feat(studio): automation modes and write-on-move (P2-1b, FR-AUT-3/4/5)`) + фикс `5e77759`
  (`fix(studio): P2-1b review fixes — master latch only when recorded, pass dirty by open
  actions`) → **merged `1fdc21e`** (`merge: P2-1b automation modes and write-on-move`; `--no-ff
  --signoff`). Дельта-ревью на `5e77759` — **`approve with comments`** (M1/M2 закрыты;
  minors/nit'ы — ниже). **Гейт 2 на `5e77759`:** Release **12/12** (`371.60 s`), ASan **12/12**
  (`421.95 s`) на 105 (на `110f773` до фикса `366.91`/`421.01 s` — не канон). Установленная
  сборка `5bec73a` (`f1a69853…`/`76a148de…`) не менялась; install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance; приёмка `5bec73a` владельцем pending.
- **Режимы (FR-AUT-3, per-track):** `src/studio/AutomationModes.h` (pure header: `Mode{read,
  touch,latch,write}` 1:1 `te::AutomationMode`, `modeName`/`modeFromString`,
  `writesOnValueChange(playing, mode, isRecording)`); `AutomationScope{track,master}`; Session API
  `getAutomationMode(track)`/`setAutomationMode`, `get/setMasterAutomationMode`,
  `isAutomationRecording(...)`/`isMasterAutomationRecording()`, `getAutomationValue(...)`,
  `isAutomationWriteActive()`; default `read`; persist в Edit (`Track::automationMode` /
  `getMasterTrack()->automationMode`), `persist=false`, равное значение no-op; одна undo
  `Automation mode`; смена режима не удаляет точки; отказ во время пасса; на open
  `setReadingAutomation(true)` + `setWritingAutomation(true)` (чужой Edit с
  `automationRead=false` не отключает чтение).
- **Write-on-move (FR-AUT-4):** `beginAutomationWrite(scope, track, param, error, persist=true)`
  / `updateAutomationWrite` / `endAutomationWrite`: один пасс = одна undo-транзакция
  **`Automation pass`**, один save в конце при `persist=true` и фактических действиях (`dirty` по
  `um.getNumActionsInCurrentTransaction() > 0`), пустой пасс — без undo/save; запись через движок
  (`AutomatableParameter::parameterChangeGestureBegin/End` + `setParameter`, flush 10 Гц;
  `AutomationRecordManager::setParameter` в Tracktion 3.5 нет — факт); touch/write punch-out на
  gesture end, latch — до transport stop (закрытие в `stop()/pause()` и 10 Гц таймере),
  `write→latch` для трека делает движок, для мастера — зеркалит Session (только если мастер
  реально писал — `masterPunchedIn`; иначе режим не меняется/пустой пасс не dirty); undo/redo/
  close/createOrOpenEdit сбрасывают пасс; вызовы вне пасса/после stop безопасны;
  `restoreTransportAfterOfflineRender` — пасс открывается до `transport.play` (guard перенесён в
  `Session::play()`); `isRecording()` (концертный тейк) — write API отказ, `writingAutomation`
  суспендится/восстанавливается; после пасса `refreshAutomationAfterUndoRedo`.
- **Read + play + curve:** трек volume — существующий trim-путь; pan трека/мастер volume/pan —
  обобщённый offset-жест `beginAutomationOffsetGesture`/`offsetAutomation`/
  `endAutomationOffsetGesture` (одна undo `Offset <scope> <param> automation`, один save на drag;
  legacy `begin/endTrackVolumeAutomationGesture` — обёртки); без кривой/вне playback — static
  setter (+ hint `Auto_NotPlayingHint`).
- **Pair:** write-on-move/offset для участника linked pair отклоняются (`Track belongs to a
  linked pair; use the pair automation API.`), legacy `offsetTrackVolumeAutomation` не тронут
  (1a-совместимость); pair-стрип/режим пары — follow-up **FR-MX-4** (1d/позже).
- **MixerPanel:** фейдер/пан трека/мастера (drag + wheel с debounce 400 мс): `isPlaying && mode
  != read` → write-gesture (touch/latch/write); `read + curve` → volume трек trim / pan-мастер
  offset-жест; без playback/`isRecording` → static setter (+ `Auto_NotPlayingHint`); double-click
  в write-режиме через жест; WR-бейдж `Auto_BadgeWrite` (`WR`/`ЗАП`); stop во время drag — уже
  закрытый пасс = успех (без ложного `Auto_WriteFailed`); master mute/limiter/ceiling/send/trim/
  pan не задеты.
- **Новые ключи EN/RU (4):** `Auto_BadgeWrite` (`WR`/`ЗАП`), `Auto_NotPlayingHint`,
  `Auto_WriteFailed`, `Auto_PassRecorded` (совпадают с `UX_AUTOMATION.md` §5.1 #2/32/34/35;
  остальные 35 `Auto_*` добавлены в P2-1d, доставлено `f52f156`).
- **Тесты/числа (автор, `[прогон]`):** unit **233 / 84 450** (`automation modes:*`, `ui text:
  automation write*`); integration `automation:*` **20/20 (737)**, регресс 47/47 (2454)/13/13
  (553); покрыто: режимы/reopen/persist/undo, force read/write flags, touch/write pass + одна
  undo + undo всего пасса + redo, `write→latch` (трек/мастер), latch до stop, read не пишет,
  offset pan/master одна undo, `persist=false`, `isRecording` guard, pair refusal write/offset,
  M1/M2 регрессы, offline render resume, второй undo, update вне пасса/stop. Mac fast-set 3/3,
  `--i18n` OK, `add_test=12`. **Гейт 2 на `5e77759`:** Release **12/12** (`371.60 s`), ASan
  **12/12** (`421.95 s`) на 105.
- **Open follow-up'ы (ревью `approve with comments`, не блокеры):** `performSingleAutomationWrite`
  двойной тост при stop; устаревший комментарий; условный offline-тест; `!edit->isRendering()`
  guard в finish-таймере; pair write-on-move/offset-жест + pair-стрип (FR-MX-4,
  1d/далее); offset-жест pan/мастера относительный от точки нажатия (без jump-to-click; трек
  volume — старый jump-trim); playback в обход `Session::play()` может начать Write punch-in вне
  пасса (документировано в `Session.h`); GUI-визуал WR/live-области — 1d; авто-тесты
  pair-режима/стрипа — 1d; M1/M2 nit'ы (`punchesOutOnGestureEnd`/`modeAfterGesturePunchOut`
  test-only; double-click в write-режиме теперь обрабатывает результат).
- Детали — `EPIC9_GAPS.md` §5.4z3/§5.5, `STUDIO_SPEC.md` §3.11/§3.12, `PLAN_STUDIO_LEVEL.md`
  §3/§7; чек-лист — `MANUAL_TEST_P2.md` `[1b]`, UX — `UX_AUTOMATION.md` §8.

### 7.20 2026-12-21 P2-1d lane UI — **delivered (merge `f52f156`, FR-AUT-6)**

- **Ветка/ревью/гейт:** `feat/p2-1d-lane-ui` от `main` `689e42c` — `ef80e71` + fix `553e40c` (`feat(studio):
  automation lane UI — layout, points, snap, badges, Auto_* keys (P2-1d, FR-AUT-6)`) + fix
  `553e40c` (`fix(studio): P2-1d review fixes — engine bezier parity, badge reserves B/FX, idle
  cache gating`) → **merged `f52f156`** (`merge: P2-1d automation lane UI — lane, point editing,
  snap, Auto_* keys`; `--no-ff --signoff`). Дельта-ревью на `553e40c` — **`approve with
  comments`** (M1/M2 закрыты — engine-parity 75 assertions; minors/nit'ы). **Гейт 2 на
  `553e40c`:** Release **12/12** (`370.91 s`), ASan **12/12** (`427.92 s`) на 105 (гейт на
  `ef80e71` до фикса: Release 12/12 `370.24 s`, ASan 11/12 — флейк `playback_selftest`, на
  `553e40c` прошёл — не канон). **P2-1 (1a+1b+1c+1d) в `main`.** **Dmg/install — DONE (devops,
  2026-12-21):** dmg `3335bcd6…` — 15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID;
  бинарь `51fd6e04…` — 32 420 704 B, `--version` 0.1.3, quarantine снят, GUI не запускался —
  **installed — awaiting owner acceptance**; rollback `…20261221T151534Z/` = прежняя `5bec73a`
  (`f1a69853…`). Факты сборки: build `--jobs 4` — `build ok in 2206s` (configure 10 s, всего
  36:57), ccache 527/865 hits (37.86 %, 97.96 % cacheable).
- **Pure-файлы:** `src/ui/AutomationLaneLayout.h` (64 px = header 22 + curveBand 38 + 4 под
  выбранным треком, master-лейн внизу, gutter 112 px; time↔x `TimelineMapping`; value↔y по
  фейдер-закону/pan; hit точек 9 px, Bézier-ручки 8 px; engine-совместимый Bézier/`getValueAt`/
  `getBezierHandle`; регресс: `computeLaneRects`/`laneIndexAtY`/`maxScrollOffset`/`scrollOffsetY`/
  `visibleLaneRange` без лейнов не меняются); `src/ui/AutomationSnap.h` (`off/0.1/0.25/1 s`, сетка
  от 0, Alt-bypass); `src/ui/AutomationLaneModel.h` (ключи настроек `ui.automationLaneOpen`,
  `ui.automationMasterLaneOpen`, `ui.automationParam`, `ui.automationMasterParam`,
  `ui.automationSnap`; `LaneState`/enablement; add/move/delete/curve helpers; readout-форматтеры;
  shape-drag).
- **Session point API (new в 1d):** `AutomationCurveTarget`, `addAutomationPoint`,
  `moveAutomationPoint`, `setAutomationPointCurve`, `deleteAutomationPoint`, `clearAutomationCurve`,
  `getAutomationPoints`, `hasAutomationTarget` — одна undo-транзакция на действие с именами по
  UX, item-to-item, pair-target; `getIgnoredOrphanAutomationCount()`,
  `getAutomationPassStartSeconds()` (live-область пасса).
- **MainComponent:** открытие/закрытие лейна (`AUTO`/`×`), подъезд под выбранный трек +
  master-лейн, пресеты/скролл/зум; paint без чтения `Session` в кадре (кэш
  `AutomationCacheKey`/`automationCacheDirty`, 10 Гц refresh без копий при неизменном ключе;
  live-полл 30 Гц копирует только при `writeActive/recording`; без копии вектора — одна
  preview-точка `pointAt`, flat-ветки); добавление (клик/двойной), drag точки (snap/Alt,
  Shift/readout/Esc, **один Session-вызов/одна undo на mouse-up**), удаление (Delete/контекст),
  Bézier-ручка/Linear/Clear (одна undo), переключение Vol/Pan/режимов (через
  `Session::setAutomationMode`/master), snap persist; live-пасс `WR`/область; orphan hint/status
  (`Auto_OrphanIgnored`/`Auto_OrphanLane`); пустое состояние; `EditActionLock::lockedPanels` **6→7**
  `"automation"` (+ unit-тест); busy scrim `Fx_BusyText`/`anyExportBusy`; `isRecording()`
  концертный guard (write API отклоняется, лейн редактирует точки); pair-лейн показывает/
  редактирует одну кривую пары через pair API, **селектор режима disabled / live-запись пары
  нет** — FR-MX-4 follow-up.
- **MixerPanel:** бейдж `AUTO`/`WR` на трек/мастер-стрипах + клик/тултип (`Auto_Badge`,
  `Auto_BadgeTip`; WR из 1b); узкие стрипы — фикс `553e40c` (M2: `layoutTrackFxRow` резерв, `AUTO` скрыт при <16 px, B/FX минимумы сохранены; unit 38/46/50/60/70/100).
- **i18n:** **35** новых ключей `Auto_*` (всего **39**: 4 из 1b + 35 новых; полный список —
  `UX_AUTOMATION.md` §5.1 / `src/ui/UiText.h`); EN дословно из `UX_AUTOMATION.md` §5.1, RU в
  `UiTranslationsRu.cpp`, RU-бюджеты unit.
- **Тесты/числа (автор, `[прогон]`):** unit **241 / 183 835** (+8 кейсов: pure layout/snap/hit/
  mapping/scroll/snap/pair/keys/i18n budgets/EditActionLock); integration `automation:*` **24/24
  (1006)** (+4 кейса), регресс-набор 75/75 (2702); Mac fast-set 3/3, `--i18n` OK, `add_test=12`;
  **Гейт 2 на `553e40c`:** Release **12/12** (`370.91 s`), ASan **12/12** (`427.92 s`) на 105.
- **Ручное (не покрыто автотестами):** визуал лейнов/бейджей, перетаскивание, скролл/пресеты,
  контекстное меню, live-область, busy-scrim, RU-строки — `MANUAL_TEST_P2.md` `[1d]`.
- **Open follow-up'ы (не блокеры):** pair-лейн — mode selector disabled / live pair write нет
  (FR-MX-4/стрип); порог `AUTO` 16–23 px может обрезать текст (проще 24/скрывать), на стрипах
  <54 px бейдж скрыт и входа в лейн нет; `automationCacheDirty` после смены сцены только с
  automation — низкий риск; косметика статуса/hover; `curveValueAt`-обёртка не используется в src;
  `paint` всё ещё строит `juce::Path` (как существующий); GUI-визуал/статус после drag/undo —
  ручная проверка; pair write/offset/pair-стрип FR-MX-4; offset-жест pan/мастера от точки нажатия;
  playback в обход `Session::play()`; open follow-ups 1a/1c/1b.
- Детали — `EPIC9_GAPS.md` §5.4z4/§5.5 (R5-3/R5-6), `STUDIO_SPEC.md` §3.11/§3.12,
  `PLAN_STUDIO_LEVEL.md` §3/§7; чек-лист — `MANUAL_TEST_P2.md` `[1d]`, UX — `UX_AUTOMATION.md` §8.

### 7.21 2026-12-21 P2-2a plugin parameter automation core — **delivered (FR-AUT-8 phase 2, merge `a666dee`)**

- **Ветка/ревью/гейт/мерж:** `feat/p2-2a-plugin-automation-core` от `main` `becd934` — `0ee88b9`
  (`feat(studio): plugin parameter automation core (P2-2a, FR-AUT-8)`) + test fixes `dcb3063` /
  `2b07f75` (UAF только в тесте — указатели параметров сбрасываются до первого
  `session.close()`; не прод-код) → **merged `a666dee`** (`merge: P2-2a plugin parameter
  automation core`; `--no-ff --signoff`). Ревью **`approve with comments`** на `0ee88b9`
  (блокеров/мажоров нет; minor follow-ups ниже). **Гейт 2 на `2b07f75`:** Release **12/12**
  (`375.97 s`), ASan **12/12** (`434.23 s`) на 105 (ASan-прогоны `0ee88b9`/`dcb3063` падали
  из-за UAF в тесте — не прод-код). Установленная сборка `f52f156` (`51fd6e04…`/dmg
  `3335bcd6…`) не менялась — awaiting owner acceptance; новая dmg — после 2b–2d / по решению.
- **`PluginParameterMap.h`:** normalized ↔ native через `NormalisableRange`; `validatePoints`
  (finite, time ≥ 0, ranges, wording как `automation::validatePoints`); лимит **10 000** точек.
- **Session API:** `PluginParameterTarget`/`PluginParameterInfo`; `getTrackPluginAutomatableParameters`
  / `getMasterPluginAutomatableParameters` — builtin и external эффекты на треках (вкл.
  return/bus) и мастере (inactive/дубли пропускаются; защищённые `VolumeAndPan`/`LevelMeter`/
  `rrsMonitorLimiter`/`rrsLoudnessMeter` и инструменты/clip-плагины исключены);
  `get/set/clearPluginParameterAutomation` (normalized 0..1; одна undo `Plugin parameter
  automation` / `Clear plugin parameter automation`; `persist=false`; `bypass=false`;
  `updateToFollowCurve`; `restartPlayback`; save); point CRUD через plugin-kind
  `AutomationCurveTarget` (те же undo-имена); static guards builtin/master/generic
  `setPluginParameterValue` + `ExternalPluginParameterUndoAction`.
- **Режимы/орphan/render:** трек-плагин делит `Track::automationMode` с volume/pan;
  master-плагин — кривые/read/recipe без write/режима (**2b**); orphan-тесты (paramID исчез,
  плагин удалён, clip-plugin ghost); ошибки EN (`No such plugin parameter.`, clip/instrument/
  protected not supported); render builtin/external/master ≥ 1 дБ RMS (факт ~8.5/8.5/9.54 dB);
  state+curve/reopen/relocation.
- **Scope v1:** эффекты на треках/bus/мастере; **clip-плагины и инструменты вне v1**;
  write-on-move plugin-параметров (**P2-2b**), recipe v5 (**P2-2c**), UI lane picker / FX
  ParamRow (**P2-2d**) — следующие; затем 2e (верификация/приёмка).
- **Тесты/числа (автор, `[прогон]`):** unit **243 / 183 904**; integration `automation:*` **29/29
  (1 450)**, регресс **100/100 (4 846)**; Mac fast-set 3/3, `check_ui_ascii --i18n` OK,
  `add_test = 12`.
- **Open follow-ups (ревью, не блокеры):** no-op set/clear пустой кривой даёт undo/save;
  ε-сравнение в static setter; case/trim identity для external-плагинов; проверка результата
  `ExternalPluginParameterUndoAction::perform`; nit active/конвертер лейна для 2b.
- Детали — `EPIC9_GAPS.md` §5.4z5/§5.5 (R5-7), `STUDIO_SPEC.md` §3.12, `PLAN_STUDIO_LEVEL.md`
  §3/§7; чек-лист — `MANUAL_TEST_P2.md` `[2-2a]`/`[2-2b/c/d]`, UX — `UX_AUTOMATION.md`.

### 7.22 2026-12-22 P2-2c recipe v5 (`pluginAutomation[]`) — **delivered (FR-AUT-7/8 phase 2, merge `56ca1ba`)**

- **Ветка/ревью/гейт/мерж:** `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`) —
  `985aac9` (`feat(studio): recipe v5 plugin automation (P2-2c, FR-AUT-7/8)`) + фикс `1fdba0d`
  (`fix(studio): recipe v5 review — deferred planned external param check, keep-set reachability
  (P2-2c)`) → **merged `56ca1ba`** (`merge: P2-2c recipe v5 — pluginAutomation[] (FR-AUT-7/8)`;
  `--no-ff --signoff`). Ревью: 1-й раунд **`approve with comments`** на `985aac9` (блокеров нет;
  2 мажора — M1 контракт/тест deferred `paramId` планового external, M2 keep-set для
  skipped-optional в `pluginsExact` — + миноры) → фикс `1fdba0d` → дельта-ревью **`approve with
  comments`** (блокеров/мажоров нет; M1/M2 закрыты, миноры в follow-up). **Гейт 2 на `1fdba0d`
  (Linux-105):** Release **12/12** (`381.80 s`), ASan **12/12** (`438.99 s`). Установленная сборка
  `f52f156` не менялась; P2-2c в неё не входит; новая dmg — после 2b–2d / по решению владельца.
- **Файлы:** `src/studio/MixRecipe.h`, `MixRecipeApply.h/.cpp`, `Session.h/.cpp`,
  `src/ui/MixFileModel.h`, `src/main.cpp`, `tests/test_studio.cpp`,
  `tests/test_integration.cpp`.
- **`MixRecipe` v5:** поле `pluginAutomation[]` (корень и тела сцен). `scope` `track`/`bus`/
  `master`; `track` → `trackIndex` (1-based, валиден; возвратный трек допустим как track) без
  `bus`; `bus` → `bus` (имя cue-mix, exact) без `trackIndex`; `master` → оба запрещены.
  Идентификация плагина ровно одна ветка: **builtin** (`builtin` catalogue id + `index` ≥ 0,
  0-based occurrence среди того же `typeId`, default 0) **или** **external** (`vendor`+`name`
  trim non-empty + `ordinal` ≥ 0, 0-based среди hosted external, default 0); `params`/`state`/
  `enabled` запрещены. `paramId` non-empty; `points` обязателен (пустой = clear): `time` ≥ 0
  finite non-decreasing, `value` normalized 0..1 finite, `curve` −1..1 finite default 0. Лимиты
  **10 000 точек / 1000 entries**; неизвестные ключи/дубли ключа `(scope, trackIndex|bus,
  identity, paramId)` → ошибка; `scope` не тримится; `optional` bool default false;
  `version < 5` с `pluginAutomation` → `requires version 5`, версия 6 → `expected 1 .. 5`.
- **Writer минимальный:** v1–v4 байт-в-байт; `pluginAutomation` только при непустом списке;
  пустые `points` → `[]`; `index`/`ordinal` только >0; `needsVersion5`/`effectiveVersion`.
- **Capture:** только непустые кривые; track builtin/external (не return), cue-return →
  `scope:"bus"` (без дубля как track), master; `optional:true`; пустые vendor/name →
  warning+skip; protected/instrument/clip не листятся.
- **Apply:** phase 1 (до мутаций) — валидация/резолв, учёт плановых инсертов
  (`plugins[]`/`buses[].plugins`/`masterPlugins`) и exact removals, keep-set `pluginsExact`
  только для достижимых целей с существующим параметром, кап 1000 и для hand-built `Recipe`;
  missing plugin/parameter: `optional` → warning+skip, required → ошибка; protected/instrument/
  clip → ошибка (instrument — даже optional). Для планового **external** `paramId` проверяется
  отложенно сразу после блока вставки плагинов; structural-записи на диск подавлены
  (`writesSuppressed`) до успеха, при провале этой проверки файл/аудит не пишутся; в памяти до
  проверки применены формы и вставка плагина (исключение задокументировано в `MixRecipeApply.h`).
  Phase 2: `sameCurve`-skip только при `pluginsExact` (sparse-повтор идентичной кривой
  применяется как форма-рекорд), clear/set с `persist=false`, `++Outcome::pluginAutomation`,
  `pluginAutomationChanged` в `anythingChanged`, `onlyExternalRecipe` учитывает
  `pluginAutomation`; sparse-рецепт с только-optional пропусками делает один save;
  `persist=false`/no-op — без записи.
- **Сцены v5** и region snapshot/restore (`RegionSceneGuard`) работают через тот же parse/apply;
  `--apply-mix` понимает v1..v5; `MixFileModel` парсит v5.
- **Тесты/числа (автор, `[прогон]`):** unit **244 / 184 132**; integration `mix recipe v5:*`
  **5/5 (368)**, `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40
  (1 831), `automation:*` 29/29 (1 451), `plugin transfer*` 13/13 (462); Mac fast-set 3/3,
  `python3 tools/check_ui_ascii.py src --i18n` OK, `add_test=12`.
- **Open follow-ups (ревью, не блокеры):** m2 кэширование listing/scratch builtin в phase 1;
  наблюдение по external undo/redo (`ExternalPlugin::flushPluginStateToValueTree()` пишет
  `state`-чанк через `UndoManager` и добавляет пустые undo-действия — предсуществующее, не
  P2-2c); миноры дельта-ревью (сузить формулировку контракта `MixRecipeApply.h:64-77` про границы
  no-save + ранняя очистка `automation[]` в перечне мутаций; при required failed-resolve на
  deferred-шаге выставлять `deferredPluginAutomationFailed`; интеграционный тест external
  keep-set с отсутствующим параметром; возможный дубль warning); CLI/GUI счётчик
  `pluginAutomation` не добавлялся; 2b/2d/2e — pending на тот момент (2b доставлен `8ea56b9`,
  2d — `4735bd4`, см. §7.23/§7.24; 2e — docs-пакет).
- Детали — `EPIC9_GAPS.md` §5.4z6/§5.5 (R5-8), `STUDIO_SPEC.md` §3.9/§3.12,
  `PLAN_STUDIO_LEVEL.md` §3; чек-лист — `MANUAL_TEST_P2.md` `[2-2c]`, UX — `UX_AUTOMATION.md`,
  гайд — `MIXING_GUIDE.md`.

### 7.23 2026-12-22 P2-2b plugin parameter write-on-move — **delivered (FR-AUT-8 phase 2, merge `8ea56b9`)**

- **Ветка/ревью/гейт/мерж:** `feat/p2-2b-plugin-write` от `main` `374a057` — `c355aee`
  (`feat(studio): plugin parameter write-on-move (P2-2b, FR-AUT-8)`) → **merged `8ea56b9`**
  (`merge: P2-2b plugin parameter write-on-move (FR-AUT-8)`; `--no-ff --signoff`). Ревью
  **`approve with comments`** на `c355aee` (блокеров/мажоров нет; миноры в follow-up). **Гейт 2
  на `c355aee` (Linux-105):** Release **12/12** (`385.04 s`, build 132 s), ASan **12/12**
  (`444.56 s`) (configure→build ~1046 s; первичный локальный ssh оборвался по 900-секундному
  лимиту инструмента во время ASan-сборки, удалённый процесс продолжился, лог `ctest` подтвердил
  12/12, exit 0 — не падение гейта). Установленная сборка `f52f156` не менялась; P2-2b в неё не
  входит; новая dmg — после 2d / по решению владельца.
- **Файлы:** `src/studio/Session.h`, `src/studio/Session.cpp`, `tests/test_integration.cpp`.
- **Session API:** `beginPluginAutomationWrite(target, error, persist=true)`,
  `updatePluginAutomationWrite(target, normalisedValue, error)`,
  `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`,
  `getPluginParameterAutomationValue(target)` (normalised 0..1).
- **Пасс:** `AutomationWritePass` расширен plugin-целью; один пасс = одна undo-транзакция
  `Automation pass`; dirty по `getNumActionsInCurrentTransaction() > 0` + `sawRecording`; пустой
  пасс (движок ничего не записал) — без undo/save; `persist=false` — без записи; один save в
  конце; запись через движок (`parameterChangeGestureBegin/End` +
  `setParameter(pluginparam::normalisedToNative(valueRange, v), sendNotification)`, flush 10 Hz
  движка). Валидация: NaN/±Inf и выход за 0..1 — отказ с EN-ошибкой (не clamp).
- **Режим:** трек-плагин делит `Track::automationMode` с volume/pan; `read`/не-playing/
  `isRecording`/`isRendering` — отказ; смена режима точки не удаляет; **master plugin write
  запрещён** (`Master plugin parameters do not support write-on-move.`), master-кривые
  read/recipe работают без write.
- **Punch-in/out:** touch/write — punch-out на gesture end (`write→latch` движком); latch — пасс
  до stop; **plugin-carrying play-start punch-in** в `beginAutomationPassForPlayStart`; расширены
  `recordAutomationPassActivity`, `endAutomationPassEngineGestures`,
  `finishAutomationPassAfterTransportStop`, `abortAutomationPassForUndoRedo`/`EditReplacement`,
  `suspend/restoreAutomationWriteForRecording`, offline-render resume; `!edit->isRendering()` в
  finish-таймере и guard'ах begin/update.
- **Refusals:** master/clip (`clipIndex>=0`)/instrument/protected/inactive/missing/no param
  (ошибки резолва 2a), второй target при открытом пассе, volume/pan↔plugin пасс
  взаимоисключение, mutation API (`set/clearPluginParameterAutomation`, point CRUD) при открытом
  пассе отказывают. **Linked-pair member plugin write разрешён** (решение: pair-API покрывает
  только volume/pan, plugin-кривые трековые; отдельный тест), volume/pan pair-refusal сохранён.
- **Тесты/числа (автор, `[прогон]`):** unit **244 / 184 132**; integration `automation:*`
  **33/33 (1 741)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196),
  `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac
  fast-set 3/3, `python3 tools/check_ui_ascii.py src --i18n` OK, `add_test=12`. 4 новых
  integration-кейса; старые тесты не изменены/не ослаблены — 0 удалённых строк.
- **Open follow-ups (ревью, не блокеры):** m1 — зеркалировать детект play-start punch-in с
  движком (движок `punchInWriteParams` может писать любые `hasAutomationPoints()` на Write-треке,
  вкл. инструмент/clip/protected-кривые в чужом Edit; Session-детект их не видит →
  документировать/зеркалировать; обсудить запрет структурных plugin-операций во время открытого
  пасса); m2 — `samePluginWriteTarget` не учитывает `typeId`/`vendor`/`name` (включить и/или
  резолвить update/end по сохранённому `pluginTarget`); m3 — тест «protected» проверяет
  отсутствие параметра, сделать осмысленную проверку; m4 — уточнить формулировку «пустой пасс»
  (движок постит первую точку на gesture begin); m5 — тест-гэпы: latch re-arm
  (`end → begin → update → end`), adoption auto-punch пасса плагин-жестом; m6 — nit
  `isRendering()` guard для прямых stop/pause/suspend; m7 — хрупкость тестов на подстроки
  ошибок. Ранее открытые follow-up'ы 2a/2c сохраняются (§5.4z5/§5.4z6).
- Детали — `EPIC9_GAPS.md` §5.4z7/§5.5 (R5-9), `STUDIO_SPEC.md` §3.12,
  `PLAN_STUDIO_LEVEL.md` §3; чек-лист — `MANUAL_TEST_P2.md` `[2-2b]`, UX — `UX_AUTOMATION.md`,
  гайд — `MIXING_GUIDE.md`. Полная синхронизация `UX_AUTOMATION`/`USAGE*`/`MANUAL_TEST` — в 2e.

### 7.24 2026-12-22 P2-2d plugin parameter UI — **delivered (FR-AUT-6/8 phase 2, merge `4735bd4`)**

- **Ветка/ревью/гейт/мерж:** UX-спека `e5ec6f4` (`docs/UX_AUTOMATION.md` — §1.4, §2.6, §4.7 и
  др.; 10 новых ключей #40–#49). Ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4`: `added2b`
  (`backend follow-ups and lane target model`) + `a727faf` (`FX parameter lane picker, FX
  ParamRow AUTO/WR badges and mixer plugin badges`) + `e9cd17a` (`P2-2d review — refuse FX-row
  gesture fallback, mixer AUTO 54 px threshold, minors`) + `e9184eb` (`test(studio): isolate
  P2-2d FX-row refusal test from external plugin state-flush undo stray`) → **merged `4735bd4`**
  (`merge: P2-2d plugin parameter UI — lane FX picker, FX ParamRow, AUTO/WR badges (FR-AUT-6/8)`;
  `--no-ff --signoff`). Ревью: 1-й раунд **`changes requested`** на `a727faf` (блокер B1 — отказ
  `beginPluginAutomationWrite` в FX-строке проваливался в статический путь/ломал `Automation
  pass`; мажор M1 — порог `AUTO` 62 px vs канон 54; миноры) → фикс `e9cd17a` → дельта-ревью
  **`approve with comments`** (B1/M1 закрыты; миноры в follow-up) → на гейте ASan выявлен
  over-constrained тест B1 (`getUndoDescription` после `save()` с external-кривой:
  `ExternalPlugin::flushPluginStateToValueTree` добавляет пустое undo-действие — pre-existing) →
  фикс теста `e9184eb` (разделение builtin/external сессий) → **гейт 2 на `e9184eb` (Linux-105):**
  Release 12/12 `387.21 s` + ASan 12/12 `448.98 s` (ASan-сборка полная 1309 s; Release build
  146 s). Установленная сборка `f52f156` не менялась; P2-2 (2a–2d) в неё не входит; новая dmg —
  по решению владельца (после 2d/2e).
- **Файлы (19):** новые `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`;
  изменены `src/studio/Session.{h,cpp}`, `src/ui/{AutomationLaneLayout,AutomationLaneModel,
  MixerLayout,FxWindowModel}.h`, `src/ui/MainComponent.{h,cpp}`, `src/ui/FxPanel.{h,cpp}`,
  `src/ui/MixerPanel.{h,cpp}`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`,
  `tests/test_studio.cpp`, `tests/test_integration.cpp`.
- **Backend/follow-ups:** no-op `setPluginParameterAutomation` при идентичной кривой (ε time
  1e-9/value,curve 1e-6) и `clearPluginParameterAutomation` на пустой — без undo/save/restart;
  ε `valuesClose` (Inf/NaN → false) в `setPluginParameterValue`/builtin/master builtin setter;
  external identity в `resolvePluginForAutomation` trim + case-insensitive;
  `ExternalPluginParameterUndoAction::perform == false` → ошибка без save/notify;
  `formatPluginParameterValue(target, normalized)` (native `valueToString` через
  `NormalisableRange`, fallback `0.37`); `serializePluginParameterTarget`/
  `resolvePersistedPluginParameterTarget` (строгий percent-кодек: `%FF`/`%00`/invalid UTF-8 →
  отказ; builtin occurrence↔индекс, external trim/ignore-case+ordinal); `curveTargetForLane`;
  mixer-хелперы (`hasTrackPluginAutomationCurve`/`hasMasterPluginAutomationCurve`/
  `isAnyTrackPluginParameterRecording`); `!isRendering()` guard в
  `pause()/stop()/suspendAutomationWriteForRecording()` (+ таймер); double-toast throttle 300 мс
  (`shouldReportPassRecorded`); инвалидация lane-кэша после сцены
  (`sceneChangeInvalidatesLaneCache`).
- **UI:** чип `FX ▾` (трек/master; pair — нет; overflow `FX→Pan→Vol`), поповер 280×≤320 (группы
  builtin/external, дизамбигуация `(k)`, галочка, скролл, клавиатура, Esc/клик-вне, empty;
  bypassed/inactive/missing/instrument отфильтрованы); normalized-ось 0..1 (сетка 0/0.5/1),
  2-строк. gutter, readout из `formatPluginParameterValue` с кэшем; жесты/undo plugin-kind (как
  Vol/Pan); live `WR`/30 Hz poll только при записи/пассе; persist `ui.automationFxTarget`/
  `ui.automationMasterFxTarget` (старые `ui.automationParam`/`ui.automationMasterParam`
  совместимы; нерезолв → fallback `Vol` без перезаписи ключей); master-plugin — кривые/точки
  можно, режим disabled + тултип `Auto_MasterPluginNoWrite`, `WR` нет; track-plugin делит
  `Track::automationMode`.
- **FX-окно/ParamRow/микшер:** builtin `ParamRow` 54 px + бейджи `AUTO`/`WR` под label (клик →
  лейн на этом треке/master и параметре; write-on-move drag через
  `begin/update/endPluginAutomationWrite`, иначе статика + `Auto_NotPlayingHint`; master —
  статика + тултип); external — view-toggle `[Editor][Automation]` в right header (редактор
  скрывается, не уничтожается), строки 28 px (normalized slider/readout, `AUTO`/`WR`,
  `Auto_FxParamsEmpty`), master-plugin — без `WR`/записи; микшер `AUTO` min **24 px**, скрыт на
  стрипах **< 54 px** (порог 24+2+12+2+14), armed при plugin-кривой/режиме трека, `WR` при
  plugin-записи трека (мастер — только vol/pan); **10 новых ключей #40–#49** (`Auto_ParamFx`,
  `Auto_FxChipTip`, `Auto_FxPickerTitle`, `Auto_FxPickerEmpty`, `Auto_FxRowAutoTip`,
  `Auto_FxRowWriteTip`, `Auto_MasterPluginNoWrite`, `Auto_FxViewEditor`, `Auto_FxViewAutomation`,
  `Auto_FxParamsEmpty`) — всего **49 `Auto_*`**, существующие 39 не тронуты.
- **Фикс `e9cd17a`:** B1 — `RowGestureStart { write, staticPath, refused }`: при отказе
  (открытый пасс/`locked`/резолв) static не открывается, нет save/undo/смены значения, пасс A
  жив; M1 — `autoBadgeMinStripWidth = 54`; миноры: m1 тик FX-цели после FX→Vol→FX, m2
  `fxPluginParamLabel` два прохода, m3 фильтр bypassed, m4 occurrence не в `pluginIndex`, m5
  строгий percent-декодер, m6 Inf-guard, m7 тултипы слайдеров + hover, m8 external readout live
  в write-drag, m9 `samePluginWriteTarget` (typeId/vendor/name trim+ignore-case), m11 чистки;
  тест-хуки/новые тесты (B1 70 assertions, picker 41).
- **Тесты/числа (Release, автор, `[прогон]`):** unit **245 / 185 437**; integration
  `automation:*` **37/37 (2 032)**, `fx panel*` **2/2 (174)**, `automation fx picker:*`
  **1/1 (41)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196),
  `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac
  fast-set 3/3, `python3 tools/check_ui_ascii.py src --i18n` OK, `add_test=12`.
- **Open follow-ups (ревью, не блокеры):** n1 статус-ошибка для `locked`-отказа; n3 мёртвая
  декларация `endRowGestureFor`; n4 ужесточить static-ветку `applyParameterLive`; n5 nit
  `fxPluginParamLabel`; m10 кэш обходов в `MixerPanel::paint`/`FxPanel` 5 Гц; тесты: сохранение
  `embeddedEditor` при Editor↔Automation (нет external с редактором), `WR` микшера через
  панель, end-to-end double-toast, UI-тест тика m1. Наблюдение:
  `ExternalPlugin::flushPluginStateToValueTree` пишет state-чанк через `UndoManager` и добавляет
  пустые undo-действия (pre-existing, учтено в тесте `e9184eb`). Ранее открытые follow-up'ы
  2a/2b/2c сохраняются (§7.21–§7.23).
- Детали — `EPIC9_GAPS.md` §5.4z8/§5.5 (R5-10), `STUDIO_SPEC.md` §3.12/§3.9 (1.28.0),
  `PLAN_STUDIO_LEVEL.md` §3; чек-лист — `MANUAL_TEST_P2.md` §4e `[2-2d]`, UX — `UX_AUTOMATION.md`
  (P2-2d delivered, 49 `Auto_*` keys), гайд — `MIXING_GUIDE.md` §7, `USAGE*` §13.

> **2026-12-23 — P2-2 review dedup (refactor, no behaviour change) — доставлено merge `0c91e0c`.**
> Ветка `refactor/p2-2-dedup` от `main` `584ca0c`: `26c772c` (`refactor(studio): P2-2 review dedup —
> curve/identity helpers, plugin curve IO, lane UI helpers, dead code and test fixtures`) + фикс
> `330ea2e` → merge `0c91e0c` (`merge: P2-2 dedup — shared curve match/identity/readout helpers,
> dead code and test fixtures`; `--no-ff --signoff`; **14 файлов**, новый
> `src/studio/AutomationCurveMatch.h`). Ревью `code-reviewer`: **`approve with comments`**
> (блокеров/мажоров нет); миноры m1–m5 закрыты `330ea2e` (точечный `removeType` в тест-фикстуре,
> возврат двух `addType`, негативные persist-проверки, удаление stub-теста P2-1b, `INFO` до
> `REQUIRE`). **ASan-гейт на `330ea2e`: 12/12, `449.78 s` (105)**; unit **244 / 183 172**;
> targeted: `automation:*` 37/2 012, `fx panel*` 2/174, `automation fx picker:*` 1/39,
> `mix recipe v5:*` 5/368, `plugin transfer*` 13/462; Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
> **Что вошло:** D1 (`AutomationCurveMatch.h`: `curvesMatch`/политики `CurveTolerance::apiNoOp
> {1e-9,1e-6,1e-6}` и `recipeNoOp {1e-9,1e-4,1e-4}`, заменены 5 мест, исправлен комментарий в
> `Session.cpp`); D2 (`readPluginCurve`/`writePluginCurve`, 4 чтения + 2 записи); D3
> (`pluginparam::sameIdentity`/`sameBuiltinIdentity`/`sameExternalIdentity`, caseSensitive для
> рецептов, объединены master/track ветки `resolvePluginForAutomation`); D5
> (`pluginHasActiveAutomationCurve`/`listHasActiveAutomationCurve`,
> `getPluginAutomatableParameters`; семантика `isAnyTrackPluginParameterRecording` сохранена +
> комментарий); D7 (`MainComponent::showAutomationLane`/`laneRecordingNow`); D8 (`pluginRefName` →
> `fxwin::externalLabel`); D9 (`readoutQuantum=1e-4`/`quantiseNormalised`); мёртвый код
> (`paramSettingName`/`paramFromSetting`, `selectedParamIsMasterPlugin`, `endRowGestureFor`,
> `rowGestureStart`, `hasRows`; `persistedTargetFor`/`fillTargetFromPersisted` подключены в Session
> serialize/resolve); тестовые фикстуры T1–T5 (`ScopedTestAutomationGainPlugin`,
> `instrumentDescription`/`installTestGainInstrument`, `parseRecipeOrFail`, дедуп `ui text`/
> lane-edits). **Поведение не менялось.** Follow-up'ы: D4 (единая валидация v5), D6
> (`collectAutomatablePluginTargets`), D10/D11, T7 (target-билдеры), T8 (rig), m10/paint-кэш,
> UI-тесты из 2d. Детали — `EPIC9_GAPS.md` §5.4z9.

### 7.25 2026-12-23 P4-1 master meter LUFS-M and background render report — **delivered (FR-MST-1/6/7, merge `efd5a36`)**

- **Ветка/ревью/гейт/мерж:** ветка `feat/p4-1-meter-report` от `main` `0c91e0c`: `db548c0`
  (`feat(studio): P4-1 master LUFS-M meter, report plugin versions and background render
  measurement`) + `c6f3813` (фиксы ревью) + `bd0a231` (test minors) → **merge `efd5a36`**
  (`merge: P4-1 master meter LUFS-M and background render report`; 13 файлов; новые
  `src/studio/RenderReport.{h,cpp}`). Ревью: 1-й раунд `approve with comments` на `db548c0` →
  фикс `c6f3813` → дельта-ревью `approve with comments` → тест-миноры `bd0a231` (блокеров/мажоров
  нет). **Гейт:** ASan на `c6f3813` **12/12 `454.67 s`**; на финальном `bd0a231` **12/12
  `457.68 s`** (105; инкрементальная сборка). Числа: unit **246 / 183 268**; Release targeted
  **103/103 (5 043)**, вкл. `mastering render*` **7/7 (168)**; Mac fast-set 3/3; `--i18n` OK;
  `add_test=12`.
- **Файлы (13):** новые `src/studio/RenderReport.{h,cpp}`; изменены `CMakeLists.txt`,
  `src/studio/WavExport.{h,cpp}`, `src/ui/{MasterMeterModel,MixerLayout}.h`,
  `src/ui/MixerPanel.cpp`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`,
  `tests/test_studio.cpp`, `tests/test_integration.cpp`.
- **LUFS-M:** 5-я строка master-метра (I/S/**M**/TP/LRA), блок **45 px (5×9)** в `MixerLayout`,
  `formatMomentaryLufs` (`--.-` при невалидном), ключ `Master_MeterMomentary` (EN/RU `LUFS-M`).
- **`masterChain[].version`:** external — `te::ExternalPlugin::desc.version`, builtin —
  `RAW_RADIO_STUDIO_VERSION` (версия студии), fallback `"unknown"`; системные плагины
  (`rrsMonitorLimiter`/`rrsLoudnessMeter`/`level`) по-прежнему исключены; версии проброшены в
  CMake-таргеты.
- **Фоновый замер/отчёт:** рендер во временный WAV → worker-thread (не detached, join в
  `~Handle`/`cancelAndWait`) читает WAV через `te::LoudnessMeter`, отчёт в temp JSON + атомарный
  rename; WAV заменяет destination атомарно только после готовности отчёта;
  `Handle::getStage()` (`rendering/measuring/done/cancelled/failed`), `getReportProgress()`,
  `cancelAndWait()`. **Ошибка замера:** WAV валиден, отчёт `ok:false`, `measured:null`,
  `measureError:<текст>`, callback `success=false`; успех — `ok:true` (аддитивно). Тест-хуки —
  только под `RRS_STUDIO_TEST_HOOKS`.
- **Закрыто фиксами (`c6f3813`):** транзакционная парная установка WAV+report
  (`render_report::installPairAtomically`: preflight, backup `*.bak-<uuid>`, rollback, удаление
  backup при успехе), Windows fallback backup/move/restore, комментарии `WavExport.h` про
  `cancel()`/`getReportProgress()`, liveness (`alive` только в `~Handle`, `cancel()` →
  `cancelRequested`; отмена при живом Handle доставляет completion и восстанавливает метроном),
  `RenderTestHooksCleanup` (RAII); тесты (`bd0a231`/`c6f3813`): cancel в engine-render, повторный
  `cancelAndWait`, rollback report-install, raw `"measured": null`, preflight/rollback unit; UI
  бюджет 220 px.
- **Открытые follow-up'ы:** m2 stale-комментарий `WavExport.h` (в P4-2), m4 error-пути
  `installAtomically` (в P4-2/следующий пакет), m6 crash между двумя rename (`.bak-*` остаётся —
  известное ограничение); Windows-ветка не собиралась/не тестировалась (только POSIX).
- **P4 статус:** **P4-1 delivered**; далее **P4-2** (render scope/CLI flags/progress+Cancel/±1
  мс/NFC), **P4-3** A/B, **P4-4** −13.5 LUFS/mastering UI/VST/docs. Установленная сборка
  `f52f156` не менялась; dmg — после P4 / решения владельца.
- Детали — `EPIC9_GAPS.md` §5.6 (R6-1/5/6/7/9), `STUDIO_SPEC.md` 1.29.0 (§3.13.1), чек-лист —
  `MANUAL_TEST_P4.md` §`[4-1]`, `USAGE*` §17.

### 7.26 2026-12-23 P4-2 render hardening — **delivered (FR-MST-3/4/5/7, merge `36f2f9a`)**

- **Ветка/ревью/гейт/мерж:** ветка `feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae`
  (`feat(studio): P4-2 render scope, CLI validation, progress+cancel, NFC and ±1 ms (FR-MST-3/4)`)
  + фиксы ревью `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be` → **merge `36f2f9a`** (`merge: P4-2
  render hardening — CLI validation, selected tracks, progress/Cancel, NFC and ±1 ms
  (FR-MST-3/4/5)`; `--no-ff --signoff`; **22 файла**; новые `src/studio/ExportCli.h`,
  `src/studio/UnicodeNfc.h`, `src/studio/WavRenderStage.h`, `src/ui/RegionExportOutcomeUi.h`;
  `src/studio/ExportSelection.h` **изменён**, не новый). Ревью `code-reviewer`: 1-й раунд
  `approve with comments` → `changes requested` ×3 (NFC CCC не по `UnicodeData`; post-join
  `failed` race в `MainComponent`; классификация отмены региона в `MarkerListPanel` по флагу
  вместо `Outcome`) → финал **`approve with comments`** на `fa5f1be`. **Гейт ASan на `fa5f1be`
  (105, инкрементальная сборка):** сборка `569 s`, `ctest` **12/12**, `466.22 s` (integration
  `416.24 s`, unit `3.42 s`). Числа: unit Mac **252 / 183 560**, 105 Release **252 / 183 573**;
  targeted `region export*, WavExport*` **13/13 (322)**; регресс **95/95 (4 843)**
  (`mastering render*, master loudness*, master chain*, stems export*, region scenes*, live
  region scenes*, mix scenes*, mix recipe*, clip plugins in scenes*, automation:*`); Mac
  fast-set 3/3; `--i18n` OK; `add_test=12`. ASan-прогоны промежуточных фиксов (`2d63dde`
  `467.33 s`, `99b3a66` `467.86 s`, `e0f07df` `468.45 s`) — не канон.
- **Файлы (22):** новые `src/studio/ExportCli.h`, `src/studio/UnicodeNfc.h`,
  `src/studio/WavRenderStage.h`, `src/ui/RegionExportOutcomeUi.h`; изменены `src/main.cpp`,
  `src/studio/ExportSelection.h`, `src/studio/RegionExport.{h,cpp}`,
  `src/studio/RegionExportNaming.h`, `src/studio/RenderReport.{h,cpp}`,
  `src/studio/WavExport.{h,cpp}`, `src/ui/MainComponent.{h,cpp}`, `src/ui/MarkerListPanel.{h,cpp}`,
  `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`, `tests/test_studio.cpp`,
  `tests/test_integration.cpp`.
- **CLI validation:** `ExportCli.h` — `validateRenderFlags()`/`validateRenderFlagsFromArgs()`:
  `--normalise-lufs`/`--true-peak`/`--plain-render` без `--export-session`/`--export-regions` →
  `error: <flags> need --export-session or --export-regions`, exit 2; валидация после
  `--PluginScan`, до `--version`/`--measure`/`--list-plugins`/selftests; конфликт
  `--plain-render` + mastering-флагов сохранён. Проверено бинарём: `--measure … --normalise-lufs
  -14` → 2, `--list-plugins --plain-render` → 2, `--version` → 0, `--version --true-peak -1` → 2.
- **Selected tracks (FR-MST-3):** `ExportSelection.h` (`mapTrackSelection` 1-based→0-based +
  return-closure, валидация), `WavExportRange::{trackIndices, selectionTrackNumbers}`,
  `WavExport::start` — `te::toBitSet` выбранных `AudioTrack*` → `params.tracksToDo`,
  `useMasterPlugins=true`; работает для `--export-session`/`--export-regions`; `--tracks` также
  валиден для stems/multitrack; stale/out-of-range непустой список →
  `fail("The selected tracks do not exist in this session.")` **до** `createDirectory()`; отчёт
  `selection: { kind: "tracks", trackNumbers: [...] }` только при выборе; out-of-range CLI →
  exit 2 (`error: --tracks: track 99 does not exist (1..2)`).
- **Progress/Cancel (FR-MST-4):** `MainComponent::beginWavExport` — модальный `AlertWindow`
  (стадии `rendering`/`measuring`, прогресс из `getProgress()`/`getReportProgress()`, Cancel →
  `cancelAndWait()` → общий `finishWavExport` без success-тоста при реальной отмене);
  `requestId`-guard; `WavRenderStage.h` (`WavCancelDecision`/`wavCancelDecisionFor`/
  `wavCancelDecisionAfterJoin`: `failed` приоритетнее → ждём queued completion с реальной
  ошибкой; `done` → success; иначе cancelled), стадия перечитывается после join;
  `RegionExport::ExportControl {shouldCancel, onProgress}` в `exportPlanned`/`renderOne`/
  `exportMarkedRegions` (отмена удаляет temps/не трогает старый destination/report, батч
  останавливается); `MarkerListPanel::exportRegion` — прогресс/Cancel-диалог;
  `RegionExportOutcomeUi.h` (`classifyRegionExportOutcome`/`isRegionExportCancelledError`) —
  классификация по фактическому `Outcome` (success/cancelled/error; `finishAsSuccess` при Cancel
  не теряется, реальная ошибка не маскируется); новые ключи `Main_ExportRendering`/
  `Main_ExportMeasuring`/`Main_ExportCancelled` (EN/RU); диалог гейтится `getPeer()!=nullptr`
  (headless).
- **NFC и ±1 мс (FR-MST-3/4):** `UnicodeNfc.h` — `nfc::normalize` (Cyrillic canonical pairs вкл.
  0476/0477, Latin-1/Ext-A, Hangul алгоритмически, CCC-таблица 0300–036F + 0483–0489 +
  1AB0–1ABF + 1DC0–1DFF + 20D0–20F0 + FE20–FE2F сверена с `unicodedata` 13.0 — 0 расхождений;
  unknown marks вне блоков = starter; invalid UTF-8 → исходник); применяется в
  `RegionExportNaming::sanitizeLabel` до trim/разбиения, `baseFileName`/`uniqueFileName`
  (коллизии по NFC), `region.label` и `scene.label` (в `RegionExport.cpp`/`WavExport.cpp`); тест
  ±1 мс (кадры ≤48 при 48 кГц, `region.start/end`, `durationSeconds`, NFC-кириллица в
  имени/отчёте).
- **P4-1 follow-up'ы:** m2 — исправлены комментарии `WavExport.h`; m4 —
  `installPairAtomically`/`installAtomically` пробрасывают `restoreError`, логируют неудалённый
  backup, Windows-ветка строит свежий текст ошибки; m6 — crash между rename задокументирован в
  `RenderReport.h`.
- **Follow-up'ы P4-2 (не блокеры):** `isRegionExportCancelledError` — суффикс
  `endsWith("Cancelled")` может ловить `NotCancelled`/`OperationCancelled` (сузить до
  `== "Cancelled"`/`endsWith(" Cancelled")` или задокументировать; закрепить формы
  `"Export Cancelled"`/`"Cancelled: ..."` тестами); UI-wiring тест `MarkerListPanel::exportRegion`
  (success/cancelled/error) — сейчас только pure-классификатор; fallback `Main_ExportFailed` с
  пустым `{error}` (осмысленный текст `"unknown error"`/`"no output produced"`); Windows-ветка
  `installAtomically` не собиралась/не тестировалась (POSIX only); ручная проверка
  GUI-диалогов прогресса/Cancel (headless их не создаёт).
- **P4 статус:** **P4-1 и P4-2 delivered**; next **P4-3** A/B (FR-AB-1…5) → **P4-4** −13.5
  LUFS/mastering UI/VST/docs; R6-9 dither — решение владельца (открыт). Установленная сборка
  `f52f156` не менялась (P4-2 в неё не входит); новая dmg — по решению владельца.
- Детали — `EPIC9_GAPS.md` §5.6 (R6-3/4/5/7/8), `STUDIO_SPEC.md` 1.30.0 (§3.13.1), чек-лист —
  `MANUAL_TEST_P4.md` §`[4-2]`, `USAGE*` §6/§7/§17.

### 7.27 2026-12-23 P4-3b reference A/B plugin, streaming sync, session API and report — **delivered (FR-AB-1…5 core, merge `bf40b03`)**

- **База (P4-3a, уже в `main`):** ветка `feat/p4-3a-ab-model` от `main` `71bbe68`: `4af07a3`
  (`feat(studio): P4-3a reference A/B model — read-only reference discovery, attenuation-only
  loudness matching a…`) + `8888fd8` (delta — pretty JSON flag, overflow-safe formatters,
  zero-length reference and JSON escaping) → **merge `d94d6c8`** (модель: discovery/metadata/
  attenuation-only match/JSON snapshot; UI нет).
- **Ветка/ревью/гейт/мерж:** ветка `feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5`
  (`feat(studio): P4-3b reference A/B plugin, streaming sync, session API and report`) + фиксы
  ревью `a755850`, `858b600`, `b3642ec` → **merge `bf40b03`** (`merge: P4-3b reference A/B
  plugin, streaming sync, session API and report (FR-AB-1…5)`; `--no-ff --signoff`; **17 файлов,
  +5 173/−34**; новые `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`).
  Ревью `code-reviewer`: 1-й раунд **`changes requested`** (M1 offline isolation/restore; M2
  master gain/pan; M3 sample-rate race; M4 Edit not guarded; миноры) → `a755850` → дельта
  **`changes requested`** (M2 блокер: master-автоматизация/побочные эффекты `setParameter`; M4
  неполный; `error` out-параметр; ложноположительный `mutError`; тесты) → `858b600` → дельта
  **`changes requested`** (M4: остались `setMonitoringBypass`/`removeInstrument`/
  `convertTrackToMidi`/cue/submix/send/`setTrackMakeupDb`/метроном/presets/routing persist;
  `&error`; тесты) → `b3642ec` → дельта **`approve with comments`** (блокеров/мажоров нет;
  follow-up'ы ниже). **Гейт ASan на `b3642ec` (105, инкрементальная сборка):** сборка 1140 s,
  `ctest` **12/12**, **492.68 s** (integration 442.46 s, unit 3.45 s; на `858b600` 490 s — не
  канон). Targeted ASan: `A/B reference:*` 16/4 753, `master chain*` 3/111, `master loudness*`
  1/549, unit `A/B *` 6/2 258. Числа (Release, 105): unit **258 / 185 834**; `A/B reference:*`
  **16 / 4 753**; регресс зелёный (`master loudness*` 1/549, `master chain*` 3/111, `bypass:
  monitoring bypass*` 2/58, `WavExport*` 7/138, `mastering render*` 7/168, `region export*`
  6/184, `mix recipe*` 24/1 292, `mix scenes*` 13/441, `automation:*` 37/2 011, `markup:*` 23/612,
  `clip plugins*` 8/597, `Epic 4*` 6/169, `offline export restores*` 1/15); Mac fast-set 3/3;
  `--i18n` OK; `add_test=12`.
- **Что вошло:**
  - `AbReferencePlugin`: `te::Plugin` `xmlTypeName="rrsAbReference"`, system-insert в master-цепи
    после loudness meter/до master volume (как loudness meter; no-undo); read-only стриминг:
    loader thread (join в деструкторе/`stop`), `AudioFormatReader`, линейный ресемпл в session
    rate, mono→L/R/first two, bounded SPSC ring 65536 (backpressure); синхронизация по
    `rc.editTime` (`t→t`; короче — тишина, длиннее — обрезка), equal-gain crossfade ~10 мс,
    fade-out→resync→fade-in на seek/loop/stop-start/underrun; bypass в `rc.isRendering ||
    edit.isRendering()`; master mute глушит и эталон; attenuation-only match gains (`<=0`);
    атомарные счётчики; sample-rate epoch/`streamRate` (смена rate в `initialise` инвалидирует
    поток/loader re-gen; consumer не adopt чужой rate); loader failure state
    (`hasReferenceLoadError()`/`getAbReferenceInfo().error`).
  - `AbCrossfade.h` — чистая equal-gain математика (unit `A/B crossfade math…`).
  - `AudioEngine.cpp` — `createCustomPlugin` для `rrsAbReference`.
  - `Session`: `ensureMasterAbPlugin()` на open (fail-closed: «master chain is full…» ошибка при
    полной цепи; старый 16-plugin проект открывается с warning; A/B — постоянный system-slot →
    user slots 12); API `loadAbReference`/`clearAbReference`/`hasAbReference`/
    `getAbReferenceInfo`/`setAbMonitorMode`/`getAbMonitorMode`/`toggleAbReference`/
    `getAbComparison`/`startAbMeasurement`/`cancelAbMeasurement`/`isAbMeasuring`/
    `getAbMeasurementProgress`/`getAbReportSnapshot(range)`/`stopAbForRender`/
    `clearAbForRender`; A/B transient (ValueTree плагина нейтральный/без пути/измерений;
    reopen → Mix/без эталона; не в recipe/scene/notes); исключения из `getMasterPlugins`/
    `getMasterBuiltinPlugins`/`isProtectedPluginForAutomation`/recipe/scene/`pluginsExact`/
    master move/remove/automation/bypass/`masterChain` отчёта; late-install получает
    `setMasterMuted`; master mute sync глушит эталон.
  - Фоновый замер (`startAbMeasurement`): offline-isolation как у экспорта
    (`captureTransportForOfflineRender`, `clearCueMixListening`, `clearMonitoringBypass`,
    `setSoloBypassForRender(true)`, `stopAbForRender`) + restore на success/cancel/ошибке старта
    (shutdown — Edit заменяется, не восстанавливает); temp mix — offline plain render без
    monitor limiter во временный файл ОС (не `studio/Renders`, не deliverable) + `measureFile`;
    reference — потоково `te::LoudnessMeter` по span (`t→t`, короче — тишина) с **post-master
    transform** статических master volume/pan (`te::getGainsFromVolumeFaderPositionAndPan`,
    gainL/gainR к каналам reference — без мутации живых master-параметров); отказ до мутаций
    при master vol/pan automation points/recording/mode≠read (`"Disable master volume/pan
    automation before an A/B measurement."`) и при `masterMuted` (`"The master is muted: unmute
    it before an A/B measurement."`); `getAbReportSnapshot` non-finite range → invalid, `label`
    NFC; `loadAbReference` валидирует файл до `cancelAbMeasurement()`; cancel/progress ≤1 с
    (кроме длинного прохода `measureFile`); temp cleanup; `callAsync` (shared state);
    autosave/save пропускаются; Edit lock: `isEditLockedByAbMeasurement()`,
    `anyExportBusy()`/`editlock::editActionsLocked` (4-арг. перегрузка), единый
    `rejectAbMeasurementMutation` в **207** местах (save/saveAs/createNew/open/undo/redo/клипы/
    маркеры/сцены/автоматизация/плагины/MIDI/routing/input/cues/submix/метроном/transport/
    presets/service-мутаторы; out-`error` передаётся `&error`; `lastError` совпадает; `"Cannot
    modify the session while an A/B measurement is running."`); осознанно разрешены
    `cancelAbMeasurement`/`close`/A-B-управление/const-getters/`setSelectionSeconds`/
    `clearSelection`/`setAutosaveIntervalSeconds`/`setPresetDirectory`.
  - `WavExportRange::abReport` (optional) → `RenderReport` пишет `"ab"` только при явно
    переданном валидном snapshot (иначе поля нет; не из глобального состояния);
    `RegionExport`/`MainComponent` — `stopAbForRender()`/`clearAbForRender()` до/после экспорта
    (+ bypass плагина).
  - Тесты: unit +1 (`A/B crossfade math`); integration +8 базовых +8 review: `A/B reference:
    load is read-only and leaves cm root untouched`, `…switching mix/reference is sample-aligned
    and click-free`, `…matched loudness equalises integrated readings and reports deltas`,
    `…never enters render, stems, recipe or scene`, `…state is not persisted across save/open`,
    `…render report includes ab block only for matching scope`, `…master chain full refuses A/B
    loading cleanly`, `…cancel/timeout of measurement leaves no temporary deliverable` + review
    (offline playback/Solo/bypass isolation, ±6 dB/pan/asymmetric stereo/mono + automation/mute
    refusals, sample-rate 44.1/96 + reverse order, edit lock guard sweep incl. clip/marker/
    automation/undo/cue/submix/setMonitoringBypass/setTrackMakeupDb/metronome, late mute, loader
    failure, NaN range/NFC).
- **Follow-up'ы (не блокеры):** `storeMonitorLimiterState`/`loadMonitorLimiterState`/
  `ensureAudioDeviceOpen` (+ editor-хелперы `showPluginEditor`/`acquire*PluginEditor`) ещё без
  guard или private; часть cue/convert guard-тестов слабая (создавать cue/input до lock +
  проверять `lastError`); `close()` во время активного замера при `routingSavePending` может
  потерять отложенный routing; опц. M2-кейс с разными mix/ref уровнями; guard на
  transport-мутаторах (play/pause/stop/…) fail-closed — UI P4-3c учитывать; manual
  audio/click-free проверка на реальном устройстве — P4-3c; Windows-ветка не собиралась (POSIX);
  `stopAbForRender()`→Mix (Reference после экспорта не восстанавливается).
- **P4 статус:** **P4-1, P4-2, P4-3a/3b delivered**; **P4-3c** (UI A/B: панель/переключатель/
  provenance/дельта/measuring-состояния, i18n, manual checklist) — pending; next **P4-3c →
  P4-4** −13.5 LUFS/mastering UI/VST/docs; R6-9 dither — решение владельца (открыт).
  Установленная сборка `f52f156` не менялась; новая dmg — по решению владельца. `main` HEAD
  `bf40b03`.
- Детали — `EPIC9_GAPS.md` §5.6 (R6-6/8), `STUDIO_SPEC.md` 1.31.0 (§3.13.2), чек-лист —
  `MANUAL_TEST_P4.md` §`[4-3b]`, `MIXING_GUIDE.md` §8.5.

### 7.28 2026-12-24 P4-3c reference A/B panel UI — **delivered (FR-AB-1…5 UI, merge `922a110`)**

- **Пакет:** ветка `feat/p4-3c-ab-ui` от `main` `cd0da4f` (UX-спека `docs/UX_AB_REFERENCE.md`):
  `6de5706` (`feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)`) + фиксы
  ревью `c4384e9`, `9996aad`, `c5bd920` → **merge `922a110`** (`merge: P4-3c reference A/B
  panel UI, model and i18n (FR-AB-1…5)`; `--no-ff --signoff`; **16 файлов, +4 053/−6**; новые
  `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`; изменены `CMakeLists.txt`,
  `src/studio/{LastDirectoryStore.{h,cpp},Session.{h,cpp}}`, `src/ui/{EditActionLock.h,
  MainComponent.{h,cpp},UiText.{h,cpp},UiTranslationsRu.cpp}`, `tests/test_{studio,integration}
  .cpp`).
- **Ревью `code-reviewer`:** 1-й раунд **`changes requested`** (M1 selection pin не
  сбрасывался; M2 `composeRows` терял meta в measuring/cancelling; M3 raw-`this` в асинхронном
  `FileChooser` callback `chooseAbReference`; M4 selection-span без clamp по длине Edit; m1
  `Ctrl+T` на Mac; m2 repaint при смене только имени/пути эталона; m3 loader failure без
  `onStatus`; m4 прямые load-методы без проверки lock/exportBusy) → `c4384e9` (плюс найден и
  исправлен LevelMeasurer UAF в `buildConcertEdit`) → дельта `changes requested` (B1 UAF
  оставался в `beginConcertRecording`/`removeAudioTrack`/`removeCueMix`/
  `discardNewInstrumentTrack`; M1 смена `pinned` без repaint; m1 stale `localLoadError`; m2
  hotkey-тест) → `9996aad` → дельта `changes requested` (B1 early-failure `buildConcertEdit` +
  `openConcertSession` `edit.reset()` без detach; M1 тест attach метра до удаления; m1 submix
  move; m2 master-meter identity) → `c5bd920` → дельта **`approve with comments`** (блокеров/
  мажоров нет; follow-up'ы ниже).
- **Гейт ASan на `c5bd920` (105, инкрементальная сборка 1276 s):** `ctest` **12/12**,
  **`503.35 s`** (integration `453.07 s`); targeted ASan `meters:*`, `concert session:*`, `A/B
  reference:*`, `reference A/B UI panel:*` — 30 / 5 221. (На `9996aad` `501.68 s` — не канон.)
- **Числа (Release, 105):** unit **267 / 189 349** (Mac 267 / 189 336); targeted **104 / 8 740**;
  B1-тесты **2 / 43**; `concert session:*` 10/181; Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
- **Что вошло:**
  - **`ReferenceAbPanel`** — компактный бар **56 px** (3 строки 22+14+14, padding 10×3) в правой
    колонке над нижней панелью (не внутри `MixerPanel`; master-бюджет 220/22/25 и пресеты не
    тронуты); видим `!concertMode && hasEdit && (tracks>0 || hasAbReference()) && height ≥ 142
    (56+6+80)`; скрыт в concert-recording/без треков/малой высоте; контент ≥684 px с
    overflow-тирами (name ellipsis → скрытие scope-группы → icon-only load → клиппинг); row1
    `[A/B] [source] filename…` + `[Session][Selection] [MIX][REF] [Measure|Cancel] [Clear]
    [Load default] [WAV...]` (painted-чипы 22 px, hover/disabled/active/pressed, hit = rect,
    тултипы), row2 статус (hint/notMeasured/measuring NN%/measuredLine/cancelling/error/
    loadError), row3 deltas + meta (rate kHz / ch / dur / дата UTC), 2 px accent-прогресс;
    timer 15 Гц + `ChangeListener` (кэш строк, paint без чтения Session), `TooltipClient`.
  - **`abrefui` (pure `AbReferenceUiModel.h`):** приоритет `locked > exportBusy > loadError >
    empty/loaded/measured(+error)`; `classifyMeasurementDone` (`ok==true` → success; иначе
    точный `err=="Cancelled"` → cancelled; иначе error); measuring/cancelling по
    `isEditLockedByAbMeasurement()` + локальный `cancelRequested`; span `Selection` если
    `hasSelection()`, иначе `Session` (0..длина Edit) с clamp `[0, editLength]`, нормализация;
    pin Selection сбрасывается при исчезновении выделения и не «воскресает»; scope-подпись
    фиксируется на успехе; пустой `comparison.evaluated.label` → scope-подпись панели; loader
    failure (`!hasAbReference() && info.error`) → `loadError` (не empty); ошибка поверх
    валидного эталона — старый остаётся, ошибка в row2; stale `localLoadError` не маскирует
    новый async loader failure (`info.error` приоритетнее, `onStatus` один раз, без спама).
  - **Контролы:** `Load default` (`getStudioProject()->getRoot()` +
    `rrs::ab_reference::findDefaultAbReference` + `loadAbReference`; disabled без cm-корня +
    `Ab_NoProjectTip`); `WAV...` (`FileChooser *.wav`/`Kind::reference` +
    `LastDirectoryStore::Kind::reference`, callback с `SafePointer<MainComponent>` +
    `serialAtOpen` + `actionEnabled(chooseFile)`); `Clear` → `clearAbReference()` (не
    сохраняется); `MIX↔REF` → `setAbMonitorMode`/`toggleAbReference`; `Measure` →
    `startAbMeasurement(start,end,error,done)`; `Cancel` → `cancelAbMeasurement()` +
    `Ab_Cancelling`; `T`-хоткей MIX↔REF (после `anyExportBusy()`, под transport-gate, без
    модификаторов — `abHotkeyModifiersClear` вкл. `Ctrl` на macOS, repeat-guard, без эталона не
    потребляет); `setExportBusy` на чужие экспорт/стем/регион; собственный lock — панель
    активна (только Cancel), остальные панели/транспорт заблокированы `anyExportBusy()`;
    `editlock::lockedPanels` остаётся **7**; ошибки движка EN под i18n-префиксами `Ab_Failed`/
    `Ab_LoadFailed`.
  - **i18n:** 38 новых ключей `Ab_*` EN/RU (EN ASCII, RU в `UiTranslationsRu.cpp`, бюджеты;
    `Common_Cancel`/`Fx_BusyText` переиспользованы); `last directory: reference`.
  - **Session (bonus P4-3c, LevelMeasurer UAF):** найдена и исправлена причина «спина»
    `LevelMeasurer::removeClient` в `Session::close()` — dangling meter-клиенты при удалении/
    пересборке треков: `detachMeters()` перед **каждым** `edit->deleteTrack` (`removeAudioTrack`,
    `buildConcertEdit`, `beginConcertRecording`, `discardNewInstrumentTrack`, `removeCueMix`),
    early-failure `buildConcertEdit` больше не привязывает метры (detached,
    `metersTrackCount==-1`), `openConcertSession` failure-ветки (`persist=false && !reopen` —
    `detachMeters()` + partial Edit; `persist=true` — `detachMeters()` перед reset),
    `beginConcertRecording` failure `track==nullptr` — defensive detach до reset;
    `refreshMetersIfNeeded()` сверяет `metersMatchCurrentTracks()` (размер/порядок/`measurer ==
    &track->getLevelMeterPlugin()->measurer` + master identity `masterMeterPlugin` в master
    list), refresh после `addTrackToSubmix`/`removeTrackFromSubmix`; defensive `detachMeters()`
    (removeClient только для живого measurer); test-hook `setConcertBuildFailForTests`;
    ASan-регрессы (`meters: track deletion paths detach and re-attach meter clients (P4-3c B1)`
    1/10, `concert session: build failure leaves meters detached and close is safe (P4-3c B1)`).
  - **Тесты:** unit `A/B UI model:*` (8 `TEST_CASE` — grep на `922a110`), i18n-бюджеты 38
    ключей, `last directory: reference`, `mixer layout` регресс; integration `reference A/B UI
    panel:*` (3 `TEST_CASE`: load default/choose/clear/measure/cancel/error/loader fail/export
    busy/visibility, pin/meta/repaint/`Ctrl+T`/span clamp), `A/B reference:*` 16/4 753, `meters:*`,
    `concert session:*`; регресс `master loudness*`, `master chain*`, `WavExport*`, `region
    export*`, `mastering render*`, `automation:*`, `clipEdits:*`, `markup:*` — зелёные.
- **Follow-up'ы (не блокеры):** B1-тесты на фиксированных 150 ms (сделать polling до условия/
  дедлайн или хук refresh); `hasTrackMeterClientForTests()` проверяет непустой measurer, а не
  identity с живым плагином (move-кейс); defensive `detachMeters()` — fallback, не строгая
  гарантия (при желании — проверка всех `LevelMeterPlugin`/generation identity);
  `metersMatchCurrentTracks()` не проверяет master при `masterMeter==nullptr` (валидирует
  `ensureMasterMeterClient`); `decideAbHotkey`/`keyPressed` e2e тест; Session-мутаторы без guard
  (`storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen`, editor-хелперы
  `showPluginEditor`/`acquire*PluginEditor`); слабые cue/convert guard-тесты (precondition до
  lock + `lastError`); `close()` при активном замере + `routingSavePending` edge; `ab`-блок в
  отчёте из GUI v1 не пишется (`WavExportRange::abReport` не передаётся);
  `getAbReferenceInfo().measured` не заполняется (UI берёт `comparison.referenceMeasured`);
  Windows-ветка не собиралась; ручной звук/click-free — вручную.
- **P4 статус:** **P4-3 полностью доставлен в части кода (P4-3a `d94d6c8` + P4-3b `bf40b03` +
  P4-3c `922a110`)**; ручная приёмка `[4-3c]` (визуал/RU/click-free MIX↔REF/T на реальном
  устройстве, сессия `lissa-day-041226` read-only) — pending у владельца; новая dmg — по
  решению владельца; next **P4-4** −13.5 LUFS/mastering UI/VST/docs → P5 → P0.5b → R → агент;
  P2-1e; R6-9 dither — решение владельца (открыт). Установленная сборка `f52f156` не менялась.
  `main` HEAD `922a110`.
- Детали — `EPIC9_GAPS.md` §5.6 (R6-6/8), `STUDIO_SPEC.md` 1.32.0 (§3.13.2), чек-лист —
  `MANUAL_TEST_P4.md` §`[4-3c]`, `MIXING_GUIDE.md` §8.5, `USAGE_RU.md` §18.

### 7.29 2026-12-24 P4-4 per-session mastering settings and dialog — **delivered (FR-MM-10, FR-MST-2/5/7, R6-9; merge `804fac8`)**

- **Пакет:** ветка `feat/p4-4-mastering` от `main` `b707f37` (UX-спека
  `docs/UX_MASTERING_SETTINGS.md`): `40a3902`
  (`feat(studio): P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`) +
  фиксы ревью `075f7c4` (M1 + m1–m4), `57a6f4d` (M-new + m-a–m-e) → **merge `804fac8`**
  (`merge: P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`; `--no-ff
  --signoff`; **21 файл, +3 459/−121**; новые `src/studio/MasteringTargets.h`,
  `src/ui/MasteringSettingsModel.h`, `src/ui/MasteringSettingsDialog.{h,cpp}`,
  `src/ui/ActionRowLayout.h`, `assets/icons/sliders-horizontal.svg`).
- **Ревью `code-reviewer`:** 1-й раунд **`changes requested`** (M1 — `--true-peak` на
  plain-сессии не включал `normaliseByLUFS`, флаг инертен; m1 — rollback при ошибке `save()`
  оставлял failed-транзакцию в redo; m2 — callback диалога без `sessionSerial`; m3 —
  тест-гэпы/точность/CLI-бинарник; m4 — locale-зависимый `strtod` в `parseNumeric`) →
  `075f7c4` → дельта `changes requested` (M-new — `saveInternal(false)` без лифта monitoring
  bypass/bus-listen → временное состояние утекало в `.tracktionedit` + bypass оставался; m-a —
  порядок проверок в callback; m-b — тест silent-rename-fail; m-c — fallback текста ошибки;
  m-d — CLI-парсер `strtod`; m-e — ниты) → `57a6f4d` → дельта **`approve with comments`**
  (блокеров/мажоров нет; follow-up'ы ниже).
- **Гейт ASan на `57a6f4d` (105, инкрементально):** сборка `1 377 s`, `ctest` **12/12**,
  **`513.82 s`** (integration `463.77 s`); targeted ASan `mastering settings:*`,
  `mastering render*`, `WavExport*`, `A/B reference:*` — 40/40 (5 513).
- **Числа (Release, 105):** unit **271 / 193 303** (Mac 271 / 193 290); `mastering settings:*`
  **10/10 (454)**; регресс **150/150 (10 131)** (`mastering render*`, `WavExport*`, `region
  export*`, `stems export*`, `A/B reference*`, `reference A/B UI panel*`, `mix recipe*`, `mix
  scenes*`, `automation:*`, `markup:*`, `meters:*`, `concert session:*`); Mac fast-set 3/3;
  `--i18n` OK; `add_test=12`.
- **Что вошло:**
  - **`MasteringTargets.h` (pure):** `WavExportMastering`/`defaultMastering()` (перенесены из
    `WavExport.h`, имена сохранены) + `MasteringSettings`,
    `masteringtargets::{validate, parseNumeric, canonicalize, toJson, fromJson, sameSettings,
    toWavExportMastering, applyCliOverrides, CliOverrides}`; диапазоны target **−70.0…0.0**,
    ceiling **−30.0…0.0**, defaults `{true, −13.5, true, −1.0, false}`; `parseNumeric` — ручной
    ASCII decimal-парсер без locale (`strtod`), принимает `,`/`.`, отвергает
    exponent/leading dot/мусор; JSON 5 ключей (`normaliseByLUFS`, `normaliseToLevelDb`,
    `limitTruePeak`, `truePeakCeilingDb`, `dither`), per-field default при отсутствии/битом,
    `dither` всегда false; **canonicalize** — хранимые цели квантуются к **0.1 дБ**;
    `applyCliOverrides`: `--normalise-lufs [target]` → `normaliseByLUFS=true` + target;
    **`--true-peak [ceiling]` → `normaliseByLUFS=true` + `limitTruePeak=true` + ceiling**;
    `--plain-render` → оба false; конфликт `--plain-render` + mastering-флаги — exit 2.
  - **Session:** корневое свойство `.tracktionedit` **`rrsMasteringTargets`** (JSON; не
    recipe/scene/notes/app-settings; per-field default/dither false при чтении; переживает
    save/open); `getMasteringSettings()` / `setMasteringSettings(settings, error)` (+ алиасы
    `get/setMasteringTargets`, `masteringForSession`); валидация до мутации; одна
    undo-транзакция `"Mastering settings"` + save; равное значение — no-op; A/B guard
    (`rejectAbMeasurementMutation("change mastering targets", &error)`); **тихое сохранение**
    `saveInternalQuietLiftingTransients()` — как `save()` снимает monitoring bypass и
    bus-listen до записи, без модалок, подтверждает реальную запись (timestamp/probe + clean);
    откат при ошибке через `undoCurrentTransactionOnly()` (без redo-мусора) + восстановление
    dirty (`resetChangedStatus` если было clean); fallback-ошибка `"Could not save the
    session."`; stored-цели квантуются к 0.1 дБ (`canonicalize`).
  - **CLI (`main.cpp`):** база = `session.getMasteringSettings()` если Edit открыт, иначе
    `defaultMastering()`; `applyCliOverrides` поверх; флаги в сессию не пишутся; значения —
    `parseNumeric` (`,`/`.`; без экспоненты); прежние диапазоны/тексты ошибок/exit 2 сохранены.
    Проверено бинарём на 105: plain-сессия (`false/-15/false/-2`) + `--true-peak -0,5` → отчёт
    `normaliseByLUFS:true, normaliseToLevelDb:-15.0, limitTruePeak:true, truePeakCeilingDb:-0.5,
    dither:false`; `--plain-render` → оба false; `--normalise-lufs -14,5` → `-14.5`;
    `.tracktionedit` md5 не изменился.
  - **GUI:** `MainComponent::exportSession`/`exportRegion`/Markup `Export mix` используют
    `masteringForSession(session)`; `beginWavExport` больше не подставляет
    `defaultMastering()`; стемы/multitrack/raw — без mastering (как было); отчёт `targets.*` =
    фактические значения рендера; `dither` всегда false.
  - **UI:** `MasteringSettingsDialog` — модальный 440×330 (`DialogWindow::LaunchOptions`,
    native title bar, Esc=Cancel, Enter=OK, root-focus, explicit Tab 1..7):
    `[x] Normalise by LUFS` (слот 190) + `Target (LUFS)` (96) + TextEditor 72×22 + hint −70…0;
    `[x] Limit true peak` + `Ceiling (dBTP)` + TextEditor + hint −30…0; статичная строка
    `Dither: off (24-bit)` без тумблера + тултип; caveat hold-back (gain hold-back, не
    brickwall) + CLI-override note; строка сообщения (error/plain hint); `Reset to defaults` |
    `Cancel` | `OK` (primary); состояния default/dirty/plain/invalid/saving-failed/no-change;
    валидация (`,`→`.`, строгий парсинг, диапазон, фокус в проблемное поле, диалог открыт);
    OK → `setMasteringSettings` → Close + статусы (`Mst_SavedStatus`/`Mst_SavedNoCeilingStatus`/
    `Mst_SavedPlainStatus`/`Mst_SaveFailed{error}` — диалог открыт); Reset — только поля;
    Cancel/Esc — ничего; stored канонизируется в ctor.
  - **Точки входа:** icon-only `masteringButton` (`assets/icons/sliders-horizontal.svg`) в
    тулбаре `MainComponent` после `stemsButton`, тултип `Main_MasteringTip`; пункт
    `Mastering settings...` (`Marker_MenuMastering`, id 4) в `MarkerListPanel::showExportMenu`
    через `onOpenMasteringSettings`; disabled при `anyExportBusy()` (вкл. A/B-замер) и без
    сессии; `openMasteringSettings()` захватывает `sessionSerial` + `SafePointer` в callback
    (serial проверяется первым → тихий отказ при смене/закрытии сессии, затем
    `Common_NoOpenSession`); `ActionRowLayout.h` — адаптивный gap (8→6), чтобы 5-я кнопка
    группы не давала второй ряд на 1100×820 (EN/RU).
  - **i18n:** **28 новых ключей** EN/RU (`Main_BtnMastering`, `Main_MasteringTip`,
    `Marker_MenuMastering`, `Mst_*`), переиспользованы `Common_Ok`/`Common_Cancel`; `--i18n` OK;
    бюджеты unit.
  - **Тесты:** unit 271 / 193 303 (+4 cases: model, UI model, 28-key budgets, action-row
    1100×820); integration `mastering settings:*` 10/10 (454): per-session targets save/open и
    не в recipe/scene/notes, GUI-рендер/отчёт, CLI override (вкл. plain+`--true-peak`), invalid
    refused без мутации, undo/no-op, A/B guard, save-failure rollback (вкл. silent rename
    fail), bypass/bus-listen lift before quiet save, dialog phase/precision/no-change; регресс
    150/150 (10 131).
  - **Документы:** `docs/PLUGIN_SET.md` (FR-MM-15) — каркас: цели, критерии допуска,
    процедура проверки, «Кандидаты: проверенные — TBD», установка/скан, путь без плагина
    (`cm`/ffmpeg); бинарники не бандлятся; конкретные имена кандидатов **не утверждены**.
- **Решения:** **R6-9 dither** — подтверждено **off at 24-bit** (фиксировано, без тумблера/CLI
  v1; `targets.dither=false`); **brickwall/−13.5 LUFS** — свой DSP не пишем (NG9/D34), внешний
  лимитер в мастер-цепи через существующий хост или `cm`/ffmpeg вне студии;
  **per-session mastering targets** — в свойстве Edit `rrsMasteringTargets`; **precedence** CLI
  > session > defaults; stored-цели квантуются 0.1 дБ, CLI override и отчёт рендера — точные.
- **Follow-up'ы (не блокеры):** свести лифт bypass/bus-listen в один приватный хелпер
  (`save()`/`saveAs()`/quiet; `saveVerified()` pre-existing без лифта); в `USAGE` отметить
  CLI-формат чисел (`,`/`.`, без экспоненты/ведущей точки); убрать мёртвую ветку
  `editFile == File()` в helper / ранний выход `isWriteSuppressed()` до probe; pre-existing
  флейка `bypass: autosave lifts and restores the monitoring bypass` (2/8 прогонов на Mac под
  нагрузкой — не P4-4); реальный запуск диалога/модальность — ручной пункт; silent-fail тест на
  root/Windows пропускается (`MESSAGE`); Windows-ветка не собиралась. Ранее открытые
  follow-up'ы P4-1..P4-3 — сохраняются (§7.25–§7.28).
- **P4 статус:** **P4 (P4-1..P4-4) полностью доставлен в части кода**; ручная приёмка P4
  (`MANUAL_TEST_P4.md` `[4-1]`–`[4-4]`, вкл. визуал диалога/тулбара/RU) — pending у владельца;
  новая dmg — по решению владельца. Установленная `f52f156` не менялась. Next: **P5** → P0.5b →
  R → агент; **P2-1e**. `main` HEAD `804fac8`.
- Детали — `EPIC9_GAPS.md` §5.6 (R6-2/7/8/9, статус-блок P4-4), `STUDIO_SPEC.md` 1.33.0 (§3.13),
  чек-лист — `MANUAL_TEST_P4.md` §9 `[4-4]`, `PLUGIN_SET.md`, `USAGE_RU.md` §19, `MIXING_GUIDE.md`
  §8.4/§8.5.

### 7.30 2026-12-24 P2-1e verification (extra tests) — **delivered (FR-AUT-7; merge `fdf16e6`)**

- **Пакет:** ветка `feat/p2-1e-verification` от `main` `762f4da`: `e9672f3` (`test(studio): P2-1e
  verification — track/pair renders, reopen/relocation, master/pair orphan, master mute pan…`) +
  минор-фикс `2c9a180` → **merge `fdf16e6`** (`merge: P2-1e verification — render, relocation,
  orphan and mute/solo audio tests (FR-AUT-7)`; `--no-ff --signoff`; только
  `tests/test_integration.cpp`, **+655**).
- **Ревью `code-reviewer`:** **`approve with comments`** на `e9672f3` (блокеров/мажоров нет;
  миноры m1–m4 закрыты `2c9a180`: структурная проверка `notes.json` — перезапись через маркер,
  `REQUIRE` existence/non-empty, JSON `routing`/`markers`/`linkGroups`, рекурсивно нет
  `points`/`paramID`/`paramId`; повторный reopen orphan-ghost'ов — третий open, оба ghost'а +
  `count==2` + валидные кривые; комментарий pair-pan margin ~7.2 дБ; pair volume
  `Approx(12.0).epsilon(0.15)`).
- **Гейт ASan на `2c9a180` (105, инкрементально):** `ctest` **12/12**, **`521.51 s`**
  (integration `471.41 s`, unit `3.50 s`); targeted ASan `automation:*` **42/42 (2 272)**.
- **Числа (Release, 105):** unit **271 / 193 303**; новые P2-1e **5/5 (262 assertions)**;
  `automation:*` **42/42 (2 273)**; регресс **80/80 (7 497)** (`mix recipe*`, `mix scenes*`,
  `clipEdits:*`/`clip edits:*`, `plugin transfer*`, `WavExport*`, `A/B reference:*`,
  `reference A/B UI panel:*`); Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
- **Что добавлено (5 integration-тестов, `automation:*`):**
  1. `automation: track volume and linked pair curves change the render (measured >= 1 dB RMS,
     P2-1e)` — track volume **12.00 дБ** (`Approx(12.0).epsilon(0.15)`), pair volume **12.00 дБ**,
     pair pan ±1 shift **7.23 дБ** (участники разных уровней).
  2. `automation: curves and modes survive reopen and a moved session directory (FR-AUT-7,
     P2-1e)` — vocal volume/pan, pair volume/pan, master volume/pan, track `touch`/master
     `latch`; save → reopen; копия каталога проекта → удаление оригинала → open с нового пути
     (`sourceFile.existsAsFile()` — re-point audiofiles) → изменение master pan + `write` → save
     → повторный reopen; `notes.json` без второй копии кривых.
  3. `automation: orphan curves on the master and a linked pair still open, warn and are
     preserved (FR-AUT-7, P2-1e)` — ghost'ы напрямую в ValueTree (pair member + master), оба
     warning `ignored orphan automation curve for missing parameter '…'`,
     `getIgnoredOrphanAutomationCount()==2`, валидные кривые живы; после save + третьего reopen
     оба ghost'а на диске + `count==2`.
  4. `automation: master mute silences the render with a master pan curve (P2-1e)` — слышно →
     mute → peak < 0.001 → unmute → слышно, кривая не тронута.
  5. `automation: a muted track renders silent with a volume curve and solo keeps the curve
     (P2-1e)` — explicit mute + volume curve → рендер тихий, кривая на месте; solo другого трека
     не трогает explicit mute/кривую; un-solo восстанавливает уровень.
- **Аудит:** прод-багов не найдено; новый тест падал SIGSEGV из-за удержания
  `VolumeAndPanPlugin::Ptr` через `session.close()` — исправлено тестовым скоупом (как P2-2a).
  Существующие тесты не ослаблены (0 удалений).
- **Статус:** **P2-1 (1a–1e) полностью доставлен в коде**; ручная приёмка P2 на установленной
  сборке `f52f156` — **pending у владельца**; новая dmg — по решению владельца.
- **Детали:** `EPIC9_GAPS.md` §5.4z10/§5.5; `STUDIO_SPEC.md` 1.34.0; `MANUAL_TEST_P2.md`
  `[1e]`/статус.

### 7.31 2026-12-24 FR-MM-15 — кандидаты PLUGIN_SET §4 (scout, проверено по докам; on-site pending)

- **Статус:** **partial** — каркас + кандидаты, проверенные по докам/пакетам (`scout` отчёт
  2026-12-24); on-site-проверки (state ≤ 2 MiB, скан/загрузка, рендер −13.5/TP, mono) —
  **pending** (P5-1); **бинарники не бандлятся** (NFR-L-5); ADR 0006 planned.
- **Что записано в `docs/PLUGIN_SET.md` §4:**
  - **#1 x42-limiter / dpl.lv2 v0.7.3** (x42 / Robin Gareus, **GPL-3.0**, LV2 mono+stereo,
    standalone): true-peak toggle (4× ключ), ceiling = threshold −10…0 дБ шаг 0.1 (default −1.0),
    release 1 мс…1 с, input gain, GR-метр, latency 1.2 мс @48k, lookahead/attack не регулируются;
    macOS офиц. pkg universal arm64+x86_64 → `/Library/Audio/Plug-Ins/LV2/dpl.lv2`; Linux офиц.
    tar.gz x86_64 + apt `x42-plugins`. Проверить на месте: state ≤ 2 MiB, скан/загрузка на
    macOS, LV2-редактор CocoaUI/GL, identity `Robin Gareus | x42-dpl - Digital Peak Limiter
    Stereo | LV2`, рендер −13.5/TP, mono `dpl:mono`.
  - **#2 LSP Limiter (`lsp-plugins` 1.2.38)** (Vladimir Sadovnikov, **LGPL-3.0**,
    CLAP/LADSPA/LV2/VST2/VST3/standalone): Linux офиц. архив LV2+VST3; macOS — только сборка из
    исходников (`gmake config FEATURES="lv2 ui"`, платформа экспериментальная); True Peak-режимы
    oversampling 16/24-bit с **1.2.24** — apt-версия **1.2.14** их не имеет; lookahead
    0.1…20 мс, attack/release, 12 режимов, ALR, stereo link 0…100 %, mono/stereo/sidechain/
    multiband; мануал: при некоторых настройках выход может превысить threshold.
  - **LoudMax v1.47** (Thomas Mundt, closed freeware; запрет распространения/модификации без
    разрешения; macOS AU/VST3 universal notarized, Linux только LADSPA — студией не хостится):
    look-ahead brickwall, thr+output, GR, auto-release, ISP true-peak; предупреждение автора —
    под −1.0 dBTP ставить output −1.2…−1.5. **macOS-only, требует решения владельца**, без
    бинарников.
  - **Apple AUPeakLimiter** — текущий baseline (sample-peak, ceiling 0 dBFS фикс, Pre-Gain/
    attack/release/limiting amount; TP не гарантирует — замер +0.057 dBTP при Pre-Gain +20 дБ).
  - **Отклонены:** Calf Limiter (EOL, нет macOS, sample-peak), MDA Limiter (не brickwall), TDR
    Nova (dynamic EQ), D16 Frontier (нет Linux, регистрация), Kilohearts Limiter (нет Linux, нет
    TP), Melda MFreeFXBundle (нет лимитера), ReaPlugs (Windows VST2), Airwindows (клипперы, VST2/
    no VST3), calfNXT (Linux-only VST3 + сборка), zam-plugins (GPL-2.0-only несовместима с AGPLv3
    при бандле; нет macOS сборок), zita-dpl1 (standalone, не плагин).
- **Путь без плагина (§6):** студия отдаёт WAV 24/48; `cm master`/`deliver` (свой детерминированный
  true-peak look-ahead лимитер: `src/concert_master/dsp/limiter.py`, `master/chain.py`,
  `--target-lufs/--target-tp/--limiter-ceiling`, 4×/32× envelope, TP ≤ ceiling+0.05 дБ по 8×
  метру; доставка MP3 через pinned FFmpeg) или ffmpeg (`loudnorm`/`alimiter`) — вне студии.
  `limitTruePeak` рендера — hold-back усиления, не brickwall; цель −13.5 без лимитера
  недостижима (реальный релиз Doob — −18.4…−20.8 LUFS при TP −1.0; с AUPeakLimiter+компрессором
  — −13.50/≤−1.0).
- **Юридические заметки (§4.4):** хостинг через публичные API — не производная (прецедент Ardour
  Plugin Clarification); бандлить нельзя (NFR-L-5); GPL-3.0/LGPL-3.0/MIT при отсутствии
  бандлинга ок (in-process D23); GPL-2.0-only (zam) — не включать в NOTICE/зависимости; closed
  freeware — только ссылка/имя по решению владельца; юридический гейт §7.6 остаётся.
- **Процедура §3:** добавлен on-site-список (state ≤ 2 MiB, реальный скан/загрузка/рендер −13.5/TP
  перекрёстно `ffmpeg ebur128`; на Linux-105 уже видны 447 LV2 при пустом HOME — LSP 1.2.14/x42
  20230915/Calf/MDA; mono).
- **Факт о LV2 исправлен в доках:** `RAW_RADIO_STUDIO_ENABLE_LV2` по умолчанию **ON**
  (`JUCE_PLUGINHOST_LV2=1` на всех таргетах, вкл. macOS; отключается `OFF`); VST3 всегда, AU —
  только macOS, VST2/CLAP не поддерживаются.
- **Детали:** `EPIC9_GAPS.md` §5.6; `STUDIO_SPEC.md` 1.34.0; `PLAN_STUDIO_LEVEL.md` §5.5;
  `MIXING_GUIDE.md` §8.3–8.4/§9.2.

### 7.32 2026-12-24 P5-0 docs — ADR 0006 Accepted, mono-check spec (`MONO_CHECK`), P5 manual skeleton

- **Статус:** **P5-0 docs — доставлено (docs-only; кода нет).** Коммит `docs: P5-0 — ADR 0006,
  mono-check spec and P5 manual skeleton` на `main` (локально, см. `git log`). **P5-1..P5-4
  pending**; ручная приёмка P2/P4 у владельца не менялась.
- **ADR 0006 Accepted** — `docs/adr/0006-stereo-spread-and-own-plugins.md` (дата 2026-12-24,
  решения владельца D34/FR-MM-17 от 2026-12-19; D-строка D34; FR-MM-17, FR-MM-2/NG9, FR-MM-15,
  NFR-L-5): (1) ядро без своего DSP ширины; (2) внешние плагины — существующим публичным хостом
  (VST3/LV2/AU, in-process D23, скан out-of-process; `PLUGIN_SET.md`, бинарники не в репо);
  (3) свой плагин (Haas/channel delay/doubler) — отдельный репозиторий (имя-дефолт
  `raw-radio/raw-radio-studio-stereo`, обсуждаемо; remote создаёт владелец), AGPLv3, JUCE 9.0.3
  pinned + CMake, Tracktion не используется, VST3 macOS arm64 + Linux x86_64 + AU macOS, LV2 не
  экспортируется (вне v1), параметры amount/width, delay, decay/feedback, mono compatibility
  (+ mix, опц. low-cut), stable parameter IDs, mono-safe by design, state ≪ 2 MiB, хостится
  студией как сторонний (без специальных путей/бандла); (4) моно-проверка — измерение движковым
  `te::LoudnessMeter` на свёрнутом моно (не процессор/DSP), `--measure`/отчёт + ручная
  прослушка; (5) `NOTICE`/`LICENSES`/`DEPENDENCIES` студии не меняются; (6) уточнение
  NG9/FR-MM-2 и D34/FR-MM-17; (7) out of scope: split+clip на концертной сессии, clip/instrument
  automation, LV2-экспорт, бандлинг, свой brickwall (P4-4). Строка `0006` в `docs/adr/README.md`
  — Accepted.
- **MONO_CHECK spec (P5-3.1, код pending)** — `docs/MONO_CHECK.md`: свёртка канон
  `mono = 0.5 * (L + R)` (−3 дБ-компенсация), моно-файл = сам сигнал; **аддитивные** поля в
  `WavExport::WavFileMeasurements` (`Measurements`), `--measure` JSON и `.report.json`
  `measured`: `monoSumIntegratedLufs` (LUFS-I), `monoSumTruePeakDb` (dBTP),
  `deltaStereoMonoLu` (`monoSumIntegratedLufs − integratedLufs`; моно-файл → `0.0`, неконечное →
  `0.0`); существующие поля/`ok`/`measureError`/блоки отчёта не меняются; невалидный/тихий —
  существующий контракт (`valid=false` + `error`; `--measure` exit 1 без JSON; отчёт `ok:false`,
  `measured:null`, `measureError`); интерпретация — ориентир (заметное падение ≈ −1…−2 LU или
  рост TP моно-суммы → уменьшить width/delay, проверить mono-compat), **не авто-гейт**;
  CLI/отчёт v1, **UI-контрола/кнопки нет** (решение (c) 2026-12-24), ручной пункт чек-листа;
  unit (арифметика свёртки/дельты, моно-файл=0, антифаза/коррелированный стерео) + integration
  (движковый эталон, `--measure` JSON, моно-файл delta=0, регресс отчётов) в двух существующих
  бинарях, `add_test=12` не растёт; NG9-обоснование — измерение движковым метром.
- **MANUAL_TEST_P5.md** — скелет (статусы пакетов P5-0..P5-4; безопасность — копии в
  `$TMPDIR/raw-radio-p5/`); разделы `[5-0]` docs, `[5-1]` внешний плагин (x42/LSP — кандидаты
  `PLUGIN_SET.md` §4, on-site pending; скан/вставка трек/шина/мастер, state в сцену/рецепт,
  `--verify`, рендер, автоматизация в лейне), `[5-2]` свой плагин (отдельный репо, установка
  пользователем, скан, трек/шина/мастер, mono-safe), `[5-3]` моно-проверка (`--measure` поля,
  дельта, моно-файл, ручная прослушка, «как не делать»), `[5-4]` приёмка/сборка — **пункты
  заполнятся по мере реализации; пока не выполнять как принятые**.
- **Прочие доки:** `STUDIO_SPEC.md` **1.35.0** (delivery note P5-0 docs; NG9/FR-MM-2/FR-MM-15/
  FR-MM-17/D34 §12 — ADR 0006 Accepted, MONO_CHECK; changelog `[1.35.0]`);
  `PLAN_STUDIO_LEVEL.md` §5.5 (P5-0.1/0.2/0.3/0.4 done, next P5-3.1/P5-1; шапка/таблица §9/риск
  15); `EPIC9_GAPS.md` §5.3/§5.6 (FR-MM-15/FR-MM-17/NG9; P5-0 done; P5-1..4 pending);
  `PLUGIN_SET.md` §4.2 (кандидаты ширины TBD; ссылки на MONO_CHECK/ADR 0006);
  `MIXING_GUIDE.md` §6.1 (ссылки на P5-0 docs); `docs/README.md` (ссылки `adr/0006`,
  `MONO_CHECK.md`, `MANUAL_TEST_P5.md`, 1.35.0); `HANDOFF_NEXT_SESSION.md` (снимок/очередь/
  промпт).
- **Детали:** `PLAN_STUDIO_LEVEL.md` §5.5; `EPIC9_GAPS.md` §5.6; `STUDIO_SPEC.md` 1.35.0;
  `PLUGIN_SET.md`; `MONO_CHECK.md`; `MANUAL_TEST_P5.md`; `adr/0006-stereo-spread-and-own-plugins.md`.

### 7.33 2026-12-24 P5-3.1 mono-check measurement — **delivered (FR-MM-17, NG9; merge `3f0acce`)**

- **Статус:** **P5-3.1 доставлен merge `3f0acce`** (ветка `feat/p5-3-mono-check` от `main`
  `45054a5` (P5-0 docs): `51962f8`
  (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) + `3284b4c`
  (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`) → **merge `3f0acce`**
  (`merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report
  (FR-MM-17, NG9)`; `--no-ff --signoff`; **8 файлов, +362/−1**; новый `src/studio/MonoSum.h`)).
  **FR-MM-17 — partial** (моно-измерение доставлено; stereo-spread tooling pending: P5-1
  on-site внешний плагин, P5-2 свой плагин, P5-3.4 гайд/примеры). **FR-MM-15 — unchanged
  (partial).** Ручная приёмка `[5-3]` на новой сборке — pending у владельца; новая dmg — по
  решению владельца (установленная `f52f156` не менялась).
- **Ревью `code-reviewer`:** **`approve with comments`** на `3284b4c` (блокеров/мажоров нет):
  - **F1** — док-рассинхрон `MONO_CHECK.md` §2/§3/§4/§5/§7: описывал 1-канальный метр, код —
    **2-канальный dual-mono** → закрыт этим docs-коммитом (см. ниже «Доки»);
  - **m1** — нет автотеста CLI `--measure` (ручная проверка на бинаре = ок) — follow-up;
  - **m2** — `monoBuffer` аллоцируется и для моно-файла (безвредно) — follow-up.
- **ASan-гейт на `3284b4c` (105, инкрементально):** сборка `1 366 s`, `ctest` **12/12**,
  **`527.53 s`** (integration `473.45 s`, unit `7.43 s`); targeted ASan `mono check:*`,
  `mastering render*`, `WavExport*`, `render report*`, `region export*`, `stems export*`,
  `A/B reference:*` — **41/5 376**.
- **Числа (Release, 105):** unit **272 / 193 325** (Mac 272 / 193 312); targeted 41 cases
  (5 374 assertions); Mac fast-set 3/3; `--i18n` OK; `add_test=12`; регресс — существующие
  тесты не ослаблены.
- **Что вошло:**
  - **`src/studio/MonoSum.h`** (pure inline): `foldGain = 0.5f`, `foldSample(L,R) = 0.5*(L+R)`,
    `foldStereoToMono`, `computeDeltaStereoMonoLu` (неконечное → 0).
  - **`WavExport.h/.cpp`:** `WavFileMeasurements` (`Measurements`) аддитивно
    `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`
    (`= monoSumIntegratedLufs − integratedLufs`). `measureFileControlled` (общий путь
    `--measure` и фонового замера отчёта): один потоковый проход (`blockSize = 16384`, без
    загрузки в память), **второй `te::LoudnessMeter` (2 канала)** на свёрнутом моно:
    `mono = 0.5*(L+R)` **дублируется в L и R** (dual-mono → BS.1770 суммирует каналы как у
    стерео-файла); для моно-файла второй метр не создаётся — поля копируются из
    `integratedLufs`/`truePeakDb`, `delta = 0`; `>2` каналов — сворачиваются только первые
    L/R (существующий стерео-`integratedLufs` при >2 каналах по-прежнему считает все каналы —
    оговорка); `monoSumTruePeakDb` — TP свёрнутого сигнала (дублирование TP не меняет);
    существующие поля/`valid`/`error`/cancel не тронуты; NG9 — только движковый метр.
  - **`RenderReport.h/.cpp`:** те же 3 поля в JSON `measured` аддитивно; при `measureError` —
    `measured:null`, `ok:false`, `measureError`, новых ключей нет; `ok`/`targets`/
    `masterChain`/`selection`/`ab` не изменены.
  - **`src/main.cpp`:** `--measure` JSON печатает 3 поля аддитивно (usage — только
    комментарий-шапка; пользовательского `--help` по полям нет).
  - **Тесты:** unit `mono check: fold-down arithmetic and stereo/mono delta` (17),
    `render report:*` (81, вкл. failure без новых ключей); integration `mono check: engine
    meter on folded mono and delta contract` (реальные WAV + движковый метр: correlated /
    anti-phase / wide / mono / 4 канала / тишина / отсутствующий файл), `mastering render:*`
    расширен полями `measured`; регресс 41/5 374.
  - **Фактические значения** (48 кГц/24 бит, 1.5 с, амплитуда 0.5; движковый метр):
    correlated `L=R` (440 Гц) → `delta = 0.0`, `monoSumIntegratedLufs = −6.7036` (=
    `integratedLufs`), `monoSumTruePeakDb = −6.0206` (= TP); wide (L 440 / R 660) →
    `delta = −3.0104`, `monoSum = −9.6367` (стерео `−6.6263`), TP `−6.439`; anti-phase
    (`L=−R`) → `monoSum = −100` (floor), TP `−100`, `delta = −93.2964`; моно-файл → поля =
    существующим, `delta = 0.0`; hard-panned/односторонний стерео → `delta ≈ −3.01 LU`
    (важно для интерпретации); 4 канала → `monoSum` не зависит от ch3/ch4 (равен
    correlated stereo-измерению); тишина → `−100/−100`, `delta = 0`; отсутствующий файл →
    invalid (как раньше).
- **Доки синхронизированы (F1):** `MONO_CHECK.md` — §2 (dual-mono + причина BS.1770 +
  оговорка `>2`), §3 (dual-mono чтение; абсолютные LUFS моно-файла и dual-mono не сравнивать
  напрямую), §4/§7 (фактические числа + интерпретация: `delta ≈ 0`; ≈ −3 LU уже для
  wide/hard-panned; антифаза → floor; −1…−2 LU — ориентир, не авто-гейт), §5 (поверхность:
  `--measure` JSON и `.report.json` `measured`; пользовательского `--help` по полям нет),
  §7 (тесты/гейты), шапка-статус; `MANUAL_TEST_P5.md` (`[5-3]` заполнен, факт-блок,
  ограничения); `MIXING_GUIDE.md` §6.1 (таблица чтения `deltaStereoMonoLu`) и §10.2 (строка
  «Моно»); `USAGE_RU.md`/`USAGE.md`; `PLAN_STUDIO_LEVEL.md` §5.5 (P5-3.1 done `3f0acce`, next
  P5-1 on-site + P5-3.4, P5-2); `EPIC9_GAPS.md` §5.6/история; `STUDIO_SPEC.md` **1.36.0**
  (delivery note, FR-MM-17 partial, changelog `[1.36.0]`); `docs/README.md`;
  `HANDOFF_NEXT_SESSION.md`.
- **Follow-up'ы (не блокеры):** F1 docs-синк (этот коммит); m1 — автотест/смоук CLI
  `--measure`; m2 — не аллоцировать `monoBuffer` для моно-файла; P5-1 on-site внешних
  плагинов; P5-2 свой плагин; P5-3.4 гайд/примеры `MIXING_GUIDE §6.1`; ручная приёмка
  `[5-3]` на новой сборке.
- **Детали:** `MONO_CHECK.md`; `EPIC9_GAPS.md` §5.5/§5.6; `STUDIO_SPEC.md` 1.36.0;
  `MANUAL_TEST_P5.md` `[5-3]`; `MIXING_GUIDE.md` §6.1/§10.2.

### 7.34 2026-12-24 P0.5b engine error localisation — **delivered (merges `bcf2837` / `5c937d1` / `a922bbe`)**

- **Статус:** **P0.5b (1/2/3) доставлено в коде** (`17c2f65` → merge `bcf2837`; `8434a64` → merge
  `5c937d1`; `e78bde0` + фикс `2af7021` → merge `a922bbe`); ревью `approve with comments` на
  каждом; ASan-гейты 12/12 на `17c2f65` `526.00 s` (сборка 1 394 s), `8434a64` `526.64 s`
  (сборка 1 386 s), `2af7021` `531.32 s` (сборка 1 403 s); unit **282 / 272 100**, integration
  `engine status i18n` 1/1 (98), targeted 63/63 (2 543); ручная приёмка по `MANUAL_TEST_I18N.md`
  §8 — pending у владельца; установленная `f52f156` не менялась; новая dmg — решение владельца;
  `STUDIO_SPEC.md` **1.37.0** (delivery note; FR/NFR не менялись).
- **Архитектура (b):** движок (`src/studio/**`) — канонический EN (`lastError`/out-`error`/
  warnings); CLI, JSON `RenderReport` (`measureError`/`warnings`/`ok:false`), логи/диагностика,
  undo-имена, Tracktion/JUCE/ALSA/плагинные тексты — не переводятся (~706 EN-проверок зелёные).
  UI переводит при отображении: `src/ui/EngineStatusText.{h,cpp}` (`localizeEngineMessage`/
  `localizeEngineMessages`/`sessionStatusText`; inline `sessionStatusText(Session)` в
  `SessionStatusText.h`, `sessionRefusalText` алиас, `isConcertChannelLockRefusal` по EN) по
  **395 `Engine_*`** (`RRS_ENGINE_TEXT_KEYS` первым в `RRS_UI_TEXT_KEYS`; всего 1 347 = 952 + 395;
  EN-таблица = дословно строки движка, RU — `UiTranslationsRu.cpp`, fallback EN, EN-режим no-op,
  идемпотентность).
- **Пакеты:** **1** — инфраструктура + 13 пилотных `Engine_*`, `applyPlaceholders` single-pass,
  `check_ui_ascii.py` раскрывает вложенные key-макросы, `EngineStatusText.cpp` в CMake
  app/unit/integration, 7 unit-тестов. **2** — +177 `Engine_*` (190): Session guards/inputs/MIDI/
  clips/submix/cue/insert/presets/warnings, A/B, mastering, automation, export/render (`Cancelled`
  → «Отменено»), plugins/FX; проводка в `MainComponent`, `FxPanel`, `MarkerListPanel`,
  `MixerPanel`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`, `AbReferenceUiModel`,
  `MasteringSettingsDialog`, `MixFileModel.h`, `PluginTransferUiModel.h`; integration
  `engine status i18n: UI surfaces localise engine errors under RU and stay canonical under EN`
  (57). **3** — +205 `Engine_*` (395): trim-шаблоны, `No mix scene for this region.`,
  `No input assigned…`/`No input device is open…`/`Arm a track before recording.`,
  `RenderReport`/`WavExport`/`Stems`, `\n`-шаблоны, `Engine_CouldNotStartOfflineRender`, Device
  (`AudioEngine`/`DeviceError.h` + `DevicePanel`), `ConcertRecordDialog`, `MixRecipe` ~55 частых
  причин + where-путь verbatim, `PluginSettingsTransfer`, `StudioProject` (ошибки + 15 warnings),
  `AudioImport`, `ConcertRecordSetup`, `ConcertRecording` UI-warnings,
  `InputTrackModel`/`InputGrouping`, A/B measure, WAV export; RU-словарь аргументов
  `localizeEngineArgument`/`russianEngineArgument` (`{parameter}`/`{label}` volume/pan,
  `{action}` 23/23, `{owner}`, `{inputs}`, `{limit}` вкл. 1..9 мин, `{scope}`), where-гард
  идемпотентности, `Engine_NotEnoughDiskForTake` «({n} кан.)», `fromUTF8`.
- **Ревью:** `approve with comments` на каждом пакете; в 3 — m1 `{limit}` баг, m2 `{scope}`,
  m3 guard, m4 грамматика, m5 кэш, m6 тесты; `2af7021` закрыл m1/m2/m4/m6; m3/m5 — follow-up.
- **Границы (не переводятся):** CLI, JSON-отчёт, логи/диагностика, undo-имена, сырые
  Tracktion/JUCE/ALSA/плагинные тексты, технические коды/пути/имена; не все ~190 причин
  `MixRecipe` (непокрытые/составные ` (skipped)` — fallback EN); `rollback incomplete:`/`unknown
  restore error`; лог-строки рекордера/составное xrun-warning; where-префикс с кириллицей;
  live-switch языка нет (как P0.5); падежей/плюрализации нет (нейтральные формулировки).
- **Follow-up'ы (не блокеры):** m3 — явный флаг «уже локализовано» вместо character-heuristic;
  m5 — кэш/индекс разобранных шаблонов (395 ключей / 164 шаблона; message-thread, не в `paint`);
  drift-константы EN-строк движка + авто-сверка каталога; словарь для новых `{action}`/`{limit}`/
  `{inputs}`; остальные recipe-причины/составные; Device/HUD/ConcertRecordDialog RU-визуал
  вручную; старые RU-термины — опционально.
- **Детали:** `EPIC9_GAPS.md` §5.4z11; `STUDIO_SPEC.md` 1.37.0; `PLAN_STUDIO_LEVEL.md` §1.5b;
  `MANUAL_TEST_I18N.md` §8; `USAGE_RU.md`/`USAGE.md` §16.

### 7.35 2026-12-24 P5-1 on-site, P5-2 plugin repo, package R audit, new dmg install (0.1.3)

- **P5-1 on-site (105 + macOS scan) — выполнено, кандидаты НЕ утверждены.** 105 (2026-12-24,
  fresh scratch `$HOME`, удалён; studio-дерево не менялось): `HOSTED_FORMATS LV2, VST3`,
  `outOfProcess=1`, скан `completed found=447 warnings=0`. Identity: x42-dpl Stereo
  (`http://gareus.org/oss/lv2/dpl#stereo`, version `1548.0`, 2in/2out; Mono `.../dpl#mono`,
  1in/1out); LSP Limiter Stereo (`http://lsp-plug.in/plugins/lv2/limiter_stereo`, apt 1.2.14 →
  version `0.18`, 29 params). **x42-dpl v0.7.3** (apt `x42-plugins 20230915+ds-1build2`):
  мастер-цепь (`insertMasterPlugin`/`setMasterPluginState`), рендер `WavExport` plain, замер
  `measureFile`; синтетика 48k/24bit sine 12 кГц (фаза 45°, амплитуда 0.9; source TP
  −0.823 dBTP; +6 дБ hot baseline TP +3.103 / LUFS 6.362): threshold −1 TP OFF → TP +2.103 /
  LUFS 5.362; TP ON → TP **−0.981** / LUFS 2.351; threshold −3 TP ON → TP **−2.981** / LUFS
  0.351; recipe re-apply идентично; `dpl:mono` моно-клип 1in/1out, state 455 B, TP −0.981 /
  LUFS 2.351 / SP −4.011; `monoSum` на L=R стерео-рендере: `monoSumIntegratedLufs ==
  integratedLufs`, `monoSumTruePeakDb == truePeakDb`, `deltaStereoMonoLu = 0.000`; state base
  **459 B** (threshold −3 — 460 B), recipe JSON 1133 B, b64 612 → 459 B; reopen
  `.tracktionedit` (`masterPlugins=1, missing=0, enabled=1`) + apply recipe → идентичный рендер.
  **LSP 1.2.38** (офиц. GitHub `lsp-plugins-1.2.38-Linux-x86_64.7z`, **39 013 963 B**, sha256
  `ec42b59eae3fb5c8794c4fcc4ffbc3470e61cfa438f1988b71ace350ff1c0f1d`; распакован только
  `LV2/lsp-plugins.lv2` в изолированный `$HOME/.lv2`; скан `found=470`, duplicate-URI warning с
  apt): version `0.39`, **35 params** (`Oversampling` scalePoint 21 True Peak/16 bit, 22 True
  Peak/24 bit); state base **2183 B** (edited 2190/2191), recipe 3409 B, b64 2912 → 2183 B;
  reopen/restore ок; рендер (`th=0.891251`=−1 дБ, `alr=0`, `boost=0`, lookahead 5 мс): `ovs=0`
  → LUFS 5.152, TP +2.010, SP −1.000; `ovs=22` → LUFS 1.746, TP **−1.000 dBTP**, SP −4.010;
  **caveat** `boost=1` (дефолт) смещает ceiling к 0 dBFS (`th=−1, boost=1` → TP 0.000) —
  ставить `boost=0`; apt 1.2.14 + user 1.2.38 одновременно → duplicate-URI warnings, ставить
  1.2.38 **вместо** apt. **macOS — только скан:** офиц. `x42-limiter-v0.7.3.pkg` (4.0 MB),
  `pkgutil --expand`, `dpl.dylib` universal x86_64+arm64 временно в
  `~/Library/Audio/Plug-Ins/LV2/dpl.lv2` (удалён, каталог восстановлен) → `--list-plugins` видит
  `Robin Gareus | x42-dpl - Digital Peak Limiter Mono/Stereo | LV2` (44 плагина, без dpl 42;
  шум lilv в stderr — `Reloading plugin`, `attempt to map invalid URI …dpl.lv2`). **Pending:**
  редактор LV2/GUI-скан/вставка, `ffmpeg ebur128` cross-check (на 105 ffmpeg нет — движковый
  `measureFile`), end-to-end −13.5 LUFS с внешним лимитером, LSP mac, live audio-callback.
  **Код студии не менялся** (ASan/ревью студии не требовались).
- **P5-2 свой плагин — отдельный локальный репо `raw-radio-studio-stereo` (`543f279`).**
  `/Users/mac/projects/raw_radio/raw-radio-studio-stereo`, ветка `main`, коммит **`543f279`**
  (`feat: P5-2 stereo spread plugin — mono-safe M/S widener, VST3/AU (FR-MM-17, D34)`, DCO,
  23 файла); **remote/push/тег не создавались** (владелец; имя-дефолт
  `raw-radio/raw-radio-studio-stereo`); `raw-radio-studio`/`~/concerts` не затронуты. Структура:
  `CMakeLists.txt` (JUCE 9.0.3, C++20, CMake ≥ 3.22; targets `RawRadioStereoSpread`, `_VST3`,
  `_AU`, `rrs_stereo_tests`), gitlink `third_party/JUCE` (пин
  `be29c81492b6151c8ea8d14c840e1311963b3a83`), `src/dsp/StereoSpreadDsp.{h,cpp}`,
  `StereoSpreadParameters.h`, `src/plugin/PluginProcessor.{h,cpp}`, `PluginEditor.{h,cpp}`,
  `tests/test_{main,dsp,plugin}.cpp` (doctest), `LICENSE` (AGPLv3), `NOTICE`, `DEPENDENCIES.md`,
  `LICENSES/{JUCE,doctest}.txt`, `DCO`, `CONTRIBUTING.md`, `README.md`. Параметры (stable IDs):
  `width` 0…2 default 1; `delay` 0…30 мс default 0; `decay` 0…0.95 default 0; `mono_compatibility`
  0…1 default 0 (при 1: `width>1`→1 + side HPF до 120 Гц); `mix` 0…1 default 1; `low_cut` 0…500
  Гц default 0; `bypass`. Mono-safe: `M` неизменен, `L'=M+S'`, `R'=M-S'`; bypass/`mix=0`/
  дефолтная статика bit-exact; `width=0` → моно по центру; моно-вход pass-through. **macOS arm64
  сборка (AppleClang 21, Ninja, `--parallel 2`; JUCE через sibling fallback или `-DRRS_JUCE_DIR`):**
  `rrs_stereo_tests` **16 cases / 119 329 assertions passed**, `ctest` 1/1; `RAW Radio Stereo
  Spread.vst3` (~9.9 MB) и `.component` (AU, `auval` id `aufx/Rrst/Rraw`, ~9.6 MB); ad-hoc
  подпись, не notarized. **Linux x86_64/CI — не запускались.** Риски: `delay`/`decay`/`low_cut`
  без crossfade на границе блока (сглаживаются `width`/`mix`/`mono_compatibility` ~20 мс);
  `decay` — нормированный side-feedback; `mono_compatibility` меняет частоту HPF без
  сглаживания; ручная проверка в хосте — P5-4/приёмка `[5-2]` pending. Не бандлится (NFR-L-5).
- **Пакет R — read-only аудит `~/concerts` (2026-12-24): reclaim НЕ нужен; очистка кандидатов —
  pending владельца.** Все 125 `.wav` (26 сессий): over-alloc `st_blocks*512 − st_size` максимум
  **3 590 B/файл** (APFS-округление), суммарно **218 014 B** (~213 KiB); GiB-хвостов нет.
  `concert-19-12-2026` создана до hotfix `5bec73a` (19.12 vs merge 20.12), но Stop/finalize хвост
  уже освободил. `cm record verify` (Python `concert-master/.venv/bin/cm` на временных APFS-клонах
  в `$TMPDIR`, удалены): `concert-19-12-2026` (13ch, 1:42:15) OK; `concert-19-12-2026-full` (10ch,
  3:18:43.94) OK; все 21 `rap-061226-*` OK; `concert-2026-12-12` и `lissa-day-041226` —
  существующие `report/record-check.json ok`. SHA256 содержимого WAV не пересчитывался;
  `cm-record` в PATH отсутствует; `~/concerts` не изменялся (mtime 2026-12-20 17:16:17). Диск
  2026-12-24: `/System/Volumes/Data` Used 271Gi / **Avail 164Gi**; `~/concerts` **49G**:
  `concert-2026-12-12` 18.888 GiB (не трогать), `concert-19-12-2026-full` 15.991 GiB (не
  трогать; открыт в GUI PID 38724), `concert-19-12-2026` **10.714 GiB** (кандидат),
  `lissa-day-041226` 1.796 GiB (кандидат), `rap-061226-*` (21) **1.508 GiB** (кандидат),
  `_acceptance` 92K (оставить), `_trash` 0. **Кандидаты (не удалялись):** `concert-19-12-2026` +
  `rap-061226-*` = **12.22 GiB**; + `lissa-day-041226` = **14.02 GiB**. Не использовать глоб
  `concert-19-12-2026*` (зацепит `-full`). **Статус R: reclaim — no-op/закрыт фактом; очистка —
  pending решения владельца.**
- **Новая установка dmg (devops, 2026-12-24; сборка `main` `a1dbdf4`, код `a922bbe`).**
  `scripts/local-macos-build.sh --jobs 4 --test`: fast-set 3/3 (incremental 30.8 s; configure
  8 s + build 12 s + test 10 s); версия `0.1.3` (JUCE 9.0.3, Tracktion 3.5.0). Бинарь sha256
  **`d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6`**, 33 118 144 B, mtime
  2026-12-24 19:58:03. DMG `dist/raw-radio-studio-0.1.3-macos-arm64.dmg`, sha256
  **`c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7`**, **15 295 314 B**,
  mtime 2026-12-24 19:58:35, `hdiutil verify` VALID. Rollback:
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/` =
  прежняя установленная `f52f156` (`51fd6e04…`, 32 420 704 B, 0.1.3); старые бэкапы не тронуты.
  Установлено в `/Applications/raw-radio-studio.app` (atomic swap, quarantine снят `xattr -lr`
  пуст, codesign adhoc/неподписанная ожидаемо, GUI не запускался); `--version` 0.1.3; sha
  установленного == `d0d09ea9…`. Санити-чек бинаря: P0.5b `EngineStatusText` + 103 вхождения RU
  «Не удалось»; P4 `MasteringSettingsDialog`/`WavExportMastering`; P5-3.1 `monoSum`;
  P2-2 `SignalsmithStretch`/`TimeStretch`. **Замечание:** в момент установки работал старый
  GUI-инстанс (PID 38724, запущен 10:46) на старом inode (держит read-only fd на 8 WAV
  `concert-19-12-2026-full`) — новый бинарь подхватится после ручного перезапуска приложения;
  не убивался. **Статус: installed — awaiting owner acceptance** (новая сборка включает
  P2-2a–2e, P4-1–4, P2-1e, P0.5b, P5-3.1, dedup; в отличие от `f52f156`). Ручная приёмка —
  `MANUAL_TEST_P2.md` ([1a–1e], [2-2a–2e]), `MANUAL_TEST_P4.md` ([4-1]–[4-4]),
  `MANUAL_TEST_I18N.md` §8 (P0.5b), `MANUAL_TEST_P5.md` `[5-3]`, `MANUAL_TEST_CONCERT_PREP.md`/
  `C4`/`P1`/`C3`/`FX_WINDOWS` — pending у владельца. Спека **1.38.0**.

### 7.36 2026-12-24 Epic 8 status sync (E8-0.1) + R7 agent plan (docs only)

- **Epic 8 (E8-0.1):** `EPIC8_GAPS.md` header/links synced; statuses: 1a/1b/2 delivered, input
  routing & recording semantics package delivered (`871e6c1`…`f1a3180`, `a0b4dfd`, `d0359a4`;
  deferred: shared-span trim/engine-switch), phase 4 partial via R3-5 `d91b3b2`
  (`TimelineViewState`, zoom/pan/fit/follow, persist `ui.timelineView`; remaining: seconds-snap
  off/0.1/0.25/1 + grid/indicator, follow only while playing/recording, `[-][Fit][+]`, range
  check), phase 3 (runtime diagnostics LAT/XRUN/CPU + active-channel L/R meter pairs) and phase 5
  (loop-range/loop playback/loop-record/punch-in/out) not started; plans E8-3.x / E8-4.x / E8-5.x
  added. Orchestrator defaults: XRUN `—/unavailable` (LAT+CPU now, no Tracktion patch), compact
  meter in the status line + pairs in `MeterPanel`, loop gesture only in the 6 px band, loop/punch
  model-driven only (concert/legacy refused), **no per-phase dmg**. `EPIC8_UX_SPEC.md` — phase
  status block; **new `MANUAL_TEST_EPIC8.md`** skeleton (empty statuses).
- **R7 agent plan:** v1 = R7 (`studio/mentor/context.json` export + opencode skill/agent + 5
  acceptance cases); in-app Assistant — separate owner decision (NG12 amendment), not v1;
  `JUCE_USE_CURL=0`; on 105 `qwen2.5vl:7b` has no tool-calling — owner chooses the model.
  **Status: R7 plan ready, implementation pending** (`EPIC9_GAPS.md` §5.7); Epic 8 — plan ready,
  implementation pending.

### 7.37 2026-12-24 R7 mentor v1 (out-of-app) — **delivered (FR-MM-16, NG12; merge `338ca03`); ручной acceptance pending**

- **Ветка:** `feat/r7-mentor` от `main` `2a525b6`: `5d190fd` (`feat(studio): R7-1/R7-2/R7-3 mentor v1 —
  context.json export, opencode skill/agent, verifier`) + фикс ревью `130db15`
  (`fix(studio): R7 review M1-M3 + minors — canonical ordering, -100 dB detent, compile-time guide
  hash`) → **merge `338ca03`** (`merge: R7 mentor v1 — context export, opencode skill/agent,
  verifier (FR-MM-16, NG12)`; `--no-ff --signoff`; **17 файлов, +3 445/−4**; новые
  `src/studio/MentorContext.h`, `src/studio/MentorContextExport.{h,cpp}`, `src/studio/ExportCli.h`,
  `mentor/opencode/{skills/studio-mentor/SKILL.md,agents/studio-mentor.md,README.md}`,
  `scripts/check-mentor-context.py`, `mentor/acceptance/{README.md,sample-context.json,
  test_verifier.py}`; правки `.gitignore`, `CMakeLists.txt`, `src/main.cpp`,
  `tests/test_studio.cpp`, `tests/test_integration.cpp`, `tests/check_open_project_verify.py`).
- **Ревью `code-reviewer`:** 1-й раунд `changes requested` — M1 verifier/экспортёр:
  `compareNatural` + ignore-case vs Python code-point (`Bus 2/Bus 10`, `Song 2/Song 10`, mixed-case
  warnings); M2 verifier `-60..12` vs движок `-100` mute-detent; M3 `guide.sha256` пуст у
  установленной сборки / абсолютный путь docs в бинаре + sample sha от пустой строки; миноры:
  конфликты с headless-флагами, скраб всех абсолютных путей, verifier-паттерны, тесты
  buses/sends/return/warnings, deny `execute`/`.env*` + `.opencode/` в `.gitignore`, README
  v2-пути, CLI-ошибки → `130db15` → дельта **`approve with comments`** (блокеров/мажоров нет).
- **ASan-гейт на `130db15` (105, инкрементально):** сборка **1 637 s**, `ctest` **12/12**,
  **539.44 s** (unit 11.49 s, integration 477.93 s); targeted ASan `mentor context*,concert
  session:*` **12/12 (310)**.
- **Числа:** Mac fast-set **3/3**; unit Mac **285 / 272 291**, 105 **285 / 272 304**; targeted
  `mentor context*,export CLI*` **4/235**; integration 105 `mentor context*,concert session:*`
  **12/12 (310)**; `mentor/acceptance/test_verifier.py` **21 tests OK**; CLI
  `check_mentor_context` Mac+105 **rc 0** (fresh / repeat / custom / write-fail exit 1 / raw-guard
  exit 2 / early-flag exit 2 / buses+sends+verifier / compiled guide hash); `--i18n` OK;
  `add_test=12`.
- **Что вошло:**
  - **R7-1:** `MentorContext.h` — схема **v1**: `schemaVersion`, `generatedAt` UTC `Z`, `tool`,
    `session{slug,name,root:".",editFile,studioDir,sampleRate,channels,editLengthSeconds,source}`,
    `tracks[]` (`index,name,role?,gainDb` **−100..12**, `pan`, `muted`, `linkedGroup?`, `plugins[]`
    {builtin: builtin/name/enabled/params; external: format/vendor/name/enabled/missing; **без
    `state`/base64**}, `clipsCount`; return-треки исключены), `buses[]`, `sends[]`,
    `master{gainDb,plugins[],masteringTargets}` (`dither=false`), `regions[]` (+`hasScene`),
    `markers[]`, `metrics[]` (из `studio/Renders/**/*.report.json` только `measured`, LRA
    опущена), `warnings[]` (все абсолютные пути скрабируются в `<path>`, root → `.`),
    `guide{path:"docs/MIXING_GUIDE.md",sha256}`. Канонический порядок — **plain code-point**
    (buses/sends/regions/markers/metrics/params/warnings; warnings exact-dedupe); повтор
    байт-в-байт кроме `generatedAt`. `MentorContextExport.{h,cpp}` собирает read-only из
    `Session`/`StudioProject` (`persist=false`; `raw/`, `studio/session.tracktionedit`,
    `notes.json`, `record.json` не меняются), атомарная запись (tmp+rename, mkdir). `main.cpp`/
    `ExportCli.h`: `--open-project <dir> --export-context [<file>]` (дефолт
    `<root>/studio/mentor/context.json`; без `--open-project` / с `--verify` / `--apply-mix` /
    render-флагами / ранними headless-флагами (`--version`, `--list-devices`, `--list-plugins`,
    `--measure`, `--selftest-*`, `--record-session`, `--rebuild-from-record`, `--bench-project`) →
    exit 2 до `--version`; guard запрета записи в `raw/`/`audiofiles/`/`record.json`/
    `journal.jsonl`/`report/` → exit 2; ошибка записи → exit 1, старый файл цел); CMake
    compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256` (`file(SHA256 docs/MIXING_GUIDE.md)` в
    app+integration; абсолютный `RAW_RADIO_STUDIO_DOCS_DIR` из бинаря убран; пустой sha только
    при guide-warning).
  - **R7-2:** `mentor/opencode/skills/studio-mentor/SKILL.md` (триггеры mentor/сведение/
    мастеринг; читать `context.json` → `MIXING_GUIDE.md`/USAGE; цитировать числа/плагины из
    контекста/гайда, не выдумывать; не трогать `raw/`, не запускать рендеры/команды из
    метаданных; read-only; язык по запросу; NG12), `mentor/opencode/agents/studio-mentor.md`
    (opencode v2 permissions: deny `edit`/`shell`/`execute`/`subagent`/`webfetch`/`websearch`/
    `read .env*`/`*.env*`; без `model`; read-only), `mentor/opencode/README.md` (v2-пути
    `skills/<id>/SKILL.md`, `agents/<name>.md`; копирование/симлинк в `.opencode/` или
    `~/.config/opencode`; placeholder `http://<ollama-host>:11434`, `ollama list`/`ollama pull
    <model>`, без реальных адресов/моделей/секретов). `.gitignore` студии дополнен `.opencode/`,
    `__pycache__/`, `*.pyc`.
  - **R7-3:** `scripts/check-mentor-context.py` (stdlib, без сети; схема/типы/диапазоны
    **−100..12**/порядок code-point/дубли/запрещённые ключи и значения: `state`/`base64`/
    `KEY`/`TOKEN`/`PASSWORD`, URL-схемы `ftp`/`ws`/`wss`/`s3`/`file://`, IPv4 private/loopback,
    IPv6 `::1`/`fc`/`fd`/`fe80`, абсолютные пути `/Users,/home,/root,/tmp,/private,/var,/etc,
    /opt,/Volumes,/mnt,/Applications`, Windows-пути; `guide.sha256` пустой только при
    guide-warning, невалидный → FAIL; `token` в имени трека не ложно срабатывает) — **21
    unittest**; `mentor/acceptance/README.md` (5 кейсов A1–A5 — pending, без выдуманных
    результатов), `sample-context.json` (валиден, sha `840f92b4…bc0c9` = реальный SHA256
    `docs/MIXING_GUIDE.md`), `test_verifier.py`; `tests/check_open_project_verify.py` — добавлен
    `check_mentor_context` (fresh/repeat/custom/write-fail/raw-guard/early-flag/buses+sends+
    verifier/compiled guide hash vs текущий `docs/MIXING_GUIDE.md`).
- **Решения:** v1 = **R7 out-of-app** (in-app Assistant/`--agent` — отдельным решением/правкой
  NG12; `JUCE_USE_CURL=0`; на 105 `qwen2.5vl:7b` без tool-calling — модель/адрес вне репо,
  выбирает владелец); 5 acceptance A1–A5 — ручной прогон владельца с реальной Ollama/tool-calling
  моделью **pending**.
- **Follow-up'ы (не блокеры):** `CMAKE_CONFIGURE_DEPENDS` для `docs/MIXING_GUIDE.md` (иначе
  ручной incremental build без reconfigure даст старый sha); ужесточить `scrubAbsolutePaths`
  (boundary-aware root, пробелы в путях, lowercase Windows-диски); расширить
  `isSessionSourcePath` на `session.json`, `studio/session.tracktionedit`, `studio/notes.json` (и
  при желании `mix/`, `master/`, `delivery/`) или задокументировать; verifier `/usr,/srv,/data`;
  комментарии («refused before opening» — guard после `openConcertSession(persist=false)`);
  symlink-guard; 5 acceptance с реальной моделью.
- **Установка:** установленная сборка (`c167ee3d…`/`d0d09ea9…`) **не содержит R7** (собрана до
  него); новая dmg — по решению владельца. Ручной чек-лист — [`MANUAL_TEST_AGENT.md`](MANUAL_TEST_AGENT.md).

### 7.38 2026-12-25 Epic 8 phase 3a/3b (runtime diagnostics, 28 px status strip, active-channel meters) — **delivered in code (E8-3.1/3.2/3.3 partial, E8-3.4); manual `[3]` pending**

- **Ветки/мерджи:** 3a — `feat/e8-3a-runtime-diagnostics` от `e319528`: `ab6ed79`
  (`feat(ui): Epic 8 phase 3a — runtime diagnostics triad + compact status meter`) + фикс ревью
  `05aaa7b` (`fix(ui): Epic 8 phase 3a review fixes — quantised CPU, device XRUN, strip polish`) →
  **merge `678374a`** (`--no-ff --signoff`; **11 файлов, +1463/−8**; новый
  `src/ui/RuntimeDiagnostics.h`). 3b — `feat/e8-3b-input-meters` от `678374a`: `9949f5e`
  (`feat(ui): Epic 8 phase 3b — active input channels in stable L/R pairs (E8-3.4)`) → **merge
  `6a80bec`** (`--no-ff --signoff`; **4 файла, +648/−51**; новый `src/ui/InputMeterPairs.h`).
- **E8-3a (модель, движок, UI):** `RuntimeDiagnostics.h` (pure, juce_core only): CPU пороги на
  **квантованном** int-проценте `<70 ok / 70–90 warn / >90 overload` (69.6→70 warn, 90.2→90 warn,
  90.6→91 overload — число и цвет из одного integer); XRUN `0 / 1–9 / ≥10` в окне **2 с**
  (монотонные `getMillisecondCounterHiRes`, re-baseline off→on / уменьшение счётчика / смена
  устройства, overflow cap 9999); offline ≠ 0 (`--`); `xrunAvailable=false` → `--` (не фейковый
  0); blink overload 1 Гц 50 %; форматирование LAT/CPU/XRUN; `worstCaseState` 9999.9/100/9999.
  `AudioEngine::getCpuUsagePercent()` (Tracktion `DeviceManager::getCpuUsage()`×100, clamp 0..100,
  0 без устройства) и **`AudioEngine::getXRunCount()`** — `getCurrentAudioDevice()` → `isOpen()`
  → `device->getXRunCount()` (CoreAudio `getNumOverloads` / ALSA underrun+overrun, **без патча
  Tracktion**; `<0`/нет устройства → `-1`), pure `diagnostics::xrunReading(deviceOpen, raw)`; опрос
  на message thread в 30 Hz таймере, `diagState` синхронизируется каждый тик, ранний выход только
  на пересчёт строк/repaint по изменению отображаемых значений (CPU int, latency tenth, xrun
  count/available, deviceOpen, activeChannels); audio callback не тронут. UI: статус-строка
  **28 px** (было 22) `message | triad LAT·XRUN·CPU | compact meter`, разделители 1 px/inset 8,
  `minMessageWidth=140`, деградация при узком окне (метр резервируется первым справа, дропается
  сначала триада, затем метр); `statusLabel` = message-зона (policy/sticky/error-wins/hotkey gate
  Space/+/−/F не тронуты); `recordHudLabel` 18 px / action row не изменены; тултипы триады/метра
  (сокращены, композитный ≤ 360 px EN/RU, работают и во время экспорта — до `anyExportBusy()`);
  при экспорте триада/полосы/labels/trough гаснут до 60 %; overload мигает 1 Гц; компактный метр
  только активные каналы — stereo L/R (2×6×16), mono одна полоса `Mono`, 0 активных/offline
  `--`; `Session::peekInputMeter` + ballistics в `pumpMeters` (30 Hz); labels кэшированы;
  `MeterPanel`/`InputMeter`/`RecordHud` не переделаны. i18n: 9 ключей `Diag_Latency/Xrun/Cpu/
  Separator/ValueUnavailable/Tooltip/OfflineTooltip/XrunUnavailableTooltip/MeterTooltip` (EN
  ASCII, RU; `--` вместо `—` и ` | ` вместо ` · ` из-за ASCII guard); бюджеты unit.
- **E8-3b (модель, UI):** `InputMeterPairs.h` (pure): активные = `enabled + (track-bound ||
  armed)` в пределах `activeChannelCount`; fallback на `enabledInputs()` при пустом in-use
  (setup-metering); `0` → пусто; пары **фиксированные аппаратные** (1+2, 3+4, …; odd→L, even→R;
  `id=(h-1)/2`, `slot = h-1` совпадает с `InputLevels`/`peekInputMeter`); оба активны → stereo
  L/R, один → mono (не половина), неактивные скрыты; стабильные id/порядок (без мерцания);
  `pairCaption` `"15/16"`/`"14"`; `levels` peak/rms; XR18 14/15/16 → mono `14` + stereo `15/16`.
  `MeterPanel` IN-режим на пары: stereo — группа с caption пары + полосы `L`/`R` (`PairReadout`
  через `session.peekInputMeter(slot)`), mono — caption `14` + полоса `Mono`, 0/offline → тихая
  `--`; `MASTER`/`MeterPanelSource::decide`/`getPreferredWidth`/collapse/ballistics не изменены;
  legacy fallback (модель без inputs) сохранён с клампом по устройству; новых i18n-ключей нет
  (`InputMeter_Mono`, `Diag_ValueUnavailable`). `InputMeter`/`MixerStripMeter`/статус-строка/
  `MainComponent`/Sidebar не тронуты.
- **Ревью `code-reviewer`:** 3a — 1-й раунд `changes requested` (M1 CPU-уровень по сырому
  float/залипание `diagState`; M2 XRUN не подключён при доступном `getXRunCount()`; миноры
  m1–m10) → `05aaa7b` → дельта **`approve with comments`** (блокеров/мажоров нет; follow-up:
  README-секция, пустая строка, ручной/soak XRUN, доки статуса, спека `—` vs `--`). 3b —
  **`approve with comments`** (блокеров/мажоров нет; follow-up: `inputSlotsForHardware` устарел/
  используется только тестом; edge «все in-use вне `activeChannelCount` → пусто без fallback»;
  `==` игнорирует peak/rms; fallback при all-disabled; пересборка пар на 30 Гц в MASTER/collapsed
  (перф-нит); нет `MeterPanel`-hook — ручной чек; out-of-range хелперы не покрыты).
- **Числа:** Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit Mac 293 / 273 037, 105 293 /
  273 050 (3a); `runtime diagnostics*` 8/8 (384); 105 targeted integration 1/15 и `compact
  meters*,master meter*,runtime diagnostics*` 3/3 (88) (3a); unit **296 / 273 162** (3b;
  `input meters*` 3/112); 105 targeted integration 4/4 (95) + 5/5 (107) (3b).
- **Гейт 2 (ASan, 105):** на `05aaa7b` (3a) — сборка 1477 s, `ctest` **12/12**, **538.47 s**; на
  `9949f5e` (3b) — сборка 1473 s, `ctest` **12/12**, **533.89 s** (unit 7.53 s, integration
  476.21 s); targeted ASan unit 11/496, integration 4/95.
- **Отклонения:** `--` вместо `—` и ` | ` вместо ` · ` (ASCII guard); `worstCase`
  9999.9/100/9999; XRUN через `getCurrentAudioDevice()->getXRunCount()` без патча Tracktion;
  модельный XRUN/ручной XRUN pending.
- **Риски:** живой XRUN на дропаутах headless не проверялся; визуал 28 px/тултипов/микро-метра —
  ручной; CPU Tracktion сглажен/не per-core; per-phase dmg нет.
- **Статус:** Epic 8 фаза 3 (3a+3b) — **код доставлен**; ручная приёмка `MANUAL_TEST_EPIC8.md`
  `[3]` — pending у владельца; установленная dmg (`c167ee3d…`/`d0d09ea9…`) не содержит
  E8-3a/3b/R7; `main` HEAD `6a80bec`. **Очередь: фаза 4 остаток** (E8-4.1 follow-gate, E8-4.2a/b
  seconds-snap, E8-4.3 zoom buttons/сверка) → **фаза 5** (probe Tracktion loop/punch →
  loop-range/playback → loop-record/punch-in/out) → финальная приёмка / опц. dmg.

### 7.39 2026-12-25 Epic 8 phase 4 remainder (follow gate, seconds-grid snap, ruler zoom controls) — **delivered in code (E8-4.1/4.2a/4.2b/4.3); manual `[4]` pending**

- **Ветка/мердж:** `feat/e8-4-timeline` от `main` `7cc1c11`: `0c521f6` (`feat(ui): Epic 8 phase 4
  remainder — follow gate, seconds-grid snap, ruler zoom controls`) → **merge `e82514c`**
  (`merge: Epic 8 phase 4 remainder — follow gate, seconds-grid snap, ruler zoom controls
  (E8-4.1/4.2a/4.2b/4.3)`; `--no-ff --signoff`; **12 файлов, +1272/−46**; новые
  `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`). База — Epic 9 R3-5 `d91b3b2`
  (`TimelineViewState`, zoom/pan/fit/follow, persist `ui.timelineView`).
- **Ревью `code-reviewer`:** **`approve with comments`** (блокеров/мажоров нет).
- **E8-4.1 follow-gate:** `TimelineViewState.h` `shouldFollowTransport(isPlaying, isRecording,
  followFlag)` + `followPlayheadIfRolling(...)`; `MainComponent::refreshTimelineWindow` использует
  gate — follow только при воспроизведении/записи; остановленный seek/драг playhead окно не
  двигает; take-tracker не изменён. Тесты `timeline view: follow only runs while transport rolls`,
  `timeline view: stopped seek does not pan`.
- **E8-4.2a `TimeGridSnap.h` (pure):** `nearestGrid` O(1) (`floor(t/step+0.5+1e-9)*step` от 0;
  half tie → вверх); шаги 0.1 / 0.25 / 1 (default 0.25, enabled=false); `snapTime(candidate,
  gridStep, edges, threshold)` (сетка квантует при включённом шаге; edge в пределах порога
  побеждает если ближе/равно, tie→edge; внутри edges tie→меньшему времени; grid off = исторический
  edge-snap); `hairlinesReadable(px/s, step, minSpacingPx=6)`; `stepFromSetting` строго
  `"0.1"/"0.25"/"1"` (off/мусор→0.25); `stepForSetting`. Тесты: `clip snap: grid is off by default
  and steps are validated`, `clip snap: 0.25 s snaps to nearest with deterministic ties`,
  `clip snap: edge wins when closer than grid`, `clip snap: hairlines hidden below readable
  spacing`.
- **E8-4.2b UI/настройки:** persist `ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25`
  (валидация при чтении; запись `persistTimeSnap` + `persistUiState`); `snapEdgesFor` больше не
  генерирует все секунды O(length) — только края клипов + `0` + playhead; move/trim — `snapTime`;
  split — `nearestGrid` (только сетка; на границе клипа — raw playhead); `Alt` обходит всё
  (drag/split); hairline-сетка в `paint` по `trackLaneArea` (alpha 0.55 `brand::border`) при
  `hairlinesReadable`, скрыта только при Alt-drag; snap-чип в ruler `Snap off/0.1/0.25/1` (левый
  клик — цикл off→0.1→0.25→1→off, правый — меню, статус при смене); **16 ключей `Timeline_*`**
  EN/RU (+бюджеты unit).
- **E8-4.3 ruler controls:** `TimelineRulerControls.h` — `[-] 24×20 · [Fit] 32×20 · [+] 24×20` +
  snap-чип 76×20 в правом кластере линейки (gap 4/8/8, inset 8; при узком ruler чип опускается,
  кластер валиден с 104 px); paint/hover/disabled/tooltips/hit-test; клики по контролам не
  seek/scrubbing/selecting; disabled-кнопки потребляют клик без callback; ПКМ по чипу → меню;
  `TimelineViewState`: `zoomButtonStep=1.25`, `fitSpanSeconds` (floor 10 s / cap 6 h),
  `maxSpanSeconds = min(6h, 1.05×session)`, `canZoomIn/Out`, `isFitView`, `pixelsPerSecond`;
  общие `zoomTimelineBy`/`timelineZoomIn/Out`/`timelineFit`; `pushTimelineControls` из
  `refreshTimelineWindow`; якорь zoom — playhead если в окне, иначе центр; клавиатура
  `Cmd/Ctrl+wheel`, `+/-` (шаг 1.5×), `F/Home`, `Z` сохранены; Fit 56-мин сессии работает.
  Тесты: `Timeline view: ruler zoom buttons stop at the view limits and detect fit`, `timeline
  ruler: zoom buttons and snap chip fit inside the ruler`; integration `timeline: ruler zoom
  buttons invoke callbacks and never seek` (16 assertions).
- **Отклонения от `EPIC8_UX_SPEC.md` §7 (зафиксированы):** лимит 4–400 px/s **не вводился**
  (R3-модель span сохранена; min span 1 s ≈ 1000 px/s; max `min(6h, 1.05×session)`; на Fit `[-]`
  ещё активна до 1.05× длины, `[+]` выключается на 1 s); порог читаемости hairlines **6 px**
  (в спеке 8 px); alpha hairlines **0.55** (в спеке @60 %); split снапится только к сетке; шаг
  кнопок 1.25× vs клавиатура 1.5×; якорь zoom — playhead если в окне, иначе центр; кластер
  ruler перекрывает крайние тики/маркеры; сетка рисуется поверх клипов (0.55). Поведенческое
  замечание: при `timeSnapEnabled=false` (дефолт) прежняя целосекундная привязка исчезла —
  остаются края/0/playhead; 1 s-сетка только явно.
- **Follow-up'ы (не блокеры):** клики в gap'ах внутри `clusterBounds()` проваливаются в
  scrub/seek (сделать consume-без-callback); hairlines поверх name-overlay (рисовать до/клипать);
  disabled-вид/hover контролов при `!isEnabled()`; `tr()` в `Timeline::paint` каждый кадр (кэш);
  `pixelsPerSecond` helper не используется (дубль формулы); тест-гэпы (`snapTime`
  negative/NaN/edge boundary, cycle/persist settings, Alt-drag hairline hide, follow
  integration); ручной визуал/приёмка `[4]` pending.
- **Гейт 2 ASan (105, инкрементально) на `0c521f6`:** сборка 1451 s, `ctest` **12/12**,
  **537.07 s** (unit 8.53 s, integration 478.34 s); targeted ASan `timeline*,clip snap*,Epic 4
  clip editing*` — unit 15/21 (431), integration 5/111.
- **Числа:** Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit **304 / 273 813** (105; Mac
  273 800); targeted integration `timeline*,Epic 4 clip editing*,clip edits:*` 6/6 (167);
  `automation:*,markup:*,timeline seek*` 66/66 (2 894); targeted unit 8/134; integration `timeline:
  ruler zoom buttons…` 1/16.
- **Статус:** Epic 8 фаза 4 — **code complete** (E8-4.1/4.2a/4.2b/4.3); ручная приёмка
  `MANUAL_TEST_EPIC8.md` `[4]` — pending у владельца; E8-4.4 docs/acceptance; per-phase dmg нет;
  установленная dmg (`c167ee3d…`/`d0d09ea9…`) не содержит E8-3/E8-4/R7; `main` HEAD `e82514c`.
  **Очередь: фаза 5** (E8-5.0 обязательный probe семантики Tracktion 3.5 loop/punch → E8-5.1
  loop-range + loop playback → 5.2 loop band/жесты → 5.3 loop-record → 5.4 punch-in/out → 5.5
  guards/i18n/приёмка) → финальная приёмка / опц. dmg.

### 7.40 2026-12-25 Epic 8 phase 5a (loop range/playback core, record-pass safety) — **delivered in code; delta review `approve`; 5b delivered (`cc9cc0c`)**

- **Ветка/мердж:** `feat/e8-5a-loop-core` от `main` `7b58035`: `0bdd55c`
  (`feat(studio): loop range/playback core + record-pass safety (E8-5a)`) + фикс ревью `6d69c9c`
  (`fix(studio): E8-5a review — mark loop edits dirty, sanitise loop maths, guards/tests`) →
  **merge `116a4dd`** (`merge: Epic 8 phase 5a — loop range/playback core and record-pass safety
  (E8-5.1/safety)`; `--no-ff --signoff`; **8 файлов, +1825/−8**; новый
  `src/studio/LoopRangeMath.h` 226 строк).
- **Ревью `code-reviewer`:** 1-й раунд **`changes requested`** (M1 dirty) → `6d69c9c` (M1 dirty +
  миноры); **дельта-ревью `approve`** (нит-ы m1–m3 необязательные: нет ассертов на
  unchanged-values-no-dirty/no-undo-step; `std::abs(after-before) > 1e-9` при не-финитном
  `before`; `describeEngineRecordRefusal` EN-строки только через `localizeEngineMessage`).
- **Session loop API (`src/studio/Session.h/.cpp`):** `setLoopRange(startSeconds, endSeconds,
  error)`, `clearLoopRange(error)`, `getLoopRange()`, `hasLoopRange()`, `setLoopEnabled(bool,
  error)`, `isLoopEnabled()`. Диапазон хранится в TRANSPORT-состоянии Edit
  (`loopPoint1`/`loopPoint2`, переживает save/open, **не undo**), `looping` — флаг
  воспроизведения. `edit->markAsChanged()` при фактическом изменении сохранённого состояния
  (CachedValue с `um=nullptr` — иначе autosave/quit guard/save не видели изменений; без undo;
  неизменённые значения Edit не пачкают; open reset не пачкает). **Guards:** нет сессии;
  запись / record pass; concert RECORDING-сессия (обычная концертная студийная допускает loop);
  A/B measurement. Включение без диапазона — отказ `"Set a loop range first."`.
  `clearLoopRange` сбрасывает точки и `looping` (идемпотентно); non-finite/вне таймлайна —
  отказ без изменения прежнего диапазона. Сохранённый loop за пределами укороченного
  таймлайна не клампится (usability; свежий `setLoopRange` клампит). **Open reset:** loop-точки
  переживают reopen, но транзитные `looping` и `recordingPunchInOut` сбрасываются при открытии
  (сессия не начинает играть/писать по кругу неожиданно).
- **`LoopRangeMath.h` (pure, `juce_core`):** ordered `[start, end]`, `minDurationSeconds =
  0.1 s` (UX-пол, отдельно от engine-лимита записи 2 с), `clampToTimeline` (кламп в
  `[0, maxEnd]`, рост/сдвиг для минимума, отказ для полностью-вне вместо схлопывания),
  `isUsable`/`isValid`, `resizeStart`/`resizeEnd` (без инверсии, non-finite санитайз), `move`
  (сохраняет длину в таймлайне), `hitTest` (`none`/`start`/`end`/`move` для будущего 6 px band),
  non-finite санитайзинг (NaN не распространяется; `maxEnd < 0.1` держит диапазон внутри
  `[0, maxEnd]` без инверсии).
- **Safety-фиксы (E8-5.0 probe).** **Defect 1:** `record()` проверяет `isRecording()` после
  движка; тихий отказ движка откатывает clip mutes / monitor gate / automation write /
  `modelTakeActive` (recordSerial не инкрементится) и возвращает false с канонической EN-ошибкой
  из публичного `describeEngineRecordRefusal()`: `Engine_LoopNoRange`,
  `Engine_LoopRangeNotFinite`, `Engine_LoopRangeOutside`, `Engine_LoopWhileRecording`,
  `Engine_LoopInConcertTake`, `Engine_RecordLoopTooShort`, `Engine_RecordLoopPunchConflict`,
  `Engine_RecordRefused` + RU (`UiTranslationsRu.cpp`). **Defect 2:** self-stop движка (смена
  `looping` → `stopIfRecording`, seek, `stopRecording`) в `pollModelRecording` разбирает
  record pass (mutes/gate/automation pass/model-флаг) до capture/save;
  `withRecordPassMutesLifted` возвращает mute только пока идёт запись; `beginRecordPassMutes`
  пропускает `pendingTakeFiles` (новый тейк не остаётся замьюченным); гигиена `pendingTakeFiles`
  (старт/откат legacy, poll teardown). **Loop не влияет на `WavExport`** (рендер с loop
  совпадает с loop-off).
- **Решение A (владелец):** v1 = **loop playback + punch**, **loop-record отложен**. Факты
  probe E8-5.0: `record()` на зацикленном транспорте даёт **1 клип** + скрытые `_take_` /
  дубли / `<Deleted>` — recovery-риски. **Открытый вопрос для 5b:** studio-гейта на `record()`
  при `looping` сейчас нет; при появлении loop-UI (5b) добавить guard/решение (тесты self-stop
  намеренно используют loop — guard не должен их сломать).
- **Тесты:** unit — `loop range: ordered range and minimum duration`, `loop range: creates,
  resizes and moves without inversion`, `loop range: engine refusal messages have EN/RU catalog
  entries`; integration — loop range set/normalise/clear/guards, loop playback start/wrap
  (measured), loop points reopen + flags reset, record refused short loop / loop+punch / legacy
  rollbacks, engine self-stop model/legacy, `WavExport ignores loop playback`, loop refused
  during A/B measurement / concert recording session, generic `Engine_RecordRefused`, saved loop
  beyond shortened timeline still enables.
- **Гейт 2 ASan на `6d69c9c`:** сборка 1492.21 s, `ctest` **12/12**, **557.05 s** (integration
  494.31 s); unit **307 / 275 906**; targeted **13/13 (301)**, регресс **41/41 (5266)**,
  **12/12 (280)**; Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
- **Follow-up'ы (не блокеры):** `pendingTakeFiles` гигиена; teardown при `stopRecording` на
  играющем транспорте; guard/решение по `record()` при `looping` в 5b; `-Wshadow` nit (если
  есть); дельта-ревью `6d69c9c`.
- **Статус:** Epic 8 фаза 5a — **delivered in code** (loop playback core + record-pass safety;
  ручная приёмка `[5]` pending; per-phase dmg нет; `main` HEAD `116a4dd`). **Остаток фазы 5:**
  E8-5b loop band/жесты в ruler (6 px band, handles 8×8, `Alt`+drag move; не ломать
  scrub/Shift-export/marker/zoom controls) → E8-5c punch (`recordingPunchInOut`, `looping=false`
  при punch, split старых клипов по in/out + мьют окна, опц. авто-стоп, отказы concert/legacy) →
  E8-5d docs/приёмка/финальный dmg; loop-record — deferred.

### 7.41 2026-12-25 Epic 8 phase 5b (loop band в ruler, record-while-looping guard) — **delivered in code; review delta `approve`; 5c next**

- **Ветка/мердж:** `feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720`
  (`feat(studio): Epic 8 phase 5b — loop band in ruler + record guard while looping`) + фикс
  ревью `831676a` (`fix(studio): Epic 8 phase 5b review — rollback tests, band/marker priority,
  minors`) → **merge `cc9cc0c`** (`merge: Epic 8 phase 5b — loop band gestures/UI and
  record-while-looping guard (E8-5b)`; `--no-ff --signoff`; **11 файлов, +2038/−54**; новый
  `src/ui/TimelineLoopBand.h` 341 строка).
- **Ревью `code-reviewer`:** 1-й раунд **`changes requested`** (M1 потеряно покрытие
  rollback-веток Defect 1 после guard; M2 конфликт band с маркерами в 6 px полосе; миноры) →
  `831676a` (M1 reachable rollback-тесты model/legacy + хуки `getRecordSerialForTest()`/
  `hasPendingTakeFilesForTest()`, ветки `describeEngineRecordRefusal()` помечены
  defensive/diagnostic; M2 маркер выигрывает у body/create/toggle, handle-зоны выше маркеров,
  band рисуется до маркеров; handle hit-строки y1..8, short-range split resize без toggle,
  ПКМ-меню скрыто при пустом состоянии, единая `dragThreshold`, hover/Esc/disabled/меню-тесты)
  → **дельта-ревью `approve`** (нит-ы косметические: Alt-hover-курсор handle показывает
  resize, маркер ровно на границе рисуется поверх handle, disabled-курсор маркеров в Normal).
- **`src/ui/TimelineLoopBand.h` (pure, `juce_graphics` + pure):** band geometry — **6 px**
  высотой, отступ **2 px** сверху (`bandInsetTop=2`, строки y 2..7), жесты band body/create/
  toggle только в 6 px полосе; handles `▼` **8×8** (визуал y 1..9), hit-зоны ±8 px по x от
  края диапазона (8 px визуал + slop; полуширина 8 px), hit-строки **y 1..8**
  (`inHandleRows()`); `resolveGesture()` — приоритет: **controls (`[-][Fit][+]` / snap-чип) →
  `Shift`-выбор → loop handle-зоны (resize; `Alt` = move) → marker → band body (toggle /
  `Alt`-move / create на пустой полосе) → scrub**; disabled/no-edit → `none`; `Alt` вне полосы
  не меняет прежнее поведение; `loopMenuState()`; единая `loopband::dragThresholdPx = 3` (дубль
  из `Timeline.h` удалён, marker-drag использует ту же). **Короткий диапазон:** ширина band
  `< 2×handleHitHalfWidth` (16 px) → зона делится пополам: левая половина = `resizeStart`,
  правая = `resizeEnd`, toggle недоступен; ширина ровно 16 px — обычная ветка «ближний край».
- **`Timeline.{h,cpp}`:** отрисовка band — idle `accent`@18 %, при активном loop playback
  `accent`@30 % + **2 px** accent-полоса по низу band; handles `accent` full; **band рисуется
  под маркерами**; подписи тиков и маркеров сдвинуты на **`y+9`** (подписи y 9..21, тики
  y 21..25), чтобы освободить верхние 6 px; жесты: drag handle → resize (`LoopRangeMath`,
  `Session::setLoopRange`), `Alt`+drag по band/хэндлу → `move`, drag по пустой полосе → новый
  диапазон, клик по телу range → toggle loop playback (`setLoopEnabled`), ПКМ по полосе → меню
  «Turn loop playback on/off» + «Clear loop range» (`clearLoopRange`; меню не показывается при
  `!hasRange && !looping`, пункты enabled при `hasRange || looping`); `Esc` отменяет
  незавершённый press (уже применённые живые изменения диапазона не откатываются); курсоры/
  тултип; hover использует тот же `resolveGesture`, что и mouseDown; ошибки/статусы через
  callback `onLoopStatus` → существующий `showStatus` (EN-ошибки движка локализуются как
  раньше, напр. «Set a loop range first.»); `MainComponent.cpp` — подписка на `onLoopStatus`,
  `timeline.repaint()` после open.
- **`Session.{h,cpp}` — guard `record()` при loop playback:** отказ ДО любых изменений
  pass-state (mutes/gate/automation write/model flag/`pendingTakeFiles`/`recordSerial`), общий
  для model и legacy путей; EN `"Stop loop playback before recording. Loop recording is not
  available yet."` (ключ `Engine_RecordWhileLooping`), RU «Остановите воспроизведение по кругу
  перед записью. Запись в loop-режиме пока недоступна.». Решение владельца A: loop-record
  отложен (v1 = loop playback + punch). Ветки `describeEngineRecordRefusal()` (`Engine_Loop*`)
  оставлены как defensive/diagnostic mirror с комментарием — через `record()` недостижимы
  (guard раньше). Новые публичные test-хуки `Session::getRecordSerialForTest()` /
  `hasPendingTakeFilesForTest()` (const, message thread, не RT).
- **i18n:** 1 engine-ключ (`Engine_RecordWhileLooping`) + 8 `Timeline_Loop*` ключей (EN/RU):
  тултипы/меню/статусы.
- **Тесты:** unit — геометрия band/handles (треугольник, отсечение окна, narrow ruler),
  приоритет всех владельцев (6 px граница, y=1/8 для handle, body 2..7, overlapping handles,
  controls/snap поверх band, disabled/no-edit → none, Alt), short-range split, `loopMenuState`,
  EN/RU ключи; integration — drag create/resize/Alt-move/clamp/toggle + ошибка «Set a loop
  range first.» → callback; приоритет вне полосы (scrub, Shift, marker drag, zoom/snap поверх
  band, Alt вне полосы); open с сохранённым range → band виден (пиксели idle/active/
  индикатора); marker flag выигрывает у band body, loop handle выигрывает у маркера
  (`marker flag wins over band body; loop handle wins over marker`); hover/Esc/disabled
  mid-drag/ПКМ-меню (`loop band hover, Esc cancel, disabled mid-drag and empty menu`);
  **M1-фикс:** `record refused by engine with an open pass rolls back (model)` и `(legacy)` —
  реально достижимый движковый отказ при открытом pass-state (model: все `WaveInputDevice` в
  merge mode «Don't make recordings from this device»; legacy: MIDI `recordingEnabled=false`),
  проверяют rollback (mutes/gate/automation/`modelTakeActive`/`recordSerial`/`pendingTakeFiles`)
  и восстановление после снятия условия. Изменённые 5a-тесты: три «record refused при engine
  rejection (short loop / loop+punch / legacy)» → теперь тестируют studio-guard при looping
  (rollback + RU), recovery после выключения loop; model `engine self-stop` — loop-триггер
  заменён на seek (`setPositionSeconds(0.1)` → `performPositionChange` → `stop()`), покрытие
  teardown Defect 2 сохранено; legacy self-stop не менялся.
- **Отклонения от `EPIC8_UX_SPEC.md` §7:** active fill 30 % + 2 px accent-полоса (idle 18 %);
  клик по телу range = toggle (с отменой Esc); ПКМ-меню (toggle/clear; скрыто при `!hasRange
  && !looping`); подписи тиков/маркеров на `y+9`; нет текстовых подписей `loop-in`/`loop-out`
  (только `▼` 8×8); приоритет handle → marker → body (маркер выигрывает у body/create/toggle,
  handle-зона — у маркера; band рисуется под маркерами); hit-строки handle y 1..8
  (body/create/toggle только 6 px, y 2..7); короткий диапазон (<16 px) — split без toggle;
  горизонтальная hit-зона handle ±8 px от края; Esc-отмена незавершённого press без отката
  уже применённых live-изменений.
- **Гейт 2 ASan на `831676a` (105):** сборка `rc=0`; полный `ctest` **12/12**, **553.41 s**
  (integration 495.64 s, unit 7.69 s); unit **310 / 276 895**; integration **448** кейсов;
  targeted новых/затронутых **11/283** passed. **Числа:** Mac fast-set **3/3**
  (`raw_radio_studio_tests`, `concert_check_helpers`, `ui_ascii`);
  `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12`.
- **Follow-up'ы (не блокеры):** nit-ы ревью (m1–m3 из 5a; Alt-hover-курсор handle, маркер на
  границе поверх handle, disabled-курсор маркеров), прежние 5a follow-up'ы (`pendingTakeFiles`
  гигиена, teardown при `stopRecording` на играющем транспорте).
- **Статус:** Epic 8 фаза 5b — **delivered in code** (merge `cc9cc0c`; **no per-phase dmg**;
  `main` HEAD `cc9cc0c`). **Остаток фазы 5:** E8-5c punch-in/out (`recordingPunchInOut`,
  `looping=false` при punch, split старых клипов по in/out + мьют окна, опц. авто-стоп, отказы
  concert/legacy, UI, i18n, тесты) → E8-5d docs/приёмка/финальный dmg; loop-record — deferred
  (decision A). Ручная приёмка `MANUAL_TEST_EPIC8.md` `[5]` — pending у владельца. Установленная
  сборка не менялась: dmg `c167ee3d…` (15 295 314 B), binary `d0d09ea9…` (33 118 144 B,
  `--version 0.1.3`) из `a1dbdf4`/`a922bbe` — не содержит E8-3/E8-4/E8-5 и R7; rollback
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/`
  (prior `f52f156`).

### 7.42 2026-12-25 Epic 8 phase 5c (punch-in/out) — **delivered in code; review delta #2 `approve`; 5d next**

- **Ветка/мердж:** `feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210`
  (`feat(studio): E8-5c punch-in/out plan, Session API, recording, auto-stop and loop-band UI`)
  + `6a4c58e` (tests/probe adaptation) + `cf3b768` (`fix(studio): E8-5c review — effective punch
  window, prep auto-restore, overlapping clips, raw engine probes`) + `6b0f693`
  (`fix(studio): E8-5c delta review — partial-take punch restore, plan cleanup, test stability`)
  → **merge `e7781fd`** (`merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording,
  auto-stop, loop-band UI)`; `--no-ff --signoff`; **10 файлов, +4401/−17**; новый
  `src/studio/PunchPlan.h` 256 строк).
- **Ревью `code-reviewer`:** раунд 1 **`changes requested`** (B1 partial punch оставлял немую
  дыру `[in,cursor)`; B2 стоп/отказ до захвата звука оставлял окно замьюченным; B3 два
  перекрывающихся клипа на armed-треке — второй мьютился целиком; B4 потеряны сырые
  engine-probe факты P5/P6/P10b/P11b; миноры) → `cf3b768` → дельта #1 **`changes requested`**
  (R1 ручной stop внутри окна оставлял немой хвост окна; M1–M6) → `6b0f693` → **дельта #2
  `approve`** (N1–N6 — не блокирующие follow-up'ы).
- **Probe E8-5c.0 (Tracktion 3.5.0, raw-кейсы + факт-блок):** авто-стопа записи на punch-out в
  движке **нет** (pass ждёт остановки транспорта); `stopRecording(false)` на играющем
  транспорте вставляет клип синхронно, но Session-capture ждёт стопа транспорта; overlay
  (`mergeMode=0`), take-stack (`captureModelTakes`) мьютит старый пересекающийся клип
  **целиком** → обязателен pre-split в in/out + mute окна; тейк-файл = 0.5 с pre-roll + окно +
  0.8 с guard, offset клипа 0.5 (pre-roll срезан), клип клампится к `[in,out]`, частичный
  punch из курсора внутри окна → клип `[cursor,out]`; count-in (−0.75 с 1 доля / −2.25 с 1 такт
  при 120 BPM) окно не съедает; пороги движка: мёртвая зона `playStart < loopEnd − 0.5` →
  punch-out игнорируется, `(loopEnd, loopEnd+0.1)` → zero-length клип, `≥ loopEnd+0.1` →
  ревинд на `loopStart−1.0`, окно 0.5 с с курсором на in → punch-out игнорируется, 1.0 с →
  применяется; MIDI legacy punch — без take-стека/мьюта старого; без диапазона (0,0) → нулевой
  клип; `WavExport` с punch-флагом идентичен без; `save` пишет `recordPunchInOut`, `open`
  сбрасывает флаг (точки сохраняет).
- **`src/studio/PunchPlan.h` (pure, `juce_core`):** `minWindowSeconds=1.0`,
  `engineDeadZoneSeconds=0.5`, `engineRewindSeconds=1.0`, `engineRewindThresholdSeconds=0.1`,
  `autoStopEpsilonSeconds=1e-6`; `ClipSpan`, `SplitPoint{clipIndex,time}`,
  `Plan{splitPoints, muteClipIndices}` (per clip); `effectivePunchWindow(cursor, window)` =
  `[max(window.start, punchResolvedStart(cursor,window)), window.end]` (partial из курсора
  внутри окна → `[cursor,out]`; dead-zone курсор → `[cursor,end]`-кламп); `planPunchWindow`
  (резы строго внутри клипа с margin, касание — не overlap; уже muted не включаются; все
  перекрывающиеся клипы); `punchWindowUsable(range, min=1.0)`; `punchCursorZone`/
  `punchDeadZone`/`punchResolvedStart`; `shouldAutoStopPunchRecording`; `clipOverlapsWindow`;
  `loopband::LoopMenuState` расширен (`punchArmed`, `punchToggleEnabled`),
  `loopMenuState(hasRange, looping, punchArmed, punchUsable)`, `punchLabelMinWidth=32`,
  `punchLabelRect`.
- **`Session.{h,cpp}` — Session API:** `setPunchInOutEnabled(bool, String& error)` /
  `isPunchInOutEnabled()`; флаг = `Edit::recordingPunchInOut` (TRANSPORT state, persist,
  `markAsChanged()` только при фактической смене, без undo); guards: нет сессии / запись+pass /
  A-B (действие `"change punch in/out"` + RU) / concert RECORDING; взаимоисключение:
  `setPunchInOutEnabled(true)` при `looping` выключает looping; `setLoopEnabled(true)` при
  armed punch → отказ `Engine_LoopWhilePunch`; `clearLoopRange` сбрасывает и punch;
  `setLoopRange` при armed punch разрешён (окно <1 с — отказ на `record()`); open reset
  сбрасывает флаг (точки сохраняются).
- **`record()` с punch armed** (guard'ы до любых мутаций pass-state; первым — 5b-guard
  `Engine_RecordWhileLooping`): concert → range (`Engine_PunchRangeRequired`, "Set a punch range
  first.") → окно <1 с (`Engine_PunchRangeTooShort`) → мёртвая зона `[loopEnd−0.5,
  loopEnd+0.1)` (`Engine_PunchBeforePunchOut`) → legacy/MIDI-armed (MIDI-only → legacy-путь;
  MIDI+model → отказ всего прохода) `Engine_PunchLegacyUnsupported`. **Prep** (model audio
  armed): `preparePunchTracks` по эффективному окну — split в in/out + mute окна, **одна
  undo-транзакция «Punch in/out»** (лениво, один `commitStructural` до roll), без pass-мьютов
  (`beginRecordPassMutes` не вызывается — pre/post звучат), трекинг собственных мьютов
  (`punchPrepMutedClips`); при `≥ loopEnd+0.1` — `setPosition(loopStart−1.0)` (прежняя позиция
  восстанавливается при отказе движка); отказ движка после prep → откат pass-state +
  восстановление prep-мьютов. **Восстановление при неполном покрытии** (`finishPunchPrep`):
  полное покрытие тейком — мьюты остаются; иначе (early stop до/внутри окна, отказ движка,
  self-stop/device-loss, stop в середине окна) tracked prep-клипы: без пересечения с тейком →
  размьют целиком; частичное → разрез по границам тейка (с `minClipSeconds`) + размьют
  незакрытых кусков, покрытый остаётся muted (без дубля old+new); пользовательские mute не
  трогаются; zero-length take (`≤1e-6`) отбрасывается (клип снимается, take-запись не
  создаётся); `close()` восстанавливает/сохраняет через `finishPunchPrep`; `createOrOpenEdit`
  сбрасывает prep-состояние; live-клип и `getActiveTake()` клампятся к
  `[max(punchIn,loopStart), min(pos,loopEnd)]`. Prep — undoable (детерминированно 2 шага:
  restore/prep при неполном покрытии; prep/тейк при успехе); флаг — не undo.
- **Авто-стоп:** `pollPunchRecording()` в `timerCallback` (10 Hz, message thread) перед
  `pollModelRecording()`: `isPunchInOutEnabled && isRecording && !isRendering && livePosition ≥
  loopEnd` (eps 1e-6) → **полный `Session::stop()`** (pass teardown + capture; идемпотентно;
  тихо, без статус-ключа). Отклонение v1: транспорт на punch-out не продолжает играть
  (follow-up); без пользовательского тумблера.
- **UI:** ПКМ-меню band — loop toggle (disabled при armed punch) / `Arm punch in/out`
  (disabled, если окно <1 с) / `Disarm punch in/out` / Clear; индикация armed punch — заливка
  как active + рамка и торцы `brand::error` 1 px + подпись `PUNCH` (7 px mono, ширина ≥32 px,
  технический all-caps токен как `REC`) + tooltip; клик по телу band при armed → ошибка в
  `onLoopStatus`; жесты/приоритеты 5b, scrub/Shift/marker/zoom/snap не тронуты; кнопки в
  transport-row и хоткея нет (follow-up).
- **i18n:** Engine: `Engine_PunchWhileRecording`, `Engine_PunchInConcertTake`,
  `Engine_PunchRangeRequired`, `Engine_PunchRangeTooShort`, `Engine_LoopWhilePunch`,
  `Engine_PunchBeforePunchOut`, `Engine_PunchLegacyUnsupported`; Timeline:
  `Timeline_LoopMenuPunchEnable`/`Timeline_LoopMenuPunchDisable`,
  `Timeline_LoopStatusPunchOn`/`Timeline_LoopStatusPunchOff`,
  `Timeline_LoopBandPunchTooltip`; RU-переводы + RU-словарь A/B (`"change punch in/out"`).
- **Тесты:** unit **316** (было 310), integration **481** (было 448); новые unit (punch plan
  splits/mute/effective window/overlapping clips, cursor zones, menu state, label rect, EN/RU);
  integration 13+ кейсов (set/guards/mutual exclusion/clear/dirty/open reset; writes only window
  + undo/redo; partial from inside; cursor beyond → rewind; count-in; multi-track;
  legacy/MIDI/concert отказы; engine refusal rollback + restore; manual stop mid-window tail
  audible + `WavExport`; stop на punch-in без zero-length; already-muted no empty transaction;
  overlapping clips both split; auto-stop at punch-out; stopping before punch-in no clip; second
  tick no double-insert; punch+`WavExport`); raw probe-кейсы 5 + Session-path P1–P11; 5a/5b
  тесты не изменены (дифф аддитивный).
- **Гейт 2 ASan на `6b0f693` (105):** сборка `rc=0`; полный `ctest` **12/12**, **602.32 s**
  (integration 543.69 s, unit 7.59 s); unit **316 / 278 897**; integration **481** кейс;
  targeted `punch*,loop band*,loop range*,record refused*,WavExport*` **51/51 (1380 asserts)**;
  Release targeted **51/51**, регресс `timeline:*,engine self-stop*,loop points survive*,WavExport*`
  **21/21 (477)**. **Числа:** Mac fast-set **3/3**; `python3 tools/check_ui_ascii.py src --i18n`
  → OK; `add_test=12`.
- **Отклонения/решения:** авто-стоп всегда полный (транспорт останавливается на punch-out;
  «playback continues» — follow-up), тихий, eps 1e-6; тик 10 Hz — при задержке тика клип всё
  равно клампится к `[in,out]`; min окно **1.0 с** (движковый порог punch-out 0.5 с),
  `setLoopRange` при armed punch допускает <1 с — отказ на `record()`/меню; prep — одна
  undo-транзакция, undo-стек детерминирован (2 шага), prep-мьюты восстанавливаются при
  завершении без полного покрытия (включая mid-window stop и engine refusal); zero-length take
  отбрасывается (ко всем model-текам — N5), файл тейка остаётся на диске; legacy/MIDI-armed и
  concert RECORDING → отказ (обычная концертная студийная сессия loop playback допускает,
  punch-запись — нет); `PUNCH`-подпись 7 px mono (band 6 px).
- **Follow-up'ы (не блокеры):** N1 `close()` при активном punch-roll оставляет замьюченное окно
  на диске (нет capture/save); N2 `close()` между `stop()` и тиком `pollModelRecording` →
  возможен дубль old+take при save; N3 глобальный `fullCoverage` (любой take) вместо
  per-track на multi-track; N4 порог junk `1e-6` vs margin `1e-3`; N5 junk-drop для всех
  model-теков (вне 5c) + сиротский файл; N6 `ensureTransaction` до вставки (редкая пустая
  открытая транзакция); ранее: playback continues на punch-out, хоткей/кнопка punch, MIDI
  punch, pre-roll отдельно от count-in, undo-transaction границы (350 ms), 5a/5b nit-ы,
  `pendingTakeFiles`, teardown `stopRecording` на играющем транспорте.
- **Статус:** Epic 8 фаза 5c — **delivered in code** (merge `e7781fd`; **no per-phase dmg**;
  `main` HEAD `e7781fd` + docs-коммит). **Фаза 5 (5a/5b/5c) — code complete.** **Остаток — 5d:**
  docs (этот sync)/manual `[5]`/финальная приёмка владельца/опциональный финальный dmg из
  `main`. **Переустановка приложения обязательна:** установленная сборка (dmg
  `c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7`, 15 295 314 B; binary
  `d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6`, 33 118 144 B,
  `--version 0.1.3`; build `a1dbdf4`/code `a922bbe`) **не содержит** E8-3/E8-4/E8-5 и R7;
  rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/`
  (prior `f52f156`). Ручные приёмки `[3]`/`[4]`/`[5]` — **pending у владельца**.

### 7.43 2026-12-26 recording-session reopen fix (баг 0.1.4) — **delivered (merge `7577cca`); review delta #2 `approve`; требуется новая сборка + восстановление концертов**

- **Ветка/мердж:** `fix/recording-session-reopen` от `main` `3409c12`: `0a4f7cc`
  (`fix(session): repair recording-session reopen (trim offset, stale model, legacy rails)`) +
  `259d1fa` (`fix(session): address review of recording-session reopen (M1 + minors)`) +
  `e348ba7` (`fix(session): keep user input tracks/model rows on reopen (M1 residual + minors)`)
  → **merge `7577cca`** (`merge: recording-session reopen fix — clip offsets, stale input model,
  legacy rails (reconcile/remap)`; **8 файлов, +2541/−146**; `src/studio/InputTrackModel.{h,cpp}`,
  `src/studio/Session.{h,cpp}`, `src/main.cpp`, `tests/test_integration.cpp`,
  `tests/test_studio.cpp`, `tests/check_rebuild.py`).
- **Баг (установленная 0.1.4 = `aed06c0`, бинарь `b90c55e0…`, dmg `c42ec699…`):**
  - `concert-19-12-2026` (13 каналов, аварийная запись: каналы разной длины в журнале,
    `take.trimmed` до 294 478 672 кадров = 6134.972 с) — «всплески/звук только на tom2».
    Root cause: `remapConcertClipsToCanonical` обрезал длинные клипы через
    `Clip::setEnd(..., preserveSync=false)` → Tracktion сдвигал `offset` на `oldLen−newLen`
    (у 9 каналов oldLen 572 487 504 → canonical 294 478 672 ⇒ offset ≈ 5791.85 с; tom2
    203.669; mic 1.301; bass 2.261; git 0) → клип читал хвост/EOF. Не регрессия 0.1.4
    (дефект с R2-A3d `66ea413`, 7 дек; 0.1.4 лишь перезаписал `studio/`). Разная длина
    каналов в исходной записи — ожидаемое следствие инцидента диска.
  - `concert-19-12-2026-full` (10 каналов: bd, dro, tom1–3, aux_l, aux_r, hat_l, hat_r,
    efir_mic; hw 1..5,9..12,14; 3:18:44 = 11923.943 с = 572 349 264 кадра) — в 0.1.4 появились
    `mic_1` и «Track 10», `mic_1` играет hat, `Track 10` — `efir_mic`, `dro`/`efir_mic`
    потеряны, клипы задвоены со сдвигом на 1. Root cause: позиционный маппинг
    `channels[i] → audioTracks[i]` при 8 playback + 2 stale input-треках из протухшей
    2-входовой `inputTrackModel` (`mic_1` hw1, `Track 2` hw15); `createOrOpenEdit` на первом
    открытии recording-сессии сеял `studioDefault(2)`; `openConcertSession` принимал
    манифест-модель только если `inputTrackModel.isEmpty()`; legacy-layout 13 треков
    (`rrsInputTrack=1` + `rrsInputFirstChannel`) не конвертировался; `restoreLinkGroups`
    валидировал индексы по имени/позиции; поиск роли `contains` путал `mic` с `efir_mic`.
- **Фикс (`e348ba7`):**
  - `remapConcertClipsToCanonical`: владелец клипа по `rrsStudioChannel` (позиция — только
    legacy-fallback) + приоритет exact/имя/стем/роль (`channelIndexOwningClipSource`, сравнение
    только по имени файла по токенам, NFC/NFD, составные роли `efir_mic` > `mic`);
    misplaced-клипы (чужой источник) удаляются с warning (`releaseEmbeddedEditorIfOwnedByClip`);
    геометрия в `[0, len]`: whole-take `[0, fileLen]` только при `start≈0 && offset>0 &&
    length≈fileLen`, split/offset клампятся с сохранением offset (в т.ч. `length == fileLen &&
    start>0`), looped не трогается; тримминг с `preserveSync=true`; идемпотентно;
    split/duplicate/offset/clipId/плагины сохранены.
  - Новая `reconcileConcertTracks(project, persist, &insertFailed)` в `openConcertSession` до
    `restoreLinkGroups`/модели/remap: по `channels[]` манифеста — конверсия legacy input-rails
    (`rrsInputTrack`/`rrsInputFirstChannel`/… снимаются, release input targets) в playback;
    удаление только stale input-треков (принадлежащих заменяемой stale-модели по
    `engineItemID`/seed-имени row/≤2-строчной `studioDefault`-форме; hardware-match только для
    seed-имён; `modelIsForeignStale = !matchesChannelLayout &&
    !oldModelCarriesManifestChannels`), вставка отсутствующих playback-треков в порядке каналов
    (`TrackInsertPoint`), `rrsPlaybackTrack`/`rrsStudioChannel`/имена;
    `detachMeters`/`refreshMetersIfNeeded`/`ensureTrackGainStagePlugins`; перед деструктивом —
    уникальный бэкап `session.tracktionedit.bak-<UTC>` (`makeUniqueSessionBackupFile`;
    `-2/-3…`), при отказе бэкапа — fail-closed (warning `… no layout changes were applied.`,
    структурные изменения пропускаются); warning со списком `removed N stale track(s) [...];
    inserted M missing channel track(s) [...]; backup: <file>`; `insertNewAudioTrack == nullptr`
    → warning + `lastError` (не перетирается, объединяется); guard `openingConcertSession` в
    `createOrOpenEdit` (отключает seed `studioDefault(2)` и model→engine recovery на время
    открытия concert/recording-сессии; RAII).
  - Модель: empty → `adoptConcertInputModel(hardware, roles)`; legacy →
    `repairLegacyConcertInputs`; иначе `replaceConcertInputModelPreservingUsers` (манифест-пресет
    + сохранение строк пользовательских input-треков по `engineItemID`→имени→hardware,
    model-only extras если старая модель уже содержала все каналы манифеста, каждому выжившему
    треку — строка, trim/enabled/armed переносятся; warning `Preserved N user input track(s) in
    the model`); `InputTrackModel::matchesChannelLayout` (count, `tracks[i].inputHardware`,
    `inputs[]` count≥channels + `findInput(hw)`); `inputsConfigured=false; configureTracks()`.
  - Пользовательский input-трек (включая дефолтное имя `Track N` от `addAudioTrack()`) переживает
    reopen с клипом и строкой модели.
  - `restoreLinkGroups`: резолв по channel identity/роли манифеста, `sameRoles` как множество,
    пере-резолв/добавление пар из манифеста; `writeStudioNotes` пишет `leadRole` ролью канала;
    `findTrackIndexByChannel` guard `channelIndex<=0`.
  - `persist=false` (`--verify`/`--export-context`): reconcile/remap/модель/notes не мутируют
    Edit.
  - `rebuildFromRecordingJson`: уникальные `.bak-<UTC>` edit+notes, move-бэкап, откат при
    провале (`restoreBackups` проверяет `moveFileTo`, `(rollback failed: …)`), overload
    `(const File& concertRoot)`, CLI `--rebuild-from-record <concert-root>` не открывает сессию
    заранее (может пересобрать нечитаемый edit); GUI — кнопка Rebuild (панель Inputs/Tracks).
- **Ревью `code-reviewer`:** раунд 1 **`changes requested`** (M1 + миноры) → `259d1fa` →
  дельта changes (M1-residual) → `e348ba7` → **дельта #2 `approve`** (5 миноров-не-блокеров:
  per-track поля manifest-rows при replace; enabled/armed из stale-модели на manifest-инпуты;
  fail-closed только reconcile; edge stale≤2 + user `Track N`; тест-пробелы per-track/disabled/
  validate).
- **Тесты:** unit `matchesChannelLayout` + inputs[]/repair (**106 assertions**); integration
  +10 (итого **492**): `recording session reopen: stale input model and input rails are
  repaired…` (198), `…legacy input-track layout opens as playback rails…` (190), `…a Track-N
  user input track from addAudioTrack survives with its clip and model row` (36), `concert
  remap: a clip longer than the canonical take is trimmed from the tail (offset stays 0)` (13),
  `…looped clips are untouched…` (33), `…rebuild from record.json…` (64/21), read-only (14),
  `leadRole` (15), role tokens vs каталоги/NFD (22), split/duplicate (74), lead-pair (13),
  reopen/rename (22/8).
- **Гейты:** Mac fast-set **3/3** (10.23 s); unit `--count` **316**;
  `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`; **ASan на `e348ba7` (105):**
  сборка `rc=0`, полный `ctest` **12/12**, **612.22 s**, integration `--count` **492**,
  targeted 15 кейсов passed, ASan/LSan чисто. Проверено на копиях обоих концертов: 13ch → 13
  треков, 12 клипов чинятся (offset 0, length 6134.972), все playback; -full → 10 треков,
  `removed 2 stale`, `inserted 2`, 7 misplaced удалены, бэкап создан; повторный open
  идемпотентен; `--verify ok:true`.
- **Установленная сборка:** 0.1.4 (`aed06c0`; бинарь `b90c55e0…`, dmg `c42ec699…`) **содержит
  баг** — требуется **новая сборка с фиксом (`7577cca`+) и переустановка** (решение о
  версии/теге — оркестратор/владелец).
- **Восстановление данных владельца (в `~/concerts` ничего не выполнялось):** бэкапов `.bak*`
  в `concert-19-12-2026/studio` и `concert-19-12-2026-full/studio` нет; оба `studio/`
  перезаписаны 0.1.4 (26.12 11:02–11:08). Шаги:
  1. `cp -R studio studio.before-fix` (или с датой) для обеих сессий; перед открытием ценных
     `~/concerts` — также для `concert-2026-12-12`.
  2. Поставить сборку с фиксом.
  3. Просто открыть обе сессии — фикс совместим с испорченными `studio/` и чинит на месте
     (13ch: 12 клипов offset=0/length 6134.972, 13 legacy input-треков → playback, notes/модель
     13 каналов hw 1..12,14; -full: 2 stale input-трека удаляются, возвращаются `dro`/`efir_mic`,
     7 misplaced удаляются, 10 треков × 1 клип, модель 10 каналов hw 1..5,9..12,14, links
     pair_aux+pair_hat).
  4. При желании «чистый» вариант — GUI Inputs/Tracks → **Rebuild** или CLI
     `raw-radio-studio --rebuild-from-record ~/concerts/<slug>` (создаёт `.bak-<UTC>`).
  5. Проверка: `raw-radio-studio --open-project ~/concerts/concert-19-12-2026-full --verify` →
     `ok:true`, `tracks:10`, clips 10/10; для `concert-19-12-2026` → `tracks:13`, clips 13/13.
     Сырьё (`record.json`, `audiofiles/`, `journal.jsonl`) не меняется.
- **Прочие сессии владельца (аудит read-only, не менялось):** `rap-061226-*` (21 шт.) — все
  3-канальные (`mic`, `room_l`, `room_r`), `completed`; уже открытые (v0.1.3) — 3 трека ×
  1 клип, offset 0, 1 link-group; **смешанные/legacy (риск до фикса):** `lisa-5` (4 трека,
  1 input-rail), `nik-1` (6 треков, 3 input-rails); 3-input модель у `lisa-2`, `lisa-5`,
  `nik-1`, `nik-6`, `nik-7`; **не открывались** (нет `studio/`): `leha-2`, `nik-2`, `nik-3-2`,
  `nik-3-2-2`, `nik-4`, `nik-5`, `nik-6-1`; `lissa-day-041226` — 4 канала (`mic_1`, `mic_2`,
  `room_l`, `room_r`), 4 трека × 1 клип, offset 0, 1 link-group, 1 маркер, 3345.8 с — чисто;
  `concert-2026-12-12` — 11 каналов (bd, dro, tom1, tom2, hat, mic, git, bass, aux_l, aux_r,
  efir_mic), все файлы равной длины 607 189 840 кадров = 12 649.788 с (3:30:50), `completed`;
  session: 11 playback + `Reverb` (id 1973, возврат) + лишний input `mic_1` (id 2117,
  `rrsInputTrack=1`) из 1-input модели; 32 региона + точки `solo start/end`, `cut start/end`;
  `studio/mix/regions`, `studio/mix-work/` (41 элемент), `report/record-check.json`, бэкап
  `session.tracktionedit.bak-20261217T075336Z`; 0.1.4 его не открывала (mtime 22 дек).
  **Рекомендация:** открывать после установки сборки с фиксом; перед открытием
  `concert-2026-12-12` (ценная разметка/mix-work) — `cp -R studio studio.before-fix`.
- **Follow-up'ы (не блокеры, из ревью):** 5 миноров дельта-ревью #2 (см. выше); реальное
  прослушивание/GUI-волны headless не проверялись; в `concert-19-12-2026-full/studio/notes.json`
  может остаться `pair_aux.leadRole="aux_r"` (косметика старого сдвига).

### 7.44 2026-12-26 0.1.5-alpha (`c0e30bd`) — **сборка, dmg, установка и восстановление обоих концертов выполнены; verify `ok:true`; installed — awaiting owner acceptance**

- **Сборка/dmg/установка:** см. §1 «Артефакт установки» — `scripts/local-macos-build.sh --jobs 4
  --test` (fast-set **3/3**, build 5636 s, ccache 1425/3893 = 36.60 %, полная пересборка из-за
  смены версии в CMake); бинарь `17c660aa4cd66df4e40a53f5f0f489eb97cec8eca031b1e29b18f022fcfc598f`
  (33 387 632 B, `--version` 0.1.5, Info.plist 0.1.5/0.1.5); dmg
  `dist/raw-radio-studio-0.1.5-macos-arm64.dmg` — 15 416 212 B, mtime 2026-12-26 19:21:32 MSK,
  sha256 `3ee00f4b0e6362b33e2df5da7eb50ec13bab0da23a9295c39cf35fb0fbb0a8dc`, `hdiutil verify`
  VALID; атомарная установка, quarantine снят (`xattr -lr` пуст), sha установленного == бинарь в
  dmg, GUI не запускался намеренно (оговорка про `--help` — §1). Rollback:
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261226T162146Z/`
  (0.1.4 `aed06c0`, бинарь `b90c55e0…`).
- **Санити-чек фикса в установленном бинаре (`strings`):** `no layout changes were applied`
  (fail-closed reconcile), `Session track layout repaired`, ` Preserved ` (рантайм-склейка
  `Preserved N user input track(s) in the model`), `--rebuild-from-record` в usage-строках;
  `--open-project`/`--verify`/`--export-context` на месте.
- **Восстановление концертов (headless CLI, без GUI; `--rebuild-from-record` НЕ запускался):**
  - `~/concerts/concert-19-12-2026` (13ch): `--open-project <dir>` exit 0, лог
    `[session] repaired 12 concert clip(s) whose source window ran past the end of the take`,
    `concert clips repaired in place (geometry=12, misplaced=0)`; `--verify` → **`ok:true`**,
    `channels:13`, `tracks:13`, `clips:{total:13, resolved:13, allResolved:true, missing:[]}`,
    `editLengthSeconds:6134.972333333333`, `linkGroups:2` (`pair_aux` lead `aux_l`, `pair_hat`
    lead `hat_l`), все `checks.*` true. `notes.json`: 13 треков `trackIndex` 0..12 (нет `-1`),
    модель `inputs` hw **1..12,14** (роли bd, dro, tom1, tom2, tom3, mic, git, bass, aux_l,
    aux_r, hat_l, hat_r, efir_mic), `tracks` 1..13 соответствуют inputs. `session.tracktionedit`:
    13 `TRACK` (`bd..efir_mic`, `rrsStudioChannel` 1..13, `rrsPlaybackTrack=1`) × по 1
    `AUDIOCLIP` (start 0.0, **offset 0.0**, length **6134.972333333333**, source — свой WAV);
    `mic_1`/`Track N`/дублей нет. `.bak` не создавался (только неразрушающий remap геометрии).
    Сырьё не тронуто: `record.json` sha256 `aedf96aa…` (7803 B, mtime 19.12 22:21:56),
    `journal.jsonl` 19 186 538 B / 19.12 22:19:28 на месте; `audiofiles/*.wav` — размеры/mtime
    без изменений.
  - `~/concerts/concert-19-12-2026-full` (10ch): деструктивный reconcile выполнен на первом
    открытии (авто-открытие последней сессии случайной `--help`-пробой, 19:21:53; см. §1) —
    создан бэкап `studio/session.tracktionedit.bak-20261226T192153Z` (23 787 B — испорченный
    0.1.4-edit); последующий явный headless `--open-project` — exit 0, идемпотентно (без новых
    бэкапов/мутаций), `--verify` → **`ok:true`**, `channels:10`, `tracks:10`,
    `clips:{total:10, resolved:10, allResolved:true, missing:[]}`,
    `editLengthSeconds:11923.943`, `linkGroups:2` (`pair_aux` lead `aux_r` — косметика,
    `pair_hat` lead `hat_l`), все `checks.*` true. `notes.json`: 10 треков `trackIndex` 0..9,
    модель hw **1..5,9..12,14** (bd, dro, tom1, tom2, tom3, aux_l, aux_r, hat_l, hat_r,
    efir_mic). `session.tracktionedit`: 10 `TRACK` × 1 `AUDIOCLIP` (start 0.0, **offset 0.0**,
    length **11923.943**): `bd, dro, tom1, tom2, tom3, aux_L, aux_R, hat L, hat R, efir_mic` —
    `dro`/`efir_mic` вернулись, `mic_1`/`Track 10`/дублей нет. Сырьё не тронуто: `record.json`
    sha256 `15c3d257…` (6389 B, mtime 20.12 00:08:56), `audiofiles/*.wav` — размеры/mtime без
    изменений.
  - `studio.before-fix` обеих сессий не трогались.
- **Логи/выводы:** `$TMPDIR/opencode/concert-recover-015/` (`build.log`, `pre-state.txt`,
  `post-state.txt`, `open-*.log`, `verify-*.json`).

### 7.45 2026-12-27 Automation lane UX fix + linked-pair fader/pan/wheel trim (FR-MX-4 partial) — **delivered (merge `8b836d4`); review delta `approve`; build 0.1.6 required**

- **Что и зачем:** два баг-репорта владельца на 0.1.5 (`c0e30bd`) — пустая lane
  volume-автоматизации не показывала кривую/уровень, грубый шаг/невозможно попасть в −5 дБ,
  «ус» (Bézier-ручка) не брался мышью; фейдер участника linked-pair с кривой в Read+play
  падал ошибкой `Track belongs to a linked pair; use the pair automation API.`
- **Ветка/коммиты:** `fix/automation-lane-ux` от `main` `bf29413`: `53f274e`
  `fix(ui): automation lane baseline, value snap/readout and Bezier handle drag` + `0dce37b`
  `fix(mixer): trim linked-pair curve from member fader/pan/wheel (FR-MX-4)` + `44ef266`
  `fix(review): pair gesture in-place from base, lane hover/readout and hit-test cleanups` →
  **merge `8b836d4`** (`merge: automation lane UX fix (baseline/readout, value snap, Bezier
  handle drag, linked-pair fader trim)`; `--no-ff --signoff`; **10 files, +1480/−165**:
  `src/studio/Session.{h,cpp}`, `src/ui/AutomationLaneLayout.h`, `src/ui/AutomationLaneModel.h`,
  `src/ui/MainComponent.{h,cpp}`, `src/ui/MixerPanel.{h,cpp}`, `tests/test_integration.cpp`,
  `tests/test_studio.cpp`).
- **Root cause / фикс:**
  1. **Пустая lane:** нет точек → нет кривой. Теперь пунктирная baseline текущего
     (статического) уровня + pill-значение (track/master/pair/plugin); значение из кэша
     `refreshAutomationLaneCaches`, кэш инвалидируется change-сообщениями; при `busy`/render
     lock или отсутствующей цели baseline не показывается; `Auto_EmptyLane` сохранён.
  2. **Снап значения:** volume 0.5 дБ (`Shift` — 0.1 дБ), pan 0.05 (`Shift` 0.01), normalized
     0.01 (`Shift` 0.001); магнит к baseline ±2 px; `Alt` отключает сетку, снап и магнит;
     `Shift`-драг — смещение указателя ×0.1 (было ×0.25); чисто горизонтальный драг значение
     не меняет (снап только при смене Y); hover-readout `время  значение` (кэш; тултип;
     пересчёт при смене `Shift`/`Alt` без движения мыши; кламп по ширине band; `mouseExit`
     чистит); новых i18n-ключей нет (49 `Auto_*`).
  3. **Bézier-ручка:** `handleAutomationLaneMouseDown` вызывал `selectTrack` (внутри
     `clearAutomationSelection`) и безусловный `clearAutomationSelection` до hit-теста →
     `shapeHandleHitAxis` всегда false (hover работал, т.к. не сбрасывал выбор). Фикс:
     `selectTrack` только при смене трека; hit-тест по `selectedBefore`; единый
     `autolane::hitTestCurveBand`/`automationCurveHitAt` (приоритет точка → ручка → полоса)
     для hover/mousedown/double-click/cursor/tooltip; чистый `decideCurveBandMouseDown` в
     `AutomationLaneLayout.h`; drag ручки двигает `c` (−1…+1), одна undo `Curve shape`,
     double-click по ручке = Linear, `Esc` отменяет; при одной точке ручка не рисуется
     (правило движка, ровная линия).
  4. **Pair trim (FR-MX-4 partial):** `Session` pair-offset жест
     `beginPairAutomationOffsetGesture`/`offsetPairAutomation`/
     `endPairAutomationOffsetGesture`/`isPairOffsetGestureActiveFor` (+`getLinkGroupIndexForTrack`);
     `AutomationOffsetGesture` с `pairBasePoints`+`pairRequestedDelta` — in-place
     `setPointValue` от базы (без clear+add на каждый move, без clamp-drift; fallback
     clear+add только при разном числе точек); одна undo `Offset pair volume|pan automation`,
     один save на end, пустой жест без undo/save; отказы: recording/rendering/активный
     write-pass/нет группы/нет кривой; `MixerPanel` `hasStripAutomationCurve` смотрит
     pair-кривую: fader/pan/wheel участника пары с кривой → pair-жест, без кривой — прежний
     static-путь; generic track API участнику пары по-прежнему отказывает; write-on-move
     (Touch/Latch/Write) для участника пары по-прежнему запрещён (P2-1b); recording/render
     guards только у нового pair API (track/master offset не менялись — задокументировано в
     `Session.h`).
  5. **Прочее:** `refreshEditButtons()` при снятии выбора клипа кликом по лейну;
     `haveBase` только для существующей цели и не в `busy`; `formatPluginParameterValue` не
     зовётся при offline render/записи.
- **Ревью/гейты:** раунд 1 `changes requested` (M1: pair-жест clear+add на каждый move →
  in-place; миноры) → `44ef266` → дельта **`approve`** (остаточные ниты: двойной
  `getPairAutomation` в begin; ключ кэша readout без identity lane/параметра; двойной
  hit-test за клик; fallback-крайность при клампнутом pan; доки — этот docs-коммит). **Гейты
  на `44ef266`:** Mac fast-set **3/3** (build 569 s); `python3 tools/check_ui_ascii.py src
  --i18n` → OK; `add_test=12`; ASan 105: полный `ctest` **12/12** (**612.06 s**); unit **318 /
  278 962**; `automation:*` **44/44 (2423 assertions)** ×3; unit `automation*` 13/13; новые:
  pair gesture 118/118, lane mouse flow 33/33.
- **Флейк:** один прогон `automation:*` дал 43/44 (имя кейса не восстановлено, лог обрезан);
  после — 3×44/44 и полные прогоны зелёные; `playback_selftest` — известный флейк (11/12 →
  повтор 12/12). Невоспроизведён, записан.
- **Состояние/очередь:** установленная 0.1.5 (`c0e30bd`) фикса **не содержит** — нужна сборка
  **0.1.6** (release-bump коммит следом) + переустановка + выдача владельцу; ручные проверки —
  `MANUAL_TEST_P2.md` §3d `[2-1d]` (pending). Follow-up'ы (не блокеры): pair write-on-move/
  mode/pair strip (FR-MX-4); ниты ревью; курсоры из `UX_AUTOMATION.md` §3.3 не реализованы.
- **Доки:** `USAGE.md`/`USAGE_RU.md` §13, `UX_AUTOMATION.md` §3/§4.4/§8.2, `MANUAL_TEST_P2.md`
  §3d, `EPIC9_GAPS.md` §5.4z12, `STUDIO_SPEC.md` 1.45.0, `PLAN_STUDIO_LEVEL.md`,
  `HANDOFF_NEXT_SESSION.md` §0, `docs/README.md`, `CHANGELOG.md` `[0.1.6-alpha]`.

### 7.46 2026-12-27 MP3-экспорт в студии — LAME 3.100 (LGPL, shared lib), ID3v2.3, проверенный 320 kbps компаньон микса — **delivered (merge `fe4632f`); review delta `approve`; нужна сборка 0.1.7**

- **Что и зачем:** решение владельца **D35** (2026-12-27) — к каждому экспорту микса
  (сессия/регион) рядом с 24-битным WAV пишется **MP3 320 kbps CBR + ID3v2.3**; WAV остаётся
  эталоном; дистрибуция/контрольные суммы — вне студии (NG11 переписан: FR-MM-13/FR-MST-7
  пересмотрены, новые **FR-MST-8**, **NFR-L-6**, **D35**, **ADR 0007** Accepted).
- **Ветка/коммиты:** `feat/mp3-export` от `a9415cd`: `25f56aa` `build: vendor LAME 3.100 encoder,
  LGPL texts, packaging and rebuild guide` + `f13d01a` `feat(mp3): ID3v2.3 tags, LAME wrapper,
  verified 320 kbps MP3 export and settings` + `ac9902d` `feat(export): MP3 companion for
  region/mix renders, CLI flags and GUI wiring` + `ef4bff4` `fix(mp3): ID3v2.3 plain frame sizes,
  single-region GUI export, review follow-ups` → **merge `fe4632f`** (`merge: MP3 export in the
  studio — LAME 3.100 (LGPL, shared lib), ID3v2.3, verified 320 kbps companion for mix renders`;
  **90 files, +33122/−118**). Новые файлы: `src/studio/Id3Tags.{h,cpp}`,
  `src/studio/LameEncoder.{h,cpp}`, `src/studio/Mp3Export.{h,cpp}`,
  `src/studio/ExportSettings.{h,cpp}`, `src/ui/ExportSettingsDialog.{h,cpp}`,
  `scripts/check-lame-bundle.sh`, `third_party/lame/` (вендорено), `LICENSES/LAME-*.txt`,
  `LICENSES/LGPL-2.1.txt`, `docs/REBUILD_WITH_LAME.md`.
- **Лицензии (lawyer: GO with conditions — все закрыты):** LAME 3.100 encoder-only
  (`libmp3lame/`, `include/lame.h`, portable `config.h`; `mpglib/`/`frontend/`/`i386/`/
  `vector/*.c` исключены, `HAVE_MPGLIB` не определён → `nm` без `mpg123_*`); отдельная shared
  библиотека `raw_radio_lame` (SONAME 0): macOS `@rpath/libmp3lame.0.dylib` в
  `.app/Contents/Frameworks` (`LC_RPATH @executable_path/../Frameworks`), `.deb` — приватный
  `/usr/lib/raw-radio-studio/libmp3lame.so.0` (`shlibs.local`, `dpkg-shlibdeps`), AppImage —
  `usr/lib/`; dynamic link только; guard `scripts/check-lame-bundle.sh` в make-dmg/deb/appimage;
  `LICENSES/LAME-LGPL-2.0.txt` + `LGPL-2.1.txt` (`gain_analysis`) + `LAME-LICENSE-NOTE.txt` +
  `LICENSES/README.md`; `NOTICE` (блок LAME 3.100, relink, ссылка lame.sourceforge.io);
  `DEPENDENCIES.md` (вендор 3.100, sha256, состав); About EN/RU — `LAME 3.100 (LGPL-2.0-or-later,
  https://lame.sourceforge.io/)`.
- **ID3v2.3 (`Id3Tags`):** allowlist/порядок `TIT2, TPE1, TPE2, TALB, TRCK, TYER, TCON, COMM`;
  Latin-1 (enc 0) для ASCII / UTF-16LE+BOM (enc 1) для не-ASCII; **заголовок тега synchsafe,
  размеры кадров — plain uint32 BE (v2.3!)**; без padding/`TSSE`/времени; валидация (пустые
  пропуск, control chars, ≤255, год 4 цифры, track ≤ total); детерминизм; golden-тесты
  (payload ≥128 B: 64-симв. кириллица → `00 00 00 83`, COMM 130 → `00 00 00 87`), round-trip.
- **`LameEncoder`/`Mp3Export`:** 320 kbps CBR (`vbr_off`), joint stereo (моно → моно), quality 2,
  `bWriteVbrTag=0` (нет Xing/Info), авто-ID3 off; частота как у WAV при 32/44.1/48 кГц, >48 →
  ресемпл 48, <32 — отказ; кодирование из **mastered temp-WAV** (после `masterPlugins[]`/
  `masterGainDb`, мастер-шины и R6 `normaliseByLUFS`/`limitTruePeak`; мониторный лимитер в
  рендер не входит); верификация: decode `juce::MP3AudioFormat`, потоковый скан всех MPEG-1 L3
  фреймов (CBR 320/частота/каналы), длительность в окне `[WAV, WAV+2 кадра]` + сверка с
  LAME-формулой (576 + endPadding ∈ [576,1727] ⇒ excess ∈ [1152,2303]), round-trip тега, замер
  `measured` движковым meter-путём; ошибка кодека/декода/верификации → пакет не ставится.
- **`ExportSettings` + `Session`:** корневое свойство `rrsExportSettings` `{mp3Enabled, tags{title,
  artist, albumArtist, album, genre, year, comment}}` в `.tracktionedit`; **отсутствие свойства →
  `mp3Enabled=true`** (MP3 по умолчанию включён — решение владельца); одна undo `Export settings`
  + save; не в recipe/сценах/`notes.json`; валидация тегов только при `mp3Enabled`.
- **Отчёт/имена/атомарность:** опциональный блок `mp3 {file, bitrateKbps:320, cbr:true,
  sampleRate, channels, tagVersion:"ID3v2.3", sizeBytes, durationSeconds, measured{valid,
  integratedLufs, truePeakDb, samplePeakDb, error}, truePeakOverCeilingDb, warning?}`; warning
  при TP > ceiling — только при активном потолке (`normaliseByLUFS && limitTruePeak`,
  `evaluateMp3TruePeak`); без MP3 отчёт байт-совместим; атомарная установка WAV+report+MP3 с
  rollback; cancel чистит temp; `<name>.wav` + `<name>.mp3`; регионы `<NN>_<label>.wav/.mp3`
  (общий пул коллизий; одиночный GUI-регион №2+ → `TRCK N/N`).
- **CLI:** `--mp3` (force on), `--no-mp3` (force off), `--mp3-tags <json>` (только
  `--export-session`/`--export-regions`; **`title` с `--export-regions` → exit 2**; с `--verify`
  запрещены; плохой JSON/год → exit 2 до рендера; конфликт `--mp3/--no-mp3` → exit 2);
  приоритет CLI > сессия > default(true); stems/multitrack/`--selftest-midi` и A/B-замер — WAV
  only.
- **GUI:** диалог **`Export settings…`** (меню `Markup`; 440×384: тумблер `Also write MP3 (320
  kbps) with mix exports` default ON + 7 полей тегов; Reset/Cancel/OK; валидация; серый при
  busy/нет Edit; одна undo-транзакция); `Export mix`/`Export WAV`/`Export region` пишут
  WAV+MP3+report; статус `Encoding MP3...`; битые теги → предупреждение `MP3 skipped: invalid
  export tags: …` (не тихое отключение).
- **Ревью/гейты:** раунд 1 `changes requested` (B1 synchsafe frame size вместо plain v2.3; B2
  GUI одиночный регион №2+ падал `trackTotal`; M1 `--mp3-tags title` с `--export-regions`
  игнорировался; миноры) → `ef4bff4` → дельта **`approve`** (остаточные миноры: USAGE/CHANGELOG
  — docs-коммит; AppImage пересобрать до релиза). Гейты: Mac fast-set **3/3** (build 1120 s),
  dmg smoke OK; `check_ui_ascii.py src --i18n` OK; `add_test=12`; Linux 105 Release полный
  `ctest` **12/12** (529.46 s), unit **322 / 280 794**, integration **500**; ASan полный
  `ctest` **12/12** (637.80 s, 0 ASan/LSan), targeted 6/6+6/6; deb+guard OK; AppImage — прошлый
  smoke до подключения guard (пересборка до релиза — `devops`); mutagen 1.46.0 на 105
  подтвердил ID3-теги (длины 64/130, `TRCK 1/1`).
- **Известные ограничения:** длительность MP3 = WAV + 1..2 MPEG-кадра (LAME delay 576 +
  POSTDELAY); TP-warning не ошибка; stems/multitrack — WAV only; closed-free/распространение не
  входит в релиз; AppImage 0.1.7 пересобран на 105 с guard (`make-appimage.sh`), deb — тоже.
- **Состояние/очередь:** **0.1.7 (`bdafaf5`, тег `v0.1.7-alpha`) собрана, dmg/AppImage выпущены и
  0.1.7 установлена (devops 2026-12-27; §1 «Артефакт установки», `MANUAL_TEST_MP3.md`)** —
  приёмка `MANUAL_TEST_MP3.md` `[M0]`–`[M6]` pending у владельца. Далее — Epic 10 devices
  (решение владельца отменило FR-RTM-15 — вне этого релиза).
- **Доки:** `STUDIO_SPEC.md` 1.46.0 (NG11, FR-MM-13, FR-MST-7/8, NFR-L-6, D28/D35, §7.7),
  `adr/0007-mp3-encoding-lame.md` + `adr/README.md`, `USAGE.md`/`USAGE_RU.md` §21 (+ §7/§13),
  `MANUAL_TEST_MP3.md`, `PLUGIN_SET.md` §6, `EPIC9_GAPS.md` §5.4z13 + R6-7, `PLAN_MIX_MASTERING.md`
  (C8/R6-7/§9), `PLAN_STUDIO_LEVEL.md` §10, `HANDOFF_NEXT_SESSION.md` §0, `docs/README.md`,
  `CHANGELOG.md` `[0.1.7-alpha]`.

### 7.47 2026-12-28 Automation lane — два уса Безье (in/out) у выбранной точки — **delivered (merge `3b8f2a5`); review `approve with comments`; installed 0.1.8 — awaiting owner acceptance**

- **Баг владельца (0.1.7):** «у обеих точек должно быть по 2 уса (Bézier-ручки касательных),
  сейчас при выделении точки слева показывает один ус, при выделении правой точки кривую
  изменить невозможно — базовый функционал Bézier-кривых».
- **Root cause:** TE `AutomationCurve` хранит **один** скаляр `curve` (−1…+1) на точку — форму
  сегмента к следующей точке; UI рисовал и хитался только исходящий ус выбранной точки
  (`index+1 < size`), у правой точки входящего сегмента ручки не было.
- **Ветка/коммиты:** `fix/automation-bezier-handles` от `main` `97e0e59`: `53bac24`
  (`fix(ui): two Bezier handles (in/out) per selected automation point`) → **merge `3b8f2a5`**
  (`merge: automation lane Bezier handles — incoming + outgoing per point (TE single-scalar
  segment shape)`; **6 файлов, +691/−58**: `src/ui/AutomationLaneLayout.h`,
  `AutomationLaneModel.h`, `MainComponent.{h,cpp}`, `tests/test_studio.cpp`,
  `tests/test_integration.cpp`).
- **Фикс:**
  - `AutomationLaneLayout.h`: `ShapeHandleSide {incoming, outgoing}`, `shapeHandleReferences`,
    `shapeHandleCurvePointIndex`, `incomingShapeHandleAxis`/`outgoingShapeHandleAxis`/
    `shapeHandleForSelectionAxis`; `shapeHandleHitInfoAxis` (ближайший in/out ус); `CurveBandHit`
    + `shapeSelectedPoint`/`shapeSide`; `hitTestCurveBand`/`decideCurveBandMouseDown` различают
    in/out (приоритет точка → ус → полоса, общий hit-test для hover/mouse-down/double-click/
    cursor/tooltip); позиция усов — движковый `getBezierHandle` соответствующего сегмента.
  - `AutomationLaneModel.h`: `curveForShapeHandleDrag` — in-ус правит `curve` **предыдущей**
    точки (сегмент слева), out — собственной (сегмент справа); sign/scale/клэмп как раньше
    (50 px = 1.0, −1…+1).
  - `MainComponent.{h,cpp}`: paint рисует **до 2 ромбов** у выбранной точки; drag берёт
    owner/side из hit-теста (in → owner = prev.curve, preview синхронен с кривой); **одна undo
    `Curve shape`**; double-click по in-усу → Linear (owner = prev-точка); `Esc`/клик-вне/смена
    выделения/lane switch чистят drag-state; курсор/тултип через общий hit-тест; pair/plugin/
    master лейны идут общим путём.
- **Семантика:** interior-точка — 2 уса (in+out); first — только out; last — только in; 1 точка
  — усов нет. Усы одного сегмента (out левой / in правой) отражают **один и тот же** скаляр и
  синхронны — независимых in/out-тангентов TE не хранит (ограничение движка, задокументировано
  в `UX_AUTOMATION.md` §8.3 и `USAGE*`).
- **Тесты:** unit «in/out shape handles…» (1/2/3 точки, края, hit-приоритеты и оба уса,
  drag-маппинг, симметрия/клэмп, синхронность отображения, Linear; старые ожидания обновлены —
  last-точка теперь имеет in-ус); integration (`test_integration.cpp`): headless 3 точки —
  выделение правой/средней, drag in-хэндла меняет `curve` предыдущей точки, `valueAt` меняется,
  double-click Linear, undo/redo, удаление до 1 точки → усов нет.
- **Ревью `code-reviewer`: `approve with comments`** (блокеров/мажоров нет; миноры-ниты — не
  блокеры: мёртвый `shapeHandleSideName`; в integration-проверке «1 точка → усов нет» координата
  от старых точек (вакуумно, перекрыто unit); проводка `MainComponent` (selectedPoint =
  dragPoint+1 для in, preview) тестами не покрыта; hover-подсветка не сверяет selectedPoint
  (косметика); tie-break in/out при совпадении позиций всегда incoming (не задокументировано)).
- **Гейты на `53bac24`:** Mac fast-set **3/3** (unit **323 / 280 851**); Linux 105 Release
  **12/12** (501.98 s); ASan **12/12** (635.41 s), targeted `automation:*` 45/2480, новый
  integration ASan 56/56; `add_test=12`; `check_ui_ascii.py src --i18n` OK (новых строк нет —
  используется `Auto_ShapeHandleTip`).
- **Решения/статусы владельца (2026-12-27/28):** **0.1.6 принята** (auto-lane baseline/снап/усы/
  readout + pair fader/pan/wheel — «кривые ок») и **0.1.7 принята** (MP3-экспорт — «проверил, всё
  ок») на установленных сборках → статус accepted; 0.1.8 установлена — awaiting acceptance.
  **Epic 10 / внешние устройства (XR18 devices) — отложено** (FR-RTM-15 остаётся отменённым;
  при старте Epic 10 обновить спеку: D36/ADR 0008, `xr18_wet_pass.py` TODO, курируемый
  плагин-сет + closed freeware — отложены вместе с Epic 10). **XR18 схема:** two-pass — **4 FX
  при записи + 4 FX при работе над треком/экспорте**; multi-pass reamping (N раундов) —
  опционально позже; зафиксировано в `docs/AUDIO_PLAYBOOK.md` + `docs/presets/xr18-master-chain.json`.
  **loop-record — отложено** (владелец пишет дубли клипами/тейками: в обычной сессии `Record` с
  курсора = новый клип-тейк `<сессия>_<трек>_Take_<n>.wav`, прежние целы, список в подсказке
  имени трека/notes.json; `dupe`-трек с того же входа; loop-record — позже). **Knowledge hub
  (EN, для экономии контекста):** `docs/AUDIO_PLAYBOOK.md` (103), `docs/DEV_PLAYBOOK.md` (63),
  `docs/SOURCES.md` (70), `docs/presets/` (`concert-mix-v8.json`, `rap-vocal-v2.json`,
  `xr18-vocal-chain.json`, `xr18-master-chain.json`, README), `scripts/ops-audio/` (22 скрипта +
  README), skills `audio-playbook`/`studio-dev` (`docs/skills/` + `.opencode/skills/`, gitignored);
  `2e98495` — EN-перевод/сжатие (−35% строк); **решение: остаёмся на md-файлах, без БД**; правило
  CAPTURE в playbook (3–10 строк в конце аудио-сессии).
- **Очистка (2026-12-27):** удалены `~/concerts/concert-19-12-2026` (11 ГБ, аварийная исходная),
  `concert-19-12-2026-full/delivery/` (старый v2-рендер), `studio.before-fix/mix`,
  `.bak-20261226T192153Z`, probe-рендеры (v6/v7-probe, retagtest), temp `recording-reopen-repro`/
  `concert-recover-015`, rollback 0.1.4. Позже созданы новые delivery:
  `~/concerts/concert-19-12-2026-full/delivery/mp3/` (БИ, 15 MP3 v8),
  `~/concerts/rap-061226-delivery/` (25 MP3 V2+fade, пересобраны).
- **Открытые follow-up'ы (не блокеры):** automation-ниты (двойной `getPairAutomation`, ключ кэша
  readout, двойной hit-test, fallback на клампнутом pan, `shapeHandleSideName`, tie-break in/out,
  покрытие MainComponent-проводки); FR-MX-4 pair write-on-move/mode/стрип; 5c N1–N6 + playback
  continues/hotkey/MIDI punch/pre-roll; 5a/5b ниты, `pendingTakeFiles`, `stopRecording` teardown,
  `-Wshadow`; reopen-fix 5 миноров; MP3 мелочи (двойной `REPO_ROOT` в make-deb, `showStatus`-
  перетирание, условный TP-warning integration тест); `check-lame-bundle.sh` не в CI workflow;
  macOS sign/notarization; Epic 6 (позже), Epic 7 (железо), NG12 Assistant (решение); temp
  cleanup (`rrs-01x-clean`, smoke, `final*-wav`, `v8-final-*`).
- **Доки:** `STUDIO_SPEC.md` 1.47.0, `UX_AUTOMATION.md` §8.3, `MANUAL_TEST_P2.md` §3d `[2-1d]`,
  `USAGE.md`/`USAGE_RU.md` §13, `EPIC9_GAPS.md` §5.4z14, `HANDOFF_NEXT_SESSION.md` §0,
  `docs/README.md`, `CHANGELOG.md` `[0.1.8-alpha]`.

### 7.48 2026-12-29 0.1.9 polish — punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard — **delivered (merge `d12f43c`); review `approve with comments` → delta `approve`; 0.1.9 собрана и установлена (devops 2026-12-30) — awaiting owner acceptance**

- **Пакет:** «полировка» после 0.1.8 — закрытие ревью-хвостов, без новых фич.
  Ветка `fix/post-0.1.8-polish` от `main` `5dad2f9`: `1c43257` (`fix(studio): punch
  close/prep safety (N1-N6), per-track coverage, reopen model minors, pair fallback`) +
  `f83da62` (`fix(ui): automation lane review nits, timeline alt-hover and export warning
  ordering`) + `4d89396` (`chore(ci,packaging): run LAME bundle guard in CI, drop duplicate
  REPO_ROOT in make-deb`) + `6826b2f` (`fix(studio): review follow-ups — close flag, zero
  non-punch junk, B1 guards, C4 bypass, CI LAME guards`) → **merge `d12f43c`**
  (`merge: 0.1.9 polish — punch close/coverage safety (N1–N6), reopen minors, automation nits,
  CI LAME guard`; **14 файлов, +1634/−164**: `src/studio/Session.{h,cpp}`,
  `src/studio/WavExport.{h,cpp}`, `src/ui/AutomationLaneLayout.h`,
  `src/ui/MainComponent.{h,cpp}`, `src/ui/Timeline.{h,cpp}`,
  `packaging/linux/make-deb.sh`, `scripts/check-lame-bundle.sh`, `.github/workflows/ci.yml`,
  `tests/test_integration.cpp`, `tests/test_studio.cpp`).
- **A. Punch safety (5c N1–N6 + teardown):** N1/N2 — `Session::close()` при остановке на
  идущем punch вызывает `pollModelRecording()` (как тик) + `finishPunchPrep()` (порядок:
  teardown/capture до `edit.reset()`), сохраняя take-запись и take-клип; безусловный
  `modelTakeActive=false`; больше нет замьюченного окна на диске без замены и take-клипа без
  записи; Discard в `confirmUnsavedChanges` во время записи сохраняет take (data priority —
  задокументировано комментарием `MainComponent.cpp`). N3 — `PunchTakeSpan::trackItemID`,
  покрытие per-track (глобальный `fullCoverage` удалён), duplicate-путь пишет span; полный
  take → мьюты остаются, частичный → хвост/префикс только своего трека. N4 — junk-порог
  punch `max(1e-6, minClipSeconds)`. N5 — junk-drop только на punch-пути; zero-length
  non-punch (`≤1e-6`) отбрасывается как раньше, tiny ненулевой non-punch сохраняется. N6 —
  `insertPunchClipCopy` + сброс pending-транзакции при неудачной вставке/`!changed`.
  `stopRecording` teardown на играющем транспорте — покрыт follow-up тестом (`close` после
  `stopRecording(false)` на playing). Не делали: playback continues на punch-out, MIDI punch,
  хоткей/кнопка.
- **B. Reopen-fix (5 миноров):** B1 — matched manifest-row сохраняет per-track поля
  (`volumeDb/pan/armed/takes/nextTake/engineItemID/name`, кроме `index/inputHardware`), при
  hardware-only матче имя манифеста не меняется (пользовательский rename сбрасывается на роль
  манифеста), `armed` не переносится, `engineItemID` — только живой engine-трек с тем же
  hardware и не занятый другим row; `name` сохраняется только при name-матче. B2 —
  `enabled/armed/role` только для не-манифестных input (manifest `enabled=true`, trim
  сохраняется). B3 — fail-closed-скоуп задокументирован. B4 — seed-имя stale только при
  совпадении с row stale-модели (убрано безусловное `replacedModelTracks.size() <= 2`;
  hardware-фолбэк для `Track N` сохранён — Tracktion сбрасывает имя); тесты добавлены/обновлены.
- **C. Automation-ниты:** C1 один `getPairAutomation` в begin жеста; C2 сброс кэша
  hover-readout при смене параметра/fx-target/трека; C3 один hit-test на клик
  (`decideCurveBandMouseDown(const CurveBandHit&)`); C4 fallback-ветка pair gesture —
  сравнение с текущей кривой каждого члена (expanded pan), запись при отличии, сброс
  `bypass=false` у совпавшего члена; C5 удалён мёртвый `shapeHandleSideName`; C6 комментарий +
  unit tie-break in/out (incoming); C7 hover-подсветка сверяет `selectedPoint`; C8 чистые
  хелперы `shapeHandleDragSelectedPoint`/`shapeDragPreviewPoint` + unit; C9 ок.
- **D. 5a/5b:** m1 тест no-op loop (no dirty/no undo); m2 `!(abs(...) <= eps)` (NaN =
  изменение); `Alt`-hover handle (move-курсор) в loop band; комментарии (disabled-курсор
  маркеров, маркер на границе поверх handle).
- **E. MP3/CI:** `make-deb.sh` один `REPO_ROOT`; MP3 warning показывается только после
  успешного старта рендера (race задокументирован); тестовый override ceiling
  (`setMp3TruePeakCeilingOverrideForTests` под `RRS_STUDIO_TEST_HOOKS`) → детерминированные
  forced-warning/no-warning/real ветки; `.github/workflows/ci.yml` — шаг
  `scripts/check-lame-bundle.sh` в build (mac/linux) и asan; `check-lame-bundle.sh` — `grep -c`
  вместо `grep -q` (нет SIGPIPE-false-negative при `pipefail`), `find` без результата →
  `exit 1`.
- **Ревью:** раунд 1 **`approve with comments`** (блокеров/мажоров нет; миноры: Discard-close
  сохраняет файл; guard `modelTakeActive`; zero-length non-punch; B1 `engineItemID`/имя при
  hardware-only; C4 bypass; CI `pipefail`; MP3 no-warning ветка) → `6826b2f` → дельта
  **`approve`** (остаточные ниты: `bd.engineItemID` проверка слабее в тесте; rename
  манифест-ряда при hardware-only-матче сбрасывается на роль манифеста — отражено в
  changelog/spec; `check-lame-bundle.sh`: «утилита отсутствует» неотличимо от «совпадений
  нет» — pre-existing; B4 name-ветка hardware; C7-косметика).
- **Гейты на `6826b2f`:** Mac fast-set **3/3** (unit **324**); `check_ui_ascii.py src --i18n`
  OK; `add_test=12`; Linux 105 Release **12/12** (534.29 s; unit 324, integration **513**);
  ASan **12/12** (649.07 s; 0 ASan/LSan); targeted Release: `punch*` 37/1052,
  `recording session reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312.
- **Follow-up (не блокеры):** B4 name-ветка hardware; C7/disabled-курсоры; `check-lame-bundle.sh`
  проверка наличия утилит; CI-шаг LAME-гварда не проверялся в реальном Actions (локально/YAML
  проверено); Discard-close сохранение take (осознанное поведение, задокументировано); ранее:
  FR-MX-4 pair write-on-move/mode/pair-strip, курсоры UX §3.3, playback continues/punch-хоткей/
  MIDI punch/pre-roll, Epic 6 (позже), Epic 7 (железо), NG12 Assistant (решение), Epic 10/loop-record
  отложены, macOS sign/notarization, `raw-radio-studio-stereo` push (владелец).
- **Решения владельца (2026-12-29):** 0.1.6/0.1.7/0.1.8 приняты (авто-лейн, MP3, 2 уса Bézier —
  «ок»); Epic 10 (устройства) отложено; loop-record отложено (дубли клипами/тейками); XR18
  two-pass (4 FX запись + 4 FX мастер); knowledge hub EN (`AUDIO_PLAYBOOK` 104 строки,
  `DEV_PLAYBOOK`, `SOURCES`, presets, `scripts/ops-audio/`, skills) — остаёмся на md-файлах;
  temp-очистка выполнена (свободно ~170 GiB; rollback оставлены 0.1.6/0.1.7).
- **Доки:** `STUDIO_SPEC.md` 1.47.1 (статус-пометки только), `EPIC8_GAPS.md` phase 5,
  `EPIC9_GAPS.md` §5.4z15, `MANUAL_TEST_EPIC8.md`/`MANUAL_TEST_P2.md`, `AUDIO_PLAYBOOK.md`,
  `DEV_PLAYBOOK.md`, `HANDOFF_NEXT_SESSION.md` §0, `docs/README.md`, `CHANGELOG.md`
  `[0.1.9-alpha]`.

## 8. Сборка, гейты, установка

> **Решение владельца 2026-12-22 (процесс, ускорение без ущерба качеству).** Release-сборки и
> полный Release-смоук на каждом пакете сейчас **не обязательны**. **Гейт** = **ASan-сборка**
> (инкрементальная, `touch` только изменённых файлов) + полный `ctest` **12/12** на Linux-105.
> Mac fast-set (`scripts/local-macos-build.sh --test`) — опционально, не блокирует (финальная
> Mac-сборка — при dmg). Гейт 2 может идти **параллельно** дельта-ревью финального коммита;
> независимые пакеты (P4/P5/P0.5b) можно вести параллельно в отдельных worktree. Запись в
> [`DEVELOPMENT.md`](DEVELOPMENT.md) §1 — owner decision 2026-12-22. Release-числа в прежних
> записях (1a–2d, включая `e9184eb`: Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`) —
> **исторические** (на момент тех пакетов Release входил в гейт). **2026-12-24 (R7 mentor v1):** гейт 2 ASan на `130db15` 12/12 `539.44 s` (сборка 1 637 s),
> targeted `mentor context*,concert session:*` 12/12 (310); ревью дельта `approve with comments`.
> **2026-12-24 (P5-1/P5-2/R/dmg
> docs, Epic 8 sync):** код студии не менялся — ASan/ревью студии для P5-1 on-site и P5-2 не
> требовались; сборка dmg 2026-12-24: Mac fast-set 3/3; P5-2 — свой репозиторий (16/119 329 на
> macOS, Linux/CI pending). Epic 8 остаток — по §7.36 (гейт 2 ASan + `ctest` 12/12, per-phase
> dmg не делать).

```bash
# смоук на Mac (не гейт): быстрый device-free набор, секунды
scripts/local-macos-build.sh --test

# гейт 2 — Linux-бокс (адрес/логин в приватной заметке; каталоги ~/projects/raw-radio/{src,build,build-asan,verify,artifacts})
rsync -a --no-times --delete --exclude '.git/' --exclude 'build*/' --exclude 'dist/' \
  --exclude 'Testing/' ./ <build-user>@<build-host>:~/projects/raw-radio/src/
ssh <build-user>@<build-host> 'cd ~/projects/raw-radio/src \
  && cmake -S . -B ../build -DCMAKE_BUILD_TYPE=Release && cmake --build ../build --parallel 12 \
  && ctest --test-dir ../build -C Release --output-on-failure'
ssh <build-user>@<build-host> 'cd ~/projects/raw-radio/src \
  && cmake -S . -B ../build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo -DRAW_RADIO_STUDIO_ENABLE_ASAN=ON \
  && cmake --build ../build-asan --parallel 12 && ctest --test-dir ../build-asan --output-on-failure'

# артефакт для приёмки (usage: <app-bundle> <version> <output-dir>)
bash packaging/macos/make-dmg.sh build-macos/raw_radio_studio_artefacts/Release/raw-radio-studio.app 0.1.3 dist
                                                # → dist/raw-radio-studio-0.1.3-macos-arm64.dmg
shasum -a 256 dist/raw-radio-studio-0.1.3-macos-arm64.dmg
hdiutil attach -nobrowse dist/raw-radio-studio-0.1.3-macos-arm64.dmg
cp -R /Volumes/raw-radio-studio/raw-radio-studio.app /Applications/
hdiutil detach /Volumes/raw-radio-studio && xattr -dr com.apple.quarantine /Applications/raw-radio-studio.app
```

Версия проекта — из `CMakeLists.txt` (сейчас 0.1.3); после правки версии синхронизировать имя dmg,
`Info.plist` и записи в этом файле. Сборки **неподписанные** (notarization отложена).

## 9. Тест-сессии

| Путь | Что внутри |
|------|------------|
| `~/concerts/concert-2026-12-12` | **боевая** (§3): 11 каналов, 3:30:49; 4 группы / **30 песен** (NIDAVELLIR 01–03, Aftershock 04–08, ВОЛЕРУМ 09–18, BLOOD DEALERS 19–30), **38 маркеров** (30 регионов + 8 точек); финальный релиз 30 WAV+report+MP3+checksums — §6.6, [файл] |
| `~/concerts/projects/lissa-day-041226` + `~/concerts/lissa-day-041226` | эталон cm (4 канала, 3 345.8 с = 55:45) и та же запись, открытая студией (`studio/`); в `report/master.json` — эталон мастеринга «Нико - трек 1» (−13.6 LUFS / −1.93 dBTP) [файл] |
| `~/concerts/rap-061226-nik-7` | 3 канала (`mic`, `room_l`, `room_r`), 11 107 584 кадра = 231.4 с — быстрый смоук save/open и разметки [файл] |
| `~/Downloads/test/test1.tracktionedit` | маленький Edit (13 274 B, 3 входа) — смоук модели/маршрутизации [файл] |

18-канальной 56-минутной фикстуры на диске нет: генерировать харнесом (~8.6 ГБ 24/48) прежде чем
принимать любые числа SLA.

## 10. Чем проверено (2026-12-13, docs-пакет стадии разметки)

- `git log --oneline -12` → `7d2bf2a` — последний **код**-коммит (стадия разметки, 6 коммитов поверх
  `d7adf78`); `git status --porcelain` — пусто до этой правки; `git log @{u}..HEAD` — **6 коммитов**
  не отправлено (push не делался) [git].
- `grep -c add_test CMakeLists.txt` → **12**; `CMakeLists.txt:23` → `VERSION 0.1.3` [файл].
- `scripts/local-macos-build.sh --test --jobs 4` → fast-набор **3/3** (unit +
  `concert_check_helpers` + `ui_ascii`), 4 с; это **смоук, не гейт 2** [прогон].
- Полные бинари этого дерева (Release, macOS): unit **165** кейсов / 26 415 ассертов, integration
  **208** / 4 081, 0 failed, 0 skipped; `-tc="marker list:*"` → 8 кейсов / 115 ассертов;
  `-tc="markup:*"` → 20 кейсов / 375 ассертов [прогон].
- `stat -f '%N %Sm %z' dist/raw-radio-studio-0.1.3-macos-arm64.dmg` → 14 323 687 B,
  **2026-12-12 13:54** (позже `cda2405` 13:51 и раньше коммитов разметки) — dmg стадию разметки не
  содержит; sha256 старых артефактов — `4a61d322…69bcb3` (dmg), `b5a0a711…add8f6392` (бинарь) [файл].
- `~/concerts/concert-2026-12-12/record.json` — `status`, `summary`, `format`, `channels`, `files`,
  `clips`, `edits`, `journal`, `repair`, `telemetry`; `report/record-check.json` — `ok: true`,
  `findings: []`; `studio/notes.json` — `linkGroups`, `markers`, `routing`, `inputTrackModel` [файл].
- `du -sh`, `stat -f '%z %b'`, питон-подсчёт по `journal.jsonl` (типы событий) — §3; те же подсчёты
  по `rap-061226-nik-7` и `projects/lissa-day-041226/raw/recording.json` — `frames` и наличие
  `sha256` [файл].
- `grep`/чтение кода стадии: `Session.h` (`addMarker`/`addRegion`/`setMarkerName`/`setMarkerTime`/
  `removeMarker`, `getMarkerRevision()` vs `getSessionSerial()`, `writeMarkerAuditCopy()`),
  `Session.cpp` (`markerAuditVar()` → `notes.markers`, `importMarkers` в merge, `lastMarkerAuditSignature`),
  `src/ui/MarkerListModel.h` (формат/парсинг/валидация/порядок строк/`isUsableRegionSpan`),
  `src/ui/MarkerListPanel.h` (P1–P6, `preferredWidth/Height` 560×420, Delete только при фокусе панели),
  `src/main.cpp` (`parseNonNegativeSeconds`, `--add-marker`/`--add-region`, exit 2 с `--verify`,
  verify сравнивает kind + границы ±1 кадр), `src/studio/StudioProject.h` (`markers`/`importMarkers`/
  `markersWrittenAt`), `tests/check_open_project_verify.py` (авторство → verify) [файл].
- `grep`/чтение прежнего контекста: `src/ui/MarkerLayout.h` (шапка «RENDERING ONLY»),
  `MainComponent::commitClipDrag()`/`mouseWheelMove()`, `TimelineViewState.h:145` (`wheelPanSeconds`),
  `TrackGainStagePlugin.cpp:124`, `ConcertRecording.cpp:2046`/`1359`, `CompactMeters.cpp:218`
  (LUFS — R6), `WavExport.h`/`StemsExport.h` (прогресс/cancel, 24-бит WAV), `MeterPanel.cpp:133`,
  `MixerPanel.cpp:225` (метры) [файл].
- `EPIC9_GAPS.md` §5.4h (переписано под «delivered»), §4.1 п.1, §1.5, §5.4 (R4-5);
  `STUDIO_SPEC.md` §3.9.2 (FR-CM-2…8) + §13 changelog 1.14.2 [файл].
- **Не выполнялось здесь:** гейт 2 (Linux Release/ASan), CI-прогон, сборка dmg из `7d2bf2a`,
  установка, приёмка на железе, экспорт сессии. Числа гейта 2 и вердикт ревью — из отчётов
  координатора/ревьюера, не из этого документа; локальные прогоны §10 — смоук.

## 10a. Чем проверено (2026-12-14, docs-пакет «драг + правило метра + нумерация входов»)

- `git log --oneline -5` → HEAD **`a1e4077`**, под ним `a90782e`, `3c981de`, `110747d`; `git log
  @{u}..HEAD` — **4** коммита не отправлено [git].
- `git show --stat 110747d 3c981de a90782e a1e4077` — что именно тронуто (Session/MixerStripMeter/
  InputTrackModel/StudioProject/InputsTracksPanel, `ui/MarkerLayout.h`, `ui/Timeline.cpp`, тесты) [git].
- Чтение кода под факты документа: `MixerStripMeter.cpp` (`metersLiveInput`: `layout != None`,
  `getNumInputChannels() > 0`, `getTrackInputProblem(i)` пуст, `isTrackArmed(i)`), `MixerPanel.cpp`
  (комментарий `3c981de`), `Session.cpp` (`beginMarkerDrag`/`updateMarkerDrag`/`endMarkerDrag`,
  `cancelMarkerDrag`, откат `armed` при отказе движка, `repairLegacyConcertInputs` на открытии,
  `adoptConcertInputModel(hardwareInputs, roles)`), `InputTrackModel.{h,cpp}`,
  `StudioProject.h` (`channels[].hardwareInput`), `MarkerLayout.h` (`hitTest`, `grabOffsetSeconds`,
  `draggedSeconds`), `Timeline.{h,cpp}` (`dragThresholdPx` 3, `MarkerPress`, `keyPressed`),
  `MarkerListPanel.cpp` (`refresh` по change message) [файл].
- `grep -c add_test CMakeLists.txt` → **12**; новые кейсы: `markers: the ruler hit-test …`,
  `markers: a drag keeps the grab offset …` (unit), `markup: one ruler drag is one undo step …`,
  `timeline: a marker drag moves it …`, `markup: a ruler drag repaints through the revision …`,
  `markup: a ruler drag refreshes studio/notes.json once …`, `mixer strips: playback follows the
  track output …`, `arm: a channel the device does not have …`, `concert inputs: the model keeps the
  manifest's hardware numbers …`, `concert recording: a 1..10,14 console opens 14 channels …`
  (integration) [файл].
- `stat -f '%z %Sm' dist/*.dmg` + `shasum -a 256` → **14 365 622 B**, mtime **2026-12-13 12:58**,
  `f377f72a…c5cca774aea` — прежние числа §10 относятся к более старому артефакту [файл].
- **Сборка и прогон (2026-12-14, macOS):** `scripts/local-macos-build.sh --jobs 4` → configure **8 с**,
  `ninja: no work to do` (дерево `build-macos/` уже соответствовало коду `a1e4077`/`7a4789e`; mtime
  входов старше выходов). Затем полные бинари без фильтра:
  - `./build-macos/raw_radio_studio_tests_artefacts/Release/raw_radio_studio_tests` →
    **167 кейсов / 26 462 ассерта**, 0 failed, 0 skipped;
  - `./build-macos/raw_radio_studio_integration_tests_artefacts/Release/raw_radio_studio_integration_tests`
    → **215 кейсов / 4 410 ассертов**, 0 failed, 0 skipped;
  - фильтры: `-tc="marker list:*"` → 8 / 115, `-tc="markers:*"` → 3 / 79 (unit),
    `-tc="markup:*"` → 23 / 612 (integration) [прогон].
  Это **локальный смоук на macOS**, не гейт 2: канонические числа — Linux `ctest` 12/12.
- **Ревью (гейт 3) и гейт 2 — из отчётов, не из этого документа:** вердикты `approve with comments`
  на `110747d`/`a90782e` и `approve` на `3c981de`/`a1e4077`, а также Release/ASan **12/12** на
  `a1e4077` (10 целевых TU, 270 с / 281 с) [отчёт + прогон на Linux-боксе]. Здесь эти гейты **не
  запускались**.
- **Не выполнялось здесь:** гейт 2 (Linux Release/ASan), CI-прогон, сборка dmg из `a1e4077`,
  установка, приёмка владельцем. Числа гейтов — из отчётов; локальные прогоны — смоук.

## 10b. Чем проверено (2026-12-14, docs-пакет «сведение концерта + план GUI/R6/агент»)

- `git log --oneline -6`, `git branch --merged main` → `main` = **`5f1b25f`**, `origin/main`
  совпадает; смержены `feat/mix-mastering`, `feat/builtin-effects`, `feat/automation` (не смержены
  `feat/arrange-zoom-wave`, `fix/input-delete-reconcile`, `fix/wave-zoom-window`); `git show --stat`
  по `0f59bf9`, `0663c9a`, `d42eeee`, `eadf6fb`, `bd8bb3b`, `bfb5648`, `d79427d`, `a982e20`, `75c4bae`
  [git].
- Чтение кода: `src/studio/MixRecipe.h` (строгая схема v1, диапазоны, `params` — объект,
  `automation[]`), `src/studio/BuiltinEffects.h` (8 id, `ir` выкинут), `src/studio/Session.h`
  (`set/clear/getTrackVolumeAutomation`), `src/ui/EditActionLock.h` (`lockedPanels` = 5,
  `editActionsLocked`), `src/ui/MainComponent.h` (`anyExportBusy`, `regionExportInProgress`),
  `src/studio/RegionExport{.h,.cpp}` + `RegionExportNaming.h`, `src/main.cpp` (`--export-regions`,
  `--apply-mix`, `--list-plugins`, отказы с `--verify`), `tracktion_Equaliser.cpp` (low shelf + 2 пика
  + high shelf, параметры `Low-pass …`/`High-pass …`), `tracktion_Compressor.cpp` (`threshold` —
  линейный гейн 0.01…1, `ratio` — обратная величина 0…0.95), `tracktion_AudioUtilities.cpp`
  (`volumeFaderPositionToDB(1.0) = +6 дБ`) [файл].
- Диск `~/concerts/concert-2026-12-12/`: `studio/notes.json` (8 регионов `kind=region`,
  `importMarkers: []`, `markersWrittenAt 2026-12-14T20:20:05Z`), `studio/songs/` (8 папок, 64 WAV,
  `du -sh` = 2.6G, `index.csv`), `studio/Renders/listen/` (8 WAV; `afinfo` — 2 ch, 48 000 Hz, 24-bit),
  `studio/session.tracktionedit` (`rrsMasterGainDb = -9.4`; pan `tom1` −0.30 / `tom2` +0.30 / `hat`
  +0.20 / `git` −0.40; `aux_l`, `aux_r`, `efir_mic` — `mute="1"`; шина `Reverb` с `Dragonfly Hall
  Reverb` VST3 и return −6 дБ; посылы `mic` −6, `dro` −14, `git` −14, `tom1`/`tom2` −20; одна точка
  автоматизации на `mic`), `studio.bak-20261214-154338/` (56 K) [файл].
- Замеры (локально, macOS, `ffmpeg`): финальные 8 рендеров — `-filter_complex ebur128=peak=true` →
  I −20.3 / −18.9 / −20.2 / −21.5 / −22.1 / −22.2 / −22.9 / −22.6 LUFS, TP **−1.0 dBFS** у всех;
  исходные `audiofiles/*.wav` (полный файл) — TP `hat` +1.1, `tom1` +0.8, `bass` +0.7, `dro` +0.5,
  `bd` +0.4, `tom2` +0.4, `mic` −1.1, `git` −5.3 dBFS; `09_aux_l`/`10_aux_r`/`11_efir_mic` —
  `volumedetect`/`astats`: RMS −26.3 / −22.0 / −38.6 дБ, sample peak 0.0 dBFS, т.е. **не тишина** [замер].
- Рецепты и замеры сведения — `$TMPDIR/mix-analysis/` (147 файлов): `v4-01..03`, `v6-04..08`,
  `tmp*-cal-*` / `tmp*-fin-*` (мастер-гейн), `v2-*`, `v3-*`, `v5-07.json`, `mix-g1.json`,
  `mix-aft.json`, `gen_recipes.py`, `measure.py`, `measure_dir.py`, `levels.csv`, `final-report.csv`;
  `tmp6-v6fin-08_aft_p6--9.4.json` — мастер −9.4 (совпадает с `rrsMasterGainDb`), `v6-07_aft_p5.json`
  несёт кривую вокала (8 точек 2282.046…2684.056), в `v6-04..06`/`v6-08` — одна точка `+0.5 дБ` [файл].
- **Не проверялось здесь:** версия Dragonfly (в бандле нет `Info.plist`; v3.2.10 — из отчёта),
  вердикты ревью и гейт 2 для пакета C8–C12 (в доках не записаны),
  счётчики кейсов после C8–C12 (`grep -c add_test` = 12, бинари не пересобирались).

## 11. Стартовый промпт для следующей сессии (сведение/мастеринг)

```text
Repo: raw-radio-studio, main HEAD d12f43c (merge: 0.1.9 polish — punch close/coverage safety
(N1–N6), reopen minors, automation nits, CI LAME guard; branch fix/post-0.1.8-polish from main
5dad2f9: 1c43257 + f83da62 + 4d89396 + 6826b2f; 14 files, +1634/-164: src/studio/Session.{h,cpp},
WavExport.{h,cpp}, src/ui/AutomationLaneLayout.h, MainComponent.{h,cpp}, Timeline.{h,cpp},
packaging/linux/make-deb.sh, scripts/check-lame-bundle.sh, .github/workflows/ci.yml,
tests/test_integration.cpp, tests/test_studio.cpp) + docs commit + release-bump 0.1.9 (local,
not pushed). Polish package, no new features. Closed: Epic 8 5c N1–N6 (Session::close() during a
rolling punch calls pollModelRecording() + finishPunchPrep() before edit.reset(), keeps the take
record + take clip, modelTakeActive=false; Discard during recording keeps the take;
PunchTakeSpan::trackItemID per-track coverage — full take keeps mutes, partial restores only its
track's tail/prefix; punch junk threshold max(1e-6, minClipSeconds); zero-length non-punch
dropped, tiny non-zero kept; insertPunchClipCopy/pending tx reset; stopRecording teardown test);
reopen B1–B4 (matched manifest row keeps per-track fields except index/inputHardware;
hardware-only match resets the name to the manifest role, armed not carried, engineItemID only
binds a live engine track with that hardware unclaimed; enabled/armed/role only for non-manifest
inputs; seed name stale only on a stale-model row; Track N hardware fallback kept); automation
C1–C8 nits (single getPairAutomation, readout cache reset, one hit-test per click, pair
fallback/bypass, dead shapeHandleSideName removed, in/out tie-break documented+unit, hover
selectedPoint, pure drag helpers); loop m1 (no-op no dirty/no undo), m2 (NaN is a change),
Alt-hover move cursor; MP3/CI (make-deb single REPO_ROOT, TP warning only after successful
render start, setMp3TruePeakCeilingOverrideForTests under RRS_STUDIO_TEST_HOOKS,
check-lame-bundle.sh in CI build mac/linux + asan, grep -c, find empty -> exit 1; CI step not
yet seen in a real Actions run). Review code-reviewer: APPROVE WITH COMMENTS -> 6826b2f ->
delta APPROVE (residual nits: bd.engineItemID test weaker; manifest-row rename resets to
manifest role on hardware-only match; check-lame-bundle.sh tool-missing indistinguishable;
B4 name branch hardware; C7 cosmetics). Gates on 6826b2f: Mac fast-set 3/3 (unit 324); Linux
105 Release 12/12 534.29 s (unit 324, integration 513); ASan 12/12 649.07 s (0 ASan/LSan);
targeted punch* 37/1052, recording session reopen* 7/493, automation:* 46/2509, *MP3* 6/312;
add_test=12; check_ui_ascii.py src --i18n OK. Spec 1.47.1 (status notes only; FR-REC-7, FR-MX-4,
FR-AUT-6, FR-MST-8, NFR-L-6). Owner decisions (2026-12-29): 0.1.6/0.1.7/0.1.8 ACCEPTED on
installed builds; Epic 10 (devices) postponed; loop-record deferred (duplicates as clips/takes);
XR18 two-pass (4 FX on record + 4 FX on master); knowledge hub stays on EN markdown files
(AUDIO_PLAYBOOK 104, DEV_PLAYBOOK, SOURCES, presets, scripts/ops-audio, skills); temp cleanup
done (~170 GiB free; rollbacks 0.1.6/0.1.7 kept). NEEDED NOW: (1) build 0.1.9
(scripts/local-macos-build.sh --jobs 4 --test; full dmg via packaging/macos/make-dmg.sh;
AppImage/deb on 105) -> install/dmg swap + quarantine, verify installed sha256 + --version 0.1.9;
(2) hand 0.1.9 to the owner: MANUAL_TEST_EPIC8.md [5] 0.1.9 block (close during punch keeps the
take; multi-track punch tail per track; Alt-hover move cursor; no-op loop no dirty/no undo) +
MANUAL_TEST_P2.md 3d [2-1d] (two handles, in/out tie-break incoming, hover readout after
param/fx/track switch). Queue after: FR-MX-4 pair write-on-move/mode/strip; cursors UX §3.3;
playback continues at punch-out/punch hotkey/MIDI punch/pre-roll; B4 name branch; disabled
marker cursors; check-lame-bundle.sh tool-presence; CI LAME step real-Actions check; macOS
sign/notarization; Epic 6 (later), Epic 7 (hardware), NG12 Assistant (decision); Epic 10
postponed. Details: HANDOFF_MIX_MASTERING.md 7.48/1/11, HANDOFF_NEXT_SESSION.md §0,
EPIC9_GAPS.md §5.4z15, EPIC8_GAPS.md phase 5, STUDIO_SPEC.md 1.47.1, CHANGELOG.md
[0.1.9-alpha], docs/README.md.
```

Earlier prompt (Bézier handles / 0.1.8, 2026-12-28 — history):

```text
Repo: raw-radio-studio, main HEAD 3b8f2a5 (merge: automation lane Bezier handles — incoming +
outgoing per point (TE single-scalar segment shape); branch fix/automation-bezier-handles from
main 97e0e59: 53bac24 fix(ui): two Bezier handles (in/out) per selected automation point; 6
files, +691/-58: AutomationLaneLayout.h, AutomationLaneModel.h, MainComponent.{h,cpp},
tests/test_studio.cpp, tests/test_integration.cpp) + docs commit + release-bump 0.1.8 (local,
not pushed). Owner bug on 0.1.7 (automation lane showed one handle; right point's curve not
editable). Root cause: TE AutomationCurve stores ONE scalar curve (-1..+1) per point (segment
shape to the next point); UI drew/hit-tested only the selected point's outgoing handle. Fix:
ShapeHandleSide {incoming, outgoing}, shapeHandleReferences/shapeHandleCurvePointIndex;
in-handle edits previous point's curve (segment left), out-handle its own (segment right);
first point out only, last in only, single point none; both ends of a segment are the same TE
scalar and sync (engine limitation — no independent in/out tangents); handle position = engine
getBezierHandle of the segment; shapeHandleHitInfoAxis (nearest in/out), CurveBandHit with
shapeSelectedPoint/shapeSide; hitTestCurveBand/decideCurveBandMouseDown distinguish in/out
(priority point -> handle -> band, shared hover/mouse-down/double-click/cursor/tooltip);
curveForShapeHandleDrag (50 px = 1.0, -1..+1); MainComponent paints up to 2 diamonds, drag
owner/side from hit test (in -> prev.curve, preview synced), ONE undo "Curve shape",
double-click in-handle = Linear (owner = previous point), Esc/outside click/selection change/
lane switch clear drag; pair/plugin/master lanes use the common path. Tests: unit in/out shape
handles (1/2/3 points, edge, hit priority both handles, drag mapping, clamp, sync, Linear) +
integration 3 points (right/middle select, in-handle drag changes previous curve, valueAt,
double-click Linear, undo/redo, delete to 1 point -> no handles). Review code-reviewer:
APPROVE WITH COMMENTS (no blockers/majors; nits: dead shapeHandleSideName, vacuous 1-point
integration coords, MainComponent wiring uncovered, hover highlight cosmetics, in/out
tie-break always incoming). Gates on 53bac24: Mac fast-set 3/3 (unit 323 / 280 851); Linux 105
Release ctest 12/12 501.98 s; ASan 12/12 635.41 s, targeted automation:* 45/2480, new
integration ASan 56/56; add_test=12; check_ui_ascii.py src --i18n OK (no new strings,
Auto_ShapeHandleTip). Spec 1.47.0 (FR-AUT-6 note only). Installed 0.1.8 — awaiting owner
acceptance. Owner decisions (2026-12-27/28): 0.1.6 ACCEPTED (auto-lane baseline/snap/handles/
readout + pair fader/pan/wheel), 0.1.7 ACCEPTED (MP3 export); Epic 10 / external devices
postponed (FR-RTM-15 stays cancelled; on Epic 10 start update spec: D36/ADR 0008,
xr18_wet_pass.py TODO, curated plugin set + closed freeware postponed with Epic 10);
loop-record deferred (takes as clips: Record from cursor = new clip-take
<session>_<track>_Take_<n>.wav, previous kept, list in track name tooltip/notes.json; dupe
track from same input); XR18 two-pass — 4 FX on record + 4 FX on work/export, multi-pass
reamping optional later (AUDIO_PLAYBOOK.md, presets/xr18-master-chain.json); knowledge hub EN
markdown files, no DB (AUDIO_PLAYBOOK 103, DEV_PLAYBOOK, SOURCES, presets, ops-audio, skills).
NEEDED NOW: (1) build 0.1.8 (scripts/local-macos-build.sh --jobs 4 --test; full dmg via
packaging/macos/make-dmg.sh; AppImage/deb on 105) -> install/dmg swap + quarantine, verify
installed sha256 + --version 0.1.8; (2) hand 0.1.8 to the owner: MANUAL_TEST_P2.md 3d [2-1d]
"Два уса Безье (0.1.8)" — interior point 2 handles, right point in-handle bends left segment,
first out only, single point none, sync of same-segment handles, double-click any handle
Linear, Esc no undo, undo restores, Vol/Pan/FX/pair/master lanes, delete point/no dangling
handles, 2 points left-out/right-in. Queue after: FR-MX-4 pair write-on-move/mode/strip; 5c
N1-N6 + playback continues/hotkey/MIDI punch/pre-roll; 5a/5b nits, pendingTakeFiles,
stopRecording teardown, -Wshadow; reopen-fix 5 minors; MP3 minors (double REPO_ROOT in make-deb,
showStatus overwrite, conditional TP-warning integration test); check-lame-bundle.sh not in CI;
macOS sign/notarization; Epic 6 later, Epic 7 hardware, NG12 Assistant (decision); temp cleanup
(rrs-01x-clean, smoke, final*-wav, v8-final-*). Details: HANDOFF_MIX_MASTERING.md 7.47/1/11,
HANDOFF_NEXT_SESSION.md §0, EPIC9_GAPS.md §5.4z14, STUDIO_SPEC.md 1.47.0, CHANGELOG.md
[0.1.8-alpha], docs/README.md.
```

Earlier prompt (MP3 export / 0.1.7, 2026-12-27 — history):

```text
Repo: raw-radio-studio, main HEAD fe4632f (merge: MP3 export in the studio — LAME 3.100 (LGPL,
shared lib), ID3v2.3, verified 320 kbps companion for mix renders; branch feat/mp3-export from
a9415cd: 25f56aa build: vendor LAME 3.100 encoder, LGPL texts, packaging and rebuild guide +
f13d01a feat(mp3): ID3v2.3 tags, LAME wrapper, verified 320 kbps MP3 export and settings +
ac9902d feat(export): MP3 companion for region/mix renders, CLI flags and GUI wiring + ef4bff4
fix(mp3): ID3v2.3 plain frame sizes, single-region GUI export, review follow-ups; 90 files,
+33122/-118) + docs commit + release-bump 0.1.7 (local, not pushed). What shipped: LAME 3.100
encoder-only vendored in third_party/lame (libmp3lame/, include/lame.h, portable config.h;
mpglib/frontend/i386/vector/*.c excluded, HAVE_MPGLIB undefined, nm no mpg123_*); separate
shared lib raw_radio_lame (SONAME 0): macOS @rpath/libmp3lame.0.dylib in .app/Contents/Frameworks
(LC_RPATH @executable_path/../Frameworks), .deb /usr/lib/raw-radio-studio/libmp3lame.so.0
(shlibs.local), AppImage usr/lib/; guard scripts/check-lame-bundle.sh wired in
make-dmg/deb/appimage; LICENSES/LAME-LGPL-2.0.txt + LGPL-2.1.txt (gain_analysis) +
LAME-LICENSE-NOTE.txt + README; NOTICE, DEPENDENCIES.md (sha256, composition),
docs/REBUILD_WITH_LAME.md; About EN/RU line "LAME 3.100 (LGPL-2.0-or-later,
https://lame.sourceforge.io/)"; lawyer GO with conditions — all closed. ID3v2.3 own writer/reader
(Id3Tags): allowlist/order TIT2,TPE1,TPE2,TALB,TRCK,TYER,TCON,COMM; Latin-1 (enc 0) ASCII /
UTF-16LE+BOM (enc 1) non-ASCII; tag header synchsafe, frame sizes PLAIN uint32 BE (v2.3!); no
padding/TSSE/time; validation (empty skipped, control chars, <=255, year 4 digits, track <=
total); deterministic; golden tests (>=128-byte payloads, 64-char Cyrillic -> 00 00 00 83, COMM
130 -> 00 00 00 87). LameEncoder/Mp3Export: 320 kbps CBR (vbr_off), joint stereo (mono -> mono),
quality 2, bWriteVbrTag=0 (no Xing/Info), auto-ID3 off; rate follows WAV at 32/44.1/48 kHz, >48
resampled to 48, <32 refused; encoded from the mastered temp WAV (after masterPlugins[]/
masterGainDb, master bus and R6 normaliseByLUFS/limitTruePeak; monitor limiter not in render);
verify: decode juce::MP3AudioFormat, full MPEG-1 L3 frame scan (CBR 320/rate/channels), duration
window [WAV, WAV+2 frames] + LAME formula (576 + endPadding in [576,1727] => excess in
[1152,2303]), tag round-trip, engine-meter measured; any failure -> nothing installed.
ExportSettings + Session: root property rrsExportSettings {mp3Enabled, tags{title, artist,
albumArtist, album, genre, year, comment}} in .tracktionedit; missing property ->
mp3Enabled=true (default ON, owner decision); one undo "Export settings" + save; not in
recipe/scenes/notes; tags validated only when enabled. Report/names: optional mp3 {file,
bitrateKbps:320, cbr:true, sampleRate, channels, tagVersion:"ID3v2.3", sizeBytes,
durationSeconds, measured{valid, integratedLufs, truePeakDb, samplePeakDb, error},
truePeakOverCeilingDb, warning?}; TP warning only when ceiling active (normaliseByLUFS &&
limitTruePeak); WAV-only report byte-compatible; atomic WAV+report+MP3 install with rollback;
cancel cleans temps; <name>.wav + <name>.mp3; regions <NN>_<label>.wav/.mp3 (shared collision
pool; single GUI region N -> TRCK N/N). CLI: --mp3 / --no-mp3 / --mp3-tags <json> (title
forbidden with --export-regions -> exit 2; not with --verify; bad JSON/year -> exit 2 before
render; conflict -> exit 2); precedence CLI > session > default(true); stems/multitrack/
--selftest-midi and A/B measurement WAV only. GUI: Export settings... dialog (Markup menu,
440x384, toggle "Also write MP3 (320 kbps) with mix exports" default ON + 7 tag fields,
Reset/Cancel/OK, validation, disabled while busy/no Edit, own undo transaction); Export
mix/Export WAV/Export region write WAV+MP3+report; status "Encoding MP3..."; invalid tags ->
warning "MP3 skipped: invalid export tags: ...". Review round 1 changes requested (B1 synchsafe
frame size vs plain v2.3; B2 GUI single region #2+ trackTotal; M1 --mp3-tags title with
--export-regions; minors) -> ef4bff4 -> delta APPROVE (residual minors: USAGE/CHANGELOG — this
docs commit; AppImage rebuild before release). Gates: Mac fast-set 3/3 (build 1120 s), dmg
smoke OK; check_ui_ascii.py src --i18n OK; add_test=12; Linux 105 Release full ctest 12/12
529.46 s, unit 322 / 280 794, integration 500; ASan full ctest 12/12 637.80 s (0 ASan/LSan),
targeted 6/6+6/6; deb+guard OK; AppImage smoke predates guard wiring; mutagen 1.46.0 on 105
confirmed tags (lengths 64/130, TRCK 1/1). Spec 1.46.0: NG11 rewritten (no distribution/
checksums/upload in-app; WAV canon + opt-out default-on MP3 companion; stems/multitrack WAV
only), FR-MM-13/FR-MST-7 revised, new FR-MST-8, NFR-L-6, D35 (D28 revised), ADR 0007 Accepted.
Installed 0.1.6 (a9415cd) does NOT contain MP3 export. NEEDED NOW: (1) build 0.1.7
(scripts/local-macos-build.sh --jobs 4 --test is compile/test only; full dmg via
packaging/macos/make-dmg.sh; rebuild AppImage with guard before release — devops);
(2) install/dmg swap + quarantine, verify installed binary + sha256 + --version 0.1.7, check
libmp3lame.0.dylib in Contents/Frameworks; (3) hand 0.1.7 to the owner: manual acceptance
MANUAL_TEST_MP3.md [M0]-[M6] (Export settings dialog default on/tags/validation/undo/reopen;
Export mix/Export WAV/Export region for region 1 and #2+ -> WAV+MP3+report, TRCK 2/N; MP3 320
CBR 48k stereo, ID3v2.3 incl. Cyrillic and >=128-byte tags, duration +1..2 frames; TP warning
only with active ceiling; --no-mp3/--mp3-tags exits; broken tags warning "MP3 skipped";
cancel/overwrite; stems/multitrack no MP3; LAME lib + LICENSES + About in dmg/deb/AppImage).
Queue after 0.1.7: owner manual acceptance MANUAL_TEST_MP3.md; earlier pending manuals
(MANUAL_TEST_0.1.4.md, Epic 8 [3]/[4]/[5], R7 manual, P5 owner acceptance, P2 [2-1d]);
next epic — Epic 10 devices (FR-RTM-15 cancelled by owner — separate scope, not this
release); pair write-on-move/mode/strip FR-MX-4 follow-ups; cleanup candidates only by owner
decision. Details: HANDOFF_MIX_MASTERING.md 7.46/1/11, HANDOFF_NEXT_SESSION.md §0,
EPIC9_GAPS.md §5.4z13, STUDIO_SPEC.md 1.46.0, CHANGELOG.md [0.1.7-alpha], docs/README.md,
adr/0007-mp3-encoding-lame.md.
```

Earlier prompt (automation lane UX fix / 0.1.6, 2026-12-27 — history):

```text
Repo: raw-radio-studio, main HEAD 8b836d4 (merge: automation lane UX fix (baseline/readout,
value snap, Bezier handle drag, linked-pair fader trim); branch fix/automation-lane-ux from
main bf29413: 53f274e fix(ui): automation lane baseline, value snap/readout and Bezier handle
drag + 0dce37b fix(mixer): trim linked-pair curve from member fader/pan/wheel (FR-MX-4) +
44ef266 fix(review): pair gesture in-place from base, lane hover/readout and hit-test cleanups;
10 files, +1480/-165) + docs commit + release-bump 0.1.6 (local, not pushed). Owner bugs on
0.1.5 (c0e30bd): (1) an empty volume-automation lane showed no curve/level -> dashed baseline
of the current static level + value pill (track/master/pair/plugin; cache
refreshAutomationLaneCaches, invalidated by change messages; hidden while busy/target missing;
Auto_EmptyLane kept); (2) coarse placement -> value snap volume 0.5 dB (Shift 0.1 dB), pan
0.05 (Shift 0.01), normalized 0.01 (Shift 0.001), magnet to baseline +-2 px, Alt disables
grid+snap+magnet, Shift drag x0.1, horizontal-only drag keeps value; cached hover-readout
"time  value" (re-evaluated on Shift/Alt, clamped to band, mouseExit clears); no new i18n keys
(49 Auto_*); (3) Bezier handle not draggable — handleAutomationLaneMouseDown called selectTrack
(clearAutomationSelection) and unconditional clearAutomationSelection before hit test ->
shapeHandleHitAxis always false; fix: selectTrack only on a real track change, hit test against
selectedBefore, shared autolane::hitTestCurveBand/automationCurveHitAt (point -> handle ->
band), pure decideCurveBandMouseDown; handle drag moves c (-1..+1) one undo "Curve shape",
double-click = Linear, Esc cancels; one point — no handle; (4) "Track belongs to a linked pair;
use the pair automation API." on a pair member fader in Read+play -> pair trim by fader/pan/
wheel (FR-MX-4 partial): Session getLinkGroupIndexForTrack, beginPairAutomationOffsetGesture/
offsetPairAutomation/endPairAutomationOffsetGesture/isPairOffsetGestureActiveFor,
AutomationOffsetGesture with pairBasePoints + pairRequestedDelta — in-place setPointValue from
base (no clear+add per move, no clamp drift; clear+add fallback only on mismatched point
counts), one undo "Offset pair volume|pan automation", one save on end, empty gesture no
undo/save; refusals recording/rendering/open write pass/no group/no curve; MixerPanel
hasStripAutomationCurve inspects the pair curve (without a curve the static path stays);
generic track API still refuses a member; write-on-move for a pair member still refused
(P2-1b); recording/render guards pair-API-only (track/master offset unchanged, Session.h).
Minor: refreshEditButtons on lane click; haveBase only for an existing target and not busy;
formatPluginParameterValue not called during offline render/recording. Review round 1 changes
requested (M1 clear+add per move -> in-place; minors) -> 44ef266 -> delta APPROVE (residual
nits: double getPairAutomation in begin; readout cache key without lane/parameter identity;
double hit-test per click; fallback edge at clamped pan; docs). Gates on 44ef266: Mac fast-set
3/3 (build 569 s); check_ui_ascii.py src --i18n OK; add_test=12; ASan 105 full ctest 12/12
612.06 s; unit 318 / 278 962; automation:* 44/44 (2423) x3; unit automation* 13/13; new pair
gesture 118/118, lane mouse flow 33/33. Flake record: one automation:* run 43/44 (case name
not recovered, log truncated), three reruns 44/44 and full runs green; playback_selftest known
flake (11/12 -> rerun 12/12). Installed 0.1.5 (c0e30bd) does NOT contain the fix. NEEDED NOW:
(1) build 0.1.6 (scripts/local-macos-build.sh --jobs 4 --test is compile/test only; full dmg
via packaging/macos/make-dmg.sh, version 0.1.6 from CMakeLists);
(2) install/dmg swap + sandbox/quarantine, verify installed binary + sha256 + --version 0.1.6;
(3) hand the 0.1.6 build to the owner: manual checks MANUAL_TEST_P2.md §3d [2-1d] (empty-lane
baseline/pill, value snap/magnet/Alt/Shift, horizontal drag, hover-readout, Bezier handle drag/
Linear/Esc, pair fader/pan/wheel with curve = no error + one undo, pair without curve = static,
write-on-move pair still refused), regression [1d]; UX deviations UX_AUTOMATION.md §8.2.
Queue after 0.1.6: owner manual acceptance of P2 on installed 0.1.6; pair write-on-move/mode/
pair strip (FR-MX-4 follow-ups, review nits §7.45); cursor deviations UX §3.3; other queues
unchanged (owner acceptance of earlier manuals MANUAL_TEST_0.1.4.md, Epic 8 manual [3]/[4]/[5];
R7 manual; P5-1/P5-2/P5-4 owner acceptance; cleanup candidates only by owner decision).
Details: HANDOFF_MIX_MASTERING.md 7.45/1/11, HANDOFF_NEXT_SESSION.md §0, EPIC9_GAPS.md
§5.4z12, STUDIO_SPEC.md 1.45.0, CHANGELOG.md [0.1.6-alpha], docs/README.md.
```

Earlier prompt (reopen-fix / сборка + восстановление, 2026-12-26 — history):

```text
Repo: raw-radio-studio, main HEAD 7577cca (merge: recording-session reopen fix — clip offsets,
stale input model, legacy rails (reconcile/remap); branch fix/recording-session-reopen from main
3409c12: 0a4f7cc fix(session): repair recording-session reopen (trim offset, stale model, legacy
rails) + 259d1fa fix(session): address review of recording-session reopen (M1 + minors) +
e348ba7 fix(session): keep user input tracks/model rows on reopen (M1 residual + minors); 8
files, +2541/-146; src/studio/InputTrackModel.{h,cpp}, src/studio/Session.{h,cpp},
src/main.cpp, tests/test_integration.cpp, tests/test_studio.cpp, tests/check_rebuild.py) +
current docs commit (local, not pushed). Review code-reviewer: round 1 changes requested (M1 +
minors) -> 259d1fa -> delta changes (M1 residual) -> e348ba7 -> delta #2 APPROVE (5 non-blocking
minors: per-track manifest rows on replace; enabled/armed from stale model onto manifest inputs;
fail-closed reconcile only; stale edge <=2 + user Track N; missing tests per-track/disabled/
validate). Bug in installed 0.1.4 (aed06c0; binary b90c55e0..., dmg c42ec699...): recording-
session reopen. (1) concert-19-12-2026 (13 channels, emergency recording, channel lengths differ
in journal, take.trimmed up to 294478672 frames = 6134.972 s) — "spikes/sound only on tom2":
remapConcertClipsToCanonical trimmed long clips via Clip::setEnd(..., preserveSync=false) ->
Tracktion shifted offset by oldLen-newLen (9 channels oldLen 572487504 -> canonical 294478672,
offset ~5791.85 s; tom2 203.669; mic 1.301; bass 2.261; git 0) -> clip read tail/EOF; defect
since R2-A3d 66ea413 (not a 0.1.4 regression; 0.1.4 only rewrote studio/); differing channel
lengths are an expected consequence of the disk incident. (2) concert-19-12-2026-full (10
channels: bd, dro, tom1-3, aux_l, aux_r, hat_l, hat_r, efir_mic; hw 1..5,9..12,14; 3:18:44 =
11923.943 s = 572349264 frames) — mic_1/Track 10 appeared, mic_1 plays hat, Track 10 = efir_mic,
dro/efir_mic lost, clips doubled shifted by 1: positional mapping channels[i]->audioTracks[i]
with 8 playback + 2 stale inputs from stale 2-input inputTrackModel (mic_1 hw1, Track 2 hw15);
createOrOpenEdit seeded studioDefault(2) on first recording-session open; openConcertSession
accepted manifest model only if inputTrackModel.isEmpty(); legacy 13-track layout
(rrsInputTrack=1 + rrsInputFirstChannel) not converted; restoreLinkGroups validated indices by
name/position; role search by contains confused mic with efir_mic. Fix (e348ba7):
remapConcertClipsToCanonical owner by rrsStudioChannel (position legacy fallback only) +
exact/name/stem/role priority (channelIndexOwningClipSource, file-name tokens only, NFC/NFD,
composite roles efir_mic > mic), misplaced clips removed with warning
(releaseEmbeddedEditorIfOwnedByClip), geometry in [0,len] (whole-take [0,fileLen] only if
start~0 && offset>0 && length~fileLen; split/offset clamped keeping offset incl. length ==
fileLen && start>0; looped untouched), trimming preserveSync=true, idempotent,
split/duplicate/offset/clipId/plugins preserved; reconcileConcertTracks(project, persist,
&insertFailed) in openConcertSession before restoreLinkGroups/model/remap: per manifest
channels[] convert legacy input rails (rrsInputTrack/rrsInputFirstChannel cleared, release
input targets) to playback, remove only stale input tracks (belonging to replaced stale model
by engineItemID/seed-name row/<=2-row studioDefault shape; hardware match only for seed names;
modelIsForeignStale = !matchesChannelLayout && !oldModelCarriesManifestChannels), insert
missing playback tracks in channel order (TrackInsertPoint), rrsPlaybackTrack/
rrsStudioChannel/names; detachMeters/refreshMetersIfNeeded/ensureTrackGainStagePlugins;
unique backup session.tracktionedit.bak-<UTC> (makeUniqueSessionBackupFile; -2/-3...) before
destructive work, backup refused -> fail-closed (warning "... no layout changes were applied.",
structural changes skipped); warning "removed N stale track(s) [...]; inserted M missing
channel track(s) [...]; backup: <file>"; insertNewAudioTrack == nullptr -> warning + lastError
(merged, not overwritten); openingConcertSession guard in createOrOpenEdit (disables
studioDefault(2) seed and model->engine recovery while opening concert/recording session;
RAII). Model: empty -> adoptConcertInputModel(hardware, roles); legacy ->
repairLegacyConcertInputs; else replaceConcertInputModelPreservingUsers (manifest preset +
preserve user input-track rows by engineItemID->name->hardware, model-only extras if old model
already carried all manifest channels, each surviving track gets a row, trim/enabled/armed
carried; warning "Preserved N user input track(s) in the model"); matchesChannelLayout (count,
tracks[i].inputHardware, inputs[] count>=channels + findInput(hw)); inputsConfigured=false;
configureTracks(). User input track (incl. default Track N name from addAudioTrack()) survives
reopen with clip and model row. restoreLinkGroups: resolve by channel identity/manifest role,
sameRoles as set, re-resolve/add pairs from manifest; writeStudioNotes writes leadRole as
channel role; findTrackIndexByChannel guard channelIndex<=0. persist=false (--verify/
--export-context): reconcile/remap/model/notes do not mutate Edit. rebuildFromRecordingJson:
unique .bak-<UTC> edit+notes, move backup, rollback on failure (restoreBackups checks
moveFileTo, "(rollback failed: ...)"), overload (const File& concertRoot), CLI
--rebuild-from-record <concert-root> does not open the session beforehand (can rebuild an
unreadable edit); GUI Rebuild button (Inputs/Tracks panel). Tests: unit matchesChannelLayout +
inputs[]/repair 106 assertions; integration +10 (total 492). Gates: Mac fast-set 3/3 (10.23 s);
unit --count 316; check_ui_ascii.py src --i18n OK; add_test=12; ASan on e348ba7 (105): build
rc=0, full ctest 12/12, 612.22 s, integration --count 492, targeted 15 passed, ASan/LSan clean.
Verified on copies of both concerts: 13ch -> 13 tracks, 12 clips fixed (offset 0, length
6134.972), all playback; -full -> 10 tracks, removed 2 stale, inserted 2, 7 misplaced removed,
backup created; second open idempotent; --verify ok:true.

Installed build 0.1.4 (aed06c0; binary b90c55e0..., dmg c42ec699...) CONTAINS THE BUG. Queue:
new build with fix (7577cca+) -> reinstall -> owner concert recovery/verify -> 0.1.4 manual
acceptance (MANUAL_TEST_0.1.4.md, pending owner) -> Epic 8 phase 5d final acceptance (manual
[5] pending owner) -> optional final dmg by owner decision. Owner recovery (nothing has been
done in ~/concerts yet): no .bak* backups in concert-19-12-2026/studio and
concert-19-12-2026-full/studio; both studio/ were overwritten by 0.1.4 (26.12 11:02-11:08).
Steps: (1) cp -R studio studio.before-fix for both sessions (and for concert-2026-12-12 before
opening it); (2) install the build with the fix; (3) just open both sessions — the fix is
compatible with the corrupted studio/ and repairs in place (13ch: 12 clips offset=0/length
6134.972, 13 legacy input tracks -> playback, notes/model 13 channels hw 1..12,14; -full: 2
stale inputs removed, dro/efir_mic return, 7 misplaced removed, 10 tracks x 1 clip, model 10
channels hw 1..5,9..12,14, links pair_aux+pair_hat); (4) optional clean variant: GUI
Inputs/Tracks -> Rebuild or CLI raw-radio-studio --rebuild-from-record ~/concerts/<slug>
(creates .bak-<UTC>); (5) verify: raw-radio-studio --open-project
~/concerts/concert-19-12-2026-full --verify -> ok:true, tracks:10, clips 10/10;
concert-19-12-2026 -> tracks:13, clips 13/13; raw files (record.json, audiofiles/,
journal.jsonl) unchanged. Other owner sessions (read-only audit, untouched): rap-061226-* (21)
all 3-channel (mic, room_l, room_r), completed; opened in v0.1.3 — 3 tracks x 1 clip, offset 0,
1 link-group; mixed/legacy (risk before fix): lisa-5 (4 tracks, 1 input rail), nik-1 (6 tracks,
3 input rails); 3-input model in lisa-2, lisa-5, nik-1, nik-6, nik-7; never opened (no
studio/): leha-2, nik-2, nik-3-2, nik-3-2-2, nik-4, nik-5, nik-6-1; lissa-day-041226 — 4
channels (mic_1, mic_2, room_l, room_r), 4 tracks x 1 clip, offset 0, 1 link-group, 1 marker,
3345.8 s — clean; concert-2026-12-12 — 11 channels (bd, dro, tom1, tom2, hat, mic, git, bass,
aux_l, aux_r, efir_mic), all files equal length 607189840 frames = 12649.788 s (3:30:50),
completed; session: 11 playback + Reverb (id 1973, return) + extra input mic_1 (id 2117,
rrsInputTrack=1) from a 1-input model; 32 regions + solo start/end, cut start/end points;
studio/mix/regions, studio/mix-work/ (41 items), report/record-check.json, backup
session.tracktionedit.bak-20261217T075336Z; 0.1.4 did not open it (mtime 22 Dec).
Recommendation: open only after installing the fixed build; before opening concert-2026-12-12
(valuable markup/mix-work) do cp -R studio studio.before-fix. Follow-ups (non-blocking, from
review): 5 minors of delta review #2; real listening/GUI waveforms not checked headless;
concert-19-12-2026-full/studio/notes.json may still carry pair_aux.leadRole="aux_r" (cosmetic
legacy shift). Details: HANDOFF_MIX_MASTERING.md 7.43/1/11, HANDOFF_NEXT_SESSION.md,
CHANGELOG.md [Unreleased], docs/README.md.
```

Earlier prompt (Epic 8 phase 5d, 2026-12-25 — history):

```text
Repo: raw-radio-studio, main HEAD e7781fd (merge: Epic 8 phase 5c — punch-in/out (plan, Session
API, recording, auto-stop, loop-band UI); --no-ff --signoff; branch feat/e8-5c-punch from main
415d04f: b02a3f0 (probe E8-5c.0) + 9cf3210 + 6a4c58e + cf3b768 + 6b0f693; 10 files, +4401/-17;
new src/studio/PunchPlan.h) + current docs commit (local, not pushed). Earlier: merge cc9cc0c
(5b: feat/e8-5b-loop-band from 2ebc069: 2d86720 + 831676a; 11 files, +2038/-54;
src/ui/TimelineLoopBand.h), merge 116a4dd (5a: 0bdd55c + 6d69c9c; 8 files, +1825/-8;
src/studio/LoopRangeMath.h), merge e82514c (4: 0c521f6; 12 files, +1272/-46; src/ui/TimeGridSnap.h,
src/ui/TimelineRulerControls.h), merge 6a80bec (3b: 9949f5e; src/ui/InputMeterPairs.h), merge
678374a (3a: ab6ed79 + 05aaa7b; src/ui/RuntimeDiagnostics.h), docs e319528, merge R7 338ca03.
Epic 8 phase 5 (5a/5b/5c) CODE COMPLETE. 5c delivered (merge e7781fd; review round 1 changes
requested (B1 partial punch hole [in,cursor); B2 stop/refusal before capture left window muted;
B3 overlapping clips second muted whole; B4 lost raw probe facts; minors) -> cf3b768 -> delta #1
changes requested (R1 manual stop inside window left silent tail; M1-M6) -> 6b0f693 -> delta #2
APPROVE (N1-N6 non-blocking)): src/studio/PunchPlan.h pure (juce_core): minWindowSeconds 1.0,
engineDeadZoneSeconds 0.5, engineRewindSeconds 1.0, engineRewindThresholdSeconds 0.1,
autoStopEpsilonSeconds 1e-6; ClipSpan, SplitPoint{clipIndex,time}, Plan{splitPoints,
muteClipIndices} (per clip); effectivePunchWindow(cursor, window) = [max(window.start,
punchResolvedStart(cursor,window)), window.end] (partial from cursor inside -> [cursor,out];
dead-zone cursor -> [cursor,end] clamp); planPunchWindow (cuts strictly inside a clip with
margin, touching not overlap, already muted excluded, all overlapping clips);
punchWindowUsable(range, min=1.0); punchCursorZone/punchDeadZone/punchResolvedStart;
shouldAutoStopPunchRecording; clipOverlapsWindow; loopband::LoopMenuState extended (punchArmed,
punchToggleEnabled), loopMenuState(hasRange, looping, punchArmed, punchUsable),
punchLabelMinWidth=32, punchLabelRect. Session API setPunchInOutEnabled(bool, String& error) /
isPunchInOutEnabled(); flag = Edit::recordingPunchInOut (TRANSPORT state, persists,
markAsChanged only on actual change, no undo); guards: no session / recording+pass / A-B (action
"change punch in/out" + RU) / concert RECORDING; setPunchInOutEnabled(true) turns looping off;
setLoopEnabled(true) under armed punch refused Engine_LoopWhilePunch; clearLoopRange disarms
punch; setLoopRange under armed punch allowed (<1 s refused at record()); open reset resets flag
(points survive). record() with punch armed (guards before any pass-state mutation; 5b guard
Engine_RecordWhileLooping first): concert -> Engine_PunchRangeRequired ("Set a punch range
first.") -> window <1 s -> Engine_PunchRangeTooShort -> dead zone [loopEnd-0.5, loopEnd+0.1) ->
Engine_PunchBeforePunchOut -> legacy/MIDI-armed (MIDI-only -> legacy path; MIDI+model -> whole
pass refused) Engine_PunchLegacyUnsupported. Prep (model audio armed): preparePunchTracks on
effective window — split at in/out + mute window in ONE undo transaction "Punch in/out" (lazy,
one commitStructural before roll), no pass mutes (beginRecordPassMutes not called — pre/post
audible), own-mute tracking (punchPrepMutedClips); at >= loopEnd+0.1 setPosition(loopStart-1.0)
(previous position restored on engine refusal); engine refusal after prep -> pass-state rollback
+ prep mute restore. finishPunchPrep: full take coverage -> mutes stay; otherwise (early stop
before/inside window, engine refusal, self-stop/device-loss, stop mid-window) tracked prep
clips: no overlap with take -> un-mute whole; partial -> split at take edges (with minClipSeconds)
+ un-mute uncovered pieces, covered piece stays muted; user mutes untouched; zero-length take
(<=1e-6) dropped (clip removed, take record not created); close() restores/keeps via
finishPunchPrep; createOrOpenEdit resets prep state; live clip and getActiveTake() clamped to
[max(punchIn,loopStart), min(pos,loopEnd)]. Prep undoable (deterministically 2 steps: restore,
prep on incomplete coverage; prep/take on success); flag not undo. Auto-stop: pollPunchRecording
in timerCallback (10 Hz, message thread) before pollModelRecording: isPunchInOutEnabled &&
isRecording && !isRendering && livePosition >= loopEnd (eps 1e-6) -> full Session::stop() (pass
teardown + capture; idempotent; silent, no status key); v1 deviation: transport stops at
punch-out (playback continues — follow-up); no user toggle. UI: band right-click menu loop
toggle (disabled while punch armed) / Arm punch in/out (disabled if window <1 s) / Disarm punch
in/out / Clear; armed indication active-strength fill + brand::error 1 px frame and end posts +
PUNCH caption (7 px mono, min width 32 px, technical all-caps token like REC) + tooltip; click
band body while armed -> error via onLoopStatus; 5b gestures/priorities, scrub/Shift/marker/
zoom/snap untouched; no transport-row button/hotkey (follow-up). i18n: Engine
Engine_PunchWhileRecording, Engine_PunchInConcertTake, Engine_PunchRangeRequired,
Engine_PunchRangeTooShort, Engine_LoopWhilePunch, Engine_PunchBeforePunchOut,
Engine_PunchLegacyUnsupported; Timeline Timeline_LoopMenuPunchEnable/Disable,
Timeline_LoopStatusPunchOn/Off, Timeline_LoopBandPunchTooltip EN/RU (+ RU argument dictionary
"change punch in/out"). Tests: unit 316 (was 310), integration 481 (was 448); new unit (punch
plan splits/mute/effective window/overlapping clips, cursor zones, menu state, label rect, EN/RU);
integration 13+ cases (set/guards/mutual exclusion/clear/dirty/open reset; writes only window +
undo/redo; partial from inside; cursor beyond -> rewind; count-in; multi-track; legacy/MIDI/
concert refusals; engine refusal rollback + restore; manual stop mid-window tail audible +
WavExport; stop at punch-in without zero-length; already-muted no empty transaction; overlapping
clips both split; auto-stop at punch-out; stopping before punch-in no clip; second tick no
double-insert; punch+WavExport); raw probe cases 5 + Session-path P1-P11; 5a/5b tests unchanged
(additive diff). Gate 2 ASan on 6b0f693 (105): build rc=0; full ctest 12/12, 602.32 s
(integration 543.69 s, unit 7.59 s); unit 316 / 278 897; integration 481 cases; targeted
punch*,loop band*,loop range*,record refused*,WavExport* 51/51 (1380 asserts); Release targeted
51/51, regress timeline*,engine self-stop*,loop points survive*,WavExport* 21/21 (477); Mac
fast-set 3/3; check_ui_ascii.py src --i18n OK; add_test=12. Probe E8-5c.0 (Tracktion 3.5.0, raw
cases + fact block): no engine auto-stop at punch-out; stopRecording(false) on a playing
transport inserts a clip synchronously, Session capture waits for the stop; overlay
(mergeMode=0), take-stack mutes old overlapping clip whole -> pre-split at in/out + mute window;
take file = 0.5 s pre-roll + window + 0.8 s guard, clip offset 0.5, clamped to [in,out], partial
from cursor inside -> [cursor,out]; count-in (-0.75 s/beat, -2.25 s/bar at 120 BPM) does not eat
the window; dead zone playStart < loopEnd - 0.5 -> punch-out ignored, (loopEnd, loopEnd+0.1) ->
zero-length clip, >= loopEnd+0.1 -> rewind to loopStart-1.0; 0.5 s window cursor on in ignored,
1.0 s applied; MIDI legacy punch — no take stack/mute; WavExport with flag matches without;
save writes recordPunchInOut, open resets flag (points kept). Remaining: 5d — manual [5] on a
build from e7781fd+ (MANUAL_TEST_EPIC8.md [5] 5c checks: arm/disarm in band menu, PUNCH/frame/
tooltip, record from cursor before window writes only window and pre/post audible, partial
punch from cursor inside, auto-stop at punch-out (transport stops), cursor in dead zone/beyond
(rewind), stop before punch-in and mid-window -> window not silent, count-in, 2 armed tracks,
overlapping clips, undo/redo prep, concert RECORDING/legacy MIDI refused, window <1 s refused,
re-record over already muted, reopen flag reset/points kept, EN/RU strings, old band gestures/
zoom/scrub/markers/Shift-export intact); final owner acceptance; optional final dmg from main by
owner decision. Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B, hdiutil verify
VALID), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B,
--version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain E8-3/E8-4/E8-5 or
R7; REINSTALL REQUIRED; new dmg by owner decision; rollback
$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/ = prior
f52f156. Follow-ups (not blockers): N1 close() with an active punch roll leaves the muted
window on disk (no capture/save); N2 close() between stop() and pollModelRecording tick ->
possible old+take duplicate at save; N3 global fullCoverage (any take) instead of per-track on
multi-track; N4 junk threshold 1e-6 vs margin 1e-3; N5 junk-drop for all model takes (outside
5c) + orphan file; N6 ensureTransaction before insert (rare empty open transaction); earlier:
playback continues at punch-out, punch hotkey/button, MIDI punch, pre-roll separate from
count-in, undo-transaction boundaries (350 ms), 5a/5b nits, pendingTakeFiles, stopRecording
teardown on a playing transport. Manual acceptance [3]/[4]/[5] PENDING (owner); R7 acceptance —
manual (owner); in-app Assistant — separate owner decision (NG12); P5-1/P5-2/P5-4 owner
acceptance; P5-2 remote/Linux/CI owner; cleanup candidates only on owner decision. Documents:
STUDIO_SPEC.md 1.44.0 (delivery note Epic 8 phase 5c; changelog [1.44.0], FR-REC-7 v1 punch
delivered/loop-record deferred), EPIC8_GAPS.md phase 5c, MANUAL_TEST_EPIC8.md [5],
EPIC8_UX_SPEC.md status block, PLAN_STUDIO_LEVEL.md, HANDOFF_MIX_MASTERING.md 7.42/1/11,
HANDOFF_NEXT_SESSION.md, docs/README.md, USAGE.md/USAGE_RU.md.
```

Earlier prompt (Epic 8 phase 5b, 2026-12-25 — history):

```text
Repo: raw-radio-studio, main HEAD cc9cc0c (merge: Epic 8 phase 5b — loop band gestures/UI and
record-while-looping guard (E8-5b); --no-ff --signoff; branch feat/e8-5b-loop-band from main
2ebc069: 2d86720 + review fix 831676a; 11 files, +2038/-54; new src/ui/TimelineLoopBand.h
341 lines) + current docs commit (local, not pushed). Earlier: merge 116a4dd (phase 5a:
0bdd55c + 6d69c9c; 8 files, +1825/-8; src/studio/LoopRangeMath.h), merge e82514c (phase 4:
0c521f6; 12 files, +1272/-46; src/ui/TimeGridSnap.h, src/ui/TimelineRulerControls.h), merge
6a80bec (3b: 9949f5e; src/ui/InputMeterPairs.h), merge 678374a (3a: ab6ed79 + 05aaa7b;
src/ui/RuntimeDiagnostics.h), docs e319528, merge R7 338ca03. Installed build
(a1dbdf4/a922bbe): dmg c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7
(15 295 314 B, hdiutil verify VALID), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6
(33 118 144 B, --version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain
E8-3/E8-4/E8-5 or R7; new dmg by owner decision; rollback
$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/ = prior
f52f156. Epic 8 phases 5a and 5b DELIVERED in code. 5a (merge 116a4dd; delta review code-reviewer
APPROVE, nit-ы m1-m3 optional): Session loop API setLoopRange/clearLoopRange/getLoopRange/
hasLoopRange/setLoopEnabled/isLoopEnabled (range in Edit TRANSPORT state loopPoint1/2,
persists, not undo; looping playback flag; markAsChanged on actual change; guards: no session,
recording/record pass, concert RECORDING session, A/B measurement; enable without range refused
"Set a loop range first."; clear resets points and looping; open reset resets looping and
recordingPunchInOut; LoopRangeMath.h pure min 0.1 s; record-pass safety Defects 1/2; loop does
not affect WavExport). 5b (merge cc9cc0c; 11 files, +2038/-54; new src/ui/TimelineLoopBand.h
341 lines): TimelineLoopBand.h pure (juce_graphics) — band 6 px tall, 2 px inset top (rows y
2..7), handles 8x8 triangles (visual y1..9), hit zones +/-8 px in x from range edge, handle hit
rows y 1..8 (inHandleRows); resolveGesture priority: controls ([-][Fit][+]/snap chip) -> Shift
selection -> loop handle zones (resize; Alt = move) -> marker -> band body (toggle/Alt move/
create on empty strip) -> scrub; disabled/no-edit -> none; Alt outside strip unchanged;
loopMenuState(); short range (<16 px) split left=resizeStart right=resizeEnd no toggle; exactly
16 px nearest-edge branch; shared loopband::dragThresholdPx=3 (duplicate removed from
Timeline.h). Timeline.{h,cpp}: band paint idle accent@18%, active loop playback accent@30% +
2 px accent bar at bottom; handles accent full; band painted under markers; tick/marker labels
shifted to y+9 (labels y 9..21, ticks y 21..25); gestures: handle drag resize (LoopRangeMath,
Session::setLoopRange), Alt+drag band/handle move, drag empty strip create, click range body
toggle loop playback (setLoopEnabled), right-click menu "Turn loop playback on/off" + "Clear
loop range" (clearLoopRange; hidden when !hasRange && !looping; items enabled when hasRange ||
looping); Esc cancels unfinished press (applied live changes not rolled back); cursors/tooltip;
hover uses same resolveGesture; errors/statuses via onLoopStatus -> showStatus (EN engine errors
localised); MainComponent subscribes onLoopStatus, timeline.repaint() after open.
Session.{h,cpp}: record() refuses while loop playback is on BEFORE any pass-state change
(mutes/gate/automation write/model flag/pendingTakeFiles/recordSerial), both model and legacy
paths; EN "Stop loop playback before recording. Loop recording is not available yet."
(Engine_RecordWhileLooping), RU "Остановите воспроизведение по кругу перед записью. Запись в
loop-режиме пока недоступна."; describeEngineRecordRefusal() looping branches kept as
defensive/diagnostic mirror (unreachable via record()); new test hooks getRecordSerialForTest()/
hasPendingTakeFilesForTest(); i18n 1 engine key + 8 Timeline_Loop* keys EN/RU. Review 5b:
round 1 changes requested (M1 lost rollback coverage for Defect 1 after guard; M2 marker
conflict with band in 6 px strip; minors) -> 831676a (M1 reachable engine-refusal rollback
tests model/legacy + hooks, describeEngineRecordRefusal looping branches marked defensive; M2
marker wins over body/create/toggle, handle zones above markers, band before markers; handle
hit rows y1..8, short-range split, menu hidden when nothing, single dragThreshold, hover/Esc/
disabled/menu tests) -> delta APPROVE (cosmetic nits: Alt-hover cursor on handle shows resize,
marker exactly on boundary drawn over handle, disabled cursor of marks in Normal). Gate 2 ASan
on 831676a (105): build rc=0; full ctest 12/12, 553.41 s (integration 495.64 s, unit 7.69 s);
unit 310 / 276 895; integration 448 cases; targeted new/touched 11/283 passed. Mac fast-set 3/3
(raw_radio_studio_tests, concert_check_helpers, ui_ascii); python3 tools/check_ui_ascii.py src
--i18n -> ui-ascii: OK, ui-i18n: OK; add_test=12. Deviations from EPIC8_UX_SPEC.md §7: active
fill 30% + 2 px accent bar (idle 18%); click body = toggle (Esc cancels); right-click menu
(toggle/clear; hidden when !hasRange && !looping); labels y+9; no text loop-in/loop-out (only
triangles 8x8); priority handle -> marker -> body (marker wins over body/create/toggle, handle
over marker; band under markers); handle hit rows y 1..8 (body/create/toggle only 6 px, y 2..7);
short range (<16 px) split without toggle; horizontal handle hit zone +/-8 px; Esc cancels
unfinished press without rollback of applied live changes. Decision A: loop-record deferred
(v1 = loop playback + punch); 5b guard implemented. Remaining phase 5: E8-5c punch-in/out
(recordingPunchInOut, looping=false on punch, split old clips at in/out + mute window, optional
auto-stop, concert/legacy refusals, UI + i18n + tests); E8-5d docs/acceptance/final dmg; manual
acceptance MANUAL_TEST_EPIC8.md [5] PENDING (owner; add 5b checks: band/handles/idle-active-
indicator, resize/move/Alt, create, click-toggle, right-click menu, markers in strip, scrub/
Shift/zoom/snap intact, short range, record refusal while looping + RU); no per-phase dmg.
Follow-ups (not blockers): review nits (m1-m3 from 5a; Alt-hover cursor on handle, marker on
boundary over handle, disabled cursor of marks); previous 5a follow-ups (pendingTakeFiles
hygiene; teardown at stopRecording on a playing transport). Queue: 5c -> 5d -> final
acceptance / optional dmg; phase 3 manual [3], phase 4 manual [4], phase 5 manual [5] pending
(owner); R7 acceptance — manual (owner); in-app Assistant — separate owner decision (NG12);
owner acceptance of the installed build (c167ee3d.../d0d09ea9...) per MANUAL_TEST_P2/P4/I18N
8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner acceptance; P5-2
remote/Linux/CI owner; cleanup candidates only on owner decision. Documents: STUDIO_SPEC.md
1.43.0 (delivery note Epic 8 phase 5b; changelog [1.43.0]), EPIC8_GAPS.md phase 5,
MANUAL_TEST_EPIC8.md [5], EPIC8_UX_SPEC.md status block, PLAN_STUDIO_LEVEL.md,
HANDOFF_MIX_MASTERING.md 7.41/1/11, HANDOFF_NEXT_SESSION.md, docs/README.md, USAGE.md/
USAGE_RU.md.
```

Earlier prompt (Epic 8 phase 5a, 2026-12-25):

```text
Repo: raw-radio-studio, main HEAD 116a4dd (merge: Epic 8 phase 5a — loop range/playback core
and record-pass safety (E8-5.1/safety); --no-ff --signoff; branch feat/e8-5a-loop-core from main
7b58035: 0bdd55c + review fix 6d69c9c; 8 files, +1825/-8; new src/studio/LoopRangeMath.h) +
current docs commit (local, not pushed). Earlier: merge e82514c (Epic 8 phase 4 remainder —
follow gate, seconds-grid snap, ruler zoom controls; 12 files, +1272/-46; src/ui/TimeGridSnap.h,
src/ui/TimelineRulerControls.h), merge 6a80bec (3b: 9949f5e; src/ui/InputMeterPairs.h), merge
678374a (3a: ab6ed79 + 05aaa7b; src/ui/RuntimeDiagnostics.h), docs e319528, merge R7 338ca03.
Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B, hdiutil verify
VALID), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B,
--version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain E8-3/E8-4/E8-5 or R7
(built before them); new dmg by owner decision; rollback $TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261224T165747Z/ = prior f52f156. Epic 8 phase 5a DELIVERED in
code (merge 116a4dd): Session loop API setLoopRange/clearLoopRange/getLoopRange/hasLoopRange/
setLoopEnabled/isLoopEnabled (range in Edit TRANSPORT state loopPoint1/2, persists, not undo;
looping playback flag; markAsChanged on actual change, no undo; guards: no session, recording/
record pass, concert RECORDING session, A/B measurement; enable without range refused "Set a
loop range first."; clear resets points and looping, idempotent; non-finite/outside refused;
open reset resets transient looping and recordingPunchInOut while keeping loop points; saved
loop beyond a shortened timeline not clamped, fresh setLoopRange clamps); LoopRangeMath.h (pure,
juce_core: ordered range, min 0.1 s, clamp [0, maxEnd], non-inverting resizeStart/resizeEnd,
clamped move, hitTest none/start/end/move, non-finite sanitising); record-pass safety Defects
1/2 (record() checks isRecording() after engine and rolls back mutes/gate/automation write/
modelTakeActive with canonical errors Engine_LoopNoRange/LoopRangeNotFinite/LoopRangeOutside/
LoopWhileRecording/LoopInConcertTake/RecordLoopTooShort/RecordLoopPunchConflict/RecordRefused +
RU via public describeEngineRecordRefusal(); pollModelRecording tears down on engine self-stop;
withRecordPassMutesLifted re-mutes only while recording; beginRecordPassMutes skips
pendingTakeFiles; loop does not affect WavExport). Decision A: v1 = loop playback + punch;
loop-record deferred (TE 3.5.0 probe: record() on looped transport gives 1 clip + hidden _take_
/dupes/<Deleted> — recovery risks). Review code-reviewer: round 1 changes requested (M1 dirty)
-> 6d69c9c (M1 dirty + minors); delta review APPROVE (5b sync). Gate 2 ASan on 6d69c9c: build 1492.21 s,
ctest 12/12, 557.05 s (integration 494.31 s); unit 307 / 275 906; targeted 13/13 (301), regress
41/41 (5266), 12/12 (280); Mac fast-set 3/3; --i18n OK; add_test=12. Remaining phase 5:
E8-5b loop band/gestures in the ruler (6 px band, 8x8 handles, Alt+drag move; must not break
scrub/Shift-export/marker/zoom controls) + guard/decision for record() while looping (no studio
gate now; self-stop tests use loop); E8-5c punch (UI recordingPunchInOut, looping=false on
punch, split old clips at in/out + mute window, optional auto-stop, concert/legacy refusals);
E8-5d docs/acceptance/final dmg; manual acceptance MANUAL_TEST_EPIC8.md [5] PENDING (owner);
no per-phase dmg. Follow-ups (not blockers): pendingTakeFiles hygiene; teardown at
stopRecording on a playing transport; guard for record while looping in 5b; -Wshadow nit (if
any); delta review 6d69c9c. Queue: phase 5b -> 5c -> 5d -> final acceptance / optional dmg;
phase 3 manual [3], phase 4 manual [4], phase 5 manual [5] pending (owner); R7 acceptance —
manual (owner); in-app Assistant — separate owner decision (NG12); owner acceptance of the
installed build (c167ee3d.../d0d09ea9...) per MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/
C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner acceptance; P5-2 remote/Linux/CI owner; cleanup
candidates only on owner decision. Documents: STUDIO_SPEC.md 1.42.0 (delivery note Epic 8
phase 5a; changelog [1.42.0]), EPIC8_GAPS.md phase 5, MANUAL_TEST_EPIC8.md [5],
EPIC8_UX_SPEC.md status block, PLAN_STUDIO_LEVEL.md, HANDOFF_MIX_MASTERING.md 7.40/1/11,
HANDOFF_NEXT_SESSION.md, docs/README.md.
```

Earlier prompt (Epic 8 phase 4, 2026-12-25):

```text
Repo: raw-radio-studio, main HEAD e82514c (merge: Epic 8 phase 4 remainder — follow gate,
seconds-grid snap, ruler zoom controls (E8-4.1/4.2a/4.2b/4.3); --no-ff --signoff; branch
feat/e8-4-timeline from main 7cc1c11: 0c521f6; 12 files, +1272/-46; new src/ui/TimeGridSnap.h,
src/ui/TimelineRulerControls.h) + current docs commit (local, not pushed). Earlier: merge 6a80bec
(merge: Epic 8 phase 3b — active input channels in stable L/R meter pairs (E8-3.4); branch
feat/e8-3b-input-meters from 678374a: 9949f5e; 4 files, +648/-51; new src/ui/InputMeterPairs.h);
merge 678374a (Epic 8 phase 3a — runtime diagnostics triad and 28 px status strip; branch
feat/e8-3a-runtime-diagnostics from e319528: ab6ed79 + review fix 05aaa7b; 11 files, +1463/-8;
new src/ui/RuntimeDiagnostics.h); docs e319528; merge R7 338ca03. Installed build
(a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B, hdiutil verify
VALID), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B,
--version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain E8-3/E8-4 or R7
(built before them); new dmg by owner decision; rollback $TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261224T165747Z/ = prior f52f156. Epic 8 phase 4 remainder
DELIVERED in code (merge e82514c): E8-4.1 — src/ui/TimelineViewState.h shouldFollowTransport(
isPlaying, isRecording, followFlag) + followPlayheadIfRolling(...); MainComponent::
refreshTimelineWindow uses the gate: follow only while playing/recording, a stopped seek/playhead
drag does not move the window, take-tracker unchanged. E8-4.2a — src/ui/TimeGridSnap.h (pure):
nearestGrid O(1) (floor(t/step+0.5+1e-9)*step from 0; half tie up), steps 0.1/0.25/1 (default
0.25, enabled=false), snapTime(candidate, gridStep, edges, threshold) (grid quantises when
enabled; an edge within threshold wins if closer/equal, tie->edge; edges tie->earlier time; grid
off = historical edge-snap), hairlinesReadable(px/s, step, minSpacingPx=6), stepFromSetting strictly
"0.1"/"0.25"/"1" (off/garbage->0.25), stepForSetting. E8-4.2b — persist ui.timeSnapEnabled=false,
ui.timeSnapSeconds=0.25 (validated on read; persistTimeSnap + persistUiState); snapEdgesFor no
longer generates every whole second O(length) — clip edges + 0 + playhead; move/trim snapTime,
split nearestGrid (grid only; raw playhead at a clip edge); Alt bypasses everything; hairline
grid in paint over trackLaneArea (alpha 0.55 brand::border) when hairlinesReadable, hidden only
during Alt-drag; snap chip in the ruler Snap off/0.1/0.25/1 (left click cycles, right click menu,
status on change); 16 Timeline_* keys EN/RU (+unit budgets). E8-4.3 — src/ui/
TimelineRulerControls.h: [-] 24x20, [Fit] 32x20, [+] 24x20 + snap chip 76x20 in the ruler right
cluster (gaps 4/8/8, inset 8; chip dropped on a narrow ruler; cluster valid from 104 px);
paint/hover/disabled/tooltips/hit-test; control clicks never seek/scrub/select; disabled button
consumes the click with no callback; right click on chip -> menu; TimelineViewState:
zoomButtonStep=1.25, fitSpanSeconds (floor 10 s / cap 6 h), maxSpanSeconds = min(6h,
1.05xsession), canZoomIn/Out, isFitView, pixelsPerSecond; shared zoomTimelineBy/timelineZoomIn/Out/
timelineFit; pushTimelineControls from refreshTimelineWindow; zoom anchor = playhead if in window
else centre; keyboard Cmd/Ctrl+wheel, +/-, F/Home, Z kept; Fit of a 56-min session works.
Deviations from EPIC8_UX_SPEC.md §7: no 4-400 px/s clamp (R3 span model kept; min span 1 s ~
1000 px/s; max min(6h, 1.05xsession); on Fit [-] still active to 1.05x length, [+] stops at 1 s);
hairline readability 6 px (spec 8); alpha 0.55 (spec @60%); split grid-only; button step 1.25x vs
keyboard 1.5x; zoom anchor playhead/centre; ruler cluster overlaps edge ticks/markers; grid
painted over clips; with timeSnapEnabled=false (default) the previous whole-second snap is gone
(edges/0/playhead only; 1 s explicit only). Review code-reviewer: approve with comments (no
blockers/majors). Gate 2 ASan (105, incremental) on 0c521f6: build 1451 s, ctest 12/12, 537.07 s
(unit 8.53 s, integration 478.34 s); targeted ASan timeline*,clip snap*,Epic 4 clip editing* —
unit 15/21 (431), integration 5/111. Numbers: Mac fast-set 3/3; --i18n OK; add_test=12; unit
304 / 273 813 (105; Mac 273 800); targeted integration timeline*,Epic 4 clip editing*,clip
edits:* 6/6 (167); automation:*,markup:*,timeline seek* 66/66 (2894); targeted unit 8/134;
integration timeline: ruler zoom buttons... 1/16. Phase 4 status: code complete; manual
acceptance MANUAL_TEST_EPIC8.md [4] PENDING with the owner; no per-phase dmg. Follow-ups (not
blockers): cluster-gap clicks fall through to scrub/seek (consume without callback); hairlines
over name-overlay; disabled look/hover when !isEnabled(); tr() in Timeline::paint per frame
(cache); unused pixelsPerSecond helper; test gaps (snapTime negative/NaN/edge boundary, chip
cycle/persist, Alt-drag hairline hide, follow integration); manual visual pending. Queue: Epic 8
phase 5 (E8-5.0 mandatory probe of Tracktion 3.5 loop/punch semantics -> E8-5.1 loop-range + loop
playback -> 5.2 loop band/gestures -> 5.3 loop-record -> 5.4 punch-in/out -> 5.5 guards/i18n/
acceptance; model-driven only, concert/legacy refused; loop gesture only in the 6 px band) ->
final acceptance / optional dmg; phase 3 manual [3] and phase 4 manual [4] pending (owner); R7
acceptance — manual (owner); in-app Assistant — separate owner decision (NG12); owner acceptance
of the installed build (c167ee3d.../d0d09ea9...) per MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/
C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner acceptance; P5-2 remote/Linux/CI owner; cleanup
candidates only on owner decision. Documents: STUDIO_SPEC.md 1.41.0 (delivery note Epic 8 phase
4; changelog [1.41.0]), EPIC8_GAPS.md phase 4, MANUAL_TEST_EPIC8.md [4], EPIC8_UX_SPEC.md
status block + §7 note, PLAN_STUDIO_LEVEL.md, HANDOFF_MIX_MASTERING.md 7.39/1/11,
HANDOFF_NEXT_SESSION.md, docs/README.md, USAGE.md/USAGE_RU.md.
```

Earlier prompt (Epic 8 phase 3, 2026-12-25):

```text
Repo: raw-radio-studio, main HEAD 6a80bec (merge: Epic 8 phase 3b — active input channels in
stable L/R meter pairs (E8-3.4); --no-ff --signoff; branch feat/e8-3b-input-meters from 678374a:
9949f5e; 4 files, +648/-51; new src/ui/InputMeterPairs.h) + current docs commit (local, not
pushed). Earlier: merge 678374a (merge: Epic 8 phase 3a — runtime diagnostics triad and 28 px
status strip (E8-3.1/3.2/3.3); branch feat/e8-3a-runtime-diagnostics from e319528: ab6ed79 +
review fix 05aaa7b; 11 files, +1463/-8; new src/ui/RuntimeDiagnostics.h); docs e319528; merge R7
338ca03. Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B, hdiutil verify
VALID), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B,
--version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain E8-3a/3b or R7
(built before them); new dmg by owner decision; rollback $TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261224T165747Z/ = prior f52f156. Epic 8 phase 3 (3a/3b)
DELIVERED in code (merges 678374a / 6a80bec): E8-3a — src/ui/RuntimeDiagnostics.h (pure model:
CPU thresholds on quantised int <70 ok / 70-90 warn / >90 overload, 69.6->70 warn, 90.2->90 warn,
90.6->91 overload; XRUN 0 / 1-9 / >=10 in a 2 s activity window, monotonic getMillisecondCounterHiRes,
re-baseline off->on / counter decrease / device change, overflow cap 9999; offline != 0 -> "--";
xrunAvailable=false -> "--"; overload blink 1 Hz 50%; LAT/CPU/XRUN formatting; worstCase
9999.9/100/9999), AudioEngine::getCpuUsagePercent() (Tracktion DeviceManager::getCpuUsage()*100,
clamp 0..100, 0 without device) and AudioEngine::getXRunCount() (getCurrentAudioDevice() ->
isOpen() -> device->getXRunCount(); CoreAudio getNumOverloads / ALSA; no Tracktion patch; <0 / no
device -> -1; pure diagnostics::xrunReading(deviceOpen, raw)); message-thread poll 30 Hz, diagState
synced each tick, early-out by displayed values; audio callback untouched. UI: status strip 28 px
(was 22) message | triad LAT/XRUN/CPU | compact meter, 1 px separators inset 8, minMessageWidth
140, narrow-window drop order (meter reserved first from the right; triad dropped first, then
meter); tooltips <= 360 px EN/RU, work during export before anyExportBusy(); export dims to 60%;
compact meter stereo L/R 2x6x16 or mono "Mono", 0 active/offline "--"; 9 i18n keys Diag_* (EN
ASCII, RU; "--" instead of em-dash and " | " instead of middle-dot due to ASCII guard). E8-3b —
src/ui/InputMeterPairs.h (active = enabled + (track-bound || armed) within activeChannelCount,
fallback to enabledInputs() when nothing in use; fixed hardware pairs 1+2, 3+4, ...; id=(h-1)/2,
slot=h-1; both active -> stereo L/R, one -> mono, inactive hidden; stable ids/order; pairCaption
"15/16"/"14"; XR18 14/15/16 -> mono 14 + stereo 15/16), MeterPanel IN on pairs (stereo group +
L/R via session.peekInputMeter(slot), mono + "Mono", 0/offline quiet "--"; MASTER/MeterPanelSource::
decide/getPreferredWidth/collapse/ballistics unchanged; legacy fallback kept; no new i18n keys).
Review code-reviewer: 3a 1st round changes requested (M1 CPU from raw float / stale diagState;
M2 XRUN not wired despite getXRunCount(); minors m1-m10) -> 05aaa7b -> delta approve with
comments; 3b approve with comments (no blockers/majors). Gate 2 ASan (105): 05aaa7b build 1477 s,
ctest 12/12, 538.47 s; 9949f5e build 1473 s, ctest 12/12, 533.89 s (unit 7.53 s, integration
476.21 s). Numbers: Mac fast-set 3/3; --i18n OK; add_test=12; unit Mac 293 / 273 037, 105 293 /
273 050 (3a), 296 / 273 162 (3b; input meters* 3/112); runtime diagnostics* 8/8 (384); 105
integration targeted 1/15 and compact meters*,master meter*,runtime diagnostics* 3/3 (88) (3a),
4/4 (95) + 5/5 (107) (3b); targeted ASan unit 11/496, integration 4/95. Phase 3 status: code
delivered; manual acceptance MANUAL_TEST_EPIC8.md [3] (28 px visual/tooltips/micro-meter,
MeterPanel IN: XR18 18 ch / 9 pairs, mono device, offline "--", 0->1->2, MASTER<->IN, collapsed;
live XRUN under load) PENDING with the owner; no per-phase dmg. Follow-ups (not blockers):
README wording (live xrun pending manual); stray blank line; status docs/spec em-dash vs "--";
inputSlotsForHardware stale/test-only; "==" ignores peak/rms; fallback on all-disabled; pair
rebuild at 30 Hz in MASTER/collapsed; out-of-range helper tests; MeterPanel manual hook. Queue:
Epic 8 phase 4 remainder (E8-4.1 follow-gate, E8-4.2a/b seconds-snap, E8-4.3 zoom buttons/
verification) -> phase 5 (probe Tracktion loop/punch -> loop-range/playback -> loop-record/
punch-in/out) -> final acceptance / optional dmg; R7 acceptance — manual (owner); in-app
Assistant — separate owner decision (NG12); owner acceptance of the installed build
(c167ee3d.../d0d09ea9...) per MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/FX_WINDOWS;
P5-1/P5-2/P5-4 owner acceptance; P5-2 remote/Linux/CI owner; cleanup candidates only on owner
decision. Documents: STUDIO_SPEC.md 1.40.0 (delivery note Epic 8 phase 3a/3b; changelog [1.40.0]),
EPIC8_GAPS.md phase 3, MANUAL_TEST_EPIC8.md [3], EPIC8_UX_SPEC.md status block, PLAN_STUDIO_LEVEL.md,
HANDOFF_MIX_MASTERING.md 7.38/1/11, HANDOFF_NEXT_SESSION.md, docs/README.md, root README.md.
```

Earlier prompt (R7 mentor v1, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD 338ca03 (merge: R7 mentor v1 — context export, opencode
skill/agent, verifier (FR-MM-16, NG12); --no-ff --signoff; branch feat/r7-mentor from main
2a525b6: 5d190fd + review fix 130db15 -> merged 338ca03; 17 files, +3445/-4) + current docs commit
(local, not pushed). Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B, hdiutil verify
VALID), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B,
--version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain R7 (built before it);
new dmg by owner decision; rollback $TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261224T165747Z/ = prior f52f156. R7 mentor v1 DELIVERED in code
(merge 338ca03): R7-1 studio/mentor/context.json export (schema v1: schemaVersion/generatedAt UTC
Z/tool/session{slug,name,root:".",editFile,studioDir,sampleRate,channels,editLengthSeconds,
source}/tracks[] (index,name,role?,gainDb -100..12, pan, muted, linkedGroup?, plugins[] builtin
{kind,builtin,name,enabled,params} / external {kind,format,vendor,name,enabled,missing} — no
state/base64, clipsCount; return tracks excluded)/buses[]/sends[]/master{gainDb,plugins[],
masteringTargets} dither=false/regions[] (+hasScene)/markers[]/metrics[] (only measured from
studio/Renders/**/*.report.json, no LRA)/warnings[] (absolute paths scrubbed to <path>, root ->
.)/guide{path:"docs/MIXING_GUIDE.md",sha256} = 840f92b4bd7da6944abbb346353d0ef40ba913370bdc5918bfc81500451bc0c9;
canonical plain code-point order, warnings exact-dedupe; repeat byte-identical except generatedAt;
MentorContext.h, MentorContextExport.{h,cpp}, ExportCli.h, src/main.cpp, CMakeLists.txt:
--open-project <dir> --export-context [<file>] default <root>/studio/mentor/context.json; read-only
persist=false; atomic write; conflicts with --verify/--apply-mix/render flags/early headless flags
(--version, --list-devices, --list-plugins, --measure, --selftest-*, --record-session,
--rebuild-from-record, --bench-project) -> exit 2 before --version; destinations in raw/,
audiofiles/, record.json, journal.jsonl, report/ -> exit 2; write error -> exit 1 with old file
intact; compile-time RAW_RADIO_STUDIO_GUIDE_SHA256 via file(SHA256 docs/MIXING_GUIDE.md), no
absolute docs path in the binary). R7-2 mentor/opencode (opencode v2): skills/studio-mentor/
SKILL.md, agents/studio-mentor.md (read-only permissions deny edit/shell/execute/subagent/webfetch/
websearch/read .env*/ *.env*, no model), README.md (v2 paths, copy/symlink into .opencode/ or
~/.config/opencode, placeholder http://<ollama-host>:11434, ollama list / ollama pull <model>, no
real addresses/models/secrets); .gitignore adds .opencode/, __pycache__/, *.pyc. R7-3
scripts/check-mentor-context.py (stdlib, no network; schema/types/ranges -100..12/code-point
order/duplicates/forbidden keys and values incl. state/base64/KEY/TOKEN/PASSWORD, ftp/ws/wss/s3/
file://, private/loopback IPv4/IPv6, absolute and Windows paths; guide.sha256 empty only with a
guide warning; token in a track name is not a false positive) — 21 unittest; mentor/acceptance/
{README.md 5 cases A1-A5 pending, sample-context.json, test_verifier.py}; tests/
check_open_project_verify.py adds check_mentor_context (fresh/repeat/custom/write-fail/raw-guard/
early-flag/buses+sends+verifier/compiled guide hash). Review code-reviewer: 1st round changes
requested (M1 canonical ordering compareNatural+ignore-case vs Python code-point — Bus 2/Bus 10,
Song 2/Song 10, mixed-case warnings; M2 verifier -60..12 vs engine -100 mute-detent; M3 guide.sha256
empty for installed build / absolute docs path in binary + sample sha of empty string; minors:
headless flag conflicts, scrub all absolute paths, verifier patterns, buses/sends/return/warnings
tests, deny execute/.env* + .opencode/ gitignore, README v2 paths, CLI errors) -> 130db15 ->
delta approve with comments (no blockers/majors). Gate 2 ASan on 130db15 (105, incremental):
build 1637 s, ctest 12/12, 539.44 s (unit 11.49 s, integration 477.93 s); targeted ASan
mentor context*,concert session:* 12/12 (310). Numbers: Mac fast-set 3/3; unit Mac 285 / 272 291,
105 285 / 272 304; targeted mentor context*,export CLI* 4/235; integration 105 mentor
context*,concert session:* 12/12 (310); test_verifier.py 21 tests OK; CLI check_mentor_context
Mac+105 rc 0; --i18n OK; add_test=12. Decisions: v1 = R7 out-of-app; in-app Assistant/--agent —
separate owner decision (NG12 amendment); JUCE_USE_CURL=0; on 105 qwen2.5vl:7b lacks tool-calling
— model/endpoint outside the repo, owner chooses; manual run of 5 acceptance cases A1-A5 with a
real Ollama/tool-calling model PENDING (MANUAL_TEST_AGENT.md). Follow-ups (not blockers):
CMAKE_CONFIGURE_DEPENDS for docs/MIXING_GUIDE.md; tighten scrubAbsolutePaths (boundary-aware root,
spaces in paths, lowercase Windows drives); extend isSessionSourcePath with session.json,
studio/session.tracktionedit, studio/notes.json (and optionally mix/, master/, delivery/) or
document; verifier /usr,/srv,/data; comments ("refused before opening"); symlink-guard; 5
acceptance with a real model. Earlier: R7 agent plan (EPIC9_GAPS 5.7) -> now delivered. Documents:
STUDIO_SPEC.md 1.39.0 (delivery note R7; FR-MM-16 partial; changelog [1.39.0]), new
MANUAL_TEST_AGENT.md, EPIC9_GAPS.md 5.7, PLAN_STUDIO_LEVEL.md 5.7/6/7, HANDOFF_MIX_MASTERING.md
7.37/1/8/11, HANDOFF_NEXT_SESSION.md, USAGE_RU.md/USAGE.md section 20, docs/README.md. Queue:
Epic 8 phase 3 -> phase 4 (rest) -> phase 5 (plans ready; no per-phase dmg); R7 acceptance —
manual (owner); in-app Assistant — separate owner decision (NG12); owner acceptance of the
installed build (c167ee3d.../d0d09ea9..., installed, awaiting owner acceptance) per
MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner
acceptance; P5-2 remote/Linux/CI owner; cleanup candidates only on owner decision.
```

Earlier prompt (R7 agent plan, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD a1dbdf4 (docs: record P0.5b engine error localisation and
update I18N checklist; code a922bbe) + docs commits 9dc75ca (docs: record P5-1 on-site, P5-2
plugin repo, R audit and new dmg install) and the current one (docs: Epic 8 status sync (E8-0.1)
and manual checklist skeleton; local, not pushed). Installed build is NEW (a1dbdf4/a922bbe):
dmg c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B, hdiutil
verify VALID), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6
(33 118 144 B, --version 0.1.3, GUI not launched, quarantine removed, atomic swap; old GUI PID
38724 kept old inode on 8 WAVs of concert-19-12-2026-full, not killed — restart manually to pick
up) — installed, awaiting owner acceptance (includes P2-2a-2e, P4-1-4, P2-1e, P0.5b, P5-3.1,
dedup; rollback $TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/
= prior f52f156 binary 51fd6e04...). Manual acceptance pending: MANUAL_TEST_P2.md ([1a-1e],
[2-2a-2e]), MANUAL_TEST_P4.md ([4-1]-[4-4]), MANUAL_TEST_I18N.md section 8 (P0.5b),
MANUAL_TEST_P5.md [5-3], MANUAL_TEST_CONCERT_PREP.md/C4/P1/C3/FX_WINDOWS. P5-1 on-site (105 +
macOS scan, 2026-12-24; scratch $HOME removed, studio tree unchanged): HOSTED_FORMATS LV2, VST3,
outOfProcess=1, scan found=447 warnings=0; x42-dpl v0.7.3 (URI http://gareus.org/oss/lv2/dpl#stereo,
version 1548.0, 2in/2out; dpl#mono 1in/1out): master chain + plain render OK, threshold -1 TP ON
-> TP -0.981 dBTP (TP OFF +2.103), threshold -3 TP ON -> -2.981, state base 459 B (460 B at
-3), dpl:mono 455 B, recipe JSON 1133 B (b64 612 -> 459), reopen + recipe identical, monoSum on
L=R: monoSumIntegratedLufs == integratedLufs, monoSumTruePeakDb == truePeakDb, deltaStereoMonoLu
= 0.000; LSP 1.2.38 (official GitHub lsp-plugins-1.2.38-Linux-x86_64.7z, 39 013 963 B, sha256
ec42b59eae3fb5c8794c4fcc4ffbc3470e61cfa438f1988b71ace350ff1c0f1d; only LV2/lsp-plugins.lv2 into
isolated $HOME/.lv2; scan found=470, duplicate-URI warning alongside apt): version 0.39, 35
params (Oversampling scalePoint 21 True Peak/16 bit, 22 True Peak/24 bit), state base 2183 B
(edited 2190/2191), recipe 3409 B (b64 2912 -> 2183), render (th=0.891251=-1 dB, alr=0, boost=0,
lookahead 5 ms): ovs=0 -> LUFS 5.152, TP +2.010, SP -1.000; ovs=22 -> LUFS 1.746, TP -1.000
dBTP, SP -4.010; caveat boost=1 (default) shifts ceiling to 0 dBFS (th=-1, boost=1 -> TP 0.000)
— use boost=0; install 1.2.38 INSTEAD of apt 1.2.14; macOS scan only: x42-limiter-v0.7.3.pkg
(4.0 MB), dpl.dylib universal, temporarily in ~/Library/Audio/Plug-Ins/LV2/dpl.lv2 (removed),
--list-plugins sees dpl Mono/Stereo (44 plugins, 42 without), lilv noise in stderr. Candidates
NOT approved; pending: LV2 editor/GUI scan/insert, ffmpeg ebur128 cross-check (no ffmpeg on 105
— engine measureFile used), end-to-end -13.5 LUFS with external limiter, LSP mac, live audio
callback. P5-2 own plugin: separate LOCAL repo /Users/mac/projects/raw_radio/raw-radio-studio-stereo
(branch main, commit 543f279, DCO, 23 files; NO remote/push/tag — owner; assumed name
raw-radio/raw-radio-studio-stereo; AGPLv3, JUCE 9.0.3 gitlink pin
be29c81492b6151c8ea8d14c840e1311963b3a83, CMake >= 3.22; targets RawRadioStereoSpread, _VST3, _AU,
rrs_stereo_tests; src/dsp/StereoSpreadDsp.{h,cpp}, StereoSpreadParameters.h, src/plugin/
PluginProcessor.{h,cpp}, PluginEditor.{h,cpp}, tests do (doctest)). Params (stable IDs): width 0..2
default 1; delay 0..30 ms default 0; decay 0..0.95 default 0; mono_compatibility 0..1 default 0
(at 1 width>1 clamps to 1 + side HPF to 120 Hz); mix 0..1 default 1; low_cut 0..500 Hz default 0;
bypass. Mono-safe M/S: M unchanged, L'=M+S', R'=M-S'; bypass/mix=0/default static bit-exact;
width=0 centered mono; mono input passthrough. macOS arm64 build: rrs_stereo_tests 16 cases /
119 329 assertions passed, ctest 1/1; RAW Radio Stereo Spread.vst3 ~9.9 MB and .component (AU,
auval id aufx/Rrst/Rraw, ~9.6 MB); ad-hoc signed, not notarised; Linux x86_64 and CI NOT run;
risks: delay/decay/low_cut change per block (width/mix/mono_compatibility smoothed ~20 ms), decay
is normalised side feedback, mono_compatibility changes HPF frequency without smoothing; manual
host check pending; never bundled (NFR-L-5). Package R — read-only audit of ~/concerts
(2026-12-24): reclaim NOT needed — all 125 .wav (26 sessions) over-allocation max 3 590 B/file,
total 218 014 B (~213 KiB; APFS rounding), no GiB tails; concert-19-12-2026 (pre-hotfix) already
released at Stop/finalize; cm record verify OK (Python concert-master/.venv/bin/cm on temporary
APFS clones in $TMPDIR, removed): concert-19-12-2026 (13ch, 1:42:15) OK, concert-19-12-2026-full
(10ch, 3:18:43.94) OK, all 21 rap-061226-* OK; concert-2026-12-12 and lissa-day-041226 existing
report/record-check.json ok; WAV content sha256 not recomputed; cm-record not in PATH; ~/concerts
unchanged (mtime 2026-12-20 17:16:17). Disk 2026-12-24: /System/Volumes/Data Used 271Gi, Avail
164Gi; ~/concerts 49G: concert-2026-12-12 18.888 GiB (do not touch), concert-19-12-2026-full
15.991 GiB (do not touch; open in GUI PID 38724), concert-19-12-2026 10.714 GiB (candidate),
lissa-day-041226 1.796 GiB (candidate), rap-061226-* 1.508 GiB (candidate), _acceptance 92K (keep),
_trash 0. Cleanup candidates (NOT deleted; owner decision): concert-19-12-2026 + rap-061226-* =
12.22 GiB; + lissa-day-041226 = 14.02 GiB; do not use glob concert-19-12-2026*; status R: reclaim
no-op/closed by fact; cleanup pending owner. Epic 8 status sync E8-0.1 (EPIC8_GAPS.md,
EPIC8_UX_SPEC.md, new MANUAL_TEST_EPIC8.md skeleton): 1a/1b delivered; phase 2 delivered 3c710cc,
a0b4dfd, d0359a4; input routing & recording semantics delivered 871e6c1..f1a3180, a0b4dfd,
d0359a4 (deferred shared-span trim/engine-switch); phase 4 partial via Epic 9 R3-5 d91b3b2
(TimelineViewState, zoom/pan/fit/follow, persist ui.timelineView; remaining seconds-snap
off/0.1/0.25/1 + grid/indicator, follow only while playing/recording, [-][Fit][+], range check);
phase 3 and phase 5 NOT started; orchestrator defaults: XRUN —/unavailable (LAT+CPU now, no
Tracktion patch), compact meter in status line + channel pairs in MeterPanel, loop gesture only
in 6 px band, loop/punch model-driven only (concert/legacy refused), no per-phase dmg; plans
E8-3.x/E8-4.x/E8-5.x. R7 agent plan (EPIC9_GAPS.md 5.7): v1 = R7 (studio/mentor/context.json
export + opencode skill/agent + 5 acceptance cases); in-app Assistant — separate owner decision
(NG12 amendment); JUCE_USE_CURL=0; on 105 qwen2.5vl:7b has no tool-calling — owner chooses model;
status R7 plan ready, implementation pending. Documents: STUDIO_SPEC.md 1.38.0 (delivery note;
FR-MM-15/FR-MM-17 partial; FR-MM-16 plan; changelog [1.38.0]), PLUGIN_SET.md sections 4/4.5,
MIXING_GUIDE.md 6.1/8.3/8.4, MANUAL_TEST_P5.md [5-1]/[5-2]/[5-3], EPIC9_GAPS.md 5.6/5.7,
HANDOFF_MIX_MASTERING.md 7.35/7.36/1/8/11, HANDOFF_NEXT_SESSION.md, docs/README.md. Queue:
R7-1 -> Epic 8 phase 3 -> phase 4 (rest) -> phase 5 (plans ready; no per-phase dmg); owner
acceptance of the installed build (c167ee3d.../d0d09ea9..., installed, awaiting owner acceptance)
per MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner
acceptance; P5-2 remote/Linux/CD owner; cleanup candidates only on owner decision.
```

Earlier prompt (P0.5b, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD a922bbe (merge: P0.5b-3 engine error localisation — residual
coverage, argument dictionary and device/open/recipe/concert surfaces; --no-ff --signoff; branch
feat/p0-5b-engine-rest from 5c937d1: e78bde0 + review fix 2af7021 -> merged a922bbe; 14 files,
+1354/-29) + current docs commit (local, not pushed). P0.5b (1/2/3) DELIVERED in code: P0.5b-1
bcf2837 (feat/p0-5b-engine-i18n from main 1dc1682: 17c2f65), P0.5b-2 5c937d1
(feat/p0-5b-engine-coverage from bcf2837: 8434a64; 17 files, +1202/-85), P0.5b-3 a922bbe. Review
code-reviewer approve with comments on each (3: m1 {limit} bug, m2 {scope}, m3 guard, m4
grammar, m5 cache, m6 tests; 2af7021 closed m1/m2/m4/m6; m3/m5 follow-ups). ASan gates (105,
incremental): 17c2f65 build 1394 s ctest 12/12 526.00 s; 8434a64 build 1386 s ctest 12/12
526.64 s (targeted ui engine text*,ui text* 16/98062; engine status i18n*,automation:* 43/2329);
2af7021 build 1403 s ctest 12/12 531.32 s (integration 476.40 s; targeted ASan ui engine
text*,ui text* 17/17 (141422), integration engine status i18n* 1/1 (98)). Numbers (Release, 105):
unit 282 / 272100; integration engine status i18n: UI surfaces localise engine errors under RU
and stay canonical under EN 1/1 (98); targeted 63/63 (2543); Mac fast-set 3/3; --i18n OK;
add_test=12. Delivered (architecture (b)): src/studio stays canonical EN (lastError/out-error/
warnings); UI localises at display time via src/ui/EngineStatusText.{h,cpp}
(localizeEngineMessage/localizeEngineMessages/sessionStatusText; inline sessionStatusText(Session)
in SessionStatusText.h, sessionRefusalText alias, isConcertChannelLockRefusal by EN) through 395
Engine_* keys in the UiText catalog (RRS_ENGINE_TEXT_KEYS first in RRS_UI_TEXT_KEYS; total 1347 =
952 + 395; EN table = verbatim engine strings, RU in UiTranslationsRu.cpp, fallback EN, EN mode
no-op); wiring in MainComponent, FxPanel, MarkerListPanel, MixerPanel, InputsTracksPanel,
PluginBrowser, RoutingPanel, AbReferenceUiModel, MasteringSettingsDialog, DevicePanel,
ConcertRecordDialog, MixFileModel.h, PluginTransferUiModel.h; classifiers compare EN before
localisation; lastError/out-error/RenderReport JSON/CLI/logs EN; RU argument dictionary
localizeEngineArgument/russianEngineArgument ({parameter}/{label} volume/pan, {action} 23/23,
{owner}, {inputs}, {limit} incl. 1..9 min, {scope}), where: reason + idempotency guard (non-ASCII
prefix not touched), warning:/error: prefixes -> предупреждение:/ошибка:, recursion only
{error}/{reason} depth <= 3; applyPlaceholders single-pass; check_ui_ascii.py expands nested key
macros; EngineStatusText.cpp in CMake app/unit/integration; Cancelled -> Отменено by EN
classification. NOT translated: CLI, JSON report (measureError/warnings/ok:false), logs/diagnostics,
undo names, raw Tracktion/JUCE/ALSA/plugin texts, technical codes/paths/names; uncovered ~190
MixRecipe reasons (composite (skipped) -> EN fallback); rollback incomplete:/unknown restore
error; recorder log lines/composite xrun warning; where-prefix with Cyrillic. Manual acceptance
per MANUAL_TEST_I18N.md §8 — pending with owner (requires build from main a922bbe+; installed
f52f156 unchanged; new dmg by owner decision). Spec 1.37.0 (delivery note; FR/NFR unchanged).
Follow-ups (not blockers): m3 explicit already-localised flag; m5 template cache/index (395 keys
/ 164 templates; message-thread, not in paint); engine EN-string constants + catalog auto-check;
dictionary for new {action}/{limit}/{inputs}; remaining recipe reasons; Device/HUD/
ConcertRecordDialog RU visuals; old RU terms. P2-1 (1a-1e) and P4 (P4-1..P4-4) fully delivered in
code; P5-3.1 mono-check measurement delivered 3f0acce (FR-MM-17 partial); P5-0 docs delivered.
Next: P5-1 on-site verification/choice of candidates (PLUGIN_SET.md §4; state <= 2 MiB, scan/load,
render -13.5/TP, mono; identities confirmed on 105: x42-dpl mono/stereo, LSP Limiter mono/stereo,
LSP 1.2.14 apt) + P5-3.4 guide/examples -> P5-2 own plugin (separate repo) -> package R -> agent;
owner acceptance P0.5b/P2/P4/[5-3]; macOS runner fix separate line. Details: EPIC9_GAPS
§5.4z11/§5.5/§5.6; HANDOFF_MIX_MASTERING §7.34/§1; PLAN_STUDIO_LEVEL §1.5b/§5.5; MANUAL_TEST_I18N
§8; STUDIO_SPEC 1.37.0; PLUGIN_SET.md §4.
```

Earlier prompt (P5-3.1, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD 3f0acce (merge: P5-3.1 mono-check measurement — folded mono
meter fields in --measure and report (FR-MM-17, NG9); branch feat/p5-3-mono-check from main
45054a5 (P5-0 docs): 51962f8 + 3284b4c -> merged 3f0acce; --no-ff --signoff; 8 files, +362/-1;
new src/studio/MonoSum.h; review code-reviewer approve with comments on 3284b4c: no
blockers/majors; F1 doc desync MONO_CHECK.md §2/§3/§4/§5/§7 (described a 1-channel meter, code
is 2-channel dual-mono) -> closed by the current docs commit; m1 no CLI --measure auto-test;
m2 monoBuffer allocated for a mono file too; ASan gate on 3284b4c (105, incremental): build
1366 s, ctest 12/12, 527.53 s (integration 473.45 s, unit 7.43 s), targeted ASan mono check:*,
mastering render*, WavExport*, render report*, region export*, stems export*, A/B reference:*
41/5376; Release numbers (105): unit 272 / 193 325 (Mac 272 / 193 312), targeted 41 (5374),
Mac fast-set 3/3, --i18n OK, add_test=12; regress 41/5374) + current docs commit (local, not
pushed: docs: record P5-3.1 mono-check delivery and sync MONO_CHECK contract). P5-3.1 delivered
(FR-MM-17 partial: mono-check measurement done; stereo-spread tooling pending P5-1 on-site
external plugin, P5-2 own plugin, P5-3.4 guide/examples MIXING_GUIDE §6.1). What landed:
MonoSum.h (foldGain = 0.5f, foldSample(L,R) = 0.5*(L+R), foldStereoToMono,
computeDeltaStereoMonoLu — non-finite -> 0); WavFileMeasurements (Measurements) additive
monoSumIntegratedLufs, monoSumTruePeakDb, deltaStereoMonoLu (= monoSumIntegratedLufs -
integratedLufs); measureFileControlled (common path for --measure and the background report
measurement): one streaming pass (blockSize = 16384, no full-file load), a SECOND 2-channel
te::LoudnessMeter on the folded mono mono = 0.5*(L+R) DUPLICATED to L and R (dual-mono so
BS.1770 sums channels like the stereo file's meter: correlated L=R -> delta 0, wide ~ -3 LU,
anti-phase collapses); mono file — no second meter, fields copied from integratedLufs/
truePeakDb, delta = 0; >2 channels — only the first L/R folded (the existing stereo
integratedLufs still counts all channels); monoSumTruePeakDb — TP of the folded signal
(duplication does not change TP); existing fields/valid/error/cancel untouched; NG9 — engine
LoudnessMeter only; RenderReport writes the same 3 fields into measured additively
(measureError -> measured:null, ok:false, no new keys); main.cpp --measure JSON prints the 3
fields additively (no per-field --help, usage header comment only). Tests: unit mono check:
fold-down arithmetic and stereo/mono delta (17), render report:* (81, incl. failure with no
new keys); integration mono check: engine meter on folded mono and delta contract (real WAVs +
engine meter: correlated, anti-phase, wide, mono, 4-channel, silence, missing file),
mastering render:* extended. Facts (48 kHz/24-bit, 1.5 s, amplitude 0.5): correlated L=R
(440 Hz) -> delta = 0.0, monoSumIntegratedLufs = -6.7036, monoSumTruePeakDb = -6.0206; wide
(L 440 / R 660) -> delta = -3.0104, monoSum = -9.6367 (stereo -6.6263), TP -6.439; anti-phase
-> -100 floor, delta = -93.2964; mono file -> delta = 0.0; hard-panned stereo -> delta ~
-3.01 LU; 4 channels -> independent of ch3/ch4; silence -> -100/-100, delta = 0; missing file
-> invalid (as before). Docs synced (F1): MONO_CHECK.md (dual-mono contract §2/§3/§4/§5/§7),
MANUAL_TEST_P5.md (§4 [5-3] filled, fact block, limitations), MIXING_GUIDE.md §6.1/§10.2,
USAGE_RU.md/USAGE.md, PLAN_STUDIO_LEVEL.md §5.5, EPIC9_GAPS.md §5.6, HANDOFF_MIX_MASTERING.md
§1/§7.33/§11, HANDOFF_NEXT_SESSION.md, STUDIO_SPEC.md 1.36.0 (delivery note P5-3.1, FR-MM-17
partial, changelog [1.36.0]), docs/README.md. Follow-ups (not blockers): m1 CLI --measure
auto-test/smoke; m2 no monoBuffer for a mono file; P5-1 on-site external plugins; P5-2 own
plugin; P5-3.4 guide/examples; manual acceptance [5-3] on a new build. P2-1 (1a-1e) and P4
(P4-1..P4-4) fully delivered in code; manual acceptance of P2/P4 on installed build f52f156
pending with owner; new dmg by owner decision (installed build unchanged). Spec 1.36.0. Next:
P5-1 on-site verification and choice of candidates (state <= 2 MiB, scan/load, render
-13.5/TP, mono) + P5-3.4 guide/examples -> P5-2 own plugin (separate repo) -> P0.5b -> package
R -> agent; owner acceptance P2/P4/[5-3]; macOS runner fix separate line. Details:
EPIC9_GAPS §5.5/§5.6; HANDOFF_MIX_MASTERING §7.32/§7.33; PLAN_STUDIO_LEVEL §3/§5.5;
MONO_CHECK.md; MANUAL_TEST_P5.md; PLUGIN_SET.md.
```

Earlier prompt (P5-0 docs, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD dd7ec50 (docs: FR-MM-15 curated candidates and LV2 default
fact) + current P5-0 docs commit (local, not pushed: docs: P5-0 — ADR 0006, mono-check spec and
P5 manual skeleton). P5-0 docs delivered (docs-only, no code): docs/adr/0006-stereo-spread-and-
own-plugins.md Accepted (2026-12-24; owner decisions D34/FR-MM-17 of 2026-12-19; NG9/FR-MM-2
clarified: studio core DSP-free; own plugin = separate repository, default name
raw-radio/raw-radio-studio-stereo (open to change), AGPLv3, JUCE 9.0.3 pinned + CMake, VST3
macOS arm64 + Linux x86_64, AU macOS, LV2 not exported (v1 out), parameters amount/width, delay,
decay/feedback, mono compatibility (+ mix, optional low-cut), stable parameter IDs, mono-safe by
design, state << 2 MiB, hosted as a third-party plugin, never bundled (NFR-L-5); studio
NOTICE/LICENSES/DEPENDENCIES unchanged; out of scope: split+clip on a concert session,
clip/instrument automation, LV2 export, bundling, own brickwall); docs/MONO_CHECK.md (P5-3.1
contract, implementation pending): measurement with the engine te::LoudnessMeter on the folded
mono sum mono = 0.5*(L+R), additive float fields monoSumIntegratedLufs, monoSumTruePeakDb,
deltaStereoMonoLu (= monoSumIntegratedLufs - integratedLufs; mono file -> 0.0) in
WavExport::Measurements (WavFileMeasurements), --measure JSON and .report.json measured;
existing fields/ok/measureError/report blocks unchanged; invalid/silent follow the existing
contract; interpretation is a guide (about -1..-2 LU drop or rising mono TP -> reduce
width/delay, check mono compatibility), not an auto gate; CLI/report only in v1, NO UI control
(decision 2026-12-24); unit/integration tests in the two existing binaries (add_test=12 does not
grow) + manual checklist; NG9 rationale: measurement with the engine meter, not a processor;
docs/MANUAL_TEST_P5.md skeleton ([5-0]..[5-4] placeholders; do not run as accepted until
delivered); STUDIO_SPEC.md 1.35.0 (delivery note P5-0 docs; changelog [1.35.0]); statuses in
PLAN_STUDIO_LEVEL.md §5.5, EPIC9_GAPS.md §5.6, HANDOFF_MIX_MASTERING.md §7.32, docs/README.md;
PLUGIN_SET.md §4.2 stereo width candidates TBD (x42-limiter/dpl.lv2 v0.7.3 and LSP Limiter
1.2.38 remain doc-verified candidates for the limiter, on-site pending, not approved; binaries
never bundled); MIXING_GUIDE.md §6.1 links to P5-0 docs. P2-1 (1a-1e) FULLY DELIVERED in code;
P4 (P4-1..P4-4) delivered in code; manual acceptance of P2/P4 on installed build f52f156 pending
with owner; new dmg by owner decision. Spec 1.35.0. Next: P5-3.1 mono-check code (contract in
MONO_CHECK.md) / P5-1 on-site verification and choice of candidates (state <= 2 MiB, scan/load,
render -13.5/TP, mono) -> P5-2 own plugin (separate repo) -> P5-4 acceptance -> P0.5b ->
package R -> agent; owner acceptance P2/P4; macOS runner fix separate line. Details:
EPIC9_GAPS §5.5/§5.6; HANDOFF_MIX_MASTERING §7.31/§7.32; PLAN_STUDIO_LEVEL §3/§5.5;
PLUGIN_SET.md; MONO_CHECK.md; MANUAL_TEST_P5.md; MANUAL_TEST_P2.md.
```

Earlier prompt (P2-1e/P4, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD fdf16e6 (merge: P2-1e verification — render, relocation,
orphan and mute/solo audio tests (FR-AUT-7); branch feat/p2-1e-verification from main 762f4da:
e9672f3 + review-minor fix 2c9a180 -> merged fdf16e6; --no-ff --signoff; only
tests/test_integration.cpp, +655; review code-reviewer approve with comments on e9672f3, minors
m1-m4 closed by 2c9a180; ASan gate on 2c9a180 (105, incremental) ctest 12/12, 521.51 s
(integration 471.41 s, unit 3.50 s), targeted automation:* 42/42 (2272); Release numbers (105):
unit 271 / 193 303, new P2-1e 5/5 (262 assertions), automation:* 42/42 (2273), regress 80/80
(7497), Mac fast-set 3/3, --i18n OK, add_test=12; five new tests: track/pair volume and pair
pan render >= 1 dB RMS — 12.00 dB / 12.00 dB / 7.23 dB; reopen + moved session directory with no
second copy in notes.json; master/pair orphan ghosts warn + count==2 + survive a third reopen;
master mute with a master pan curve; muted track with volume curve + solo) + current docs commit
(local, not pushed). P2-1 (1a-1e) FULLY DELIVERED in code; P4 (P4-1..P4-4) delivered in code;
manual acceptance of P2/P4 on installed build f52f156 pending with owner; new dmg by owner
decision. FR-MM-15 (P5-0 scout research, docs-only, on-site pending): docs/PLUGIN_SET.md §4 —
#1 x42-limiter / dpl.lv2 v0.7.3 (GPL-3.0, LV2, true-peak toggle 4x, ceiling -10..0 dB step 0.1,
macOS universal pkg, Linux tar.gz/apt), #2 LSP Limiter lsp-plugins 1.2.38 (LGPL-3.0, True Peak
since 1.2.24, Linux official archive, macOS source-only; apt 1.2.14 lacks True Peak), LoudMax
v1.47 (closed freeware, macOS-only, owner decision, no binaries), baseline Apple AUPeakLimiter,
plugin-free path via cm master/ffmpeg; LV2 hosting is ON BY DEFAULT
(RAW_RADIO_STUDIO_ENABLE_LV2=ON, opt-out OFF; VST3 always, AU macOS only; VST2/CLAP unsupported).
Spec 1.34.0. Next: P5-0.1 scout done -> P5-1 on-site verification/choice of candidates -> P5-3
integration -> P0.5b -> package R -> agent; owner acceptance P2/P4; macOS runner fix separate
line. Details: EPIC9_GAPS §5.4z10/§5.5/§5.6; HANDOFF_MIX_MASTERING §7.30/§7.31;
PLAN_STUDIO_LEVEL §3/§5.5; PLUGIN_SET.md; MANUAL_TEST_P2.md.
```

Earlier prompt (P4-4, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD 804fac8 (merge: P4-4 per-session mastering settings and dialog
(FR-MM-10, FR-MST-2/5/7); branch feat/p4-4-mastering from main b707f37 (UX spec
docs/UX_MASTERING_SETTINGS.md): 40a3902 (feat(studio): P4-4 per-session mastering settings and
dialog (FR-MM-10, FR-MST-2/5/7)) + review fixes 075f7c4 (M1 + m1-m4), 57a6f4d (M-new + m-a-m-e)
-> merged 804fac8; --no-ff --signoff; 21 files, +3459/-121; new src/studio/MasteringTargets.h,
src/ui/MasteringSettingsModel.h, src/ui/MasteringSettingsDialog.{h,cpp},
src/ui/ActionRowLayout.h, assets/icons/sliders-horizontal.svg; review code-reviewer round 1
changes requested (M1 --true-peak on a plain session did not enable normaliseByLUFS, flag inert;
m1 rollback on save() error left a failed transaction in redo; m2 dialog callback without
sessionSerial; m3 test gaps/precision/CLI binary; m4 locale-dependent strtod in parseNumeric) ->
075f7c4 -> delta changes requested (M-new saveInternal(false) without lifting monitoring
bypass/bus-listen -> temporary state leaked into .tracktionedit + bypass stayed; m-a check order
in callback; m-b silent-rename-fail test; m-c error text fallback; m-d CLI parser strtod; m-e
nits) -> 57a6f4d -> delta approve with comments (no blockers/majors); ASan gate on 57a6f4d (105,
incremental): build 1377 s, ctest 12/12, 513.82 s (integration 463.77 s); targeted ASan
mastering settings:*, mastering render*, WavExport*, A/B reference:* 40/40 (5513); Release
numbers (105): unit 271 / 193 303 (Mac 271 / 193 290), mastering settings:* 10/10 (454), regress
150/150 (10131), Mac fast-set 3/3, --i18n OK, add_test=12) + current docs commit (P4-4 docs and
PLUGIN_SET, local, not pushed). P4 (P4-1..P4-4) FULLY DELIVERED in code. P4-4 delivered:
MasteringTargets.h (pure: WavExportMastering/defaultMastering() moved from WavExport.h,
MasteringSettings, validate/parseNumeric/canonicalize/toJson/fromJson/sameSettings/
toWavExportMastering/applyCliOverrides; ranges target -70.0..0.0, ceiling -30.0..0.0, defaults
{true,-13.5,true,-1.0,false}; parseNumeric manual ASCII decimal without locale, accepts ,/.,
rejects exponent/leading dot/garbage; JSON 5 keys, per-field default, dither always false;
stored targets quantised to 0.1 dB; --normalise-lufs [target] -> normaliseByLUFS=true + target;
--true-peak [ceiling] -> normaliseByLUFS=true + limitTruePeak=true + ceiling; --plain-render ->
both false; conflict -> exit 2). Session: root property .tracktionedit rrsMasteringTargets (JSON;
not recipe/scene/notes/app-settings; survives save/open); getMasteringSettings()/
setMasteringSettings(settings, error) (+ aliases get/setMasteringTargets, masteringForSession);
validation before mutation; one undo transaction "Mastering settings" + save; equal value
no-op; A/B guard rejectAbMeasurementMutation("change mastering targets", &error); quiet save
saveInternalQuietLiftingTransients() lifts monitoring bypass and bus-listen before writing,
no modals, confirms the write (timestamp/probe + clean); rollback via
undoCurrentTransactionOnly() (no redo debris) + dirty restore (resetChangedStatus if clean);
fallback error "Could not save the session."; stored targets quantised to 0.1 dB. CLI (main.cpp):
base = session.getMasteringSettings() if an Edit is open else defaultMastering();
applyCliOverrides on top; flags not written into the session; parseNumeric (','/'.'; no
exponent); verified with the binary on 105: plain session (false/-15/false/-2) + --true-peak -0,5
-> report normaliseByLUFS:true, normaliseToLevelDb:-15.0, limitTruePeak:true,
truePeakCeilingDb:-0.5, dither:false; --plain-render -> both false; --normalise-lufs -14,5 ->
-14.5; .tracktionedit md5 unchanged. GUI: exportSession/exportRegion/Markup Export mix use
masteringForSession(session); beginWavExport no longer substitutes defaultMastering();
stems/multitrack/raw no mastering; report targets.* = actual render values; dither always false.
UI: MasteringSettingsDialog modal 440x330 (DialogWindow::LaunchOptions, native title bar,
Esc=Cancel, Enter=OK, root-focus, explicit Tab 1..7): [x] Normalise by LUFS (slot 190) + Target
(LUFS) (96) + TextEditor 72x22 + hint -70..0; [x] Limit true peak + Ceiling (dBTP) + TextEditor +
hint -30..0; static line Dither: off (24-bit) without a toggle + tooltip; hold-back caveat +
CLI-override note; message row; Reset to defaults | Cancel | OK; states default/dirty/plain/
invalid/saving-failed/no-change; validation (, -> ., strict parsing, range, focus in the
offending field, dialog stays open); OK -> setMasteringSettings -> Close + statuses
(Mst_SavedStatus/Mst_SavedNoCeilingStatus/Mst_SavedPlainStatus/Mst_SaveFailed{error} - dialog
stays open); Reset fields only; Cancel/Esc nothing; stored canonicalised in ctor. Entry points:
icon-only masteringButton (assets/icons/sliders-horizontal.svg) in the MainComponent toolbar
after stemsButton, tooltip Main_MasteringTip; item Mastering settings... (Marker_MenuMastering,
id 4) in MarkerListPanel::showExportMenu via onOpenMasteringSettings; disabled while
anyExportBusy() (incl. A/B measurement) and without a session; openMasteringSettings() captures
sessionSerial + SafePointer in the callback (serial checked first -> silent refusal on session
change/close, then Common_NoOpenSession); ActionRowLayout.h adaptive gap (8 -> 6) so the 5th
button does not wrap at 1100x820 (EN/RU). i18n: 28 new keys EN/RU (Main_BtnMastering,
Main_MasteringTip, Marker_MenuMastering, Mst_*), Common_Ok/Common_Cancel reused; --i18n OK.
Tests: unit 271 / 193 303 (+4 cases), integration mastering settings:* 10/10 (454), regress
150/150 (10131). Decisions: R6-9 dither confirmed off at 24-bit (fixed, no toggle/CLI v1;
targets.dither=false); brickwall/-13.5 LUFS no own DSP (NG9/D34), external limiter via the
existing host or cm/ffmpeg outside the studio; per-session targets in Edit property
rrsMasteringTargets; precedence CLI > session > defaults; stored targets quantised 0.1 dB, CLI
override and report exact. PLUGIN_SET (FR-MM-15): concrete VST candidates NOT approved (scout
research in progress; do not invent names) - docs/PLUGIN_SET.md created (goals, admission
criteria, verification procedure, candidates TBD, install/scan, plugin-free path via cm/ffmpeg;
binaries never bundled). Follow-ups (not blockers): fold the bypass/bus-listen lift into one
private helper (save()/saveAs()/quiet; saveVerified() pre-existing without lift); note the CLI
number format in USAGE (,/. , no exponent/leading dot); remove the dead branch
editFile == File() in the helper / early exit isWriteSuppressed() before probe; pre-existing
flake bypass: autosave lifts and restores the monitoring bypass (2/8 runs on Mac under load -
not P4-4); real dialog launch/modality is a manual item; silent-fail test skipped on root/Windows
(MESSAGE); Windows branch not built. Manual acceptance of P4 ([4-1]-[4-4], incl. dialog/toolbar/
RU visuals) - owner pending; new dmg by owner decision. Installed build f52f156 unchanged (P4,
P2-2 2a-2d not in it; full owner acceptance of checklists pending). Spec 1.33.0. Next: P5 ->
P0.5b -> R -> agent; P2-1e; macOS runner fix separate line. Details: EPIC9_GAPS §5.6;
HANDOFF_MIX_MASTERING §7.29; MANUAL_TEST_P4.md §9 [4-4]; PLUGIN_SET.md; USAGE_RU §19;
MIXING_GUIDE §8.4/§8.5.
```

Earlier prompt (P4-3c, 2026-12-24):

```text
Repo: raw-radio-studio, main HEAD 922a110 (merge: P4-3c reference A/B panel UI, model and i18n
(FR-AB-1..5); branch feat/p4-3c-ab-ui from main cd0da4f (UX spec docs/UX_AB_REFERENCE.md):
6de5706 (feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)) + review fixes
c4384e9, 9996aad, c5bd920 -> merged 922a110; --no-ff --signoff; 16 files, +4053/-6; new
src/ui/AbReferenceUiModel.h, src/ui/ReferenceAbPanel.{h,cpp}; review code-reviewer round 1 changes
requested (M1 selection pin not reset; M2 composeRows lost meta in measuring/cancelling; M3 raw
this in async FileChooser callback chooseAbReference; M4 selection span not clamped to Edit
length; m1 Ctrl+T on Mac; m2 repaint on reference name/path only; m3 loader failure without
onStatus; m4 direct load methods without lock/exportBusy) -> c4384e9 (+ LevelMeasurer UAF in
buildConcertEdit) -> delta changes requested (B1 UAF still in beginConcertRecording/
removeAudioTrack/removeCueMix/discardNewInstrumentTrack; M1 pinned without repaint; m1 stale
localLoadError; m2 hotkey test) -> 9996aad -> delta changes requested (B1 early-failure
buildConcertEdit + openConcertSession edit.reset() without detach; M1 test attach before removal;
m1 submix move; m2 master-meter identity) -> c5bd920 -> delta approve with comments (no
blockers/majors); ASan gate on c5bd920 (105, incremental build 1276 s): ctest 12/12, 503.35 s
(integration 453.07 s); targeted ASan meters:*, concert session:*, A/B reference:*, reference
A/B UI panel:* 30/5221 (on 9996aad 501.68 s not canon); Release numbers (105): unit 267 /
189 349 (Mac 267 / 189 336), targeted 104 / 8740, B1 tests 2/43, concert session:* 10/181, Mac
fast-set 3/3, --i18n OK, add_test=12) + current docs commit (P4-3c docs, local, not pushed).
P4-3 FULLY DELIVERED in code (P4-3a d94d6c8 + P4-3b bf40b03 + P4-3c 922a110; FR-AB-1..5, Epic 9
R6-6). P4-3c delivered: ReferenceAbPanel compact 56 px bar (3 rows 22+14+14, padding 10x3) in the
right column above the bottom panel (not inside MixerPanel; master budget 220/22/25 and presets
untouched); visible !concertMode && hasEdit && (tracks>0 || hasAbReference()) && height >= 142
(56+6+80); hidden in concert recording / without tracks / low height; content >=684 px with
overflow tiers (name ellipsis -> scope group hidden -> icon-only load -> clipping); row1 [A/B]
[source] filename... + [Session][Selection] [MIX][REF] [Measure|Cancel] [Clear] [Load default]
[WAV...] (painted chips 22 px, hover/disabled/active/pressed, hit = rect, tooltips), row2 status
(hint/notMeasured/measuring NN%/measuredLine/cancelling/error/loadError), row3 deltas + meta
(rate kHz / ch / dur / UTC date), 2 px accent progress; timer 15 Hz + ChangeListener (row cache,
paint without reading Session), TooltipClient. Pure AbReferenceUiModel.h (abrefui): priority
locked > exportBusy > loadError > empty/loaded/measured(+error); classifyMeasurementDone
(ok==true -> success; else exact err=="Cancelled" -> cancelled; else error);
measuring/cancelling by isEditLockedByAbMeasurement() + local cancelRequested; span Selection if
hasSelection() else Session (0..Edit length) with clamp [0, editLength], normalisation; selection
pin reset when the selection disappears and never resurrects; scope label frozen on success;
empty comparison.evaluated.label -> panel scope label; loader failure (!hasAbReference() &&
info.error) -> loadError (not empty); error on top of a valid reference keeps the old one, error
in row2; stale localLoadError does not mask a new async loader failure (info.error priority,
onStatus once, no spam). Controls: Load default (getStudioProject()->getRoot() +
rrs::ab_reference::findDefaultAbReference + loadAbReference; disabled without cm root +
Ab_NoProjectTip); WAV... (FileChooser *.wav / Kind::reference + LastDirectoryStore::Kind::
reference, callback with SafePointer<MainComponent> + serialAtOpen + actionEnabled(chooseFile));
Clear -> clearAbReference() (not saved); MIX<->REF -> setAbMonitorMode/toggleAbReference; Measure
-> startAbMeasurement(start,end,error,done); Cancel -> cancelAbMeasurement() + Ab_Cancelling;
T hotkey MIX<->REF (after anyExportBusy(), under transport gate, without modifiers -
abHotkeyModifiersClear incl. Ctrl on macOS, repeat guard, does not consume without a reference);
setExportBusy on foreign export/stems/region; own lock -> only the panel is active (Cancel only),
other panels/transport blocked by anyExportBusy(); editlock::lockedPanels stays 7; engine errors
EN under Ab_Failed/Ab_LoadFailed. i18n: 38 new Ab_* keys EN/RU (EN ASCII, RU in
UiTranslationsRu.cpp, budgets; Common_Cancel/Fx_BusyText reused); last directory: reference.
Session bonus (LevelMeasurer UAF): detachMeters() before each edit->deleteTrack (removeAudioTrack,
buildConcertEdit, beginConcertRecording, discardNewInstrumentTrack, removeCueMix), early-failure
buildConcertEdit no longer attaches meters (detached, metersTrackCount==-1), openConcertSession
failure branches (persist=false && !reopen - detachMeters() + partial Edit; persist=true -
detachMeters() before reset), beginConcertRecording failure track==nullptr - defensive detach
before reset; refreshMetersIfNeeded() checks metersMatchCurrentTracks() (size/order/measurer ==
&track->getLevelMeterPlugin()->measurer + master identity masterMeterPlugin in master list),
refresh after addTrackToSubmix/removeTrackFromSubmix; defensive detachMeters() (removeClient only
for a live measurer); test hook setConcertBuildFailForTests; ASan regressions (meters: track
deletion paths detach and re-attach meter clients (P4-3c B1) 1/10, concert session: build failure
leaves meters detached and close is safe (P4-3c B1)). Tests: unit A/B UI model:* (8 TEST_CASE),
i18n budgets for 38 keys, last directory: reference, mixer layout regression; integration
reference A/B UI panel:* (3 TEST_CASE), A/B reference:* 16/4753, meters:*, concert session:*;
regress master loudness*, master chain*, WavExport*, region export*, mastering render*,
automation:*, clipEdits:*, markup:* green. Follow-ups (not blockers): B1 tests on fixed 150 ms
(poll until condition/deadline or refresh hook); hasTrackMeterClientForTests() checks a non-empty
measurer, not identity with a live plugin; defensive detachMeters() is a fallback, not a strict
guarantee; metersMatchCurrentTracks() does not check the master when masterMeter==nullptr;
decideAbHotkey/keyPressed e2e test; Session mutators without guard (storeMonitorLimiterState/
loadMonitorLimiterState/ensureAudioDeviceOpen, editor helpers showPluginEditor/
acquire*PluginEditor); weak cue/convert guard tests; close() during an active measurement +
routingSavePending edge; the ab block is not written by the GUI v1 report (WavExportRange::abReport
not passed); getAbReferenceInfo().measured not filled (UI takes
comparison.referenceMeasured); Windows branch not built; manual audio/click-free - by hand.
Installed build f52f156 unchanged (P4-1/P4-2/P4-3a/3b/3c and P2-2 2a-2d are not in it; full owner
acceptance of checklists pending; owner spot-checked 2026-12-22, ok); new dmg by owner decision.
Manual acceptance [4-3c] (visual/RU/click-free MIX<->REF/T on a real device, lissa-day-041226
read-only) - owner pending. Spec 1.32.0. Details: EPIC9_GAPS §5.6; HANDOFF_MIX_MASTERING §7.28;
MANUAL_TEST_P4.md [4-3c]; MIXING_GUIDE §8.5; USAGE_RU §18. Next: P4-4 (-13.5 LUFS/mastering
UI/VST/docs) -> P5 -> P0.5b -> R -> agent; P2-1e; macOS runner fix separate line.

Earlier prompt (P4-3b, 2026-12-23):
Repo: raw-radio-studio, main HEAD bf40b03 (merge: P4-3b reference A/B plugin, streaming sync,
session API and report (FR-AB-1..5); branch feat/p4-3b-ab-plugin from main d94d6c8 (P4-3a model
in main): a56a8c5 (feat(studio): P4-3b reference A/B plugin, streaming sync, session API and
report) + review fixes a755850, 858b600, b3642ec -> merged bf40b03; --no-ff --signoff; 17 files,
+5173/-34; new src/studio/AbReferencePlugin.{h,cpp}, src/studio/AbCrossfade.h; review code-reviewer
round 1 changes requested (M1 offline isolation/restore; M2 master gain/pan; M3 sample-rate race;
M4 Edit not guarded; minors) -> a755850 -> delta changes requested (M2 blocker: master
automation/side effects of setParameter; M4 incomplete; error out-param; false-positive mutError;
tests) -> 858b600 -> delta changes requested (M4: still unguarded setMonitoringBypass/
removeInstrument/convertTrackToMidi/cue/submix/send/setTrackMakeupDb/metronome/presets/routing
persist; &error; tests) -> b3642ec -> delta approve with comments (no blockers/majors);
ASan gate on b3642ec (105, incremental build 1140 s): ctest 12/12, 492.68 s (integration 442.46 s,
unit 3.45 s; on 858b600 490 s not canon); targeted ASan A/B reference:* 16/4753, master chain*
3/111, master loudness* 1/549, unit A/B * 6/2258; Release numbers (105): unit 258 / 185 834,
A/B reference:* 16 / 4753, regress green (master loudness* 1/549, master chain* 3/111, bypass:
monitoring bypass* 2/58, WavExport* 7/138, mastering render* 7/168, region export* 6/184, mix
recipe* 24/1292, mix scenes* 13/441, automation:* 37/2011, markup:* 23/612, clip plugins* 8/597,
Epic 4* 6/169, offline export restores* 1/15); Mac fast-set 3/3, --i18n OK, add_test=12) + current
docs commit (P4-3b docs, local, not pushed). P4-3a/3b DELIVERED (FR-AB-1..5 core, Epic 9 R6-6):
AbReferencePlugin (te::Plugin xmlTypeName="rrsAbReference" system-insert in master chain after
loudness meter/before master volume, no undo; read-only streaming loader thread joined in
dtor/stop, AudioFormatReader, linear resample to session rate, mono->L/R/first two, bounded SPSC
ring 65536 backpressure; sync by rc.editTime t->t, shorter -> silence, longer -> truncation;
equal-gain crossfade ~10 ms, fade-out->resync->fade-in on seek/loop/stop-start/underrun; bypass
in rc.isRendering || edit.isRendering(); master mute silences reference; attenuation-only match
gains <=0; atomic counters; sample-rate epoch/streamRate; loader failure state
hasReferenceLoadError()/getAbReferenceInfo().error); AbCrossfade.h pure equal-gain math (unit
A/B crossfade math); AudioEngine.cpp createCustomPlugin; Session ensureMasterAbPlugin() (fail-
closed master chain full; old 16-plugin opens with warning; A/B permanent system slot -> 12 user
slots), API loadAbReference/clearAbReference/hasAbReference/getAbReferenceInfo/setAbMonitorMode/
getAbMonitorMode/toggleAbReference/getAbComparison/startAbMeasurement/cancelAbMeasurement/
isAbMeasuring/getAbMeasurementProgress/getAbReportSnapshot(range)/stopAbForRender/clearAbForRender;
A/B transient (neutral ValueTree, reopen -> Mix without reference; not in recipe/scene/notes);
excluded from getMasterPlugins/getMasterBuiltinPlugins/isProtectedPluginForAutomation/recipe/
scene/pluginsExact/master move/remove/automation/bypass/masterChain report; late-install
setMasterMuted; background measurement with offline isolation/restore (captureTransportForOfflineRender,
clearCueMixListening, clearMonitoringBypass, setSoloBypassForRender(true), stopAbForRender) +
restore on success/cancel/start error; temp mix offline plain render without monitor limiter into
OS temp + measureFile; reference streaming te::LoudnessMeter over span with post-master transform
of static master volume/pan (gainL/gainR to reference channels, no live parameter mutation);
refusals on master vol/pan automation/recording/mode!=read and masterMuted; getAbReportSnapshot
non-finite -> invalid, label NFC; loadAbReference validates before cancelAbMeasurement();
cancel/progress <=1 s; Edit lock isEditLockedByAbMeasurement, anyExportBusy/editlock::
editActionsLocked (4-arg), rejectAbMeasurementMutation in 207 places (out-error &error, lastError
matches, "Cannot modify the session while an A/B measurement is running."); deliberately allowed
cancelAbMeasurement/close/A-B control/const getters/setSelectionSeconds/clearSelection/
setAutosaveIntervalSeconds/setPresetDirectory; WavExportRange::abReport optional -> report "ab"
only when an explicit valid snapshot passed; RegionExport/MainComponent stopAbForRender/
clearAbForRender before/after export (+ plugin bypass). Tests: unit +1, integration +8 base +8
review (read-only reference leaves cm root untouched; sample-aligned click-free switching; matched
loudness deltas; never enters render/stems/recipe/scene; not persisted across save/open; report
ab block only for matching scope; master chain full refuses A/B loading; cancel/timeout leaves no
temp deliverable; offline/Solo/bypass isolation, +/-6 dB/pan/asymmetric stereo/mono, automation/
mute refusals, sample-rate 44.1/96 + reverse order, edit lock sweep, late mute, loader failure,
NaN range/NFC). Follow-ups (not blockers): storeMonitorLimiterState/loadMonitorLimiterState/
ensureAudioDeviceOpen (+ editor helpers showPluginEditor/acquire*PluginEditor) still unguarded or
private; weak cue/convert guard tests; close() during active measurement with routingSavePending
can lose deferred routing; optional M2 case with different mix/ref levels; guard on transport
mutators fail-closed — P4-3c UI to account for; manual audio/click-free check on real device —
P4-3c; Windows branch not built (POSIX); stopAbForRender()->Mix (Reference not restored after
export). P4-3c (UI A/B: panel/switch/provenance/delta/measuring states, i18n, manual checklist) —
PENDING (next). Installed build f52f156 unchanged (P4-1/P4-2/P4-3a/3b and P2-2 2a-2d are not in
it; full owner acceptance of checklists pending); new dmg by owner decision. Spec 1.31.0. Details:
EPIC9_GAPS §5.6; HANDOFF_MIX_MASTERING §7.27; MANUAL_TEST_P4.md [4-3b]; MIXING_GUIDE §8.5.
Next: P4-3c UI A/B -> P4-4 (-13.5 LUFS/mastering UI/VST/docs) -> P5 -> P0.5b -> R -> agent;
P2-1e; macOS runner fix separate line.

Earlier prompt (P4-2, 2026-12-23):
Repo: raw-radio-studio, main HEAD 36f2f9a (merge: P4-2 render hardening — CLI validation, selected
tracks, progress/Cancel, NFC and ±1 ms (FR-MST-3/4/5); branch feat/p4-2-render-hardening from
main 524bd32: e8a5dae (feat P4-2) + review fixes 2d63dde, 99b3a66, e0f07df, fa5f1be -> merged
36f2f9a; --no-ff --signoff; 22 files; new src/studio/ExportCli.h, src/studio/UnicodeNfc.h,
src/studio/WavRenderStage.h, src/ui/RegionExportOutcomeUi.h; src/studio/ExportSelection.h changed,
not new; review code-reviewer round 1 approve with comments -> changes requested x3 (NFC CCC not
per UnicodeData; post-join failed race in MainComponent; region-cancel classification in
MarkerListPanel by a flag instead of the Outcome) -> final approve with comments on fa5f1be; gate
ASan on fa5f1be (105, incremental build 569 s): ctest 12/12, 466.22 s (integration 416.24 s, unit
3.42 s); unit Mac 252 / 183 560, 105 Release 252 / 183 573; targeted region export*, WavExport*
13/13 (322); regress 95/95 (4 843); Mac fast-set 3/3, --i18n OK, add_test=12; intermediate ASan
2d63dde/99b3a66/e0f07df 467.33/467.86/468.45 s not canon) + current docs commit (P4-2 docs,
local, not pushed). P4-2 DELIVERED (FR-MST-3/4/5/7): CLI validation ExportCli.h
(validateRenderFlags/validateRenderFlagsFromArgs: --normalise-lufs/--true-peak/--plain-render
without --export-session/--export-regions -> error: <flags> need --export-session or
--export-regions, exit 2; after --PluginScan, before --version/--measure/--list-plugins/selftests;
--plain-render + mastering flags conflict kept); selected tracks (ExportSelection.h
mapTrackSelection 1-based->0-based + return-closure, WavExportRange::{trackIndices,
selectionTrackNumbers}, WavExport::start te::toBitSet -> params.tracksToDo, useMasterPlugins=true;
--export-session/--export-regions; report selection: { kind: "tracks", trackNumbers } only when a
selection was given; stale/out-of-range non-empty list -> fail("The selected tracks do not exist
in this session.") before createDirectory(); out-of-range CLI -> exit 2); progress/Cancel
(MainComponent::beginWavExport modal AlertWindow, stages rendering/measuring, progress from
getProgress()/getReportProgress(), Cancel -> cancelAndWait() -> shared finishWavExport, no
success toast on a real cancel, requestId guard; WavRenderStage.h wavCancelDecisionFor/
wavCancelDecisionAfterJoin: failed wins -> wait for queued completion with the real error, done ->
success, else cancelled; stage re-read after join; RegionExport::ExportControl {shouldCancel,
onProgress} in exportPlanned/renderOne/exportMarkedRegions — cancel removes temps, leaves old
destination/report untouched, stops the batch; MarkerListPanel::exportRegion progress/Cancel
dialog; RegionExportOutcomeUi.h classifyRegionExportOutcome/isRegionExportCancelledError from the
actual Outcome; new keys Main_ExportRendering/Main_ExportMeasuring/Main_ExportCancelled (EN/RU);
dialog gated getPeer()!=nullptr); NFC and ±1 ms (UnicodeNfc.h nfc::normalize — Cyrillic canonical
pairs incl. 0476/0477, Latin-1/Ext-A, Hangul algorithmically, CCC table 0300-036F + 0483-0489 +
1AB0-1ABF + 1DC0-1DFF + 20D0-20F0 + FE20-FE2F verified against unicodedata 13.0 — 0 mismatches;
unknown marks outside blocks = starter; invalid UTF-8 -> input unchanged; applied in
RegionExportNaming::sanitizeLabel before trim/split, baseFileName/uniqueFileName (collisions in
NFC), region.label and scene.label; ±1 ms test: frames <=48 at 48 kHz, region.start/end,
durationSeconds, NFC Cyrillic in name/report). P4-1 follow-ups closed: m2 WavExport.h comments; m4
installPairAtomically/installAtomically propagate restoreError, log an undeleted backup, Windows
branch builds fresh error text; m6 crash between renames documented in RenderReport.h. Open
follow-ups P4-2 (not blockers): isRegionExportCancelledError suffix endsWith("Cancelled") may
catch NotCancelled/OperationCancelled; UI-wiring test of MarkerListPanel::exportRegion
(success/cancelled/error) — only the pure classifier is tested now; Main_ExportFailed with empty
{error}; Windows branch of installAtomically not built/tested (POSIX only); manual GUI check of
progress/Cancel dialogs (headless creates none). Installed build f52f156 unchanged (P4-1 and P4-2
are not in it; full owner acceptance of checklists pending); new dmg by owner decision. Spec
1.30.0. Details EPIC9_GAPS §5.6 / HANDOFF §7.25-§7.26, MANUAL_TEST_P4.md [4-1]/[4-2].
Next: P4-3 A/B (FR-AB-1..5) -> P4-4 (-13.5 LUFS/mastering UI/VST/docs) -> P5 -> P0.5b -> R ->
agent; P2-1e; macOS runner fix separate line.

Earlier prompt (2026-12-22):
Repo: raw-radio-studio, main HEAD 4735bd4 (merge: P2-2d plugin parameter UI — lane FX picker, FX
ParamRow, AUTO/WR badges (FR-AUT-6/8); branch feat/p2-2d-plugin-ui from main e5ec6f4 (UX spec
docs/UX_AUTOMATION.md): added2b (backend follow-ups and lane target model) + a727faf (FX parameter
lane picker, FX ParamRow AUTO/WR badges and mixer plugin badges) + e9cd17a (P2-2d review — refuse
FX-row gesture fallback, mixer AUTO 54 px threshold, minors) + e9184eb (test(studio): isolate
P2-2d FX-row refusal test from external plugin state-flush undo stray) -> merged 4735bd4; review
round 1 changes requested on a727faf (B1 refused beginPluginAutomationWrite in an FX row fell
through to static/broke an Automation pass; M1 AUTO threshold 62 px vs canon 54; minors) -> fix
e9cd17a -> delta approve with comments (B1/M1 closed; minors in follow-ups) -> on the ASan gate an
over-constrained B1 test was found (getUndoDescription after save() with an external curve:
ExternalPlugin::flushPluginStateToValueTree adds an empty undo action — pre-existing) -> test fix
e9184eb (separate builtin/external sessions) -> gate 2 on e9184eb (Linux-105): Release 12/12
387.21 s + ASan 12/12 448.98 s (full ASan build 1309 s; Release build 146 s)) + current docs commit
(P2-2e, local, not pushed). P2-2d DELIVERED (FR-AUT-6/8 phase 2, plugin parameter UI; 19 files):
new src/studio/PluginAutomationTarget.h, src/ui/AutomationFxPicker.h; changed
src/studio/Session.{h,cpp}, src/ui/{AutomationLaneLayout,AutomationLaneModel,MixerLayout,
FxWindowModel}.h, src/ui/MainComponent.{h,cpp}, src/ui/FxPanel.{h,cpp}, src/ui/MixerPanel.{h,cpp},
src/ui/UiText.{h,cpp}, src/ui/UiTranslationsRu.cpp, tests/test_studio.cpp,
tests/test_integration.cpp. Backend/follow-ups: no-op set/clearPluginParameterAutomation (epsilon
time 1e-9/value,curve 1e-6) without undo/save/restart; epsilon valuesClose (Inf/NaN -> false) in
setPluginParameterValue/builtin/master setter; external identity in resolvePluginForAutomation
trim + case-insensitive; ExternalPluginParameterUndoAction::perform == false -> error without
save/notify; formatPluginParameterValue(target, normalized); serializePluginParameterTarget/
resolvePersistedPluginParameterTarget (strict percent codec: %FF/%00/invalid UTF-8 refused;
builtin occurrence<->index, external trim/ignore-case+ordinal); curveTargetForLane; mixer helpers
hasTrackPluginAutomationCurve/hasMasterPluginAutomationCurve/isAnyTrackPluginParameterRecording;
!isRendering() guard in pause()/stop()/suspendAutomationWriteForRecording() (+ timer); double-toast
throttle 300 ms (shouldReportPassRecorded); lane-cache invalidation after a scene
(sceneChangeInvalidatesLaneCache). UI: FX chip FX (v) (track/master; pair none; overflow
FX->Pan->Vol), popover 280x<=320 (builtin/external groups, (k) disambiguation, check mark, scroll,
keyboard, Esc/click-out, empty; bypassed/inactive/missing/instrument filtered out); normalised
axis 0..1 (grid 0/0.5/1), 2-line gutter, readout from formatPluginParameterValue with cache;
gestures/undo plugin-kind (like Vol/Pan); live WR/30 Hz poll only while recording/in a pass;
persist ui.automationFxTarget/ui.automationMasterFxTarget (old ui.automationParam/
ui.automationMasterParam compatible; unresolvable -> fallback Vol without rewriting keys);
master plugin — curves/points allowed, mode disabled + tooltip Auto_MasterPluginNoWrite, no WR;
track plugin shares Track::automationMode. FX window/ParamRow/mixer: builtin ParamRow 54 px +
AUTO/WR badges under label (click -> lane on that track/master and parameter; write-on-move drag
via begin/update/endPluginAutomationWrite, otherwise static + Auto_NotPlayingHint; master —
static + tooltip); external — view toggle [Editor][Automation] in right header (editor hidden,
not destroyed), 28 px rows (normalised slider/readout, AUTO/WR, Auto_FxParamsEmpty), master
plugin — no WR/write; mixer AUTO min 24 px, hidden on strips < 54 px (threshold 24+2+12+2+14),
armed on a plugin curve/track mode, WR on track plugin recording (master — volume/pan only); 10
new keys #40-#49 (Auto_ParamFx, Auto_FxChipTip, Auto_FxPickerTitle, Auto_FxPickerEmpty,
Auto_FxRowAutoTip, Auto_FxRowWriteTip, Auto_MasterPluginNoWrite, Auto_FxViewEditor,
Auto_FxViewAutomation, Auto_FxParamsEmpty) — 49 Auto_* total, existing 39 untouched. Fix e9cd17a:
B1 — RowGestureStart { write, staticPath, refused }: on refusal (open pass/locked/resolve) static
is not opened, no save/undo/value change, pass A stays alive; M1 — autoBadgeMinStripWidth = 54;
minors m1-m9, m11 (FX-target reticle, fxPluginParamLabel two passes, bypassed filter, occurrence
not in pluginIndex, strict percent decoder, Inf guard, slider tooltips + hover, external readout
live in a write drag, samePluginWriteTarget typeId/vendor/name trim+ignore-case, cleanups); test
hooks/tests (B1 70 assertions, picker 41). Tests (Release): unit 245 / 185 437; automation:*
37/37 (2 032); fx panel* 2/2 (174); automation fx picker:* 1/1 (41); mix recipe v5:* 5/5 (368);
mix recipe v4:* 2/2 (196); mix recipe*,mix scenes*,clipEdits:* 40/40 (1 831); plugin transfer*
13/13 (462); Mac fast-set 3/3, check_ui_ascii --i18n OK, add_test=12. Open follow-ups (2d): n1
error status for a locked refusal; n3 dead declaration endRowGestureFor; n4 tighten the static
branch of applyParameterLive; n5 nit fxPluginParamLabel; m10 cache walks in MixerPanel::paint /
FxPanel 5 Hz; tests — keeping embeddedEditor across Editor<->Automation, mixer WR through the
panel, end-to-end double-toast, UI test of the m1 reticle; observation:
ExternalPlugin::flushPluginStateToValueTree adds empty undo actions (pre-existing, test e9184eb).
P2-2a-2e: 2a (a666dee), 2c (56ca1ba), 2b (8ea56b9), 2d (4735bd4) delivered; 2e — this docs
package. Installed build f52f156 (P2-1 1a-1d + everything earlier) unchanged — awaiting owner
acceptance; P2-2 (2a-2d) is not in it; new dmg by owner decision (after 2d/2e). Spec 1.28.0.
Gate policy (owner decision 2026-12-22): Release builds/full Release smoke are not required per
package now; gate = incremental ASan build (touch only changed files) + full ctest 12/12 on
Linux-105; Mac fast-set optional/non-blocking (final Mac build at dmg); gate 2 may run in parallel
with the delta review of the final commit; independent packages (P4/P5/P0.5b) may proceed in
parallel worktrees (docs/DEVELOPMENT.md §1, HANDOFF_MIX_MASTERING §8). Details EPIC9_GAPS
§5.4z8 / HANDOFF §7.24.
Previously P2-2b DELIVERED (merge 8ea56b9) + P2-2c (56ca1ba) + P2-2a (a666dee):
Repo: raw-radio-studio, main HEAD a666dee (merge: P2-2a plugin parameter automation core; branch
feat/p2-2a-plugin-automation-core from becd934: 0ee88b9 core + test fixes dcb3063/2b07f75 — UAF
in test only; review approve with comments on 0ee88b9 — no blockers/majors, minor follow-ups;
gate 2 on 2b07f75 Release 12/12 375.97 s + ASan 12/12 434.23 s; ASan on 0ee88b9/dcb3063 failed
on test UAF — not production code) + current docs commit. P2-2a DELIVERED (FR-AUT-8 phase 2 core,
partial): PluginParameterMap.h (normalized<->native via NormalisableRange, validatePoints, max
10 000 points); Session::PluginParameterTarget/PluginParameterInfo; listing builtin/external
effect parameters on tracks (incl. return/bus) and master (getTrackPluginAutomatableParameters/
getMasterPluginAutomatableParameters; inactive/duplicates skipped; protected VolumeAndPan/
LevelMeter/rrsMonitorLimiter/rrsLoudnessMeter, instruments and clip plugins excluded);
get/set/clearPluginParameterAutomation (normalized 0..1; undo Plugin parameter automation / Clear
plugin parameter automation; persist=false; bypass=false; updateToFollowCurve; restartPlayback;
save); point CRUD through plugin-kind AutomationCurveTarget; static guards setPluginParameterValue
+ ExternalPluginParameterUndoAction; track plugin shares Track::automationMode with volume/pan,
master plugin curves/read/recipe without write/mode (2b); orphan tests (missing paramID/removed
plugin/clip-plugin ghost); EN errors (No such plugin parameter., clip/instrument/protected not
supported); render builtin/external/master >= 1 dB RMS (measured ~8.5/8.5/9.54 dB);
state+curve/reopen/relocation. Tests: unit 243 / 183 904; automation:* 29/29 (1 450); regression
100/100 (4 846); Mac fast-set 3/3, --i18n OK, add_test=12. Scope v1: effects on tracks/bus/
master; clip plugins and instruments out of v1; write-on-move (P2-2b), recipe v5 (P2-2c), UI
lane picker/FX ParamRow (P2-2d) — next. Follow-ups: no-op set/clear empty curve -> undo/save;
epsilon comparison in static setter; case/trim identity external; ExternalPluginParameterUndoAction::
perform result check; nit active/converter for 2b lane. Installed build f52f156 (51fd6e04.../dmg
3335bcd6...) unchanged — awaiting owner acceptance; new dmg after 2b-2d / by decision. Details
EPIC9_GAPS §5.4z5 / HANDOFF §7.21.
Prior state (P2-1d delivered + install): Repo: raw-radio-studio, main HEAD f52f156 (merge: P2-1d automation lane UI — lane, point editing,
snap, Auto_* keys; branch feat/p2-1d-lane-ui from 689e42c: ef80e71 + fix 553e40c; delta review
approve with comments on 553e40c — M1/M2 closed, engine-parity test 75 assertions, minors/nits;
gate 2 on 553e40c Release 12/12 370.91 s + ASan 12/12 427.92 s; gate on ef80e71 before the fix:
Release 12/12 370.24 s, ASan 11/12 — playback_selftest flake, passed on 553e40c — not canonical) +
current docs commit. P2-1d DELIVERED; P2-1 (1a+1b+1c+1d) is in main. P2-1d: AutomationLaneLayout.h
(64 px lane + master lane, gutter 112 px, point hit 9 px, Bezier handle 8 px, engine-compatible
Bezier/getValueAt/getBezierHandle, no regressions of lane geometry), AutomationSnap.h (off/0.1/
0.25/1 s, grid from 0, Alt bypass), AutomationLaneModel.h (settings ui.automationLaneOpen/
ui.automationMasterLaneOpen/ui.automationParam/ui.automationMasterParam/ui.automationSnap); Session
point API (AutomationCurveTarget, add/move/setAutomationPointCurve/deleteAutomationPoint,
clearAutomationCurve, getAutomationPoints, hasAutomationTarget — one undo per action, item-to-item,
pair target; getIgnoredOrphanAutomationCount(), getAutomationPassStartSeconds()); lane in
MainComponent (AUTO/x, selection follow, master lane, add/drag/delete/Bezier/Linear/Clear, Vol/Pan/
modes, snap, live pass WR/area, orphan hint Auto_OrphanIgnored/Auto_OrphanLane, empty state,
EditActionLock::lockedPanels 6->7 "automation", busy scrim Fx_BusyText, isRecording() guard, pair
lane via pair API — mode selector disabled / no live pair write, FR-MX-4), AUTO/WR badges,
39 Auto_* EN/RU keys (4 from 1b + 35 new). Fix 553e40c: M1 engine Bezier parity (curve*2 in
bezierPoint; autocurve::valueAt vs te::AutomationCurve::getValueAt, shapeHandle vs getBezierHandle
+-0.25/+-0.5/+-0.75/+-1 — 75 assertions); M2 mixer_layout::layoutTrackFxRow (src/ui/MixerLayout.h:
reserve bypassMin 12 + fxMin 14 + gaps, AUTO hidden < 16 px, B/FX minimums kept on
38/46/50/60/70/100 — unit, P3-2 regression closed); minors (bounds selectedTrackIndex after
undo/redo, no-op move/setCurve, cache AutomationCacheKey/automationCacheDirty, paint without
vector copy — single preview point pointAt, one AUTO->WR badge, Auto_PointReadout reset after
mouseUp, nextIndexAfter >=, stale helpers removed, tooltips not on disabled/orphan, hover without
refreshTimelineWindow). Tests: unit 241 / 183 835 (+8 cases); automation:* 24/24 (1006) (+4,
incl. engine-parity 75), regression 75/75 (2702); Mac fast-set 3/3, --i18n OK, add_test=12. Manual:
visuals/drag/scroll/context menu/live/busy/RU — MANUAL_TEST_P2 [1d] / §3c. Follow-ups (review,
not blockers): AUTO threshold 16-23 px may clip text (simpler 24/hide); strips < 54 px hide the
badge (no lane entry); automationCacheDirty after a scene change with automation only — low risk;
status/hover cosmetics; curveValueAt wrapper unused in src; pair lane mode/live (FR-MX-4/strip);
paint still builds juce::Path; GUI visuals/status after drag/undo — manual check; pair write/
offset/strip FR-MX-4; offset pan/master from press point; playback bypassing Session::play(); open
follow-ups 1a/1c/1b. Dmg/install DONE (devops 2026-12-21): build f52f156 — dmg
3335bcd6418876c426e315aa3bb492e9a072204f6ac0fd7650c8a5c8011c54f6 (15 024 934 B, mtime 2026-12-21
18:37:34 MSK, hdiutil verify VALID); binary
51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b (32 420 704 B, --version 0.1.3,
quarantine removed, volume unmounted, GUI not launched) — installed — awaiting owner acceptance;
rollback $TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261221T151534Z/
(prior 5bec73a, binary f1a69853..., 32 225 024 B); build --jobs 4: build ok in 2206s, configure
10 s, total 36:57, ccache 527 hits / 865 misses (37.86 %), cache 0.8/5.0 GB.
Next: P2-1e (extra tests/verification/acceptance, MANUAL_TEST_P2) -> P2-2 -> P4 -> P5 -> P0.5b ->
R -> agent; macOS runner fix. Details EPIC9_GAPS §5.4z4 / HANDOFF §7.20.
Previously P2-1b DELIVERED: main HEAD 1fdc21e (merge: P2-1b automation modes and write-on-move; branch
feat/p2-1b-modes-write from 03f9712: 110f773 + fix 5e77759; delta review approve with comments on
5e77759 — M1/M2 closed, minors/nits; gate 2 on 5e77759 Release 12/12 371.60 s + ASan 12/12
421.95 s; gate on 110f773 before the fix 366.91/421.01 — not canonical) + current docs commit. P2-1b
DELIVERED: per-track automation modes read/touch/latch/
write (AutomationModes.h pure, Mode 1:1 te::AutomationMode, AutomationScope{track,master}; Session
API get/setAutomationMode, get/setMasterAutomationMode, isAutomationRecording, getAutomationValue,
isAutomationWriteActive; default read; persist in Edit Track::automationMode / master track;
persist=false; equal value no-op; one undo Automation mode; points not destroyed; refusal during a
pass; on open setReadingAutomation(true)+setWritingAutomation(true)); write-on-move begin/update/
endAutomationWrite: one pass = one undo transaction Automation pass, one save at the end when
persist=true and dirty (um.getNumActionsInCurrentTransaction()>0), empty pass no undo/save; engine
parameterChangeGestureBegin/End + setParameter, flush 10 Hz (AutomationRecordManager::setParameter
does not exist in Tracktion 3.5 — fact); touch/write punch-out at gesture end, latch until stop
(pass closed in stop()/pause() and 10 Hz timer); write->latch for a track by the engine, for the
master mirrored by Session only when the master actually wrote (masterPunchedIn); undo/redo/close/
createOrOpenEdit reset the pass; restoreTransportAfterOfflineRender opens the pass before
transport.play (guard in Session::play()); isRecording() refuses the write API and
suspends/restores writingAutomation; after a pass refreshAutomationAfterUndoRedo. Read+play+curve:
track volume — old trim path; track pan/master volume/pan — generalized offset gesture
beginAutomationOffsetGesture/offsetAutomation/endAutomationOffsetGesture (one undo Offset <scope>
<param> automation, one save per drag; legacy wrappers); no curve/outside playback — static setter
(+ Auto_NotPlayingHint). Pair member write/offset refused (Track belongs to a linked pair; use the
pair automation API.); legacy offsetTrackVolumeAutomation untouched; pair strip/mode — FR-MX-4
(1d/later). MixerPanel: fader/pan track/master (drag + wheel debounce 400 ms): playing && mode !=
read -> write gesture; read+curve -> trim/offset; else static setter (+hint); double-click in write
mode via gesture; WR badge Auto_BadgeWrite; stop during drag = closed pass success (no false
Auto_WriteFailed); master mute/limiter/ceiling/send/trim/pan untouched. Keys (4): Auto_BadgeWrite
(WR/ЗАП), Auto_NotPlayingHint, Auto_WriteFailed, Auto_PassRecorded (match UX_AUTOMATION §5.1
#2/32/34/35; rest projected for 1d). Tests: unit 233 / 84 450 (automation modes:*, ui text:
automation write*); automation:* 20/20 (737), regress 47/47 (2454)/13/13 (553); Mac fast-set 3/3,
--i18n OK, add_test=12; gate on 110f773 before the fix 366.91/421.01 s — not canonical; gate on
5e77759 pending. Follow-ups: pair write/offset + pair strip (FR-MX-4, 1d/later); pan/master offset
gesture relative from press point; playback bypassing Session::play(); GUI WR/live area and
pair tests — 1d; M1/M2 nits. Installed build f52f156 (P2 1a–1d + всё ранее): dmg 3335bcd6...
(15 024 934 B, mtime 2026-12-21 18:37:34 MSK, hdiutil verify VALID), binary 51fd6e04... (32 420 704
B, --version 0.1.3) — installed — awaiting owner acceptance; rollback ...20261221T151534Z/ =
prior 5bec73a binary f1a69853.... Details EPIC9_GAPS §5.4z3 /
HANDOFF §7.19.
Previously P2-1c DELIVERED:
MixRecipe schemaVersion=4 (panAutomation[] {trackIndex, points[{time,pan -1..+1,curve}]} empty
points=clear; masterAutomation {volume:{points db}, pan:{points pan}} empty {} rejected, absent
sub-object untouched, points []=clear; pairAutomation[] {pairId, optional?, volume?, pan?} pairId
non-empty trimmed, duplicates rejected, optional strictly bool, >=1 volume/pan); v4 fields rejected
in <4 (requires version 4, expected 1 .. 4); minimal writer (v1-v3 byte-identical, needsVersion4/
effectiveVersion); duplicates of automation[]/panAutomation[]/pairAutomation[] rejected (automation[]
tightening for v1-v3 too — was last-wins); capture: pair written once in pairAutomation[] (pairId,
optional:true), members not duplicated, legacy member volume only when pair has no volume curve,
master only non-empty, old scenes/mix.json stay v3; apply: phase 1 — panAutomation of a link-group
member always error, member automation[] + pair volume conflict (FR-AUT-1), unknown pairId optional
-> warning+skip else error, duplicates error; phase 2 via P2-1a API persist=false, one save if
changed, same-curve no-op, idempotent, automationChanged/anythingChanged/exactFormChanged/
onlyExternalRecipe account for new fields; Outcome counters panAutomation/masterAutomation/
pairAutomation (not printed in mix applied:/toast — follow-up); --apply-mix/MixFileModel.h v1..v4;
scenes work; cheap P2-1a fixes (offsetPairAutomation no-op at clamped shift, duplicates rejected,
reopen masterMuted fail-closed with warning, Session.h:3024 comment). Tests: unit 231 / 84 201
(mix recipe v4 unit 185 assertions); mix recipe v4:* 2/2 (196), automation:* 12/12 (472), recipe
v1-v3/scenes/clipEdits/plugin transfer regress passed; Mac fast-set 3/3, --i18n OK, add_test=12;
pre-existing Mac failure bypass: autosave lifts and restores the monitoring bypass
(test_integration.cpp:27295) is not a regression. Open follow-ups: pair capture canonical with lead
(legacy divergence silently dropped — guard/warning 1b/next); sameAutomationPoints tolerance 1e-4 vs
1e-6; Outcome counters not in toast; sparse optional unknown pair saves; pairAutomation before
cue-return filter; MixRecipeApply.h style; stale v1/v2 comments in MixRecipe.h. Installed build
f52f156 (P2 1a–1d + всё ранее): dmg 3335bcd6... (15 024 934 B, mtime 2026-12-21 18:37:34 MSK,
verify VALID), binary 51fd6e04... (32 420 704 B, --version 0.1.3) — installed — awaiting owner
acceptance; rollback ...20261221T151534Z/ = prior 5bec73a binary f1a69853.... Details EPIC9_GAPS
§5.4z2 / HANDOFF §7.18.
Previously P2-1a DELIVERED: FR-AUT-1/2/5/7
partial — track pan, master volume/pan, linked-pair curves via Session API; AutomationMap.h single
converter; master mute wins in MonitorLimiterPlugin rrsMasterMuted incl. offline render, FR-LIM-5
unchanged; orphan curve warning `warning: ignored orphan automation curve for missing parameter
'<paramID>'`; static setter guards; undo/redo refresh fix. Corrections: FR-AUT-2 — curve via
AutomatableParameter::getCurve() (one per parameter; AutomationCurveList::addCurve is clip
modifiers); FR-AUT-3 — mode per track (Track::automationMode, volume+pan share, master separate;
implementation P2-1b). Tests: unit 230 / 84 016; integration automation:* 10/10 (422), regress 59/59
(2088) / 67/67 (2421); Mac fast-set 3/3, --i18n OK, add_test=12. UX_AUTOMATION.md and
MANUAL_TEST_P2.md are in main. Installed build f52f156 (P2 1a–1d + всё ранее): dmg 3335bcd6...
(15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID), binary 51fd6e04... (32 420 704 B,
--version 0.1.3, GUI not launched) — installed — awaiting owner acceptance; rollback
...20261221T151534Z/ = prior 5bec73a binary f1a69853.... Next P2 sub-packages: 1c recipe v4
(panAutomation[]/masterAutomation/pairAutomation[], pair by pairId) -> 1b modes + write-on-move
(per-track) -> 1d lane UI (64 px, master lane, ui.automationSnap, keys Auto_* projected — not in
code yet) -> 1e verification -> P2-2. Details EPIC9_GAPS §5.4z / HANDOFF §7.17.
ALL CODE IN MAIN: P3 (76cbf02), concert-prep (4f71621), retake/collapse (061a89e), recorder hotfix
(5bec73a, FR-CAP-30/31 DELIVERED, installed 2026-12-20: dmg 76a148de..., binary f1a69853..., awaiting
owner acceptance). Spec 1.23.0 (delivery note; P2-1a, P2-1c and P2-1b delivered; §3.12 partial). FR-CAP-30(reserveFileSpace delta only: macOS F_PREALLOCATE+F_PEOFPOSMODE fst_length=delta, F_ALLOCATEALL;
Linux fallocate FALLOC_FL_KEEP_SIZE idempotent total; low-water step/4 + top-up to written+step
(5 min); reclaimFilePrealloc in assembleChannel ftruncate(size+1)->ftruncate(size), SHA unchanged;
Windows no-op; measurements: mac allocated 8 658 944 before finalize -> 16 384 after, Linux 16 384;
2 h simulation max tail 15 min/channel, 13 ch ~= 1.569 GiB) and FR-CAP-31 channel lock for the
active concertRecorder lifetime (begin/Open -> finalize): Session::isConcertChannelLocked()/
concertChannelLockedMessage(), guards on setInputTrackModel (diff enabled/armed/role/hardwareInput,
add/remove input/track), setTrackArmed(false), setTrackInputMapping, removeInput,
removeUnusedInputs, removeAudioTrack, addAudioTrack, createTrackFromInput, convertTrackToMidi,
updateRoutingSend(REC); allowed Stop/trim/mute/solo/pan/gain/markers/MON/MAIN/rename/model
volume-pan; undo/redo under lock (Session::undo/redo false + locked error, stack untouched; beginConcertRecording clears undo history + begins new transaction; MainComponent undoEdit/redoEdit show localised Concert_ChannelLockedStatus); reclaimFilePrealloc best-effort (open/fstat/first-truncate failure -> warning, channel completed, bytes intact; fail-closed only if size left at size+1); new key Concert_ChannelLockedStatus (only one); files
src/studio/ConcertGuards.h, src/ui/SessionStatusText.h; tests: unit 4x prealloc + concert guards:
lock lifetime + best-effort reclaim (unit prealloc/guard 5 cases / 183 assertions); integration lock
108 assertions; UI lock 29 assertions. Local/105: Mac fast-set 3/3, check_ui_ascii --i18n OK,
add_test=12; Linux 105 Release unit 227 / 83 921, channel-lock 108/108, panel 29/29; gate 2 on
6de3bc3: Release 12/12 (352.61 s) + ASan 12/12 (401.86 s; first ASan failed on stale
test_studio.cpp.o built against removed Concert_ChannelLocked enum — not code). DELIVERED (merge
5bec73a). Follow-ups: setRoutingModel not blocked (REC cells audit-only; add diff-guard if REC becomes
functional); reclaim size->size+1->size (APFS/Linux ok, SHA unaffected; Windows no-op); full
integration cannot run on Mac (CoreAudio headless) — new tests ran on Linux 105. Installed build:
f52f156 (P2 1a–1d + P3 76cbf02 + concert-prep 4f71621 + retake/collapse 061a89e + recorder hotfix
5bec73a) — dmg 3335bcd6418876c426e315aa3bb492e9a072204f6ac0fd7650c8a5c8011c54f6 (15 024 934 B, mtime
2026-12-21 18:37:34 MSK, hdiutil verify VALID), binary
51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b
(32 225 024 B, --version 0.1.3, quarantine removed, volume unmounted), installed — awaiting owner
acceptance (GUI not launched); build: scripts/local-macos-build.sh --jobs 4, configure 7 s, build
7 s (48 steps), tests skipped, ccache 509/1003 (50.75 %), cache 0.7/5.0 GB; rollback
$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261220T185225Z/ (prior 061a89e
binary 4ce12769..., 32 224 704 B, mtime 2026-12-19 15:47:02; 12 backups total, older untouched;
earlier listed 20261219T124659Z/ = 1538df7d... is older). Spec 1.23.0 (P2-1a, P2-1c and P2-1b delivered; FR-CAP-30/31 delivered). Incident 2026-12-19/20 concert-19-12-2026: full session
~/concerts/concert-19-12-2026-full/ 10 ch 3:18:43.94, record.json v3 completed, --verify ok true;
originals unchanged; cleanup 96G -> 49G, 172 GiB free. Candidates for cleanup (owner decision):
concert-19-12-2026 11G, lissa-day-041226 1.8G, rap-061226-* ~1.2G; concert-2026-12-12 19G and
concert-19-12-2026-full DO NOT TOUCH.
Where things are: ~/concerts/concert-2026-12-12 — 11 channels, 3:30:49; live studio =
merged Edit (30 v3 exact scenes: Doob 1-8 + ВОЛЕРУМ/BLOOD 9-30; NB sends disabled; --verify ok,
38 markers; session sha 4773caac..., notes sha 82246dc4...; studio 215M, audiofiles 19G,
mix-work recipes/knowledge/logs, mix-work/reclaim/REPORT.md — no prealloc tail). RELEASE WAS COPIED
BY OWNER AND DELETED FROM studio/Renders/ (2026-12-19; ~65.5 GiB freed, 164 GiB free; old
studio.bak-* and temp artifacts removed; ~/concerts/_acceptance trimmed 687M -> 80K with
BASELINE_XR18.md, baseline-xr18-2026-12-06/, ROUTING_XR18.md). Aftershock 04-08 final:
round dynamics + owner balance (comp outputs owner: mic +1.5...+2.07, git +2.2...+3.22,
bass +2.44/+2.14/0/0; looser thr/ratio/attack; master comp thr .38 ratio .60 out 0), LRA
2.9/2.2/2.7/7.2/3.6, LUFS -13.5, TP -2.1...-4.1. 30 songs, labels/files "121226 Doob <Band> -
<Title>", song 17 cut 364.6097 -> 355.124270833 s; master chain Compressor + AUPeakLimiter(Apple).
Read first: docs/HANDOFF_MIX_MASTERING.md §1, §6.1-6.2, §6.6, §7.7, §7.8, §7.9, §7.10, §7.11,
§7.12, §7.13, §7.14, §11; docs/HANDOFF_NEXT_SESSION.md (compact handoff + orchestrator prompt);
docs/PLAN_STUDIO_LEVEL.md (P0/P0.5/P1 and P3 core done; P3-3/P3-4 UI in review; concert-prep §4.5;
P5 §5.5; then P2, P4, P0.5b); docs/PLAN_MIX_GUI_AGENT.md §5a/§5b; docs/MIXING_GUIDE.md §11.1 and
§6.1; docs/EPIC9_GAPS.md §5.4j-§5.4w, §5.5-5.7; docs/STUDIO_SPEC.md (1.23.0), §3.9-3.13, §12
(D26-D34); docs/DEVELOPMENT.md §1; docs/MANUAL_TEST_C4.md; docs/MANUAL_TEST_CONCERT_PREP.md;
docs/MANUAL_TEST_FX_WINDOWS.md; docs/MANUAL_TEST_I18N.md; docs/MANUAL_TEST_P1.md;
docs/MANUAL_TEST_C3.md.
Queue: (1) OWNER ACCEPTANCE of the installed build f52f156 (P2 1a–1d + P3 + concert-prep + retake/
collapse + hotfix; P2-2a core is in main, not installed; dmg 3335bcd6... 15 024 934 B, mtime 2026-12-21 18:37:34 MSK, hdiutil verify
VALID; binary 51fd6e04... 32 420 704 B, --version 0.1.3, quarantine removed, GUI not launched —
installed — awaiting owner acceptance; rollback ...20261221T151534Z/ = prior 5bec73a binary
f1a69853...) per
MANUAL_TEST_P2.md ([1a]/[1b]/[1c]/[1d], §3b/§3c/§4a + [2-2a] API/tests; [2-2b/c/d] pending),
MANUAL_TEST_CONCERT_PREP.md (base + §3a + §6 hotfix), MANUAL_TEST_C4.md §3a, MANUAL_TEST_P1.md /
MANUAL_TEST_C3.md, MANUAL_TEST_I18N.md, MANUAL_TEST_FX_WINDOWS.md; (2) P2-2 phase 2 after delivered
2a (a666dee): 2c recipe v5 -> 2b write-on-move -> 2d UI lane picker/FX ParamRow -> 2e; then P2-1e
(extra tests/verification/acceptance of P2) -> P4 -> P5 -> P0.5b -> package R -> agent; open
follow-ups as a separate line (P2-2a §7.21, P2-1d §7.20, P2-1b §7.19, P2-1c §7.18, P2-1a §7.17,
hotfix §7.16, retake/collapse
§7.15, concert-prep §7.14, P3-3/P3-4 UI §7.13); optional cleanup candidates concert-19-12-2026
(11G), lissa-day-041226 (1.8G), rap-061226-* (~1.2G) — only on the owner's decision; the macOS
runner fix — after the concert as a separate line.

Verify: scripts/local-macos-build.sh --test (smoke, seconds) -> gate 2: Release + ASan ctest 12/12 on
the 105 box (rsync -a --no-times, isolated dir) -> code-reviewer approve on the exact commit -> owner
acceptance; merge with -s (DCO). CI is OPTIONAL BUT RECOMMENDED: one `gh workflow run ci.yml --ref
main` (workflow_dispatch) per candidate, `gh run watch <id>` (~6 min warm: macOS 1m47s, ubuntu 5m17s,
asan 5m36s, self-hosted on the 105 box + Mac, fast test set on macOS) - not a merge gate, a red
optional run is a finding, not a block; do not re-open the CI question (docs/DEVELOPMENT.md §1,
owner decision 2026-12-15).
```
