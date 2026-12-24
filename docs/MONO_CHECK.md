# MONO_CHECK — моно-проверка (измерение моно-суммы) — техконтракт, UX и приёмка P5-3.1

> **Статус (2026-12-24): P5-3.1 доставлен (merge `3f0acce`).** Реформа контракта §2/§3 после ревью
> (замечание F1: измерение идёт на **2-канальном** движковом метре — свёрнутое моно дублируется
> в L и R, а не подаётся одним каналом). Решение владельца/оркестратора (P5, 2026-12-24):
> моно-проверка в v1 — **CLI/отчёт** (`--measure` + `measured` в `.report.json`), UI-контрол/
> кнопка в v1 **не делается**; моно-совместимость проверяется **измерением** (движковый
> `te::LoudnessMeter` на свёрнутом моно), не обработкой/DSP. Требование — **FR-MM-17**
> (моно-проверка — часть приёмки), **NG9 / FR-MM-2** (свой DSP в ядре не пишется), решение
> **D34** ([`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9.3/§12,
> [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)).
> Доставка: ветка `feat/p5-3-mono-check` от `main` `45054a5` (P5-0 docs): `51962f8`
> (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) + `3284b4c`
> (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`) → **merge `3f0acce`**
> (`--no-ff --signoff`; **8 файлов, +362/−1**; новый `src/studio/MonoSum.h`). Ревью
> `code-reviewer`: **`approve with comments`** на `3284b4c` (блокеров/мажоров нет; F1 — этот
> док-синк; m1 — нет автотеста CLI `--measure`; m2 — `monoBuffer` аллоцируется и для
> моно-файла). **ASan-гейт на `3284b4c` (105, инкрементально):** сборка `1 366 s`, `ctest`
> **12/12**, **`527.53 s`** (integration `473.45 s`, unit `7.43 s`); targeted ASan
> `mono check:*`, `mastering render*`, `WavExport*`, `render report*`, `region export*`,
> `stems export*`, `A/B reference*` — **41/5 376**. Числа (Release, 105): unit
> **272 / 193 325** (Mac 272 / 193 312); targeted 41 cases (5 374 assertions); Mac fast-set 3/3;
> `--i18n` OK; `add_test=12`. Руководство — [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1; кандидаты
> плагинов — [`PLUGIN_SET.md`](PLUGIN_SET.md); чек-лист — [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md)
> `[5-3]`. Follow-up'ы (не блокеры): m1 — автотест/смоук CLI `--measure`; m2 — не аллоцировать
> `monoBuffer` для моно-файла; P5-1 on-site плагины; P5-2 свой плагин; P5-3.4 гайд/примеры
> `MIXING_GUIDE` §6.1; ручная приёмка `[5-3]` на новой сборке.

## 1. Суть и границы

- **Моно-проверка = измерение, не обработка.** Студия не добавляет свой DSP-процессор
  ширины/моно-суммы. Свёрнутый моно-сигнал прогоняется через **тот же движковый анализатор**
  `te::LoudnessMeter` (EBU R128 / BS.1770), что уже используется в `WavExport::measureFile` /
  `measureFileControlled` и в `--measure` (NG9: единственный анализатор — движковый).
- **Зачем:** Haas/doubler/widener даёт объём в стерео, но в моно-сумме может дать гребенчатую
  фильтрацию или фазовую отмену (схлопывание). Измерение показывает, насколько упала
  интегрированная громкость моно-суммы относительно стерео и как изменился true-peak.
- **Что есть в коде (2026-12-24, `3f0acce`):**
  - `src/studio/MonoSum.h` (pure inline, header-only): `foldGain = 0.5f`,
    `foldSample(L, R) = 0.5*(L+R)`, `foldStereoToMono(left, right, destination, numSamples)`,
    `computeDeltaStereoMonoLu(monoSumIntegratedLufs, stereoIntegratedLufs)` (неконечный операнд →
    `0.0f`).
  - `WavExport::WavFileMeasurements` (`src/studio/WavExport.h`, алиас
    `WavExport::Measurements`): `valid`, `durationSeconds`, `sampleRate`, `bitDepth`,
    `numChannels`, `integratedLufs`, `truePeakDb`, `samplePeakDb`, `loudnessRangeLu`, `error`
    + **аддитивные** `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`.
  - `measureFileControlled` (`src/studio/WavExport.cpp`): один потоковый проход (`blockSize =
    16384`, без загрузки файла в память) с **двумя** метрами — существующим стерео-метром и
    вторым `te::LoudnessMeter` (2 канала) на свёрнутом моно (`monoBuffer (2, blockSize)`);
    свёртка в том же цикле чтения (`foldStereoToMono` → дублирование в L и R →
    `monoMeter.process`). Невалидный/отсутствующий файл → `valid=false` + текст в `error`.
  - `--measure <file.wav>` (`src/main.cpp`): печатает JSON с существующими полями + три новых
    (`monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`); при `valid=false` —
    `error:` в stderr, exit 1 (JSON не печатается). Пользовательского `--help` по полям нет —
    шапка-комментарий `main.cpp` дополнена; см. §5.
  - `.report.json` (`src/studio/RenderReport.{h,cpp}`): `render_report::ReportFields` +
    `buildRenderReport` пишут те же три поля в `measured` (из `WavExport::Measurements`); при
    ошибке замера — `ok:false`, `measured:null`, `measureError`, новых ключей нет.
- **Границы v1:** UI-контрол/кнопка моно-проверки **не делается**; изменений существующих
  полей/семантики нет — только **аддитивные** поля; порог дельты не является авто-гейтом.
  Ручная моно-прослушка остаётся обязательным пунктом чек-листа.
- **Известное ограничение (>2 каналов):** при `numChannels > 2` сворачиваются только первые
  два канала как L/R (остальные в моно-сумму не входят), а существующий стерео-`integratedLufs`
  для такого файла по-прежнему считает все каналы (`te::LoudnessMeter` готовится на
  `numChannels`). Поэтому `deltaStereoMonoLu` для >2-канального файла — разность между
  «все каналы» и «свёрнутые первые L/R» (в штатных рендерах студии >2 каналов не встречается:
  треки моно, микс/мастер стерео). Подтверждено integration-тестом: 4-канальный файл →
  `monoSumIntegratedLufs`/`monoSumTruePeakDb` равны correlated-стерео-измерению и не зависят
  от ch3/ch4.

## 2. Свёртка в моно (канон) и подача в метр

- **Формула:** `mono[n] = 0.5 * (L[n] + R[n])` — **среднее** каналов (−3 дБ-компенсация суммы
  L+R). Это канон (`mono_sum::foldGain = 0.5f`); никакой другой коэффициент/панорамирование
  не применяется.
- **Моно-файл** (`numChannels == 1`): свёртка не нужна — моно-сигнал равен самому сигналу;
  второй метр **не готовится и не запускается**, поля копируются из существующих чтений (§3).
- **Стерео-файл** (`numChannels == 2`): `mono = 0.5*(L+R)`, затем **дублируется в L и R** и
  подаётся во второй `te::LoudnessMeter`, подготовленный на **2 канала**
  (`monoMeter.prepare(sampleRate, 2, blockSize)`; `monoBuffer.copyFrom(1, 0, mono, samples)`).
  **Причина:** BS.1770 суммирует мощности каналов; 1-канальный метр дал бы для коррелированного
  стерео (L=R, свёртка = канал) разницу ≈ −3.01 LU и для некоррелированного ≈ −6.02 LU
  относительно стерео-метра того же файла. Дублирование в L/R делает измерение **сопоставимым
  со стерео-метром того же файла**: коррелированный стерео → `delta ≈ 0`, некоррелированный →
  ≈ −3 LU, антифаза → коллапс.
- **`numChannels > 2`:** первые два канала трактуются как L/R, остальные не участвуют в
  моно-сумме; существующий стерео-`integratedLufs` считает все каналы (оговорка §1).
- Свёртка выполняется **до** метра, в том же потоковом цикле блоками (без загрузки файла в
  память целиком); метру отдаётся `monoBuffer` (2 канала, идентичные L/R).
  `monoBuffer` аллоцируется безусловно (и для моно-файла — безвредно; follow-up m2).

## 3. Контракт полей (аддитивно; существующие поля не меняются)

В `WavExport::WavFileMeasurements` (`Measurements`) добавлены три поля типа `float` (как
`integratedLufs`/`truePeakDb`), и они пишутся в `--measure` JSON и в `.report.json`
`measured` (через `render_report::ReportFields`/`buildRenderReport`):

| Поле | Тип | Единица | Смысл |
|---|---|---|---|
| `monoSumIntegratedLufs` | `float` | LUFS (LUFS-I) | Интегрированная громкость (EBU R128 / BS.1770) свёрнутого в моно сигнала по движковому `te::LoudnessMeter`; стерео-файл — **dual-mono** (2 канала, свёрнутое моно в L и R); моно-файл — 1-канальное чтение (= `integratedLufs`) |
| `monoSumTruePeakDb` | `float` | dBTP | True-peak (4× oversampled, движковый метр) свёрнутого в моно сигнала; дублирование L/R значение TP не меняет; моно-файл — `truePeakDb` |
| `deltaStereoMonoLu` | `float` | LU | `monoSumIntegratedLufs − integratedLufs`; для моно-файла — `0.0` |

Правила:

- **Моно-файл:** `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb == truePeakDb`,
  `deltaStereoMonoLu = 0.0` (контрактно; точные копии, не результат второго замера).
- **Стерео-файл:** `deltaStereoMonoLu = monoSumIntegratedLufs − integratedLufs`; `monoSum*`
  читаются с **dual-mono** метра (2 канала). Если хотя бы одно из двух значений не конечно,
  `deltaStereoMonoLu = 0.0` (зафиксировано контрактом v1; сами значения пишутся как их отдал
  метр, без собственной пост-обработки — как существующие `integratedLufs`/`truePeakDb`).
- **Абсолютные LUFS моно-файла и dual-mono не сравнивать напрямую:** `monoSumIntegratedLufs`
  моно-файла — это 1-канальное чтение (равно `integratedLufs`), а для стерео-файла это
  dual-mono (2 канала). Между «одноканальным» и «dual-mono» чтением одного и того же сигнала
  ≈ 3 LU разницы; сопоставимы только дельты внутри одного файла и пары стерео↔моно одного
  файла (а не значения из разных файлов).
- **Невалидный файл / ошибка чтения:** существующий контракт не меняется — `valid=false`,
  `error` непустой; `--measure` → `error:` в stderr, exit 1, JSON не печатается; `.report.json`
  → `ok:false`, `measured:null`, `measureError`, новых ключей нет. Новые поля в этом случае не
  отдаются (как и существующие).
- **Валидный тихий файл:** числа — ровно то, что вернул `te::LoudnessMeter` (тишина → floor
  `−100` LUFS и `−100` dBTP; `delta = 0`, чтения равны). Отдельного значения «тишина» не
  вводится.
- **Существующие поля не меняются:** `integratedLufs`, `loudnessRangeLu`, `truePeakDb`,
  `samplePeakDb`, `durationSeconds` (CLI) и `measured.{integratedLufs,truePeakDb,samplePeakDb}`
  (отчёт) сохраняют имена, смысл и порядок вычисления; `valid`/`error`/cancel,
  `ok`/`measureError`/`targets`/`masterChain`/`selection`/`ab` — без изменений.

## 4. Интерпретация (без жёсткого pass/fail)

- **Ориентир, не авто-гейт v1.** `deltaStereoMonoLu` показывает, сколько LUFS-I теряет
  моно-сумма относительно стерео (при dual-mono метре — та же шкала BS.1770, что и у
  стерео-метра того же файла); `monoSumTruePeakDb` — TP свёрнутого сигнала (сравнивать с
  `truePeakDb`).
- **Фактические значения (факты `3f0acce`; 48 кГц / 24 бит, 1.5 с, амплитуда 0.5; движковый
  метр):**

  | Сигнал | `integratedLufs` | `monoSumIntegratedLufs` | `monoSumTruePeakDb` | `deltaStereoMonoLu` |
  |---|---|---|---|---|
  | correlated `L=R` (440 Гц) | −6.7036 | −6.7036 | −6.0206 (= `truePeakDb`) | **0.0** |
  | wide/некоррелированный (L 440 / R 660 Гц) | −6.6263 | −9.6367 | −6.439 | **−3.0104** |
  | anti-phase (`L=−R`) | (стерео; >−70) | −100 (floor) | −100 | **−93.2964** |
  | моно-файл (440 Гц) | — | = `integratedLufs` | = `truePeakDb` | **0.0** |
  | 4 канала (L=R 440 + ch3/ch4) | все каналы | = correlated stereo-измерению | = correlated stereo-измерению | `monoSum − integratedLufs` |
  | тишина (валидный стерео) | −100 | −100 | −100 | **0.0** |

  Значения — из отчёта доставки P5-3.1 (`3f0acce`, замер на 105/Release); автотесты фиксируют
  структуру контракта (`delta ≈ −3.0103` для wide с epsilon 0.1, anti ≤ −70 LUFS / delta < −20,
  моно-файл — точные копии и ровно `0.0`, тишина −100/delta 0, 4 канала = correlated).
- **Как читать:**
  - `delta ≈ 0` — сигнал коррелированный/моно-совместимый (L и R складываются без потерь);
  - **≈ −3 LU** — уже для широкого/некоррелированного стерео, **и для hard-panned /
    одностороннего стерео** (сигнал только в одном канале: свёртка `0.5*(L+0)` теряет
    половину амплитуды → `delta ≈ −3.01 LU`, хотя фазы/гребёнки нет). Это важно для
    интерпретации: −3 LU сам по себе не приговор, смотреть на источник сигнала и прослушивание;
  - **anti-phase / фазовые отмены** → коллапс `monoSumIntegratedLufs` к floor (−100) и
    `delta` порядка −90 LU — прямой красный флаг;
  - **практический ориентир для ручной оценки:** если `deltaStereoMonoLu` отрицательнее
    примерно **−1…−2 LU** и это не объясняется панорамой/раскладкой каналов, или TP
    моно-суммы заметно растёт относительно `truePeakDb` — уменьшить `amount`/`width` и/или
    `delay`, проверить `mono compatibility` плагина и прослушать в моно; проверить, не
    применена ли ширина к низам/бочке (см. «как не делать» в [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1).
  - **Порог −1…−2 LU — ориентир, не pass/fail.** Автоматического гейта/блокировки рендера
    нет; решение принимает инженер по измерению + ручной прослушке.
- **Моно-файл:** `deltaStereoMonoLu = 0` — норма, ничего проверять не нужно.
- **Что не измеряется:** фазовый коррелятор / стерео-ширина в процентах / частотный профиль —
  вне v1 (NG9: своего анализатора не пишем).

## 5. CLI и отчёт рендера

- **`--measure <file.wav>`:** к существующему JSON **аддитивно** добавлены три поля
  `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` (`src/main.cpp`). Существующие
  поля и exit codes не меняются. Новых CLI-флагов в v1 нет. Пользовательского `--help` по
  полям **нет** — список флагов живёт комментарием-шапкой в `src/main.cpp` (он дополнен
  ссылкой на `monoSumIntegratedLufs`/`monoSumTruePeakDb`/`deltaStereoMonoLu`, FR-MM-17);
  описание полей — [`USAGE_RU.md`](USAGE_RU.md) / [`USAGE.md`](USAGE.md) и этот документ.
- **`.report.json` → `measured`:** к `integratedLufs`, `truePeakDb`, `samplePeakDb`
  добавлены те же три поля (из `WavExport::Measurements` → `ReportFields` →
  `buildRenderReport`). При ошибке замера `measured` остаётся `null`, `ok:false`,
  `measureError`, новых ключей нет; при успехе `ok:true`. Остальные блоки отчёта
  (`targets`, `masterChain`, `studioVersion`, `utcDate`, `scene`, `region`, `selection`, `ab`)
  не изменены.
- **Фоновый замер рендера** (`WavExport::Handle` worker) идёт тем же `measureFileControlled` —
  новые поля считаются там же, в том же проходе чтения блоков (второй метр `monoMeter` в том
  же цикле).
- **Проверено (факты `3f0acce`):** `--measure` печатает три поля (ручная проверка на бинаре —
  m1-замечание ревью: автотеста CLI нет, ок); `measured` в `.report.json` покрыт
  integration-тестами (`mastering render:*`, `render report:*`).

## 6. UI (решение (c), 2026-12-24)

- **UI-контрол/кнопка в v1 не делаются.** Моно-проверка — CLI/отчёт + ручной пункт чек-листа
  (`MANUAL_TEST_P5.md` `[5-3]`): моно-прослушивание (моно-переключатель DAW / pan в центр /
  fold-down L+R, наушники), сверка с `--measure`.
- В приложении не появляется ни кнопки «Mono check», ни моно-переключателя монитора в рамках
  P5-3.1 (отдельная функция монитора — вне scope этого пакета). i18n-ключи не добавляются
  (в `3f0acce` — 0 новых ключей).

## 7. Тесты и приёмка (P5-3.1)

Тесты — только в двух существующих бинарях (`tests/test_studio.cpp` unit,
`tests/test_integration.cpp` integration); `grep -c add_test CMakeLists.txt` = **12** не вырос.

Числа (Release, 105, `3284b4c`): unit **272 / 193 325** (Mac 272 / 193 312); targeted
(`mono check:*`, `mastering render*`, `WavExport*`, `render report*`, `region export*`,
`stems export*`, `A/B reference:*`) **41 cases (5 374 assertions)**; regress — существующие
тесты не ослаблены; Mac fast-set 3/3; `--i18n` OK; `add_test=12`. ASan-гейт на `3284b4c` (105):
`ctest` **12/12** `527.53 s`, targeted **41/5 376**.

- **Unit (`tests/test_studio.cpp`):**
  - `mono check: fold-down arithmetic and stereo/mono delta` (**17 assertions**): `foldGain ==
    0.5f`, `foldSample` (вкл. знак/амплитуду: `0.5*(1+1)=1`, `0.5*(1−1)=0`, `0.5*(−0.5+0.25)=
    −0.125`), `foldStereoToMono` на 4 сэмплах, `computeDeltaStereoMonoLu` (−14/−13 → −1.0,
    равные → 0.0, −16/−13.5 → −2.5, неконечные `nan`/`inf`/`−inf` → `0.0`);
  - `render report: schema, measurement failure contract and atomic write` (**81 assertions**
    в совокупности): `measured` содержит `monoSumIntegratedLufs`, `monoSumTruePeakDb`,
    `deltaStereoMonoLu` при `measuredValid=true`; при `false` — `measured:null` +
    `measureError`, новых ключей нет (существующий контракт не сломан).
- **Integration (`tests/test_integration.cpp`):**
  - `mono check: engine meter on folded mono and delta contract (FR-MM-17, P5-3.1)` — реальные
    WAV 48 кГц/24 бит и движковый метр:
    - correlated L=R: `delta` = разность в пределах 0.001, `|delta| < 0.05`, `monoSumTruePeakDb
      ≈ truePeakDb` (epsilon 0.01);
    - anti-phase `L=−R`: `integratedLufs > −70`, `monoSumIntegratedLufs ≤ −70`,
      `monoSumTruePeakDb ≤ −70`, `delta < −20`;
    - wide (440/660 Гц): `delta ≈ −3.0103` (epsilon 0.1) и `delta < corr.delta − 1.0`;
    - моно-файл: `numChannels == 1`, `monoSumIntegratedLufs == integratedLufs`,
      `monoSumTruePeakDb == truePeakDb`, `delta == 0.0f` (побитово);
    - 4 канала: `monoSumIntegratedLufs`/`monoSumTruePeakDb` = correlated-стерео
      (не зависят от ch3/ch4), `delta = monoSum − integratedLufs`;
    - тишина: `integratedLufs = monoSumIntegratedLufs = truePeakDb = monoSumTruePeakDb = −100`,
      `delta == 0.0f`;
    - отсутствующий файл: `valid == false`, `error` непустой (как раньше).
  - `mastering render:*` расширен: `measured` содержит три новых поля (`isDouble()`,
    конечные), `delta ≈ monoLufs − lufs` (epsilon 0.001), `measureFile` на том же файле даёт
    те же три поля в пределах 0.001.
- **Регресс:** 41/5 374 (targeted), `mono check:*`/`render report:*`/`mastering render*`/
  `WavExport*`/`region export*`/`stems export*`/`A/B reference:*` — зелёные; существующие
  тесты не ослаблены.
- **Ручная приёмка:** [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) `[5-3]` — рендер с widen-плагином
  (трек/шина/мастер), `--measure` (дельта, TP), correlated/wide/anti/mono, интерпретация и
  hard-pan, моно-прослушка, «как не делать»; фактический статус — ручная приёмка `[5-3]` на
  новой сборке pending у владельца (новая dmg — отдельным решением).
- **Гейты:** ревью `code-reviewer` **`approve with comments`** на `3284b4c`; гейт 2 (ASan
  `ctest` 12/12 на Linux-105) на `3284b4c` — зелёный (§7 выше); локальный смоук — Mac
  fast-set 3/3, `--i18n` OK; optional CI; dmg — отдельным решением владельца.
- **Follow-up'ы (не блокеры):** m1 — автотест/смоук CLI `--measure`; m2 — не аллоцировать
  `monoBuffer` для моно-файла; P5-1 on-site плагины; P5-2 свой плагин; P5-3.4 гайд/примеры
  `MIXING_GUIDE §6.1`; ручная приёмка `[5-3]` на новой сборке.

## 8. Обоснование NG9

Моно-проверка — **измерение**, а не обработка: свёртка `0.5*(L+R)` — арифметика чтения файла
(`MonoSum.h`, pure inline), громкость/TP считает движковый `te::LoudnessMeter` (тот же, что в
`--measure`/`measured`), своего анализатора/процессора/фильтра не пишется. Поэтому это не
«свой DSP» из NG9/FR-MM-2 и не противоречит ADR 0006: ядро остаётся DSP-free, отчёт получает
аддитивные поля.

## 9. Ссылки

- [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md) — D34/NG9.
- [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9.3 (FR-MM-17, FR-MM-2/NG9), §3.13 / §5.6 R6 (R6-7 отчёт),
  версия **1.36.0** (delivery note P5-3.1).
- [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §5.5 (P5-3.1 done `3f0acce`).
- [`PLUGIN_SET.md`](PLUGIN_SET.md) — критерий «моно-совместимость» кандидатов.
- [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1 — «как не делать», моно-проверка; §10.2 — строка «Моно».
- [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) `[5-3]`.
- Код: `src/studio/MonoSum.h`, `src/studio/WavExport.{h,cpp}` (`measureFileControlled`),
  `src/studio/RenderReport.{h,cpp}`, `src/main.cpp` (`--measure`).
