# Ручное тестирование concert-prep: Open, фейдеры 0.1 дБ, моно-VU (+ P5 стерео-ширина — backlog)

Практический чек-лист ручной приёмки пакета **concert-prep** (`PLAN_STUDIO_LEVEL.md` §4.5,
`STUDIO_SPEC.md` 1.18.0: **FR-CAP-28** Open, **FR-MX-9** фейдеры, **FR-MET-1** моно-VU; статусы —
`EPIC9_GAPS.md` §5.4w). Основа: `src/ui/ConcertRecordDialog.{h,cpp}`,
`src/ui/MainComponent.{h,cpp}`, `src/ui/FaderDragMath.h`, `src/ui/MixerPanel.{h,cpp}`,
`src/ui/InputsTracksPanel.cpp`, `src/ui/MixerMeterModel.h`, `src/ui/CompactMeters.cpp`,
`src/studio/Session.cpp` (`beginConcertRecording`, `record`, `endConcertRecording`),
`src/studio/ConcertRecording.cpp` (`finalize`, `classifyForFinalize`, `planned`).

> **Статус: доставлено в `main` — merge `4f71621`** (`merge: concert-prep — concert session
> Open, 0.1 dB faders, mono input meters`; `--no-ff --signoff`), ветка `feat/concert-prep` от
> `76cbf02`: `d390741` + фикс `2caa5d0` (`fix(studio): keep prepared Open session on device
> loss; wheel/save edge cases`). Ревью: `approve with comments` на `d390741` (Major
> deviceLost-idle + 2 minor) → **`approve` на `2caa5d0`**. **Гейт 2 на `2caa5d0`:** Release
> **12/12** (`341.26 s`), ASan **12/12** (`390.72 s`) на 105. **Установлено devops 2026-12-19**
> (P3 `76cbf02` + concert-prep `4f71621`, docs-состояние `be80300`): Release-сборка
> `scripts/local-macos-build.sh --jobs 4` (configure 9 s, build 241 s, ccache 411/784 = 52.42 %),
> `--version` `raw-radio-studio 0.1.3 (JUCE 9.0.3, Tracktion Engine 3.5.0)`, Info.plist 0.1.3;
> **dmg** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 921 825 B**, mtime **2026-12-19
> 14:14:51 MSK**, sha256 `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220`
> (`hdiutil verify` VALID, `make-dmg` exit 0); **бинарь** `/Applications/raw-radio-studio.app/
> Contents/MacOS/raw-radio-studio` — **32 201 984 B**, sha256
> `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91`, `--version` 0.1.3 (exit 0),
> quarantine снят, **GUI не запускался — installed — awaiting owner acceptance** (владелец ещё не
> принимал). Rollback: `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T111459Z/`
> — прежняя установленная сборка, фактический бинарь `6d22210f…` (расхождение с ранее
> задокументированной `9ba8bdde…`). В установленном бинаре: `Concert_OpenButton`/
> `Main_ConcertSessionOpened`/`FaderDragMath`/`MixerMeterModel`.

**Безопасность:** всё делать на **копиях/во временном каталоге** `$TMPDIR/raw-radio-concert-prep/`;
боевой `~/concerts/concert-2026-12-12` (и его `studio/`) и новый концерт **не трогать**.

```bash
W="$TMPDIR/raw-radio-concert-prep"; mkdir -p "$W"
# открывать/записывать только в $W/... (каталог-назначение выбирается в диалоге)
```

**Что нужно:** аудиоустройство с входами (XR18 или любой интерфейс, ≥2 входов), 2–3 входа с
сигналом, достаточно места на диске.

---

## 1. Open — подготовка сессии без старта записи (FR-CAP-28)

- [ ] **Диалог:** в «Record a concert session» три кнопки — **`[Open] [Record] [Cancel]`**
      (RU: `Открыть` / `Записать` / `Отмена`); тултип `Open` = `Concert_OpenTip` (EN `Prepare the
      session, channels and files without starting the recording; press Record to start` / RU
      «Подготовить сессию, каналы и файлы без старта записи; запись начнётся по кнопке Record»).
- [ ] **Disabled-условия:** при невалидной настройке (пустое название, дубли ролей, нет входов)
      и при нехватке места на диске **Open** недоступна так же, как `Record`.
- [ ] **Подготовка (`Open`):** нажать `Open` (каталог-назначение — `$W`). Создаётся
      `<назначение>/<slug>/`: `record.json` v3, `audiofiles/`, `journal.jsonl`,
      `studio/session.tracktionedit`, `studio/notes.json`; треки-каналы с ролями (mono, input
      mapping, арм, консоль-мониторинг, 24 бит/48 кГц).
- [ ] **Запись НЕ началась:** транспорт не в `record`, take-файлы `audiofiles/NN_<role>.wav` не
      появляются/не растут, HUD не `REC`.
- [ ] **Статус:** `Concert session ready: {n} channel(s). Press Record to start.` (RU при
      `Русский`: «Концертная сессия готова: каналов - {n}. Нажмите Record для старта.»);
      `{n}` = число каналов.
- [ ] **Панели:** Inputs/Tracks показывает запланированные каналы; HUD показывает число каналов
      (без `REC`); уровни входов живые.
- [ ] **Старт с транспорта:** нажать транспортную кнопку **Record** → запись стартует в **той же**
      подготовленной сессии (новый каталог/новая сессия не создаются), HUD `REC`, файлы растут,
      статус `Recording concert session: {n} channels` (RU: «Запись концертной сессии: {n}
      каналов»).
- [ ] **Лимит длительности:** задать `Duration` (например 1 мин), `Open` → транспортный `Record` →
      по истечении лимита тейк останавливается/сообщается как раньше (то же поведение, что при
      `Record` из диалога).
- [ ] **`Record` в диалоге не изменился:** `Record` = подготовка + немедленный старт тейка (как до
      concert-prep).
- [ ] **Отмена/закрытие без записи (`planned`):** `Open` → отмена/закрытие без `Record` (или
      закрытие сессии без старта тейка). Ожидается `record.json`:
      - `status: "planned"` (валидный enum cm schema DATA-04; **не** `failed`/`channel-error`),
        `degradedReason` пуст, `repair.required: false`, `files[]`/`clips[]` пусты,
        `journal.jsonl` содержит `stop` со `status: planned`;
      - `cm-record status`/`cm import --recording` на таком каталоге: **отклоняет как
        `recording-planned`** (импортировать нечего) — зафиксировать фактический вывод CLI.
      - **Тейк начался, но 0 кадров** (например, запись стартовала и сразу остановлена до аудио) —
        по-прежнему `status: failed`, `degradedReason: channel-error` (регресс-проверка).
      - **Потеря устройства на подготовленной Open-сессии** (фикс `2caa5d0`): сессия остаётся
        подготовленной (`planned`, без `device-lost`/`failed`), если тейк не начинался.
- [ ] **Клавиатура в диалоге:** `Enter` = `Record`, `Esc` = `Cancel`; **внутри текстового поля**
      (`Concert`/`Slug`/`Duration`) проверить, не перехватывают ли `Enter`/`Esc` сам `TextEditor`
      (если да — зафиксировать как известное поведение / follow-up ревью).
- [ ] **Ключи/ASCII:** `python3 tools/check_ui_ascii.py src --i18n` — OK (EN-таблица ASCII, RU — в
      `UiTranslationsRu.cpp`; 3 новых ключа).

---

## 2. Фейдеры: колесо и тонкое перетаскивание, шаг 0.1 дБ (FR-MX-9)

Стенд: микшер с 2+ треками и мастером, панель **Inputs/Tracks** с треками; активная сессия с
volume-кривой для проверки.

- [ ] **Колесо над track gain (микшер):** один щелчок колеса (notched) меняет значение ровно на
      **0.1 дБ**; чтение в дБ/`-inf` совпадает с фактическим. Над `master gain` и `record trim` —
      тоже 0.1 дБ за щелчок.
- [ ] **Тачпад (smooth):** плавное скроллирование накапливается (масштаб ×8, остаток
      переносится) — мелкие движения не теряются, значение идёт шагами 0.1 дБ.
- [ ] **Mute-detent:** колесо вверх из `-inf` (mute) выводит на нижнюю ступень + один шаг; колесо
      вниз из mute оставляет mute.
- [ ] **Один save на жест:** серия щелчков колеса (burst) сохраняет проект **один раз** через
      ~400 мс после последнего события (debounce), а не на каждый щелчок; undo-шаг — один на
      жест/сессию (проверить `Cmd+Z` и отсутствие лавины записей/автосохранений).
- [ ] **Перетаскивание:** относительное — от точки нажатия, **0.1 дБ/px**, квантование к 0.1 дБ,
      clamp по диапазону; один drag = один save на mouse-up; **jump-to-click** в микшере
      сохранён (клик по фейдеру прыгает в точку).
- [ ] **Volume-слайдер Inputs/Tracks:** колесо ±0.1 дБ; перетаскивание тоньше
      (`setSliderSnapsToMousePosition(false)`, чувствительность 1000 → полный диапазон ~72 дБ на
      1000 px), квантование 0.1 дБ; **клик по слайдеру больше не прыгает** в точку клика;
      один save на wheel-burst (debounce).
- [ ] **Воспроизведение с volume-кривой:** колесо над фейдером трека при играющей curve идёт
      через `offsetTrackVolumeAutomation` (один жест = одна транзакция/сейв; ошибка — notice).
- [ ] **Не изменилось:** закон фейдера (FR-MX-1: −40…+6, unity ≈ 0.87, mute-detent), диапазоны,
      S-кривая trim (FR-CAP-25). **Ограничение:** `makeup` в диалоге — без колеса, шаг 0.5 дБ (не
      трогался).
- [ ] Колесо не перехватывает скролл списка/панели вне фейдера/слайдера и не двигает таймлайн-зум.

---

## 3. Метры стрипов: моно-VU (FR-MET-1 — дефект закрыт)

Стенд: сессия с (а) моно-входовым треком (`InputLayout::Mono`, в т.ч. концертная сессия),
(б) стерео/мультиканальным треком, (в) мастером, (г) шиной-return.

- [ ] **Моно-входовой трек / концертный моно-канал:** в микшере — **одна** колонка метра на всю
      ширину (не две одинаковые L/R).
- [ ] **Стерео/multi-трек и return-шина:** две колонки L/R с независимым peak hold и клипом.
- [ ] **Мастер:** L/R — две колонки.
- [ ] **`CompactMeters`:** моно → одна полоса; stereo/multi → две.
- [ ] **`InputsTracksPanel`:** одна полоса на строку входа.
- [ ] **Регресс:** живые входы при записи/арме, peak hold/clip, `mixer meter: mono input strips
      paint one column, stereo and master two` (unit) зелёный.

---

## 4. Стерео-спред / ширина (P5 — **backlog**, после основных работ)

Чек-лист заполняется при старте пакета **P5** (`PLAN_STUDIO_LEVEL.md` §5.5, FR-MM-17, D34):

- [ ] *(planned)* внешний плагин из курируемого набора установлен пользователем (не бандлится),
      виден в скане, хостится в цепи трека / return-шины / мастера, state round-trip в сцену v3;
- [ ] *(planned)* свой плагин (Haas / channel delay / doubler) из отдельного репозитория
      установлен пользователем, хостится так же, **не входит в поставку**;
- [ ] *(planned)* параметры amount / delay / decay / mono compatibility работают; **моно-сумма**
      проверена на каждом источнике (трек, шина, мастер) — без схлопывания/гребёнки;
- [ ] *(planned)* пер-секционное применение — только через автоматизацию параметров (P2-2) /
      редактирование, отдельного механизма нет.

---

## 5. Регресс и приёмка

- [ ] **Локальные числа (`2caa5d0`, финал, `[прогон]`):** автор — fast-set **3/3**, unit
      **219 / 83 231**, integration `concert Open*,concert recording*` **8/172**,
      `check_ui_ascii.py src --i18n` OK, `add_test` = **12** (на `d390741`: unit 219 / 83 191,
      `concert Open*` 2/46); ревьюер — integration `concert Open*` **4/4 (76 assertions)**.
      Новые тесты: unit — `ConcertRecorder: Open without a take finalizes as planned and keeps
      files intact`, `fader drag/wheel: 0.1 dB wheel step, trackpad accumulation, fine drag`
      (4 subcase), `mixer meter: mono input strips paint one column, stereo and master two`;
      integration — `concert Open: a prepared session starts no take and closes as planned`,
      `concert Open: transport Record starts the take later in the same session` (+ фикс-кейсы
      `2caa5d0`: подготовленная Open-сессия сохраняется при потере устройства; wheel/save
      edge cases).
- [ ] `scripts/local-macos-build.sh --test` → fast-set 3/3.
- [ ] **Гейт 2 на `2caa5d0`:** Release **12/12** (`341.26 s`) + ASan **12/12** (`390.72 s`).
- [ ] `grep -c add_test CMakeLists.txt` = **12**; `python3 tools/check_ui_ascii.py src --i18n` OK.
- [ ] Существующие сцены/рецепты (`~/concerts/concert-2026-12-12` — только чтение/копия) не
      затронуты; `record.json` v3 для обычной записи не меняет формат (добавлено только
      `planned` для незапущенного тейка).
- [ ] Ревью `code-reviewer` — `approve` на `2caa5d0` (на `d390741` — `approve with comments`:
      Major deviceLost-idle + 2 minor); мерж DCO `4f71621`; статус в `EPIC9_GAPS.md` §5.4w —
      delivered.
- [ ] **Открытые follow-up'ы (не блокеры; `EPIC9_GAPS.md` §5.4w, `HANDOFF_MIX_MASTERING.md`
      §7.14):** `Enter`/`Esc` в `ConcertRecordDialog::keyPressed` при фокусе в `TextEditor` (JUCE
      потребляет Return/Esc — проверить/`KeyListener`); ранний транспортный Record после Open до
      `isConcertRecordingReady()` даёт «still initialising» (может понадобиться второе нажатие);
      `makeup` слайдер без wheel/шаг 0.5; `concertTakeStartedMs`/`concertLimitMinutes` фактически
      не читаются (nit); `InputsTracksPanel` destructor flush `save()` на закрытой сессии (nit).
