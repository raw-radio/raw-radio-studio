# PLUGIN_SET — курируемый бесплатный набор плагинов (FR-MM-15)

> **Статус (2026-12-24, on-site P5-1): каркас + кандидаты + on-site замеры на 105; кандидаты
> НЕ утверждены** (остаются pending: редактор LV2 в GUI, `ffmpeg ebur128` cross-check — на 105
> ffmpeg отсутствует, end-to-end −13.5 LUFS с внешним лимитером, LSP на macOS, GUI-скан/вставка,
> live audio-callback; хостинг in-process, D23). On-site identity и замеры — на 105 (Ubuntu 24.04,
> свежий scratch-`$HOME`, 2026-12-24; scratch удалён, локальное studio-дерево не менялось):
> `--list-plugins`/`--PluginScan` → `HOSTED_FORMATS LV2, VST3`, `outOfProcess=1`; скан
> `completed found=447 warnings=0`; identity: `Robin Gareus | x42-dpl - Digital Peak Limiter
> Stereo | LV2` (`http://gareus.org/oss/lv2/dpl#stereo`, version `1548.0`, 2in/2out; Mono —
> `.../dpl#mono`, 1in/1out) и `LSP LV2 | LSP Limiter Stereo | LV2`
> (`http://lsp-plug.in/plugins/lv2/limiter_stereo`, apt 1.2.14 → version `0.18`, 29 params;
> Mono — `.../limiter_mono`). Рендер-замеры/state/round-trip/`monoSum` — §4.1; macOS — только
> скан (`--list-plugins` видит dpl, хостинг/state/рендер/редактор на macOS — pending manual).
> Бинарники плагинов **не бандлятся** (NFR-L-5). Свой плагин P5-2 — отдельный локальный репо
> `raw-radio-studio-stereo` (§4.5). Имена/версии ниже — из официальных доков/пакетов и
> подтверждённых on-site фактов, не из догадок; что не проверено на месте — помечено.

## 1. Цели

- **FR-MM-15** ([`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9.3): курируемый бесплатный набор плагинов с
  инструкцией установки и проверкой сканирования. Набор покрывает задачи сведения/мастеринга,
  которым нужен плагин (в т.ч. brickwall-лимитер для пути к −13.5 LUFS, см. §6) и расширенная
  категория **стерео-спред/ширина** (Haas / doubler / widener, **FR-MM-17**, P5).
- **NG9 / D34 / FR-MM-2:** своего DSP в ядре студии нет; собственные плагины (если появятся) —
  отдельные плагин-проекты (свой репозиторий/лицензия), хостятся как сторонние.
- **NFR-L-5:** **бинарники плагинов не бандлятся** — ни в установщик/dmg/AppImage, ни в
  репозиторий. Пользователь устанавливает их сам; студия только подсказывает и проверяет.

## 2. Критерии допуска

Кандидат попадает в «проверенные» только если выполнены **все** пункты:

| Критерий | Требование |
|---|---|
| Лицензия | open-source / free-software (GPL/LGPL/MIT/BSD и т.п., явная лицензия в репозитории/дистрибутиве); для проприетарных «freeware» — только если явно разрешена безвозмездная установка пользователем и нет запрета на документирование |
| Платформы/формат | **macOS arm64: VST3 или AU** (LV2 — по факту сборки); **Ubuntu 24.04 x86_64: VST3 или LV2**; **LV2 в студии включён по умолчанию** (`RAW_RADIO_STUDIO_ENABLE_LV2=ON`, отключается `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`); AU — только macOS; **VST3 всегда**; VST2 и CLAP студия не поддерживает |
| State | сериализованный state плагина **≤ 2 MiB** (лимит recipe/scene: `MixRecipe`/сцены хранят state в base64) |
| Моно-совместимость | плагин работает на моно-треке (или корректно определён как stereo-only с явным замечанием); для категории ширины (FR-MM-17) моно-сумма не должна схлопываться/гребёнчато фильтроваться |
| Установка | пользователь ставит сам из официального источника/пакетного менеджера; пути стандартные (VST3/AU/LV2), без ручного копирования в репозиторий |
| Хостинг | скан — **out-of-process**, хостинг — **in-process** (как все плагины студии; падение плагина может уронить хост) |

## 3. Процедура проверки кандидата

Выполнять на Linux-машине (Ubuntu 24.04 x86_64) и на macOS arm64; результаты фиксировать в §4
таблицей с датой и коммитом/версией студии.

1. **Лицензия** — найти лицензию в исходниках/дистрибутиве; зафиксировать тип и ссылку.
2. **Сборка/пакет** — есть ли готовый релиз под macOS arm64 и Ubuntu 24.04 (или как собрать);
   версия фиксируется по тегу/пакету.
3. **Формат** — открыть в студии (скан) и убедиться, что плагин виден как VST3/AU (macOS) или
   VST3/LV2 (Linux; LV2 включён по умолчанию, отключается `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`);
   VST2/CLAP не подходят.
4. **State** — после вставки плагина и правок сохранить сцену/рецепт и проверить размер
   `state` (base64) ≤ 2 MiB; перезагрузка проекта восстанавливает состояние.
5. **Моно** — вставить на моно-трек; для ширины — проверить моно-сумму (mute одного канала/моно-режим
   мониторинга): нет исчезновения/гребёнки.
6. **`--list-plugins`** — плагин появляется в выводе CLI-списка; скан не падает и не зависает.
7. **Скан** — полный скан плагинов в студии (в т.ч. out-of-process) завершается без креша хоста;
   повторный скан идемпотентен.
8. Записать вердикт в §4 (дата, платформа, результат, замечания/ограничения).

**On-site-проверки (P5-1 — частично выполнены 2026-12-24, см. §4 «On-site факты P5-1»;
остаётся pending):**
- `state` плагина после вставки и правок ≤ **2 MiB** — **измерено** (x42 base 459/460 B,
  `dpl:mono` 455 B, рецепт 1133 B; LSP 1.2.38 base 2183 B, рецепт 3409 B);
- скан и загрузка на Linux-105 — **выполнены** (`found=447 warnings=0`; `HOSTED_FORMATS LV2,
  VST3`, `outOfProcess=1`); на macOS — **только скан** (`--list-plugins` видит dpl);
  **pending:** редактор LV2 (CocoaUI/GTK) в GUI, GUI-вставка/скан в GUI;
- рендер с лимитером: ceiling проверен движковым `measureFile` (x42 TP ON −0.981 dBTP при
  threshold −1; LSP `ovs=22, boost=0` −1.000 dBTP); **pending:** `ffmpeg ebur128` cross-check
  (на 105 ffmpeg отсутствует), end-to-end −13.5 LUFS с внешним лимитером;
- моно-трек и state round-trip через reopen/сцену — **выполнены** (x42 `dpl:mono` 1in/1out,
  `deltaStereoMonoLu = 0.000` на L=R; reopen `.tracktionedit` + recipe → идентичный рендер).

## 4. Кандидаты (проверено по докам/пакетам; on-site — pending, P5-1)

> **Статус (2026-12-24, on-site P5-1): кандидаты НЕ утверждены** — сведения ниже собраны `scout`
> по официальным докам и пакетам; **on-site проверка выполнена на 105 (2026-12-24)**:
> identity/скан/state/рендер/моно/round-trip — §4.1 «On-site факты P5-1»; остаётся pending:
> редактор LV2 в GUI (headless не проверялся), `ffmpeg ebur128` cross-check (на 105 ffmpeg
> отсутствует; использован движковый `measureFile`), end-to-end −13.5 LUFS с внешним лимитером
> (проверен только ceiling лимитера), GUI-скан/вставка, live audio-callback, LSP на macOS.
> **On-site identity на 105 подтверждены** (2026-12-24: `--list-plugins` при пустом `$HOME` дал
> **449 строк**; скан с scratch-`$HOME` — `found=447 warnings=0`). Бинарники **не бандлятся** и в
> репозиторий не попадают (NFR-L-5): установка — только пользователем.

### 4.1 Brickwall / true-peak лимитер

| Кандидат | Лицензия | Формат / платформы | Факты (доки/пакеты) | On-site / вердикт |
|---|---|---|---|---|
| **#1 — x42-limiter / dpl.lv2 v0.7.3** (x42, Robin Gareus) | **GPL-3.0** | LV2 (моно+стерео), standalone; **macOS** офиц. pkg universal (arm64+x86_64) → `/Library/Audio/Plug-Ins/LV2/dpl.lv2`; **Linux** офиц. tar.gz x86_64 + apt `x42-plugins` | true-peak toggle (4× ключ), ceiling = threshold **−10…0 дБ** шаг 0.1 (default −1.0), release 1 мс…1 с, input gain, GR-метр; lookahead/attack не регулируются; latency 1.2 мс @48k | вердикт on-site (105, 2026-12-24): **работает как мастер-плагин** (мастер-цепь `insertMasterPlugin`, state `setMasterPluginState`, рендер `WavExport` plain, замер `measureFile`) — синтетика 48k/24bit, sine 12 кГц (фаза 45°, амплитуда 0.9; source TP −0.823 dBTP, с track gain +6 дБ hot baseline TP +3.103 / LUFS 6.362): threshold −1 **TP OFF** → TP +2.103 / LUFS 5.362; threshold −1 **TP ON** → TP **−0.981** / LUFS 2.351; threshold −3 **TP ON** → TP **−2.981** / LUFS 0.351; recipe re-apply → идентично; `dpl:mono` на моно-клипе (1in/1out, state 455 B) → TP −0.981 / LUFS 2.351 / SP −4.011; `monoSum` на stereo-рендере (L=R) — `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb == truePeakDb`, `deltaStereoMonoLu = 0.000` (схлопывания нет); state: base **459 B** (threshold −3 — 460 B), recipe JSON 1133 B, b64 612 → decoded 459 B; round-trip reopen `.tracktionedit` (`masterPlugins=1, missing=0, enabled=1`) + apply recipe — рендер идентичен; **pending:** редактор LV2 (CocoaUI/GTK) headless не проверялся, `ffmpeg ebur128`, macOS хостинг/рендер/редактор (на macOS проверен только скан), GUI-вставка |
| **#2 — LSP Limiter (`lsp-plugins` 1.2.38)** (Vladimir Sadovnikov) | **LGPL-3.0** | CLAP/LADSPA/LV2/VST2/VST3/standalone; **Linux** офиц. архив LV2+VST3; **macOS** — только сборка из исходников (`gmake config FEATURES="lv2 ui"`, платформа экспериментальная) | True Peak-режимы oversampling 16/24-bit появились с **1.2.24** — apt-версия **1.2.14** их **не имеет**; lookahead 0.1…20 мс, attack/release, 12 режимов, ALR, stereo link 0…100 %, моно/стерео/sidechain/multiband; мануал предупреждает: при некоторых настройках выход может превысить threshold | verdict on-site (105, 2026-12-24): **LSP 1.2.38 совместим** (офиц. GitHub `lsp-plugins-1.2.38-Linux-x86_64.7z`, **39 013 963 B**, sha256 `ec42b59eae3fb5c8794c4fcc4ffbc3470e61cfa438f1988b71ace350ff1c0f1d`; распакован только `LV2/lsp-plugins.lv2` в изолированный `$HOME/.lv2`, скан `found=470`, рядом с apt — duplicate-URI warning `Reloading plugin`): Limiter Stereo version **0.39**, **35 params** (`Oversampling` scalePoint 21 True Peak/16 bit, 22 True Peak/24 bit), state base **2183 B** (edited 2190/2191), recipe JSON 3409 B, b64 2912 → 2183 B (≪ 2 MiB), reopen/restore ок. Рендер (threshold `th=0.891251`=−1 дБ, `alr=0`, `boost=0`, lookahead 5 мс): `ovs=0` → LUFS 5.152, TP **+2.010**, SP −1.000 (sample-peak); `ovs=22` (True Peak/24 bit) → LUFS 1.746, TP **−1.000 dBTP**, SP −4.010. **Важно:** при `boost=1` (дефолт) ceiling смещается к 0 dBFS (`th=−1, boost=1` → TP 0.000) — для проверки ставить `boost=0`; мануал предупреждает о возможном превышении threshold. **Ограничение:** apt 1.2.14 (без True Peak) + user 1.2.38 одновременно → duplicate-URI warnings; ставить 1.2.38 **вместо** apt. **pending:** macOS-сборка LSP не проверялась, редактор LV2 в GUI, `ffmpeg ebur128`, end-to-end −13.5 LUFS |
| **LoudMax v1.47** (Thomas Mundt) | **closed freeware** (запрет распространения/модификации без разрешения) | macOS AU/VST3 universal (notarized); Linux — только LADSPA (студией не хостится) | look-ahead brickwall, thr + output, GR, auto-release, ISP true-peak; предупреждение автора: под −1.0 dBTP ставить output −1.2…−1.5 | **macOS-only, требует решения владельца**; не распространять, бинарники не в репо |
| **Apple AUPeakLimiter** (stock macOS AU) | системный (macOS) | AU (macOS) | текущий рабочий baseline (путь из `MIXING_GUIDE.md` §8.3/§11): sample-peak, ceiling фиксирован **0 dBFS**, Pre-Gain/attack/release/limiting amount; TP не гарантирует (замер +0.057 dBTP при Pre-Gain +20 дБ) | baseline; не brickwall/TP |

**On-site факты P5-1 (2026-12-24; 105 — свежий scratch-`$HOME`, затем удалён; локальное
studio-дерево не менялось; macOS-каталог LV2 восстановлен после теста):**

- **105:** `HOSTED_FORMATS LV2, VST3`, `outOfProcess=1`; скан `completed found=447 warnings=0`.
  x42-dpl v0.7.3 — apt `x42-plugins 20230915+ds-1build2`; URI `http://gareus.org/oss/lv2/dpl#stereo`
  (Mono — `.../dpl#mono`, 1in/1out), version `1548.0` (ttl minor 1548), 2in/2out. LSP 1.2.38 —
  см. строку #2 (официальный архив, `ovs=22`, `boost=0`); apt 1.2.14 → version `0.18`, 29 params
  (без True Peak-режимов).
- **Моно-сумма / state (x42):** см. строку #1 (`delta = 0.000` на L=R; base 459 B; round-trip
  reopen + recipe → идентичный рендер). `dpl:mono` — 1in/1out, state 455 B; track gain ставить
  до плагина/в самом плагине (external plugin на треке стоит до `volume`).
- **macOS (только скан):** официальный `x42-limiter-v0.7.3.pkg` (4.0 MB) распакован
  `pkgutil --expand`; `dpl.dylib` — universal x86_64+arm64; временно в
  `~/Library/Audio/Plug-Ins/LV2/dpl.lv2` (после теста удалён) → `--list-plugins` видит
  `Robin Gareus | x42-dpl - Digital Peak Limiter Mono/Stereo | LV2` (44 плагина, без dpl — 42);
  в stderr шум JUCE/lilv (`Reloading plugin`, `attempt to map invalid URI …dpl.lv2`) — плагины в
  списке. **Хостинг/state/рендер/редактор на macOS — pending manual.**
- **Pending/риски (P5-1):** редактор LV2 (X11UI/CocoaUI) и GUI-вставка/скан в GUI; `ffmpeg
  ebur128` cross-check (на 105 ffmpeg отсутствует — использован движковый `measureFile`);
  end-to-end −13.5 LUFS с внешним лимитером (проверен только ceiling лимитера); LSP на macOS;
  in-process хостинг (D23); live audio-callback не тестировался; LoudMax — owner-only, без
  изменений.

**Отклонены (с причиной):** Calf Limiter (EOL, нет macOS, sample-peak); MDA Limiter (не
brickwall); TDR Nova (dynamic EQ, не лимитер; категория EQ); D16 Frontier (нет Linux, регистрация);
Kilohearts Limiter (нет Linux, нет TP); Melda MFreeFXBundle (нет лимитера); ReaPlugs (Windows
VST2); Airwindows (клипперы, VST2/no VST3); calfNXT (Linux-only VST3 + сборка); zam-plugins
(GPL-2.0-only несовместима с AGPLv3 при бандле; нет macOS сборок); zita-dpl1 (standalone, не
плагин).

### 4.2 Стерео-спред/ширина (FR-MM-17)

Кандидаты из курируемого набора **не выбраны** (research по категории отдельно; LV-каталог на
105 — для проверки существующих LV2, но arm64/macOS и моно-сумма не проверены) — TBD до
on-site-проверки (P5-1). **Свой плагин для категории реализован отдельным локальным
репозиторием — §4.5 (P5-2, `543f279`).** Правила — [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)
(внешние через существующий хост; свой плагин — отдельный репозиторий, не бандлится,
NFR-L-5); моно-проверка кандидата/плагина — измерением по [`MONO_CHECK.md`](MONO_CHECK.md)
(`--measure`: `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`; P5-3.1, код
pending) + ручная моно-прослушка. Конкретные имена не утверждать без проверки.

### 4.3 Прочее (EQ/динамика, по необходимости)

TBD; критерии допуска — §2 (в т.ч. state ≤ 2 MiB и моно-совместимость).

### 4.4 Юридические заметки (кратко, без обещаний)

- Хостинг через публичные API (VST3/LV2/AU) **не делает студию производной** от плагина
  (прецедент Ardour Plugin Clarification).
- **Бандлить нельзя** (NFR-L-5): AGPL-несовместимые плагины студия не должна шипить.
- GPL-3.0 / LGPL-3.0 / MIT при отсутствии бандлинга — ок (in-process хостинг, D23).
- **GPL-2.0-only (zam-plugins)** не совместима с AGPLv3/GPLv3 — не включать в NOTICE/зависимости.
- Closed freeware (LoudMax / TDR / D16 / Kilohearts) — только ссылка/имя, по решению владельца,
  никаких бинарников.
- **Юридический гейт §7.6** (подпись юриста до публичного v1) остаётся.

### 4.5 Свой плагин P5-2 (`raw-radio-studio-stereo`, FR-MM-17 / D34)

- **Статус (2026-12-24):** отдельный **локальный** git-репозиторий
  `/Users/mac/projects/raw_radio/raw-radio-studio-stereo` (ветка `main`), коммит **`543f279`**
  (`feat: P5-2 stereo spread plugin — mono-safe M/S widener, VST3/AU (FR-MM-17, D34)`, DCO,
  23 файла). **Remote/push/тег не создавались** — за владельцем (предполагаемое имя
  `raw-radio/raw-radio-studio-stereo`). `raw-radio-studio` и `~/concerts` не затронуты.
  **Не бандлится** (NFR-L-5); хостится студией как сторонний плагин.
- **Состав:** `CMakeLists.txt` (JUCE 9.0.3, C++20, CMake ≥ 3.22; таргеты `RawRadioStereoSpread`,
  `_VST3`, `_AU` (Apple), `rrs_stereo_tests`), `.gitmodules`/gitlink `third_party/JUCE` (пин
  `be29c81492b6151c8ea8d14c840e1311963b3a83`, JUCE не закоммичен; `git submodule update --init`
  или `-DRRS_JUCE_DIR`), `src/dsp/StereoSpreadDsp.{h,cpp}` (без JUCE),
  `src/dsp/StereoSpreadParameters.h` (stable IDs/диапазоны), `src/plugin/PluginProcessor.{h,cpp}`
  (APVTS, state XML, bypass), `PluginEditor.{h,cpp}`, `tests/test_{main,dsp,plugin}.cpp`
  (doctest), `LICENSE` (AGPLv3), `NOTICE`, `DEPENDENCIES.md`, `LICENSES/{JUCE,doctest}.txt`,
  `DCO`, `CONTRIBUTING.md`, `README.md`, `third_party/doctest` (MIT, test-only).
- **Параметры (stable IDs):** `width` 0…2 default 1 (side gain; 0=моно, 1=unity, 2=+6 дБ);
  `delay` 0…30 мс default 0 (Haas/doubler только на side, fractional); `decay` 0…0.95 default 0
  (feedback side-линии, delayed×`(1-decay)` — bounded); `mono_compatibility` 0…1 default 0
  (при 1: `width>1` клампится к 1 + side HPF до 120 Гц); `mix` 0…1 default 1 (dry/wet только
  side); `low_cut` 0…500 Гц default 0 (1-полюсный side HPF; итог `max(low_cut, 120*mono)`);
  `bypass` bool. **Mono-safe:** `M` неизменен, `L'=M+S'`, `R'=M-S'`, `0.5*(L'+R')==M`;
  bypass/mix=0/дефолтная статика — bit-exact; `width=0` → моно по центру; моно-вход —
  pass-through.
- **Сборка/тесты (macOS arm64, AppleClang 21, Ninja, `--parallel 2`):** `rrs_stereo_tests`
  **16 cases / 119 329 assertions passed**, `ctest` 1/1; собраны `RAW Radio Stereo Spread.vst3`
  (~9.9 MB) и `RAW Radio Stereo Spread.component` (AU, `auval` id `aufx/Rrst/Rraw`, ~9.6 MB);
  ad-hoc подпись, не notarized. **Linux x86_64 сборка и CI — не запускались.**
- **Покрытие тестов:** ID/диапазоны/дефолты, state round-trip + мусор/oversize >2 MiB,
  bypass/mix=0/unity bit-exact, `width=0`, mono-sum (Δ<0.05 дБ), clamp/low-cut/delay/bounded
  decay/mix/NaN/mono/extra channels/детерминизм/reset, `processBlock` + host bypass.
- **Риски (известные):** `delay`/`decay`/`low_cut` без crossfade на границе блока (меняются на
  блок; сглаживаются `width`/`mix`/`mono_compatibility` ~20 мс); `decay` — нормированный
  side-feedback (не классическое эхо); `mono_compatibility` влияет на эффективную частоту HPF
  без сглаживания коэффициента; ручная проверка в хосте/`raw-radio-studio` — P5-4/приёмка.
- **Осталось:** remote/push/релиз (владелец), Linux-сборка/CI, ручная приёмка `[5-2]`
  (`MANUAL_TEST_P5.md` §3), обновление `PLUGIN_SET.md`/§4.2 после утверждения.

## 5. Установка и сканирование (общая инструкция)

1. Установить плагин пользователем из официального источника (пакет/релиз), в стандартные
   каталоги плагинов ОС (VST3/AU/LV2).
2. Запустить сканирование в студии: встроенный пикер плагинов → `Scan` (либо CLI-скан
   `--PluginScan` / `--list-plugins` — по фактическому CLI текущей сборки).
3. Убедиться, что плагин появился в списке; вставить на нужный трек/шину/мастер.
4. State плагина сохраняется в проекте/сцене/рецепте; для сцен действует лимит base64 state
   (≤ 2 MiB на плагин).
5. Плагины **не бандлятся**: при переносе проекта на другую машину плагин нужно установить там
   отдельно (иначе сцена/рецепт получат missing-plugin warning).

## 6. Путь «без плагина»: внешний `cm`/ffmpeg

Если подходящего проверенного лимитера/плагина нет, цель −13.5 LUFS / TP ≤ −1.0 dBTP достигается
**вне студии**:

- Студия отдаёт **WAV 24 бит / 48 кГц** (FR-MST-7) — с мастер-цепочкой и mastering-этапом рендера
  (настройки сессии или CLI, см. `USAGE_RU.md`; **`limitTruePeak` — hold-back усиления, а не
  brickwall**, поэтому без лимитера цель может не дожаться — `MIXING_GUIDE.md` §8.4).
- **Обновлено 2026-12-27 (D35 / FR-MST-8):** **MP3 320 kbps CBR + ID3v2.3 — теперь в студии**:
  к каждому миксу (сессия/регион) по умолчанию пишется проверенный MP3-компаньон (LAME 3.100
  отдельной shared-библиотекой, свой ID3v2.3-writer, decode-verify; выключение — `Export settings…`
  или `--no-mp3`; см. `USAGE_RU.md` §21, ADR 0007). Внешний путь `cm`/ffmpeg остаётся для
  **упаковки, контрольных сумм и распространения** (NG11), а также для внешнего лимитера.
- Финальная громкость/пик добираются **вне студии** через `concert-master` (`cm`) или `ffmpeg`
  (`loudnorm`/`alimiter` и т.п.) — по существующему пайплайну доставки; `cm deliver` может
  пересобрать MP3 из WAV, если это нужно пайплайну упаковки (в студии MP3 уже есть).
- Альтернатива — внешний лимитер, установленный в мастер-цепи студии через существующий хост
  (VST3/AU/LV2) по §5, когда кандидат будет проверен и внесён в §4.
- **Уточнение по `cm` (по отчёту `scout`):** `cm master`/`cm deliver` несут собственный
  детерминированный true-peak look-ahead лимитер (`src/concert_master/dsp/limiter.py`,
  `master/chain.py`, флаги `--target-lufs`/`--target-tp`/`--limiter-ceiling`, огибающая 4×/32×,
  TP ≤ ceiling + 0.05 дБ по 8× метру); доставка MP3 320 + ID3 — через pinned FFmpeg. Это путь
  вне студии, код студии не меняется.
- **Факт по реальному релизу Doob:** без лимитера получено −18.4…−20.8 LUFS при TP −1.0 dBTP
  (цель −13.5 не дожата); с `AUPeakLimiter` + компрессором — −13.50 LUFS / ≤ −1.0 dBTP.
  `limitTruePeak` рендера — **hold-back усиления, а не brickwall**: без лимитера цель −13.5
  недостижима.
