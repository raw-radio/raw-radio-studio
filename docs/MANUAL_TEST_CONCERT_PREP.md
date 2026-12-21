# Ручное тестирование concert-prep: Open, фейдеры 0.1 дБ, моно-VU (+ P5 стерео-ширина — backlog)

Практический чек-лист ручной приёмки пакета **concert-prep** (`PLAN_STUDIO_LEVEL.md` §4.5,
`STUDIO_SPEC.md` 1.18.0: **FR-CAP-28** Open, **FR-MX-9** фейдеры, **FR-MET-1** моно-VU; статусы —
`EPIC9_GAPS.md` §5.4w). Основа: `src/ui/ConcertRecordDialog.{h,cpp}`,
`src/ui/MainComponent.{h,cpp}`, `src/ui/FaderDragMath.h`, `src/ui/MixerPanel.{h,cpp}`,
`src/ui/InputsTracksPanel.cpp`, `src/ui/MixerMeterModel.h`, `src/ui/CompactMeters.cpp`,
`src/studio/Session.cpp` (`beginConcertRecording`, `record`, `endConcertRecording`),
`src/studio/ConcertRecording.cpp` (`finalize`, `classifyForFinalize`, `planned`).

> **Доставлено (`061a89e`) и установлено (devops 2026-12-19):** пакет **concert-retake-collapse**
> (`be13c87`: FR-CAP-29 retake, FR-MX-10 сворачивание Inputs/Tracks) — см. **§3a**; в
> установленной сборке `4ce12769…` (dmg `134cceae…`, 14 932 721 B, mtime 2026-12-19 15:46:47 MSK) —
> **installed — awaiting owner acceptance**. **Последняя установленная сборка — `f52f156`**
> (devops, 2026-12-21: P2 1a–1d (automation core/recipe v4/modes+write-on-move/lane UI) + P3 `76cbf02`
> + concert-prep `4f71621` + retake/collapse `061a89e` + recorder hotfix `5bec73a`; build
> `scripts/local-macos-build.sh --jobs 4` — `build ok in 2206s` (configure 10 s, всего 36:57),
> ccache 527/865 hits (37.86 %), cache 0.8/5.0 GB; dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg`
> — **15 024 934 B**, mtime **2026-12-21 18:37:34 MSK**, sha256
> `3335bcd6418876c426e315aa3bb492e9a072204f6ac0fd7650c8a5c8011c54f6`, `hdiutil verify` exit 0
> VALID; бинарь — **32 420 704 B**, mtime Dec 21 18:34:40 2026, sha256
> `51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b` (= сборка = внутри dmg),
> `--version` 0.1.3, Info.plist 0.1.3/0.1.3, quarantine снят, том отмонтирован, **GUI не
> запускался — installed — awaiting owner acceptance**; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261221T151534Z/` —
> прежняя `5bec73a`, бинарь `f1a69853…`, 32 225 024 B, 0.1.3; старые 12 бэкапов не тронуты);
> блок «Установлено devops 2026-12-19 (P3+concert-prep)» ниже — история.
>
> **Статус base-пакета: доставлено в `main` — merge `4f71621`** (`merge: concert-prep — concert session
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

## 3a. Пакет concert-retake-collapse: retake финализированного тейка и сворачивание Inputs/Tracks (**доставлено merge `061a89e`, установлено devops 2026-12-19**)

> **Статус:** **доставлено** merge `061a89e` (ветка `feat/concert-retake-collapse`, `be13c87`, от
> `main` `f616862`; ревью `approve with comments` на `be13c87`, блокеров нет; гейт 2 на
> `be13c87`: Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`). **Установлено devops 2026-12-19**
> (dmg `134cceae…`, 14 932 721 B, mtime 15:46:47 MSK; бинарь `4ce12769…`, 30.7M, `--version`
> 0.1.3; `installed — awaiting owner acceptance`, позже вошло в сборку `5bec73a` 2026-12-20:
> бинарь `f1a69853…`, dmg `76a148de…`, `installed — awaiting owner acceptance`) — изменения есть
> в установленной сборке.
> **FR-CAP-29** (retake), **FR-MX-10** (сворачивание панели); новые ключи
> EN/RU: `Concert_RetakeTitle` (`Start recording again?` / `Начать запись заново?`),
> `Concert_RetakeBody` (`Old clips will be overwritten.` / `Старые клипы будут перезаписаны.`),
> `Inputs_CollapseTip` (`Collapse the Inputs/Tracks panel` / `Свернуть панель входов/треков`),
> `Inputs_ExpandTip` (`Expand the Inputs/Tracks panel` / `Развернуть панель входов/треков`).
> Код: `src/studio/Session.cpp` (`retakeConcertRecording`), `src/studio/ConcertRecording.cpp`
> (sessionId-guard hash-pass), `src/ui/MainComponent.{h,cpp}` (`requestRecord`,
> `retakeConcertTake`, `startConcertTakeWhenReady`), `src/ui/InputsTracksPanel.{h,cpp}`,
> `src/studio/InputTrackLayout.h` (`inputsPanelHeight`, `collapsedPanelHeight = 30`).

### 3a.1. Retake концертного тейка (FR-CAP-29)

**Подготовка:** концертная сессия в `$TMPDIR/raw-radio-concert-prep/` с **финализированным**
тейком (записали и остановили); в папке сессии рядом лежит посторонний файл-«свидетель»
(например `foreign.txt`) и лишний файл в `audiofiles/`.

- [ ] **Подтверждение:** нажать транспортную **Record** (или **`R`** на клавиатуре) →
      диалог-вопрос `Start recording again?` / «Начать запись заново?», текст `Old clips will be
      overwritten.` / «Старые клипы будут перезаписаны.», кнопки `OK` / `Cancel` (RU при
      русском UI).
- [ ] **Cancel:** `Cancel` (или закрытие/Esc диалога) → ничего не изменилось: старый тейк, файлы
      и клипы на месте; запись не началась.
- [ ] **OK → перезапись:** `OK` → сессия пересобирается **в той же папке**: старые клипы
      удалены, новый Edit без клипов, курсор в 0; `record.json`/`journal.jsonl` свежие,
      плановые `audiofiles/NN_<role>.wav` заменяются, `audiofiles/.take/` очищен; треки/роли/
      арм/консоль-мониторинг заново; запись стартует (статус `Recording concert session: {n}
      channels`); **посторонний файл `foreign.txt` и чужие файлы в `audiofiles/` сохранены**.
- [ ] **После записи:** новый тейк финализируется как обычно (`completed`, равные длины
      каналов); повторный **Record/`R`** снова показывает тот же диалог (можно делать retake
      повторно).
- [ ] **Отказ по устройству (до удаления):** перед `OK` отключить входное устройство (или
      открыть устройство без нужных каналов) → `OK`: статус-ошибка (про устройство/каналы),
      **старый финализированный тейк и его файлы целы** (ничего не удалено); вернуть устройство и
      повторить.
- [ ] **Отказ по диску/папке:** предпроверки идут до удаления (`checkFreeSpace`,
      `root.hasWriteAccess`, каналы плана). *Интеграционно нехватка места не сымитирована* —
      проверить при возможности (только чтение/квота на копии), иначе зафиксировать как
      непокрытое; отказ по устройству покрыт.
- [ ] **До истечения записи:** пока идёт запись — Record/Stop ведёт себя как раньше (Stop
      останавливает и финализирует); диалог retake не показывается.
- [ ] **Open-сессия (не финализирована):** `Open` → транспортный `Record` → **без диалога**,
      обычный старт тейка (FR-CAP-28 поведение не изменилось).
- [ ] **Обычная студийная сессия:** `Record` (кнопка/`R`) диалога **не показывает**, пишутся
      новые тейки с курсора как раньше; удаление клипов вручную retake не запускает.
- [ ] **Реальный AlertWindow в headless не автоматизирован** — проверять вручную на dmg/сборке
      после мержа; в headless покрыты `retakeConcertRecording` (перезапись/сохранение чужих
      файлов, отказ по потере устройства) — тесты ниже.
- [ ] **Хэш-пасс:** после retake старый фоновый проход (пересчёт sha) не перезаписывает свежий
      `record.json` (guard по `sessionId`) — проверить, что `record.json` нового тейка не
      откатывается к старому.

### 3a.2. Сворачивание панели Inputs/Tracks (FR-MX-10)

- [ ] **Шеврон в заголовке** панели Inputs/Tracks (в студийной сессии — вкладка `Inputs`;
      в концертной панель показана всегда): тултип развёрнутого «Свернуть панель входов/треков»
      (`Collapse the Inputs/Tracks panel`), свёрнутого — «Развернуть панель входов/треков».
- [ ] **Свёрнутая:** панель — только полоса-заголовок **30 px** (`collapsedPanelHeight`),
      контролы (`Monitor`/`Gate`/`Rebuild` и пр.) и оба списка скрыты; аранжировка получает
      освободившееся место (высота по `inputsPanelHeight(collapsed, preferred, bottom, concert)`;
      для свёрнутой — 30 px без резерва 8 px); обновление строк на 20 Гц не крутится (только
      заголовок).
- [ ] **Развёрнутая:** старые правила высоты — концертная `min(preferred, max(80, bottom/2))`,
      студийная `min(preferred, max(80, bottom − 120))` (120 px floor аранжировки); содержимое
      возвращается.
- [ ] **Persist:** перезапуск приложения — состояние запоминается (`ui.inputsCollapsed`, default
      `false`, app `PropertiesFile`; в проект/Edit не пишется).
- [ ] **Оба режима:** работает в концертной сессии и в студийной (когда панель показана через
      вкладку `Inputs`); в концертной сворачивание/разворачивание не ломает каналы/треки.

### 3a.3. Автотесты и факты пакета (ветка `be13c87`)

- [ ] **Локально (автор, `[прогон]`):** fast-set **3/3**, `check_ui_ascii.py src --i18n` OK,
      `add_test` = **12**; unit — `Inputs/Tracks bottom-panel height: expanded rules and collapsed
      header strip`, `ui text: concert retake and inputs collapse strings`; integration
      (targeted на 105) — `concert retake*`: **2 passed / 89 assertions**; `Inputs/Tracks panel:
      manual collapse*`: **1 passed / 13 assertions**. Новые integration-кейсы: `Inputs/Tracks
      panel: manual collapse hides the lists and notifies`, `concert retake: replaces the
      finalized take in the same folder and keeps foreign files`, `concert retake: device loss
      refusal keeps the finalized take intact`.
- [ ] **Гейт 2 на `be13c87`:** Release **12/12** (`350.12 s`) + ASan **12/12** (`397.84 s`); ревью
      **`approve with comments` на `be13c87`** (блокеров нет); merge `061a89e`; установлено
      devops 2026-12-19 (dmg `134cceae…`, бинарь `4ce12769…`, awaiting owner acceptance).

### 3a.4. Открытые follow-up'ы ревью `approve with comments` на `be13c87` (не блокеры)

- `startConcertTakeWhenReady` не проверяет `session.isRecording()` перед `session.record()` —
  двойной Record после retake в 200-мс окне до тика может вызвать `record()` дважды (guard
  `if (session.isRecording()) return;`).
- `ConcertRecording.cpp` hash-pass: узкое TOCTOU-окно между проверкой `sessionId` и атомарной
  записью `record.json` (follow-up: мьютекс/джойн hash-pass при retake).
- `Session.h` комментарий «On any failure … old take/files stay untouched» верен только для
  префлайтов (после `endConcertRecording()` фаза необратима) — поправить формулировку.
- `InputsTracksPanel`: `addInputButton`/`addTrackButton` явно скрывать в
  `applyCollapsedVisibility` (сейчас скрыты через viewport'ы).
- Тест-гэпы: hash-pass `sessionId`-гард не покрыт тестом (`synchronousHashes=false` +
  устаревший проход); `MainComponent` `AlertWindow`/`requestRecord` автотестом не покрыт
  (ручная проверка).
- Nit: `Concert_RetakeBody` EN `Old clips will be overwritten.` — фактически файлы тейка
  удаляются/заменяются (формулировка; оставить как решение владельца).
- Маркеры старого тейка в `studio/notes.json` перезаписываются пустым набором нового Edit —
  ожидаемо при замене тейка.
- Disk-guard нехватка места не сымитирована интеграционно (валидация до удаления через
  `plan.checkFreeSpace`; отказ по устройству покрыт).
- Редкий сбой удаления файла после `endConcertRecording` оставит сессию не-концертной
  (диск/write проверены заранее).
- Реальный `AlertWindow` в headless не автоматизирован — ручная проверка; `ui.inputsCollapsed`
  не должен попадать в проект/Edit.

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

## 6. Регресс recorder hotfix (FR-CAP-30 prealloc delta + FR-CAP-31 channel lock) — **доставлено merge `5bec73a`, установлено devops 2026-12-20; приёмка на установленной сборке**

> **Статус:** доставлено merge `5bec73a` (`feat/recorder-hotfix`: `d1a2588` + фикс `6de3bc3`, от
> `main` `2fa9068`; дельта-ревью `approve with comments` на `6de3bc3`, блокеров/мажоров нет;
> гейт 2 на `6de3bc3` Release **12/12** `352.61 s` + ASan **12/12** `401.86 s`); **dmg/установка —
> DONE (devops, 2026-12-20):** сборка `5bec73a` — dmg `76a148de…` (14 936 030 B, mtime 2026-12-20
> 21:52:15 MSK, sha256 `76a148dea11c65d4b5f7a8507d0388e5891178635c68c170d58bd477486686f3`, verify
> VALID), бинарь `f1a69853…` (32 225 024 B, mtime 2026-12-20 21:52:08, sha256
> `f1a698533bd114c16cc541a7b6516df92ea68172b73774ce98fd415fc918d05e`, `--version` 0.1.3,
> quarantine снят, GUI не запускался) — **installed — awaiting owner acceptance**; rollback —
> `…20261220T185225Z/` = прежняя `061a89e` (`4ce12769…`). Hotfix есть в установленной сборке.
> Факты/замеры — `EPIC9_GAPS.md` §5.4y, `PLAN_STUDIO_LEVEL.md` §2b, `STUDIO_SPEC.md` 1.20.0
> (FR-CAP-30/31). Приёмка — на этой сборке (владелец ещё не принимал).

**Prealloc delta и освобождение хвоста (FR-CAP-30):**
- [ ] **Длинная запись (headless ≥ 2–10 мин, 2+ канала; и на реальном длинном тейке):** во
      время роста `st_blocks × 512` держится в пределах резерва (хвост ≤ ~один шаг 5–15 мин на
      канал), а не растёт сотнями GiB; замер автора: mac 2×60 s до finalize
      `size=14 504`, `allocated=8 658 944` → после `16 384`; Linux после `16 384`; симуляция
      2 ч — max хвост 15 мин/канал (`129 600 000 B`), 13 каналов ≈ `1.569 GiB`.
- [ ] **После Stop/finalize:** для каждого `audiofiles/*.wav` `st_blocks × 512 ≈ logical size`
      (у автора `16 384` байт), `du` ≈ `record.json` размерам; SHA-256 логических байтов не
      изменился (reclaim `ftruncate(size+1)`→`ftruncate(size)`; Windows — no-op). Проверить обе
      ветки финализации: single-segment и multi-segment assembly.
- [ ] **Reclaim best-effort (`6de3bc3`):** read-only файл тейка (reclaim не может открыть/обрезать)
      → `finalize` оставляет канал `completed`, SHA-совпадает, в warnings — `Could not open … left
      intact`; fail-closed только если размер остался `size + 1`.
- [ ] **Рост на Linux:** `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore + delta)` идемпотентен,
      не накапливает (замер автора Linux `75 603 968`); на macOS `F_PREALLOCATE`+`F_PEOFPOSMODE`
      получает `fst_length = delta` (`F_ALLOCATEALL`).

**Channel lock (FR-CAP-31):**
- [ ] **Во время записи/Open (lock активен от `begin`/Open до `finalize`):** клики по `Rec`/`On`/
      `Arm`/`Input ▾`/remove/remove unused в Inputs/Tracks отклоняются; контролы
      возвращаются в исходное состояние, в статусе — локализованное сообщение
      `Concert_ChannelLockedStatus` (RU: «Во время концертной записи все каналы пишутся до Stop;
      остановить отдельный канал нельзя - это обрежет остальные.», EN: `During a concert take
      every channel records until Stop; stopping one channel would trim the others.»).
- [ ] **Разрешено во время записи:** transport **Stop**, trim, mute/solo, pan/gain, маркеры,
      MON/MAIN routing, переименование трека, model volume/pan — работают как раньше.
- [ ] **Undo/Redo под lock (`6de3bc3`):** `Cmd+Z`/кнопка **Undo** (и Redo) во время Open/записи →
      отклоняются с локализованным `Concert_ChannelLockedStatus`, стек не меняется, треки/запись
      не ломаются; `canUndo == false` после `begin` (план не undoable); после Stop/finalize undo
      правки маркера не удаляет треки/маппинг.
- [ ] **После Stop/finalize:** lock снят — правки состава/ролей/входов/вооружения (и retake/новая
      сессия) снова работают; остановка канала больше не нужна (канал не остановить в тейке).
- [ ] **Состав до старта:** изменение набора/ролей/входов доступно до `begin` (диалог/Open) и
      после окончания тейка; в концертном тейке все запланированные каналы пишутся до Stop.

**Автотесты и числа (`d1a2588`, автор, `[прогон]`):**
- [ ] Unit: `concert prealloc planning reserves only the delta and keeps a bounded tail
      (FR-CAP-30)`, `concert finalize releases the preallocated tail on every channel (FR-CAP-30 /
      FR-FILE-08)`, `concert finalize releases preallocated tails on the multi-segment path
      (FR-CAP-30)`, `concert prealloc growth reserves only the delta on a real file (FR-CAP-30)`,
      `concert guards: lock lifetime and channel-affecting model diffs (FR-CAP-31)`.
- [ ] Integration: `concert recording: the channel lock refuses stopping or remapping channels
      until finalize (FR-CAP-31)` (88 assertions); UI integration `Inputs/Tracks panel: a concert
      lock refusal restores the controls and reports the locked status` (29 assertions).
- [ ] На `d1a2588`: Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK, `add_test = 12`; Linux
      105 Release — unit **226 / 83 969**, полный `ctest -C Release` **12/12 (353.89 s)**. На
      **`6de3bc3`**: Mac fast-set 3/3; unit prealloc/guard 5 кейсов / 183 assertions; targeted
      integration channel-lock **108/108**, panel **29/29**; Linux Release — unit **227 / 83 921**,
      channel-lock 108/108, panel 29/29, `--i18n` OK, `add_test = 12`; **гейт 2 на `6de3bc3`**:
      Release **12/12 (`352.61 s`) + ASan 12/12 (`401.86 s`)** (первый ASan упал на stale
      `test_studio.cpp.o` со старым enum — не код; после пересборки 12/12).
- [ ] **Follow-up (не блокеры):** `setRoutingModel` (пресет матрицы) не блокируется (REC-ячейки
      матрицы — аудит; diff-guard при функциональном REC); `reclaimFilePrealloc` меняет размер
      `size → size + 1 → size` (APFS/Linux ок, SHA не страдает; Windows no-op); полный integration
      на Mac невозможен (CoreAudio headless) — новые тесты прошли на Linux 105.
- [ ] **На установленной сборке `5bec73a`:** приёмка владельцем этого чек-листа (dmg
      `76a148de…`, бинарь `f1a69853…`; статусы FR-CAP-30/31 — `STUDIO_SPEC.md` 1.20.0 delivery
      note, `EPIC9_GAPS.md` §5.4y, `PLAN_STUDIO_LEVEL.md` §2b/§7); владелец ещё не принимал.
