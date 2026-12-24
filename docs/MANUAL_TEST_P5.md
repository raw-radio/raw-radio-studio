# Ручное тестирование P5: стерео-спред/ширина (Haas / doubler / widener), внешние/свои плагины и моно-проверка

Практический чек-лист ручной приёмки **пакета P5** (`PLAN_STUDIO_LEVEL.md` §5.5; требования —
[`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9.3 **FR-MM-17**, FR-MM-2/NG9, FR-MM-15; решение **D34**,
[`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md);
моно-проверка — [`MONO_CHECK.md`](MONO_CHECK.md); кандидаты плагинов — [`PLUGIN_SET.md`](PLUGIN_SET.md)).
Пакет **P5-0 (docs) — доставлен** (ADR 0006 Accepted, `MONO_CHECK.md`, этот чек-лист, статусы
в `PLAN_STUDIO_LEVEL.md` §5.5, `EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §7.32,
`STUDIO_SPEC.md` 1.35.0). **P5-3.1 mono-check measurement — доставлен merge `3f0acce`**
(`MONO_CHECK.md` синхронизирован; `STUDIO_SPEC.md` **1.36.0**; §7.33). **P5-1 on-site проверка —
выполнена на 105 и macOS-scan (2026-12-24)**, кандидаты не утверждены (редактор LV2 в GUI,
`ffmpeg ebur128`, LSP на macOS — pending). **P5-2 — локальный репозиторий
`raw-radio-studio-stereo` (`543f279`), сборка/тесты macOS** (remote/push/релиз — владелец,
Linux-сборка/CI — pending). Код студии P5-1/P5-2 не менял (ASan/ревью студии не требовались).
**Ручная приёмка `[5-1]`/`[5-2]`/`[5-3]` на новой сборке — pending у владельца** (новая dmg —
отдельным решением; установленная сборка — см. `HANDOFF_MIX_MASTERING.md` §1).

**Статус пакетов и разделов (2026-12-24):**

| Пакет | Содержание | Статус раздела |
|---|---|---|
| **P5-0** | docs: ADR 0006 (Accepted), `MONO_CHECK.md` (спецификация), скелет `MANUAL_TEST_P5.md`, статусы/ссылки в плане/эпике/handoff/спеке 1.35.0 | **доставлено docs-коммитом** (`docs: P5-0 — ADR 0006, mono-check spec and P5 manual skeleton`, локально/по `git log`), кода нет |
| **P5-1** | внешний плагин ширины/лимитер из курируемого набора (FR-MM-15/FR-MM-17): on-site проверка кандидатов `PLUGIN_SET.md` §4 (state ≤ 2 MiB, скан/загрузка, рендер, mono) | **on-site выполнена на 105 (2026-12-24)** — факты `PLUGIN_SET.md` §4 «On-site факты P5-1» (x42: TP ON −0.981 dBTP, state 459/460/455 B, `dpl:mono`, `monoSum` delta 0, reopen/recipe; LSP 1.2.38: `ovs=22, boost=0` −1.000 dBTP, state 2183 B; macOS — только скан). **Pending:** редактор LV2 в GUI, GUI-скан/вставка, `ffmpeg ebur128`, end-to-end −13.5 LUFS, LSP mac, приёмка `[5-1]` |
| **P5-2** | свой плагин (Haas / channel delay / doubler) — отдельный репозиторий `raw-radio-studio-stereo` (`543f279`, локальный; AGPLv3; JUCE 9.0.3 + CMake; VST3 + AU, LV2 не экспортируется; не бандлится, NFR-L-5) | **локальный репо + сборка/тесты macOS (16 cases / 119 329 assertions, `ctest` 1/1, VST3 ~9.9 MB + AU ~9.6 MB)**; **pending:** remote/push/релиз (владелец), Linux x86_64 сборка/CI, приёмка `[5-2]` |
| **P5-3.1** | моно-измерение (`--measure`/`measured`: `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`; движковый 2-канальный метр на свёрнутом моно, dual-mono; UI-контрола в v1 нет; NG9 — только движковый метр) | **доставлено merge `3f0acce`** (ветка `feat/p5-3-mono-check` от `main` `45054a5`: `51962f8` + `3284b4c`; 8 файлов, +362/−1; новый `src/studio/MonoSum.h`; ревью `approve with comments` на `3284b4c`; ASan на `3284b4c` 12/12 `527.53 s`, targeted 41/5 376; unit 272 / 193 325; `add_test=12`); **`[5-3]` раздел 4 — можно выполнять** (ручная приёмка pending у владельца) |
| **P5-3.4** | цепь трека/шины/мастер с widen-плагином, state в сцену/рецепт, руководство (`MIXING_GUIDE` §6.1 — гайд/примеры) | **pending** — раздел 5 (`[5-3]` интеграция) — заготовка |
| **P5-4** | приёмка/тесты/гейты: ревью `approve`, гейт 2 ASan `ctest` 12/12, hosting smoke (`add_test = 12` не растёт), ручной чек-лист, optional CI, dmg — отдельным решением владельца | **pending** — `[5-4]` заготовка |

> **Важно:** раздел 4 (`[5-3]` моно-проверка) относится к **доставленному** P5-3.1 (`3f0acce`)
> и может выполняться. Пункты `[5-1]`, `[5-2]`, интеграция `[5-3]` (раздел 5) и `[5-4]` —
> **заготовки** и **не являются принятыми требованиями/критериями приёмки**, пока пакет не
> доставлен; конкретные внешние плагины
> (`x42-limiter / dpl.lv2`, `LSP Limiter 1.2.38` — кандидаты `PLUGIN_SET.md` §4) **не утверждены**
> до on-site-проверки; имена/версии не выдумывать сверх проверенного.

Основа: `src/studio/MonoSum.h`, `src/studio/WavExport.{h,cpp}` (`WavFileMeasurements`, `measureFile`,
`measureFileControlled`, `te::LoudnessMeter`), `src/studio/RenderReport.{h,cpp}` (`measured`),
`src/main.cpp` (`--measure`), `PLUGIN_SET.md`, `MONO_CHECK.md`, `MIXING_GUIDE.md` §6.1,
`adr/0006-stereo-spread-and-own-plugins.md`, `PLAN_STUDIO_LEVEL.md` §5.5,
`HANDOFF_MIX_MASTERING.md` §7.32.

**Безопасность:** всё делать на **копиях** в `$TMPDIR/raw-radio-p5/`; оригиналы `~/concerts/*` и
релиз не трогать; существующие файлы в `studio/Renders/` — только копия. Плагины (внешние и свой)
студия **не бандлит** (NFR-L-5): установка — только пользователем в стандартные каталоги ОС
(VST3/AU/LV2). Бинарники плагинов в репозиторий не кладутся; `NOTICE`/`LICENSES`/`DEPENDENCIES`
студии не меняются.

```bash
W="${TMPDIR%/}/raw-radio-p5"; mkdir -p "$W"
cp -R ~/concerts/lissa-day-041226 "$W/lissa-p5"       # малая копия (4 моно-канала)
SETTINGS="$HOME/Library/Application Support/raw-radio-studio/raw-radio-studio.settings"
cp "$SETTINGS" "$W/settings.backup.xml"
```

**Что нужно для ручной проверки:** для P5-3.1 — сборка из `main` с `3f0acce` (или новая dmg —
решение владельца) и любой WAV (моно/стерео); для P5-1/P5-2/P5-3.4 (pending) — сборка из `main` с P5-кодом
(или новая dmg — решение владельца), копия сессии/концерта с треком/шиной/мастером, `jq`/`python3`
для `--measure`/`*.report.json`, установленный пользователем внешний или свой плагин ширины.

---

## 1. Документация P5-0 (docs-only, `[5-0]`)

- [ ] `[5-0]` **ADR 0006:** `docs/adr/0006-stereo-spread-and-own-plugins.md` существует, статус
      **Accepted**, ссылки на D34/FR-MM-17/NG9/FR-MM-2/NFR-L-5; строка `0006` в
      `docs/adr/README.md` — Accepted (планируемого ADR 0006 больше нет).
- [ ] `[5-0]` **MONO_CHECK:** `docs/MONO_CHECK.md` — контракт полей (`monoSumIntegratedLufs`,
      `monoSumTruePeakDb`, `deltaStereoMonoLu`), свёртка `0.5*(L+R)`, интерпретация (без
      авто-гейта), CLI/отчёт, UI-контрола нет, тесты/приёмка, NG9-обоснование.
- [ ] `[5-0]` **Статусы:** `PLAN_STUDIO_LEVEL.md` §5.5 (P5-0.2/P5-0.3 done, следующее —
      P5-3.1/P5-1), `EPIC9_GAPS.md` §5.6 (FR-MM-15/FR-MM-17/NG9: ADR 0006 accepted, MONO_CHECK
      ready; P5-1..4 pending), `HANDOFF_MIX_MASTERING.md` §7.32/§11, `STUDIO_SPEC.md` 1.35.0
      (delivery note P5-0 docs), `docs/README.md` — ссылки на `adr/0006`, `MONO_CHECK.md`,
      `MANUAL_TEST_P5.md`.
- [ ] `[5-0]` **Кода нет:** P5-0 — только `docs/`; `src/`, `tests/`, `CMakeLists.txt`,
      `NOTICE`/`LICENSES`/`DEPENDENCIES` не менялись.

## 2. Внешний плагин (P5-1) — `[5-1]` (on-site выполнено на 105 + macOS scan; кандидаты не утверждены)

> **On-site выполнено 2026-12-24 на 105 (scratch-`$HOME`, удалён; локальное studio-дерево не
> менялось) + macOS scan; см. факт-блок ниже и `PLUGIN_SET.md` §4 «On-site факты P5-1».**
> Кандидаты — только из [`PLUGIN_SET.md`](PLUGIN_SET.md) §4 (#1 x42-limiter / dpl.lv2 v0.7.3 —
> GPL-3.0, LV2; #2 LSP Limiter `lsp-plugins` 1.2.38 — LGPL-3.0, Linux офиц. архив; для категории
> ширины/FR-MM-17 — свой плагин P5-2, §4.5). Бинарники не бандлятся (NFR-L-5). **Кандидаты не
> утверждены** — раздел приёмки owner-pending.

**Факт-блок P5-1 (on-site, 2026-12-24):**
- **105:** `HOSTED_FORMATS LV2, VST3`, `outOfProcess=1`; скан `completed found=447 warnings=0`.
  Identity: `Robin Gareus | x42-dpl - Digital Peak Limiter Stereo | LV2` (URI
  `http://gareus.org/oss/lv2/dpl#stereo`, version `1548.0`, 2in/2out; Mono — `.../dpl#mono`,
  1in/1out); `LSP LV2 | LSP Limiter Stereo | LV2` (`http://lsp-plug.in/plugins/lv2/limiter_stereo`,
  apt 1.2.14 → version `0.18`, 29 params; Mono — `.../limiter_mono`).
- **x42-dpl v0.7.3 (apt `x42-plugins 20230915+ds-1build2`):** мастер-цепь (`insertMasterPlugin`,
  state `setMasterPluginState`), рендер `WavExport` plain, замер `measureFile`; синтетика
  48k/24bit, sine 12 кГц фаза 45°, амплитуда 0.9 (source TP −0.823 dBTP; с track gain +6 дБ
  hot baseline TP +3.103 / LUFS 6.362): threshold −1 **TP OFF** → TP +2.103 / LUFS 5.362;
  threshold −1 **TP ON** → TP **−0.981** / LUFS 2.351; threshold −3 TP ON → TP **−2.981** /
  LUFS 0.351; recipe re-apply → идентично. `monoSum` на stereo-рендере (L=R): `monoSumIntegratedLufs
  == integratedLufs`, `monoSumTruePeakDb == truePeakDb`, `deltaStereoMonoLu = 0.000`. `dpl:mono`
  на моно-клипе: 1in/1out, state 455 B, рендер TP −0.981 / LUFS 2.351 / SP −4.011 (track gain
  ставить до плагина/в самом плагине — external plugin на треке стоит до `volume`).
- **State/round-trip (x42):** base **459 B**, recipe JSON 1133 B, `masterPlugins[0].state` b64 612
  → decoded 459 B; threshold −3 — 460 B; `dpl:mono` 455 B — всё ≪ 2 MiB. Reopen
  `.tracktionedit` (`masterPlugins=1, missing=0, enabled=1`) и apply recipe на новой сессии →
  рендер идентичен.
- **LSP 1.2.38 (офиц. GitHub `lsp-plugins-1.2.38-Linux-x86_64.7z`, 39 013 963 B, sha256
  `ec42b59eae3fb5c8794c4fcc4ffbc3470e61cfa438f1988b71ace350ff1c0f1d`):** распакован только
  `LV2/lsp-plugins.lv2` в изолированный `$HOME/.lv2`; скан `found=470` (рядом с apt —
  duplicate-URI warning `Reloading plugin`); Limiter Stereo version `0.39`, **35 params**
  (`Oversampling` scalePoint 21 True Peak/16 bit, 22 True Peak/24 bit); state base **2183 B**
  (edited 2190/2191), recipe JSON 3409 B, b64 2912 → 2183 B; reopen/restore ок. Рендер
  (threshold `th=0.891251`=−1 дБ, `alr=0`, `boost=0`, lookahead 5 мс): `ovs=0` → LUFS 5.152,
  TP **+2.010**, SP −1.000; `ovs=22` (True Peak/24 bit) → LUFS 1.746, TP **−1.000 dBTP**, SP
  −4.010. **Важно:** при `boost=1` (дефолт) ceiling смещается к 0 dBFS (`th=−1, boost=1` → TP
  0.000) — для проверки `boost=0`; мануал предупреждает о возможном превышении threshold.
  **Ограничение:** apt 1.2.14 (без True Peak) + user 1.2.38 одновременно → duplicate-URI
  warnings; ставить 1.2.38 **вместо** apt. macOS-сборка LSP не проверялась.
- **macOS (только скан):** офиц. `x42-limiter-v0.7.3.pkg` (4.0 MB) распакован `pkgutil --expand`;
  `dpl.dylib` universal x86_64+arm64; временно в `~/Library/Audio/Plug-Ins/LV2/dpl.lv2` (после
  теста удалён; каталог LV2 восстановлен) → `--list-plugins` видит `Robin Gareus | x42-dpl -
  Digital Peak Limiter Mono/Stereo | LV2` (44 плагина, без dpl 42); в stderr шум JUCE/lilv
  (`Reloading plugin`, `attempt to map invalid URI …dpl.lv2`) — плагины в списке.
- **Pending/риски:** редактор LV2/GUI-вставка/скан в GUI; `ffmpeg ebur128` cross-check (на 105
  ffmpeg отсутствует — использован движковый `measureFile`); end-to-end −13.5 LUFS с внешним
  лимитером (проверен ceiling); LoudMax owner-only; LSP mac; in-process хостинг (D23); live
  audio-callback не тестировался. **ASan/ревью студии не требовались:** P5-1 — код студии не
  менялся (on-site на 105 + сканы; scratch удалён).

- [ ] `[5-1]` **Установка пользователем:** плагин(-ы) поставлены из официального источника/
      пакетного менеджера в стандартные каталоги ОС; в репозиторий/установщик студии бинарники
      не попали (проверить отсутствие в `NOTICE`/`LICENSES`/`DEPENDENCIES`/dmg). **On-site:**
      x42-dpl ставился из apt/офиц. pkg (macOS — временно в `~/Library/Audio/Plug-Ins/LV2/`,
      удалён), LSP 1.2.38 — в изолированный `$HOME/.lv2` (scratch удалён); в репо студии ничего
      не попало.
- [ ] `[5-1]` **Скан/список:** скан в студии (out-of-process) и `--list-plugins` видят плагин;
      identity (`vendor | name | format`), повторный скан идемпотентен, хост не падает.
      **On-site (105):** `HOSTED_FORMATS LV2, VST3`, `outOfProcess=1`, скан
      `completed found=447 warnings=0`; identity см. факт-блок; macOS — `--list-plugins` видит
      dpl (шум lilv в stderr). **Pending:** скан в GUI.
- [ ] `[5-1]` **Вставка на источник:** плагин вставляется и работает на **треке** (в т.ч.
      моно-трек), **шине/return** и **мастере** (цепь мастера, лимит 16); FX-окно/редактор
      открывается (для LV2 — редактор CocoaUI/GTK, если применимо). **On-site:** мастер-цепь
      (x42, LSP) — headless-путь (`insertMasterPlugin`/`setMasterPluginState`) ок; трек/шина —
      существующим хостом; **pending:** GUI-вставка/FX-окно и редактор LV2 (X11UI/CocoaUI).
- [ ] `[5-1]` **State в сцену/рецепт:** state плагина после вставки и правок сохраняется в
      сцену/рецепт, размер `state` (base64) **≤ 2 MiB**; reopen/применение сцены восстанавливают
      состояние; лимит не нарушен. **On-site:** x42 base 459/460 B (`dpl:mono` 455 B), рецепт
      1133 B; LSP base 2183 B (edited 2190/2191), рецепт 3409 B; reopen + apply recipe →
      идентичный рендер; **pending:** сцена v2/v3 в GUI.
- [ ] `[5-1]` **`--verify`:** `--verify` на сессии с плагином (трек/шина/мастер) зелёный;
      multi-clip/remap не ломается; split+clip на концертной сессии **не обещается** (не
      требовать). **Pending manual.**
- [ ] `[5-1]` **Рендер:** офлайн-рендер (session/region; при наличии — с mastering-целями)
      учитывает плагин; для лимитера-кандидата — проверить цель −13.5 LUFS / TP ≤ −1.0 dBTP
      перекрёстно `ffmpeg ebur128` (для плагина ширины — просто рендер и замер). **On-site:**
      ceiling проверен движковым `measureFile` (x42 TP ON −0.981 dBTP при threshold −1; LSP
      `ovs=22, boost=0` −1.000 dBTP); **pending:** `ffmpeg ebur128` (нет ffmpeg на 105) и
      end-to-end −13.5 LUFS с внешним лимитером.
- [ ] `[5-1]` **Автоматизация в лейне:** параметры плагина (если automatable) видны в
      P2-2 UI (`FX ▾`/лейн/FX ParamRow), write-on-move работает по существующим правилам
      (master — read-only по P2-2d); пер-секционное применение — через автоматизацию/clip-edits,
      не новый механизм. **Pending manual.**
- [ ] `[5-1]` **Моно-совместимость:** для плагина ширины — `--measure` (см. `[5-3]`) и ручная
      моно-прослушка: моно-сумма не схлопывается/не гребешит (приемлемый `deltaStereoMonoLu`).
      Результат и вердикт кандидата — в `PLUGIN_SET.md` §4 с датой/платформой/версией. **On-site:**
      `dpl:mono` 1in/1out; `monoSum` delta 0.000 на L=R; **pending:** widen-плагин (P5-2) и вердикт
      владельца.

## 3. Свой плагин (P5-2) — `[5-2]` (локальный репо `raw-radio-studio-stereo`; сборка/тесты macOS — done; remote/linux — pending)

> **Статус 2026-12-24:** отдельный локальный git-репозиторий
> `/Users/mac/projects/raw_radio/raw-radio-studio-stereo` (ветка `main`, коммит **`543f279`**,
> DCO, 23 файла; remote/push/тег не создавались — за владельцем, имя-дефолт
> `raw-radio/raw-radio-studio-stereo`). Лицензия AGPLv3, JUCE 9.0.3 pinned (gitlink
> `third_party/JUCE` `be29c81492b6151c8ea8d14c840e1311963b3a83`), CMake ≥ 3.22, C++20; таргеты
> `RawRadioStereoSpread`, `_VST3`, `_AU` (Apple), `rrs_stereo_tests`; **VST3 + AU (macOS), LV2 не
> экспортируется**; **не бандлится** (NFR-L-5); хостится студией как сторонний. `NOTICE`/
> `LICENSES`/`DEPENDENCIES` студии не изменены; `raw-radio-studio`/`~/concerts` не затронуты.
> **Код студии P5-2 не менял — ASan/ревью студии не требовались.**

**Факт-блок P5-2 (macOS arm64, AppleClang 21, Ninja, `--parallel 2`; JUCE через sibling
fallback `../raw-radio-studio/third_party/JUCE` или `-DRRS_JUCE_DIR`):**
- `rrs_stereo_tests` **16 cases / 119 329 assertions passed**, `ctest` **1/1**; собраны
  `RAW Radio Stereo Spread.vst3` (~9.9 MB) и `RAW Radio Stereo Spread.component` (AU, `auval` id
  `aufx/Rrst/Rraw`, ~9.6 MB); ad-hoc подпись, не notarized.
- **Параметры (stable IDs):** `width` 0…2 default 1 (side gain; 0=моно, 1=unity, 2=+6 дБ);
  `delay` 0…30 мс default 0 (Haas/doubler только на side, fractional); `decay` 0…0.95 default 0
  (feedback side-линии, delayed×`(1-decay)` — bounded); `mono_compatibility` 0…1 default 0 (при
  1: `width>1` клампится к 1 + side HPF до 120 Гц); `mix` 0…1 default 1 (dry/wet только side);
  `low_cut` 0…500 Гц default 0 (1-полюсный side HPF; итог `max(low_cut, 120*mono)`); `bypass`.
  **Mono-safe:** `M` неизменен, `L'=M+S'`, `R'=M-S'`, `0.5*(L'+R')==M`; bypass/`mix=0`/дефолтная
  статика — bit-exact; `width=0` → моно по центру; моно-вход — pass-through.
- **Тесты покрывают:** ID/диапазоны/дефолты, state round-trip + мусор/oversize >2 MiB,
  bypass/`mix=0`/unity bit-exact, `width=0`, mono-sum (Δ<0.05 дБ), clamp/low-cut/delay/bounded
  decay/mix/NaN/mono/extra channels/детерминизм/reset, `processBlock` + host bypass.
- **Риски:** `delay`/`decay`/`low_cut` без crossfade на границе блока (меняются на блок;
  сглаживаются `width`/`mix`/`mono_compatibility` ~20 мс); `decay` — нормированный
  side-feedback (не классическое эхо); `mono_compatibility` влияет на эффективную частоту HPF
  без сглаживания коэффициента; ручная проверка в хосте/`raw-radio-studio` — P5-4/приёмка.
- **Pending:** remote/push/релиз — владелец; Linux x86_64 сборка и CI — не запускались;
  `third_party/JUCE` — gitlink без рабочей копии (на чистом клоне `git submodule update --init`
  или `-DRRS_JUCE_DIR`); приёмка `[5-2]`; `PLUGIN_SET.md` §4.2/§4.5 — после утверждения.

- [ ] `[5-2]` **Репозиторий/лицензия:** отдельный репозиторий с AGPLv3 и своим NOTICE;
      `NOTICE`/`LICENSES`/`DEPENDENCIES` студии не изменены; в установщик/dmg студии плагин не
      входит. **Сделано локально (`543f279`, AGPLv3, NOTICE, DEPENDENCIES, LICENSES/JUCE+doctest);
      remote/push/тег — pending у владельца.**
- [ ] `[5-2]` **Установка пользователем:** собранный плагин установлен в стандартные каталоги ОС
      (VST3/AU); студия видит его через обычный скан/`--list-plugins`. **Pending manual** (сборка
      VST3/AU — есть; установка в `~/Library/Audio/Plug-Ins/{VST3,Components}` и скан в студии —
      вручную).
- [ ] `[5-2]` **Вставка на источник:** трек (в т.ч. моно), шина/return, мастер — работает, как
      любой сторонний плагин; параметры (`width`, `delay`, `decay`, `mono_compatibility`, `mix`,
      `low_cut`) доступны в UI плагина/студии; stable parameter IDs (автоматизация переживает
      reopen). **Pending manual.**
- [ ] `[5-2]` **Mono-safe by design:** параметры по умолчанию и крайние значения не схлопывают
      моно-сумму; `--measure` показывает приемлемый `deltaStereoMonoLu`; ручная моно-прослушка
      ok; state round-trip (reopen/сцена) ≤ 2 MiB. **Unit-тесты плагина — 16/119 329 (mono-sum
      Δ<0.05 дБ, state round-trip/oversize, bit-exact); `--measure` в студии — pending manual.**
- [ ] `[5-2]` **Свои unit-тесты плагина:** DSP, параметры, моно-проверка — в репозитории плагина
      (свой CI/гейты; здесь только фиксация результата). **macOS: `rrs_stereo_tests` 16/119 329,
      `ctest` 1/1; CI не настроен.**
- [ ] `[5-2]` **Совместимость форматов:** VST3 на macOS arm64 и Linux x86_64, AU на macOS;
      LV2 не заявлен (вне v1). **macOS arm64 VST3 + AU собраны; Linux x86_64 — не собиралась.**

## 4. Моно-проверка (P5-3.1) — `[5-3]` (доставлено `3f0acce`; контракт — `MONO_CHECK.md`)

> **P5-3.1 доставлен merge `3f0acce`** (FR-MM-17, NG9) — раздел **можно выполнять**; контракт —
> [`MONO_CHECK.md`](MONO_CHECK.md) (синхронизирован по итогам ревью: измерение идёт на
> **2-канальном** движковом метре — свёрнутое моно `0.5*(L+R)` **дублируется в L и R**
> (dual-mono), а не подаётся одним каналом). UI-контрола/кнопки в v1 **нет** (решение (c)):
> только `--measure`/отчёт + ручное прослушивание. Пользовательского `--help` по полям нет
> (только шапка-комментарий `src/main.cpp`); поля описаны в `MONO_CHECK.md` §5,
> `USAGE_RU.md`/`USAGE.md`.

**Факт-блок P5-3.1 (2026-12-24, `3f0acce`):**
- Ветка `feat/p5-3-mono-check` от `main` `45054a5` (P5-0 docs): `51962f8`
  (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) + `3284b4c`
  (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`) → **merge `3f0acce`**
  (`--no-ff --signoff`; **8 файлов, +362/−1**; новый `src/studio/MonoSum.h`).
- Ревью `code-reviewer`: **`approve with comments`** на `3284b4c` (блокеров/мажоров нет): F1 —
  док-рассинхрон `MONO_CHECK.md` §2/§3/§4/§5/§7 (описывал 1-канальный метр, код — 2-канальный
  dual-mono) → закрыт этим docs-коммитом; m1 — нет автотеста CLI `--measure` (ручная проверка
  ок); m2 — `monoBuffer` аллоцируется и для моно-файла (безвредно, follow-up).
- **ASan-гейт на `3284b4c` (105, инкрементально):** сборка `1 366 s`, `ctest` **12/12**,
  **`527.53 s`** (integration `473.45 s`, unit `7.43 s`); targeted ASan `mono check:*`,
  `mastering render*`, `WavExport*`, `render report*`, `region export*`, `stems export*`,
  `A/B reference:*` — **41/5 376**.
- Числа (Release, 105): unit **272 / 193 325** (Mac 272 / 193 312); targeted 41 cases
  (5 374 assertions); Mac fast-set 3/3; `--i18n` OK; `add_test=12`; регресс — существующие
  тесты не ослаблены.
- **Что вошло:** `MonoSum.h` (pure inline: `foldGain = 0.5f`, `foldSample`, `foldStereoToMono`,
  `computeDeltaStereoMonoLu` — неконечное → 0); `WavExport::Measurements` + `--measure` JSON +
  `.report.json` `measured` — аддитивные `monoSumIntegratedLufs`, `monoSumTruePeakDb`,
  `deltaStereoMonoLu`; `measureFileControlled` — один потоковый проход (`blockSize = 16384`),
  второй **2-канальный** `te::LoudnessMeter` на свёрнутом моно, дублированном в L/R (dual-mono;
  BS.1770 суммирует каналы как у стерео-файла); моно-файл — второй метр не нужен, поля
  копируются, `delta = 0`; `>2` каналов — сворачиваются только первые L/R; NG9 — только
  движковый метр. Тесты: unit `mono check: fold-down arithmetic and stereo/mono delta` (17),
  `render report:*` (81); integration `mono check: engine meter on folded mono and delta
  contract` (реальные WAV), `mastering render:*` расширен.
- **Фактические значения** (48 кГц/24 бит, 1.5 с, амплитуда 0.5; движковый метр): correlated
  `L=R` (440 Гц) → `delta = 0.0`, `monoSumIntegratedLufs = −6.7036` (= `integratedLufs`),
  `monoSumTruePeakDb = −6.0206` (= TP); wide (L 440 / R 660) → `delta = −3.0104`, `monoSum =
  −9.6367` (стерео `−6.6263`), TP `−6.439`; anti-phase (`L=−R`) → `monoSum = −100` (floor),
  `monoSumTruePeakDb = −100`, `delta = −93.2964`; моно-файл → поля = существующим, `delta = 0.0`;
  hard-panned/односторонний стерео → `delta ≈ −3.01 LU`; тишина → `−100/−100`, `delta = 0`;
  4 канала → `monoSum` не зависит от ch3/ch4; отсутствующий файл → invalid (как раньше).

**Ограничения/интерпретация (важно при проверке):**
- **Нет UI-контрола** (v1): только CLI/отчёт + ручное прослушивание.
- **`delta ≈ −3 LU` уже бывает без фазы:** широкое/некоррелированное стерео и **hard-panned**
  (сигнал только в одном канале) дают `delta ≈ −3.01 LU` — не путать с коллапсом; коллапс — это
  десятки LU (антифаза → floor).
- **`>2` каналов:** в моно-сумму идут только первые L/R; при этом стерео-`integratedLufs` для
  такого файла считает все каналы (в рендерах студии >2 каналов не встречается).
- **Абсолютные LUFS моно-файла и dual-mono не сравнивать напрямую** (~3 LU разницы между
  1-канальным и dual-mono чтением одного сигнала); `monoSumIntegratedLufs` моно-файла =
  `integratedLufs`.
- **Windows-ветка** в этой задаче не собиралась/не проверялась (как и раньше).
- **Follow-up'ы (не блокеры):** m1 — автотест/смоук CLI `--measure`; m2 — не аллоцировать
  `monoBuffer` для моно-файла; P5-1 on-site; P5-2 свой плагин; P5-3.4 гайд/примеры.

- [ ] `[5-3]` **Поля `--measure`:** `--measure <stereo.wav>` печатает JSON с существующими
      полями + `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`; существующие
      поля/exit codes не изменились; `delta = monoSumIntegratedLufs − integratedLufs` (проверить
      на стерео-рендере; при `--measure` невалидного/отсутствующего файла — по-прежнему `error:`
      в stderr, exit 1, JSON не печатается).
- [ ] `[5-3]` **Поля отчёта:** `<name>.report.json` → `measured` содержит те же три поля; `ok`,
      `measured.integratedLufs/truePeakDb/samplePeakDb`, `targets`, `masterChain`, `selection`
      — как раньше; при ошибке замера — `ok:false`, `measured:null`, `measureError` (новых
      ключей нет).
- [ ] `[5-3]` **Correlated / моно-файл:** `--measure <mono.wav>` → `monoSumIntegratedLufs ==
      integratedLufs`, `monoSumTruePeakDb == truePeakDb`, `deltaStereoMonoLu == 0`; для
      стерео-файла с `L=R` (или рендера моно-сигнала в стерео) → `delta ≈ 0`, TP моно-суммы ≈
      `truePeakDb`.
- [ ] `[5-3]` **Wide / anti-phase (ориентиры):** синтетика или widen-плагин: широкое
      некоррелированное стерео → `delta ≈ −3 LU`; антифаза (или сильный Haas-«фазовый» плагин)
      → `monoSumIntegratedLufs` падает к floor (`−100`) и `delta` — десятки LU (коллапс).
- [ ] `[5-3]` **Дельта на плагине ширины / hard-pan:** рендер (или трек/мастер с widen-плагином
      из `[5-1]`/`[5-2]` — свой `raw-radio-studio-stereo` с `width`/`delay`/`decay`/
      `mono_compatibility`/`mix`/`low_cut`) → `--measure`: сравнить `deltaStereoMonoLu` и TP
      моно-суммы со стерео; при падении LUFS-I/росте TP (ориентир ≈ −1…−2 LU и хуже, если это
      не объясняется панорамой) — уменьшить width/delay / mono-compat; `hard-panned` стерео даёт
      `≈ −3.01 LU` само по себе — воспринимать как ориентир, а не приговор; порог — ориентир, **не
      авто-гейт**. **Факт on-site (x42-dpl, L=R):** `monoSumIntegratedLufs == integratedLufs`,
      `monoSumTruePeakDb == truePeakDb`, `deltaStereoMonoLu = 0.000` — схлопывания нет.
- [ ] `[5-3]` **Свёртка (справочно, автотесты):** канон `mono = 0.5*(L+R)` (среднее),
      дублирование в L/R перед 2-канальным метром; юнит/интеграционные тесты зелёные (см.
      факт-блок).
- [ ] `[5-3]` **Ручная моно-прослушка:** в DAW/мониторе переключить в моно (моно-переключатель
      DAW / pan в центр / fold-down L+R), прослушать в наушниках: нет гребёнки/исчезновения
      сигнала; ширина не применена к низам/бочке (см. «как не делать»).
- [ ] `[5-3]` **«Как не делать»** (из `MIXING_GUIDE.md` §6.1): Haas без моно-проверки; ширина на
      низах/бочке; фиксированная задержка без проверки гребенчатой фильтрации; шина-wet без
      контроля суммы — проверить, что руководство/чек-лист это объясняют.
- [ ] `[5-3]` **UI-контрола нет (ожидаемо):** в приложении нет кнопки «Mono check»/моно-тумблера
      монитора (решение (c)); новых i18n-ключей в P5-3.1 нет (0 ключей) — убедиться, что это
      так, и не считать отсутствие багом.

## 5. Интеграция в микс-флоу (P5-3.2/P5-3.4) — гайд обновлён (§6.1), интеграционная приёмка pending

- [ ] `[5-3]` **Цепь трека / шины / мастера:** widen-плагин (внешний или свой) вставляется на
      трек (вкл. моно), return-шину и мастер; bypass/сцены v3 exact не ломаются.
- [ ] `[5-3]` **Сцены/рецепт:** state плагина сохраняется в сцене v2/v3 и рецепте (≤ 2 MiB),
      применяется; существующие сцены не переписываются; устаревшие/новые сборки — по
      существующей политике версий.
- [x] `[5-3]` **Руководство:** `MIXING_GUIDE.md` §6.1 обновлён (внешний/свой плагин, параметры
      `width`/`delay`/`decay`/`mono_compatibility`/`mix`/`low_cut`, моно-проверка через
      `--measure` поля, примеры применения — трек/инструмент, группа/шина, return, мастер;
      «как не делать»; x42/LSP on-site рекомендации) — **docs (2026-12-24)**; интеграционная
      приёмка P5-3.4 в студии — pending.

## 6. Приёмка и сборка (P5-4) — `[5-4]` (заготовка; pending)

- [ ] `[5-4]` **Гейты:** ревью `code-reviewer` `approve`; гейт 2 — ASan `ctest` 12/12 на
      Linux-105; локальный смоук (`scripts/local-macos-build.sh --test`); `--i18n` OK;
      `grep -c add_test CMakeLists.txt` = **12** (не растёт); optional CI на кандидате.
- [ ] `[5-4]` **Hosting smoke в студии:** скан/загрузка/state round-trip в сцену v3, bypass/
      exact-сцены не ломаются; регресс `--verify`/рендера с плагином на треке/шине/мастере.
- [ ] `[5-4]` **Установка/сборка:** dmg/установка новой сборки — отдельным решением владельца;
      установленная сборка не подменяется молча; sha256/дата — в handoff после приёмки.
- [ ] `[5-4]` **Итог приёмки:** заполненные `[5-1]`–`[5-3]`, вердикты кандидатов в
      `PLUGIN_SET.md` §4, обновлённые статусы P5 в `PLAN_STUDIO_LEVEL.md` §5.5,
      `EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §7.32/§11.

## 7. Автотесты (справочно; P5-3.1 доставлен `3f0acce`)

```bash
scripts/local-macos-build.sh --test              # fast-set (Mac-смоук)
python3 tools/check_ui_ascii.py src --i18n       # ui-ascii: OK / ui-i18n: OK
# канон: гейт ASan на 105 — ctest 12/12 (Linux-бокс)
# unit/integration моно-проверки: tests/test_studio.cpp, tests/test_integration.cpp
```
