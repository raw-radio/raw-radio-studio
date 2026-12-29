# HANDOFF — новая сессия оркестратора (2026-12-30, обновлён)

Компактный снимок состояния проекта `raw-radio-studio` для новой сессии оркестратора. Полный
оперативный снимок — [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) (§1, §6.6,
§7.7–§7.48, §11); статусы пакетов — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) (`§5.4q`–`§5.4z15`,
`§5.6`, `§5.7`), [`EPIC8_GAPS.md`](EPIC8_GAPS.md) (фаза 5c, 0.1.9 закрыл N1–N6); план —
[`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) (§1, §1.5, §1.5b, §2, §2b, §4, §3, §5, §5.5, §5.7, §6, §7);
канон требований — [`STUDIO_SPEC.md`](STUDIO_SPEC.md) (**1.47.1**; **Epic 8 фаза 5c —
delivered in code**, 5c N1–N6 закрыты 0.1.9; автоматизация P2-1/P2-2 доставлена; **MP3-экспорт
доставлен `fe4632f` — 0.1.7 accepted**; **Bézier-усы in/out `3b8f2a5` — 0.1.8 accepted**;
**0.1.9 polish `d12f43c` — merge, сборка/установка pending**).

## 0. Снимок 2026-12-30 (новый) — 0.1.9 (`d27e1e4`, тег `v0.1.9-alpha`) собрана, dmg/AppImage выпущены, 0.1.9 установлена; приёмка владельцу; 0.1.8 принята

> **Knowledge hub (EN):** [`AUDIO_PLAYBOOK.md`](AUDIO_PLAYBOOK.md) (sound: workflows, chains, XR18, pitfalls) · [`DEV_PLAYBOOK.md`](DEV_PLAYBOOK.md) (build/tests/process/repo gotchas) · [`SOURCES.md`](SOURCES.md) (external sources/research) · [`presets/`](presets/README.md) (machine-readable presets) · `scripts/ops-audio/` (pipeline scripts) · skills `audio-playbook`/`studio-dev` (`docs/skills/` + `.opencode/skills/`).
> **Next session:** read `AUDIO_PLAYBOOK.md` + `DEV_PLAYBOOK.md` + this §0 first (token economy; playbooks are EN).

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `d27e1e4`** — `chore(release): bump version to 0.1.9 and add changelog entry` (тег `v0.1.9-alpha` запушен; CMake VERSION 0.1.9); содержит merge `d12f43c` — `merge: 0.1.9 polish — punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard`; ветка `fix/post-0.1.8-polish` от `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` + `6826b2f`; **14 файлов, +1634/−164**: `src/studio/Session.{h,cpp}`, `WavExport.{h,cpp}`, `src/ui/AutomationLaneLayout.h`, `MainComponent.{h,cpp}`, `Timeline.{h,cpp}`, `packaging/linux/make-deb.sh`, `scripts/check-lame-bundle.sh`, `.github/workflows/ci.yml`, `tests/test_integration.cpp`, `tests/test_studio.cpp`; далее docs-коммит установки 0.1.9 (локально, не запушен); ранее `main` HEAD `b3591b5` (0.1.8, тег `v0.1.8-alpha`) |
| Установка | **0.1.9 установлена (devops 2026-12-30)** — сборка чистого снимка `d27e1e4` (`git archive` → `$TMPDIR/opencode/rrs-019-clean`, симлинки `third_party/*`): `scripts/local-macos-build.sh --jobs 4 --test` exit 0, fast-set **3/3** (12 s: unit 5.51 s + concert_check_helpers 0.49 s + ui_ascii 5.15 s; configure 40 s + build 6279 s (342 шага), всего ~1:45:31 на throttled Mac; ccache 2325/6182 hits **37.61 %** (direct 709 / preprocessed 1616), misses 3857, cache 1.8/5.0 GB 36.80 %); бинарь sha256 `2e384078273aab249818746df9ce31b4fd54ca189d5653c660b317c890c8fb48` (33 559 936 B, mtime 2026-12-30 02:09:50 MSK; в dmg/установленный 02:11:54, тот же sha), `--version` 0.1.9, Info.plist 0.1.9/0.1.9; LAME `Contents/Frameworks/libmp3lame.0.dylib` 256 352 B sha `837d68b5…`, `otool -L` → `@rpath/libmp3lame.0.dylib`; dmg `dist/raw-radio-studio-0.1.9-macos-arm64.dmg` — 15 646 771 B, mtime 2026-12-30 02:12:01 MSK, sha256 `5fae52d4c812984a2c08fed810df0ebfb665c2088c8998b5e0b1ac758622cd94`, `hdiutil verify` VALID, guard `check-lame-bundle.sh` OK; в dmg бинарь == сборке, `Contents/Frameworks/libmp3lame.0.dylib`, `otool -L` → `@rpath/libmp3lame.0.dylib`, `LICENSES/` (LAME) + `REBUILD_WITH_LAME.md` + `INSTALL.txt` + `Applications`; том отмонтирован; атомарная замена (`ditto` + `mv`), quarantine снят (`xattr -lr` пуст), sha установленного == dmg, `--version` 0.1.9, `otool -L` → `@rpath/libmp3lame.0.dylib`; GUI не запускался, GUI-процессов нет (`pgrep -x raw-radio-studio` пуст); **installed — awaiting owner acceptance**; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261229T231213Z/` = 0.1.8 `11eca61e…` (подтверждён); оставлены 2 последних бэкапа (0.1.7 `20261228T122533Z`, 0.1.8 `20261229T231213Z`), самый старый 0.1.6 `20261227T180830Z` удалён; **санити строк:** `Curve shape` (1), `Drag to bend the segment. Double-click - linear.` (1), `LAME` (6), `0.1.9` (1); `0.1.8` отсутствует |
| AppImage/deb 0.1.9 (105) | sync `d27e1e4` → `~/projects/raw-radio/src`, Release `build/` (exit 0, ~5 мин), `make-appimage.sh` + `make-deb.sh` с guard (`OK: LAME licensing/packaging invariants hold` ×2) → `~/projects/raw-radio/artifacts/raw-radio-studio-0.1.9-x86_64.AppImage` **17 422 840 B**, mtime 2026-12-30 02:12:40 MSK, sha256 `402ea15b4d8889f5b928d7b42495cbffb95d8ca364ff7ab828c1f66605f011e9` (`--version` 0.1.9; внутри `usr/bin/raw-radio-studio` 39 672 504 B sha `c9a31e7f…`, `usr/lib/libmp3lame.so.0` 333 688 B sha `7d992169…`, NEEDED `libmp3lame.so.0`, RUNPATH `$ORIGIN/../lib`, `nm` без `mpg123_*`, `usr/share/doc/raw-radio-studio/` с `LICENSES/` (LAME-тексты) + `REBUILD_WITH_LAME.md` + `NOTICE` + `LICENSE` + `INSTALL.txt`) и `.deb` `raw-radio-studio-0.1.9-amd64.deb` **14 042 278 B**, mtime 2026-12-30 02:12:49 MSK, sha256 `25f39d425d8743858ed91d5ef0bbcfd3d89f969c93f4b79eae8c3ae8b03f0743` (`usr/lib/raw-radio-studio/libmp3lame.so.0` 344 632 B sha `3c1120ad…`, `LICENSES/LAME-*` + `REBUILD_WITH_LAME.md` + `NOTICE`); оба оставлены в `~/projects/raw-radio/artifacts/` |
| Что вошло (0.1.9) | 0.1.9 polish — без новых фич: **punch safety N1–N6** (`Session::close()` во время punch-записи сохраняет take-клип и запись; Discard в `confirmUnsavedChanges` сохраняет take; per-track coverage вместо глобального `fullCoverage`; junk-порог punch `max(1e-6, minClipSeconds)`; zero-length non-punch (`≤1e-6`) отбрасывается, крошечный ненулевой non-punch сохраняется; `insertPunchClipCopy` + сброс pending-транзакции; `stopRecording` teardown тест), **reopen B1–B4** (matched manifest row сохраняет per-track поля; hardware-only матч — имя = роль манифеста, `armed` не переносится, `engineItemID` только живой трек того же hardware; `enabled/armed/role` только для не-манифестных входов), **automation C1–C8** (один `getPairAutomation`, сброс кэша readout при смене параметра/fx-target/трека, один hit-test на клик, pair fallback/bypass, удалён `shapeHandleSideName`, tie-break in/out = incoming + unit, hover сверяет `selectedPoint`, чистые drag-хелперы), **loop m1/m2/Alt-hover** (no-op loop без dirty/undo, NaN = изменение, `Alt`-hover handle = move-курсор), **MP3/CI** (`make-deb.sh` один `REPO_ROOT`, TP-warning после успешного старта рендера, `setMp3TruePeakCeilingOverrideForTests`, `check-lame-bundle.sh` в CI, `grep -c`) |
| Ревью / гейты | `code-reviewer`: раунд 1 **`approve with comments`** → `6826b2f` → дельта **`approve`**. Гейты на `6826b2f`: Mac fast-set **3/3** (unit 324); `check_ui_ascii.py src --i18n` OK; `add_test=12`; Linux 105 Release **12/12** (534.29 s; unit 324, integration **513**); ASan **12/12** (649.07 s; 0 ASan/LSan); targeted Release `punch*` 37/1052, `recording session reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312; пересборка 0.1.9 на Mac fast-set 3/3, Linux Release build exit 0 |
| Что проверить владельцу (0.1.9) | `MANUAL_TEST_EPIC8.md` `[5]` блок 0.1.9: закрыть сессию (`Close`) во время punch-записи → take сохранён (take-клип + запись в `Renders`/`audiofiles`, нет замьюченного окна без замены); Discard в диалоге несохранённых изменений во время записи тоже сохраняет take; multi-track punch: у трека без take хвост окна звучит (per-track coverage), у трека с полным take мьюты остаются; zero-length non-punch отбрасывается, крошечный ненулевой сохраняется; `Alt`-hover на handle loop band = move-курсор; no-op loop без dirty/undo. `MANUAL_TEST_P2.md` §3d `[2-1d]`: два уса (in/out), tie-break incoming, hover-readout после смены параметра/FX-target/трека. Ранее pending: `MANUAL_TEST_0.1.4.md`, Epic 8 `[3]`/`[4]`/`[5]`, R7 manual, P5, `[1d]` |
| Решения владельца (2026-12-29) | **0.1.6/0.1.7/0.1.8 приняты** (авто-лейн, MP3, 2 уса Bézier — «ок»); **Epic 10 (устройства) отложено**; **loop-record отложено** (дубли клипами/тейками); **XR18 two-pass** (4 FX запись + 4 FX мастер); **knowledge hub** остаётся на EN md-файлах (`AUDIO_PLAYBOOK.md`, `DEV_PLAYBOOK.md`, `SOURCES.md`, `docs/presets/`, `scripts/ops-audio/`, skills); temp-очистка выполнена (rollback оставлены 2 последних: 0.1.7 + 0.1.8); правило CAPTURE (3–10 строк в конце аудио-сессии) |
| Очередь | владелец: **приёмка 0.1.9**; далее хвосты: FR-MX-4 pair write-on-move/mode/pair-strip, курсоры UX §3.3, B4 name-ветка hardware, C7/disabled-курсоры, `check-lame-bundle.sh` проверка наличия утилит, CI-шаг LAME не проверялся в реальном Actions; playback continues/punch-хоткей/MIDI punch/pre-roll; macOS sign/notarization; Epic 6 (позже), Epic 7 (железо), NG12 Assistant (решение); **Epic 10 отложен** |
| Детали | `HANDOFF_MIX_MASTERING.md` §7.48/§1/§11; `CHANGELOG.md` `[0.1.9-alpha]`; `STUDIO_SPEC.md` 1.47.1; `EPIC9_GAPS.md` §5.4z15; `EPIC8_GAPS.md` phase 5; `MANUAL_TEST_EPIC8.md` `[5]`; `MANUAL_TEST_P2.md` §3d `[2-1d]`; `docs/README.md` |

## 0-pre-0.1.9 2026-12-29 — 0.1.9 polish (`d12f43c`) смёржен в `main`; сборка/установка pending; 0.1.8 принята (история)

> **Knowledge hub (EN):** [`AUDIO_PLAYBOOK.md`](AUDIO_PLAYBOOK.md) (sound: workflows, chains, XR18, pitfalls) · [`DEV_PLAYBOOK.md`](DEV_PLAYBOOK.md) (build/tests/process/repo gotchas) · [`SOURCES.md`](SOURCES.md) (external sources/research) · [`presets/`](presets/README.md) (machine-readable presets) · `scripts/ops-audio/` (pipeline scripts) · skills `audio-playbook`/`studio-dev` (`docs/skills/` + `.opencode/skills/`).
> **Next session:** read `AUDIO_PLAYBOOK.md` + `DEV_PLAYBOOK.md` + this §0 first (token economy; playbooks are EN).

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `d12f43c`** — `merge: 0.1.9 polish — punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard`; ветка `fix/post-0.1.8-polish` от `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` + `6826b2f`; **14 файлов, +1634/−164**: `src/studio/Session.{h,cpp}`, `WavExport.{h,cpp}`, `src/ui/AutomationLaneLayout.h`, `MainComponent.{h,cpp}`, `Timeline.{h,cpp}`, `packaging/linux/make-deb.sh`, `scripts/check-lame-bundle.sh`, `.github/workflows/ci.yml`, `tests/test_integration.cpp`, `tests/test_studio.cpp`; + docs-коммит и release-bump **0.1.9** (локально, не запушены); ранее `main` HEAD `b3591b5` (0.1.8, тег `v0.1.8-alpha`) |
| Что вошло (0.1.9, полировка без новых фич) | **Punch safety (5c N1–N6):** `Session::close()` во время punch-записи вызывает `pollModelRecording()` + `finishPunchPrep()` (teardown/capture до `edit.reset()`), сохраняя take-запись и take-клип, безусловный `modelTakeActive=false`; Discard в `confirmUnsavedChanges` во время записи сохраняет take (data priority); `PunchTakeSpan::trackItemID` — per-track coverage (глобальный `fullCoverage` удалён; полный take → мьюты остаются, частичный → хвост/префикс только своего трека); junk-порог punch `max(1e-6, minClipSeconds)`; zero-length non-punch (`≤1e-6`) отбрасывается, tiny ненулевой non-punch сохраняется; `insertPunchClipCopy` + сброс pending-транзакции; `stopRecording` teardown на playing покрыт тестом. **Reopen B1–B4:** matched manifest row сохраняет per-track поля (кроме `index/inputHardware`); hardware-only матч — имя = роль манифеста, `armed` не переносится, `engineItemID` только живой трек того же hardware; `enabled/armed/role` только для не-манифестных входов; seed-имя stale только по строке stale-модели. **Automation C1–C8:** один `getPairAutomation`, сброс кэша readout при смене параметра/fx-target/трека, один hit-test на клик, pair fallback/bypass, удалён `shapeHandleSideName`, tie-break in/out (incoming) задокументирован + unit, hover сверяет `selectedPoint`, чистые drag-хелперы. **Loop:** m1 no-op без dirty/undo, m2 NaN = изменение, `Alt`-hover handle (move-курсор). **MP3/CI:** `make-deb.sh` один `REPO_ROOT`; TP-warning после успешного старта рендера; `setMp3TruePeakCeilingOverrideForTests`; `check-lame-bundle.sh` в CI (build mac/linux + asan; `grep -c`; `find` пусто → exit 1) |
| Ревью / гейты | `code-reviewer`: раунд 1 **`approve with comments`** (блокеров/мажоров нет) → `6826b2f` → дельта **`approve`** (остаточные ниты: `bd.engineItemID` тест слабее; rename манифест-ряда при hardware-only сбрасывается на роль манифеста — отражено в changelog/spec; `check-lame-bundle.sh` «утилита отсутствует» неотличимо от «совпадений нет» — pre-existing; B4 name-ветка; C7-косметика). Гейты на `6826b2f`: Mac fast-set **3/3** (unit **324**); `check_ui_ascii.py src --i18n` OK; `add_test=12`; Linux 105 Release **12/12** (534.29 s; unit 324, integration **513**); ASan **12/12** (649.07 s; 0 ASan/LSan); targeted Release `punch*` 37/1052, `recording session reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312 |
| Установка / статус | **0.1.9 не собрана и не установлена** — нужны сборка (`scripts/local-macos-build.sh --jobs 4 --test` → dmg `packaging/macos/make-dmg.sh`; AppImage/deb на 105), установка и выдача владельцу; **установленная 0.1.8 (`b3591b5`, бинарь `11eca61e…`) — принята владельцем 2026-12-29**; **0.1.6/0.1.7/0.1.8 — accepted**; спека **1.47.1** (статус-пометки FR-REC-7/FR-MX-4/FR-AUT-6/FR-MST-8/NFR-L-6) |
| Что проверить владельцу (0.1.9) | `MANUAL_TEST_EPIC8.md` `[5]` блок 0.1.9: закрыть сессию во время punch-записи → take сохранён (take-клип + запись, нет замьюченного окна без замены); multi-track punch: у трека без take хвост окна звучит; zero-length non-punch отбрасывается; `Alt`-hover на handle loop band = move-курсор; no-op loop без dirty/undo. `MANUAL_TEST_P2.md` 3d `[2-1d]`: два уса (in/out), tie-break incoming, hover-readout после смены параметра/FX-target/трека. Ранее pending: `MANUAL_TEST_0.1.4.md`, Epic 8 `[3]`/`[4]`/`[5]`, R7 manual, P5, `[1d]` |
| Решения владельца (2026-12-29) | **0.1.6/0.1.7/0.1.8 приняты** (авто-лейн, MP3, 2 уса Bézier — «ок»); **Epic 10 (устройства) отложено**; **loop-record отложено** (дубли клипами/тейками); **XR18 two-pass** (4 FX запись + 4 FX мастер); **knowledge hub** остаётся на EN md-файлах (`AUDIO_PLAYBOOK.md` **105 строк**, `DEV_PLAYBOOK.md`, `SOURCES.md`, `docs/presets/`, `scripts/ops-audio/`, skills); **temp-очистка выполнена** (свободно ~170 GiB; rollback 0.1.6/0.1.7 оставлены); правило CAPTURE (3–10 строк в конце аудио-сессии) |
| Очередь | владелец: **сборка/установка 0.1.9 → приёмка**; далее хвосты: FR-MX-4 pair write-on-move/mode/pair-strip, курсоры UX §3.3, B4 name-ветка hardware, C7/disabled-курсоры, `check-lame-bundle.sh` проверка наличия утилит, CI-шаг LAME не проверялся в реальном Actions; playback continues/punch-хоткей/MIDI punch/pre-roll; macOS sign/notarization; Epic 6 (позже), Epic 7 (железо), NG12 Assistant (решение); **Epic 10 отложен** |
| Детали | `HANDOFF_MIX_MASTERING.md` §7.48/§1/§11; `CHANGELOG.md` `[0.1.9-alpha]`; `STUDIO_SPEC.md` 1.47.1; `EPIC9_GAPS.md` §5.4z15; `EPIC8_GAPS.md` phase 5; `MANUAL_TEST_EPIC8.md` `[5]`; `MANUAL_TEST_P2.md` §3d `[2-1d]`; `docs/README.md` |

## 0-pre-0.1.9 2026-12-28 — 0.1.8 (`b3591b5`, тег `v0.1.8-alpha`) собран, dmg/AppImage выпущены, 0.1.8 установлена; приёмка Bézier in/out handles — владельцу; 0.1.6/0.1.7 приняты (история)

> **Knowledge hub (EN):** [`AUDIO_PLAYBOOK.md`](AUDIO_PLAYBOOK.md) (sound: workflows, chains, XR18, pitfalls) · [`DEV_PLAYBOOK.md`](DEV_PLAYBOOK.md) (build/tests/process/repo gotchas) · [`SOURCES.md`](SOURCES.md) (external sources/research) · [`presets/`](presets/README.md) (machine-readable presets) · `scripts/ops-audio/` (pipeline scripts) · skills `audio-playbook`/`studio-dev` (`docs/skills/` + `.opencode/skills/`).
> **Next session:** read `AUDIO_PLAYBOOK.md` + `DEV_PLAYBOOK.md` + this §0 first (token economy; playbooks are EN).

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `b3591b5`** — `chore(release): bump version to 0.1.8 and add changelog entry` (тег `v0.1.8-alpha` запушен; CMake VERSION 0.1.8); содержит merge `3b8f2a5` — `merge: automation lane Bezier handles — incoming + outgoing per point (TE single-scalar segment shape)`; ветка `fix/automation-bezier-handles` от `main` `97e0e59`: `53bac24` `fix(ui): two Bezier handles (in/out) per selected automation point`; **6 файлов, +691/−58**: `src/ui/AutomationLaneLayout.h`, `AutomationLaneModel.h`, `MainComponent.{h,cpp}`, `tests/test_studio.cpp`, `tests/test_integration.cpp`; далее docs-коммит установки 0.1.8 (локально, не запушен); ранее `main` HEAD `bdafaf5` (0.1.7, тег `v0.1.7-alpha`) |
| Баг владельца (0.1.7) / root cause / фикс | automation lane: у выбранной точки один ус, правую точку нельзя согнуть → TE `AutomationCurve` хранит **один** скаляр `curve` (−1…+1) на точку (форма сегмента к следующей); UI рисовал/хитался только исходящий ус (`index+1 < size`). Фикс: `ShapeHandleSide {incoming, outgoing}`, `shapeHandleReferences`/`shapeHandleCurvePointIndex`; in-ус правит `curve` **предыдущей** точки (сегмент слева), out — своей (сегмент справа); first — только out, last — только in, 1 точка — усов нет; позиция = движковый `getBezierHandle`; `shapeHandleHitInfoAxis` (ближайший in/out), `CurveBandHit` + `shapeSelectedPoint`/`shapeSide`; `hitTestCurveBand`/`decideCurveBandMouseDown` различают in/out (приоритет точка → ус → полоса, hover/mouse-down/double-click/cursor/tooltip); `curveForShapeHandleDrag` (50 px = 1.0, −1…+1); paint до 2 ромбов, drag owner/side из hit-теста (in → prev.curve, preview синхронен); **одна undo `Curve shape`**; double-click по in-усу → Linear; `Esc`/клик-вне/смена выделения/lane switch чистят drag; pair/plugin/master лейны — общим путём. **Ограничение движка:** усы одного сегмента (out левой / in правой) — один скаляр, синхронны (независимых in/out-касательных TE не хранит); tie-break при совпадении = incoming |
| Ревью / гейты | `code-reviewer`: **`approve with comments`** (блокеров/мажоров нет; ниты: мёртвый `shapeHandleSideName`; вакуумные координаты «1 точка → усов нет» в integration; проводка `MainComponent` без теста; hover-подсветка не сверяет selectedPoint; tie-break in/out). Гейты на `53bac24`: Mac fast-set **3/3** (unit **323 / 280 851**); Linux 105 Release `ctest` **12/12** (`501.98 s`); ASan **12/12** (`635.41 s`), targeted `automation:*` 45/2480, новый integration ASan 56/56; `add_test=12`; `check_ui_ascii.py src --i18n` OK (новых строк нет — `Auto_ShapeHandleTip`) |
| Установка | **0.1.8 установлена (devops 2026-12-28)** — сборка чистого снимка `b3591b5` (`git archive` → `$TMPDIR/opencode/rrs-018-clean`, симлинки `third_party/*`): `scripts/local-macos-build.sh --jobs 4 --test` exit 0, fast-set **3/3** (15 s; configure 7 s + build 3668 s, всего ~61:30 на throttled Mac; ccache 2089/5627 = 37.12 %, cache 1.7/5.0 GB); бинарь sha256 `11eca61ec4546b3fb9cb16c5343c393eb4d8a5869c5e922d7a16c1a172fd5b8a` (33 559 104 B, mtime 2026-12-28 15:22 MSK, `--version` 0.1.8, Info.plist 0.1.8/0.1.8); dmg `dist/raw-radio-studio-0.1.8-macos-arm64.dmg` — 15 642 590 B, mtime 2026-12-28 15:25:12 MSK, sha256 `68d9ba10000d900cf816f481ef6f08dc34725ff68783cd2444db27aacf621485`, `hdiutil verify` VALID, guard OK, в dmg `LICENSES/` (LAME) + `REBUILD_WITH_LAME.md`, бинарь == сборке, `otool -L` → `@rpath/libmp3lame.0.dylib`; атомарная замена (staging `ditto` + `mv`), quarantine снят (`xattr -lr` пуст), sha установленного == dmg, `--version` 0.1.8, GUI не запускался (`pgrep -x raw-radio-studio` пуст); rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261228T122533Z/` = 0.1.7 `cc27772a…` (33 559 104 B, подтверждён); санити строк: `Drag to bend the segment. Double-click - linear.` + RU «Потяните, чтобы изогнуть сегмент. Двойной клик - линейно.», `Curve shape`, `shapeHandle`, `0.1.8`; `0.1.7` отсутствует; **AppImage 0.1.8 (105)** — 17 426 936 B sha256 `d2614771…`, `--version` 0.1.8, `usr/lib/libmp3lame.so.0` + `LICENSES/` (LAME) + `REBUILD_WITH_LAME.md` внутри, `.deb` 14 014 464 B sha256 `4865a6d4…`; **installed — awaiting owner acceptance** |
| Статус | **0.1.8 — installed — awaiting owner acceptance**; **0.1.6 (auto-lane UX fix + pair trim) и 0.1.7 (MP3-экспорт) — owner accepted** на установленных сборках; ручные приёмки `MANUAL_TEST_MP3.md` (0.1.7) — закрыты принятием; `MANUAL_TEST_P2.md` §3d `[2-1d]` «Два уса Безье (0.1.8)» — pending у владельца; спека **1.47.0** (FR-AUT-6 note; changelog `[1.47.0]`) |
| Что проверить владельцу (0.1.8) | `MANUAL_TEST_P2.md` §3d `[2-1d]` «Два уса Безье (0.1.8)»: внутренняя точка — 2 уса (in/out); правая точка — drag in-уса гнёт левый сегмент; first — только out, last — только in; 1 точка — усов нет; усы одного сегмента синхронны; double-click по любому усу → Linear; `Esc` без undo; undo возвращает форму; track Vol/Pan, plugin, pair, master лейны; удаление точки/смена числа — усы не висят; для 2 точек — у левой out, у правой in. Ранее pending приёмки (`MANUAL_TEST_0.1.4.md`, Epic 8 `[3]`/`[4]`/`[5]`, R7 manual, P5, P2 `[1d]`) |
| Решения владельца (2026-12-27/28) | **0.1.6 и 0.1.7 приняты** (установленные сборки); **Epic 10 / внешние устройства (XR18 devices) — отложено** (FR-RTM-15 остаётся отменённым; при старте Epic 10 обновить спеку: D36/ADR 0008, `xr18_wet_pass.py` TODO, курируемый плагин-сет + closed freeware — отложены вместе с Epic 10); **loop-record — отложено** (владелец пишет дубли клипами/тейками: `Record` с курсора = новый клип-тейк `<сессия>_<трек>_Take_<n>.wav`, прежние целы, список в подсказке имени трека/notes.json; `dupe`-трек с того же входа); **XR18 схема: two-pass — 4 FX при записи + 4 FX при работе/экспорте**, multi-pass reamping (N раундов) — опционально позже (`docs/AUDIO_PLAYBOOK.md` 103 строки, `docs/presets/xr18-master-chain.json`); **knowledge hub** (EN): `AUDIO_PLAYBOOK.md` (103), `DEV_PLAYBOOK.md` (63), `SOURCES.md` (70), `docs/presets/` (`concert-mix-v8.json`, `rap-vocal-v2.json`, `xr18-vocal-chain.json`, `xr18-master-chain.json`, README), `scripts/ops-audio/` (22 скрипта + README), skills `audio-playbook`/`studio-dev`; **остаёмся на md-файлах, без БД**; правило CAPTURE (3–10 строк в конце аудио-сессии) |
| Очистка (2026-12-27) | удалены `~/concerts/concert-19-12-2026` (11 ГБ, аварийная исходная), `concert-19-12-2026-full/delivery/` (старый v2-рендер), `studio.before-fix/mix`, `.bak-20261226T192153Z`, probe-рендеры (v6/v7-probe, retagtest), temp `recording-reopen-repro`/`concert-recover-015`, rollback 0.1.4; позже созданы новые delivery: `~/concerts/concert-19-12-2026-full/delivery/mp3/` (БИ, 15 MP3 v8), `~/concerts/rap-061226-delivery/` (25 MP3 V2+fade, пересобраны) |
| Очередь | владелец: приёмка 0.1.8 (Bézier in/out handles) → хвосты: FR-MX-4 pair write-on-move/mode/стрип; 5c N1–N6 + playback continues/hotkey/MIDI punch/pre-roll; 5a/5b ниты, `pendingTakeFiles`, `stopRecording` teardown, `-Wshadow`; reopen-fix 5 миноров; automation-ниты (двойной `getPairAutomation`, ключ кэша readout, двойной hit-test, fallback на клампнутом pan, `shapeHandleSideName`, tie-break in/out, покрытие MainComponent-проводки); MP3 мелочи (двойной `REPO_ROOT` в make-deb, `showStatus`-перетирание, условный TP-warning integration тест); `check-lame-bundle.sh` не в CI workflow; macOS sign/notarization; Epic 6 (позже), Epic 7 (железо), NG12 Assistant (решение); temp cleanup (`rrs-01x-clean`, smoke, `final*-wav`, `v8-final-*`); **Epic 10 — отложен** |
| Детали | `HANDOFF_MIX_MASTERING.md` §7.47/§1/§11; `CHANGELOG.md` `[0.1.8-alpha]`; `STUDIO_SPEC.md` 1.47.0; `UX_AUTOMATION.md` §8.3; `MANUAL_TEST_P2.md` §3d `[2-1d]`; `EPIC9_GAPS.md` §5.4z14; `docs/README.md` |

## 0-pre-0.1.8 2026-12-27 — 0.1.7 (`bdafaf5`, тег `v0.1.7-alpha`) собрана, dmg/AppImage выпущены, 0.1.7 установлена; приёмка MP3 — владельцу (история)

> **Knowledge hub (EN):** [`AUDIO_PLAYBOOK.md`](AUDIO_PLAYBOOK.md) (sound: workflows, chains, XR18, pitfalls) · [`DEV_PLAYBOOK.md`](DEV_PLAYBOOK.md) (build/tests/process/repo gotchas) · [`SOURCES.md`](SOURCES.md) (external sources/research) · [`presets/`](presets/README.md) (machine-readable presets) · `scripts/ops-audio/` (pipeline scripts) · skills `audio-playbook`/`studio-dev` (`docs/skills/` + `.opencode/skills/`).
> **Next session:** read `AUDIO_PLAYBOOK.md` + `DEV_PLAYBOOK.md` + this §0 first (token economy; playbooks are EN).

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `bdafaf5`** — `chore(release): bump version to 0.1.7 and add changelog entry` (тег `v0.1.7-alpha` запушен; CMake VERSION 0.1.7); содержит merge `fe4632f` (`merge: MP3 export in the studio — LAME 3.100 (LGPL, shared lib), ID3v2.3, verified 320 kbps companion for mix renders`; ветка `feat/mp3-export` от `a9415cd`: `25f56aa` (build: vendor LAME + лицензии + упаковка + REBUILD guide) + `f13d01a` (feat: ID3v2.3, `LameEncoder`, `Mp3Export`, `ExportSettings`) + `ac9902d` (feat: `RegionExport`/CLI/GUI) + `ef4bff4` (review fix); **90 файлов, +33122/−118**); далее docs-коммит установки 0.1.7 (локально, не запушен) |
| Установка | **0.1.7 установлена (devops 2026-12-27)** — сборка чистого снимка `bdafaf5` (`git archive` → `$TMPDIR/opencode/rrs-017-clean`, симлинки `third_party/*`): `scripts/local-macos-build.sh --jobs 4 --test` exit 0, fast-set **3/3** (10.55 s; configure 19 s + build 2417 s, всего ~40:47; ccache 1803/4983 = 36.18 %, cache 1.7/5.0 GB); бинарь sha256 `cc27772a51d0182756ab2c5a18da0deae1817fb65778c298b0dfd420ea5b2be3` (33 559 104 B, `--version` 0.1.7, Info.plist 0.1.7/0.1.7); LAME `Contents/Frameworks/libmp3lame.0.dylib` (256 352 B sha `837d68b5…`), `otool -L` → `@rpath/libmp3lame.0.dylib`, `nm` без `mpg123_*`; dmg `dist/raw-radio-studio-0.1.7-macos-arm64.dmg` — 15 641 339 B, mtime 2026-12-27 21:08:14 MSK, sha256 `d56a348a817b3b02e1db8373667e07c6e88dbd4fe96ccaeec70ce7c0cdf15b25`, `hdiutil verify` VALID, guard OK; в dmg `LICENSES/` (LAME-LGPL-2.0/LGPL-2.1/LAME-LICENSE-NOTE) + `REBUILD_WITH_LAME.md`; атомарная замена, quarantine снят (`xattr -lr` пуст), sha установленного == `cc27772a…`, GUI не запускался, `pgrep` пуст; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261227T180830Z/` = 0.1.6 `83e48d44…` (33 406 096 B, подтверждён); **installed — awaiting owner acceptance** |
| Smoke MP3 (установленный бинарь, headless) | копия `~/concerts/rap-061226-nik-7` → `$TMPDIR/opencode/rrs-017-smoke/rap-mp3` (оригинал не тронут): `--open-project … --mp3-tags '{"title":"RAW Smoke 0.1.7",…}' --export-session …/out/mix.wav` → `mix.mp3` 9 257 445 B sha256 `92303454…`, `mix.wav` 66 645 608 B, `mix.report.json`; `ffprobe`: mp3 48 kHz stereo 320 kbps, 231.432 s (WAV 231.408 s, +0.024 s = 1 кадр); mutagen 1.48.1: ID3v2.3 `(2,3,0)`, `TIT2/TPE1/TALB/TRCK 1/1/TYER/TCON/COMM`, после ID3 (`FF FB`), без Xing/Info; `ffmpeg ebur128`: I −14.1 LUFS, TP −1.0 dBFS; `report.json` `mp3.measured.valid=true` LUFS −14.126 / TP −0.9958 dBTP (TP-warning +0.0042 над −1.0; WAV −1.000 dBTP — эталон); `studioVersion 0.1.7` |
| AppImage 0.1.7 (105) | sync `bdafaf5` → `~/projects/raw-radio/src`, Release `build/`, `make-appimage.sh` + `make-deb.sh` с guard (20:27:28–20:32:47 MSK): `~/projects/raw-radio/artifacts/raw-radio-studio-0.1.7-x86_64.AppImage` — 17 418 744 B, mtime 20:32:39, sha256 `dc71aee7ef2ec2ce1567a21cdd334a7c952e1733b00f5f30482ecc77fc83f639` (`--version` 0.1.7; внутри `usr/lib/libmp3lame.so.0` 333 688 B, `LICENSES/` с LAME, `REBUILD_WITH_LAME.md`, NEEDED `libmp3lame.so.0`, `mpg123_*` нет) + `.deb` 14 023 146 B sha256 `52660c9a…` |
| Что вошло | MP3 320 kbps CBR + ID3v2.3 рядом с WAV для микса (сессия/регион; GUI `Export mix`/`Export WAV`/`Export region`, CLI `--export-session`/`--export-regions`), по умолчанию ON (`rrsExportSettings.mp3Enabled`, отсутствие → on); LAME 3.100 encoder-only отдельной shared lib (`raw_radio_lame`: dmg/deb/AppImage, dynamic link, `mpglib`/`frontend` исключены) + лицензии `LICENSES/LAME-*`/`LGPL-2.1.txt` + `NOTICE`/`DEPENDENCIES.md`/`REBUILD_WITH_LAME.md` + guard; свой ID3v2.3 writer (заголовок synchsafe, размеры кадров plain BE; `TIT2,TPE1,TPE2,TALB,TRCK,TYER,TCON,COMM`, Latin-1/UTF-16LE+BOM); кодирование из mastered WAV, decode + скан всех фреймов + окно длительности, fail-closed; отчёт `mp3{…}` + TP-warning при активном потолке; `Export settings...` диалог (440×384, тумблер default ON + 7 тегов); CLI `--mp3`/`--no-mp3`/`--mp3-tags` (title только session); stems/multitrack/A-B — WAV only |
| Ревью / гейты | `code-reviewer`: раунд 1 `changes requested` (B1 synchsafe frame size vs plain v2.3; B2 GUI одиночный регион №2+ `trackTotal`; M1 `--mp3-tags title` с `--export-regions`; миноры) → `ef4bff4` → дельта **`approve`** (остаточные миноры: USAGE/CHANGELOG — docs-коммит; AppImage пересобрать до релиза). Гейты: Mac fast-set **3/3** (build 1120 s), dmg smoke OK; `check_ui_ascii.py src --i18n` OK; `add_test=12`; Linux 105 Release `ctest` **12/12** (529.46 s), unit **322 / 280 794**, integration **500**; ASan `ctest` **12/12** (637.80 s, 0 ASan/LSan), targeted 6/6+6/6; deb+guard OK; mutagen 1.46.0 подтвердил теги (64/130, `TRCK 1/1`) |
| Статус | **0.1.7 — installed — awaiting owner acceptance**; MP3-экспорт (merge `fe4632f`) — в установленной сборке; спека **1.46.0** (NG11 переписан, FR-MM-13/FR-MST-7 пересмотрены, новые FR-MST-8, NFR-L-6, D35, ADR 0007) |
| Что проверить владельцу | перезапустить GUI и принять **MP3-экспорт по `docs/MANUAL_TEST_MP3.md` `[M0]`–`[M6]`**: M0 артефакт/LAME (`otool -L` → `@rpath/libmp3lame.0.dylib`, dylib в Frameworks, About-строка LAME 3.100, `LICENSES/`), M1 `Export settings…` (тумблер default ON, 7 тегов, валидация, undo/save), M2 GUI `Export WAV`/`Export region`/`Export mix` (WAV+report+MP3, регион №2+ `TRCK 2/N`, выкл → нет `mp3` в report), M3 формат/теги/длительность (320 CBR 48k stereo; ID3v2.3, кириллица, ≥128 байт; длительность WAV+1..2 кадра; без Xing/Info), M4 true-peak/отчёт (TP ≤ −1.0 при активном потолке, warning), M5 CLI (`--no-mp3`/`--mp3`/`--mp3-tags`/`--export-regions`/exit 2; stems/multitrack WAV only), M6 регрессии (без MP3 WAV/report прежние) → ранее pending приёмки (`MANUAL_TEST_0.1.4.md`, Epic 8 `[3]`/`[4]`/`[5]`, R7 manual, P5, P2 `[2-1d]`) |
| Очередь | владелец: приёмка 0.1.7 (`MANUAL_TEST_MP3.md`) → далее **Epic 10 devices** (FR-RTM-15 отменено — отдельный scope); pair write-on-move/mode/strip (FR-MX-4) |
| Детали | `HANDOFF_MIX_MASTERING.md` §7.46/§1/§11; `CHANGELOG.md` `[0.1.7-alpha]`; `STUDIO_SPEC.md` 1.46.0; `docs/USAGE_RU.md` §21; `docs/MANUAL_TEST_MP3.md`; `docs/adr/0007-mp3-encoding-lame.md`; `docs/README.md` |

## 0-pre-0.1.7 2026-12-27 — 0.1.6 (`a9415cd`, тег `v0.1.6-alpha`) собрана и установлена; приёмка — владельцу (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `a9415cd`** — `chore(release): bump version to 0.1.6 and add changelog entry` (тег `v0.1.6-alpha` запушен; CMake VERSION 0.1.6); содержит merge `8b836d4` (automation lane UX fix + linked-pair fader/pan/wheel trim: `53f274e`+`0dce37b`+`44ef266`, ревью `approve`, ASan 12/12 на `44ef266`) + docs `cb460b9`; далее docs-коммит установки 0.1.6 (локально, не запушен). **Внимание:** в основном рабочем дереве с 16:46 параллельная сессия ведёт незакоммиченную ветку `feat/mp3-export` (MP3/LAME-экспорт, 25 modified + 16 untracked) — в установленную 0.1.6 **не входит** |
| Установка | **0.1.6 установлена (devops 2026-12-27)** — сборка чистого снимка `a9415cd` (`git archive` → `$TMPDIR/opencode/rrs-016-clean`, симлинки `third_party/*`; первая сборка в основном дереве упала на линковке integration из-за WIP параллельной сессии): `scripts/local-macos-build.sh --jobs 4 --test` exit 0, fast-set **3/3** (13.29 s; configure 123 s + build 5959 s, всего 6099 s ≈ 1:41:39; полная пересборка 308 шагов; ccache 1703/4604 = 36.99 %, cache 1.6/5.0 GB); бинарь sha256 `83e48d449a2448aa3651b459d879f08d2a58b578392b6abf64c71b438cf3c1df` (33 406 096 B, `--version` 0.1.6, Info.plist 0.1.6/0.1.6); dmg `dist/raw-radio-studio-0.1.6-macos-arm64.dmg` — 15 423 291 B, mtime 2026-12-27 18:41:47 MSK, sha256 `5a59c3271e1037e1133968ab5e88ec0bf144b1285f0be1b4c682d3d6bfe1f35a`, `hdiutil verify` VALID; атомарная замена, quarantine снят (`xattr -lr` пуст), GUI не запускался, sha установленного == `83e48d44…`; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261227T154212Z/` = 0.1.5 `c0e30bd` (бинарь `17c660aa…`, 33 387 632 B); **installed — awaiting owner acceptance** |
| Санити строк | установленный бинарь: `Curve shape`, `Track belongs to a linked pair; use the pair automation API.`, `This linked pair has no {label} automation to trim.`, `Offset`/`pair`/`volume`/`automation` (транзакция `Offset pair volume|pan automation` собирается `automationTransactionName("Pair", parameter, "Offset")`), `0.1.6`; `0.1.5` отсутствует |
| Что проверить владельцу | перезапустить GUI и принять фикс auto-lane + pair: **auto-lane** — пустая lane показывает пунктирный baseline текущего уровня + pill; снап значения (volume 0.5 дБ / `Shift` 0.1; pan 0.05 / 0.01; normalized 0.01 / 0.001), магнит к baseline ±2 px, `Alt` отключает сетку/снап/магнит, `Shift`-драг ×0.1, горизонтальный драг не меняет значение, hover-readout `время  значение`; **усы Bézier** — ручка берётся мышью, drag `c` −1…+1, одна undo `Curve shape`, double-click Linear, `Esc` отмена, 1 точка — без ручки; **pair fader/pan/wheel** — фейдер/pan/колесо участника связанной пары в Read+play подкручивает кривую пары без ошибки `Track belongs to a linked pair…`, одна undo `Offset pair volume|pan automation`, один save, пустой жест no-op, без кривой — static, запись/рендер/open pass/нет группы — отказ; регрессия `[1d]`; чек-лист — `MANUAL_TEST_P2.md` §3d `[2-1d]` (pending) |
| Статус | 0.1.6 — **installed — awaiting owner acceptance**; фикс auto-lane + pair (merge `8b836d4`) — в установленной сборке; ручные приёмки `[2-1d]`/`MANUAL_TEST_0.1.4.md`/Epic 8 `[3]`/`[4]`/`[5]` — pending у владельца |
| Очередь | владелец: приёмка 0.1.6 (auto-lane + pair, регрессия `[1d]`) → далее pair write-on-move/mode/стрип (FR-MX-4 follow-up), курсоры UX §3.3, ниты ревью; параллельная сессия `feat/mp3-export` (MP3/LAME-экспорт) — отдельным пакетом, в 0.1.6 не входит |
| Детали | `HANDOFF_MIX_MASTERING.md` §1/§7.45/§11; `CHANGELOG.md` `[0.1.6-alpha]`; `MANUAL_TEST_P2.md` §3d; `UX_AUTOMATION.md` §8.2; `docs/README.md` |

## 0-pre-0.1.6 2026-12-27 — automation lane UX fix + linked-pair fader/pan/wheel trim (merge `8b836d4`); нужна сборка 0.1.6 (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `8b836d4`** — `merge: automation lane UX fix (baseline/readout, value snap, Bezier handle drag, linked-pair fader trim)` (`--no-ff --signoff`; ветка `fix/automation-lane-ux` от `main` `bf29413`: `53f274e` `fix(ui): automation lane baseline, value snap/readout and Bezier handle drag` + `0dce37b` `fix(mixer): trim linked-pair curve from member fader/pan/wheel (FR-MX-4)` + `44ef266` `fix(review): pair gesture in-place from base, lane hover/readout and hit-test cleanups`; **10 файлов, +1480/−165**; `src/studio/Session.{h,cpp}`, `src/ui/AutomationLaneLayout.h`, `AutomationLaneModel.h`, `MainComponent.{h,cpp}`, `MixerPanel.{h,cpp}`, `tests/test_integration.cpp`, `tests/test_studio.cpp`) + текущий docs-коммит и release-bump **0.1.6** (локально, не запушены); ранее `c0e30bd` (0.1.5, тег `v0.1.5-alpha`) |
| Баги владельца 0.1.5 / фикс | (1) пустая volume-lane не показывала кривую/уровень → пунктирная **baseline текущего уровня + pill** (track/master/pair/plugin; кэш `refreshAutomationLaneCaches`, инвалидация change-сообщениями; скрыто при `busy`/нет цели; `Auto_EmptyLane` сохранён); (2) грубый шаг → **снап значения**: volume 0.5 дБ (`Shift` 0.1), pan 0.05 (`Shift` 0.01), normalized 0.01 (`Shift` 0.001); магнит к baseline ±2 px; `Alt` отключает сетку/снап/магнит; `Shift`-драг ×0.1 (было ×0.25); горизонтальный драг значение не меняет; hover-readout `время  значение` (кэш, тултип, пересчёт на `Shift`/`Alt`, кламп, `mouseExit`); новых i18n-ключей нет (49 `Auto_*`); (3) Bézier-ручка не бралась мышью (`selectTrack`/`clearAutomationSelection` до hit-теста) → `selectTrack` только при смене трека, hit-тест по `selectedBefore`, общий `autolane::hitTestCurveBand`/`automationCurveHitAt` (точка → ручка → полоса), `decideCurveBandMouseDown`; drag `c` −1…+1, undo `Curve shape`, double-click=Linear, `Esc`; 1 точка — без ручки; (4) ошибка `Track belongs to a linked pair; use the pair automation API.` → **pair fader/pan/wheel trim (FR-MX-4 partial):** `beginPairAutomationOffsetGesture`/`offsetPairAutomation`/`endPairAutomationOffsetGesture`, in-place `setPointValue` от `pairBasePoints`+`pairRequestedDelta`, одна undo `Offset pair volume|pan automation`, один save, пустой жест no-op; отказы recording/rendering/open pass/нет группы/нет кривой; `MixerPanel` `hasStripAutomationCurve`; без кривой — static; generic track API участнику отказывает; write-on-move пары по-прежнему запрещён (P2-1b) |
| Ревью / гейты | `code-reviewer`: раунд 1 `changes requested` (M1 clear+add на каждый move → in-place; миноры) → `44ef266` → дельта **`approve`** (ниты: двойной `getPairAutomation` в begin; ключ кэша readout без identity; двойной hit-test за клик; fallback на клампнутом pan; доки). Гейты на `44ef266`: Mac fast-set **3/3** (build 569 s); `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`; **ASan 105: полный `ctest` 12/12 `612.06 s`**, unit **318 / 278 962**, `automation:*` **44/44 (2423)** ×3, unit `automation*` 13/13, pair gesture 118/118, lane mouse flow 33/33. Флейк: один прогон `automation:*` 43/44 (имя кейса не восстановлено, лог обрезан), затем 3×44/44 и полные прогоны зелёные — невоспроизведён; `playback_selftest` известный флейк (11/12 → повтор 12/12) |
| Установка / статус | **Установленная 0.1.5 (`c0e30bd`, бинарь `17c660aa…`, dmg `3ee00f4b…`) фикса НЕ содержит** — нужна сборка **0.1.6** (release-bump в CMake/строках версии/CHANGELOG — этим пакетом) + dmg/установка + выдача владельцу; ручные проверки `MANUAL_TEST_P2.md` §3d `[2-1d]` — **pending у владельца**; `installed 0.1.5 — awaiting owner acceptance` |
| Очередь | **сборка 0.1.6 → dmg → установка → выдача владельцу** (проверка `MANUAL_TEST_P2.md` §3d `[2-1d]`: baseline/pill, snap/магнит/Alt/Shift, hover-readout, ручка/Linear/Esc, pair fader/pan/wheel с кривой без ошибки и 1 undo, без кривой static; регрессия `[1d]`) → приёмка P2 на 0.1.6; далее — pair write-on-move/mode/стрип (FR-MX-4 follow-up), курсоры UX §3.3, ниты ревью; остальная очередь без изменений (владелец: `MANUAL_TEST_0.1.4.md`, Epic 8 manual `[3]`/`[4]`/`[5]`, R7 manual; P5-1/P5-2/P5-4 owner acceptance; очистка кандидатов — только по решению владельца) |
| Детали | `HANDOFF_MIX_MASTERING.md` §7.45/§1/§11; `EPIC9_GAPS.md` §5.4z12; `STUDIO_SPEC.md` 1.45.0; `CHANGELOG.md` `[0.1.6-alpha]`; `MANUAL_TEST_P2.md` §3d; `UX_AUTOMATION.md` §8.2; `USAGE.md`/`USAGE_RU.md` §13; `docs/README.md` |

## 0-pre-0.1.6 2026-12-26 — 0.1.5 (`c0e30bd`, тег `v0.1.5-alpha`) собрана, установлена; восстановление/verify обоих концертов выполнено; приёмка — владельцу (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `c0e30bd`** — `chore(release): bump version to 0.1.5 and add changelog entry` (тег `v0.1.5-alpha` запушен; CMake VERSION 0.1.5); содержит merge `7577cca` (recording-session reopen fix: `0a4f7cc`+`259d1fa`+`e348ba7`, ревью `approve`, ASan 12/12 на `e348ba7`) + docs `a3fc570` |
| Установка | **0.1.5 установлена (devops 2026-12-26)** — `scripts/local-macos-build.sh --jobs 4 --test` exit 0, fast-set **3/3** (configure 10 s + build 5636 s + test 11 s, всего ~1:34:19; полная пересборка 267 шагов из-за смены версии в CMake; ccache 1425/3893 = 36.60 %, cache 1.4/5.0 GB); бинарь sha256 `17c660aa4cd66df4e40a53f5f0f489eb97cec8eca031b1e29b18f022fcfc598f` (33 387 632 B, `--version` 0.1.5, Info.plist 0.1.5/0.1.5); dmg `dist/raw-radio-studio-0.1.5-macos-arm64.dmg` — 15 416 212 B, mtime 2026-12-26 19:21:32 MSK, sha256 `3ee00f4b0e6362b33e2df5da7eb50ec13bab0da23a9295c39cf35fb0fbb0a8dc`, `hdiutil verify` VALID; atomic swap, quarantine снят (`xattr -lr` пуст), GUI не запускался; **installed — awaiting owner acceptance**; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261226T162146Z/` = 0.1.4 `aed06c0` (бинарь `b90c55e0…`) |
| Восстановление концертов | **выполнено headless CLI (без `--rebuild-from-record`), оба `--verify` → `ok:true`:** `concert-19-12-2026` — `tracks:13`, clips 13/13, offset 0, length 6134.972, модель hw 1..12,14, `repaired 12 concert clip(s)…`; `concert-19-12-2026-full` — `tracks:10`, clips 10/10, offset 0, length 11923.943, модель hw 1..5,9..12,14, `dro`/`efir_mic` вернулись, `mic_1`/`Track 10`/дублей нет, бэкап `session.tracktionedit.bak-20261226T192153Z` (reconcile прошёл на авто-открытии последней сессии `--help`-пробой — см. §1/§7.44); сырьё (`record.json`, `audiofiles/`, `journal.jsonl`) не изменилось; `studio.before-fix` не трогались. Логи: `$TMPDIR/opencode/concert-recover-015/`. Детали — `HANDOFF_MIX_MASTERING.md` §7.44 |
| Статус | 0.1.5 — **installed — awaiting owner acceptance**; recording-session reopen fix — в установленной сборке (санити-чек строк: `no layout changes were applied`, `Session track layout repaired`, ` Preserved `, `--rebuild-from-record`); ручные приёмки `[3]`/`[4]`/`[5]` и `MANUAL_TEST_0.1.4.md` — **pending у владельца** |
| Очередь | **владелец: перезапуск GUI + приёмка** (концерты `concert-19-12-2026`/`-full` открыть и послушать, `MANUAL_TEST_0.1.4.md`) → финальная приёмка Epic 8 фаза 5d / опц. финальный dmg; `rap-*`/`lissa-day-041226` — по желанию; `concert-2026-12-12` — только после `cp -R studio studio.before-fix`; R7 acceptance — ручной; in-app Assistant — отдельным решением (NG12); P5-1/P5-2/P5-4 — owner acceptance; очистка кандидатов R — только по решению владельца |
| Детали | `HANDOFF_MIX_MASTERING.md` §7.44/§7.43/§1/§11; `CHANGELOG.md` `[0.1.5-alpha]`; `docs/README.md` |

## 0-pre-0.1.5 2026-12-26 — recording-session reopen fix (баг 0.1.4) доставлен (`7577cca`); новая сборка + переустановка → восстановление концертов → приёмка 0.1.4 (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `7577cca`** — `merge: recording-session reopen fix — clip offsets, stale input model, legacy rails (reconcile/remap)` (ветка `fix/recording-session-reopen` от `main` `3409c12`: `0a4f7cc` `fix(session): repair recording-session reopen (trim offset, stale model, legacy rails)` + `259d1fa` `fix(session): address review of recording-session reopen (M1 + minors)` + `e348ba7` `fix(session): keep user input tracks/model rows on reopen (M1 residual + minors)`; **8 файлов, +2541/−146**; `src/studio/InputTrackModel.{h,cpp}`, `src/studio/Session.{h,cpp}`, `src/main.cpp`, `tests/test_integration.cpp`, `tests/test_studio.cpp`, `tests/check_rebuild.py`) + текущий docs-коммит (локально, не запушен); ранее `main` HEAD `aed06c0` (0.1.4, тег `v0.1.4-alpha`) и `e7781fd` (Epic 8 фаза 5c) |
| Ревью | `code-reviewer` reopen-fix: раунд 1 **`changes requested`** (M1 + миноры) → `259d1fa` → дельта changes (M1 residual) → `e348ba7` → дельта #2 **`approve`** (5 миноров-не-блокеров: per-track manifest rows при replace; enabled/armed со stale-модели на manifest-инпуты; fail-closed только reconcile; edge stale≤2 + user `Track N`; тест-пробелы per-track/disabled/validate) |
| Гейт 2 (ASan) | на `e348ba7` (105): сборка `rc=0`, полный `ctest` **12/12**, **612.22 s**; integration `--count` **492**; targeted 15 кейсов passed; ASan/LSan чисто |
| Числа | Mac fast-set **3/3** (10.23 s); unit `--count` **316**; `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`; integration **492** (было 481); unit +`matchesChannelLayout`/inputs[]/repair (106 assertions) |
| Что вошло | `remapConcertClipsToCanonical` (владелец клипа по `rrsStudioChannel` + exact/имя/стем/роль, NFC/NFD, `efir_mic` > `mic`, misplaced удаляются, `preserveSync=true`, looped не тронуты, идемпотентно); `reconcileConcertTracks` (legacy input-rails → playback, удаление только stale input, вставка playback в порядке каналов, бэкап `session.tracktionedit.bak-<UTC>` до деструктива, fail-closed); модель `adoptConcertInputModel`/`repairLegacyConcertInputs`/`replaceConcertInputModelPreservingUsers` (пользовательский `Track N` с клипом переживает reopen); `InputTrackModel::matchesChannelLayout`; `restoreLinkGroups` по channel identity/роли; `writeStudioNotes` `leadRole`; `persist=false` без мутаций; `rebuildFromRecordingJson` (уникальные бэкапы + откат); CLI `--rebuild-from-record <concert-root>`; GUI Rebuild (Inputs/Tracks) |
| Баг 0.1.4 | установленная сборка 0.1.4 (`aed06c0`; бинарь `b90c55e0…`, dmg `c42ec699…`) **содержит баг recording-session reopen**: `concert-19-12-2026` (13ch, аварийная запись) — «звук только на tom2» (offset ≈5791.85 с у 9 каналов: `setEnd(..., preserveSync=false)` в remap; дефект с R2-A3d `66ea413`, не регрессия 0.1.4); `concert-19-12-2026-full` (10ch, 3:18:44) — позиционный маппинг при 8 playback + 2 stale input → `mic_1`/`Track 10`, потеряны `dro`/`efir_mic`, клипы задвоены со сдвигом 1. **Требуется новая сборка с фиксом (`7577cca`+) и переустановка** (версия/тег — решение владельца/оркестратора) |
| Восстановление концертов | бэкапов `.bak*` в `concert-19-12-2026/studio` и `concert-19-12-2026-full/studio` нет; оба `studio/` перезаписаны 0.1.4 (26.12 11:02–11:08). Шаги: (1) `cp -R studio studio.before-fix` для обеих сессий (и для `concert-2026-12-12` перед открытием); (2) установить сборку с фиксом; (3) открыть обе сессии — фикс совместим с испорченными `studio/` и чинит на месте (13ch: 12 клипов offset=0/length 6134.972, 13 legacy input → playback, 13 каналов hw 1..12,14; -full: 2 stale удалены, `dro`/`efir_mic` возвращены, 7 misplaced удалены, 10 треков × 1 клип, hw 1..5,9..12,14, pair_aux+pair_hat); (4) опц. Rebuild / `--rebuild-from-record ~/concerts/<slug>`; (5) `--verify` → `ok:true` (`tracks:10`/`tracks:13`, clips 10/10 и 13/13). Сырьё не меняется. Подробно — `HANDOFF_MIX_MASTERING.md` §7.43 |
| Прочие сессии | `rap-061226-*` (21) 3ch `completed`, открытые в v0.1.3 — 3 трека × 1 клип, offset 0, 1 link-group — чисто; смешанные/legacy (риск до фикса): `lisa-5` (4 трека, 1 rail), `nik-1` (6 треков, 3 rails), 3-input у `lisa-2`/`lisa-5`/`nik-1`/`nik-6`/`nik-7`; не открывались: `leha-2`, `nik-2`, `nik-3-2`, `nik-3-2-2`, `nik-4`, `nik-5`, `nik-6-1`; `lissa-day-041226` чисто; `concert-2026-12-12` (11ch, 3:30:50) — 11 playback + `Reverb` + лишний input `mic_1` (из 1-input модели), 32 региона, `mix/regions`, `mix-work/`, бэкап `bak-20261217T075336Z`; 0.1.4 не открывала — открывать после фикса с `cp -R studio studio.before-fix` |
| Установка | 0.1.4 (`aed06c0`) установлена 2026-12-25 (dmg `c42ec699…`, бинарь `b90c55e0…`) — **содержит баг**; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261225T135813Z/` (prior `a1dbdf4`/`a922bbe`, тоже без фикса); новая сборка с фиксом — по решению владельца |
| Статус | recording-session reopen fix — **delivered in code** (merge `7577cca`); Epic 8 фаза 5c — delivered in code; **5d** — docs/manual `[5]`/финальная приёмка pending; ручные приёмки `[3]`/`[4]`/`[5]` и `MANUAL_TEST_0.1.4.md` — **pending у владельца** |
| Очередь | **новая сборка с фиксом (`7577cca`+) → переустановка → восстановление/verify концертов владельца → приёмка `MANUAL_TEST_0.1.4.md`** → финальная приёмка Epic 8 фаза 5d / опц. финальный dmg; R7 acceptance — ручной; in-app Assistant — отдельным решением (NG12); P5-1/P5-2/P5-4 — owner acceptance; очистка кандидатов R — только по решению владельца |
| Follow-up'ы (не блокеры) | 5 миноров дельта-ревью reopen-fix #2; реальное прослушивание/GUI-волны headless не проверялись; `concert-19-12-2026-full/studio/notes.json` — возможно `pair_aux.leadRole="aux_r"` (косметика); ранее N1–N6 5c |
| Детали | `HANDOFF_MIX_MASTERING.md` §7.43/§1/§11; `CHANGELOG.md` `[Unreleased]`; `docs/README.md` |

**Стартовый промпт (reopen-fix / сборка + восстановление, 2026-12-26):**

```text
Repo: raw-radio-studio, main HEAD 7577cca (merge: recording-session reopen fix — clip offsets,
stale input model, legacy rails (reconcile/remap); branch fix/recording-session-reopen from main
3409c12: 0a4f7cc + 259d1fa + e348ba7; 8 files, +2541/-146; src/studio/InputTrackModel.{h,cpp},
Session.{h,cpp}, src/main.cpp, tests/test_integration.cpp, tests/test_studio.cpp,
tests/check_rebuild.py) + current docs commit (local, not pushed). Review code-reviewer: round 1
changes requested (M1 + minors) -> 259d1fa -> delta changes (M1 residual) -> e348ba7 -> delta #2
APPROVE (5 non-blocking minors). Gate 2 ASan on e348ba7 (105): build rc=0, full ctest 12/12,
612.22 s, integration 492, targeted 15 passed; Mac fast-set 3/3 (10.23 s), unit --count 316,
check_ui_ascii.py src --i18n OK, add_test=12. Installed 0.1.4 (aed06c0; binary b90c55e0...,
dmg c42ec699...) CONTAINS THE BUG: concert-19-12-2026 (13 channels, emergency recording,
channel lengths differ in journal, take.trimmed up to 294478672 frames = 6134.972 s) "sound
only on tom2" — remapConcertClipsToCanonical trimmed via Clip::setEnd(..., preserveSync=false)
-> Tracktion shifted offset by oldLen-newLen (9 channels oldLen 572487504 -> canonical
294478672, offset ~5791.85 s; tom2 203.669; mic 1.301; bass 2.261; git 0), clip read tail/EOF;
defect since R2-A3d 66ea413 (not a 0.1.4 regression); concert-19-12-2026-full (10 channels:
bd, dro, tom1-3, aux_l, aux_r, hat_l, hat_r, efir_mic; hw 1..5,9..12,14; 3:18:44 = 11923.943 s)
— mic_1/Track 10 appeared, mic_1 plays hat, Track 10 = efir_mic, dro/efir_mic lost, clips
doubled shifted by 1 due to positional mapping channels[i]->audioTracks[i] with 8 playback + 2
stale inputs from stale 2-input inputTrackModel. Fix: remap owner by rrsStudioChannel +
exact/name/stem/role priority, misplaced removed, geometry clamped preserveSync=true, looped
untouched, idempotent; reconcileConcertTracks converts legacy input rails to playback, removes
only stale inputs, inserts missing playback tracks in channel order with backup
session.tracktionedit.bak-<UTC> first (fail-closed); model adopt/repair/replace preserving user
input tracks (incl. Track N); restoreLinkGroups by channel identity/role; leadRole as channel
role; persist=false mutates nothing; rebuildFromRecordingJson backups+rollback; CLI
--rebuild-from-record <concert-root>; GUI Rebuild. Needs: new build with fix (7577cca+) ->
reinstall -> owner recovery/verify of concerts (see HANDOFF_MIX_MASTERING.md 7.43: no .bak*
backups; studio/ overwritten by 0.1.4 26.12 11:02-11:08; cp -R studio studio.before-fix;
open both sessions = repairs in place; optional Rebuild; verify ok:true tracks:10/13) ->
MANUAL_TEST_0.1.4.md acceptance (pending owner) -> Epic 8 phase 5d final acceptance.
Details: HANDOFF_MIX_MASTERING.md 7.43/1/11, HANDOFF_NEXT_SESSION.md, CHANGELOG.md
[Unreleased], docs/README.md.
```

## 0-пред-reopen-fix 2026-12-26 — Epic 8 фаза 5c (punch-in/out) — delivered (`e7781fd`); 5d (docs/manual `[5]`/финальная приёмка) next (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `aed06c0`** — `chore(release): bump version to 0.1.4 and add changelog entry` (тег `v0.1.4-alpha`, CMake VERSION 0.1.4); ранее **`main` HEAD `e7781fd`** — `merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording, auto-stop, loop-band UI)` (`--no-ff --signoff`; ветка `feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210` `feat(studio): E8-5c punch-in/out plan, Session API, recording, auto-stop and loop-band UI` + `6a4c58e` (tests/probe adaptation) + `cf3b768` `fix(studio): E8-5c review — effective punch window, prep auto-restore, overlapping clips, raw engine probes` + `6b0f693` `fix(studio): E8-5c delta review — partial-take punch restore, plan cleanup, test stability`; **10 файлов, +4401/−17**; новый `src/studio/PunchPlan.h`); ранее merge `cc9cc0c` (5b: `feat/e8-5b-loop-band` от `2ebc069`: `2d86720` + `831676a`; 11 файлов, +2038/−54; `src/ui/TimelineLoopBand.h`), merge `116a4dd` (5a: `0bdd55c` + `6d69c9c`; 8 файлов, +1825/−8; `src/studio/LoopRangeMath.h`), merge `e82514c` (4: `0c521f6`; 12 файлов, +1272/−46), merge `6a80bec` (3b: `9949f5e`; `InputMeterPairs.h`), merge `678374a` (3a: `ab6ed79` + `05aaa7b`; `RuntimeDiagnostics.h`), docs `e319528`, merge R7 `338ca03`; + текущий docs-коммит (локально, не запушен) |
| Ревью | `code-reviewer` 5c: раунд 1 **`changes requested`** (B1 partial punch оставлял немую дыру `[in,cursor)`; B2 стоп/отказ до захвата звука оставлял окно замьюченным; B3 два перекрывающихся клипа на armed-треке — второй мьютился целиком; B4 потеряны сырые engine-probe факты P5/P6/P10b/P11b; миноры) → `cf3b768` → дельта #1 **`changes requested`** (R1 ручной stop внутри окна оставлял немой хвост окна; M1–M6) → `6b0f693` → дельта #2 **`approve`** (N1–N6 — не блокирующие follow-up'ы) |
| Гейт 2 (ASan) | на `6b0f693` (105): сборка **`rc=0`**; полный `ctest` **12/12**, **602.32 s** (integration 543.69 s, unit 7.59 s); unit **316 / 278 897**; integration **481** кейс; targeted `punch*,loop band*,loop range*,record refused*,WavExport*` **51/51 (1380 asserts)**; Release targeted **51/51**, регресс `timeline:*,engine self-stop*,loop points survive*,WavExport*` **21/21 (477)** |
| Числа | Mac fast-set **3/3**; `python3 tools/check_ui_ascii.py src --i18n` → OK; `add_test=12`; 5a/5b-тесты не изменены (дифф аддитивный); unit **316** (было 310), integration **481** (было 448) |
| Unit-тесты | новые: punch plan splits/mute/effective window/overlapping clips, cursor zones, menu state, label rect, EN/RU; integration 13+ кейсов: set/guards/mutual exclusion/clear/dirty/open reset; writes only window + undo/redo; partial from inside; cursor beyond → rewind; count-in; multi-track; legacy/MIDI/concert отказы; engine refusal rollback + restore; manual stop mid-window tail audible + `WavExport`; stop на punch-in без zero-length; already-muted no empty transaction; overlapping clips both split; auto-stop at punch-out; stopping before punch-in no clip; second tick no double-insert; punch+`WavExport`; raw probe-кейсы 5 шт. + Session-path P1–P11 |
| Что вошло | **`src/studio/PunchPlan.h`** (pure, `juce_core`): `minWindowSeconds=1.0`, `engineDeadZoneSeconds=0.5`, `engineRewindSeconds=1.0`, `engineRewindThresholdSeconds=0.1`, `autoStopEpsilonSeconds=1e-6`; `ClipSpan`, `SplitPoint{clipIndex,time}`, `Plan{splitPoints, muteClipIndices}` (per clip); `effectivePunchWindow(cursor, window)` = `[max(window.start, punchResolvedStart(cursor,window)), window.end]` (partial из курсора внутри окна → `[cursor,out]`; dead-zone курсор → `[cursor, end]`-кламп); `planPunchWindow` (резы строго внутри клипа с margin, касание — не overlap; уже muted не включаются; все перекрывающиеся клипы); `punchWindowUsable(range, min=1.0)`; `punchCursorZone`/`punchDeadZone`/`punchResolvedStart`; `shouldAutoStopPunchRecording`; `clipOverlapsWindow`; `loopband::LoopMenuState` расширен (`punchArmed`, `punchToggleEnabled`), `loopMenuState(hasRange, looping, punchArmed, punchUsable)`, `punchLabelMinWidth=32`, `punchLabelRect`. **Session API:** `setPunchInOutEnabled(bool, String& error)` / `isPunchInOutEnabled()`; флаг = `Edit::recordingPunchInOut` (TRANSPORT state, persist, `markAsChanged()` только при фактической смене, без undo); guards: нет сессии / запись+pass / A-B (действие `"change punch in/out"` + RU) / concert RECORDING; взаимоисключение: `setPunchInOutEnabled(true)` при `looping` выключает looping; `setLoopEnabled(true)` при armed punch → отказ `Engine_LoopWhilePunch`; `clearLoopRange` сбрасывает и punch; `setLoopRange` при armed punch разрешён (окно <1 с — отказ на `record()`); open reset сбрасывает флаг (точки сохраняются). **`record()` с punch armed** (guard'ы до любых мутаций pass-state; первым — 5b-guard `Engine_RecordWhileLooping`): concert → range (`Engine_PunchRangeRequired`) → окно <1 с (`Engine_PunchRangeTooShort`) → мёртвая зона `[loopEnd−0.5, loopEnd+0.1)` (`Engine_PunchBeforePunchOut`) → legacy/MIDI-armed (`Engine_PunchLegacyUnsupported`; MIDI-only → legacy-путь, MIDI+model → отказ всего прохода). **Prep** (model audio armed): `preparePunchTracks` по эффективному окну — split в in/out + mute окна, **одна undo-транзакция «Punch in/out»** (лениво, один `commitStructural` до roll), без pass-мьютов (`beginRecordPassMutes` не вызывается — pre/post звучат), трекинг собственных мьютов (`punchPrepMutedClips`); при `≥ loopEnd+0.1` — `setPosition(loopStart−1.0)` (прежняя позиция восстанавливается при отказе движка); отказ движка после prep → откат pass-state + восстановление prep-мьютов. **Восстановление при неполном покрытии** (`finishPunchPrep`): полное покрытие тейком — мьюты остаются; иначе (early stop до/внутри окна, отказ движка, self-stop/device-loss, stop в середине окна) tracked prep-клипы: без пересечения с тейком → размьют целиком; частичное → разрез по границам тейка (с `minClipSeconds`) + размьют незакрытых кусков, покрытый остаётся muted; пользовательские mute не трогаются; zero-length take (`≤1e-6`) отбрасывается; `close()` восстанавливает/сохраняет через `finishPunchPrep`; `createOrOpenEdit` сбрасывает prep-состояние; live-клип и `getActiveTake()` клампятся к `[max(punchIn,loopStart), min(pos,loopEnd)]`. Prep — undoable (детерминированно 2 шага), флаг — не undo. **Авто-стоп:** `pollPunchRecording()` в `timerCallback` (10 Hz, message thread) перед `pollModelRecording()`: armed && recording && !rendering && `livePosition ≥ loopEnd` (eps 1e-6) → **полный `Session::stop()`** (идемпотентно; тихо, без статус-ключа). **UI:** ПКМ-меню band — loop toggle (disabled при armed punch) / **Arm punch in/out** (disabled, если окно <1 с) / **Disarm punch in/out** / Clear; индикация armed punch — заливка как active + рамка и торцы `brand::error` 1 px + подпись `PUNCH` (7 px mono, ширина ≥32 px, all-caps токен как `REC`) + tooltip; клик по телу band при armed → ошибка в `onLoopStatus`; жесты/приоритеты 5b, scrub/Shift/marker/zoom/snap не тронуты; кнопки в transport-row и хоткея нет |
| i18n | Engine: `Engine_PunchWhileRecording`, `Engine_PunchInConcertTake`, `Engine_PunchRangeRequired`, `Engine_PunchRangeTooShort`, `Engine_LoopWhilePunch`, `Engine_PunchBeforePunchOut`, `Engine_PunchLegacyUnsupported`; Timeline: `Timeline_LoopMenuPunchEnable`/`Disable`, `Timeline_LoopStatusPunchOn`/`Off`, `Timeline_LoopBandPunchTooltip`; RU-переводы + RU-словарь A/B (`"change punch in/out"`) |
| Отклонения/решения | Авто-стоп всегда полный (транспорт останавливается на punch-out; «playback continues» — follow-up), тихий, eps 1e-6; тик 10 Hz — при задержке тика клип всё равно клампится к `[in,out]`. Min окно **1.0 с** (движковый порог punch-out 0.5 с); `setLoopRange` при armed punch допускает <1 с — отказ на `record()`/меню. Prep: одна undo-транзакция; undo-стек детерминирован (2 шага: restore/prep при неполном покрытии; prep/тейк при успехе); prep-мьюты восстанавливаются при завершении без полного покрытия (включая mid-window stop и engine refusal). Zero-length take отбрасывается (ко всем model-текам — N5); файл тейка остаётся на диске. Legacy/MIDI-armed → отказ; concert RECORDING → отказ; обычная концертная студийная сессия loop playback допускает, punch-запись — нет. `PUNCH`-подпись 7 px mono (band 6 px) |
| Решения | **Decision A:** v1 = loop playback + punch; **loop-record отложен**; per-phase dmg нет; **переустановка приложения обязательна** |
| Установка | **новая сборка `aed06c0` (тег `v0.1.4-alpha`, CMake VERSION 0.1.4) установлена (devops 2026-12-25) — переустановка выполнена**: dmg `dist/raw-radio-studio-0.1.4-macos-arm64.dmg` (15 399 818 B, mtime 2026-12-25 17:36:17 MSK, sha256 `c42ec69964aaf2141e3b20563c9be6ff8ec43999c6a7782eab8263ba73576220`, `hdiutil verify` VALID); binary `b90c55e08f9eb167aede3d24c08ee09b01c29a9f56c2dcbacf080067ef862e83` (33 350 896 B, mtime 2026-12-25 17:33:34, `--version 0.1.4`, Info.plist 0.1.4), quarantine снят (`xattr -lr` пуст), GUI не запускался; **содержит E8-3/3b/4/5a/5b/5c + R7 + P2/P4/P5/P0.5b** (санити-чек строк: `Stop loop playback before recording`, `Arm punch in/out`/`Disarm punch in/out`, `Punch in/out доступен только для аудиодорожек входа`, `--export-context`/`studio/mentor/context.json`/`docs/MIXING_GUIDE.md` + sha гида `840f92b4…bc0c9`, `Snap off`); **installed — awaiting owner acceptance**; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261225T135813Z/` (prior `a1dbdf4`/`a922bbe`, binary `d0d09ea9…`); старая dmg `c167ee3d…` — история |
| Статус | Epic 8 фаза 5c — **delivered in code** (merge `e7781fd`); **фаза 5 (5a/5b/5c) — code complete**; остаток — **5d**: docs/manual `[5]` (финальные чек-пункты), финальная приёмка владельца, опциональный финальный dmg из `main` по решению владельца; ручные приёмки `[3]`/`[4]`/`[5]` — **pending у владельца**; per-phase dmg нет |
| Follow-up'ы (не блокеры) | **N1** `close()` при активном punch-roll оставляет замьюченное окно на диске (нет capture/save); **N2** `close()` между `stop()` и тиком `pollModelRecording` → возможен дубль old+take при save; **N3** глобальный `fullCoverage` (любой take) вместо per-track на multi-track; **N4** порог junk `1e-6` vs margin `1e-3`; **N5** junk-drop для всех model-теков (вне 5c) + сиротский файл; **N6** `ensureTransaction` до вставки; ранее: playback continues на punch-out, хоткей/кнопка punch, MIDI punch, pre-roll отдельно от count-in, undo-transaction границы (350 ms), 5a/5b nit-ы, `pendingTakeFiles`, teardown `stopRecording` на играющем транспорте |
| Статусы/спека | `STUDIO_SPEC.md` **1.44.0** (delivery note Epic 8 phase 5c; changelog `[1.44.0]`, FR-REC-7 v1 punch delivered/loop-record deferred); `EPIC8_GAPS.md` фаза 5c; `MANUAL_TEST_EPIC8.md` `[5]` (5c-чек-пункты, pending у владельца); `EPIC8_UX_SPEC.md` статус-блок; `PLAN_STUDIO_LEVEL.md` §5; `HANDOFF_MIX_MASTERING.md` §7.42/§1/§11; `docs/README.md`; `USAGE.md`/`USAGE_RU.md` |
| Очередь | **5d** (docs/manual `[5]` → финальная приёмка → опц. финальный dmg/переустановка по решению владельца); ручные приёмки `[3]`/`[4]`/`[5]` pending; R7 acceptance — ручной; **in-app Assistant — отдельным решением владельца (NG12)**; P5-1/P5-2/P5-4 — owner acceptance; P5-2 remote/Linux/CI — владелец; очистка кандидатов R — только по решению владельца |
| Ручная приёмка 0.1.4 | по `docs/MANUAL_TEST_0.1.4.md` (**397 TC**: все функции 0.1.4 vs 0.1.3 + E8-3/4/5a/5b/5c + R7 + регрессия), статус **pending у владельца**; установка 0.1.4 выполнена (`aed06c0`/`v0.1.4-alpha`), rollback `…20261225T135813Z/` |
| Детали | `EPIC8_GAPS.md` (фаза 5c); `HANDOFF_MIX_MASTERING.md` §7.42; `MANUAL_TEST_EPIC8.md` `[5]`; `EPIC8_UX_SPEC.md`; `STUDIO_SPEC.md` 1.44.0; `docs/README.md`; `USAGE.md`/`USAGE_RU.md` |

**Стартовый промпт (Epic 8 фаза 5d / финал, 2026-12-25):**

```text
Repo: raw-radio-studio, main HEAD e7781fd (merge: Epic 8 phase 5c — punch-in/out (plan, Session
API, recording, auto-stop, loop-band UI); --no-ff --signoff; branch feat/e8-5c-punch from main
415d04f: b02a3f0 (probe E8-5c.0) + 9cf3210 + 6a4c58e + cf3b768 + 6b0f693; 10 files, +4401/-17;
new src/studio/PunchPlan.h) + current docs commit (local, not pushed). Earlier: merge cc9cc0c
(5b: feat/e8-5b-loop-band from 2ebc069: 2d86720 + 831676a; 11 files, +2038/-54;
src/ui/TimelineLoopBand.h), merge 116a4dd (5a: 0bdd55c + 6d69c9c; 8 files, +1825/-8;
src/studio/LoopRangeMath.h), merge e82514c (4: 0c521f6; 12 files, +1272/-46), merge 6a80bec
(3b), merge 678374a (3a), R7 merge 338ca03. Epic 8 phase 5 (5a/5b/5c) CODE COMPLETE. 5c delivered:
PunchPlan.h pure (minWindowSeconds 1.0, engineDeadZoneSeconds 0.5, engineRewindSeconds 1.0,
engineRewindThresholdSeconds 0.1, autoStopEpsilonSeconds 1e-6; ClipSpan, SplitPoint, Plan;
effectivePunchWindow [max(window.start, punchResolvedStart(cursor,window)), window.end];
planPunchWindow cuts strictly inside a clip with margin, touching not overlap, already muted
excluded, all overlapping clips; punchWindowUsable; punchCursorZone/punchDeadZone/
punchResolvedStart; shouldAutoStopPunchRecording; clipOverlapsWindow; LoopMenuState extended
punchArmed/punchToggleEnabled; loopMenuState(hasRange, looping, punchArmed, punchUsable);
punchLabelMinWidth=32; punchLabelRect). Session API setPunchInOutEnabled(bool, String& error) /
isPunchInOutEnabled(); flag Edit::recordingPunchInOut (TRANSPORT state, persists, markAsChanged
only on actual change, no undo); guards no session / recording+pass / A-B (action "change punch
in/out" + RU) / concert RECORDING; setPunchInOutEnabled(true) turns looping off;
setLoopEnabled(true) under armed punch refused Engine_LoopWhilePunch; clearLoopRange disarms
punch; setLoopRange under armed punch allowed (<1 s refused at record()); open resets flag.
record() with punch armed (before any pass-state mutation; Engine_RecordWhileLooping first):
concert -> Engine_PunchRangeRequired -> window <1 s -> Engine_PunchRangeTooShort -> dead zone
[loopEnd-0.5, loopEnd+0.1) -> Engine_PunchBeforePunchOut -> legacy/MIDI-armed ->
Engine_PunchLegacyUnsupported. Prep preparePunchTracks on effective window: split at in/out +
mute window in ONE undo transaction "Punch in/out" (lazy, one commitStructural before roll), no
pass mutes (beginRecordPassMutes not called), own-mute tracking punchPrepMutedClips; >=
loopEnd+0.1 setPosition(loopStart-1.0); engine refusal after prep -> pass-state rollback + prep
mute restore; finishPunchPrep: full coverage -> mutes stay; otherwise restore uncovered pieces
(split at take edges with minClipSeconds; covered piece stays muted; user mutes untouched;
zero-length take <=1e-6 dropped); close() restores via finishPunchPrep; createOrOpenEdit resets
prep; live clip + getActiveTake() clamped [max(punchIn,loopStart), min(pos,loopEnd)]. Auto-stop:
pollPunchRecording 10 Hz in timerCallback before pollModelRecording; armed && recording &&
!rendering && livePosition >= loopEnd (eps 1e-6) -> full Session::stop() (idempotent, silent).
UI: band right-click menu loop toggle (disabled while armed) / Arm punch in/out (disabled if
window <1 s) / Disarm punch in/out / Clear; armed indication active-strength fill + brand::error
1 px frame + end posts + PUNCH caption 7 px mono (min width 32 px) + tooltip; click band body
while armed -> error via onLoopStatus; no transport-row button/hotkey. i18n Engine
Engine_PunchWhileRecording/Engine_PunchInConcertTake/Engine_PunchRangeRequired/
Engine_PunchRangeTooShort/Engine_LoopWhilePunch/Engine_PunchBeforePunchOut/
Engine_PunchLegacyUnsupported; Timeline Timeline_LoopMenuPunchEnable/Disable,
Timeline_LoopStatusPunchOn/Off, Timeline_LoopBandPunchTooltip EN/RU. Review 5c: round 1 changes
requested (B1 partial punch hole [in,cursor); B2 stop/refusal left window muted; B3 overlapping
clips second muted whole; B4 lost raw probe facts P5/P6/P10b/P11b; minors) -> cf3b768 -> delta
#1 changes requested (R1 manual stop inside window left silent tail; M1-M6) -> 6b0f693 -> delta
#2 APPROVE (N1-N6 non-blocking). Gate 2 ASan on 6b0f693 (105): build rc=0; full ctest 12/12,
602.32 s (integration 543.69 s, unit 7.59 s); unit 316 / 278 897; integration 481 cases;
targeted punch*,loop band*,loop range*,record refused*,WavExport* 51/51 (1380 asserts); Release
targeted 51/51, regress timeline*,engine self-stop*,loop points survive*,WavExport* 21/21 (477);
Mac fast-set 3/3; check_ui_ascii.py src --i18n OK; add_test=12; 5a/5b tests unchanged (additive).
Deviations: auto-stop full stop (playback continues at punch-out — follow-up), silent, eps
1e-6; 10 Hz tick; min window 1.0 s; prep one undo transaction, deterministic undo stack (2
steps); prep mutes restored on incomplete coverage; zero-length take dropped for all model takes
(N5); legacy/MIDI-armed refused; concert RECORDING refused; ordinary concert studio session
allows loop playback, not punch recording; PUNCH caption 7 px mono. Remaining: 5d — manual [5]
on a build from e7781fd+ (MANUAL_TEST_EPIC8.md [5] 5c checks: arm/disarm in band menu, PUNCH/
frame/tooltip, record from cursor before window writes only window and pre/post audible,
partial punch from cursor inside, auto-stop at punch-out (transport stops), cursor in dead
zone/beyond (rewind), stop before punch-in and mid-window -> window not silent, count-in, 2
armed tracks, overlapping clips, undo/redo prep, concert RECORDING/legacy MIDI refused, window
<1 s refused, re-record over already muted, reopen flag reset/points kept, EN/RU strings, old
band gestures/zoom/scrub/markers/Shift-export intact); final owner acceptance; optional final
dmg from main by owner decision. Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B), binary
d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B, --version
0.1.3) does NOT contain E8-3/E8-4/E8-5 or R7 — REINSTALL REQUIRED; rollback
$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/ (prior
f52f156). Manual acceptance [3]/[4]/[5] PENDING (owner); R7 acceptance manual (owner); in-app
Assistant separate owner decision (NG12); P5-1/P5-2/P5-4 owner acceptance. Follow-ups N1-N6 +
earlier (playback continues at punch-out, punch hotkey/button, MIDI punch, pre-roll separate
from count-in, undo-transaction boundaries, 5a/5b nits, pendingTakeFiles, stopRecording
teardown). Documents: STUDIO_SPEC.md 1.44.0 (delivery note Epic 8 phase 5c; changelog [1.44.0],
FR-REC-7 v1 punch delivered/loop-record deferred), EPIC8_GAPS.md phase 5c,
MANUAL_TEST_EPIC8.md [5], EPIC8_UX_SPEC.md status block, PLAN_STUDIO_LEVEL.md,
HANDOFF_MIX_MASTERING.md 7.42/1/11, HANDOFF_NEXT_SESSION.md, docs/README.md, USAGE.md/
USAGE_RU.md.
```

---

## 0-пред-Epic8-5c 2026-12-25 — Epic 8 фаза 5b (loop band в ruler + record-while-looping guard) — delivered (`cc9cc0c`); 5c next (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `cc9cc0c`** — `merge: Epic 8 phase 5b — loop band gestures/UI and record-while-looping guard (E8-5b)` (`--no-ff --signoff`; ветка `feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720` `feat(studio): Epic 8 phase 5b — loop band in ruler + record guard while looping` + фикс ревью `831676a` `fix(studio): Epic 8 phase 5b review — rollback tests, band/marker priority, minors`; **11 файлов, +2038/−54**; новый `src/ui/TimelineLoopBand.h`); ранее merge `116a4dd` (5a, `0bdd55c` + `6d69c9c`; 8 файлов, +1825/−8; `LoopRangeMath.h`), merge `e82514c` (4, `0c521f6`; 12 файлов, +1272/−46; `TimeGridSnap.h`, `TimelineRulerControls.h`), merge `6a80bec` (3b, `9949f5e`; `InputMeterPairs.h`), merge `678374a` (3a, `ab6ed79` + `05aaa7b`; `RuntimeDiagnostics.h`), docs `e319528`, merge R7 `338ca03`; + текущий docs-коммит (локально, не запушен) |
| Ревью | `code-reviewer` 5a: дельта-ревью **`approve`** (nit-ы m1–m3 необязательные). 5b: 1-й раунд **`changes requested`** (M1 потеряно покрытие rollback-веток Defect 1 после guard; M2 конфликт band с маркерами в 6 px полосе; миноры) → `831676a` → дельта **`approve`** (нит-ы косметические) |
| Гейт 2 (ASan) | на `831676a` (105): сборка **rc=0**; полный `ctest` **12/12**, **553.41 s** (integration 495.64 s, unit 7.69 s); unit **310 / 276 895**; integration **448** кейсов; targeted новых/затронутых **11/283** passed |
| Числа | Mac fast-set **3/3** (`raw_radio_studio_tests`, `concert_check_helpers`, `ui_ascii`); `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12` |
| Что вошло | **`src/ui/TimelineLoopBand.h`** (pure, `juce_graphics`): band 6 px высотой, отступ 2 px сверху (строки y 2..7), жесты body/create/toggle только в 6 px полосе; handles `▼` **8×8** (визуал y1..9), hit-зоны ±8 px по x от края, hit-строки **y 1..8** (`inHandleRows()`); `resolveGesture()` — приоритет controls (`[-][Fit][+]`/snap-чип) → `Shift`-выбор → loop handle-зоны (resize; `Alt` = move) → marker → band body (toggle / `Alt`-move / create на пустой полосе) → scrub; disabled/no-edit → `none`; `Alt` вне полосы не меняет поведение; `loopMenuState()`; общий `loopband::dragThresholdPx = 3` (дубль из `Timeline.h` удалён). **Короткий диапазон:** ширина `< 16 px` → зона делится пополам (левая = `resizeStart`, правая = `resizeEnd`, toggle недоступен); ровно 16 px — обычная ветка «ближний край». **`Timeline.{h,cpp}`:** band — idle `accent`@18 %, активный loop playback `accent`@30 % + 2 px accent-полоса по низу, handles `accent` full, **band рисуется под маркерами**; подписи тиков/маркеров сдвинуты на `y+9`; жесты: drag handle → resize (`LoopRangeMath`, `Session::setLoopRange`), `Alt`+drag band/handle → move, drag по пустой полосе → новый range, клик по телу → toggle (`setLoopEnabled`), ПКМ → меню «Turn loop playback on/off» + «Clear loop range» (`clearLoopRange`; скрыто при `!hasRange && !looping`); `Esc` отменяет незавершённый press (применённые live-изменения не откатываются); курсоры/тултип; hover — тот же `resolveGesture`; ошибки/статусы через `onLoopStatus` → `showStatus` (EN-ошибки движка локализуются); `MainComponent` подписывает `onLoopStatus`, `timeline.repaint()` после open. **`Session.{h,cpp}` — guard `record()` при loop playback:** отказ ДО любых изменений pass-state (mutes/gate/automation write/model flag/`pendingTakeFiles`/`recordSerial`), общий для model и legacy; EN `"Stop loop playback before recording. Loop recording is not available yet."` (`Engine_RecordWhileLooping`), RU «Остановите воспроизведение по кругу перед записью. Запись в loop-режиме пока недоступна.»; ветки `describeEngineRecordRefusal()` оставлены defensive/diagnostic mirror (недостижимы через `record()`); новые публичные test-хуки `getRecordSerialForTest()`/`hasPendingTakeFilesForTest()` |
| i18n | 1 engine-ключ (`Engine_RecordWhileLooping`) + 8 `Timeline_Loop*` (EN/RU) |
| Тесты | unit — геометрия band/handles, приоритет всех владельцев (граница 6 px, y=1/8 handle, body 2..7, overlapping handles, controls/snap поверх band, disabled/no-edit → none, Alt), short-range split, `loopMenuState`, EN/RU-ключи; integration — drag create/resize/Alt-move/clamp/toggle + ошибка «Set a loop range first.» → callback; приоритет вне полосы (scrub, Shift, marker drag, zoom/snap, Alt); open с сохранённым range → band виден; marker flag выигрывает у band body, loop handle — у маркера; hover/Esc/disabled mid-drag/ПКМ-меню; **M1-фикс:** reachable engine-refusal rollback-тесты (model merge mode, legacy MIDI) + recovery; три 5a-теста «record refused (short loop / loop+punch / legacy)» переведены на studio-guard; model self-stop заменён на seek (`setPositionSeconds(0.1)`) |
| Отклонения от `EPIC8_UX_SPEC.md` §7 | active fill 30 % + 2 px accent-полоса (idle 18 %); клик по телу range = toggle (отмена `Esc`); ПКМ-меню (toggle/clear; скрыто при `!hasRange && !looping`); подписи тиков/маркеров на `y+9`; нет текстовых подписей `loop-in`/`loop-out` (только `▼` 8×8); приоритет handle → marker → body (маркер выигрывает у body/create/toggle, handle-зона — у маркера; band под маркерами); hit-строки handle y 1..8 (body/create/toggle только 6 px, y 2..7); короткий диапазон (<16 px) — split без toggle; горизонтальная hit-зона handle ±8 px; `Esc` отменяет незавершённый press без отката применённых live-изменений |
| Решения | **Decision A:** v1 = loop playback + punch; **loop-record отложен**; 5b реализовал guard `record()` при `looping` (`Engine_RecordWhileLooping`); per-phase dmg нет |
| Установка | установленная сборка (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) **E8-3/E8-4/E8-5 и R7 не содержит**; installed — awaiting owner acceptance; новая dmg — по решению владельца; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/` (prior `f52f156`) |
| Статус | Epic 8 фаза 5b — **delivered in code** (merge `cc9cc0c`); остаток фазы 5: **5c punch-in/out UI/behavior**, **5d docs/приёмка/финальный dmg**; ручная приёмка `MANUAL_TEST_EPIC8.md` `[5]` — **pending у владельца**; фазы 3 `[3]` и 4 `[4]` — pending у владельца |
| Follow-up'ы (не блокеры) | nit-ы ревью (m1–m3 из 5a; Alt-hover-курсор handle, маркер на границе поверх handle, disabled-курсор маркеров в Normal); прежние 5a follow-up'ы (`pendingTakeFiles` гигиена, teardown при `stopRecording` на играющем транспорте) |
| Статусы/спека | `STUDIO_SPEC.md` **1.43.0** (delivery note Epic 8 phase 5b; changelog `[1.43.0]`); `EPIC8_GAPS.md` фаза 5b; `MANUAL_TEST_EPIC8.md` `[5]`; `EPIC8_UX_SPEC.md` статус-блок; `PLAN_STUDIO_LEVEL.md`; `HANDOFF_MIX_MASTERING.md` §7.41/§1/§11; `docs/README.md`; `USAGE.md`/`USAGE_RU.md` |
| Очередь | **Epic 8 фаза 5c → 5d** (планы — `EPIC8_GAPS.md`; per-phase dmg не делать): **5c** punch-in/out (`recordingPunchInOut`, `looping=false` при punch, split старых клипов по in/out + мьют окна, опц. авто-стоп, отказы concert/legacy, UI, i18n, тесты); **5d** docs/manual `[5]`/финальная приёмка/опц. финальный dmg; loop-record deferred (decision A); ручные приёмки `[3]`/`[4]`/`[5]` pending; **R7 acceptance — ручной**; **in-app Assistant — отдельным решением владельца (NG12)**; P5-1/P5-2/P5-4 — owner acceptance; P5-2 remote/Linux/CI — владелец; очистка кандидатов R — только по решению владельца; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC8_GAPS.md` (фаза 5); `HANDOFF_MIX_MASTERING.md` §7.41; `MANUAL_TEST_EPIC8.md` `[5]`; `EPIC8_UX_SPEC.md`; `STUDIO_SPEC.md` 1.43.0; `docs/README.md`; `USAGE.md`/`USAGE_RU.md` |

**Стартовый промпт (Epic 8 фаза 5c, 2026-12-25):**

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
(15 295 314 B), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6
(33 118 144 B, --version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain
E8-3/E8-4/E8-5 or R7; new dmg by owner decision; rollback
$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/ = prior
f52f156. Epic 8 phases 5a and 5b DELIVERED in code. 5a: Session loop API setLoopRange/
clearLoopRange/getLoopRange/hasLoopRange/setLoopEnabled/isLoopEnabled (range in Edit TRANSPORT
state loopPoint1/2, persists, not undo; looping playback flag; markAsChanged on actual change;
guards: no session, recording/record pass, concert RECORDING session, A/B measurement; enable
without range refused "Set a loop range first."; clear resets points and looping; open reset
resets looping and recordingPunchInOut; LoopRangeMath.h pure min 0.1 s; record-pass safety
Defects 1/2; loop does not affect WavExport); delta review code-reviewer APPROVE (nit-ы m1-m3
optional). 5b: src/ui/TimelineLoopBand.h pure (juce_graphics) — band 6 px tall, 2 px inset top
(rows y 2..7), handles 8x8 triangles, hit zones +/-8 px in x, handle hit rows y 1..8;
resolveGesture priority controls ([-][Fit][+]/snap chip) -> Shift selection -> loop handle
zones (resize; Alt = move) -> marker -> band body (toggle/Alt move/create on empty strip) ->
scrub; disabled/no-edit -> none; short range (<16 px) split left=resizeStart right=resizeEnd no
toggle; shared loopband::dragThresholdPx=3 (duplicate removed from Timeline.h). Timeline.{h,cpp}:
band paint idle accent@18%, active loop playback accent@30% + 2 px accent bar at the bottom;
handles accent full; band painted under markers; tick/marker labels shifted to y+9 (labels y
9..21, ticks y 21..25); gestures: handle drag resize (LoopRangeMath, Session::setLoopRange),
Alt+drag band/handle move, drag empty strip create, click range body toggle loop playback
(setLoopEnabled), right-click menu "Turn loop playback on/off" + "Clear loop range"
(clearLoopRange; hidden when !hasRange && !looping; items enabled when hasRange || looping);
Esc cancels an unfinished press (applied live changes not rolled back); cursors/tooltip; hover
uses same resolveGesture; errors/statuses via onLoopStatus -> showStatus (EN engine errors
localised); MainComponent subscribes onLoopStatus, timeline.repaint() after open.
Session.{h,cpp}: record() refuses while loop playback is on BEFORE any pass-state change
(mutes/gate/automation write/model flag/pendingTakeFiles/recordSerial), both model and legacy
paths; EN "Stop loop playback before recording. Loop recording is not available yet."
(Engine_RecordWhileLooping), RU "Остановите воспроизведение по кругу перед записью. Запись в
loop-режиме пока недоступна."; describeEngineRecordRefusal() looping branches kept as
defensive mirror; new test hooks getRecordSerialForTest()/hasPendingTakeFilesForTest(); i18n 1
engine key + 8 Timeline_Loop* keys EN/RU. Review 5b: round 1 changes requested (M1 lost
rollback coverage for Defect 1 after guard; M2 marker conflict with band in 6 px strip; minors)
-> 831676a (M1 reachable engine-refusal rollback tests model/legacy + test hooks, M2 marker
wins over band body/create/toggle, handle zones above markers, band before markers; handle hit
rows y1..8, short-range split, menu hidden when nothing, single dragThreshold, hover/Esc/
disabled/menu tests) -> delta APPROVE (cosmetic nits). Gate 2 ASan on 831676a (105): build
rc=0; full ctest 12/12, 553.41 s (integration 495.64 s, unit 7.69 s); unit 310 / 276 895;
integration 448 cases; targeted new/touched 11/283 passed. Mac fast-set 3/3; check_ui_ascii.py
src --i18n -> ui-ascii: OK, ui-i18n: OK; add_test=12. Deviations from EPIC8_UX_SPEC.md §7:
active fill 30% + 2 px bar (idle 18%), click body = toggle (Esc cancels), right-click menu
(hidden when !hasRange && !looping), labels y+9, no text loop-in/loop-out (only triangles 8x8),
priority handle -> marker -> body (band under markers), handle hit rows y 1..8, short range
<16 px split without toggle, +/-8 px horizontal handle hit zone, Esc cancels press without
rollback of applied live changes. Decision A: loop-record deferred (v1 = loop playback +
punch); 5b guard implemented. Remaining phase 5: E8-5c punch-in/out (recordingPunchInOut,
looping=false on punch, split old clips at in/out + mute window, optional auto-stop,
concert/legacy refusals, UI + i18n + tests); E8-5d docs/acceptance/final dmg; manual [5]
PENDING (owner; add checks for 5b band/handles/Alt-move/toggle/menu/markers/zoom/scrub/Shift/
short range/record refusal while looping + RU); no per-phase dmg. Follow-ups (not blockers):
review nits (m1-m3 from 5a; Alt-hover cursor on handle shows resize, marker exactly on boundary
drawn over handle, disabled cursor of marks in Normal); previous 5a follow-ups (pendingTakeFiles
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

---

## 0-пред-Epic8-5b 2026-12-25 — Epic 8 фаза 5a (loop-range/playback core, record-pass safety) — delivered (`116a4dd`); 5b/5c next (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `116a4dd`** — `merge: Epic 8 phase 5a — loop range/playback core and record-pass safety (E8-5.1/safety)` (`--no-ff --signoff`; ветка `feat/e8-5a-loop-core` от `main` `7b58035`: `0bdd55c` + фикс `6d69c9c`; **8 файлов, +1825/−8**; новый `src/studio/LoopRangeMath.h`); ранее merge `e82514c` (4, `0c521f6`; 12 файлов, +1272/−46; `TimeGridSnap.h`, `TimelineRulerControls.h`), merge `6a80bec` (3b, `9949f5e`; 4 файла, +648/−51; `InputMeterPairs.h`), merge `678374a` (3a, `ab6ed79` + фикс `05aaa7b`; 11 файлов, +1463/−8; `RuntimeDiagnostics.h`), docs `e319528`, merge R7 `338ca03`; + текущий docs-коммит (локально, не запушен) |
| Ревью | `code-reviewer`: 1-й раунд **`changes requested`** (M1 dirty) → `6d69c9c` (M1 dirty + миноры); **дельта-ревью `approve`** (5b sync; nit-ы m1–m3 необязательные) |
| Гейт 2 (ASan) | на `6d69c9c` (105, инкрементально): сборка **1492.21 s**, `ctest` **12/12**, **557.05 s** (integration 494.31 s); unit **307 / 275 906**; targeted **13/13 (301)**, регресс **41/41 (5266)**, **12/12 (280)** |

```text
Repo: raw-radio-studio, main HEAD 116a4dd (merge: Epic 8 phase 5a — loop range/playback core
and record-pass safety (E8-5.1/safety); --no-ff --signoff; branch feat/e8-5a-loop-core from main
7b58035: 0bdd55c + review fix 6d69c9c; 8 files, +1825/-8; new src/studio/LoopRangeMath.h) +
current docs commit (local, not pushed). Earlier: merge e82514c (phase 4: 0c521f6; 12 files,
+1272/-46; src/ui/TimeGridSnap.h, src/ui/TimelineRulerControls.h), merge 6a80bec (3b: 9949f5e;
src/ui/InputMeterPairs.h), merge 678374a (3a: ab6ed79 + 05aaa7b; src/ui/RuntimeDiagnostics.h),
docs e319528, merge R7 338ca03. Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6
(33 118 144 B, --version 0.1.3) — installed, awaiting owner acceptance; it does NOT contain
E8-3/E8-4/E8-5 or R7; new dmg by owner decision; rollback $TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261224T165747Z/ = prior f52f156. Epic 8 phase 5a DELIVERED
in code (merge 116a4dd): Session loop API setLoopRange/clearLoopRange/getLoopRange/
hasLoopRange/setLoopEnabled/isLoopEnabled (range in Edit TRANSPORT state loopPoint1/2,
persists, not undo; looping playback flag; markAsChanged on actual change, no undo; guards: no
session, recording/record pass, concert RECORDING session, A/B measurement; enable without
range refused "Set a loop range first."; clear resets points and looping; non-finite/outside
refused; open reset resets looping and recordingPunchInOut while keeping loop points; saved loop
beyond shortened timeline not clamped); LoopRangeMath.h (pure, juce_core: ordered range, min
0.1 s, clamp [0, maxEnd], non-inverting resizeStart/resizeEnd, clamped move, hitTest
none/start/end/move, non-finite sanitising); record-pass safety Defects 1/2 (record() checks
isRecording() after engine and rolls back mutes/gate/automation write/modelTakeActive with
canonical errors Engine_LoopNoRange/LoopRangeNotFinite/LoopRangeOutside/LoopWhileRecording/
LoopInConcertTake/RecordLoopTooShort/RecordLoopPunchConflict/RecordRefused + RU via public
describeEngineRecordRefusal(); pollModelRecording teardown on engine self-stop;
withRecordPassMutesLifted re-mutes only while recording; beginRecordPassMutes skips
pendingTakeFiles; loop does not affect WavExport). Decision A: v1 = loop playback + punch;
loop-record deferred (TE 3.5.0 probe: 1 clip + hidden _take_/dupes/<Deleted> — recovery
risks). Review code-reviewer: round 1 changes requested (M1 dirty) -> 6d69c9c; delta review
APPROVE (5b sync). Gate 2 ASan on 6d69c9c: build 1492.21 s, ctest 12/12, 557.05 s (integration 494.31 s);
unit 307 / 275 906; targeted 13/13 (301), regress 41/41 (5266), 12/12 (280); Mac fast-set 3/3;
--i18n OK; add_test=12. Remaining phase 5: E8-5b loop band/gestures in the ruler (6 px band,
8x8 handles, Alt+drag move; must not break scrub/Shift-export/marker/zoom controls) + guard/
decision for record() while looping (no studio gate now; self-stop tests use loop); E8-5c
punch (UI recordingPunchInOut, looping=false on punch, split old clips at in/out + mute window,
optional auto-stop, concert/legacy refusals); E8-5d docs/acceptance/final dmg; manual [5]
PENDING (owner); no per-phase dmg. Follow-ups (not blockers): pendingTakeFiles hygiene; teardown
at stopRecording on a playing transport; guard for record while looping in 5b; -Wshadow nit
(if any); delta review 6d69c9c. Queue: phase 5b -> 5c -> 5d -> final acceptance / optional
dmg; phase 3/4/5 manual pending (owner); R7 acceptance — manual (owner); in-app Assistant —
separate owner decision (NG12); owner acceptance of the installed build per MANUAL_TEST_P2/
P4/I18N 8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner acceptance; P5-2
remote/Linux/CI owner; cleanup candidates only on owner decision. Documents: STUDIO_SPEC.md
1.42.0 (delivery note Epic 8 phase 5a; changelog [1.42.0]), EPIC8_GAPS.md phase 5,
MANUAL_TEST_EPIC8.md [5], EPIC8_UX_SPEC.md status block, PLAN_STUDIO_LEVEL.md,
HANDOFF_MIX_MASTERING.md 7.40/1/11, HANDOFF_NEXT_SESSION.md, docs/README.md.
```

---

## 0-пред-Epic8-5a 2026-12-25 — Epic 8 фаза 4 (E8-4.1/4.2a/4.2b/4.3) — code complete (`e82514c`); ручная приёмка `[4]` pending (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `e82514c`** — `merge: Epic 8 phase 4 remainder — follow gate, seconds-grid snap, ruler zoom controls (E8-4.1/4.2a/4.2b/4.3)` (`--no-ff --signoff`; ветка `feat/e8-4-timeline` от `main` `7cc1c11`: `0c521f6`; **12 файлов, +1272/−46**; новые `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`); ранее merge `6a80bec` (3b, `9949f5e`; 4 файла, +648/−51; `src/ui/InputMeterPairs.h`), merge `678374a` (3a, `ab6ed79` + фикс `05aaa7b`; 11 файлов, +1463/−8; `src/ui/RuntimeDiagnostics.h`), docs `e319528`, merge R7 `338ca03`; + текущий docs-коммит (локально, не запушен) |
| Ревью | `code-reviewer`: **`approve with comments`** (блокеров/мажоров нет) |
| Гейт 2 (ASan) | на `0c521f6` (105, инкрементально): сборка **1451 s**, `ctest` **12/12**, **537.07 s** (unit 8.53 s, integration 478.34 s); targeted ASan `timeline*,clip snap*,Epic 4 clip editing*` — unit 15/21 (431), integration 5/111 |
| Числа | Mac fast-set **3/3**; `--i18n` OK; `add_test=12`; unit **304 / 273 813** (105; Mac 273 800); targeted integration `timeline*,Epic 4 clip editing*,clip edits:*` **6/6 (167)**; `automation:*,markup:*,timeline seek*` 66/66 (2 894); targeted unit 8/134; integration `timeline: ruler zoom buttons…` 1/16 |
| Что вошло | **E8-4.1:** `TimelineViewState.h` `shouldFollowTransport(isPlaying, isRecording, followFlag)` + `followPlayheadIfRolling(...)`; `MainComponent::refreshTimelineWindow` — follow только при play/record; остановленный seek/драг playhead окно не двигает; take-tracker не изменён. **E8-4.2a:** `TimeGridSnap.h` (`nearestGrid` O(1), шаги 0.1/0.25/1, default 0.25/enabled=false; `snapTime(candidate, gridStep, edges, threshold)` — edge побеждает если ближе/равно, tie→edge, внутри edges tie→меньшему времени; `hairlinesReadable(px/s, step, 6)`; `stepFromSetting` строго `"0.1"/"0.25"/"1"`, мусор→0.25; `stepForSetting`). **E8-4.2b:** persist `ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25` (`persistTimeSnap`/`persistUiState`); `snapEdgesFor` — только края клипов + `0` + playhead (не все секунды); move/trim `snapTime`, split `nearestGrid` (только сетка; на границе клипа — raw playhead); `Alt` обходит всё; hairline-сетка в `paint` (alpha 0.55 `brand::border`) при `hairlinesReadable`; snap-чип `Snap off/0.1/0.25/1` (левый клик — цикл, правый — меню, статус); 16 ключей `Timeline_*` EN/RU. **E8-4.3:** `TimelineRulerControls.h` `[-] 24×20 · [Fit] 32×20 · [+] 24×20` + snap-чип 76×20 в правом кластере (gap 4/8/8, inset 8; узкий ruler — чип опускается; кластер валиден с 104 px); клики не seek/scrub/select; disabled потребляет клик; `TimelineViewState`: `zoomButtonStep=1.25`, `fitSpanSeconds` (floor 10 s / cap 6 h), `maxSpanSeconds=min(6h, 1.05×session)`, `canZoomIn/Out`, `isFitView`, `pixelsPerSecond`; общие `zoomTimelineBy`/`timelineZoomIn/Out`/`timelineFit`; `pushTimelineControls`; якорь zoom — playhead если в окне, иначе центр; клавиатура `Cmd/Ctrl+wheel`, `+/-` (1.5×), `F/Home`, `Z` сохранены; Fit 56-мин сессии |
| Решения/откл. | Отклонения от `EPIC8_UX_SPEC.md` §7: 4–400 px/s **не вводился** (R3 span-модель; min span 1 s ≈ 1000 px/s; max `min(6h, 1.05×session)`; на Fit `[-]` активна до 1.05× длины, `[+]` стоп на 1 s); hairlines 6 px (спека 8), alpha 0.55 (@60 %), split grid-only, кнопка 1.25× vs клавиатура 1.5×, якорь playhead/центр, кластер перекрывает крайние тики/маркеры, сетка поверх клипов; при `timeSnapEnabled=false` (дефолт) прежней целосекундной привязки нет (края/0/playhead; 1 s явно); per-phase dmg нет |
| Установка | установленная сборка (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) **E8-3/E8-4 и R7 не содержит**; installed — awaiting owner acceptance; новая dmg — по решению владельца |
| Статус | Epic 8 фаза 4 (E8-4.1/4.2a/4.2b/4.3) — **code complete**; ручная приёмка `MANUAL_TEST_EPIC8.md` `[4]` — **pending у владельца**; E8-4.4 docs/acceptance; фаза 3 `[3]` — pending у владельца |
| Follow-up'ы (не блокеры) | клики в gap'ах внутри `clusterBounds()` проваливаются в scrub/seek (consume без callback); hairlines поверх name-overlay; disabled-вид/hover при `!isEnabled()`; `tr()` в `Timeline::paint` каждый кадр; `pixelsPerSecond` helper не используется; тест-гэпы (`snapTime` negative/NaN/edge boundary, cycle/persist settings, Alt-drag hairline hide, follow integration); ручной визуал `[4]` pending |
| Статусы/спека | `STUDIO_SPEC.md` **1.41.0** (delivery note Epic 8 phase 4; changelog `[1.41.0]`); `EPIC8_GAPS.md` фаза 4; `MANUAL_TEST_EPIC8.md` `[4]`; `EPIC8_UX_SPEC.md` статус-блок + §7 note; `PLAN_STUDIO_LEVEL.md`; `HANDOFF_MIX_MASTERING.md` §7.39/§1/§11; `USAGE.md`/`USAGE_RU.md`; `docs/README.md` |
| Очередь | **Epic 8 фаза 5** (планы — `EPIC8_GAPS.md`; per-phase dmg не делать): **E8-5.0** обязательный probe семантики Tracktion 3.5 loop/punch → **E8-5.1** loop-range + loop playback → **5.2** loop band/жесты → **5.3** loop-record → **5.4** punch-in/out → **5.5** guards/i18n/приёмка (model-driven, concert/legacy — отказ; loop-жест только в 6 px band) → финальная приёмка / опц. dmg; ручные приёмки `[3]`/`[4]` — pending; **R7 acceptance — ручной**; **in-app Assistant — отдельным решением владельца (NG12)**; P5-1/P5-2/P5-4 — owner acceptance; P5-2 remote/Linux/CI — владелец; очистка кандидатов R — только по решению владельца; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC8_GAPS.md` (фаза 4); `HANDOFF_MIX_MASTERING.md` §7.39; `MANUAL_TEST_EPIC8.md` `[4]`; `EPIC8_UX_SPEC.md`; `STUDIO_SPEC.md` 1.41.0; `USAGE.md`/`USAGE_RU.md`; `docs/README.md` |

**Стартовый промпт (Epic 8 фаза 4 → 5, 2026-12-25, история):**

```text
Repo: raw-radio-studio, main HEAD e82514c (merge: Epic 8 phase 4 remainder — follow gate,
seconds-grid snap, ruler zoom controls (E8-4.1/4.2a/4.2b/4.3); --no-ff --signoff; branch
feat/e8-4-timeline from main 7cc1c11: 0c521f6; 12 files, +1272/-46; new src/ui/TimeGridSnap.h,
src/ui/TimelineRulerControls.h) + current docs commit (local, not pushed). Earlier: merge 6a80bec
(3b: 9949f5e; 4 files, +648/-51; src/ui/InputMeterPairs.h), merge 678374a (3a: ab6ed79 +
05aaa7b; 11 files, +1463/-8; src/ui/RuntimeDiagnostics.h), docs e319528, merge R7 338ca03.
Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B), binary
d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B, --version 0.1.3)
— installed, awaiting owner acceptance; it does NOT contain E8-3/E8-4 or R7; new dmg by owner
decision; rollback $TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261224T165747Z/ = prior f52f156. Epic 8 phase 4 remainder
DELIVERED in code (merge e82514c): E8-4.1 — TimelineViewState.h shouldFollowTransport(
isPlaying, isRecording, followFlag) + followPlayheadIfRolling(...); refreshTimelineWindow
follow only while playing/recording; stopped seek/drag does not pan; take-tracker unchanged.
E8-4.2a — TimeGridSnap.h (pure): nearestGrid O(1), steps 0.1/0.25/1 (default 0.25,
enabled=false), snapTime(candidate, gridStep, edges, threshold) (grid quantises when enabled;
edge wins if closer/equal, tie->edge; edges tie->earlier; grid off = historical edge-snap),
hairlinesReadable(px/s, step, 6), stepFromSetting strictly "0.1"/"0.25"/"1" (garbage->0.25),
stepForSetting. E8-4.2b — persist ui.timeSnapEnabled=false, ui.timeSnapSeconds=0.25; snapEdgesFor
only clip edges + 0 + playhead; move/trim snapTime, split nearestGrid (grid only; raw playhead
at a clip edge); Alt bypasses everything; hairline grid in paint (alpha 0.55 brand::border) when
hairlinesReadable, hidden only during Alt-drag; snap chip Snap off/0.1/0.25/1 (left click
cycles, right click menu, status on change); 16 Timeline_* keys EN/RU. E8-4.3 —
TimelineRulerControls.h: [-] 24x20, [Fit] 32x20, [+] 24x20 + snap chip 76x20 in the right
cluster (gaps 4/8/8, inset 8; chip dropped on narrow ruler; cluster valid from 104 px); clicks
never seek/scrub/select; disabled button consumes the click; right click chip -> menu;
TimelineViewState: zoomButtonStep=1.25, fitSpanSeconds (floor 10 s / cap 6 h), maxSpanSeconds =
min(6h, 1.05xsession), canZoomIn/Out, isFitView, pixelsPerSecond; shared zoomTimelineBy/
timelineZoomIn/Out/timelineFit; pushTimelineControls; zoom anchor = playhead if in window else
centre; keyboard Cmd/Ctrl+wheel, +/-, F/Home, Z kept; Fit of a 56-min session works. Deviations
from UX §7: no 4-400 px/s clamp (R3 span model; min span 1 s ~1000 px/s; max min(6h, 1.05x
session); on Fit [-] active to 1.05x length, [+] stops at 1 s); hairlines 6 px, alpha 0.55,
split grid-only, button 1.25x vs keyboard 1.5x, anchor playhead/centre, cluster overlaps edge
ticks/markers, grid over clips; timeSnapEnabled=false (default) = no whole-second snap
(edges/0/playhead only; 1 s explicit only). Review code-reviewer: approve with comments (no
blockers/majors). Gate 2 ASan (105, incremental) on 0c521f6: build 1451 s, ctest 12/12,
537.07 s (unit 8.53 s, integration 478.34 s); targeted ASan timeline*,clip snap*,Epic 4 clip
editing* — unit 15/21 (431), integration 5/111. Numbers: Mac fast-set 3/3; --i18n OK;
add_test=12; unit 304 / 273 813 (105; Mac 273 800); targeted integration timeline*,Epic 4 clip
editing*,clip edits:* 6/6 (167); automation:*,markup:*,timeline seek* 66/66 (2894); targeted
unit 8/134; integration timeline: ruler zoom buttons... 1/16. Phase 4 status: code complete;
manual acceptance MANUAL_TEST_EPIC8.md [4] PENDING (owner); no per-phase dmg. Follow-ups (not
blockers): cluster-gap clicks fall through to scrub/seek; hairlines over name-overlay; disabled
look/hover; tr() in Timeline::paint per frame; unused pixelsPerSecond helper; test gaps
(snapTime negative/NaN/edge boundary, chip cycle/persist, Alt-drag hairline hide, follow
integration); manual visual pending. Queue: Epic 8 phase 5 (E8-5.0 mandatory probe of Tracktion
3.5 loop/punch semantics -> E8-5.1 loop-range + loop playback -> 5.2 loop band/gestures -> 5.3
loop-record -> 5.4 punch-in/out -> 5.5 guards/i18n/acceptance; model-driven only, concert/legacy
refused; loop gesture only in the 6 px band) -> final acceptance / optional dmg; phase 3
manual [3] and phase 4 manual [4] pending (owner); R7 acceptance — manual (owner); in-app
Assistant — separate owner decision (NG12); owner acceptance of the installed build per
MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner
acceptance; P5-2 remote/Linux/CI owner; cleanup candidates only on owner decision. Documents:
STUDIO_SPEC.md 1.41.0 (delivery note Epic 8 phase 4; changelog [1.41.0]), EPIC8_GAPS.md phase
4, MANUAL_TEST_EPIC8.md [4], EPIC8_UX_SPEC.md status block + §7 note, PLAN_STUDIO_LEVEL.md,
HANDOFF_MIX_MASTERING.md 7.39/1/11, HANDOFF_NEXT_SESSION.md, docs/README.md, USAGE.md/USAGE_RU.md.
```

---

## 0-пред-Epic8-4 2026-12-25 — Epic 8 фаза 3 (3a/3b) код доставлен (`678374a`/`6a80bec`); ручная приёмка `[3]` pending (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `6a80bec`** — `merge: Epic 8 phase 3b — active input channels in stable L/R meter pairs (E8-3.4)` (`--no-ff --signoff`; ветка `feat/e8-3b-input-meters` от `678374a`: `9949f5e`; **4 файла, +648/−51**; новый `src/ui/InputMeterPairs.h`); ранее merge **`678374a`** — `merge: Epic 8 phase 3a — runtime diagnostics triad and 28 px status strip (E8-3.1/3.2/3.3)` (`feat/e8-3a-runtime-diagnostics` от `e319528`: `ab6ed79` + фикс `05aaa7b`; **11 файлов, +1463/−8**; новый `src/ui/RuntimeDiagnostics.h`); ранее `e319528` (docs R7), `338ca03` (merge R7); + текущий docs-коммит (локально, не запушен) |
| Ревью | 3a: 1-й раунд `changes requested` (M1 CPU-уровень по сырому float/залипание `diagState`; M2 XRUN не подключён при доступном `getXRunCount()`; миноры m1–m10) → `05aaa7b` → дельта **`approve with comments`** (блокеров/мажоров нет). 3b: **`approve with comments`** (блокеров/мажоров нет) |
| Гейт 2 (ASan) | на `05aaa7b` (3a, 105): сборка **1477 s**, `ctest` **12/12**, **538.47 s**; на `9949f5e` (3b, 105): сборка **1473 s**, `ctest` **12/12**, **533.89 s** (unit 7.53 s, integration 476.21 s); targeted ASan unit 11/496, integration 4/95 |
| Числа | Mac fast-set **3/3**; `--i18n` OK; `add_test=12`; unit Mac **293 / 273 037**, 105 **293 / 273 050** (3a), **296 / 273 162** (3b; `input meters*` 3/112); `runtime diagnostics*` **8/8 (384)**; 105 targeted integration 1/15 и `compact meters*,master meter*,runtime diagnostics*` 3/3 (88) (3a), 4/4 (95) + 5/5 (107) (3b) |
| Что вошло | **3a:** `RuntimeDiagnostics.h` (CPU пороги на квантованном int `<70 ok / 70–90 warn / >90 overload`; XRUN `0 / 1–9 / ≥10` в окне 2 с, re-baseline, cap 9999; offline ≠ 0 → `--`; `xrunAvailable=false` → `--`; blink 1 Гц 50 %; `worstCase` 9999.9/100/9999); `AudioEngine::getCpuUsagePercent()` (Tracktion `getCpuUsage()`×100, clamp 0..100) и `getXRunCount()` (`getCurrentAudioDevice()` → `isOpen()` → `device->getXRunCount()`, CoreAudio/ALSA, без патча Tracktion; `<0`/нет устройства → `-1`; pure `diagnostics::xrunReading`); опрос 30 Hz на message thread, audio callback не тронут; статус-строка **28 px** `message | LAT·XRUN·CPU | compact meter`, тултипы ≤ 360 px EN/RU, @60 % при экспорте, компактный метр stereo L/R 2×6×16 или mono `Mono`; 9 ключей `Diag_*` (EN ASCII, RU; `--` и ` | ` из-за ASCII guard). **3b:** `InputMeterPairs.h` (активные = `enabled + (track-bound || armed)` в пределах `activeChannelCount`, fallback `enabledInputs()`, фиксированные аппаратные пары 1+2, 3+4…, id `(h-1)/2`, оба → stereo L/R, один → mono, неактивные скрыты; `pairCaption` `"15/16"`/`"14"`; XR18 14/15/16 → mono `14` + stereo `15/16`); `MeterPanel` IN на парах (`PairReadout` через `session.peekInputMeter(slot)`, 0/offline → `--`; MASTER/`decide`/`getPreferredWidth`/collapse/ballistics не тронуты; новых i18n-ключей нет) |
| Решения/откл. | `--` вместо `—` и ` | ` вместо ` · ` (ASCII guard); `worstCase` 9999.9/100/9999; XRUN через JUCE `getXRunCount()` без патча Tracktion; модельный/ручной XRUN pending; per-phase dmg нет |
| Установка | установленная сборка (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) **E8-3a/3b и R7 не содержит**; installed — awaiting owner acceptance; новая dmg — по решению владельца |
| Статус | Epic 8 фаза 3 (3a+3b) — **код доставлен**; ручная приёмка `MANUAL_TEST_EPIC8.md` `[3]` (визуал 28 px/тултипы/микро-метр, `MeterPanel` IN: XR18 18 кан/9 пар, mono-устройство, offline `--`, 0→1→2, MASTER↔IN, collapsed; живой XRUN под нагрузкой) — **pending у владельца**; живой XRUN headless не проверялся |
| Follow-up'ы (не блокеры) | README-секция/формулировка (live xrun pending manual); пустая строка; доки статуса/спека `—` vs `--`; `inputSlotsForHardware` устарел/только тест; `==` игнорирует peak/rms; fallback при all-disabled; edge «все in-use вне `activeChannelCount` → пусто без fallback»; пересборка пар на 30 Гц в MASTER/collapsed; нет `MeterPanel`-hook — ручной чек; out-of-range хелперы не покрыты |
| Статусы/спека | `STUDIO_SPEC.md` **1.40.0** (delivery note Epic 8 phase 3a/3b; changelog `[1.40.0]`); `EPIC8_GAPS.md` фаза 3; `MANUAL_TEST_EPIC8.md` `[3]`; `EPIC8_UX_SPEC.md` статус-блок; `PLAN_STUDIO_LEVEL.md`; `HANDOFF_MIX_MASTERING.md` §7.38/§1/§11; root `README.md`; `docs/README.md` |
| Очередь | **Epic 8 фаза 4 (остаток) → фаза 5** (планы — `EPIC8_GAPS.md`; per-phase dmg не делать): **E8-4.1** follow-gate, **E8-4.2a/b** seconds-snap, **E8-4.3** zoom buttons/сверка → фаза 5 (probe Tracktion loop/punch → loop-range/playback → loop-record/punch-in/out) → финальная приёмка / опц. dmg; **R7 acceptance — ручной**; **in-app Assistant — отдельным решением владельца (NG12)**; P5-1/P5-2/P5-4 — owner acceptance; P5-2 remote/Linux/CI — владелец; очистка кандидатов R — только по решению владельца; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC8_GAPS.md` (фаза 3); `HANDOFF_MIX_MASTERING.md` §7.38; `MANUAL_TEST_EPIC8.md` `[3]`; `EPIC8_UX_SPEC.md`; `STUDIO_SPEC.md` 1.40.0; `docs/README.md` |

**Стартовый промпт (Epic 8 фаза 4 → 5, 2026-12-25):**

```text
Repo: raw-radio-studio, main HEAD 6a80bec (merge: Epic 8 phase 3b — active input channels in
stable L/R meter pairs (E8-3.4); --no-ff --signoff; branch feat/e8-3b-input-meters from 678374a:
9949f5e; 4 files, +648/-51; new src/ui/InputMeterPairs.h) + current docs commit (local, not
pushed). Earlier: merge 678374a (merge: Epic 8 phase 3a — runtime diagnostics triad and 28 px
status strip (E8-3.1/3.2/3.3); branch feat/e8-3a-runtime-diagnostics from e319528: ab6ed79 +
review fix 05aaa7b; 11 files, +1463/-8; new src/ui/RuntimeDiagnostics.h); docs e319528; merge R7
338ca03. Installed build (a1dbdf4/a922bbe): dmg
c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7 (15 295 314 B), binary
d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6 (33 118 144 B, --version 0.1.3)
— installed, awaiting owner acceptance; it does NOT contain E8-3a/3b or R7; new dmg by owner
decision; rollback $TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/
= prior f52f156. Epic 8 phase 3 (3a/3b) DELIVERED in code (merges 678374a / 6a80bec): E8-3a —
src/ui/RuntimeDiagnostics.h (pure: CPU thresholds on quantised int <70 ok / 70-90 warn / >90
overload; XRUN 0 / 1-9 / >=10 in 2 s window, re-baseline, cap 9999; offline != 0 -> "--";
xrunAvailable=false -> "--"; blink 1 Hz 50%; worstCase 9999.9/100/9999), AudioEngine::
getCpuUsagePercent() (Tracktion getCpuUsage()*100, clamp 0..100) and getXRunCount()
(getCurrentAudioDevice() -> isOpen() -> device->getXRunCount(); CoreAudio/ALSA; no Tracktion
patch; <0/no device -> -1), 30 Hz message-thread poll, audio callback untouched; UI: status
strip 28 px message | LAT/XRUN/CPU | compact meter, tooltips <= 360 px EN/RU, export dims to
60%, compact meter stereo L/R 2x6x16 or mono "Mono"; 9 i18n keys Diag_* (EN ASCII, RU; "--" and
" | " due to ASCII guard). E8-3b — src/ui/InputMeterPairs.h (active = enabled + (track-bound ||
armed) within activeChannelCount, fallback enabledInputs(), fixed hardware pairs 1+2, 3+4..., id
(h-1)/2, both -> stereo L/R, one -> mono, inactive hidden, stable ids; pairCaption "15/16"/"14";
XR18 14/15/16 -> mono 14 + stereo 15/16), MeterPanel IN on pairs (PairReadout via
session.peekInputMeter(slot); MASTER/decide/getPreferredWidth/collapse/ballistics unchanged;
no new i18n keys). Review: 3a changes requested (M1 CPU raw float/stale diagState; M2 XRUN not
wired; minors m1-m10) -> 05aaa7b -> delta approve with comments; 3b approve with comments.
Gate 2 ASan (105): 05aaa7b build 1477 s, ctest 12/12, 538.47 s; 9949f5e build 1473 s, ctest
12/12, 533.89 s (unit 7.53 s, integration 476.21 s). Numbers: Mac fast-set 3/3; --i18n OK;
add_test=12; unit Mac 293 / 273 037, 105 293 / 273 050 (3a), 296 / 273 162 (3b; input meters*
3/112); runtime diagnostics* 8/8 (384); 105 targeted integration 1/15 and compact meters*,master
meter*,runtime diagnostics* 3/3 (88) (3a), 4/4 (95) + 5/5 (107) (3b); targeted ASan unit 11/496,
integration 4/95. Phase 3 status: code delivered; manual acceptance MANUAL_TEST_EPIC8.md [3]
pending (owner); no per-phase dmg. Queue: Epic 8 phase 4 remainder (E8-4.1 follow-gate,
E8-4.2a/b seconds-snap, E8-4.3 zoom buttons/verification) -> phase 5 (probe Tracktion
loop/punch -> loop-range/playback -> loop-record/punch-in/out) -> final acceptance / optional
dmg; R7 acceptance — manual (owner); in-app Assistant — separate owner decision (NG12); owner
acceptance of the installed build per MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/
FX_WINDOWS; P5-1/P5-2/P5-4 owner acceptance; cleanup candidates only on owner decision.
Documents: STUDIO_SPEC.md 1.40.0, EPIC8_GAPS.md phase 3, MANUAL_TEST_EPIC8.md [3],
EPIC8_UX_SPEC.md status block, PLAN_STUDIO_LEVEL.md, HANDOFF_MIX_MASTERING.md 7.38/1/11,
HANDOFF_NEXT_SESSION.md, docs/README.md, root README.md.
```

---

## 0-пред-Epic8-3 2026-12-24 — R7 mentor v1 (out-of-app) доставлено (`338ca03`); ручной acceptance pending (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `338ca03`** — `merge: R7 mentor v1 — context export, opencode skill/agent, verifier (FR-MM-16, NG12)` (`--no-ff --signoff`; ветка `feat/r7-mentor` от `main` `2a525b6`: `5d190fd` + фикс ревью `130db15`; **17 файлов, +3 445/−4**); + текущий docs-коммит (локально, не запушен). Новые: `src/studio/MentorContext.h`, `MentorContextExport.{h,cpp}`, `src/studio/ExportCli.h`, `mentor/opencode/{skills/studio-mentor/SKILL.md,agents/studio-mentor.md,README.md}`, `scripts/check-mentor-context.py`, `mentor/acceptance/{README.md,sample-context.json,test_verifier.py}`; правки `.gitignore`, `CMakeLists.txt`, `src/main.cpp`, `tests/*` |
| Ревью R7 | `code-reviewer`: 1-й раунд `changes requested` (M1 canonical ordering `compareNatural`+ignore-case vs Python code-point — `Bus 2/Bus 10`, `Song 2/Song 10`, mixed-case warnings; M2 verifier `-60..12` vs движок `-100`; M3 `guide.sha256` пуст у установленной сборки / абс. путь docs в бинаре + sample sha пустой строки; миноры: конфликты с headless-флагами, скраб всех абс. путей, verifier-паттерны, тесты buses/sends/return/warnings, deny `execute`/`.env*` + `.opencode/` в `.gitignore`, README v2-пути, CLI-ошибки) → `130db15` → дельта **`approve with comments`** (блокеров/мажоров нет) |
| Гейт 2 (ASan) | на `130db15` (105, инкрементально): сборка **1 637 s**, `ctest` **12/12**, **539.44 s** (unit 11.49 s, integration 477.93 s); targeted ASan `mentor context*,concert session:*` **12/12 (310)** |
| Числа | Mac fast-set **3/3**; unit Mac **285 / 272 291**, 105 **285 / 272 304**; targeted `mentor context*,export CLI*` **4/235**; integration 105 `mentor context*,concert session:*` **12/12 (310)**; `mentor/acceptance/test_verifier.py` **21 tests OK**; CLI `check_mentor_context` Mac+105 **rc 0** (fresh/repeat/custom/write-fail exit 1/raw-guard exit 2/early-flag exit 2/buses+sends+verifier/compiled guide hash); `--i18n` OK; `add_test=12` |
| Что вошло | **R7-1:** `context.json` схема v1 (`session`/`tracks[]` `gainDb` −100..12, плагины без `state`/base64, return-треки исключены/`buses[]`/`sends[]`/`master{gainDb,plugins[],masteringTargets}` `dither=false`/`regions[]`+`hasScene`/`markers[]`/`metrics[]` только `measured` из `studio/Renders/**/*.report.json` без LRA/`warnings[]` со скрабом абс. путей в `<path>`, root → `.`/`guide{path:"docs/MIXING_GUIDE.md",sha256}`; plain code-point порядок; повтор байт-в-байт кроме `generatedAt`), read-only `persist=false`, атомарная запись; `--open-project <dir> --export-context [<file>]` (дефолт `<root>/studio/mentor/context.json`; конфликты → exit 2 до `--version`; guard `raw/`/`audiofiles/`/`record.json`/`journal.jsonl`/`report/` → exit 2; ошибка записи → exit 1, старый файл цел); compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256` (`file(SHA256 docs/MIXING_GUIDE.md)`). **R7-2:** `mentor/opencode/` skill (`SKILL.md`), read-only агент (`agents/studio-mentor.md`: v2 permissions deny `edit`/`shell`/`execute`/`subagent`/`webfetch`/`websearch`/read `.env*`/`*.env*`, без `model`), `README.md` (v2-пути, копия/симлинк в `.opencode/` или `~/.config/opencode`, placeholder `http://<ollama-host>:11434`, `ollama list`/`ollama pull <model>`); `.gitignore` + `.opencode/`, `__pycache__/`, `*.pyc`. **R7-3:** `scripts/check-mentor-context.py` (stdlib, без сети; схема/типы/диапазоны −100..12/порядок/дубли/запрещённые ключи и значения; `guide.sha256`; **21 unittest**), `mentor/acceptance/` (5 кейсов A1–A5 — pending; `sample-context.json` sha `840f92b4…bc0c9` = реальный SHA256 `docs/MIXING_GUIDE.md`), `tests/check_open_project_verify.py` → `check_mentor_context` |
| Решения | v1 = **R7 out-of-app** (in-app Assistant/`--agent` — отдельным решением владельца, правка NG12); `JUCE_USE_CURL=0`; на 105 `qwen2.5vl:7b` без tool-calling — модель/адрес вне репо, выбирает владелец; **5 acceptance A1–A5 — ручной прогон владельца с реальной Ollama/tool-calling моделью pending** |
| Установка | установленная сборка (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) **R7 не содержит** (собрана до него; installed — awaiting owner acceptance); новая dmg — по решению владельца |
| Follow-up'ы (не блокеры) | `CMAKE_CONFIGURE_DEPENDS` для `docs/MIXING_GUIDE.md`; ужесточить `scrubAbsolutePaths` (boundary-aware root, пробелы в путях, lowercase Windows-диски); расширить `isSessionSourcePath` на `session.json`, `studio/session.tracktionedit`, `studio/notes.json` (и при желании `mix/`, `master/`, `delivery/`); verifier `/usr,/srv,/data`; комментарии («refused before opening»); symlink-guard; 5 acceptance с реальной моделью |
| Статусы/спека | `STUDIO_SPEC.md` **1.39.0** (delivery note R7; FR-MM-16 partial; changelog `[1.39.0]`); новый `MANUAL_TEST_AGENT.md`; `EPIC9_GAPS.md` §5.7; `PLAN_STUDIO_LEVEL.md` §5.7/§6/§7; `HANDOFF_MIX_MASTERING.md` §7.37/§1/§8/§11; `USAGE_RU.md`/`USAGE.md` §20; `docs/README.md` |
| Очередь | **Epic 8 фаза 3 → фаза 4 (остаток) → фаза 5** (планы готовы, per-phase dmg не делать); **R7 acceptance — ручной**; **in-app Assistant — отдельным решением владельца (NG12)**; P5-1/P5-2/P5-4 — owner acceptance; P5-2 remote/Linux/CI — владелец; очистка кандидатов R — только по решению владельца; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC9_GAPS.md` §5.7; `HANDOFF_MIX_MASTERING.md` §7.37; `MANUAL_TEST_AGENT.md`; `mentor/opencode/README.md`; `mentor/acceptance/README.md`; `STUDIO_SPEC.md` 1.39.0; `docs/README.md` |

**Стартовый промпт (R7, 2026-12-24):**

```text
Repo: raw-radio-studio, main HEAD 338ca03 (merge: R7 mentor v1 — context export, opencode
skill/agent, verifier (FR-MM-16, NG12); branch feat/r7-mentor from main 2a525b6: 5d190fd +
review fix 130db15; 17 files, +3445/-4) + current docs commit (local, not pushed). Installed
build (a1dbdf4/a922bbe): dmg c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7
(15 295 314 B), binary d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6
(33 118 144 B, --version 0.1.3) — installed, awaiting owner acceptance; does NOT contain R7;
new dmg by owner decision; rollback $TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261224T165747Z/ = prior f52f156. R7 mentor v1 DELIVERED in
code (merge 338ca03): R7-1 studio/mentor/context.json export (schema v1, read-only persist=false,
--open-project <dir> --export-context [<file>] default <root>/studio/mentor/context.json, atomic
write, conflicts/early headless flags exit 2, raw/audiofiles/record.json/journal.jsonl/report
guard exit 2, write error exit 1 with old file intact, compile-time RAW_RADIO_STUDIO_GUIDE_SHA256
= file(SHA256 docs/MIXING_GUIDE.md) = 840f92b4bd7da6944abbb346353d0ef40ba913370bdc5918bfc81500451bc0c9;
guide{path:"docs/MIXING_GUIDE.md",sha256}); R7-2 mentor/opencode (skills/studio-mentor/SKILL.md,
agents/studio-mentor.md read-only v2 permissions deny edit/shell/execute/subagent/webfetch/
websearch/read .env*/ *.env*, no model; README v2 paths/copy/symlink .opencode or
~/.config/opencode, placeholder http://<ollama-host>:11434, ollama list/pull <model>); .gitignore
adds .opencode/, __pycache__/, *.pyc; R7-3 scripts/check-mentor-context.py (stdlib, no network;
schema/types/ranges -100..12/code-point order/duplicates/forbidden keys and values; guide.sha256;
21 unittest), mentor/acceptance (README 5 cases A1-A5 pending, sample-context.json, test_verifier.py),
tests/check_open_project_verify.py adds check_mentor_context. Review code-reviewer: changes
requested (M1 canonical ordering; M2 -100 detent; M3 compile-time guide sha + real sample sha;
minors) -> 130db15 -> delta approve with comments. Gate 2 ASan on 130db15 (105, incremental):
build 1637 s, ctest 12/12, 539.44 s (unit 11.49 s, integration 477.93 s); targeted ASan
mentor context*,concert session:* 12/12 (310). Numbers: Mac fast-set 3/3; unit Mac 285 / 272 291,
105 285 / 272 304; targeted mentor context*,export CLI* 4/235; integration 105 mentor
context*,concert session:* 12/12 (310); test_verifier.py 21 tests OK; CLI check_mentor_context
Mac+105 rc 0; --i18n OK; add_test=12. Decisions: v1 = R7 out-of-app; in-app Assistant/--agent —
separate owner decision (NG12 amendment); JUCE_USE_CURL=0; on 105 qwen2.5vl:7b lacks tool-calling
— model/endpoint outside the repo, owner chooses; manual run of 5 acceptance cases A1-A5 with a
real Ollama/tool-calling model PENDING (MANUAL_TEST_AGENT.md). Follow-ups (not blockers):
CMAKE_CONFIGURE_DEPENDS for docs/MIXING_GUIDE.md; tighten scrubAbsolutePaths; extend
isSessionSourcePath (session.json, studio/session.tracktionedit, studio/notes.json); verifier
/usr,/srv,/data; comments; symlink-guard; 5 acceptance with a real model. Documents: STUDIO_SPEC.md
1.39.0, new MANUAL_TEST_AGENT.md, EPIC9_GAPS.md 5.7, PLAN_STUDIO_LEVEL.md 5.7/6/7,
HANDOFF_MIX_MASTERING.md 7.37/1/8/11, USAGE_RU.md/USAGE.md section 20, docs/README.md. Queue:
Epic 8 phase 3 -> phase 4 (rest) -> phase 5 (plans ready; no per-phase dmg); R7 acceptance —
manual (owner); in-app Assistant — separate owner decision (NG12); owner acceptance of the
installed build (c167ee3d.../d0d09ea9..., installed, awaiting owner acceptance) per
MANUAL_TEST_P2/P4/I18N 8/P5 [5-3]/CONCERT_PREP/C4/P1/C3/FX_WINDOWS; P5-1/P5-2/P5-4 owner
acceptance; P5-2 remote/Linux/CI owner; cleanup candidates only on owner decision.
```

---

## 0-пред-R7 2026-12-24 — P5-1 on-site, P5-2 plugin repo (`543f279`), R audit, новая установка dmg; Epic 8 E8-0.1 sync + R7 план (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `a1dbdf4`** (`docs: record P0.5b engine error localisation and update I18N checklist`; код `a922bbe`) + docs-коммиты `9dc75ca` (`docs: record P5-1 on-site, P5-2 plugin repo, R audit and new dmg install`) и текущий (`docs: Epic 8 status sync (E8-0.1) and manual checklist skeleton`); не запушено |
| Установка | **новая** сборка `a1dbdf4`/`a922bbe` (включает P2-2a–2e, P4-1–4, P2-1e, P0.5b, P5-3.1, dedup): dmg `c167ee3d…` **15 295 314 B** (sha256 `c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7`, `hdiutil verify` VALID, mtime 2026-12-24 19:58:35), бинарь `d0d09ea9…` **33 118 144 B** (sha256 `d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6`, `--version` 0.1.3, GUI не запускался, quarantine снят) — **installed — awaiting owner acceptance**; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/` = прежняя `f52f156` (`51fd6e04…`). Build: `scripts/local-macos-build.sh --jobs 4 --test` — fast-set 3/3 (incremental 30.8 s). Замечание: старый GUI PID 38724 держал старый inode (8 WAV `concert-19-12-2026-full`), не убивался — перезапуск вручную |
| P5-1 on-site | **выполнено (105 + macOS scan, 2026-12-24; кандидаты НЕ утверждены):** `HOSTED_FORMATS LV2, VST3`, `outOfProcess=1`, скан `found=447 warnings=0`; x42-dpl v0.7.3: мастер-цепь + рендер ок, threshold −1 TP ON → TP **−0.981 dBTP** (TP OFF +2.103), threshold −3 TP ON → −2.981, state base **459 B** (`dpl:mono` 455 B, threshold −3 — 460 B), recipe 1133 B, reopen+recipe идентично, `monoSum` delta **0.000** (L=R), `dpl:mono` 1in/1out; LSP 1.2.38 (офиц. архив 39 013 963 B, sha256 `ec42b59e…`): version 0.39, 35 params, state **2183 B**, `ovs=22` True Peak/24-bit + `boost=0` → TP **−1.000 dBTP** (дефолт `boost=1` → ceiling к 0 dBFS), ставить **вместо** apt 1.2.14; macOS только скан (dpl виден, lilv шум). **Pending:** редактор LV2/GUI-скан/вставка, `ffmpeg ebur128` (на 105 ffmpeg нет — движковый `measureFile`), end-to-end −13.5 LUFS, LSP mac, live callback, приёмка. Код студии не менялся (ASan/ревью не требовались) |
| P5-2 свой плагин | **локальный репо** `/Users/mac/projects/raw_radio/raw-radio-studio-stereo`, ветка `main`, коммит **`543f279`** (`feat: P5-2 stereo spread plugin — mono-safe M/S widener, VST3/AU (FR-MM-17, D34)`, DCO, 23 файла); **remote/push/тег не создавались** (владелец; имя-дефолт `raw-radio/raw-radio-studio-stereo`); AGPLv3, JUCE 9.0.3 (gitlink `be29c814…`), CMake ≥ 3.22; параметры `width` 0…2 / `delay` 0…30 мс / `decay` 0…0.95 / `mono_compatibility` 0…1 / `mix` 0…1 / `low_cut` 0…500 Гц / `bypass` (stable IDs), mono-safe M/S; macOS arm64: `rrs_stereo_tests` **16 cases / 119 329 assertions**, `ctest` 1/1, `RAW Radio Stereo Spread.vst3` (~9.9 MB) + `.component` (AU `aufx/Rrst/Rraw`, ~9.6 MB), ad-hoc; **pending:** remote/релиз (владелец), Linux/CI, приёмка `[5-2]`; не бандлится (NFR-L-5) |
| Пакет R (аудит `~/concerts`) | **reclaim НЕ нужен (закрыт фактом):** 125 `.wav` (26 сессий) over-alloc max **3 590 B/файл**, суммарно **218 014 B** (~213 KiB), GiB-хвостов нет; `concert-19-12-2026` (до hotfix) хвост уже освободила; `cm record verify` OK на временных клонах (`$TMPDIR`, удалены): оба `concert-19-12-2026*` и 21 `rap-061226-*`; `~/concerts` не менялся (49G; диск Avail **164Gi**, Used 271Gi). **Очистка кандидатов — только по решению владельца, не удалялись:** `concert-19-12-2026` 10.714 GiB + `rap-061226-*` 1.508 GiB = **12.22 GiB**; + `lissa-day-041226` 1.796 GiB = **14.02 GiB**. Не трогать `concert-2026-12-12` 18.888 GiB и `concert-19-12-2026-full` 15.991 GiB (открыт в GUI PID 38724); не использовать глоб `concert-19-12-2026*` |
| Epic 8 (E8-0.1) | **1a/1b — delivered; 2 — delivered** (`3c710cc`, `a0b4dfd`, `d0359a4`); **input routing & recording semantics — delivered** (`871e6c1`…`f1a3180`, `a0b4dfd`, `d0359a4`; делегированы shared-span trim/engine-switch); **4 — partial** (Epic 9 R3-5 `d91b3b2`: `TimelineViewState`, zoom/pan/fit/follow, persist `ui.timelineView`; остаток: seconds-snap off/0.1/0.25/1 + сетка/индикатор, follow только при воспроизведении/записи, `[-][Fit][+]`, сверка диапазона); **3 и 5 — не начаты**. Решения-дефолты оркестратора: XRUN `—/unavailable` (LAT+CPU сейчас, без патча Tracktion), компактный метр в статус-строке + пары в `MeterPanel`, loop-жест только в 6 px band, loop/punch только model-driven (concert/legacy — отказ), **per-phase dmg не делать**. Планы E8-3.x/4.x/5.x — `EPIC8_GAPS.md`; новый `MANUAL_TEST_EPIC8.md` (скелет, статусы pending); `EPIC8_UX_SPEC.md` — статусы фаз |
| Agent (R7) | **план готов, реализация pending** (`EPIC9_GAPS.md` §5.7): v1 = R7 (`studio/mentor/context.json` + opencode skill/agent + 5 acceptance cases); in-app Assistant — отдельным решением (правка NG12); `JUCE_USE_CURL=0`; на 105 `qwen2.5vl:7b` без tool-calling — модель выбирает владелец |
| Статусы/спека | `STUDIO_SPEC.md` **1.38.0** (delivery note P5-1/P5-2/R/dmg/Epic 8; FR-MM-15 partial, FR-MM-17 partial, FR-MM-16/R7 план; changelog `[1.38.0]`); `PLUGIN_SET.md` §4 (on-site факты) + §4.5 (свой плагин); `MIXING_GUIDE.md` §6.1/§8.3/§8.4; `MANUAL_TEST_P5.md` `[5-1]`/`[5-2]`/`[5-3]`; `EPIC9_GAPS.md` §5.6/§5.7/§4.2 п.20; `EPIC8_GAPS.md`; `EPIC8_UX_SPEC.md`; `MANUAL_TEST_EPIC8.md`; `PLAN_STUDIO_LEVEL.md` §5.5/§9; `HANDOFF_MIX_MASTERING.md` §7.35/§7.36/§1/§8/§11; `docs/README.md` |
| Приёмка (pending у владельца) | установленная новая сборка (`c167ee3d…`/`d0d09ea9…`): `MANUAL_TEST_P2.md` ([1a–1e], [2-2a–2e]), `MANUAL_TEST_P4.md` ([4-1]–[4-4]), `MANUAL_TEST_I18N.md` §8 (P0.5b), `MANUAL_TEST_P5.md` `[5-3]`, `MANUAL_TEST_CONCERT_PREP.md`/`C4`/`P1`/`C3`/`FX_WINDOWS`; `MANUAL_TEST_P5.md` `[5-1]`/`[5-2]`; `MANUAL_TEST_EPIC8.md` `[1a]`–`[5]` (скелет) |
| Очередь | **R7-1** (agent v1) → **Epic 8 фаза 3 → фаза 4 (остаток) → фаза 5** (планы готовы, per-phase dmg не делать); P5-1/P5-2/P5-4 — owner acceptance; P5-2 remote/Linux/CI — владелец; очистка кандидатов R — только по решению владельца; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC9_GAPS.md` §5.6/§5.7; `EPIC8_GAPS.md` (E8-0.1); `HANDOFF_MIX_MASTERING.md` §7.35/§7.36; `PLUGIN_SET.md` §4/§4.5; `STUDIO_SPEC.md` 1.38.0; `MANUAL_TEST_P5.md`; `MANUAL_TEST_EPIC8.md` |

---

## История снимков (ранее)

## 0-пред-2026-12-24. Снимок 2026-12-24 — P0.5b локализация ошибок/сообщений движка доставлена (bcf2837/5c937d1/a922bbe); P0.5b/P2/P4/P5-приёмка pending

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `a922bbe`** — `merge: P0.5b-3 engine error localisation — residual coverage, argument dictionary and device/open/recipe/concert surfaces` (`--no-ff --signoff`; ветка `feat/p0-5b-engine-rest` от `5c937d1`: `e78bde0` + фикс ревью `2af7021`; 14 файлов, +1 354/−29) + текущий docs-коммит (локальный, не запушен). Ранее: **`bcf2837`** (P0.5b-1; `feat/p0-5b-engine-i18n` от `main` `1dc1682`: `17c2f65`), **`5c937d1`** (P0.5b-2; `feat/p0-5b-engine-coverage` от `bcf2837`: `8434a64`; 17 файлов, +1 202/−85), `3f0acce` (P5-3.1), `45054a5` (P5-0 docs), `fdf16e6` (P2-1e), `804fac8` (P4-4) |
| Ревью P0.5b | `code-reviewer`: **`approve with comments`** на каждом пакете (P0.5b-1 m1–m5; P0.5b-2; P0.5b-3 m1 `{limit}` баг, m2 `{scope}`, m3 guard, m4 грамматика, m5 кэш, m6 тесты). `2af7021` закрыл m1/m2/m4/m6; **m3 (явный флаг «уже локализовано»), m5 (кэш/индекс шаблонов)** — follow-up; drift-константы и словарь новых аргументов — follow-up |
| Гейт 2 (ASan) | ASan на `17c2f65` (105, инкрементально): сборка 1 394 s, `ctest` **12/12**, **526.00 s**; на `8434a64`: сборка 1 386 s, `ctest` **12/12**, **526.64 s** (targeted ASan `ui engine text*,ui text*` 16/98 062; `engine status i18n*,automation:*` 43/2 329); на `2af7021`: сборка 1 403 s, `ctest` **12/12**, **531.32 s** (integration 476.40 s; targeted ASan `ui engine text*,ui text*` 17/17 (141 422), integration `engine status i18n*` 1/1 (98)) |
| Числа | Release (105): unit **282 / 272 100**; integration `engine status i18n: UI surfaces localise engine errors under RU and stay canonical under EN` **1/1 (98)**; targeted **63/63 (2 543)** после `2af7021` (на `e78bde0` 172/172 / 11 230); Mac fast-set 3/3; `--i18n` OK; `add_test=12`; `grep -c add_test CMakeLists.txt` = 12 |
| Что вошло (архитектура (b)) | Движок `src/studio/**` остаётся канонически **EN** (`lastError`/out-`error`/warnings; ~706 EN-проверок зелёные); UI переводит при отображении через **`src/ui/EngineStatusText.{h,cpp}`** (`localizeEngineMessage`/`localizeEngineMessages`/`sessionStatusText`; inline `sessionStatusText(Session)` в `SessionStatusText.h`, `sessionRefusalText` алиас, `isConcertChannelLockRefusal` по EN, `Concert_ChannelLockedStatus` сохранён) по **395 `Engine_*`** в каталоге `UiText` (`RRS_ENGINE_TEXT_KEYS` первым в `RRS_UI_TEXT_KEYS`; всего `RRS_UI_TEXT_KEYS` **1 347** = 952 + 395; EN-таблица = дословно строки движка, RU — `UiTranslationsRu.cpp`, fallback EN, EN-режим no-op, идемпотентность). Пакеты: 1 — инфраструктура + 13 пилотных `Engine_*`, `applyPlaceholders` single-pass, `check_ui_ascii.py` раскрывает вложенные key-макросы, `EngineStatusText.cpp` в CMake app/unit/integration, 7 unit-тестов; 2 — +177 `Engine_*` (190): Session guards/inputs/MIDI/clips/submix/cue/insert/presets/warnings, A/B, mastering, automation, export/render (`Cancelled` → «Отменено» классификацией по EN), plugins/FX + проводка `MainComponent`, `FxPanel`, `MarkerListPanel`, `MixerPanel`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`, `AbReferenceUiModel`, `MasteringSettingsDialog`, `MixFileModel.h`, `PluginTransferUiModel.h`; 3 — +205 `Engine_*` (395): trim-шаблоны, `No mix scene for this region.`, `No input assigned…`/`No input device is open…`/`Arm a track before recording.`, `RenderReport`/`WavExport`/`Stems` (`Could not remove the new destination file: {path}`/`Backup is missing: {path}`/…), `\n`-шаблоны, `Engine_CouldNotStartOfflineRender`, Device (`AudioEngine`/`DeviceError.h` + `DevicePanel`), `ConcertRecordDialog`, `MixRecipe` ~55 частых причин + where-путь verbatim, `PluginSettingsTransfer`, `StudioProject` (ошибки + 15 warnings), `AudioImport`, `ConcertRecordSetup`, `ConcertRecording` UI-warnings, `InputTrackModel`/`InputGrouping`, A/B measure, WAV export; RU-словарь аргументов `localizeEngineArgument`/`russianEngineArgument` (`{parameter}`/`{label}` volume/pan → «громкость»/«панорама», `{action}` 23/23, `{owner}` `track …`→«трек …», `{inputs}` `N input(s)`→«N вх», `{limit}` вкл. 1..9 мин, `{scope}` `track N`/`bus "X"`/`clip "X" on track N`/`master`), where-гард идемпотентности (prefix с кириллицей не трогается), префиксы `warning:`/`error:` → «предупреждение:»/«ошибка:», рекурсия только `{error}`/`{reason}` (глубина ≤ 3), `Engine_NotEnoughDiskForTake` «({n} кан.)», RU через `fromUTF8` |
| Что остаётся EN | CLI (`main.cpp`), JSON-отчёт (`RenderReport` `measureError`/`warnings`/`ok:false`), логи/диагностика, undo-имена, сырые тексты Tracktion/JUCE/ALSA/плагинов, технические коды/пути/имена; не все ~190 причин `MixRecipe` (непокрытые/составные с ` (skipped)` — fallback EN); `rollback incomplete:`/`unknown restore error`; лог-строки рекордера/составное xrun-warning; where-префикс с кириллицей; live-switch языка нет (как P0.5); падежей/плюрализации нет |
| Статусы/спека | `STUDIO_SPEC.md` **1.37.0** (delivery note P0.5b, FR/NFR не менялись, changelog `[1.37.0]`); `PLAN_STUDIO_LEVEL.md` §1.5/§1.5b/§6/§7 (строка 1.6); `EPIC9_GAPS.md` §5.4z11 (+§5.4r обновлён); `MANUAL_TEST_I18N.md` §8 (P0.5b чек-лист); `USAGE_RU.md`/`USAGE.md` §16; `HANDOFF_MIX_MASTERING.md` §7.34/§1/§11; `docs/README.md`; `PLUGIN_SET.md` §4 (on-site identity на 105, 2026-12-24: `Robin Gareus | x42-dpl - Digital Peak Limiter Mono | LV2`, `... Stereo | LV2`, `LSP LV2 | LSP Limiter Mono | LV2`, `... Stereo | LV2`; 449 строк `--list-plugins` при пустом HOME; apt LSP 1.2.14 без True Peak) |
| Приёмка | **ручная приёмка P0.5b** (`MANUAL_TEST_I18N.md` §8 — RU-UI: A/B `Ab_Failed`/`Ab_LoadFailed`, mastering `Mst_SaveFailed`, export `Main_ExportFailed`/`Marker_StemsFailed`/`Could not start the offline render`, FX, Inputs/Tracks, Session guards, warnings, Device busy/not found, MixRecipe `where: reason`, `Cancelled`→«Отменено», аргументы verbatim; EN-регресс; CLI/JSON/логи EN) — **pending у владельца** (нужна сборка из `main` `a922bbe`+); ручная приёмка P2/P4 (на установленной `f52f156`) и `[5-3]` — pending; установленная `f52f156` не менялась; новая dmg — по решению владельца |
| Follow-up'ы (не блокеры) | m3 — явный флаг «уже локализовано» вместо character-heuristic; m5 — кэш/индекс разобранных шаблонов (395 ключей / 164 шаблона; message-thread, не в `paint`); drift-константы EN-строк движка + авто-сверка каталога; словарь новых `{action}`/`{limit}`/`{inputs}`; остальные recipe-причины/составные; Device/HUD/ConcertRecordDialog RU-визуал вручную; старые RU-термины («армить/тейк») — опционально |
| Очередь | **P5-1** on-site проверка/выбор кандидатов `PLUGIN_SET.md` §4 (state ≤ 2 MiB, скан/загрузка, рендер −13.5/TP, mono; identity подтверждены) **+ P5-3.4** гайд/примеры → **P5-2** свой плагин (отдельный репозиторий) → пакет R → агент; приёмка P0.5b/P2/P4/`[5-3]` у владельца; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC9_GAPS.md` §5.4z11/§5.5/§5.6; `HANDOFF_MIX_MASTERING.md` §7.34; `PLAN_STUDIO_LEVEL.md` §1.5b/§5.5; `MANUAL_TEST_I18N.md` §8; `STUDIO_SPEC.md` 1.37.0; `PLUGIN_SET.md` §4 |

---

## 0-пред-2. Снимок 2026-12-24 — P5-3.1 mono-check measurement доставлено (FR-MM-17, NG9); P5-1/P5-2/P5-3.4 pending

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `3f0acce`** — `merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report (FR-MM-17, NG9)` (`--no-ff --signoff`; ветка `feat/p5-3-mono-check` от `main` `45054a5` (P5-0 docs): `51962f8` + `3284b4c`; **8 файлов, +362/−1**; новый `src/studio/MonoSum.h`) + текущий docs-коммит (локальный, не запушен). Ранее: `45054a5` (P5-0 docs), `dd7ec50`, `fdf16e6` (P2-1e), `804fac8` (P4-4), `922a110` (P4-3c), `bf40b03` (P4-3b), `d94d6c8` (P4-3a), `36f2f9a` (P4-2), `efd5a36` (P4-1), `5bec73a` (recorder hotfix) |
| Ревью | `code-reviewer`: **`approve with comments`** на `3284b4c` (блокеров/мажоров нет): F1 — док-рассинхрон `MONO_CHECK.md` §2/§3/§4/§5/§7 (описывал 1-канальный метр, код — 2-канальный dual-mono) → закрыт docs-коммитом; m1 — нет автотеста CLI `--measure` (ручная проверка = ок); m2 — `monoBuffer` аллоцируется и для моно-файла (безвредно) — follow-up |
| Гейт 2 (ASan) | ASan на `3284b4c` (105, инкрементально): сборка **1 366 s**, `ctest` **12/12**, **527.53 s** (integration 473.45 s, unit 7.43 s); targeted ASan `mono check:*`, `mastering render*`, `WavExport*`, `render report*`, `region export*`, `stems export*`, `A/B reference:*` — **41/5 376** |
| Числа | Release (105): unit **272 / 193 325** (Mac 272 / 193 312); targeted 41 cases (5 374 assertions); Mac fast-set 3/3; `--i18n` OK; `add_test=12`; регресс — существующие тесты не ослаблены |
| Что вошло | `src/studio/MonoSum.h` (pure inline: `foldGain = 0.5f`, `foldSample(L,R) = 0.5*(L+R)`, `foldStereoToMono`, `computeDeltaStereoMonoLu` — неконечное → 0); `WavFileMeasurements` (`Measurements`) аддитивно `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` (`= monoSumIntegratedLufs − integratedLufs`); `measureFileControlled` (общий путь `--measure` и фонового замера отчёта): один потоковый проход (`blockSize = 16384`, без загрузки в память), **второй `te::LoudnessMeter` (2 канала)** на свёрнутом моно `mono = 0.5*(L+R)`, **дублированном в L и R** (dual-mono → BS.1770 суммирует каналы как у стерео-файла); моно-файл — второй метр не создаётся, поля копируются из `integratedLufs`/`truePeakDb`, `delta = 0`; `>2` каналов — только первые L/R (существующий стерео-`integratedLufs` при >2 каналах по-прежнему считает все — оговорка); `monoSumTruePeakDb` — TP свёрнутого сигнала (дублирование TP не меняет); существующие поля/`valid`/`error`/cancel не тронуты; NG9 — только движковый метр. `RenderReport` — те же 3 поля в JSON `measured` аддитивно (`measureError` → `measured:null`, `ok:false`, `measureError`, без новых ключей; `ok`/`targets`/`masterChain`/`selection`/`ab` не изменены); `src/main.cpp` `--measure` печатает 3 поля аддитивно (пользовательского `--help` по полям нет — только шапка-комментарий). Тесты: unit `mono check: fold-down arithmetic and stereo/mono delta` (17), `render report:*` (81, вкл. failure без новых ключей); integration `mono check: engine meter on folded mono and delta contract` (реальные WAV + движковый метр: correlated / anti-phase / wide / mono / 4 канала / тишина / отсутствующий файл), `mastering render:*` расширен |
| Фактические значения | 48 кГц/24 бит, 1.5 с, амплитуда 0.5; движковый метр: correlated `L=R` (440 Гц) → `delta = 0.0`, `monoSumIntegratedLufs = −6.7036` (= `integratedLufs`), `monoSumTruePeakDb = −6.0206` (= TP); wide (L 440 / R 660) → `delta = −3.0104`, `monoSum = −9.6367` (стерео `−6.6263`), TP `−6.439`; anti-phase (`L=−R`) → `monoSum = −100` (floor), TP `−100`, `delta = −93.2964`; моно-файл → поля = существующим, `delta = 0.0`; hard-panned/односторонний стерео → `delta ≈ −3.01 LU` (важно для интерпретации); 4 канала → `monoSum` не зависит от ch3/ch4 (равен correlated stereo-измерению); тишина → `−100/−100`, `delta = 0`; отсутствующий файл → invalid (как раньше) |
| Статусы/спека | `STUDIO_SPEC.md` **1.36.0** (delivery note P5-3.1, FR-MM-17 **partial**, changelog `[1.36.0]`); `MONO_CHECK.md` (dual-mono контракт §2/§3/§4/§5/§7, факт-блок); `MANUAL_TEST_P5.md` (`[5-3]` заполнен, факт-блок, ограничения); `MIXING_GUIDE.md` §6.1 (таблица `deltaStereoMonoLu`) / §10.2; `USAGE_RU.md`/`USAGE.md`; `PLAN_STUDIO_LEVEL.md` §5.5 (P5-3.1 done `3f0acce`, next P5-1 on-site + P5-3.4 → P5-2); `EPIC9_GAPS.md` §5.6/история; `HANDOFF_MIX_MASTERING.md` §7.33/§11; `docs/README.md` |
| Ограничения | UI-контрола/кнопки моно-проверки в v1 нет (решение (c), 0 i18n-ключей); `delta ≈ −3 LU` уже бывает у широкого/некоррелированного **и hard-panned** стерео (не путать с коллапсом — десятки LU/floor); `>2` каналов — сворачиваются только первые L/R, а стерео-`integratedLufs` считает все каналы; абсолютные LUFS моно-файла (1-канал) и dual-mono не сравнивать напрямую (~3 LU); Windows-ветка не собиралась; порог −1…−2 LU — ориентир, **не авто-гейт** |
| Follow-up'ы (не блокеры) | F1 docs-синк (этот коммит); m1 — автотест/смоук CLI `--measure`; m2 — не аллоцировать `monoBuffer` для моно-файла; **P5-1** on-site внешних плагинов; **P5-2** свой плагин; **P5-3.4** гайд/примеры `MIXING_GUIDE §6.1`; ручная приёмка `[5-3]` на новой сборке |
| Очередь | **P5-1** on-site проверка/выбор кандидатов `PLUGIN_SET.md` §4 (state ≤ 2 MiB, скан/загрузка, рендер −13.5/TP, mono; имена не утверждать без проверки) **+ P5-3.4** гайд/примеры → **P5-2** свой плагин (отдельный репозиторий; remote создаёт владелец) → P0.5b → пакет R → агент; ручная приёмка P2/P4 и `[5-3]` у владельца (`MANUAL_TEST_P2.md`, `MANUAL_TEST_P4.md`, `MANUAL_TEST_P5.md`); фикс macOS-раннера — отдельной строкой |
| Приёмка | **ручная приёмка P2/P4** на установленной `f52f156` — pending у владельца; `[5-3]` — на новой сборке с `3f0acce` (pending); новая dmg — по решению владельца; установленная `f52f156` не менялась |
| Детали | `EPIC9_GAPS.md` §5.5/§5.6; `HANDOFF_MIX_MASTERING.md` §7.33; `STUDIO_SPEC.md` 1.36.0; `MONO_CHECK.md`; `MANUAL_TEST_P5.md`; `MIXING_GUIDE.md` §6.1/§10.2; `PLAN_STUDIO_LEVEL.md` §5.5 |

---

## 0-пред. Снимок 2026-12-24 — P5-0 docs (ADR 0006, MONO_CHECK, MANUAL_TEST_P5); P5-1..P5-4 pending

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `dd7ec50`** (`docs: FR-MM-15 curated candidates and LV2 default fact`) + текущий P5-0 docs commit (локальный, не запушен; `docs: P5-0 — ADR 0006, mono-check spec and P5 manual skeleton`). Ранее: P2-1e `fdf16e6`, P4-4 `804fac8`, P4-3c `922a110`, P4-3b `bf40b03`, P4-3a `d94d6c8`, P4-2 `36f2f9a`, P4-1 `efd5a36`, P4-3, P2, P3, recorder hotfix `5bec73a` |
| Что доставлено (P5-0, docs-only) | **ADR 0006 Accepted** — `docs/adr/0006-stereo-spread-and-own-plugins.md` (D34/FR-MM-17/NG9/FR-MM-2/NFR-L-5; свой плагин — отдельный репозиторий, имя-дефолт `raw-radio/raw-radio-studio-stereo`, AGPLv3, JUCE 9.0.3 + CMake, VST3 macOS arm64 + Linux x86_64, AU macOS, LV2 не экспортируется; `NOTICE`/`LICENSES`/`DEPENDENCIES` студии не меняются); **`docs/MONO_CHECK.md`** (P5-3.1 контракт: измерение движковым `te::LoudnessMeter` на `0.5*(L+R)`, аддитивные `monoSumIntegratedLufs`/`monoSumTruePeakDb`/`deltaStereoMonoLu` в `--measure` JSON и `.report.json` `measured`; CLI/отчёт v1, UI-контрола нет; порог — ориентир, не авто-гейт); **`docs/MANUAL_TEST_P5.md`** (скелет `[5-0]`–`[5-4]`); строка `0006` в `docs/adr/README.md` — Accepted |
| Статусы/спека | `STUDIO_SPEC.md` **1.35.0** (delivery note P5-0 docs; NG9/FR-MM-2/FR-MM-15/FR-MM-17/D34 — ADR 0006 Accepted, MONO_CHECK; changelog `[1.35.0]`); `PLAN_STUDIO_LEVEL.md` §5.5 (P5-0.1 scout / P5-0.2 ADR / P5-0.3 mono spec / P5-0.4 manual skeleton — done; next P5-3.1/P5-1; §9 таблица/риск 15); `EPIC9_GAPS.md` §5.3/§5.6 (FR-MM-15/FR-MM-17/NG9; P5-0 done; P5-1..4 pending); `HANDOFF_MIX_MASTERING.md` §7.32/§11; `PLUGIN_SET.md` §4.2 (кандидаты ширины TBD); `MIXING_GUIDE.md` §6.1; `docs/README.md` |
| Кода нет | P5-0 — только `docs/`; `src/`, `tests/`, `CMakeLists.txt`, `NOTICE`/`LICENSES`/`DEPENDENCIES` не менялись; гейты/ревью для docs-only не требовались; `git diff --check` — чисто |
| Очередь | **P5-3.1** моно-проверка (код по `MONO_CHECK.md`: `Measurements`/`--measure`/`measured` + unit/integration, `add_test=12` не растёт) / **P5-1** on-site проверка кандидатов `PLUGIN_SET.md` §4 (state ≤ 2 MiB, скан/загрузка, рендер −13.5/TP, mono; имена не утверждать без проверки) → **P5-2** свой плагин (отдельный репозиторий; remote создаёт владелец) → **P5-4** приёмка → P0.5b → пакет R → агент; ручная приёмка P2/P4 у владельца (`MANUAL_TEST_P2.md`, `MANUAL_TEST_P4.md`); фикс macOS-раннера — отдельной строкой |
| Приёмка | **ручная приёмка P2/P4** на установленной `f52f156` — pending у владельца; новая dmg — по решению владельца; установленная `f52f156` не менялась |
| Детали | `EPIC9_GAPS.md` §5.5/§5.6; `HANDOFF_MIX_MASTERING.md` §7.31/§7.32/§11; `STUDIO_SPEC.md` 1.35.0; `PLAN_STUDIO_LEVEL.md` §5.5; `PLUGIN_SET.md`; `MONO_CHECK.md`; `MANUAL_TEST_P5.md`; `adr/0006-stereo-spread-and-own-plugins.md` |

---

## 0a. Снимок 2026-12-24 — P2-1e verification доставлено; P2-1 (1a–1e) и P4 в коде; PLUGIN_SET кандидаты

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `fdf16e6`** — `merge: P2-1e verification — render, relocation, orphan and mute/solo audio tests (FR-AUT-7)` (`--no-ff --signoff`; ветка `feat/p2-1e-verification` от `main` `762f4da`: `e9672f3` + минор-фикс `2c9a180`; только `tests/test_integration.cpp`, +655) + текущий docs-коммит (локальный, не запушен). До этого `804fac8` — P4-4. В `main`: P2-1a `f95bbd2`, P2-1c `08f37c4`, P2-1b `1fdc21e`, P2-1d `f52f156`, P2-2a `a666dee`, P2-2c `56ca1ba`, P2-2b `8ea56b9`, P2-2d `4735bd4`, P2-2e docs `584ca0c`, dedup `0c91e0c`, P4-1 `efd5a36`, P4-2 `36f2f9a`, P4-3a `d94d6c8`, P4-3b `bf40b03`, P4-3c `922a110`, P4-4 `804fac8`, **P2-1e `fdf16e6`** — **P2-1 (1a–1e) полностью доставлен в коде; P4 (P4-1..P4-4) полностью доставлен в коде** |
| Ревью P2-1e | `code-reviewer`: **`approve with comments`** на `e9672f3` (блокеров/мажоров нет; миноры m1–m4 закрыты `2c9a180`: структурная проверка `notes.json`, повторный reopen orphan-ghost'ов, комментарий pair-pan margin ~7.2 дБ, pair volume `Approx(12.0).epsilon(0.15)`) |
| Гейт 2 (P2-1e) | **ASan на `2c9a180` (105, инкрементально): `ctest` 12/12, `521.51 s`** (integration `471.41 s`, unit `3.50 s`); targeted ASan `automation:*` 42/42 (2 272) |
| Числа P2-1e | Release (105): unit **271 / 193 303**; новые P2-1e **5/5 (262 assertions)**; `automation:*` **42/42 (2 273)**; регресс **80/80 (7 497)** (`mix recipe*`, `mix scenes*`, `clipEdits:*`/`clip edits:*`, `plugin transfer*`, `WavExport*`, `A/B reference:*`, `reference A/B UI panel:*`); Mac fast-set 3/3; `--i18n` OK; `add_test=12` |
| Что вошло (5 тестов) | (1) рендер: track volume 12.00 дБ (`Approx(12.0).epsilon(0.15)`), pair volume 12.00 дБ, pair pan ±1 shift 7.23 дБ; (2) кривые и режимы переживают reopen и перемещённый каталог (`sourceFile.existsAsFile()`, `notes.json` без второй копии); (3) orphan ghost'ы master + linked pair: оба warning, `count==2`, живы валидные кривые, после save + третьего reopen оба ghost'а + `count==2`; (4) master mute при master pan curve: peak < 0.001, кривая не тронута; (5) замьюченный трек с volume curve: рендер тихий, solo сохраняет mute/кривую, un-solo возвращает уровень. Аудит: прод-багов нет; SIGSEGV в новом тесте (удержание `VolumeAndPanPlugin::Ptr` через `session.close()`) исправлен тестовым скоупом; 0 удалённых строк |
| PLUGIN_SET (FR-MM-15) | **partial** — `docs/PLUGIN_SET.md` §4 заполнен кандидатами по докам/пакетам (`scout`, on-site pending, P5-1; бинарники не бандлятся): #1 x42-limiter / dpl.lv2 v0.7.3 (GPL-3.0, LV2, true-peak toggle 4×, ceiling −10…0 дБ шаг 0.1, macOS universal pkg, Linux tar.gz/apt); #2 LSP Limiter `lsp-plugins` 1.2.38 (LGPL-3.0, True Peak-режимы с **1.2.24**; Linux офиц. архив, macOS только сборка; apt 1.2.14 True Peak не имеет); LoudMax v1.47 (closed freeware, macOS-only, решение владельца — без бинарников); baseline `AUPeakLimiter`; отклонённые — §4; путь без плагина `cm master`/ffmpeg (§6) |
| Факт LV2 | **LV2 включён по умолчанию** (`RAW_RADIO_STUDIO_ENABLE_LV2=ON`, `JUCE_PLUGINHOST_LV2=1` на всех таргетах вкл. macOS; отключается `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`); VST3 всегда, AU — только macOS; VST2/CLAP не поддерживаются. «opt-in/OFF» исправлено в `AGENTS.md`, `PLUGIN_SET.md`, `USAGE*`, `README.md`(уже ON), `PLAN_MIX_MASTERING.md`, `STUDIO_SPEC.md` |
| Приёмка | ручная приёмка **P2** (`MANUAL_TEST_P2.md` `[1a]`–`[1e]` + `[2-2*]`) и **P4** (`MANUAL_TEST_P4.md`) на установленной сборке `f52f156` — **pending у владельца**; новая dmg — по решению владельца; установленная `f52f156` не менялась (P2-2a–2d, P4-1–4, P2-1e в неё не входят) |
| Очередь | **P5-0.1 scout done → P5-1** on-site проверка/выбор кандидатов (state ≤ 2 MiB, скан/загрузка, рендер −13.5/TP, mono) → **P5-3** интеграция → P0.5b → пакет R → агент; приёмка P2/P4 у владельца; ADR 0006 planned; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC9_GAPS.md` §5.4z10/§5.5/§5.6; `HANDOFF_MIX_MASTERING.md` §7.30/§7.31; `STUDIO_SPEC.md` **1.34.0**; `PLAN_STUDIO_LEVEL.md` §3/§5.5; `MANUAL_TEST_P2.md`; `PLUGIN_SET.md`; `MIXING_GUIDE.md` §8.3–8.4/§9.2 |

---

## 0b. Снимок 2026-12-24 — P4-4 per-session mastering settings и диалог доставлены; P4 (1–4) полностью в коде

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `804fac8`** — `merge: P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)` (`--no-ff --signoff`; ветка `feat/p4-4-mastering` от `main` `b707f37` (UX-спека `docs/UX_MASTERING_SETTINGS.md`): `40a3902` (`feat(studio): P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`) + фиксы ревью `075f7c4`, `57a6f4d`; 21 файл, +3 459/−121; новые `src/studio/MasteringTargets.h`, `src/ui/MasteringSettingsModel.h`, `src/ui/MasteringSettingsDialog.{h,cpp}`, `src/ui/ActionRowLayout.h`, `assets/icons/sliders-horizontal.svg`) + текущий docs-коммит (локальный, не запушен). В `main`: P4-1 (`efd5a36`), P4-2 (`36f2f9a`), P4-3a (`d94d6c8`), P4-3b (`bf40b03`), P4-3c (`922a110`), **P4-4 (`804fac8`)** — **P4 (P4-1..P4-4) полностью доставлен в части кода** |
| Ревью P4-4 | 1-й раунд `changes requested` (M1 `--true-peak` на plain-сессии не включал `normaliseByLUFS` — флаг инертен; m1 rollback при ошибке `save()` оставлял failed-транзакцию в redo; m2 callback диалога без `sessionSerial`; m3 тест-гэпы/точность/CLI-бинарник; m4 locale-зависимый `strtod` в `parseNumeric`) → `075f7c4` → дельта `changes requested` (M-new `saveInternal(false)` без лифта monitoring bypass/bus-listen → временное состояние утекало в `.tracktionedit` + bypass оставался; m-a порядок проверок в callback; m-b тест silent-rename-fail; m-c fallback текста ошибки; m-d CLI-парсер `strtod`; m-e ниты) → `57a6f4d` → дельта **`approve with comments`** (блокеров/мажоров нет) |
| Гейт 2 (P4-4) | **ASan на `57a6f4d` (105, инкрементально): сборка `1 377 s`, `ctest` 12/12, `513.82 s`** (integration `463.77 s`); targeted ASan `mastering settings:*`, `mastering render*`, `WavExport*`, `A/B reference:*` — 40/40 (5 513) |
| Числа P4-4 | Release (105): unit **271 / 193 303** (Mac 271 / 193 290); `mastering settings:*` **10/10 (454)**; регресс **150/150 (10 131)** (`mastering render*`, `WavExport*`, `region export*`, `stems export*`, `A/B reference*`, `reference A/B UI panel*`, `mix recipe*`, `mix scenes*`, `automation:*`, `markup:*`, `meters:*`, `concert session:*`); Mac fast-set 3/3; `--i18n` OK; `add_test=12` |
| Что вошло | `MasteringTargets.h` (pure): `WavExportMastering`/`defaultMastering()` перенесены из `WavExport.h`, `MasteringSettings`, `validate/parseNumeric/canonicalize/toJson/fromJson/sameSettings/toWavExportMastering/applyCliOverrides`; диапазоны target −70.0…0.0, ceiling −30.0…0.0, дефолты `{true, −13.5, true, −1.0, false}`; `parseNumeric` — ручной ASCII decimal без locale, `,`/`.`, без экспоненты/ведущей точки; JSON 5 ключей, per-field default, `dither` всегда false; stored-цели квантуются к 0.1 дБ; `--normalise-lufs [target]`, `--true-peak [ceiling]` (включает `normaliseByLUFS=true` + `limitTruePeak=true` + ceiling), `--plain-render` (оба false), конфликт → exit 2. Session: корневое свойство `.tracktionedit` `rrsMasteringTargets` (JSON; не recipe/scene/notes/app-settings; переживает save/open); `getMasteringSettings()`/`setMasteringSettings(settings, error)` (+ алиасы `get/setMasteringTargets`, `masteringForSession`); валидация до мутации; одна undo `"Mastering settings"` + save; no-op равного; A/B guard; тихое сохранение `saveInternalQuietLiftingTransients()` (лифт monitoring bypass/bus-listen до записи, без модалок, подтверждение записи timestamp/probe+clean); откат `undoCurrentTransactionOnly()` + восстановление dirty; fallback `"Could not save the session."`. CLI (`main.cpp`): база = сессия (если Edit открыт) иначе `defaultMastering()`, `applyCliOverrides` поверх, флаги в сессию не пишутся, `parseNumeric`; проверено бинарём на 105 (plain-сессия + `--true-peak -0,5` → `normaliseByLUFS:true, normaliseToLevelDb:-15.0, limitTruePeak:true, truePeakCeilingDb:-0.5, dither:false`; `--plain-render` → оба false; `--normalise-lufs -14,5` → `-14.5`; `.tracktionedit` md5 не изменился). GUI: `exportSession`/`exportRegion`/Markup `Export mix` → `masteringForSession(session)`; `beginWavExport` без `defaultMastering()`; стемы/multitrack/raw — без mastering; отчёт `targets.*` = фактические значения; `dither` false. UI: `MasteringSettingsDialog` 440×330 (native title bar, Esc/Enter/Tab 1..7; `Normalise by LUFS` + `Target (LUFS)` 72×22, hint −70…0; `Limit true peak` + `Ceiling (dBTP)`, hint −30…0; статичная строка `Dither: off (24-bit)` без тумблера; caveat hold-back + CLI-override note; `Reset to defaults`/`Cancel`/`OK`; валидация `,`→`.`, строгий парсинг, диапазон, фокус в проблемное поле, диалог открыт; статусы `Mst_Saved*`/`Mst_SaveFailed{error}`), icon-only `masteringButton` (`sliders-horizontal.svg`) в тулбаре после `stemsButton` + пункт `Mastering settings...` (`Marker_MenuMastering`, id 4) в меню Markup; disabled при `anyExportBusy()` (вкл. A/B-замер) и без сессии; `sessionSerial` + `SafePointer` в callback; `ActionRowLayout.h` gap 8→6 (5-я кнопка не переносится на 1100×820). i18n: **28 новых ключей** EN/RU (`Main_BtnMastering`, `Main_MasteringTip`, `Marker_MenuMastering`, `Mst_*`) |
| Решения | R6-9 dither — подтверждено **off at 24-bit** (фиксировано, без тумблера/CLI v1; `targets.dither=false`); brickwall/−13.5 LUFS — свой DSP не пишем (NG9/D34), внешний лимитер в мастер-цепи через существующий хост или `cm`/ffmpeg вне студии; per-session targets — свойство Edit `rrsMasteringTargets`; **precedence CLI > session > defaults**; stored-цели квантуются 0.1 дБ, CLI override и отчёт — точные; `PLUGIN_SET.md` (FR-MM-15) — кандидаты **не утверждены** (research `scout` в работе, имена не выдумывать), бинарники не бандлятся |
| Follow-up'ы P4-4 (не блокеры) | свести лифт bypass/bus-listen в один приватный хелпер (`save()`/`saveAs()`/quiet; `saveVerified()` pre-existing без лифта); в `USAGE` отметить CLI-формат чисел (`,`/`.`, без экспоненты/ведущей точки); убрать мёртвую ветку `editFile == File()` в helper / ранний выход `isWriteSuppressed()` до probe; pre-existing флейка `bypass: autosave lifts and restores the monitoring bypass` (2/8 прогонов на Mac под нагрузкой — не P4-4); реальный запуск диалога/модальность — ручной пункт; silent-fail тест на root/Windows пропускается (`MESSAGE`); Windows-ветка не собиралась; ранее открытые follow-up'ы P4-1..P4-3 — сохраняются |
| Приёмка | **ручная приёмка P4** (`MANUAL_TEST_P4.md` `[4-1]`–`[4-4]`, вкл. визуал диалога/тулбара/RU) — **pending у владельца**; сборка — из `main` `804fac8`+ или новая dmg (решение владельца). Установленная `f52f156` не менялась (P4-1..P4-4 и P2-2 2a–2d в неё не входят) |
| Очередь | **next P5** (стерео-спред/ширина + внешние/свои плагины, ADR 0006) → **P0.5b** → пакет **R** → агент; **P2-1e** (добор тестов/приёмка P2); дождаться **приёмки P4**; фикс macOS-раннера — отдельной строкой |
| Детали | `EPIC9_GAPS.md` §5.6 (R6-2/7/8/9, статус-блок P4-4); `HANDOFF_MIX_MASTERING.md` §7.29, §11; `PLAN_STUDIO_LEVEL.md` §5; `STUDIO_SPEC.md` 1.33.0; `MANUAL_TEST_P4.md` §9 `[4-4]`; `PLUGIN_SET.md`; `UX_MASTERING_SETTINGS.md`; `MIXING_GUIDE.md` §8.4/§8.5; `USAGE_RU.md` §19 / `USAGE.md` §19 |

---

## 0c. Снимок 2026-12-24 — P4-3c reference A/B panel UI доставлено; P4-3 полностью в коде (история)

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `922a110`** — `merge: P4-3c reference A/B panel UI, model and i18n (FR-AB-1…5)` (`--no-ff --signoff`; ветка `feat/p4-3c-ab-ui` от `main` `cd0da4f` (UX-спека `docs/UX_AB_REFERENCE.md`): `6de5706` (`feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)`) + фиксы ревью `c4384e9`, `9996aad`, `c5bd920`; 16 файлов, +4 053/−6; новые `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`) + текущий docs-коммит (локальный, не запушен). В `main`: P4-1 (`efd5a36`), P4-2 (`36f2f9a`), P4-3a (`d94d6c8`), P4-3b (`bf40b03`), **P4-3c (`922a110`)** — **P4-3 полностью доставлен в части кода (P4-3a/3b/3c)** |
| Ревью P4-3c | 1-й раунд `changes requested` (M1 selection pin не сбрасывался; M2 `composeRows` терял meta в measuring/cancelling; M3 raw-`this` в асинхронном `FileChooser` callback `chooseAbReference`; M4 selection-span без clamp по длине Edit; m1 `Ctrl+T` на Mac; m2 repaint при смене только имени/пути эталона; m3 loader failure без `onStatus`; m4 прямые load-методы без проверки lock/`exportBusy`) → `c4384e9` (плюс найден и исправлен LevelMeasurer UAF в `buildConcertEdit`) → дельта `changes requested` (B1 UAF в `beginConcertRecording`/`removeAudioTrack`/`removeCueMix`/`discardNewInstrumentTrack`; M1 смена `pinned` без repaint; m1 stale `localLoadError`; m2 hotkey-тест) → `9996aad` → дельта `changes requested` (B1 early-failure `buildConcertEdit` + `openConcertSession` `edit.reset()` без detach; M1 тест attach метра до удаления; m1 submix move; m2 master-meter identity) → `c5bd920` → дельта **`approve with comments`** (блокеров/мажоров нет) |
| Гейт 2 (P4-3c) | **ASan на `c5bd920` (105, инкрементальная сборка 1276 s): `ctest` 12/12, `503.35 s`** (integration `453.07 s`); targeted ASan `meters:*`, `concert session:*`, `A/B reference:*`, `reference A/B UI panel:*` — 30/5 221 (на `9996aad` `501.68 s` — не канон) |
| Числа P4-3c | Release (105): unit **267 / 189 349** (Mac 267 / 189 336); targeted **104 / 8 740**; B1-тесты **2 / 43**; `concert session:*` 10/181; Mac fast-set 3/3; `--i18n` OK; `add_test=12`. Unit `A/B UI model:*` — 8 `TEST_CASE`, integration `reference A/B UI panel:*` — 3 `TEST_CASE` (grep на `922a110`) |
| Что вошло | `ReferenceAbPanel` — компактный бар 56 px в правой колонке над нижней панелью (не в `MixerPanel`; master-бюджет 220/22/25 и пресеты не тронуты), видим, когда `!concertMode`, Edit открыт, есть трек или эталон и высота ≥ 142 (56+6+80); row1 `[A/B][source] filename…` + `[Session][Selection] [MIX][REF] [Measure/Cancel] [Clear] [Load default] [WAV...]`, row2 статус, row3 deltas+meta, 2 px accent-прогресс; `AbReferenceUiModel.h` (pure): приоритет `locked > exportBusy > loadError > empty/loaded/measured(+error)`, `classifyMeasurementDone`, span Session/Selection с clamp `[0, editLength]`, pin Selection не «воскресает», loader failure → `loadError`, ошибка поверх валидного эталона не теряет старый; контролы `Load default`/`WAV...` (`Kind::reference`, `SafePointer` + `serialAtOpen`)/`Clear`/`MIX↔REF`/`Measure`/`Cancel`/`T`-хоткей (без модификаторов, вкл. `Ctrl` на macOS, repeat-guard, без эталона не потребляет); `editlock::lockedPanels` остаётся **7**; **38 ключей `Ab_*`** EN/RU; `last directory: reference`; **Session (bonus):** LevelMeasurer UAF — `detachMeters()` перед каждым `edit->deleteTrack`, early-failure `buildConcertEdit`, `openConcertSession` failure-ветки, defensive detach, `metersMatchCurrentTracks()` + refresh после submix move, test-hook `setConcertBuildFailForTests`, ASan-регрессы B1 |
| Follow-up'ы P4-3c (не блокеры) | B1-тесты на фиксированных 150 ms (polling/хук refresh); `hasTrackMeterClientForTests()` не проверяет identity; defensive `detachMeters()` — fallback; `metersMatchCurrentTracks()` при `masterMeter==nullptr`; `decideAbHotkey`/`keyPressed` e2e; Session-мутаторы без guard (`storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen`, editor-хелперы); слабые cue/convert guard-тесты; `close()` + `routingSavePending`; `ab`-блок GUI-отчётом не пишется (`WavExportRange::abReport` не передаётся); `getAbReferenceInfo().measured` не заполняется; Windows-ветка не собиралась; ручной звук/click-free |
| Приёмка | **ручная `[4-3c]`** (визуал/RU/click-free MIX↔REF/T на реальном устройстве, `lissa-day-041226` read-only) — **pending у владельца**; сборка — из `main` `922a110`+ или новая dmg (решение владельца). Установленная `f52f156` не менялась (P4-1/P4-2/P4-3a/3b/3c и P2-2 2a–2d в неё не входят) |
| Очередь | **next P4-4** (−13.5 LUFS/mastering UI/VST/docs) → P5 (стерео-спред/ширина + внешние/свои плагины, ADR 0006) → P0.5b → пакет R → агент; **P2-1e** (добор тестов/приёмка P2); R6-9 dither — решение владельца (открыт); фикс macOS-раннера — отдельной строкой; приёмка P4-1/P4-2/P4-3 — `MANUAL_TEST_P4.md` (`[4-1]`, `[4-2]`, `[4-3b]`, `[4-3c]`) |
| Детали | `EPIC9_GAPS.md` §5.6 (R6-6 `delivered in code (P4-3a/3b/3c); manual acceptance pending`, R6-8 note); `HANDOFF_MIX_MASTERING.md` §7.28, §11; `PLAN_STUDIO_LEVEL.md` §5; `STUDIO_SPEC.md` 1.32.0; `MANUAL_TEST_P4.md` `[4-3c]`; `MIXING_GUIDE.md` §8.5; `USAGE_RU.md` §18 / `USAGE.md` §18 |

---

## 1. Где мы были (снимок 2026-12-23, P4-3b) — история

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `bf40b03`** — `merge: P4-3b reference A/B plugin, streaming sync, session API and report (FR-AB-1…5)` (`--no-ff --signoff`; ветка `feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5` + фиксы ревью `a755850`, `858b600`, `b3642ec`; 17 файлов, +5 173/−34; новые `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`) + текущий docs-коммит (локальный, не запушен). В `main`: P3 (`76cbf02`), concert-prep (`4f71621`), retake/collapse (`061a89e`), recorder hotfix (`5bec73a`, FR-CAP-30/31), P2-1a (`f95bbd2`), P2-1c (`08f37c4`), P2-1b (`1fdc21e`), P2-1d (`f52f156`), P2-2a (`a666dee`), P2-2c (`56ca1ba`), P2-2b (`8ea56b9`), P2-2d (`4735bd4`), P2-2e docs (`584ca0c`), P2-2 dedup (`0c91e0c`), P4-1 (`efd5a36`), P4-2 (`36f2f9a`), P4-3a (`d94d6c8`), **P4-3b (`bf40b03`)**. Ранее: `36f2f9a`, `efd5a36`, `0c91e0c`, `584ca0c`, `4735bd4`, `8ea56b9`, `56ca1ba`, `374a057`, `a666dee`, `11fed4f`, `becd934`, `a837905`, `689e42c` |
| Гейт 2 | **последний — P4-3b (`b3642ec`, merge `bf40b03`): ASan 12/12 (`492.68 s`) на 105** (инкрементальная сборка `1140 s`; integration `442.46 s`, unit `3.45 s`; на `858b600` `490 s` — не канон; targeted ASan `A/B reference:*` 16/4 753, `master chain*` 3/111, `master loudness*` 1/549, unit `A/B *` 6/2 258); **P4-2 (`fa5f1be`, merge `36f2f9a`): ASan 12/12 (`466.22 s`) на 105** (инкрементальная сборка `569 s`; integration `416.24 s`, unit `3.42 s`; промежуточные фиксы `2d63dde`/`99b3a66`/`e0f07df` — `467.33`/`467.86`/`468.45 s`, не канон); **P4-1 (`bd0a231`, merge `efd5a36`): ASan 12/12 (`457.68 s`) на 105**; **P2-2 dedup (`330ea2e`, merge `0c91e0c`): ASan 12/12 (`449.78 s`) на 105**; ранее P2-2d (`e9184eb`, merge `4735bd4`): Release **12/12** (`387.21 s`) + ASan **12/12** (`448.98 s`) на 105 (ASan-сборка полная 1309 s; Release build 146 s); **gate policy 2026-12-22:** Release на каждом пакете сейчас не обязателен — гейт = инкрементальная ASan-сборка + `ctest` 12/12 на 105, Mac fast-set опционален, гейт может идти параллельно дельта-ревью; Release-числа прежних записей — исторические (`DEVELOPMENT.md` §1, `HANDOFF_MIX_MASTERING.md` §8); **recorder hotfix (`6de3bc3`, merge `5bec73a`):** Release **12/12** (`352.61 s`) + ASan **12/12** (`401.86 s`) на 105 (первый ASan — stale `test_studio.cpp.o` со старым enum `Concert_ChannelLocked`, не код; после пересборки 12/12); **concert-retake-collapse (`be13c87`, merge `061a89e`):** Release 12/12 (`350.12 s`) + ASan 12/12 (`397.84 s`); **concert-prep (`2caa5d0`, merge `4f71621`):** Release 12/12 (`341.26 s`) + ASan 12/12 (`390.72 s`); **P3-3/P3-4 UI (`0f4b37d`, merge `76cbf02`):** Release 12/12 (`334.23 s`) + ASan 12/12 (`384.92 s`); P3 база: Release 12/12 (`331.69 s`) + ASan 12/12 (`380.10 s`) |
| Локальные числа concert-prep (`2caa5d0`) | автор: fast-set **3/3**, unit **219 / 83 231**, integration `concert Open*,concert recording*` **8/172**, `check_ui_ascii.py src --i18n` OK, `add_test`=12 (на `d390741`: unit 219 / 83 191, `concert Open*` 2/46); ревьюер: integration `concert Open*` **4/4 (76 assertions)** |
| Локальные числа P3-3/P3-4 UI (`0f4b37d`) | автор: fast-set **3/3**, unit **216 / 82 768**, targeted integration **28/28 (1053)** на Mac, `check_ui_ascii.py src --i18n` OK, `add_test`=12 (+4 integration, 3 обновлены); ревьюер: unit **216 / 82 768**, **8 новых ключей EN/RU**, **6 удалено** |
| CI (необязателен) | **не гейт**, не переоткрывать (`DEVELOPMENT.md` §1, owner decision 2026-12-15). Run P3 **`50450653832`** — на момент записи `queued` (ubuntu in_progress, macOS/asan queued), проверить позже; P0.5/P1 — `completed/cancelled` (ubuntu+asan success, macOS/publish cancelled — не блок); FX-фикс `50373614280` — перепроверить; P0 `50287023067` — перепроверить |
| Гейт 2 / тесты P3 (база) | Release **12/12** (`331.69 s`) + ASan **12/12** (`380.10 s`) на 105; локально fast-set 3/3, unit **214 / 82 434**, targeted integration **88/88 (3724)**, `add_test`=12, `check_ui_ascii.py src --i18n` OK |
| Ревью P3 (база) | 1-й раунд `changes requested` (B1 bus-listen New/Open, B2 autosave, M1 send undo/drag, M2 `loadMixFile` UAF, M3 lazy loudness meter, миноры) → фикс `edfc364` → **`approve with comments`** (follow-ups — §7.12) |
| Ревью P3-остатка | **дельта `approve with comments` на `0f4b37d`** (`14d4f7c` + фикс `0f4b37d`; 1-й раунд `changes requested` — B1 wrong-scope Clip/Master paste, M1–M8); **смержен `76cbf02` — delivered**; открытые follow-up'ы (M-A пустая цепь-очистка — Major и др.) — `EPIC9_GAPS.md` §5.4v, `HANDOFF_MIX_MASTERING.md` §7.13; `docs/UX_FX_WINDOW.md` §8 синхронизирован |
| Ревью concert-prep | **`approve` на `2caa5d0`** (`d390741` + фикс `2caa5d0`, merge `4f71621`; на `d390741` — `approve with comments`: Major `deviceLost` на idle-подготовленной сессии + 2 minor); **delivered** — FR-CAP-28 (Open), FR-MX-9 (фейдеры 0.1 дБ), FR-MET-1 (моно-VU); открытые follow-up'ы (§5.4w / §7.14): Enter/Esc в TextEditor, ранний транспортный Record до ready, makeup без wheel, concertTakeStartedMs/concertLimitMinutes nit, destructor flush InputsTracksPanel nit |
| Пакет retake/collapse (delivered) | **`feat/concert-retake-collapse` @ `be13c87` (от `f616862`) → merge `061a89e` — delivered:** FR-CAP-29 retake и FR-MX-10 сворачивание Inputs/Tracks | **ревью `approve with comments` на `be13c87`** (блокеров нет); гейт 2 на `be13c87`: Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`; локально fast-set 3/3, `--i18n` OK, `add_test=12`, integration на 105: `concert retake*` 2/89, `Inputs/Tracks panel: manual collapse*` 1/13; **установлено devops 2026-12-19** — dmg `134cceae…`, бинарь `4ce12769…`, installed — awaiting owner acceptance; open follow-up'ы — §7.15 / `EPIC9_GAPS.md` §5.4x; чек-лист `MANUAL_TEST_CONCERT_PREP.md` §3a |
| P2-1a automation core (delivered) | `feat/p2-1a-automation-core` от `2c21da3`: `8e5cad0` + фикс `b8fd611` → **merge `f95bbd2`** — **delivered** (ревью `approve with comments` на `b8fd611`, блокеров/мажоров нет) | FR-AUT-1/2/5/7 partial: `AutomationMap.h` (конвертер); Session API track volume/pan + master volume/pan + linked pair (set/clear/offset/get; одна undo-транзакция; `persist=false` без записи; legacy wrappers; generic API отклоняет участника пары; legacy volume — совместимость до v4); master mute wins (`MonitorLimiterPlugin` `rrsMasterMuted` zeroing; monitoring+render; FR-LIM-5 note; fail-closed); static setter guards + `MixRecipeApply` pre-pass; orphan warning (`warning: ignored orphan automation curve for missing parameter '<paramID>'`); undo/redo fix; FR-AUT-2 correction (`getCurve()`), FR-AUT-3 per-track (реализация 1b) | **delivered (merge `f95bbd2`; §5.4z):** гейт 2 на `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s` (на `8e5cad0` до фикса `359.71 s`/`410.05 s` — не канон); unit **230 / 84 016**, integration `automation:*` **10/10 (422)**, регресс 59/59 (2088) / 67/67 (2421); Mac fast-set 3/3, `--i18n` OK, `add_test=12`; **install новой сборки — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance** (`5bec73a` неизменна, приёмка pending); `UX_AUTOMATION.md`/`MANUAL_TEST_P2.md` в main; далее 1c → 1b → 1d → 1e → P2-2 |
| P2-1c recipe v4 (delivered) | `feat/p2-1c-recipe-v4` от `f7e73a7`: `85f0e63` → **merge `08f37c4`** — **delivered** (ревью `approve with comments`, блокеров/мажоров нет) | `MixRecipe` v4: `panAutomation[]`, `masterAutomation` (volume/pan), `pairAutomation[]` по `pairId`; v4-поля отвергаются в `<4`; writer минимальный (v1–v3 байт-в-байт); дубли `automation[]`/`panAutomation[]`/`pairAutomation[]` запрещены (`automation[]` — ужесточение и для v1–v3); capture: пара один раз в `pairAutomation[]` (`optional:true`), участники не дублируются; apply: конфликты пары (`panAutomation` участника — ошибка; member `automation[]` + pair `volume` — ошибка), unknown `pairId` optional→warning/skip; cheap P2-1a fixes (pair-offset no-op, reopen `masterMuted` fail-closed, `Session.h:3024`) | **delivered (merge `08f37c4`; §5.4z2):** гейт 2 на `85f0e63` Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`; unit **231 / 84 201** (`mix recipe v4` 185 assertions), `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472), регресс passed; Mac fast-set 3/3, `--i18n` OK, `add_test=12`; install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance (`5bec73a` неизменна, приёмка pending); далее 1b → 1d → 1e → P2-2 |
| P2-1b modes/write-on-move (delivered) | `feat/p2-1b-modes-write` от `03f9712`: `110f773` + фикс `5e77759` → **merge `1fdc21e`** — **delivered** (дельта-ревью `approve with comments` на `5e77759`, M1/M2 закрыты) | per-track режимы `read/touch/latch/write` (`AutomationModes.h`, persist в Edit, undo `Automation mode`), write-on-move (пасс = одна undo `Automation pass`, dirty по открытым действиям, touch/write punch-out, latch до stop, `write→latch` мастера только если писал, offline render resume, `isRecording` guard, pair refusal), обобщённые offset-жесты (pan трека/master volume/pan), mixer write/trim/offset + WR-бейдж (`Auto_BadgeWrite`), ключи `Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded` | **delivered (merge `1fdc21e`; §5.4z3):** гейт 2 на `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`; unit **233 / 84 450**, `automation:*` **20/20 (737)**, регресс 47/47 (2454)/13/13 (553); Mac fast-set 3/3, `--i18n` OK, `add_test=12`; install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance (`5bec73a` неизменна, приёмка pending); далее 1d → 1e → P2-2 |
| P2-1d lane UI (delivered) | `feat/p2-1d-lane-ui` от `689e42c`: `ef80e71` + фикс `553e40c` → **merge `f52f156`** — **delivered** (дельта-ревью `approve with comments` на `553e40c`, M1/M2 закрыты) | `AutomationLaneLayout.h` (64 px / master-лейн / gutter 112 / hit 9 px / Bézier 8 px / engine Bézier / регресс геометрии), `AutomationSnap.h`, `AutomationLaneModel.h` (настройки `ui.automation*`); Session point API (`AutomationCurveTarget`, add/move/setCurve/delete/clear/get, `hasAutomationTarget`, `getIgnoredOrphanAutomationCount()`, `getAutomationPassStartSeconds()`); лейн в `MainComponent` (AUTO/×, следование, точки/Bézier/Linear/Clear, Vol/Pan/режимы, snap/Alt, live-пасс `WR`, orphan hint, empty state, `EditActionLock` 6→7 `"automation"`, busy scrim, `isRecording()` guard, pair-лейн через pair API без режима/live), `AUTO`/`WR`-бейджи (`Auto_Badge`, `Auto_BadgeTip`), **39 ключей `Auto_*`** (4 из 1b + 35); fix `553e40c`: M1 engine Bézier parity (75 assertions), M2 `layoutTrackFxRow` (AUTO скрыт <16 px, B/FX минимумы), minors (кэш, `pointAt`, один `AUTO→WR`, bounds, no-op move/setCurve) | **delivered (merge `f52f156`; §5.4z4):** гейт 2 на `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s` (на `ef80e71` до фикса: Release 12/12 `370.24 s`, ASan 11/12 — флейк `playback_selftest`, на `553e40c` прошёл — не канон); unit **241 / 183 835** (+8), `automation:*` **24/24 (1006)** (+4, вкл. engine-parity 75), регресс **75/75 (2702)**; Mac fast-set 3/3, `--i18n` OK, `add_test=12`; **P2-1 (1a–1d) в `main`**; **dmg/install — DONE (devops, 2026-12-21):** сборка `f52f156` — dmg `3335bcd6…` (15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID), бинарь `51fd6e04…` (32 420 704 B, `--version` 0.1.3, quarantine снят, GUI не запускался) — **installed — awaiting owner acceptance**; rollback `…20261221T151534Z/` = прежняя `5bec73a` (`f1a69853…`); далее 1e → P2-2 |
| P2-2a core / P2-2c recipe v5 (delivered) | P2-2a: `feat/p2-2a-plugin-automation-core` от `becd934`: `0ee88b9` + test fixes `dcb3063`/`2b07f75` → **merge `a666dee`** (ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75`: Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846)); P2-2c: **`feat/p2-2c-recipe-v5` от `11fed4f` (код-база `a666dee`): `985aac9` + фикс `1fdba0d` → merge `56ca1ba`** (ревью `approve with comments` на `985aac9` → дельта `approve with comments` на `1fdba0d`; гейт 2 на `1fdba0d`: Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `automation:*` 29/29 (1451), `plugin transfer*` 13/13 (462)) | P2-2a (FR-AUT-8 фаза 2, ядро): `PluginParameterMap.h`, listing builtin/external на треках/bus/мастере, `get/set/clearPluginParameterAutomation`, plugin-kind point CRUD, static guards, orphan/render/reopen; scope v1 — эффекты на треках/bus/мастере (clip-плагины/инструменты вне v1). P2-2c (FR-AUT-7/8 фаза 2, рецепт): **`MixRecipe` v5 — `pluginAutomation[]`** (корень и сцены): `scope` `track`/`bus`/`master` (`trackIndex` 1-based; `bus` exact cue-mix имя; `master` без обоих); идентификация плагина ровно одна ветка — builtin (`builtin`+`index`≥0, default 0) или external (`vendor`+`name` trim non-empty+`ordinal`≥0, default 0); `params`/`state`/`enabled` запрещены; `paramId` non-empty; `points` обязателен (пустой = clear): `time`≥0 non-decreasing, `value` normalized 0..1, `curve` −1..1 default 0; лимиты 10 000 точек/1000 entries; дубли ключа/неизвестные ключи → ошибка; `version<5` → `requires version 5`, версия 6 → `expected 1 .. 5`. Writer минимальный (v1–v4 байт-в-байт; `pluginAutomation` только при непустом; `index`/`ordinal` только >0; `needsVersion5`/`effectiveVersion`). Capture: непустые кривые, cue-return → `scope:"bus"`, `optional:true`, пустые vendor/name → warning+skip, protected/instrument/clip не листятся. Apply: phase 1 (до мутаций) — валидация/резолв с учётом плановых инсертов и exact removals, keep-set `pluginsExact` (достижимые цели с существующим параметром), кап 1000 и для hand-built `Recipe`; missing plugin/parameter: optional → warning+skip, required → ошибка; protected/instrument/clip → ошибка (instrument даже optional); плановый external `paramId` проверяется отложенно сразу после блока вставки плагинов при `writesSuppressed` до успеха (при провале файл/аудит не пишутся; в памяти формы/вставка уже применены — исключение в `MixRecipeApply.h`); phase 2 `sameCurve`-skip только при `pluginsExact`, clear/set с `persist=false`, `++Outcome::pluginAutomation`, `pluginAutomationChanged`, `onlyExternalRecipe` учитывает `pluginAutomation`; sparse-рецепт с только-optional пропусками делает один save; `persist=false`/no-op — без записи. Сцены v5 (тот же parse/apply, `RegionSceneGuard`), `--apply-mix`/`MixFileModel` v1..v5 | §5.4z5/§5.4z6; `MANUAL_TEST_P2.md` `[2-2a]`/`[2-2c]` (в установленную `f52f156` не входят); `UX_AUTOMATION.md`, `MIXING_GUIDE.md`; далее **2b** write-on-move → **2d** UI lane picker/FX ParamRow → **2e** |
| P2-2b plugin parameter write-on-move (delivered) | **`feat/p2-2b-plugin-write` от `374a057`: `c355aee` → merge `8ea56b9`** (ревью `approve with comments` на `c355aee` — блокеров/мажоров нет, миноры в follow-up; гейт 2 на `c355aee`: Release 12/12 `385.04 s` (build 132 s) + ASan 12/12 `444.56 s`; configure→build ~1046 s, первичный локальный ssh оборвался по 900-секундному лимиту инструмента во время ASan-сборки, удалённый процесс продолжился, лог `ctest` подтвердил 12/12, exit 0 — не падение гейта; unit 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*` 13/13 (462)) | FR-AUT-8 фаза 2, write-on-move plugin-параметров: Session API `beginPluginAutomationWrite(target, error, persist=true)` / `updatePluginAutomationWrite(target, normalisedValue, error)` / `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`, `getPluginParameterAutomationValue(target)` (normalised 0..1); `AutomationWritePass` расширен plugin-целью, один пасс = одна undo `Automation pass`, dirty по `getNumActionsInCurrentTransaction() > 0` + `sawRecording`, пустой пасс — без undo/save, `persist=false` — без записи, один save в конце; запись через движок (`parameterChangeGestureBegin/End` + `setParameter(pluginparam::normalisedToNative(valueRange, v), sendNotification)`, flush 10 Hz); NaN/±Inf и выход за 0..1 — отказ с EN-ошибкой (не clamp). Трек-плагин делит `Track::automationMode` с volume/pan; `read`/не-playing/`isRecording`/`isRendering` — отказ; смена режима точки не удаляет; **master plugin write запрещён** (`Master plugin parameters do not support write-on-move.`). Touch/write — punch-out на gesture end (`write→latch` движком); latch — пасс до stop; plugin-carrying play-start punch-in в `beginAutomationPassForPlayStart`; расширены `recordAutomationPassActivity`, `endAutomationPassEngineGestures`, `finishAutomationPassAfterTransportStop`, `abortAutomationPassForUndoRedo`/`EditReplacement`, `suspend/restoreAutomationWriteForRecording`, offline-render resume; `!edit->isRendering()` в finish-таймере и guard'ах begin/update. Refusals: master/clip (`clipIndex>=0`)/instrument/protected/inactive/missing/no param, второй target при открытом пассе, volume/pan↔plugin пасс взаимоисключение, mutation API (`set/clearPluginParameterAutomation`, point CRUD) при пассе; linked-pair member plugin write разрешён (pair-API только volume/pan), volume/pan pair-refusal сохранён. 4 новых integration-кейса (33 `automation:*` всего; старые тесты не изменены — 0 удалённых строк) | §5.4z7; `MANUAL_TEST_P2.md` `[2-2b]` (в установленную `f52f156` не входит); `UX_AUTOMATION.md`, `MIXING_GUIDE.md`; далее **2d** UI lane picker/FX ParamRow → **2e** |
| P2-2d plugin parameter UI (delivered) | **`feat/p2-2d-plugin-ui` от `main` `e5ec6f4` (UX-спека `docs/UX_AUTOMATION.md`): `added2b` + `a727faf` + `e9cd17a` + `e9184eb` → merge `4735bd4`** (`merge: P2-2d plugin parameter UI — lane FX picker, FX ParamRow, AUTO/WR badges (FR-AUT-6/8)`; `--no-ff --signoff`): ревью 1-й раунд **`changes requested`** на `a727faf` (B1 — отказ `beginPluginAutomationWrite` в FX-строке проваливался в static/ломал `Automation pass`; M1 — порог `AUTO` 62 px vs канон 54; миноры) → фикс `e9cd17a` → дельта **`approve with comments`** (B1/M1 закрыты; миноры в follow-up) → гейт ASan выявил over-constrained тест B1 (`flushPluginStateToValueTree` добавляет пустое undo-действие — pre-existing) → фикс теста `e9184eb` → **гейт 2 на `e9184eb` (105):** Release 12/12 `387.21 s` + ASan 12/12 `448.98 s` (ASan-сборка полная 1309 s; Release build 146 s); локально (Release) unit **245 / 185 437**, `automation:*` **37/37 (2 032)**, `fx panel*` **2/2 (174)**, `automation fx picker:*` **1/1 (41)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12` | FR-AUT-6/8 фаза 2, plugin parameter UI: 19 файлов (новые `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`); FX-чип `FX ▾` + поповер 280×≤320 (группы, `(k)`, галочка, скролл, клавиатура, Esc/клик-вне, empty); plugin-лейн (ось normalized 0..1, сетка 0/0.5/1, 2-строк. gutter, readout `formatPluginParameterValue`+кэш, жесты/undo plugin-kind, live `WR`/30 Hz poll только при записи/пассе); persist `ui.automationFxTarget`/`ui.automationMasterFxTarget` (старые ключи совместимы; нерезолв → fallback `Vol` без перезаписи); master-plugin — кривые/точки можно, режим disabled + `Auto_MasterPluginNoWrite`, `WR` нет; track-plugin делит `Track::automationMode`; builtin `ParamRow` 54 px + `AUTO`/`WR` под label + write-on-move drag (`begin/update/endPluginAutomationWrite`; иначе статика + `Auto_NotPlayingHint`; master — статика+тултип; B1 — отказ не проваливается в static); external — `[Editor][Automation]` в right header (редактор hide, не destroy), строки 28 px, `Auto_FxParamsEmpty`; мастер — без `WR`/записи; микшер `AUTO` min **24 px**, скрыт на стрипах **< 54 px** (`autoBadgeMinStripWidth = 24+2+12+2+14`), armed при plugin-кривой/режиме трека, `WR` при plugin-записи трека (мастер — только vol/pan); 10 новых ключей #40–#49 (всего 49 `Auto_*`, 39 не тронуты); backend: no-op set/clear (ε), `valuesClose`, external identity trim+ignore-case, `perform == false` → ошибка, строгий percent-кодек, mixer-хелперы, `!isRendering()` guard, throttle 300 мс, `sceneChangeInvalidatesLaneCache` | §5.4z8; `MANUAL_TEST_P2.md` §4e `[2-2d]` (в установленную `f52f156` не входит); `UX_AUTOMATION.md` (delivered; 49 ключей), `USAGE*`, `MIXING_GUIDE.md` §7; **P2-2a–2d доставлены, 2e — docs-пакет** |
| Следующий шаг | **1. P4-3b reference A/B core доставлено (`bf40b03`; база P4-3a `d94d6c8`), next P4-3c UI A/B** (FR-AB-1…5: панель/переключатель/provenance/дельта/measuring-состояния, i18n, manual checklist) → **P4-4** −13.5 LUFS/mastering UI/VST/docs → P5 (стерео-спред/ширина + внешние/свои плагины, ADR 0006) → P0.5b → R → агент (независимые пакеты можно вести параллельно в отдельных worktree — owner decision 2026-12-22); **P2-1e** (добор тестов/приёмка P2); новая dmg — после P4 / решения владельца. **Установленная сборка `f52f156` не менялась** (P4-1, P4-2 и P2-2 2a–2d в неё не входят): полная приёмка владельцем по чек-листам — pending (владелец 2026-12-22 **бегло проверил, всё ок**; dmg `3335bcd6…`, 15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID; бинарь `51fd6e04…`, 32 420 704 B, `--version` 0.1.3; rollback `…20261221T151534Z/` = прежняя `5bec73a` `f1a69853…`) — **не выдавать за принятое**. **2. Приёмка P4-1** — `MANUAL_TEST_P4.md` (`[4-1]`; на сборке из `main` `efd5a36`+ или новой dmg); приёмка P2 — `MANUAL_TEST_P2.md` (`[1a]`–`[1d]`, §3b/§3c/§4a + `[2-2a]`/`[2-2c]`/`[2-2b]` API/тесты; `[2-2d]` — §4e), `MANUAL_TEST_CONCERT_PREP.md` (base + §3a + §6 hotfix), `MANUAL_TEST_C4.md` §3a, `MANUAL_TEST_P1.md`/`MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`, `MANUAL_TEST_FX_WINDOWS.md`. **P2-2:** 2a `a666dee`, 2c `56ca1ba`, 2b `8ea56b9`, 2d `4735bd4` — доставлены; **2e docs — `584ca0c`**; **review dedup — `0c91e0c`** (follow-up: D4/D6/D10/D11/T7/T8/m10/UI-тесты — §5.4z9). **Фикс macOS-раннера** — отдельной строкой; open follow-up'ы — в `EPIC9_GAPS.md`/`HANDOFF_MIX_MASTERING.md` §7.x (P4-1: §7.25 / §5.6; dedup: §7.24 / §5.4z9; 2d: §7.24 / §5.4z8); кандидаты очистки (`concert-19-12-2026` 11G, `lissa-day-041226`, `rap-*`) — по решению владельца |
| Установленная сборка | **`f52f156` (P2 1a–1d: automation core/recipe v4/modes+write-on-move/lane UI + P3 `76cbf02` + concert-prep `4f71621` + retake/collapse `061a89e` + recorder hotfix `5bec73a`) — `installed — awaiting owner acceptance`** (devops, 2026-12-21): build `scripts/local-macos-build.sh --jobs 4` — exit 0, `build ok in 2206s` (configure 10 s; всего 36:57 на throttled Mac), ccache 527 hits / 865 misses (37.86 %, 97.96 % cacheable, 12 errors), cache 0.8/5.0 GB; **dmg** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **15 024 934 B**, mtime **2026-12-21 18:37:34 MSK**, sha256 `3335bcd6418876c426e315aa3bb492e9a072204f6ac0fd7650c8a5c8011c54f6` (`hdiutil verify` exit 0 VALID); **бинарь** 32 420 704 B, mtime Dec 21 18:34:40 2026, sha256 `51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b` (= сборка = dmg = установленный), `--version` 0.1.3, Info.plist 0.1.3/0.1.3, quarantine снят (`xattr -lr` пуст), том отмонтирован, **GUI не запускался**. **Rollback:** `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261221T151534Z/raw-radio-studio.app` — прежняя `5bec73a` (`f1a69853…`, 32 225 024 B, 0.1.3, sha подтверждён); старые 12 бэкапов не тронуты. Ранее установленная `5bec73a` (2026-12-20) — владелец 2026-12-22 **бегло проверил, всё ок**; полная приёмка по чек-листам — pending |
| Инцидент 2026-12-19 / `concert-19-12-2026` | запись 19:00:??–22:19:25 (13 каналов); 20:42–20:48 остановлены 4 канала (`04_tom2` 1:45:38 + неиспользованные `06_mic`/`07_git`/`08_bass`) → `finalize()` обрезал все по короткому (13 WAV × 1:42:15, `take.trimmed` 278 008 832 кадра = 1:36:32); **prealloc-баг** (`F_PREALLOCATE`+`F_PEOFPOSMODE` добавляет `grown` поверх ~170 GiB хвоста на macOS; диск 330–390 MiB free; temp `chmod 400`; после Stop хвост освобождён — 172 GiB free). **Rescue-клоны APFS** (9 активных 572 349 264 кадра = 3:18:43.94) → **полная сессия `~/concerts/concert-19-12-2026-full/`**: 10 каналов (`04_tom2` 304 254 800 + 268 094 464 нуля; `efir_mic` оставлен), WAV mono/48k/24-bit 572 349 264 кадра, `record.json` v3 completed, `--verify` exit 0 / ok true / tracks 10 / clips 10/10 (1 warning bare recording root); оригиналы не менялись. **Очистка 2026-12-20:** rescue/temp/`$TMPDIR` probes удалены; `~/concerts` 96G→49G, **free 172 GiB**; осталось `concert-19-12-2026-full` 16G, `concert-19-12-2026` 11G (кандидат), `concert-2026-12-12` 19G (не трогать), `lissa-day-041226` 1.8G, `rap-061226-*` ~1.2G (кандидаты) |
| Recorder hotfix (delivered) | `feat/recorder-hotfix` @ `d1a2588` + фикс `6de3bc3` (от `2fa9068`) → **merge `5bec73a` — delivered:** FR-CAP-30 prealloc delta + tail release (reclaim best-effort); FR-CAP-31 channel lock + undo/redo под lock + `clearUndoHistory()`/`beginNewTransaction()`; ключ `Concert_ChannelLockedStatus` | **дельта-ревью `approve with comments` на `6de3bc3`** (блокеров/мажоров нет; Nit/Info + follow-up `setRoutingModel`/submix под lock); гейт 2 на `6de3bc3`: Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`; локально Mac fast-set 3/3, unit prealloc/guard 5/183, channel-lock 108/108, panel 29/29; Linux Release unit 227 / 83 921, `--i18n` OK, `add_test=12`; **установлено devops 2026-12-20** (dmg `76a148de…`, бинарь `f1a69853…`, installed — awaiting owner acceptance; rollback `…20261220T185225Z/` = `061a89e`); §5.4y; чек-лист `MANUAL_TEST_CONCERT_PREP.md` §6 |
| Спека | `STUDIO_SPEC.md` **1.30.0** (P4-2 render hardening — **delivered** merge `36f2f9a` (`feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` + фиксы `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be`; ревью `approve with comments` → `changes requested` ×3 → `approve with comments`; гейт ASan на `fa5f1be` 12/12 `466.22 s`); FR-MST-3/4/5/7: CLI validation (`ExportCli.h`, exit 2), `--tracks` для `--export-session`/`--export-regions` (`ExportSelection.h`), отчёт `selection`, progress/Cancel (`WavRenderStage.h`, `RegionExportOutcomeUi.h`, ключи `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`), `UnicodeNfc.h` + ±1 мс; unit 252 / 183 573, `region export*, WavExport*` 13/13 (322)); ранее 1.29.0: P4-1 master meter LUFS-M and background render report — **delivered** merge `efd5a36` (`feat/p4-1-meter-report` от `0c91e0c`: `db548c0` + `c6f3813` + `bd0a231`; ревью `approve with comments` → дельта `approve with comments` → тест-миноры; гейт ASan на `bd0a231` 12/12 `457.68 s`); FR-MST-1/6/7: LUFS-M, `masterChain[].version`, фоновый замер/отчёт, `ok`/`measureError`, `installPairAtomically`; P2-2 dedup `0c91e0c` — без изменения спеки); ранее 1.28.0: P2-2d plugin parameter UI — **delivered** merge `4735bd4` (`feat/p2-2d-plugin-ui` от `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`; ревью `changes requested` на `a727faf` → `approve with comments` на `e9cd17a`; гейт 2 на `e9184eb` 12/12 `387.21 s`/`448.98 s`); ранее 1.27.0: P2-2b plugin parameter write-on-move — **delivered** merge `8ea56b9` (`feat/p2-2b-plugin-write` от `374a057`: `c355aee`; ревью `approve with comments`; гейт 2 на `c355aee` 12/12 `385.04 s`/`444.56 s`); ранее 1.26.0: P2-2c recipe v5 `pluginAutomation[]` — delivered `56ca1ba`; 1.25.0: P2-2a core — delivered `a666dee`; 1.24.0: P2-1d lane UI — delivered `f52f156`; 1.23.0: P2-1b — `1fdc21e`; 1.22.0: P2-1c — `08f37c4`; 1.21.0: P2-1a — `f95bbd2`; 1.20.0: FR-CAP-30/31 — `5bec73a`; 1.19.0: FR-CAP-29/FR-MX-10 — `061a89e`; 1.18.0: FR-CAP-28/FR-MX-9/FR-MET-1 — `4f71621`, P3-3/P3-4 UI — `76cbf02`) |
| Старые откатные сборки | `$TMPDIR/raw-radio-studio-rollback/`: `…20261218T194343Z/` (P1), `…20261218T182325Z/` (P0.5), `…20261218T141128Z/` (P0), `…20261218T113710Z/` (C3), `…20261216T164449Z/` (C2), `…20261216T122905Z/` (C1), `…20261216T080322Z/`, `app-installed-bd916697/` |

## 2. Что доставлено

| Пакет | Коммиты / merge | Суть | Чек-лист / статус |
|---|---|---|---|
| **P0** | `ce31589`, `2827807`, merge `c877ab9` | FX fit-or-hide, drag/resize FX+Markup, persist `ui.scenesFollowRegions` + restore | `MANUAL_TEST_FX_WINDOWS.md`, `EPIC9_GAPS.md` §5.4q |
| **P0.5** | `9a3dea4`, `5716431`, merge `c8c35b7` | локализация UI EN/RU: `TextKey`/713 ключей, `UiTranslationsRu.cpp`, `ui.language`, Settings → Язык + prompt | `MANUAL_TEST_I18N.md`, §5.4r; ошибки `src/studio` — EN до **P0.5b** |
| **P1** | `864029c`…`24e326e`, merge `e12d9f2` | MixRecipe v3 (`clipEdits`, `enabled`, `pluginsExact`), точные структурные сцены (`persist=false` без записи, rollback), bypass per-plugin + monitoring, multi-clip remap, `WavExport` temp+rename, `--verify` multi-clip/return-aware (`relativeSources` INFO), `PluginSettingsTransfer.h` + `setMixScenes`/`apply*ToScenes`/`apply*ToTrack` | `MANUAL_TEST_P1.md`, §5.4s; миноры §7.10 |
| **FX-фикс** | `0d6f930`, merge `833cf2f` | слайдеры built-in сразу показывают живые значения (`currentValue`), ключ `paramID`/`name`, poll 5 Гц, без ложных save/undo | §5.4t; миноры §7.11 |
| **P3** | `130fc1c`, `423cf1f`, `0badcc9`, `16525ab`, `793dca8`, `edfc364`, merge `4bc00dc` | P3-1 шины/посылы/return + transient bus-listen; P3-2 мастер-цепь, лимит 16, live LUFS-I/S/TP/LRA + GR (`LoudnessMeterPlugin`), источник `Master` в FX; P3-3 (часть) `mix.json` Save/Load в GUI; P3-4 pure `SceneBadgeModel` + EN/RU-ключи | `MANUAL_TEST_C4.md`, §5.4u; миноры §7.12; **P3 частично** |
| **P3-3/P3-4 UI** | `14d4f7c` + фикс `0f4b37d`, merge **`76cbf02`** (ветка `feat/p3-3-p3-4-ui`) | Copy/Paste settings/chain в FX (2-я строка, зона 124 px, кнопка `To track...` + меню), пикер `TrackPickDialog`/диалог `RegionApplyDialog` (top-level `DialogWindow`), меню региона Apply to same group/selected regions (источник — текущий микс), бейджи сцены через `SceneBadgeModel` (dirty через `hasUnsavedSceneEdits()`), предупреждения apply в статус, restored-бейдж `Marker_ScenesRestoredBadge`; +8 ключей EN/RU, −6 | **delivered** (P3 полностью закрыт; §5.4v); ревью: 1-й раунд `changes requested` (B1, M1–M8) → дельта `approve with comments` на `0f4b37d`; гейт 2 на `0f4b37d`: Release 12/12 `334.23 s` + ASan 12/12 `384.92 s`; локально fast-set 3/3, unit 216 / 82 768, targeted integration 28/28 (1053), `add_test`=12; open follow-up'ы — §7.13 (M-A и др.); UX §8 синхронизирован; приёмка — `MANUAL_TEST_C4.md` §3a; **в установленной сборке** (P3 `76cbf02` + concert-prep `4f71621`; dmg `da877660…`, бинарь `1538df7d…`, installed — awaiting owner acceptance) |
| **concert-prep** (delivered) | `d390741` + фикс `2caa5d0`, merge **`4f71621`** (ветка `feat/concert-prep` от `76cbf02`) | **Open** (FR-CAP-28: `[Open][Record][Cancel]`, подготовка без `session.record()`, статус `Main_ConcertSessionOpened`, старт транспортным Record; закрытие без записи → `status: planned`, cm DATA-04; `cm import` → `recording-planned`; тейк с 0 кадров → `failed`/`channel-error`), **фейдеры 0.1 дБ** (FR-MX-9: `FaderDragMath.h`, колесо 0.1 дБ / тачпад ×8 accumulate, тонкий drag 0.1 дБ/px, debounced save 400 мс на burst, `WheelSlider` в Inputs без jump-to-click, `makeup` не тронут), **моно-VU** (FR-MET-1: `MixerMeterModel::meterIsMono`, дефект закрыт) | **delivered** (merge `4f71621`; §5.4w); ревью `approve with comments` на `d390741` (Major deviceLost-idle + 2 minor) → **`approve` на `2caa5d0`**; гейт 2 на `2caa5d0`: Release 12/12 `341.26 s` + ASan 12/12 `390.72 s`; локально автор fast-set 3/3, unit 219 / 83 231, integration `concert Open*,concert recording*` 8/172, `add_test`=12; ревьюер `concert Open*` 4/4 (76); открытые follow-up'ы — §7.14; **в установленной сборке** (dmg `da877660…`, бинарь `1538df7d…`, installed — awaiting owner acceptance); чек-лист `MANUAL_TEST_CONCERT_PREP.md` |
| **concert-retake-collapse** | `be13c87`, merge **`061a89e`** (ветка `feat/concert-retake-collapse` от `f616862`) | Retake финализированного концертного тейка (FR-CAP-29: подтверждение `Start recording again?`/«Начать запись заново?», перезапись в той же папке, чужие файлы целы, предпроверки до удаления) + сворачивание Inputs/Tracks (FR-MX-10: шеврон, 30 px `collapsedPanelHeight`, `inputsPanelHeight()`, `ui.inputsCollapsed`, оба режима) | **delivered** (merge `061a89e`; §5.4x); ревью `approve with comments` на `be13c87` (блокеров нет); гейт 2 на `be13c87`: Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`; локально fast-set 3/3, `--i18n` OK, `add_test=12`, integration на 105: `concert retake*` 2/89 + `Inputs/Tracks panel: manual collapse*` 1/13; **установлено devops 2026-12-19** — dmg `134cceae…`, бинарь `4ce12769…`, installed — awaiting owner acceptance; open follow-up'ы — §7.15 / §5.4x |
| **recorder-hotfix** (delivered) | `d1a2588` + фикс `6de3bc3`, **merge `5bec73a`** (ветка `feat/recorder-hotfix` от `2fa9068`) | FR-CAP-30 prealloc delta + tail release (reclaim best-effort); FR-CAP-31 channel lock + undo/redo под lock + `clearUndoHistory()`/`beginNewTransaction()`; ключ `Concert_ChannelLockedStatus` | **delivered** (merge `5bec73a`; §5.4y); дельта-ревью `approve with comments` на `6de3bc3` (блокеров/мажоров нет); гейт 2 на `6de3bc3`: Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`; Mac fast-set 3/3, unit prealloc/guard 5/183, channel-lock 108/108, panel 29/29; Linux Release unit 227 / 83 921, `--i18n` OK, `add_test=12`; **установлено devops 2026-12-20** (dmg `76a148de…`, бинарь `f1a69853…`, installed — awaiting owner acceptance); open follow-up'ы — §7.16 / §5.4y |

| **P2-1a automation core** (delivered) | `feat/p2-1a-automation-core`: `8e5cad0` + фикс `b8fd611` (от `main` `2c21da3`) → **merge `f95bbd2`** — **delivered** (ревью `approve with comments` на `b8fd611`; гейт 2 на `b8fd611` 12/12 `361.49 s`/`413.34 s`) | Track pan, master volume/pan, linked-pair одна кривая; `AutomationMap.h`; master mute wins + FR-LIM-5 note; orphan curve warning; static setter guards; undo/redo fix; legacy track-volume wrappers; FR-AUT-2 correction (`getCurve()`), FR-AUT-3 per-track | §5.4z; `MANUAL_TEST_P2.md` (1a — delivered; 1b–1e pending); `UX_AUTOMATION.md` (статус 1a — delivered; UI/modes/recipe pending); install новой сборки — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance; unit 230 / 84 016, integration `automation:*` 10/10 (422) |
| **P2-1c recipe v4** (delivered) | `feat/p2-1c-recipe-v4`: `85f0e63` (от `main` `f7e73a7`) → **merge `08f37c4`** — **delivered** (ревью `approve with comments`; гейт 2 на `85f0e63` 12/12 `363.30 s`/`415.24 s`) | `MixRecipe` v4 (`panAutomation[]`, `masterAutomation`, `pairAutomation[]` по `pairId`); дубли запрещены (включая `automation[]` в v1–v3); capture пары — один раз; конфликты пары в apply; cheap P2-1a fixes | §5.4z2; `MANUAL_TEST_P2.md` §4a — delivered; unit 231 / 84 201, `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472); install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance |
| **P2-1b modes/write-on-move** (delivered) | `feat/p2-1b-modes-write`: `110f773` + фикс `5e77759` (от `main` `03f9712`) → **merge `1fdc21e`** — **delivered** (дельта-ревью `approve with comments` на `5e77759`; гейт 2 на `5e77759` 12/12 `371.60 s`/`421.95 s`) | Режимы per-track (`AutomationModes.h`, persist в Edit), write-on-move (пасс = одна undo `Automation pass`), offset-жесты pan/мастера, mixer write/trim/offset + WR-бейдж, 4 ключа `Auto_*`; pair write/offset — отказ (FR-MX-4) | §5.4z3; `MANUAL_TEST_P2.md` §3b — delivered; unit 233 / 84 450, `automation:*` 20/20 (737), регресс 47/47 (2454)/13/13 (553); install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance |
| **P2-1d lane UI** (delivered) | `feat/p2-1d-lane-ui`: `ef80e71` + фикс `553e40c` (от `main` `689e42c`) → **merge `f52f156`** — **delivered** (дельта-ревью `approve with comments` на `553e40c`; гейт 2 на `553e40c` 12/12 `370.91 s`/`427.92 s`) | Лейн 64 px + master-лейн, snap, точки/Bézier, point API, live-пасс `WR`, orphan hint, `AUTO`/`WR`-бейджи, 39 ключей `Auto_*`, `EditActionLock` `"automation"`, pair-лейн без режима/live (FR-MX-4); fix `553e40c` M1/M2 | §5.4z4; `MANUAL_TEST_P2.md` §3c (приёмка — на установленной сборке `f52f156`); unit 241 / 183 835, `automation:*` 24/24 (1006), регресс 75/75 (2702); dmg/install DONE (devops 2026-12-21: dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance) |
| **P2-2 review dedup** (delivered) | **`refactor/p2-2-dedup` от `main` `584ca0c`: `26c772c` + фикс `330ea2e` → merge `0c91e0c`** (`merge: P2-2 dedup — shared curve match/identity/readout helpers, dead code and test fixtures`; `--no-ff --signoff`; 14 файлов, новый `src/studio/AutomationCurveMatch.h`): ревью `approve with comments` (блокеров/мажоров нет), миноры m1–m5 закрыты `330ea2e` (точечный `removeType`, возврат двух `addType`, негативные persist-проверки, удаление stub-теста P2-1b, `INFO` до `REQUIRE`); ASan на `330ea2e` **12/12 `449.78 s`** (105); unit **244 / 183 172**; `automation:*` 37/2 012, `fx panel*` 2/174, `automation fx picker:*` 1/39, `mix recipe v5:*` 5/368, `plugin transfer*` 13/462; Mac fast-set 3/3, `--i18n` OK, `add_test=12` | D1 `AutomationCurveMatch.h` (`curvesMatch`, `CurveTolerance::apiNoOp {1e-9,1e-6,1e-6}` / `recipeNoOp {1e-9,1e-4,1e-4}`, 5 мест), D2 `readPluginCurve`/`writePluginCurve`, D3 `pluginparam::sameIdentity`/`sameBuiltinIdentity`/`sameExternalIdentity` + объединённые ветки `resolvePluginForAutomation`, D5 `pluginHasActiveAutomationCurve`/`listHasActiveAutomationCurve`/`getPluginAutomatableParameters`, D7 `MainComponent::showAutomationLane`/`laneRecordingNow`, D8 `pluginRefName` → `fxwin::externalLabel`, D9 `readoutQuantum=1e-4`/`quantiseNormalised`, мёртвый код (`paramSettingName`/`paramFromSetting`, `selectedParamIsMasterPlugin`, `endRowGestureFor`, `rowGestureStart`, `hasRows`; `persistedTargetFor`/`fillTargetFromPersisted` подключены), тест-фикстуры T1–T5; **поведение не менялось** | §5.4z9; follow-up'ы: D4, D6, D10/D11, T7, T8, m10/paint-кэш, UI-тесты из 2d |
| **P4-1 master meter LUFS-M and background render report** (delivered) | **`feat/p4-1-meter-report` от `main` `0c91e0c`: `db548c0` + `c6f3813` + `bd0a231` → merge `efd5a36`** (`merge: P4-1 master meter LUFS-M and background render report`; 13 файлов; новые `src/studio/RenderReport.{h,cpp}`): ревью 1-й раунд `approve with comments` на `db548c0` → фикс `c6f3813` → дельта-ревью `approve with comments` → тест-миноры `bd0a231`; гейт ASan на `c6f3813` **12/12 `454.67 s`**, на финальном `bd0a231` **12/12 `457.68 s`** (105; инкрементальная сборка); unit **246 / 183 268**; Release targeted **103/103 (5 043)**, вкл. `mastering render*` **7/7 (168)**; Mac fast-set 3/3, `--i18n` OK, `add_test=12` | **LUFS-M** — 5-я строка master-метра (I/S/M/TP/LRA), блок 45 px (5×9) в `MixerLayout`, `formatMomentaryLufs` (`--.-` при невалидном), ключ `Master_MeterMomentary` (EN/RU `LUFS-M`); **`masterChain[].version`** — external `te::ExternalPlugin::desc.version`, builtin `RAW_RADIO_STUDIO_VERSION`, fallback `"unknown"`, системные плагины по-прежнему исключены; **фоновый замер/отчёт** — temp WAV → worker-thread (не detached, join в `~Handle`/`cancelAndWait`) `te::LoudnessMeter` → temp JSON + атомарный rename; `Handle::getStage()` (`rendering/measuring/done/cancelled/failed`), `getReportProgress()`, `cancelAndWait()`; ошибка замера → WAV валиден, отчёт `ok:false`/`measured:null`/`measureError`, callback `success=false`; успех `ok:true`; транзакционная пара WAV+report `render_report::installPairAtomically` (preflight, backup `*.bak-<uuid>`, rollback); тест-хуки только под `RRS_STUDIO_TEST_HOOKS` | §5.6 (R6-1/5/6/7, R6-9 open); `HANDOFF_MIX_MASTERING.md` §7.25; `MANUAL_TEST_P4.md` `[4-1]` (на сборке из `efd5a36`+ / новой dmg); `STUDIO_SPEC.md` 1.29.0; **P4-1 delivered, next P4-2** |
| **P4-2 render hardening** (delivered) | **`feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` + фиксы ревью `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be` → merge `36f2f9a`** (`merge: P4-2 render hardening — CLI validation, selected tracks, progress/Cancel, NFC and ±1 ms (FR-MST-3/4/5)`; `--no-ff --signoff`; 22 файла; новые `src/studio/ExportCli.h`, `src/studio/UnicodeNfc.h`, `src/studio/WavRenderStage.h`, `src/ui/RegionExportOutcomeUi.h`; `ExportSelection.h` изменён, не новый) | ревью `code-reviewer`: 1-й раунд `approve with comments` → `changes requested` ×3 (NFC CCC не по `UnicodeData`; post-join `failed` race в `MainComponent`; классификация отмены региона по флагу) → финал `approve with comments` на `fa5f1be`; гейт ASan на `fa5f1be`: 12/12 `466.22 s` (105; build `569 s`); unit Mac 252 / 183 560, 105 Release 252 / 183 573; `region export*, WavExport*` 13/13 (322); регресс 95/95 (4 843); Mac fast-set 3/3, `--i18n` OK, `add_test=12` | CLI validation (`ExportCli.h`), selected tracks (`--tracks` для session/regions, отчёт `selection`, stale → ошибка до `createDirectory()`), progress/Cancel (модальный `AlertWindow`, `WavRenderStage.h`, `RegionExport::ExportControl`, `RegionExportOutcomeUi.h`, ключи `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`), NFC (`UnicodeNfc.h`, CCC по `unicodedata` 13.0) + тест ±1 мс, P4-1 follow-up'ы m2/m4/m6 | §5.6 (R6-3/4/5/7/8); `HANDOFF_MIX_MASTERING.md` §7.26; `MANUAL_TEST_P4.md` `[4-2]` (на сборке из `36f2f9a`+ / новой dmg); `STUDIO_SPEC.md` 1.30.0; **P4-2 delivered, next P4-3**; в установленную `f52f156` не входит |
| **P4-3a/3b reference A/B model + core** (delivered) | **P4-3a:** `feat/p4-3a-ab-model` от `main` `71bbe68`: `4af07a3` + `8888fd8` → merge `d94d6c8` (модель: discovery/metadata/attenuation-only match/JSON snapshot). **P4-3b:** `feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5` + фиксы ревью `a755850`, `858b600`, `b3642ec` → merge `bf40b03` (`merge: P4-3b reference A/B plugin, streaming sync, session API and report (FR-AB-1…5)`; `--no-ff --signoff`; 17 файлов, +5 173/−34; новые `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`) | ревью `code-reviewer`: 1-й раунд `changes requested` (M1 offline isolation/restore; M2 master gain/pan; M3 sample-rate race; M4 Edit not guarded; миноры) → `a755850` → дельта `changes requested` (M2 блокер: master automation/побочные эффекты `setParameter`; M4 неполный; `error` out-параметр; ложноположительный `mutError`; тесты) → `858b600` → дельта `changes requested` (M4: остались `setMonitoringBypass`/`removeInstrument`/`convertTrackToMidi`/cue/submix/send/`setTrackMakeupDb`/метроном/presets/routing persist; `&error`; тесты) → `b3642ec` → дельта `approve with comments` (блокеров/мажоров нет); гейт ASan на `b3642ec`: 12/12 `492.68 s` (105; сборка 1140 s; integration 442.46 s, unit 3.45 s); unit 258 / 185 834; `A/B reference:*` 16/4 753; регресс зелёный (`master loudness*` 1/549, `master chain*` 3/111, `bypass: monitoring bypass*` 2/58, `automation:*` 37/2 011); Mac fast-set 3/3, `--i18n` OK, `add_test=12` | `AbReferencePlugin`/`AbCrossfade.h`/`AudioEngine.cpp`; `Session` API/`ensureMasterAbPlugin()`/transient A/B/исключения; фоновый замер с offline isolation/restore, post-master transform, отказами на master vol/pan automation/mute; Edit lock `rejectAbMeasurementMutation` (207 мест); `WavExportRange::abReport` → `"ab"` в отчёте только по явному snapshot; тесты +1 unit и +8+8 integration | §5.6 (R6-6/8); `HANDOFF_MIX_MASTERING.md` §7.27; `MANUAL_TEST_P4.md` `[4-3b]`; `STUDIO_SPEC.md` 1.31.0; **P4-3a/3b delivered core, next P4-3c UI**; в установленную `f52f156` не входит |
| **Установка `f52f156`** (devops, 2026-12-21) | main `f52f156` (P2 1a–1d + P3 `76cbf02` + concert-prep `4f71621` + retake/collapse `061a89e` + recorder hotfix `5bec73a`; docs-HEAD `a837905`) | dmg `3335bcd6…` (15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID), бинарь `51fd6e04…` (32 420 704 B, `--version` 0.1.3, quarantine снят), GUI не запускался | **installed — awaiting owner acceptance**; rollback `…20261221T151534Z/` (прежняя `5bec73a`, `f1a69853…`); P2 dmg/install — DONE; детали — `HANDOFF_MIX_MASTERING.md` §1; владелец 2026-12-22 бегло проверил, всё ок (полная приёмка pending); P2-2 2a–2d и P4-1 в неё не входят |
| **Установка `5bec73a`** (devops, 2026-12-20) | main `5bec73a` (P3 `76cbf02` + concert-prep `4f71621` + retake/collapse `061a89e` + recorder hotfix `5bec73a`) | dmg `76a148de…` (14 936 030 B, mtime 2026-12-20 21:52:15 MSK, verify VALID), бинарь `f1a69853…` (32 225 024 B, `--version` 0.1.3, quarantine снят), GUI не запускался | **installed — awaiting owner acceptance**; rollback `…20261220T185225Z/` (прежняя `061a89e`, `4ce12769…`); P3, concert-prep, retake/collapse и recorder hotfix dmg/install — DONE; детали — `HANDOFF_MIX_MASTERING.md` §1 |

## 3. Концерт-итог и очистка (2026-12-19)

- **Релиз откопирован владельцем и удалён** из `~/concerts/concert-2026-12-12/studio/Renders/`;
  старые `studio.bak-*` и temp-артефакты удалены; освобождено ~**65.5 GiB** → **164 GiB free**.
- **Оставлено:** `studio/` **215M** — `notes.json` (38 маркеров), `session.tracktionedit`
  (объединённый Edit, **30 сцен v3 exact** merged Doob+ВОЛЕРУМ/BLOOD, NB sends disabled,
  `--verify ok`), `mix/` (30 audit JSON v3), `mix-work/` (рецепты/знания/логи, `reclaim/REPORT.md`),
  `audiofiles/` **19G**, `record.json`, `journal.jsonl` (17M), `report/`.
- **Live merged sha (на диске 2026-12-19):** `session.tracktionedit` **`4773caac…`**,
  `notes.json` **`82246dc4…`** (ранее `6a024dc9…`/`0e11f6a1…`).
- **Reclaim prealloc-хвоста:** хвоста нет (`st_blocks = 1.82G/файл`; over-allocation 2 816 B/файл =
  округление APFS; sha 11/11 after=before; `cm record verify` exit 0; `mix-work/reclaim/REPORT.md`,
  `SHA256SUMS` 15 строк).
- **`~/concerts/_acceptance`** почищен **687M → 80K** — оставлены `BASELINE_XR18.md`,
  `baseline-xr18-2026-12-06/`, `ROUTING_XR18.md`.
- **Aftershock 04–08 итог:** round dynamics + owner balance — comp outputs owner: mic +1.5…+2.07,
  git +2.2…+3.22, bass +2.44/+2.14/0/0; looser thr/ratio/attack; master comp thr .38 ratio .60
  out 0; **LRA 2.9 / 2.2 / 2.7 / 7.2 / 3.6**, LUFS **−13.5**, TP **−2.1…−4.1**; остальные песни
  не трогались; релиз у владельца (`Renders/` в студии удалён).
- **Не трогать** концерт/сессию/`studio/` без явной просьбы владельца.
- **Концерт 2026-12-19 (`concert-19-12-2026`, запись 19–22.12.2026):** официальная сессия
  `~/concerts/concert-19-12-2026/` — `status: completed`, 13 WAV × **1:42:15** (обрезана по
  остановленным каналам, риск для данных — см. §1 «Инцидент»); **полная сессия** —
  `~/concerts/concert-19-12-2026-full/` (**10 каналов, 3:18:43.94**, `verify ok true`), собрана из
  rescue-клонов; rescue-директории удалены после сборки (2026-12-20). `concert-2026-12-12` (19G)
  **не трогать**. Кандидаты на доп. очистку (по решению владельца): `concert-19-12-2026` (11G,
  обрезанная), `lissa-day-041226` (1.8G), `rap-061226-*` (~1.2G). Диск: `~/concerts` 49G, free
  **172 GiB**. `efir_mic` в полной сессии оставлен каналом (почти тишина — решение владельца).

## 4. Что осталось (очередь)

0. **P5 (актуальная очередь, 2026-12-24):** **P5-3.1 mono-check measurement — доставлено
   `3f0acce`** (FR-MM-17 partial: `monoSumIntegratedLufs`/`monoSumTruePeakDb`/`deltaStereoMonoLu`
   в `Measurements`/`--measure`/`measured`, движковый 2-канальный метр на свёрнутом моно
   dual-mono; UI-контрола нет; `MONO_CHECK.md` синхронизирован; спека 1.36.0). Далее: **P5-1**
   on-site проверка кандидатов `PLUGIN_SET.md` §4 (state ≤ 2 MiB, скан/загрузка, рендер
   −13.5/TP, mono; имена не утверждать без проверки) **+ P5-3.4** гайд/примеры
   (`MIXING_GUIDE` §6.1) → **P5-2** свой плагин (отдельный репозиторий; remote создаёт
   владелец) → P0.5b → пакет R → агент. P5-1/P5-2/P5-3.4/P5-4 — **pending**; ручная приёмка
   `[5-3]` (`MANUAL_TEST_P5.md` — раздел 4 заполнен) — на новой сборке с `3f0acce`, pending у
   владельца; follow-up'ы m1/m2 — не блокеры.
1. **Полная приёмка владельцем установленной сборки `f52f156`** (владелец 2026-12-22 **бегло
   проверил, всё ок**; полная приёмка по чек-листам — pending; dmg `3335bcd6…`, 15 024 934 B,
   mtime 2026-12-21 18:37:34 MSK, verify VALID; бинарь `51fd6e04…`, 32 420 704 B, `--version`
   0.1.3; rollback `…20261221T151534Z/` = прежняя `5bec73a` `f1a69853…`): `MANUAL_TEST_P2.md`
   (`[1a]`–`[1d]`, §3b/§3c/§4a + `[2-2a]` API/тесты + `[2-2c]` API/тесты + `[2-2b]` API/тесты;
   `[2-2d]` — §4e, на сборке из `main` `4735bd4`+ или новой dmg) +
   `MANUAL_TEST_CONCERT_PREP.md` (base + §3a + §6 hotfix), `MANUAL_TEST_C4.md` §3a,
   `MANUAL_TEST_P1.md`/`MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`, `MANUAL_TEST_FX_WINDOWS.md` —
   не выдавать за принятое. Open follow-up'ы P2-1d — `EPIC9_GAPS.md` §5.4z4 /
   `HANDOFF_MIX_MASTERING.md` §7.20; P2-1b — §5.4z3; P2-1c — §5.4z2; P2-1a — §5.4z.
2. **P2-2 (фаза 2, plugin-параметры)** (`EPIC9_GAPS.md` §5.4z5/§5.4z6/§5.4z7): 2a core доставлено `a666dee`
   (ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` Release 12/12 `375.97 s` +
   ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846));
   **2c рецепт v5 (`pluginAutomation[]`) доставлено `56ca1ba`** (ветка `feat/p2-2c-recipe-v5` от
   `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс `1fdba0d`; ревью `approve with comments`
   на `985aac9` → дельта `approve with comments` на `1fdba0d`; гейт 2 на `1fdba0d` Release 12/12
   `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe
   v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `automation:*` 29/29
   (1451), `plugin transfer*` 13/13 (462); `MixRecipe` v5 поле `pluginAutomation[]` — scope
   track/bus/master, builtin/external identity, 10 000 точек/1000 entries; minimal writer; capture;
   apply phase 1 + отложенная проверка планового external `paramId` + keep-set; сцены v5;
   `--apply-mix`/`MixFileModel` v1..v5); **2b write-on-move plugin-параметров доставлено `8ea56b9`**
   (ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee`; ревью `approve with comments`
   на `c355aee`; гейт 2 на `c355aee` Release 12/12 `385.04 s` (build 132 s) + ASan 12/12
   `444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5 (368),
   `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin
   transfer*` 13/13 (462); Session API `begin/update/endPluginAutomationWrite`,
   `isPluginParameterAutomationRecording`, `getPluginParameterAutomationValue`; пасс = одна undo
   `Automation pass`, один save; трек-плагин делит `Track::automationMode`; master write
   запрещён; touch/write punch-out, latch до stop, play-start punch-in; refusals master/clip/
   instrument/protected/inactive/missing/no param, второй target, volume/pan↔plugin, mutation API
   при пассе; linked-pair member plugin write разрешён). **2d plugin parameter UI доставлено `4735bd4`** (ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`; ревью 1-й раунд `changes requested` на `a727faf` (B1, M1 54 px, миноры) → фикс `e9cd17a` → дельта `approve with comments` → фикс теста `e9184eb`; гейт 2 на `e9184eb` Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`; unit 245 / 185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41), `mix recipe v5:*` 5/5 (368), `plugin transfer*` 13/13 (462); FX-чип `FX ▾` + поповер, plugin-лейн normalized 0..1 + 2-строк. gutter + readout, master-plugin без write/`WR` (`Auto_MasterPluginNoWrite`), builtin `ParamRow` 54 px + `AUTO`/`WR` + write-on-move drag (B1 — отказ не проваливается в static), external `[Editor][Automation]` (редактор hide, не destroy) + строки 28 px, микшер `AUTO` min 24 px / скрыт < 54 px, 10 новых ключей #40–#49 (всего 49 `Auto_*`)); **P2-2a–2d доставлены, 2e — docs-пакет** (этот пакет); затем P2-1e (добор тестов/приёмка P2).
   Open follow-up'ы P2-2b — `EPIC9_GAPS.md` §5.4z7 / `HANDOFF_MIX_MASTERING.md` §7.23 (m1
   зеркалировать детект play-start punch-in с движком; m2 `samePluginWriteTarget` не учитывает
   `typeId`/`vendor`/`name`; m3 тест «protected» — осмысленная проверка; m4 формулировка «пустой
   пасс»; m5 тест-гэпы latch re-arm/adoption auto-punch; m6 nit `isRendering()` guard для прямых
   stop/pause/suspend; m7 хрупкость тестов на подстроки ошибок). Open follow-up'ы P2-2c — `EPIC9_GAPS.md` §5.4z6 / `HANDOFF_MIX_MASTERING.md` §7.22 (m2 кэш
   listing builtin в phase 1; external undo/redo `state`-чанк/пустые undo-действия —
   предсуществующее; миноры дельта-ревью `MixRecipeApply.h:64-77`/`deferredPluginAutomationFailed`/
   тест external keep-set/дубль warning; CLI/GUI счётчик не добавлялся). Open follow-up'ы P2-2a —
   `EPIC9_GAPS.md` §5.4z5 / `HANDOFF_MIX_MASTERING.md` §7.21 (no-op set/clear пустой кривой →
   undo/save, ε-сравнение static setter, case/trim identity external, проверка результата
   `ExternalPluginParameterUndoAction::perform`, nit active/конвертер лейна для 2b).
3. **P4 — R6/A-B/живые метры + VST-набор** (`PLAN_STUDIO_LEVEL.md` §5): **P4-1 доставлено
   (`efd5a36`)** — LUFS-M (5-я строка master-метра), `masterChain[].version`, фоновый замер/отчёт
   с `ok`/`measureError`/`installPairAtomically` (`EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md`
   §7.25); **P4-2 доставлено (`36f2f9a`)** — CLI validation (`ExportCli.h`), `--tracks` для
   `--export-session`/`--export-regions`, отчёт `selection`, progress/Cancel (session + region +
   батч, `WavRenderStage.h`, `RegionExportOutcomeUi.h`), `UnicodeNfc.h` + ±1 мс, P4-1 m2/m4/m6;
   **P4-3a модель доставлено (`d94d6c8`)**, **P4-3b reference A/B core доставлено (`bf40b03`)** —
   `AbReferencePlugin` (`rrsAbReference`, read-only стриминг/sync/equal-gain crossfade,
   attenuation-only match, sample-rate epoch, loader failure state), `AbCrossfade.h`, `Session`
   API/`ensureMasterAbPlugin` fail-closed/transient A/B, фоновый замер с offline isolation/
   restore и post-master transform, Edit lock `rejectAbMeasurementMutation` (207), отчёт `"ab"`
   только по явному snapshot, исключение эталона из рендера/стемов/рецепта/сцены/`masterChain`
   (`EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §7.27; unit 258 / 185 834, `A/B reference:*`
   16/4 753, ASan `b3642ec` 12/12 `492.68 s`, ревью ×3 → `approve with comments`); **next P4-3c**
   UI A/B (панель/переключатель/provenance/дельта/measuring-состояния, i18n, manual checklist) →
   **P4-4** (−13.5 LUFS/brickwall-лимитер, mastering UI, VST-набор, docs); R6-9 dither — решение
   владельца (открыт).
4. **P5 — backlog (решение владельца 2026-12-19): стерео-спред/ширина (Haas / doubler / widener)
   + внешние/свои плагины** (`PLAN_STUDIO_LEVEL.md` §5.5; FR-MM-17, D34, NG9/FR-MM-2 уточнены,
   FR-MM-15 расширена, ADR 0006 planned): универсально для любого источника — трек/инструмент,
   группа/шина, return, мастер; параметры amount/delay/decay/mono compatibility + моно-проверка;
   пер-секционно — производная от P2-2 автоматизации/редактирования; **внешний** плагин из
   курируемого набора (кандидаты не утверждены без проверки лицензии/arm64/формата/state ≤ 2 MiB/
   моно-совместимости) + **свой** плагин отдельным плагин-проектом (свой репозиторий/лицензия),
   хостится как сторонний, **не бандлится** (NFR-L-5).
5. **P0.5b** — перевод ошибок/сообщений движка `src/studio` (разблокирован после P1-2; в v1 EN).
6. **Пакет R** — recorder prealloc-tail (`PLAN_STUDIO_LEVEL.md` §2a / `EPIC9_GAPS.md` §4.2 п. 20) —
   перекрыт hotfix-пакетом (`5bec73a`); остаток — только ручной reclaim существующих сессий по
   решению владельца.
7. **Агент** — Ollama/105, tool-calling модель (`MIXING_GUIDE.md` §4; очередь (g) в
   `PLAN_MIX_GUI_AGENT.md` §5b).
8. **Фикс macOS-раннера — после концерта отдельной строкой** (KeepAlive + перерегистрация;
   CI `disabled_manually`; детали у оркестратора, не выдумывать).
9. **Open follow-up'ы — отдельной строкой (не блокеры):**
    - **P4-1** (`EPIC9_GAPS.md` §5.6 / `HANDOFF_MIX_MASTERING.md` §7.25): m2, m4, m6 закрыты в P4-2 (`36f2f9a`); Windows-ветка не собиралась/не тестировалась (только POSIX); R6-9 dither — решение владельца; R6-6 A/B — core delivered (P4-3a/3b), UI P4-3c pending.
    - **P4-3b** (`EPIC9_GAPS.md` §5.6 / `HANDOFF_MIX_MASTERING.md` §7.27): `storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen` (+ editor-хелперы `showPluginEditor`/`acquire*PluginEditor`) ещё без guard или private; часть cue/convert guard-тестов слабая (создавать cue/input до lock + проверять `lastError`); `close()` во время активного замера при `routingSavePending` может потерять отложенный routing; опц. M2-кейс с разными mix/ref уровнями; guard на transport-мутаторах (play/pause/stop/…) fail-closed — UI P4-3c учитывать; manual audio/click-free проверка на реальном устройстве — P4-3c; Windows-ветка не собиралась (POSIX); `stopAbForRender()`→Mix (Reference после экспорта не восстанавливается).
    - **P4-2** (`EPIC9_GAPS.md` §5.6 / `HANDOFF_MIX_MASTERING.md` §7.26): `isRegionExportCancelledError` суффикс `endsWith("Cancelled")` может ловить `NotCancelled`/`OperationCancelled` (сузить до `== "Cancelled"`/`endsWith(" Cancelled")` или задокументировать; закрепить формы `"Export Cancelled"`/`"Cancelled: ..."` тестами); UI-wiring тест `MarkerListPanel::exportRegion` (success/cancelled/error) — сейчас только pure-классификатор; fallback `Main_ExportFailed` с пустым `{error}` (осмысленный текст `"unknown error"`/`"no output produced"`); Windows-ветка `installAtomically` не собиралась/не тестировалась (POSIX only); ручная GUI-проверка диалогов прогресса/Cancel (headless их не создаёт).
    - **P2-2 review dedup** (`EPIC9_GAPS.md` §5.4z9 / `HANDOFF_MIX_MASTERING.md` §7.24): D4 (единая валидация v5), D6 (`collectAutomatablePluginTargets`), D10/D11, T7 (target-билдеры), T8 (rig), m10/paint-кэш, UI-тесты из 2d.
    - **P2-2d** (`EPIC9_GAPS.md` §5.4z8 / `HANDOFF_MIX_MASTERING.md` §7.24): n1 статус-ошибка для `locked`-отказа; n3 мёртвая декларация `endRowGestureFor`; n4 ужесточить static-ветку `applyParameterLive`; n5 nit `fxPluginParamLabel`; m10 кэш обходов в `MixerPanel::paint`/`FxPanel` 5 Гц; тесты — сохранение `embeddedEditor` при Editor↔Automation (нет external с редактором), `WR` микшера через панель, end-to-end double-toast, UI-тест тика m1; наблюдение: `ExternalPlugin::flushPluginStateToValueTree` добавляет пустые undo-действия (pre-existing, учтено в `e9184eb`);
    - **P2-2b** (`EPIC9_GAPS.md` §5.4z7 / `HANDOFF_MIX_MASTERING.md` §7.23): m1 зеркалировать
      детект play-start punch-in с движком (движок `punchInWriteParams` может писать любые
      `hasAutomationPoints()` на Write-треке, вкл. инструмент/clip/protected-кривые в чужом Edit;
      Session-детект их не видит — документировать/зеркалировать, обсудить запрет структурных
      plugin-операций во время открытого пасса); m2 `samePluginWriteTarget` не учитывает
      `typeId`/`vendor`/`name` (включить и/или резолвить update/end по сохранённому
      `pluginTarget`); m3 тест «protected» проверяет отсутствие параметра — сделать осмысленную
      проверку; m4 уточнить формулировку «пустой пасс» (движок постит первую точку на gesture
      begin); m5 тест-гэпы: latch re-arm (`end → begin → update → end`), adoption auto-punch пасса
      плагин-жестом; m6 nit `isRendering()` guard для прямых stop/pause/suspend; m7 хрупкость
      тестов на подстроки ошибок;
    - **P2-2c** (`EPIC9_GAPS.md` §5.4z6 / `HANDOFF_MIX_MASTERING.md` §7.22): m2 кэширование
      listing/scratch builtin в phase 1; наблюдение по external undo/redo
      (`ExternalPlugin::flushPluginStateToValueTree()` пишет `state`-чанк через `UndoManager` и
      добавляет пустые undo-действия — предсуществующее, не P2-2c); миноры дельта-ревью (сузить
      формулировку контракта `MixRecipeApply.h:64-77` про границы no-save + ранняя очистка
      `automation[]` в перечне мутаций; при required failed-resolve на deferred-шаге выставлять
      `deferredPluginAutomationFailed`; интеграционный тест external keep-set с отсутствующим
      параметром; возможный дубль warning); CLI/GUI счётчик `pluginAutomation` не добавлялся;
    - **P2-2a** (`EPIC9_GAPS.md` §5.4z5 / `HANDOFF_MIX_MASTERING.md` §7.21): no-op set/clear пустой
      кривой даёт undo/save; ε-сравнение static setter; case/trim identity для external-плагинов;
      проверка результата `ExternalPluginParameterUndoAction::perform`; nit active/конвертер лейна
      для 2b;
    - **P2-1a** (`EPIC9_GAPS.md` §5.4z / `HANDOFF_MIX_MASTERING.md` §7.17): `offsetPairAutomation`
      no-op пишет undo/save; дубли `automation[]` на трек (late empty pre-pass); static gain под
      кривой не хранится (capture/exactFormChanged по curve-driven `getTrackGainDb` — решить в
      v4/1c); legacy volume пары (канон с lead; offset по не-lead — ошибка, 1c); reopen
      `idMasterMuted=true` без limiter — fail-open; `Session.h:3024`; pan-collapse по индексу без
      сверки времён; orphan-агрегат/`Auto_OrphanIgnored` (1b/1d); `MixRecipeApply` pre-pass дубли;
    - **recorder hotfix** (`EPIC9_GAPS.md` §5.4y / `HANDOFF_MIX_MASTERING.md` §7.16):
      `setRoutingModel`/`RoutingPanel` submix под lock (REC-ячейки — аудит; diff-guard при
      функциональном REC); `reclaim` `size→size+1→size` (APFS/Linux ок, Windows no-op); полный
      integration на Mac невозможен (CoreAudio headless) — новые тесты прошли на Linux 105;
    - **retake/collapse** (`EPIC9_GAPS.md` §5.4x / §7.15): `startConcertTakeWhenReady` без guard
      `session.isRecording()`, hash-pass `sessionId` TOCTOU, формулировка комментария
      `Session.h`, `addInputButton`/`addTrackButton` в `applyCollapsedVisibility`, тест-гэпы,
      nit `Concert_RetakeBody`, маркеры старого тейка в `notes.json`;
    - **concert-prep** (§5.4w / §7.14): `Enter`/`Esc` в TextEditor, ранний транспортный Record до
      ready, `makeup` без wheel, `concertTakeStartedMs`/`concertLimitMinutes` nit,
      `InputsTracksPanel` destructor flush `save()`;
    - **P3-3/P3-4 UI** (§5.4v / §7.13): **M-A** пустая цепь-очистка (Major), poll
      `sceneDirtyProvider`, instrument-фильтр, copy-warnings, дубли capture-warnings, clipboard-clear
      тест, mid-step rollback clip/master, external на bus/clip, `hasUnsavedSceneEdits` e2e, дубли
      settings-core/chain-planner, nit'ы; reorder треков / clip drag;
    - follow-up-миноры прошлых ревью: P1 — §7.10; FX-фикс — §7.11; P3 база — §7.12; P0/P0.5 —
      §7.8/§7.9; C1–C3 — `EPIC9_GAPS.md` §5.4m–§5.4o.
10. **Зафиксировать расхождение rollback-бинаря:** прежняя установленная сборка (перед постановкой
    P3+concert-prep) фактически имела бинарь `6d22210f…`, а не задокументированный `9ba8bdde…`
    (P1+FX-фикс, 2026-12-18); причина не разбиралась (не блокер).
11. **Концерт `concert-2026-12-12`** (19G) и **`concert-19-12-2026-full`** — не трогать без
    просьбы; `concert-19-12-2026` (11G), `lissa-day-041226` (1.8G), `rap-061226-*` (~1.2G) —
    кандидаты на доп. очистку только по решению владельца.

## 5. Где лежат доки, артефакты и бэкапы

- **Доки:** `docs/HANDOFF_MIX_MASTERING.md` (оперативный снимок + §11 стартовый промпт),
  `docs/EPIC9_GAPS.md` (статусы §5.4q–§5.4z9 + §5.6 R6), `docs/PLAN_STUDIO_LEVEL.md` (план
  P0/P0.5/P1/P3/P2/P4/P5 + concert-prep §4.5), `docs/PLAN_MIX_GUI_AGENT.md` (§5a/§5b очередь),
  `docs/STUDIO_SPEC.md` (1.31.0), `docs/USAGE_RU.md`/`USAGE.md` (§10/§12/§13/§17),
  `docs/UX_FX_WINDOW.md` (§8 синхронизирован с кодом `0f4b37d`), `docs/MIXING_GUIDE.md` §11.1 (и §6.1 — стерео-ширина,
  planned), чек-листы `MANUAL_TEST_{C1_C2,C3,C4,FX_WINDOWS,I18N,P1,P2,P4,CONCERT_PREP}.md`,
  `docs/README.md`, этот файл.
- **Артефакт:** установлена сборка **`f52f156`** (devops, 2026-12-21) — dmg `3335bcd6…`
  (`dist/raw-radio-studio-0.1.3-macos-arm64.dmg`, 15 024 934 B, mtime 2026-12-21 18:37:34 MSK,
  verify VALID), бинарь `51fd6e04…` (32 420 704 B, `--version` 0.1.3), `installed — awaiting
  owner acceptance` (GUI не запускался; владелец 2026-12-22 бегло проверил, всё ок); rollback
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261221T151534Z/`
  (прежняя `5bec73a`, `f1a69853…`); P2-2 2a–2d, P4-1 и P4-2 в неё не входят — dmg после P4 / по решению
  владельца; история dmg — в `HANDOFF` §1.
- **Бэкапы отката:** `$TMPDIR/raw-radio-studio-rollback/…` (см. таблицу §1).
- **Концерт:** `~/concerts/concert-2026-12-12/` — `audiofiles/` 19G, `studio/` 215M
  (`session.tracktionedit`, `notes.json`, `mix/regions/` 30 JSON, `mix-work/` вкл. `reclaim/`);
  **`Renders/` нет** (релиз у владельца); `~/concerts/_acceptance/` — 80K (baseline/ROUTING).
- **Релизные бэкапы (temp):** `$TMPDIR/release-before-*` — наличие проверить перед чисткой
  (не удалять без указания владельца).

## 6. Готовый стартовый промпт для оркестратора новой сессии

```text
Ты — оркестратор проекта raw-radio-studio (/Users/mac/projects/raw_radio/raw-radio-studio).
Роль: декомпозировать задачу, вести разработку через профильных агентов (cpp-audio-dev /
frontend-dev / designer / docs-writer / code-reviewer / devops), гонять гейты, фиксировать
статусы в доках и отдавать владельцу отчёт с фактами; сам не выдумывай числа и не трогай код
вне выданных пакетов без решения владельца.
**Контекст прошлой сессии исчерпан — ты начинаешь с нуля; опирайся только на этот промпт и файлы
репозитория, не на историю чата.**

Состояние на 2026-12-24 (P5-3.1 mono-check measurement доставлено `3f0acce`): main HEAD
3f0acce (merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report
(FR-MM-17, NG9); --no-ff --signoff; ветка feat/p5-3-mono-check от main 45054a5 (P5-0 docs):
51962f8 + 3284b4c; 8 файлов, +362/-1; новый src/studio/MonoSum.h) + текущий docs-коммит
(локальный, не запушен: docs: record P5-3.1 mono-check delivery and sync MONO_CHECK contract).
Review code-reviewer: approve with comments на 3284b4c (блокеров/мажоров нет): F1 —
док-рассинхрон MONO_CHECK.md §2/§3/§4/§5/§7 (писал 1-канальный метр, код — 2-канальный
dual-mono) -> закрыт docs-коммитом; m1 — нет автотеста CLI --measure (ручная проверка ок);
m2 — monoBuffer аллоцируется и для моно-файла (безвредно) — follow-up. ASan-гейт на 3284b4c
(105, инкрементально): сборка 1366 s, ctest 12/12, 527.53 s (integration 473.45 s, unit
7.43 s); targeted ASan mono check:*, mastering render*, WavExport*, render report*, region
export*, stems export*, A/B reference:* — 41/5376. Числа (Release, 105): unit 272 / 193 325
(Mac 272 / 193 312); targeted 41 (5374); Mac fast-set 3/3; --i18n OK; add_test=12; регресс
41/5374; существующие тесты не ослаблены. P5-3.1 DELIVERED (FR-MM-17 partial: моно-измерение
доставлено; stereo-spread tooling pending: P5-1 on-site внешний плагин, P5-2 свой плагин,
P5-3.4 гайд/примеры MIXING_GUIDE §6.1). Что вошло: MonoSum.h (foldGain = 0.5f,
foldSample(L,R) = 0.5*(L+R), foldStereoToMono, computeDeltaStereoMonoLu — неконечное -> 0);
WavFileMeasurements (Measurements) аддитивно monoSumIntegratedLufs, monoSumTruePeakDb,
deltaStereoMonoLu (= monoSumIntegratedLufs - integratedLufs); measureFileControlled (общий
путь --measure и фонового замера отчёта): один потоковый проход (blockSize = 16384, без
загрузки в память), ВТОРОЙ te::LoudnessMeter (2 канала) на свёрнутом моно mono = 0.5*(L+R),
ДУБЛИРОВАННОМ в L и R (dual-mono -> BS.1770 суммирует каналы как у стерео-файла: correlated
L=R -> delta 0, wide ~ -3 LU, антифаза — коллапс); моно-файл — второй метр не создаётся,
поля копируются из integratedLufs/truePeakDb, delta = 0; >2 каналов — сворачиваются только
первые L/R (существующий стерео-integratedLufs при >2 каналах по-прежнему считает все —
оговорка); monoSumTruePeakDb — TP свёрнутого сигнала (дублирование TP не меняет); существующие
поля/valid/error/cancel не тронуты; NG9 — только движковый метр. RenderReport — те же 3 поля
в JSON measured аддитивно (measureError -> measured:null, ok:false, measureError, без новых
ключей; ok/targets/masterChain/selection/ab не изменены); main.cpp --measure печатает 3 поля
аддитивно (пользовательского --help по полям нет — только шапка-комментарий). Тесты: unit
mono check: fold-down arithmetic and stereo/mono delta (17), render report:* (81, вкл. failure
без новых ключей); integration mono check: engine meter on folded mono and delta contract
(реальные WAV + движковый метр: correlated / anti-phase / wide / mono / 4 канала / тишина /
отсутствующий файл), mastering render:* расширен. Факты (48 кГц/24 бит, 1.5 с, амплитуда
0.5): correlated L=R (440 Гц) -> delta = 0.0, monoSumIntegratedLufs = -6.7036, monoSumTruePeakDb
= -6.0206; wide (L 440 / R 660) -> delta = -3.0104, monoSum = -9.6367 (стерео -6.6263), TP
-6.439; anti-phase -> -100 floor, delta = -93.2964; моно-файл -> delta = 0.0; hard-panned
стерео -> delta ~ -3.01 LU (важно для интерпретации); 4 канала -> monoSum не зависит от
ch3/ch4; тишина -> -100/-100, delta = 0; отсутствующий файл -> invalid (как раньше). Доки
синхронизированы (F1): MONO_CHECK.md (dual-mono §2/§3/§4/§5/§7), MANUAL_TEST_P5.md (§4 [5-3]
заполнен, факт-блок, ограничения), MIXING_GUIDE.md §6.1/§10.2, USAGE_RU.md/USAGE.md,
PLAN_STUDIO_LEVEL.md §5.5, EPIC9_GAPS.md §5.6, HANDOFF_MIX_MASTERING.md §1/§7.33/§11,
STUDIO_SPEC.md 1.36.0 (delivery note P5-3.1, FR-MM-17 partial, changelog [1.36.0]),
docs/README.md. Follow-up'ы (не блокеры): F1 docs-синк (сделан); m1 — автотест/смоук CLI
--measure; m2 — не аллоцировать monoBuffer для моно-файла; P5-1 on-site; P5-2 свой плагин;
P5-3.4 гайд/примеры; ручная приёмка [5-3] на новой сборке. P2-1 (1a-1e) и P4 (P4-1..P4-4)
ПОЛНОСТЬЮ ДОСТАВЛЕНЫ в коде; ручная приёмка P2/P4 на установленной f52f156 — pending у
владельца; новая dmg — по решению владельца (f52f156 не менялась). Спека 1.36.0. Очередь:
P5-1 on-site проверка/выбор кандидатов (state <= 2 MiB, скан/загрузка, рендер -13.5/TP,
mono) + P5-3.4 гайд/примеры -> P5-2 свой плагин (отдельный репозиторий) -> P0.5b -> пакет R
-> агент; приёмка P2/P4/[5-3]; фикс macOS-раннера отдельной строкой. Детали: EPIC9_GAPS
§5.5/§5.6; HANDOFF_MIX_MASTERING §7.32/§7.33; PLAN_STUDIO_LEVEL §3/§5.5; MONO_CHECK.md;
MANUAL_TEST_P5.md; PLUGIN_SET.md; MANUAL_TEST_P2.md.
```

Earlier prompt (P5-0 docs, 2026-12-24):

```text
Ты — оркестратор проекта raw-radio-studio (/Users/mac/projects/raw_radio/raw-radio-studio).
Роль: декомпозировать задачу, вести разработку через профильных агентов (cpp-audio-dev /
frontend-dev / designer / docs-writer / code-reviewer / devops), гонять гейты, фиксировать
статусы в доках и отдавать владельцу отчёт с фактами; сам не выдумывай числа и не трогай код
вне выданных пакетов без решения владельца.
**Контекст прошлой сессии исчерпан — ты начинаешь с нуля; опирайся только на этот промпт и файлы
репозитория, не на историю чата.**

Состояние на 2026-12-24 (P5-0 docs): main HEAD dd7ec50 (docs: FR-MM-15 curated candidates and
LV2 default fact) + текущий P5-0 docs commit (локальный, не запушен: docs: P5-0 — ADR 0006,
mono-check spec and P5 manual skeleton). P5-0 docs доставлено (docs-only, кода нет):
docs/adr/0006-stereo-spread-and-own-plugins.md Accepted (2026-12-24; решения владельца
D34/FR-MM-17 от 2026-12-19; NG9/FR-MM-2 уточнено: ядро DSP-free; свой плагин — отдельный
репозиторий, имя-дефолт raw-radio/raw-radio-studio-stereo (обсуждаемо), AGPLv3, JUCE 9.0.3
pinned + CMake, Tracktion не используется, VST3 macOS arm64 + Linux x86_64, AU macOS, LV2 не
экспортируется (v1 out), параметры amount/width, delay, decay/feedback, mono compatibility
(+ mix, опц. low-cut), stable parameter IDs, mono-safe by design, state << 2 MiB, хостится
студией как сторонний, не бандлится (NFR-L-5); NOTICE/LICENSES/DEPENDENCIES студии не
меняются; out of scope: split+clip на концертной сессии, clip/instrument automation,
LV2-экспорт, бандлинг, свой brickwall); docs/MONO_CHECK.md (контракт P5-3.1, реализация
pending): измерение движковым te::LoudnessMeter на свёрнутом моно mono = 0.5*(L+R),
аддитивные float-поля monoSumIntegratedLufs, monoSumTruePeakDb, deltaStereoMonoLu
(= monoSumIntegratedLufs - integratedLufs; моно-файл -> 0.0) в WavExport::Measurements
(WavFileMeasurements), --measure JSON и .report.json measured; существующие поля/ok/
measureError/блоки отчёта не меняются; невалидный/тихий — существующий контракт;
интерпретация — ориентир (≈ -1..-2 LU или рост TP моно-суммы -> уменьшить width/delay,
проверить mono-compat), не авто-гейт; CLI/отчёт v1, UI-контрола НЕТ (решение 2026-12-24);
unit/integration в двух существующих бинарях (add_test=12 не растёт) + ручной чек-лист;
NG9-обоснование — измерение движковым метром, не процессор; docs/MANUAL_TEST_P5.md —
скелет ([5-0]..[5-4] — заготовки, не выполнять как принятые до доставки пакетов);
STUDIO_SPEC.md 1.35.0 (delivery note P5-0 docs; changelog [1.35.0]); статусы —
PLAN_STUDIO_LEVEL.md §5.5 (P5-0.1/0.2/0.3/0.4 done; next P5-3.1/P5-1),
EPIC9_GAPS.md §5.6 (FR-MM-15/FR-MM-17/NG9: ADR 0006 accepted, MONO_CHECK ready; P5-1..4
pending), HANDOFF_MIX_MASTERING.md §7.32/§11, docs/README.md; PLUGIN_SET.md §4.2 (кандидаты
ширины TBD; x42-limiter/dpl.lv2 v0.7.3 и LSP Limiter 1.2.38 — кандидаты по докам для лимитера,
on-site pending, не утверждены; бинарники не бандлятся); MIXING_GUIDE.md §6.1. P2-1 (1a-1e)
ПОЛНОСТЬЮ ДОСТАВЛЕН в коде; P4 (P4-1..P4-4) доставлен в коде; ручная приёмка P2/P4 на
установленной f52f156 — pending у владельца; новая dmg — по решению владельца. Спека 1.35.0.
Очередь: P5-3.1 моно-проверка (код по MONO_CHECK.md) / P5-1 on-site проверка/выбор кандидатов
(state <= 2 MiB, скан/загрузка, рендер -13.5/TP, mono) -> P5-2 свой плагин (отдельный
репозиторий) -> P5-4 приёмка -> P0.5b -> пакет R -> агент; приёмка P2/P4; фикс macOS-раннера
отдельной строкой. Детали: EPIC9_GAPS §5.5/§5.6; HANDOFF_MIX_MASTERING §7.31/§7.32;
PLAN_STUDIO_LEVEL §3/§5.5; PLUGIN_SET.md; MONO_CHECK.md; MANUAL_TEST_P5.md; MANUAL_TEST_P2.md.
```

Earlier prompt (P4-4, 2026-12-24):

```text
Ты — оркестратор проекта raw-radio-studio (/Users/mac/projects/raw_radio/raw-radio-studio).
Роль: декомпозировать задачу, вести разработку через профильных агентов (cpp-audio-dev /
frontend-dev / designer / docs-writer / code-reviewer / devops), гонять гейты, фиксировать
статусы в доках и отдавать владельцу отчёт с фактами; сам не выдумывай числа и не трогай код
вне выданных пакетов без решения владельца.
**Контекст прошлой сессии исчерпан — ты начинаешь с нуля; опирайся только на этот промпт и файлы
репозитория, не на историю чата.**

Состояние на 2026-12-24 (новая сборка docs): main HEAD 804fac8 (merge: P4-4 per-session mastering
settings and dialog (FR-MM-10, FR-MST-2/5/7); ветка feat/p4-4-mastering от main b707f37
(UX-спека docs/UX_MASTERING_SETTINGS.md): 40a3902 (feat(studio): P4-4 per-session mastering
settings and dialog (FR-MM-10, FR-MST-2/5/7)) + фиксы ревью 075f7c4 (M1 + m1-m4), 57a6f4d
(M-new + m-a-m-e) -> merge 804fac8; --no-ff --signoff; 21 файл, +3459/-121; новые
src/studio/MasteringTargets.h, src/ui/MasteringSettingsModel.h, src/ui/MasteringSettingsDialog.
{h,cpp}, src/ui/ActionRowLayout.h, assets/icons/sliders-horizontal.svg; ревью code-reviewer:
1-й раунд changes requested (M1 --true-peak на plain-сессии не включал normaliseByLUFS —
флаг инертен; m1 rollback при ошибке save() оставлял failed-транзакцию в redo; m2 callback
диалога без sessionSerial; m3 тест-гэпы/точность/CLI-бинарник; m4 locale-зависимый strtod в
parseNumeric) -> 075f7c4 -> дельта changes requested (M-new saveInternal(false) без лифта
monitoring bypass/bus-listen -> временное состояние утекало в .tracktionedit + bypass
оставался; m-a порядок проверок в callback; m-b тест silent-rename-fail; m-c fallback текста
ошибки; m-d CLI-парсер strtod; m-e ниты) -> 57a6f4d -> дельта approve with comments (блокеров/
мажоров нет); ASan на 57a6f4d (105, инкрементально): сборка 1377 s, ctest 12/12, 513.82 s
(integration 463.77 s); targeted ASan mastering settings:*, mastering render*, WavExport*,
A/B reference:* 40/40 (5513); Release (105): unit 271 / 193 303 (Mac 271 / 193 290),
mastering settings:* 10/10 (454), регресс 150/150 (10131), Mac fast-set 3/3, --i18n OK,
add_test=12) + текущий docs-коммит (P4-4 docs + PLUGIN_SET, локальный, не запушен). P4
(P4-1..P4-4) ПОЛНОСТЬЮ ДОСТАВЛЕН В ЧАСТИ КОДА. P4-4 доставлено: MasteringTargets.h (pure:
WavExportMastering/defaultMastering() перенесены из WavExport.h, MasteringSettings,
validate/parseNumeric/canonicalize/toJson/fromJson/sameSettings/toWavExportMastering/
applyCliOverrides; диапазоны target -70.0..0.0, ceiling -30.0..0.0, дефолты
{true,-13.5,true,-1.0,false}; parseNumeric ручной ASCII decimal без locale, ,/., без экспоненты/
ведущей точки; JSON 5 ключей, per-field default, dither всегда false; stored-цели квантуются к
0.1 дБ; --normalise-lufs [target] -> normaliseByLUFS=true + target; --true-peak [ceiling] ->
normaliseByLUFS=true + limitTruePeak=true + ceiling; --plain-render -> оба false; конфликт ->
exit 2); Session: корневое свойство .tracktionedit rrsMasteringTargets (JSON; не recipe/scene/
notes/app-settings; переживает save/open); getMasteringSettings()/setMasteringSettings(settings,
error) (+ алиасы get/setMasteringTargets, masteringForSession); валидация до мутации; одна undo
"Mastering settings" + save; no-op равного; A/B guard rejectAbMeasurementMutation("change
mastering targets", &error); тихое сохранение saveInternalQuietLiftingTransients() (лифт
monitoring bypass/bus-listen до записи, без модалок, подтверждение записи timestamp/probe +
clean); откат undoCurrentTransactionOnly() (без redo-мусора) + восстановление dirty
(resetChangedStatus если clean); fallback "Could not save the session."; stored-цели квантуются
к 0.1 дБ; CLI (main.cpp): база = session.getMasteringSettings() если Edit открыт иначе
defaultMastering(); applyCliOverrides поверх; флаги в сессию не пишутся; parseNumeric; проверено
бинарём на 105: plain-сессия (false/-15/false/-2) + --true-peak -0,5 -> отчёт
normaliseByLUFS:true, normaliseToLevelDb:-15.0, limitTruePeak:true, truePeakCeilingDb:-0.5,
dither:false; --plain-render -> оба false; --normalise-lufs -14,5 -> -14.5; .tracktionedit md5 не
изменился; GUI: exportSession/exportRegion/Markup Export mix используют
masteringForSession(session); beginWavExport больше не подставляет defaultMastering();
стемы/multitrack/raw — без mastering; отчёт targets.* = фактические значения рендера; dither
false; UI: MasteringSettingsDialog модальный 440x330 (DialogWindow::LaunchOptions, native title
bar, Esc=Cancel, Enter=OK, root-focus, explicit Tab 1..7): [x] Normalise by LUFS (слот 190) +
Target (LUFS) (96) + TextEditor 72x22 + hint -70..0; [x] Limit true peak + Ceiling (dBTP) +
TextEditor + hint -30..0; статичная строка Dither: off (24-bit) без тумблера + тултип; caveat
hold-back + CLI-override note; строка сообщения; Reset to defaults | Cancel | OK; состояния
default/dirty/plain/invalid/saving-failed/no-change; валидация (, -> ., строгий парсинг,
диапазон, фокус в проблемное поле, диалог открыт); OK -> setMasteringSettings -> Close +
статусы (Mst_SavedStatus/Mst_SavedNoCeilingStatus/Mst_SavedPlainStatus/Mst_SaveFailed{error} —
диалог открыт); Reset — только поля; Cancel/Esc — ничего; stored канонизируется в ctor; точки
входа: icon-only masteringButton (sliders-horizontal.svg) в тулбаре MainComponent после
stemsButton, тултип Main_MasteringTip; пункт Mastering settings... (Marker_MenuMastering, id 4)
в MarkerListPanel::showExportMenu через onOpenMasteringSettings; disabled при anyExportBusy()
(вкл. A/B-замер) и без сессии; openMasteringSettings() захватывает sessionSerial + SafePointer
в callback (serial проверяется первым -> тихий отказ при смене/закрытии сессии, затем
Common_NoOpenSession); ActionRowLayout.h адаптивный gap (8->6), чтобы 5-я кнопка не давала
второй ряд на 1100x820 (EN/RU); i18n: 28 новых ключей EN/RU (Main_BtnMastering,
Main_MasteringTip, Marker_MenuMastering, Mst_*), Common_Ok/Common_Cancel переиспользованы;
--i18n OK; тесты: unit 271 / 193 303 (+4 cases), integration mastering settings:* 10/10 (454)
(per-session targets save/open и не в recipe/scene/notes, GUI-рендер/отчёт, CLI override вкл.
plain+--true-peak, invalid без мутации, undo/no-op, A/B guard, save-failure rollback вкл. silent
rename fail, bypass/bus-listen lift before quiet save, dialog phase/precision/no-change), регресс
150/150 (10131). Решения: R6-9 dither — подтверждено off at 24-bit (фиксировано, без тумблера/
CLI v1; targets.dither=false); brickwall/-13.5 LUFS — свой DSP не пишем (NG9/D34), внешний
лимитер в мастер-цепи через существующий хост или cm/ffmpeg вне студии; per-session targets — в
свойстве Edit rrsMasteringTargets; precedence CLI > session > defaults; stored-цели квантуются
0.1 дБ, CLI override и отчёт рендера точные; PLUGIN_SET (FR-MM-15): конкретные VST-кандидаты
не утверждены (research scout в работе; имена не выдумывать), docs/PLUGIN_SET.md создан (цели,
критерии допуска, процедура проверки, кандидаты TBD, установка/скан, путь без плагина cm/ffmpeg;
бинарники не бандлятся). Follow-up'ы P4-4 (не блокеры): свести лифт bypass/bus-listen в один
приватный хелпер (save()/saveAs()/quiet; saveVerified() pre-existing без лифта); в USAGE
отметить CLI-формат чисел (,/., без экспоненты/ведущей точки); убрать мёртвую ветку editFile ==
File() в helper / ранний выход isWriteSuppressed() до probe; pre-existing флейка bypass: autosave
lifts and restores the monitoring bypass (2/8 прогонов на Mac под нагрузкой — не P4-4); реальный
запуск диалога/модальность — ручной пункт; silent-fail тест на root/Windows пропускается
(MESSAGE); Windows-ветка не собиралась. Ручная приёмка P4 ([4-1]-[4-4], вкл. визуал диалога/
тулбара/RU) — pending у владельца; сборка — из main 804fac8+ или новая dmg (решение владельца).
Установленная f52f156 не менялась. Спека 1.33.0. Детали: EPIC9_GAPS §5.6; HANDOFF_MIX_MASTERING
§7.29, §11; MANUAL_TEST_P4.md §9 [4-4]; PLUGIN_SET.md; MIXING_GUIDE §8.4/§8.5; USAGE_RU §19.
Next: P5 (стерео-спред/ширина + внешние/свои плагины, ADR 0006) -> P0.5b -> пакет R -> агент;
P2-1e; фикс macOS-раннера отдельной строкой. Приёмка P4 — дождаться владельца (MANUAL_TEST_P4.md
[4-1]-[4-4]); приёмка P2 — MANUAL_TEST_P2.md ([1a]-[1d]/§4a + [2-2a]/[2-2c]/[2-2b]; [2-2d] §4e),
MANUAL_TEST_CONCERT_PREP.md, MANUAL_TEST_C4.md §3a, MANUAL_TEST_P1.md/MANUAL_TEST_C3.md,
MANUAL_TEST_I18N.md, MANUAL_TEST_FX_WINDOWS.md.

Ранее (P4-3c, 2026-12-24):

Состояние на 2026-12-24: main HEAD 922a110 (merge: P4-3c reference A/B panel UI, model and i18n
(FR-AB-1..5); ветка feat/p4-3c-ab-ui от main cd0da4f (UX-спека docs/UX_AB_REFERENCE.md): 6de5706
(feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)) + фиксы ревью c4384e9,
9996aad, c5bd920 -> merge 922a110; --no-ff --signoff; 16 файлов, +4053/-6; новые
src/ui/AbReferenceUiModel.h, src/ui/ReferenceAbPanel.{h,cpp}; ревью code-reviewer: 1-й раунд
changes requested (M1 selection pin не сбрасывался; M2 composeRows терял meta в measuring/
cancelling; M3 raw-this в асинхронном FileChooser callback chooseAbReference; M4 selection-span
без clamp по длине Edit; m1 Ctrl+T на Mac; m2 repaint при смене только имени/пути эталона;
m3 loader failure без onStatus; m4 прямые load-методы без проверки lock/exportBusy) -> c4384e9
(плюс найден и исправлен LevelMeasurer UAF в buildConcertEdit) -> дельта changes requested (B1
UAF оставался в beginConcertRecording/removeAudioTrack/removeCueMix/discardNewInstrumentTrack;
M1 смена pinned без repaint; m1 stale localLoadError; m2 hotkey-тест) -> 9996aad -> дельта
changes requested (B1 early-failure buildConcertEdit + openConcertSession edit.reset() без
detach; M1 тест attach метра до удаления; m1 submix move; m2 master-meter identity) -> c5bd920 ->
дельта approve with comments (блокеров/мажоров нет); гейт ASan на c5bd920 (105, инкрементальная
сборка 1276 s): ctest 12/12, 503.35 s (integration 453.07 s); targeted ASan meters:*,
concert session:*, A/B reference:*, reference A/B UI panel:* — 30/5221 (на 9996aad 501.68 s — не
канон); Release (105): unit 267 / 189 349 (Mac 267 / 189 336), targeted 104 / 8740, B1-тесты
2 / 43, concert session:* 10/181, Mac fast-set 3/3, --i18n OK, add_test=12) + текущий docs-коммит
(P4-3c docs, локальный, не запушен). **P4-3 ПОЛНОСТЬЮ ДОСТАВЛЕН В ЧАСТИ КОДА (P4-3a d94d6c8 +
P4-3b bf40b03 + P4-3c 922a110)** — FR-AB-1..5, Epic 9 R6-6, ручная приёмка [4-3c] pending у
владельца. P4-3c доставлено: ReferenceAbPanel — компактный бар 56 px (3 строки 22+14+14) в
правой колонке над нижней панелью (не в MixerPanel; master-бюджет 220/22/25 и пресеты не
тронуты); видим !concertMode && hasEdit && (tracks>0 || hasAbReference()) && height >= 142
(56+6+80); скрыт в concert-recording/без треков/малой высоте; контент >=684 px с overflow-
тирами (name ellipsis -> скрытие scope-группы -> icon-only load -> клиппинг); row1 [A/B]
[source] filename... + [Session][Selection] [MIX][REF] [Measure|Cancel] [Clear] [Load default]
[WAV...] (painted-чипы 22 px, hover/disabled/active/pressed, hit = rect, тултипы), row2 статус
(hint/notMeasured/measuring NN%/measuredLine/cancelling/error/loadError), row3 deltas + meta
(rate kHz / ch / dur / дата UTC), 2 px accent-прогресс; timer 15 Гц + ChangeListener (кэш строк,
paint без чтения Session), TooltipClient. Pure AbReferenceUiModel.h (abrefui): приоритет locked >
exportBusy > loadError > empty/loaded/measured(+error); classifyMeasurementDone (ok==true ->
success; иначе точный err=="Cancelled" -> cancelled; иначе error); measuring/cancelling по
isEditLockedByAbMeasurement() + локальный cancelRequested; span Selection если hasSelection(),
иначе Session (0..длина Edit) с clamp [0, editLength], нормализация; pin Selection сбрасывается
при исчезновении выделения и не «воскресает»; scope-подпись фиксируется на успехе; пустой
comparison.evaluated.label -> scope-подпись панели; loader failure (!hasAbReference() &&
info.error) -> loadError (не empty); ошибка поверх валидного эталона — старый остаётся, ошибка в
row2; stale localLoadError не маскирует новый async loader failure (приоритет info.error,
onStatus один раз, без спама). Контролы: Load default (getStudioProject()->getRoot() +
rrs::ab_reference::findDefaultAbReference + loadAbReference; disabled без cm-корня +
Ab_NoProjectTip); WAV... (FileChooser *.wav/Kind::reference + LastDirectoryStore::Kind::reference,
callback с SafePointer<MainComponent> + serialAtOpen + actionEnabled(chooseFile)); Clear ->
clearAbReference() (не сохраняется); MIX<->REF -> setAbMonitorMode/toggleAbReference; Measure ->
startAbMeasurement(start,end,error,done); Cancel -> cancelAbMeasurement() + Ab_Cancelling;
T-хоткей MIX<->REF (после anyExportBusy(), под transport-gate, без модификаторов —
abHotkeyModifiersClear вкл. Ctrl на macOS, repeat-guard, без эталона не потребляет);
setExportBusy на чужие экспорт/стем/регион; собственный lock — панель активна (только Cancel),
остальные панели/транспорт заблокированы anyExportBusy(); editlock::lockedPanels остаётся 7;
ошибки движка EN под i18n-префиксами Ab_Failed/Ab_LoadFailed. i18n: 38 новых ключей Ab_* EN/RU
(EN ASCII, RU в UiTranslationsRu.cpp, бюджеты; Common_Cancel/Fx_BusyText переиспользованы);
last directory: reference. Session bonus (LevelMeasurer UAF): detachMeters() перед каждым
edit->deleteTrack (removeAudioTrack, buildConcertEdit, beginConcertRecording,
discardNewInstrumentTrack, removeCueMix), early-failure buildConcertEdit больше не привязывает
метры (detached, metersTrackCount==-1), openConcertSession failure-ветки (persist=false &&
!reopen — detachMeters() + partial Edit; persist=true — detachMeters() перед reset),
beginConcertRecording failure track==nullptr — defensive detach до reset; refreshMetersIfNeeded()
сверяет metersMatchCurrentTracks() (размер/порядок/measurer == &track->getLevelMeterPlugin()-
>measurer + master identity masterMeterPlugin в master list), refresh после addTrackToSubmix/
removeTrackFromSubmix; defensive detachMeters() (removeClient только для живого measurer);
test-hook setConcertBuildFailForTests; ASan-регрессы (meters: track deletion paths detach and
re-attach meter clients (P4-3c B1) 1/10, concert session: build failure leaves meters detached and
close is safe (P4-3c B1)). Тесты: unit A/B UI model:* (8 TEST_CASE), i18n-бюджеты 38 ключей,
last directory: reference, mixer layout регресс; integration reference A/B UI panel:* (3
TEST_CASE), A/B reference:* 16/4753, meters:*, concert session:*; регресс master loudness*,
master chain*, WavExport*, region export*, mastering render*, automation:*, clipEdits:*,
markup:* — зелёные. Follow-up'ы P4-3c (не блокеры): B1-тесты на фиксированных 150 ms (polling до
условия/дедлайн или хук refresh); hasTrackMeterClientForTests() проверяет непустой measurer, а
не identity с живым плагином; defensive detachMeters() — fallback, не строгая гарантия;
metersMatchCurrentTracks() не проверяет master при masterMeter==nullptr; decideAbHotkey/
keyPressed e2e тест; Session-мутаторы без guard (storeMonitorLimiterState/
loadMonitorLimiterState/ensureAudioDeviceOpen, editor-хелперы showPluginEditor/
acquire*PluginEditor); слабые cue/convert guard-тесты; close() при активном замере +
routingSavePending edge; ab-блок в отчёте из GUI v1 не пишется (WavExportRange::abReport не
передаётся); getAbReferenceInfo().measured не заполняется (UI берёт comparison.referenceMeasured);
Windows-ветка не собиралась; ручной звук/click-free — вручную. Установленная сборка f52f156 не
менялась (P4-1/P4-2/P4-3a/3b/3c и P2-2 2a–2d в неё не входят; полная приёмка владельцем по
чек-листам — pending; владелец 2026-12-22 бегло проверил, всё ок); новая dmg — по решению
владельца. Ручная приёмка [4-3c] (визуал/RU/click-free MIX<->REF/T на реальном устройстве,
сессия lissa-day-041226 read-only) — pending у владельца; сборка — из main 922a110+ или новая
dmg. Спека 1.32.0. Детали: EPIC9_GAPS §5.6; HANDOFF_MIX_MASTERING §7.28, §11;
MANUAL_TEST_P4.md [4-3c]; MIXING_GUIDE §8.5; USAGE_RU §18.
Next: **P4-4** (-13.5 LUFS/mastering UI/VST/docs) -> P5 (стерео-спред/ширина + внешние/свои
плагины, ADR 0006) -> P0.5b -> пакет R -> агент; P2-1e (добор/приёмка P2); R6-9 dither —
решение владельца (открыт); фикс macOS-раннера — отдельной строкой. Приёмка P4-1/P4-2/P4-3 —
по MANUAL_TEST_P4.md ([4-1], [4-2], [4-3b], [4-3c]); приёмка P2 — по MANUAL_TEST_P2.md
([1a]–[1d]/§4a + [2-2a]/[2-2c]/[2-2b] API/тесты; [2-2d] — §4e), MANUAL_TEST_CONCERT_PREP.md
(base + §3a + §6 hotfix), MANUAL_TEST_C4.md (§3a), MANUAL_TEST_P1.md/MANUAL_TEST_C3.md,
MANUAL_TEST_I18N.md, MANUAL_TEST_FX_WINDOWS.md. Процесс и гейты: план → реализация профильными
агентами → ревью code-reviewer отдельным агентом (approve обязателен) → гейт 2 на Linux-105
(owner decision 2026-12-22: гейт = инкрементальная ASan-сборка + полный ctest 12/12;
Release-сборки сейчас не обязательны; Mac fast-set опционален; гейт 2 может идти параллельно
дельта-ревью; независимые пакеты P4/P5/P0.5b — параллельно в отдельных worktree; команды —
HANDOFF_MIX_MASTERING §8, DEVELOPMENT.md §1) → локальный смоук scripts/local-macos-build.sh
--test (опционально) → мерж с DCO (git commit -s) → docs-обновление (EPIC9_GAPS, HANDOFF,
PLAN_STUDIO, USAGE/USAGE_RU, MANUAL_TEST, README, STUDIO_SPEC при необходимости) → отчёт
владельцу с sha/файлами/гейтами. CI опционален (не гейт; один workflow_dispatch — рекомендация,
красный не блок; не переоткрывать вопрос CI). Числа в доках — только из прогонов/файлов, с
пометками [прогон]/[отчёт]/[файл]/[gh]; секреты/токены/пути с логинами в доки не вставлять. Не
пушить и не ставить теги без явной команды. Не разрушать данные пользователя (концерт, бэкапы).

Ранее (P4-3b, 2026-12-23):

Ты — оркестратор проекта raw-radio-studio (/Users/mac/projects/raw_radio/raw-radio-studio).
Роль: декомпозировать задачу, вести разработку через профильных агентов (cpp-audio-dev /
frontend-dev / designer / docs-writer / code-reviewer / devops), гонять гейты, фиксировать
статусы в доках и отдавать владельцу отчёт с фактами; сам не выдумывай числа и не трогай код
вне выданных пакетов без решения владельца.
**Контекст прошлой сессии исчерпан — ты начинаешь с нуля; опирайся только на этот промпт и файлы
репозитория, не на историю чата.**

Состояние на 2026-12-23: main HEAD bf40b03 (merge: P4-3b reference A/B plugin, streaming sync,
session API and report (FR-AB-1..5); ветка feat/p4-3b-ab-plugin от main d94d6c8 (P4-3a модель в
main): a56a8c5 (feat(studio): P4-3b reference A/B plugin, streaming sync, session API and report)
+ фиксы ревью a755850, 858b600, b3642ec -> merge bf40b03; --no-ff --signoff; 17 файлов, +5173/-34;
новые src/studio/AbReferencePlugin.{h,cpp}, src/studio/AbCrossfade.h; ревью code-reviewer: 1-й
раунд changes requested (M1 offline isolation/restore; M2 master gain/pan; M3 sample-rate race;
M4 Edit not guarded; миноры) -> a755850 -> дельта changes requested (M2 блокер: master
automation/побочные эффекты setParameter; M4 неполный; error out-параметр; ложноположительный
mutError; тесты) -> 858b600 -> дельта changes requested (M4: остались setMonitoringBypass/
removeInstrument/convertTrackToMidi/cue/submix/send/setTrackMakeupDb/метроном/presets/routing
persist; &error; тесты) -> b3642ec -> дельта approve with comments (блокеров/мажоров нет); гейт
ASan на b3642ec (105, инкрементальная сборка 1140 s): ctest 12/12, 492.68 s (integration 442.46 s,
unit 3.45 s; на 858b600 490 s — не канон); targeted ASan A/B reference:* 16/4753, master chain*
3/111, master loudness* 1/549, unit A/B * 6/2258; Release (105): unit 258 / 185 834, A/B
reference:* 16/4753, регресс зелёный (master loudness* 1/549, master chain* 3/111, bypass:
monitoring bypass* 2/58, WavExport* 7/138, mastering render* 7/168, region export* 6/184, mix
recipe* 24/1292, mix scenes* 13/441, automation:* 37/2011, markup:* 23/612, clip plugins* 8/597,
Epic 4* 6/169, offline export restores* 1/15); Mac fast-set 3/3, --i18n OK, add_test=12) + текущий
docs-коммит (P4-3b docs, локальный, не запушен). P4-3a/3b DELIVERED (FR-AB-1..5 core, Epic 9
R6-6): AbReferencePlugin (te::Plugin xmlTypeName="rrsAbReference", system-insert в master-цепи
после loudness meter/до master volume, no undo; read-only стриминг: loader thread join в
деструкторе/stop, AudioFormatReader, линейный ресемпл в session rate, mono->L/R/first two,
bounded SPSC ring 65536/backpressure; sync по rc.editTime t->t, короче — тишина, длиннее —
обрезка; equal-gain crossfade ~10 мс, fade-out->resync->fade-in на seek/loop/stop-start/
underrun; bypass в rc.isRendering || edit.isRendering(); master mute глушит эталон;
attenuation-only match gains <=0; атомарные счётчики; sample-rate epoch/streamRate; loader
failure state hasReferenceLoadError()/getAbReferenceInfo().error); AbCrossfade.h (чистая
equal-gain математика; unit A/B crossfade math); AudioEngine.cpp createCustomPlugin; Session
ensureMasterAbPlugin() (fail-closed «master chain is full…»; старый 16-plugin проект открывается
с warning; A/B постоянный system-slot -> user slots 12), API loadAbReference/clearAbReference/
hasAbReference/getAbReferenceInfo/setAbMonitorMode/getAbMonitorMode/toggleAbReference/
getAbComparison/startAbMeasurement/cancelAbMeasurement/isAbMeasuring/getAbMeasurementProgress/
getAbReportSnapshot(range)/stopAbForRender/clearAbForRender; A/B transient (нейтральный
ValueTree/без пути/измерений; reopen -> Mix без эталона; не в recipe/scene/notes); исключён из
getMasterPlugins/getMasterBuiltinPlugins/isProtectedPluginForAutomation/recipe/scene/pluginsExact/
master move/remove/automation/bypass/masterChain отчёта; late-install получает setMasterMuted;
master mute sync глушит эталон; фоновый замер с offline isolation/restore
(captureTransportForOfflineRender, clearCueMixListening, clearMonitoringBypass,
setSoloBypassForRender(true), stopAbForRender; restore на success/cancel/ошибке старта;
shutdown — Edit заменяется, не восстанавливает), temp mix offline plain render без monitor
limiter во временный файл ОС + measureFile, reference потоково te::LoudnessMeter по span с
post-master transform статических master volume/pan (gainL/gainR к каналам reference без
мутации живых параметров); отказ до мутаций при master vol/pan automation points/recording/
mode!=read и masterMuted; getAbReportSnapshot non-finite -> invalid, label NFC; loadAbReference
валидирует файл до cancelAbMeasurement(); cancel/progress <=1 с; temp cleanup; callAsync;
autosave/save пропускаются; Edit lock isEditLockedByAbMeasurement/anyExportBusy/editlock::
editActionsLocked (4-арг.), rejectAbMeasurementMutation в 207 местах (out-error &error,
lastError совпадает, "Cannot modify the session while an A/B measurement is running.");
осознанно разрешены cancelAbMeasurement/close/A-B-управление/const-getters/setSelectionSeconds/
clearSelection/setAutosaveIntervalSeconds/setPresetDirectory; WavExportRange::abReport
(optional) -> RenderReport пишет "ab" только при явно переданном валидном snapshot (иначе поля
нет); RegionExport/MainComponent stopAbForRender/clearAbForRender до/после экспорта (+ bypass
плагина). Тесты: unit +1 (A/B crossfade math); integration +8 базовых +8 review (read-only
reference leaves cm root untouched; sample-aligned click-free switching; matched loudness
deltas; never enters render/stems/recipe/scene; not persisted across save/open; report ab block
only for matching scope; master chain full refuses A/B loading cleanly; cancel/timeout leaves no
temp deliverable; + offline/Solo/bypass isolation, ±6 dB/pan/asymmetric stereo/mono, automation/
mute refusals, sample-rate 44.1/96 + reverse order, edit lock sweep incl. clip/marker/automation/
undo/cue/submix/setMonitoringBypass/setTrackMakeupDb/metronome, late mute, loader failure, NaN
range/NFC). Follow-ups P4-3b (не блокеры): storeMonitorLimiterState/loadMonitorLimiterState/
ensureAudioDeviceOpen (+ editor-хелперы showPluginEditor/acquire*PluginEditor) ещё без guard или
private; часть cue/convert guard-тестов слабая; close() при активном замере и
routingSavePending может потерять отложенный routing; опц. M2-кейс с разными mix/ref
уровнями; transport-guards fail-closed — UI P4-3c учитывать; manual audio/click-free — P4-3c;
Windows-ветка не собиралась (POSIX); stopAbForRender()->Mix (Reference после экспорта не
восстанавливается). P4-3c (UI A/B: панель/переключатель/provenance/дельта/measuring-состояния,
i18n, manual checklist) — PENDING (next). Установленная сборка f52f156 не менялась (P4-1,
P4-2, P4-3a/3b и P2-2 2a-2d в неё не входят; полная приёмка по чек-листам pending). Spec
1.31.0. Details: EPIC9_GAPS §5.6; HANDOFF_MIX_MASTERING §7.27; MANUAL_TEST_P4.md [4-3b];
MIXING_GUIDE §8.5.

Ранее (P4-2, 2026-12-23): main HEAD 36f2f9a (merge: P4-2 render hardening — CLI validation,
selected tracks, progress/Cancel, NFC and ±1 ms (FR-MST-3/4/5); ветка feat/p4-2-render-hardening
от main 524bd32: e8a5dae (feat P4-2) + фиксы ревью 2d63dde, 99b3a66, e0f07df, fa5f1be -> merge
36f2f9a; --no-ff --signoff; 22 файла; новые src/studio/ExportCli.h, src/studio/UnicodeNfc.h,
src/studio/WavRenderStage.h, src/ui/RegionExportOutcomeUi.h; ExportSelection.h изменён, не новый;
ревью code-reviewer: 1-й раунд approve with comments -> changes requested x3 (NFC CCC не по
UnicodeData; post-join failed race в MainComponent; классификация отмены региона в
MarkerListPanel по флагу вместо Outcome) -> финал approve with comments на fa5f1be; гейт ASan на
fa5f1be (105, инкрементальная сборка 569 s): ctest 12/12, 466.22 s (integration 416.24 s, unit
3.42 s); unit Mac 252 / 183 560, 105 Release 252 / 183 573; targeted region export*, WavExport*
13/13 (322); регресс 95/95 (4 843); Mac fast-set 3/3, --i18n OK, add_test=12; промежуточные ASan
2d63dde/99b3a66/e0f07df 467.33/467.86/468.45 s не канон) + docs-коммит (локальный, не запушен).
P4-2 DELIVERED (FR-MST-3/4/5/7): CLI validation ExportCli.h (validateRenderFlags/
validateRenderFlagsFromArgs: --normalise-lufs/--true-peak/--plain-render без --export-session/
--export-regions -> error: <flags> need --export-session or --export-regions, exit 2; после
--PluginScan, до --version/--measure/--list-plugins/selftests; конфликт --plain-render сохранён);
selected tracks (ExportSelection.h mapTrackSelection 1-based->0-based + return-closure,
WavExportRange::{trackIndices, selectionTrackNumbers}, WavExport::start te::toBitSet ->
params.tracksToDo, useMasterPlugins=true; --export-session/--export-regions; отчёт selection:
{ kind: "tracks", trackNumbers } только при выборе; stale/out-of-range непустой список ->
fail("The selected tracks do not exist in this session.") до createDirectory(); out-of-range
CLI -> exit 2); progress/Cancel (MainComponent::beginWavExport модальный AlertWindow, стадии
rendering/measuring, Cancel -> cancelAndWait() -> общий finishWavExport; requestId guard;
WavRenderStage.h wavCancelDecisionFor/wavCancelDecisionAfterJoin: failed приоритетнее -> ждём
queued completion с реальной ошибкой, done -> success, иначе cancelled; стадия перечитывается
после join; RegionExport::ExportControl {shouldCancel, onProgress} в exportPlanned/renderOne/
exportMarkedRegions — отмена чистит temps, не трогает старый destination/report, батч
останавливается; MarkerListPanel::exportRegion прогресс/Cancel-диалог;
RegionExportOutcomeUi.h classifyRegionExportOutcome/isRegionExportCancelledError по
фактическому Outcome; новые ключи Main_ExportRendering/Main_ExportMeasuring/
Main_ExportCancelled (EN/RU); диалог при getPeer()!=nullptr); NFC/±1 мс (UnicodeNfc.h
nfc::normalize — Cyrillic canonical pairs вкл. 0476/0477, Latin-1/Ext-A, Hangul, CCC-таблица
0300-036F + 0483-0489 + 1AB0-1ABF + 1DC0-1DFF + 20D0-20F0 + FE20-FE2F сверена с unicodedata 13.0
— 0 расхождений; применяется в sanitizeLabel до trim/разбиения, baseFileName/uniqueFileName,
region.label и scene.label; тест ±1 мс: кадры <=48 при 48 кГц, NFC-кириллица в имени/отчёте).
Follow-ups P4-1 m2/m4/m6 закрыты в P4-2. Open follow-ups P4-2: isRegionExportCancelledError
суффикс endsWith("Cancelled") может ловить NotCancelled/OperationCancelled; UI-wiring тест
MarkerListPanel::exportRegion (сейчас только pure-классификатор); Main_ExportFailed с пустым
{error}; Windows-ветка installAtomically не собиралась/не тестировалась (POSIX only); ручная
GUI-проверка диалогов прогресса/Cancel. Установленная сборка f52f156 не менялась (P4-1, P4-2,
P2-2 2a-2d в неё не входят; полная приёмка по чек-листам pending). Spec 1.30.0. Details:
EPIC9_GAPS §5.6; HANDOFF_MIX_MASTERING §7.26; MANUAL_TEST_P4.md [4-2].

Ранее (P4-1, 2026-12-23): main HEAD efd5a36 (merge: P4-1 master meter LUFS-M and background render
report; ветка feat/p4-1-meter-report от main 0c91e0c: db548c0 (feat(studio): P4-1 master LUFS-M
meter, report plugin versions and background render measurement) + c6f3813 (фиксы ревью) +
bd0a231 (test minors); ревью: 1-й раунд approve with comments на db548c0 -> фикс c6f3813 ->
дельта approve with comments -> тест-миноры bd0a231; гейт ASan на c6f3813 12/12 454.67 s, на
финальном bd0a231 12/12 457.68 s (105, инкрементальная сборка); unit 246 / 183 268; Release
targeted 103/103 (5 043), вкл. mastering render* 7/7 (168); Mac fast-set 3/3, --i18n OK,
add_test=12) + docs-коммит (локальный, не запушен). P4-1 DELIVERED (FR-MST-1/6/7; 13 файлов;
новые src/studio/RenderReport.{h,cpp}): LUFS-M — 5-я строка master-метра (I/S/M/TP/LRA), блок
45 px (5x9) в MixerLayout, formatMomentaryLufs (--.- при невалидном), ключ Master_MeterMomentary
(EN/RU LUFS-M); masterChain[].version (external desc.version, builtin RAW_RADIO_STUDIO_VERSION,
fallback "unknown", системные плагины исключены); фоновый замер/отчёт (temp WAV -> worker-thread
te::LoudnessMeter -> temp JSON + атомарный rename; Handle::getStage() rendering/measuring/done/
cancelled/failed, getReportProgress(), cancelAndWait(); ошибка замера -> WAV валиден, ok:false,
measured:null, measureError, callback success=false; успех ok:true; installPairAtomically:
preflight, backup *.bak-<uuid>, rollback; тест-хуки только под RRS_STUDIO_TEST_HOOKS).
Follow-ups P4-1: m2 stale-комментарий WavExport.h (в P4-2), m4 error-пути installAtomically
(P4-2), m6 crash между двумя rename (.bak-* остаётся — известное ограничение); Windows-ветка не
собиралась (только POSIX). P2-2 review dedup DELIVERED (merge 0c91e0c; ветка refactor/p2-2-dedup
от main 584ca0c: 26c772c + фикс 330ea2e; 14 файлов, новый src/studio/AutomationCurveMatch.h;
ревью approve with comments, миноры m1-m5 закрыты 330ea2e; ASan на 330ea2e 12/12 449.78 s (105);
unit 244 / 183 172; automation:* 37/2 012, fx panel* 2/174, automation fx picker:* 1/39, mix
recipe v5:* 5/368, plugin transfer* 13/462; поведение не менялось; follow-ups D4/D6/D10/D11/T7/
T8/m10/UI-тесты). Установленная сборка f52f156 не менялась (P2-2 2a-2d и P4-1 в неё не входят;
полная приёмка по чек-листам pending). Spec 1.29.0. Details: EPIC9_GAPS §5.4z9 (dedup), §5.6
(P4-1); HANDOFF_MIX_MASTERING §7.24, §7.25; MANUAL_TEST_P4.md [4-1].

Ранее (2026-12-22): main HEAD 4735bd4 (merge: P2-2d plugin parameter UI — lane FX picker, FX
ParamRow, AUTO/WR badges (FR-AUT-6/8); ветка feat/p2-2d-plugin-ui от main e5ec6f4 (UX-спека
docs/UX_AUTOMATION.md): added2b (backend follow-ups and lane target model) + a727faf (FX parameter
lane picker, FX ParamRow AUTO/WR badges and mixer plugin badges) + e9cd17a (P2-2d review — refuse
FX-row gesture fallback, mixer AUTO 54 px threshold, minors) + e9184eb (test(studio): isolate
P2-2d FX-row refusal test from external plugin state-flush undo stray) -> merged 4735bd4; ревью
1-й раунд changes requested на a727faf (B1 — отказ beginPluginAutomationWrite в FX-строке
проваливался в static/ломал Automation pass; M1 — порог AUTO 62 px vs канон 54; миноры) -> фикс
e9cd17a -> дельта approve with comments (B1/M1 закрыты; миноры в follow-up) -> гейт ASan выявил
over-constrained тест B1 (flushPluginStateToValueTree добавляет пустое undo-действие —
pre-existing) -> фикс теста e9184eb -> гейт 2 на e9184eb (Linux-105): Release 12/12 387.21 s +
ASan 12/12 448.98 s (ASan-сборка полная 1309 s; Release build 146 s); unit 245 / 185 437;
automation:* 37/37 (2 032); fx panel* 2/2 (174); automation fx picker:* 1/1 (41); mix recipe v5:*
5/5 (368); mix recipe v4:* 2/2 (196); mix recipe*,mix scenes*,clipEdits:* 40/40 (1 831); plugin
transfer* 13/13 (462); Mac fast-set 3/3, --i18n OK, add_test=12) + docs-коммит (P2-2e, локальный,
не запушен). P2-2d DELIVERED (FR-AUT-6/8 фаза 2, plugin parameter UI; 19 файлов — новые
src/studio/PluginAutomationTarget.h, src/ui/AutomationFxPicker.h): FX-чип FX ▾ (трек/master;
pair — нет; overflow FX->Pan->Vol), поповер 280x<=320 (группы builtin/external, (k), галочка,
скролл, клавиатура, Esc/клик-вне, empty; bypassed/inactive/missing/instrument отфильтрованы);
plugin-лейн (ось normalized 0..1, сетка 0/0.5/1, 2-строк. gutter, readout
formatPluginParameterValue+кэш, жесты/undo plugin-kind, live WR/30 Hz poll только при записи/
пассе); persist ui.automationFxTarget/ui.automationMasterFxTarget (старые ключи совместимы;
нерезолв -> fallback Vol без перезаписи); master-plugin — кривые/точки можно, режим disabled +
Auto_MasterPluginNoWrite, WR нет; track-plugin делит Track::automationMode; builtin ParamRow 54 px
+ AUTO/WR под label + write-on-move drag (begin/update/endPluginAutomationWrite; иначе статика +
Auto_NotPlayingHint; master — статика+тултип; B1 — RowGestureStart {write, staticPath, refused}:
отказ не проваливается в static, пасс A жив); external — [Editor][Automation] в right header
(редактор hide, не destroy), строки 28 px, Auto_FxParamsEmpty; мастер — без WR/записи; микшер
AUTO min 24 px, скрыт на стрипах < 54 px (autoBadgeMinStripWidth = 24+2+12+2+14), armed при
plugin-кривой/режиме трека, WR при plugin-записи трека (мастер — только vol/pan); 10 новых
ключей #40–#49 (Auto_ParamFx, Auto_FxChipTip, Auto_FxPickerTitle, Auto_FxPickerEmpty,
Auto_FxRowAutoTip, Auto_FxRowWriteTip, Auto_MasterPluginNoWrite, Auto_FxViewEditor,
Auto_FxViewAutomation, Auto_FxParamsEmpty) — всего 49 Auto_*, существующие 39 не тронуты.
Backend/follow-ups: no-op set/clear (ε time 1e-9/value,curve 1e-6) без undo/save/restart; ε
valuesClose (Inf/NaN -> false) в setPluginParameterValue/builtin/master setter; external identity
trim+case-insensitive; ExternalPluginParameterUndoAction::perform == false -> ошибка без
save/notify; formatPluginParameterValue; serializePluginParameterTarget/
resolvePersistedPluginParameterTarget (строгий percent-кодек: %FF/%00/invalid UTF-8 -> отказ);
curveTargetForLane; mixer-хелперы; !isRendering() guard в pause()/stop()/
suspendAutomationWriteForRecording(); double-toast throttle 300 мс (shouldReportPassRecorded);
sceneChangeInvalidatesLaneCache. Fix e9cd17a: M1 autoBadgeMinStripWidth = 54; миноры m1-m9, m11;
B1 70 assertions, picker 41. Follow-ups P2-2d (не блокеры): n1 статус-ошибка locked-отказа; n3
мёртвая декларация endRowGestureFor; n4 ужесточить static-ветку applyParameterLive; n5 nit
fxPluginParamLabel; m10 кэш обходов в MixerPanel::paint/FxPanel 5 Гц; тесты — сохранение
embeddedEditor при Editor<->Automation, WR микшера через панель, end-to-end double-toast,
UI-тест тика m1. Наблюдение: ExternalPlugin::flushPluginStateToValueTree добавляет пустые
undo-действия (pre-existing). P2-2a–2e: 2a (a666dee), 2c (56ca1ba), 2b (8ea56b9), 2d (4735bd4)
доставлены; 2e — этот docs-пакет. Установленная сборка f52f156 (P2-1 1a–1d + всё ранее)
не менялась; P2-2 2a–2d в неё не входит; awaiting owner acceptance; новая dmg — по решению
владельца (после 2d/2e). Спека 1.28.0. Gate policy (owner decision 2026-12-22): Release-сборки/
полный Release-смоук на каждом пакете сейчас не обязательны; гейт = инкрементальная ASan-сборка
(touch только изменённых файлов) + полный ctest 12/12 на Linux-105; Mac fast-set опционален/не
блокирует (финальная Mac-сборка — при dmg); гейт 2 может идти параллельно дельта-ревью
финального коммита; независимые пакеты (P4/P5/P0.5b) — параллельно в отдельных worktree
(docs/DEVELOPMENT.md §1, HANDOFF_MIX_MASTERING.md §8). Детали EPIC9_GAPS §5.4z8 / HANDOFF §7.24.

Ранее P2-2b DELIVERED: main HEAD 8ea56b9 (merge: P2-2b plugin parameter write-on-move
(FR-AUT-8); ветка feat/p2-2b-plugin-write от main 374a057: c355aee; ревью approve with comments
на c355aee — блокеров/мажоров нет, миноры в follow-up; гейт 2 на c355aee: Release 12/12
385.04 s (build 132 s) + ASan 12/12 444.56 s (configure→build ~1046 s; первичный локальный ssh
оборвался по 900-секундному лимиту инструмента во время ASan-сборки, удалённый процесс
продолжился, лог ctest подтвердил 12/12, exit 0 — не падение гейта); unit 244 / 184 132,
automation:* 33/33 (1741), mix recipe v5:* 5/5 (368), mix recipe v4:* 2/2 (196), mix recipe*,mix
scenes*,clipEdits:* 40/40 (1831), plugin transfer* 13/13 (462); Mac fast-set 3/3, --i18n OK,
add_test=12) + docs-коммит (локальный, не запушен). P2-2b DELIVERED (FR-AUT-8 фаза 2,
write-on-move plugin-параметров): Session API beginPluginAutomationWrite(target, error,
persist=true) / updatePluginAutomationWrite(target, normalisedValue, error) /
endPluginAutomationWrite(target, error) / isPluginParameterAutomationRecording(target) /
getPluginParameterAutomationValue(target) (normalised 0..1); AutomationWritePass расширен
plugin-целью, один пасс = одна undo Automation pass, dirty по
getNumActionsInCurrentTransaction() > 0 + sawRecording, пустой пасс (движок ничего не записал)
— без undo/save, persist=false — без записи, один save в конце; запись через движок
(parameterChangeGestureBegin/End + setParameter(pluginparam::normalisedToNative(valueRange, v),
sendNotification), flush 10 Hz движка); NaN/±Inf и выход за 0..1 — отказ с EN-ошибкой (не clamp).
Трек-плагин делит Track::automationMode с volume/pan; read/не-playing/isRecording/isRendering —
отказ; смена режима точки не удаляет; master plugin write запрещён (Master plugin parameters
do not support write-on-move.), master-кривые read/recipe работают без write. Punch-in/out:
touch/write — punch-out на gesture end (write→latch движком); latch — пасс до stop;
plugin-carrying play-start punch-in в beginAutomationPassForPlayStart; расширены
recordAutomationPassActivity, endAutomationPassEngineGestures,
finishAutomationPassAfterTransportStop, abortAutomationPassForUndoRedo/EditReplacement,
suspend/restoreAutomationWriteForRecording, offline-render resume; !edit->isRendering() в
finish-таймере и guard'ах begin/update. Refusals: master/clip (clipIndex>=0)/instrument/
protected/inactive/missing/no param (ошибки резолва 2a), второй target при открытом пассе,
volume/pan↔plugin пасс взаимоисключение, mutation API (set/clearPluginParameterAutomation,
point CRUD) при открытом пассе отказывают; linked-pair member plugin write разрешён (pair-API
только volume/pan, plugin-кривые трековые; отдельный тест), volume/pan pair-refusal сохранён.
4 новых integration-кейса (33 automation:* всего; старые тесты не изменены — 0 удалённых
строк). Follow-ups P2-2b: m1 зеркалировать детект play-start punch-in с движком; m2
samePluginWriteTarget не учитывает typeId/vendor/name; m3 тест «protected» — осмысленная
проверка; m4 формулировка «пустой пасс»; m5 тест-гэпы latch re-arm/adoption auto-punch; m6 nit
isRendering() guard для прямых stop/pause/suspend; m7 хрупкость тестов на подстроки ошибок.
Ранее — P2-2c DELIVERED (merge 56ca1ba; branch feat/p2-2c-recipe-v5 от main 11fed4f (код-база
a666dee): 985aac9 + фикс 1fdba0d; ревью approve with comments на 985aac9 → дельта approve with
comments на 1fdba0d; гейт 2 на 1fdba0d: Release 12/12 381.80 s + ASan 12/12 438.99 s; unit 244 /
184 132, mix recipe v5:* 5/5 (368), mix recipe v4:* 2/2 (196), mix recipe*,mix scenes*,clipEdits:*
40/40 (1831), automation:* 29/29 (1451), plugin transfer* 13/13 (462)) + docs-коммит (локальный,
не запушен). P2-2c (FR-AUT-7/8 фаза 2, рецепт): MixRecipe v5
pluginAutomation[] (корень и сцены; scope track/bus/master — trackIndex 1-based, bus exact
cue-mix имя, master без обоих; builtin builtin+index>=0 или external vendor+name trim
non-empty+ordinal>=0, params/state/enabled запрещены; paramId non-empty; points обязателен,
пустой = clear: time>=0 non-decreasing, value normalized 0..1, curve -1..1 default 0; лимиты
10 000 точек/1000 entries; дубли ключа/неизвестные ключи -> ошибка; version<5 -> requires
version 5, версия 6 -> expected 1 .. 5); writer минимальный (v1–v4 байт-в-байт, pluginAutomation
только при непустом, index/ordinal только >0, needsVersion5/effectiveVersion); capture (непустые
кривые, cue-return -> scope:"bus", optional:true, пустые vendor/name -> warning+skip,
protected/instrument/clip не листятся); apply (phase 1 до мутаций: валидация/резолв с учётом
плановых инсертов и exact removals, keep-set pluginsExact, кап 1000 и для hand-built Recipe;
missing plugin/parameter optional -> warning+skip, required -> ошибка; protected/instrument/clip
-> ошибка; плановый external paramId — отложенная проверка сразу после блока вставки плагинов
при writesSuppressed до успеха, при провале файл/аудит не пишутся; phase 2 sameCurve-skip только
при pluginsExact, clear/set с persist=false, ++Outcome::pluginAutomation,
pluginAutomationChanged, onlyExternalRecipe учитывает pluginAutomation; sparse с только-optional
пропусками делает один save; persist=false/no-op — без записи); сцены v5 и region snapshot/
restore; --apply-mix/MixFileModel v1..v5. Follow-ups P2-2c: m2 кэш listing builtin в phase 1;
external undo/redo state-чанк/пустые undo-действия (предсуществующее); миноры дельта-ревью
(MixRecipeApply.h:64-77, deferredPluginAutomationFailed, тест external keep-set, дубль warning);
CLI/GUI счётчик не добавлялся. Ранее — P2-2a DELIVERED (merge a666dee; ветка
feat/p2-2a-plugin-automation-core от main becd934: 0ee88b9 core + test fixes dcb3063/2b07f75 —
UAF только в тесте, не прод-код; ревью approve with comments на 0ee88b9 — блокеров/мажоров нет,
minor follow-ups; гейт 2 на 2b07f75: Release 12/12 375.97 s + ASan 12/12 434.23 s; ASan на
0ee88b9/dcb3063 падали на UAF в тесте — не прод-код) + docs-коммит (локальный, не запушен).
P2-2a (FR-AUT-8 фаза 2, ядро): PluginParameterMap.h (normalized<->native через
NormalisableRange, validatePoints, лимит 10 000 точек); Session::PluginParameterTarget/
PluginParameterInfo; листинг builtin/external эффектов на треках (вкл. return/bus) и мастере
(getTrackPluginAutomatableParameters/getMasterPluginAutomatableParameters; inactive/дубли
пропускаются; защищённые VolumeAndPan/LevelMeter/rrsMonitorLimiter/rrsLoudnessMeter, инструменты
и clip-плагины исключены); get/set/clearPluginParameterAutomation (normalized 0..1; undo Plugin
parameter automation / Clear plugin parameter automation; persist=false; bypass=false;
updateToFollowCurve; restartPlayback; save); point CRUD через plugin-kind AutomationCurveTarget;
static guards setPluginParameterValue + ExternalPluginParameterUndoAction; трек-плагин делит
Track::automationMode с volume/pan, master-плагин — кривые/read/recipe без write/режима (2b);
orphan-тесты (paramID исчез/плагин удалён/clip-plugin ghost); EN-ошибки (No such plugin
parameter., clip/instrument/protected not supported); render builtin/external/master >= 1 дБ RMS
(факт ~8.5/8.5/9.54 dB); state+curve/reopen/relocation. Тесты: unit 243 / 183 904; automation:*
29/29 (1450); регресс 100/100 (4846); Mac fast-set 3/3, --i18n OK, add_test=12. Scope v1: эффекты
на треках/bus/мастере; clip-плагины и инструменты вне v1; write-on-move plugin-параметров — 2b
доставлен 8ea56b9; recipe v5 (2c) — доставлен 56ca1ba; UI lane picker/FX ParamRow (2d) — next. Follow-ups: no-op set/clear пустой
кривой -> undo/save; epsilon-сравнение static setter; case/trim identity external; проверка
результата ExternalPluginParameterUndoAction::perform; nit active/конвертер лейна для 2b.
Установленная сборка f52f156 (P2-1 1a–1d + всё ранее): dmg 3335bcd6... (15 024 934 B, mtime
2026-12-21 18:37:34 MSK, hdiutil verify VALID), binary 51fd6e04... (32 420 704 B, --version
0.1.3, quarantine removed, volume unmounted, GUI not launched) — installed; владелец 2026-12-22
бегло проверил, всё ок (полная приёмка по чек-листам — pending); rollback ...20261221T151534Z/ =
prior 5bec73a binary f1a69853.... Новая dmg — после
2d/решения. Спека 1.28.0 (delivery note). В main: P3 (base 4bc00dc + 76cbf02), concert-prep
(4f71621), retake/collapse (061a89e), recorder hotfix (5bec73a), P2-1a (f95bbd2), P2-1c
(08f37c4), P2-1b (1fdc21e), P2-1d (f52f156), P2-2a (a666dee), P2-2c (56ca1ba), P2-2b (8ea56b9).
UX_AUTOMATION.md и MANUAL_TEST_P2.md в main (1a–1d delivered; 2a core + 2c recipe v5 + 2b
write-on-move + 2d plugin parameter UI delivered — `4735bd4`; приёмка — на установленной f52f156
или сборке из main `4735bd4`+).

**ИНЦИДЕНТ 2026-12-19 / 20 (`concert-19-12-2026`) — hotfix доставлен.** Запись 19:00:??–22:19:25
(13 каналов); 20:42–20:48 остановлены 4 канала (`04_tom2` 1:45:38 + неиспользованные `06_mic`/
`07_git`/`08_bass`) → `finalize()` выровнял все по короткому: официальная сессия
`concert-19-12-2026` — `status: completed`, 13 WAV × 1:42:15 (294 478 672 кадра; `take.trimmed`
278 008 832 кадра = 1:36:32); prealloc-баг (~170 GiB хвоста при ~13 GB, диск 330–390 MiB free,
`chmod 400`-обход, после Stop 172 GiB free); rescue-клоны APFS (9 активных 572 349 264 кадра =
3:18:43.94) → полная сессия `~/concerts/concert-19-12-2026-full/`: 10 каналов (`04_tom2`
304 254 800 + 268 094 464 нуля; `efir_mic` оставлен), WAV mono/48k/24-bit 572 349 264 кадра,
`record.json` v3 completed, `--verify` exit 0 / ok true / tracks 10 / clips 10/10 (1 warning bare
recording root); оригиналы не менялись. Очистка 2026-12-20: rescue/temp/`$TMPDIR` probes удалены;
`~/concerts` 96G→49G, free 172 GiB; осталось `concert-19-12-2026-full` 16G, `concert-19-12-2026`
11G (кандидат), `concert-2026-12-12` 19G (не трогать), `lissa-day-041226` 1.8G, `rap-061226-*`
~1.2G (кандидаты), `_acceptance` 80K, `projects`, `.record-studio`, `studio`, `_trash`.
Hotfix (`5bec73a`): FR-CAP-30 — delta-only reservation, bounded tail (15 мин/канал, 13 ch ≈
1.569 GiB), reclaim best-effort при финализации; FR-CAP-31 — channel lock (`begin`/Open →
finalize): guard'ы на setInputTrackModel/Armed/InputMapping/remove*/add*/convert/updateRoutingSend
(REC), undo/redo под lock отклоняются (`clearUndoHistory()` + `beginNewTransaction()` при begin),
`Concert_ChannelLockedStatus`; follow-up: `setRoutingModel`/submix под lock, reclaim
`size→size+1→size`, Mac integration limit. Статусы — `EPIC9_GAPS.md` §5.4y, `PLAN_STUDIO_LEVEL.md`
§2b, `STUDIO_SPEC.md` 1.28.0.

Open follow-up'ы — отдельной строкой: P4-2 (§5.6 / §7.26), P4-1 (§5.6 / §7.25), P2-2d (§5.4z8 / §7.24), P2-2b (§5.4z7 / §7.23), P2-2c (§5.4z6 /
§7.22), P2-2a (§5.4z5 / §7.21), P2-1d (§5.4z4 / §7.20), P2-1b (§5.4z3 / §7.19), P2-1c (§5.4z2 /
§7.18), P2-1a (§5.4z / §7.17), hotfix (§5.4y / §7.16), retake/collapse (§5.4x / §7.15),
concert-prep (§5.4w / §7.14), P3-3/P3-4 UI (§5.4v / §7.13); + фикс macOS-раннера — после
концерта отдельной строкой. Кандидаты на доп. очистку (concert-19-12-2026 11G,
lissa-day-041226 1.8G, rap-061226-* ~1.2G) — только по решению владельца; concert-2026-12-12 и
concert-19-12-2026-full не трогать.

Очередь: P4-3b reference A/B core доставлено bf40b03 (P4-3a модель d94d6c8) -> next P4-3c UI A/B
(панель/переключатель/provenance/дельта/measuring-состояния, i18n, manual checklist; FR-AB-1..5) ->
P4-4 (-13.5 LUFS/mastering UI/VST/docs) -> P5 backlog:
стерео-спред/ширина (Haas/doubler/widener) универсально для любого источника (трек/шина/мастер,
mono-safe) + внешние и свои плагины (решение владельца 2026-12-19; свои — отдельный
плагин-проект, не бандлится; NG9 уточнён; ADR 0006 planned) -> P0.5b -> пакет R -> агент; P2-1e
(добор/приёмка P2); P2-2: 2a a666dee, 2c 56ca1ba, 2b 8ea56b9, 2d 4735bd4 доставлены, 2e docs
584ca0c, review dedup 0c91e0c (follow-ups §5.4z9); новая dmg — по решению владельца (после P4);
полная приёмка владельцем установленной f52f156 (бегло — ок 2026-12-22; чек-листы pending) и
приёмка P4-1/P4-2 по MANUAL_TEST_P4.md ([4-1]/[4-2]) на сборке из main bf40b03+ или новой dmg;
фикс macOS-раннера (KeepAlive + перерегистрация; CI disabled_manually) — после концерта
отдельной строкой.

Концерт-итог: релиз откопирован владельцем и УДАЛЁН из ~/concerts/concert-2026-12-12/studio/Renders/
(2026-12-19; ~65.5 GiB freed, 164 GiB free); оставлено studio/ 215M (notes 38 маркеров, session —
объединённый Edit, 30 сцен v3 exact merged Doob+ВОЛЕРУМ/BLOOD, NB sends disabled, --verify ok;
session sha 4773caac..., notes 82246dc4...), audiofiles 19G, record/journal/report; reclaim
prealloc-хвоста проверен — хвоста нет (mix-work/reclaim/REPORT.md); ~/concerts/_acceptance
почищен до 80K. КОНЦЕРТ НЕ ТРОГАТЬ (ни studio/, ни audiofiles/, ни record.json) без явной
просьбы владельца.

Прочитай сначала: docs/HANDOFF_NEXT_SESSION.md (этот файл), docs/HANDOFF_MIX_MASTERING.md §1,
§6.6, §7.7-§7.13, §7.24, §7.25, §7.26, §7.27, §11; docs/PLAN_STUDIO_LEVEL.md §4 (P3 статус и остаток), §4.5 (concert-prep),
§5.5 (P5), §3 (P2), §5 (P4), §1.5 (P0.5b); docs/EPIC9_GAPS.md §5.4s-§5.4z9, §5.6 и §5.5-§5.7;
docs/STUDIO_SPEC.md (1.31.0) §3.9-3.13, §12; docs/DEVELOPMENT.md §1; docs/MANUAL_TEST_C4.md;
docs/MANUAL_TEST_P4.md ([4-1], [4-2], [4-3b]); docs/USAGE_RU.md §10/§12/§17; docs/UX_FX_WINDOW.md §8.

Первая команда: P4-3c UI A/B (FR-AB-1..5: панель/переключатель/provenance/дельта/measuring-
состояния, i18n, manual checklist по HANDOFF §7.27 и PLAN_STUDIO_LEVEL §5; P4-3a/3b core
доставлено bf40b03 / d94d6c8) -> P4-4 (-13.5 LUFS/mastering UI/VST/docs) -> P5 -> P0.5b -> R ->
агент. Приёмка P4-1/P4-2/P4-3b — по MANUAL_TEST_P4.md ([4-1]/[4-2]/[4-3b]) на сборке из main
bf40b03+ или новой dmg; P4-3c (UI) ещё не входит — приёмка A/B только после P4-3c.
(установленная f52f156 не менялась; dmg 3335bcd6... 15 024 934 B, mtime 2026-12-21 18:37:34 MSK,
hdiutil verify VALID; binary 51fd6e04... 32 420 704 B, --version 0.1.3, installed; rollback
$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261221T151534Z/ = prior
5bec73a, binary f1a69853...). P2-2 review dedup доставлено 0c91e0c (follow-ups D4/D6/D10/D11/T7/
T8/m10/UI-тесты — §5.4z9). Полная приёмка владельцем установленной f52f156 (владелец 2026-12-22
бегло проверил, всё ок; полная приёмка по чек-листам — pending) по MANUAL_TEST_P2.md ([1a]–[1d],
§3b/§3c/§4a + [2-2a] API/тесты + [2-2c] API/тесты + [2-2b] API/тесты; [2-2d] — §4e, проверяется на сборке из main 4735bd4+ или новой dmg) + MANUAL_TEST_CONCERT_PREP.md (base + §3a + §6 hotfix),
MANUAL_TEST_C4.md (§3a), MANUAL_TEST_P1.md / MANUAL_TEST_C3.md, MANUAL_TEST_I18N.md,
MANUAL_TEST_FX_WINDOWS.md (не выдавать за принятое). Далее P4-4 -> P5 (стерео-спред/ширина +
внешние/свои плагины, ADR 0006) -> P0.5b -> R -> агент; P2-1e; фикс macOS-раннера (KeepAlive +
перерегистрация; CI disabled_manually) — после концерта отдельной строкой; открытые follow-up'ы
(P4-3b — §5.6/§7.27: storeMonitorLimiterState/loadMonitorLimiterState/ensureAudioDeviceOpen +
editor-хелперы, слабые cue/convert guard-тесты, close() при routingSavePending, опц. M2-кейс,
transport-guards, manual audio/click-free, Windows-ветка, stopAbForRender->Mix; P4-2 — §5.6/§7.26: isRegionExportCancelledError суффикс, UI-wiring тест MarkerListPanel::exportRegion,
пустой {error} в Main_ExportFailed, Windows-ветка installAtomically, ручная GUI-проверка; P4-1 — §5.6/§7.25: m2/m4/m6 закрыты в P4-2; dedup — §5.4z9/§7.24; P2-2d — §5.4z8/§7.24; P2-2b — §5.4z7/§7.23; P2-2c — §5.4z6; P2-2a — §5.4z5; P2-1d — §5.4z4; P2-1b — §5.4z3; P2-1c — §5.4z2; P2-1a — §5.4z;
hotfix setRoutingModel/submix под lock, reclaim size→size+1→size, Mac integration limit;
retake/collapse, concert-prep, P3-3/P3-4 UI) — отдельной строкой; кандидаты на
доп. очистку (concert-19-12-2026 11G, lissa-day-041226 1.8G, rap-061226-* ~1.2G) — только по
решению владельца; concert-2026-12-12 не трогать, concert-19-12-2026-full — не трогать.
Процесс и гейты: П0/P0.5/P1/P3 — прецедент: план → реализация профильными агентами → ревью
code-reviewer отдельным агентом (approve обязателен) → гейт 2 на Linux-105 (owner decision
2026-12-22: гейт = инкрементальная ASan-сборка (touch только изменённых файлов) + полный ctest
12/12; Release-сборки/полный Release-смоук сейчас не обязательны; Mac fast-set опционален/не
блокирует; гейт 2 может идти параллельно дельта-ревью финального коммита; независимые пакеты
P4/P5/P0.5b — параллельно в отдельных worktree; команды в HANDOFF §8, DEVELOPMENT.md §1) →
локальный смоук `scripts/local-macos-build.sh --test` (опционально) →
мерж с DCO (`git commit -s`) → docs-обновление (EPIC9_GAPS, HANDOFF, PLAN_STUDIO, USAGE,
MANUAL_TEST, README, STUDIO_SPEC при необходимости) → отчёт владельцу с sha/файлами/гейтами.
CI опционален (не гейт; один workflow_dispatch на кандидата — рекомендация, красный не блок;
не переоткрывать вопрос CI). Числа в доках — только из прогонов/файлов, с пометками
[прогон]/[отчёт]/[файл]/[gh]; секреты/токены/пути с логинами в доки не вставлять. Не пушить и не
ставить теги без явной команды. Не разрушать данные пользователя (концерт, бэкапы).
```
