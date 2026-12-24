# Ручное тестирование P5: стерео-спред/ширина (Haas / doubler / widener), внешние/свои плагины и моно-проверка

Практический чек-лист ручной приёмки **пакета P5** (`PLAN_STUDIO_LEVEL.md` §5.5; требования —
[`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9.3 **FR-MM-17**, FR-MM-2/NG9, FR-MM-15; решение **D34**,
[`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md);
моно-проверка — [`MONO_CHECK.md`](MONO_CHECK.md); кандидаты плагинов — [`PLUGIN_SET.md`](PLUGIN_SET.md)).
Пакет **P5-0 (docs) — доставлен** (ADR 0006 Accepted, `MONO_CHECK.md`, этот чек-лист, статусы
в `PLAN_STUDIO_LEVEL.md` §5.5, `EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §7.32,
`STUDIO_SPEC.md` 1.35.0). **P5-3.1 mono-check measurement — доставлен merge `3f0acce`**
(`MONO_CHECK.md` синхронизирован; `STUDIO_SPEC.md` **1.36.0**; §7.33). Код
P5-1/P5-2/P5-3.4/P5-4 — **pending**; **ручная приёмка `[5-3]` на новой сборке — pending у
владельца** (новая dmg — отдельным решением).

**Статус пакетов и разделов (2026-12-24):**

| Пакет | Содержание | Статус раздела |
|---|---|---|
| **P5-0** | docs: ADR 0006 (Accepted), `MONO_CHECK.md` (спецификация), скелет `MANUAL_TEST_P5.md`, статусы/ссылки в плане/эпике/handoff/спеке 1.35.0 | **доставлено docs-коммитом** (`docs: P5-0 — ADR 0006, mono-check spec and P5 manual skeleton`, локально/по `git log`), кода нет |
| **P5-1** | внешний плагин ширины/лимитер из курируемого набора (FR-MM-15/FR-MM-17): on-site проверка кандидатов `PLUGIN_SET.md` §4 (state ≤ 2 MiB, скан/загрузка, рендер −13.5/TP, mono), выбор/утверждение, интеграция существующим хостом | **pending** — `[5-1]` заполнится по мере реализации, **пока не выполнять как принятые** |
| **P5-2** | свой плагин (Haas / channel delay / doubler) — отдельный репозиторий (`raw-radio/raw-radio-studio-stereo`, имя-дефолт; AGPLv3; JUCE 9.0.3 + CMake; VST3 macOS arm64 + Linux x86_64, AU macOS; LV2 не экспортируется; не бандлится, NFR-L-5) | **pending** — `[5-2]` заготовка, **пока не выполнять как принятые** |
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

## 2. Внешний плагин (P5-1) — `[5-1]` (заготовка; on-site pending)

> **Не выполнять как принятое до доставки P5-1 и утверждения кандидата.** Кандидаты — только из
> [`PLUGIN_SET.md`](PLUGIN_SET.md) §4 (по докам/пакетам: #1 x42-limiter / dpl.lv2 v0.7.3 —
> GPL-3.0, LV2, macOS universal pkg / Linux tar.gz+apt; #2 LSP Limiter `lsp-plugins` 1.2.38 —
> LGPL-3.0, Linux офиц. архив, macOS только сборка; для категории ширины/FR-MM-17 кандидаты —
> TBD до on-site). On-site — до утверждения; бинарники не бандлятся (NFR-L-5).

- [ ] `[5-1]` **Установка пользователем:** плагин(-ы) поставлены из официального источника/
      пакетного менеджера в стандартные каталоги ОС; в репозиторий/установщик студии бинарники
      не попали (проверить отсутствие в `NOTICE`/`LICENSES`/`DEPENDENCIES`/dmg).
- [ ] `[5-1]` **Скан/список:** скан в студии (out-of-process) и `--list-plugins` видят плагин;
      identity (`vendor | name | format`), повторный скан идемпотентен, хост не падает.
- [ ] `[5-1]` **Вставка на источник:** плагин вставляется и работает на **треке** (в т.ч.
      моно-трек), **шине/return** и **мастере** (цепь мастера, лимит 16); FX-окно/редактор
      открывается (для LV2 — редактор CocoaUI/GTK, если применимо).
- [ ] `[5-1]` **State в сцену/рецепт:** state плагина после вставки и правок сохраняется в
      сцену/рецепт, размер `state` (base64) **≤ 2 MiB**; reopen/применение сцены восстанавливают
      состояние; лимит не нарушен.
- [ ] `[5-1]` **`--verify`:** `--verify` на сессии с плагином (трек/шина/мастер) зелёный;
      multi-clip/remap не ломается; split+clip на концертной сессии **не обещается** (не
      требовать).
- [ ] `[5-1]` **Рендер:** офлайн-рендер (session/region; при наличии — с mastering-целями)
      учитывает плагин; для лимитера-кандидата — проверить цель −13.5 LUFS / TP ≤ −1.0 dBTP
      перекрёстно `ffmpeg ebur128` (для плагина ширины — просто рендер и замер).
- [ ] `[5-1]` **Автоматизация в лейне:** параметры плагина (если automatable) видны в
      P2-2 UI (`FX ▾`/лейн/FX ParamRow), write-on-move работает по существующим правилам
      (master — read-only по P2-2d); пер-секционное применение — через автоматизацию/clip-edits,
      не новый механизм.
- [ ] `[5-1]` **Моно-совместимость:** для плагина ширины — `--measure` (см. `[5-3]`) и ручная
      моно-прослушка: моно-сумма не схлопывается/не гребешит (приемлемый `deltaStereoMonoLu`).
      Результат и вердикт кандидата — в `PLUGIN_SET.md` §4 с датой/платформой/версией.

## 3. Свой плагин (P5-2) — `[5-2]` (заготовка; pending, отдельный репозиторий)

> **Не выполнять как принятое до доставки P5-2.** Свой плагин — отдельный репозиторий (имя-дефолт
> `raw-radio/raw-radio-studio-stereo`, обсуждаемо; remote создаёт владелец), лицензия AGPLv3,
> JUCE 9.0.3 pinned + CMake; VST3 (macOS arm64 + Linux x86_64) + AU (macOS), LV2 не
> экспортируется; параметры amount/width, delay, decay/feedback, mono compatibility (+ mix,
> опц. low-cut), stable parameter IDs; state ≪ 2 MiB; **не бандлится** (NFR-L-5); хостится
> студией как сторонний (без специальных путей/бандла).

- [ ] `[5-2]` **Репозиторий/лицензия:** отдельный репозиторий с AGPLv3 и своим NOTICE;
      `NOTICE`/`LICENSES`/`DEPENDENCIES` студии не изменены; в установщик/dmg студии плагин не
      входит.
- [ ] `[5-2]` **Установка пользователем:** собранный плагин установлен в стандартные каталоги ОС
      (VST3/AU); студия видит его через обычный скан/`--list-plugins`.
- [ ] `[5-2]` **Вставка на источник:** трек (в т.ч. моно), шина/return, мастер — работает, как
      любой сторонний плагин; параметры (amount/width, delay, decay/feedback, mono compatibility)
      доступны в UI плагина/студии; stable parameter IDs (автоматизация переживает reopen).
- [ ] `[5-2]` **Mono-safe by design:** параметры по умолчанию и крайние значения не схлопывают
      моно-сумму; `--measure` показывает приемлемый `deltaStereoMonoLu`; ручная моно-прослушка
      ok; state round-trip (reopen/сцена) ≤ 2 MiB.
- [ ] `[5-2]` **Свои unit-тесты плагина:** DSP, параметры, моно-проверка — в репозитории плагина
      (свой CI/гейты; здесь только фиксация результата).
- [ ] `[5-2]` **Совместимость форматов:** VST3 на macOS arm64 и Linux x86_64, AU на macOS;
      LV2 не заявлен (вне v1).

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
      из `[5-1]`/`[5-2]`) → `--measure`: сравнить `deltaStereoMonoLu` и TP моно-суммы со
      стерео; при падении LUFS-I/росте TP (ориентир ≈ −1…−2 LU и хуже, если это не объясняется
      панорамой) — уменьшить width/delay / mono-compat; `hard-panned` стерео даёт `≈ −3.01 LU`
      само по себе — воспринимать как ориентир, а не приговор; порог — ориентир, **не
      авто-гейт**.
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

## 5. Интеграция в микс-флоу (P5-3.2/P5-3.4) — заготовка (pending)

- [ ] `[5-3]` **Цепь трека / шины / мастера:** widen-плагин (внешний или свой) вставляется на
      трек (вкл. моно), return-шину и мастер; bypass/сцены v3 exact не ломаются.
- [ ] `[5-3]` **Сцены/рецепт:** state плагина сохраняется в сцене v2/v3 и рецепте (≤ 2 MiB),
      применяется; существующие сцены не переписываются; устаревшие/новые сборки — по
      существующей политике версий.
- [ ] `[5-3]` **Руководство:** `MIXING_GUIDE.md` §6.1 обновлён (внешний/свой плагин, параметры,
      моно-проверка, примеры применения — универсально: трек/инструмент, группа/шина, return,
      мастер; «как не делать»).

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
