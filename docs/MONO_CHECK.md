# MONO_CHECK — моно-проверка (измерение моно-суммы) — техконтракт, UX и приёмка P5-3.1

> **Статус (2026-12-24): спецификация готова (P5-0.3, docs-only); реализация — P5-3.1
> (pending, кода пока нет).** Решение владельца/оркестратора (P5, 2026-12-24): моно-проверка в
> v1 — **CLI/отчёт** (`--measure` + `measured` в `.report.json`), UI-контрол/кнопка в v1 **не
> делается**; моно-совместимость проверяется **измерением** (движковый `te::LoudnessMeter` на
> свёрнутом моно), не обработкой/DSP. Требование — **FR-MM-17** (моно-проверка — часть
> приёмки), **NG9 / FR-MM-2** (свой DSP в ядре не пишется), решение **D34**
> ([`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9.3/§12, [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)).
> Руководство — [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1; кандидаты плагинов —
> [`PLUGIN_SET.md`](PLUGIN_SET.md); чек-лист — [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) `[5-3]`.

## 1. Суть и границы

- **Моно-проверка = измерение, не обработка.** Студия не добавляет свой DSP-процессор
  ширины/моно-суммы. Свёрнутый моно-сигнал прогоняется через **тот же движковый анализатор**
  `te::LoudnessMeter` (EBU R128 / BS.1770), что уже используется в `WavExport::measureFile` /
  `measureFileControlled` и в `--measure` (NG9: единственный анализатор — движковый).
- **Зачем:** Haas/doubler/widener даёт объём в стерео, но в моно-сумме может дать гребенчатую
  фильтрацию или фазовую отмену (схлопывание). Измерение показывает, насколько упала
  интегрированная громкость моно-суммы относительно стерео и как изменился true-peak.
- **Что уже есть (факты кода, 2026-12-24):**
  - `WavExport::WavFileMeasurements` (`src/studio/WavExport.h`, алиас
    `WavExport::Measurements`): `valid`, `durationSeconds`, `sampleRate`, `bitDepth`,
    `numChannels`, `integratedLufs`, `truePeakDb`, `samplePeakDb`, `loudnessRangeLu`, `error`.
  - `measureFileControlled` (`src/studio/WavExport.cpp`): читает WAV блоками по 16384 кадра,
    `te::LoudnessMeter::prepare(sampleRate, channels, blockSize)` → `process` → `flush` →
    `getReadings()`. Невалидный/отсутствующий файл → `valid=false` + текст в `error`.
  - `--measure <file.wav>` (`src/main.cpp`): печатает JSON с полями `integratedLufs`,
    `loudnessRangeLu`, `truePeakDb`, `samplePeakDb`, `durationSeconds`; при `valid=false` —
    `error:` в stderr, exit 1 (JSON не печатается).
  - `.report.json` (`src/studio/RenderReport.{h,cpp}`): `ok` = `measuredValid`; при успехе
    `measured` = `{ integratedLufs, truePeakDb, samplePeakDb }`; при ошибке замера — `ok:false`,
    `measured:null`, `measureError` (никогда не молчаливый пропуск).
- **Границы v1:** UI-контрол/кнопка моно-проверки **не делается**; изменений существующих
  полей/семантики нет — только **аддитивные** поля; порог дельты не является авто-гейтом.
  Ручная моно-прослушка остаётся обязательным пунктом чек-листа.

## 2. Свёртка в моно (канон)

- **Формула:** `mono[n] = 0.5 * (L[n] + R[n])` — **среднее** каналов (−3 дБ-компенсация суммы
  L+R). Это канон; никакой другой коэффициент/панорамирование не применяется.
- **Моно-файл** (`numChannels == 1`): свёртка не нужна — моно-сигнал равен самому сигналу.
- **Стерео-файл** (`numChannels == 2`): свёртка по формуле выше, один канал на входе метра
  (`te::LoudnessMeter` готовится на 1 канал).
- **`numChannels > 2`:** в штатных рендерах студии не встречается (треки — моно, мастер/микс —
  стерео). Контракт v1: первые два канала трактуются как L/R, остальные не участвуют.
- Свёртка выполняется **до** метра, в том же потоковом цикле блоками (без загрузки файла в
  память целиком); метру отдаётся моно-буфер.

## 3. Контракт полей (аддитивно; существующие поля не меняются)

В `WavExport::WavFileMeasurements` (`Measurements`) добавить три поля типа `float` (как
`integratedLufs`/`truePeakDb`), и, соответственно, писать их в `--measure` JSON и в `.report.json`
`measured` (через `render_report::ReportFields`/`buildRenderReport`):

| Поле | Тип | Единица | Смысл |
|---|---|---|---|
| `monoSumIntegratedLufs` | `float` | LUFS (LUFS-I) | Интегрированная громкость (EBU R128 / BS.1770) свёрнутого в моно сигнала по движковому `te::LoudnessMeter` |
| `monoSumTruePeakDb` | `float` | dBTP | True-peak (4× oversampled, движковый метр) свёрнутого в моно сигнала |
| `deltaStereoMonoLu` | `float` | LU | `monoSumIntegratedLufs − integratedLufs`; для моно-файла — `0.0` |

Правила:

- **Моно-файл:** `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb == truePeakDb`,
  `deltaStereoMonoLu = 0.0` (контрактно; не результат вычитания с погрешностью).
- **Стерео-файл:** `deltaStereoMonoLu = monoSumIntegratedLufs − integratedLufs`; если хотя бы
  одно из двух значений не конечно (например, тишина дала нечисловое/бесконечное чтение метра),
  `deltaStereoMonoLu = 0.0` (зафиксировано контрактом v1; сами значения пишутся как их отдал
  метр, без собственной пост-обработки — как существующие `integratedLufs`/`truePeakDb`).
- **Невалидный файл / ошибка чтения:** существующий контракт не меняется — `valid=false`,
  `error` непустой; `--measure` → `error:` в stderr, exit 1, JSON не печатается; `.report.json`
  → `ok:false`, `measured:null`, `measureError`. Новые поля в этом случае не отдаются (как и
  существующие).
- **Валидный тихий файл:** числа — ровно то, что вернул `te::LoudnessMeter` (как у существующих
  полей; отдельного значения «тишина» не вводится).
- **Существующие поля не меняются:** `integratedLufs`, `loudnessRangeLu`, `truePeakDb`,
  `samplePeakDb`, `durationSeconds` (CLI) и `measured.{integratedLufs,truePeakDb,samplePeakDb}`
  (отчёт) сохраняют имена, смысл и порядок вычисления; `ok`/`measureError`/`targets`/
  `masterChain`/`selection`/`ab` — без изменений.

## 4. Интерпретация (без жёсткого pass/fail)

- **Ориентир, не авто-гейт v1.** Заметное падение LUFS-I моно-суммы относительно стерео
  (`deltaStereoMonoLu` существенно отрицательный) и/или рост `monoSumTruePeakDb` относительно
  `truePeakDb` → ширина/задержка конфликтуют с моно-суммой (гребенчатая фильтрация / фазовые
  отмены).
- **Практический ориентир для ручной оценки:** если `deltaStereoMonoLu` меньше примерно
  **−1…−2 LU** или TP моно-суммы заметно растёт — уменьшить `amount`/`width` и/или `delay`,
  проверить `mono compatibility` плагина и прослушать в моно; проверить, не применена ли ширина
  к низам/бочке (см. «как не делать» в [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1).
- **Порог −1…−2 LU — ориентир, не pass/fail.** Автоматического гейта/блокировки рендера нет;
  решение принимает инженер по измерению + ручной прослушке.
- **Моно-файл:** `deltaStereoMonoLu = 0` — норма, ничего проверять не нужно.
- **Что не измеряется:** фазовый коррелятор / стерео-ширина в процентах / частотный профиль —
  вне v1 (NG9: своего анализатора не пишем).

## 5. CLI и отчёт рендера

- **`--measure <file.wav>`:** к существующему JSON **аддитивно** добавляются три поля
  `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`. Существующие поля и exit
  codes не меняются; `--help`/`USAGE` — дополнить описанием полей (кратко; без новых флагов).
  Новых CLI-флагов в v1 нет.
- **`.report.json` → `measured`:** к `integratedLufs`, `truePeakDb`, `samplePeakDb` добавляются
  те же три поля (из `WavExport::Measurements` → `ReportFields` → `buildRenderReport`). При
  ошибке замера `measured` остаётся `null`, `ok:false`, `measureError`; при успехе `ok:true`.
  Остальные блоки отчёта (`targets`, `masterChain`, `studioVersion`, `utcDate`, `scene`,
  `region`, `selection`, `ab`) не меняются.
- **Фоновый замер рендера** (`WavExport::Handle` worker) идёт тем же `measureFileControlled` —
  новые поля считаются там же, без второго прохода по файлу (свёртка/второй метр — в том же
  чтении блоков; при реализации допустим один проход с двумя метрами: стерео + моно).

## 6. UI (решение (c), 2026-12-24)

- **UI-контрол/кнопка в v1 не делаются.** Моно-проверка — CLI/отчёт + ручной пункт чек-листа
  (`MANUAL_TEST_P5.md` `[5-3]`): моно-прослушивание (моно-переключатель DAW / pan в центр /
  fold-down L+R, наушники), сверка с `--measure`.
- В приложении не появляется ни кнопки «Mono check», ни моно-переключателя монитора в рамках
  P5-3.1 (отдельная функция монитора — вне scope этого пакета). i18n-ключи не добавляются.

## 7. Тесты и приёмка (P5-3.1)

Тесты — только в двух существующих бинарях (`tests/test_studio.cpp` unit,
`tests/test_integration.cpp` integration); `grep -c add_test CMakeLists.txt` = **12** не растёт.

- **Unit (без устройства/Edit):**
  - чистая арифметика свёртки `mono = 0.5*(L+R)` (включая знак/амплитуду) и дельты
    (`deltaStereoMonoLu` = разность, моно-файл → 0, неконечное значение → 0);
  - моно-файл: `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb == truePeakDb`,
    `delta = 0`;
  - коррелированный стерео (L=R): моно-сумма равна каналу (та же громкость, delta ≈ 0);
  - антифаза (L=−R): моно-сумма — тишина/резкое падение LUFS-I, delta существенно отрицательный
    (знак и направление, без жёсткого порога);
  - отчёт: `measured` содержит новые поля при `measuredValid=true`; при `false` — `measured:null`
    + `measureError` (существующий контракт не сломан).
- **Integration (движковый эталон, синтетический файл):**
  - синтетический стерео-WAV: `monoSumIntegratedLufs`/`monoSumTruePeakDb` совпадают с
    измерениями движкового `te::LoudnessMeter` на эталонной свёртке (в допуске существующих
    замеров); `deltaStereoMonoLu` равен разности;
  - `--measure` (или вызов `measureFile`) JSON содержит три новых поля;
  - моно-файл: `deltaStereoMonoLu == 0`, новые поля равны существующим;
  - существующие поля `--measure` и `.report.json` (`ok`, `measured`, `measureError`,
    `targets`, `masterChain`, `selection`, `ab`) не сломаны (регресс).
- **Ручная приёмка:** [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) `[5-3]` — рендер с widen-плагином
  (трек/шина/мастер), `--measure` (дельта, TP), моно-файл, моно-прослушка, «как не делать».
- **Гейты:** как у остальных пакетов — ревью `code-reviewer` `approve`, гейт 2 (ASan `ctest`
  12/12 на Linux-105), локальный смоук, optional CI; dmg — отдельным решением владельца.

## 8. Обоснование NG9

Моно-проверка — **измерение**, а не обработка: свёртка `0.5*(L+R)` — арифметика чтения файла,
громкость/TP считает движковый `te::LoudnessMeter` (тот же, что в `--measure`/`measured`), своего
анализатора/процессора/фильтра не пишется. Поэтому это не «свой DSP» из NG9/FR-MM-2 и не
противоречит ADR 0006: ядро остаётся DSP-free, отчёт получает аддитивные поля.

## 9. Ссылки

- [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md) — D34/NG9.
- [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9.3 (FR-MM-17, FR-MM-2/NG9), §3.13 / §5.6 R6 (R6-7 отчёт).
- [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §5.5 (P5-3.1).
- [`PLUGIN_SET.md`](PLUGIN_SET.md) — критерий «моно-совместимость» кандидатов.
- [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1 — «как не делать», моно-проверка.
- [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) `[5-3]`.
