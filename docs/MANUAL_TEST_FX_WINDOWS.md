# Ручное тестирование P0: FX fit-or-hide, окна FX/Markup, persist «Scenes follow regions»

Практический чек-лист ручной приёмки **пакета P0** (`PLAN_STUDIO_LEVEL.md` §1, коммиты
`ce31589` → `2827807`, merge `c877ab9`): P0-1 — fit-or-hide нативного редактора FX, P0-2 —
перетаскивание/ресайз окон FX и Markup с persist геометрии, P0-3 — persist «Scenes follow
regions» и восстановление сцены активного региона. Основа: [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md)
§1, [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) §0/§1.1/§1.4.1/§5, `src/ui/OverlayWindowGeometry.h`,
`src/ui/FxWindowModel.h`, `src/ui/FxPanel.cpp`, `src/ui/MarkerListPanel.cpp`,
`src/ui/MainComponent.cpp`, `src/studio/RegionSceneController.{h,cpp}`.

**Сборка:**

| Что | Значение |
|---|---|
| Приложение | `/Applications/raw-radio-studio.app` (версия **0.1.3**) |
| Артефакт P0 | реквизиты `dist/*.dmg`/бинаря — **см. `HANDOFF_MIX_MASTERING.md` §1** (заполняется после сборки/установки P0-кандидата; sha не придумывать; предыдущая установленная C3-сборка — 2026-12-16, sha256 `81ac5706…`) |
| Проверка версии | `raw-radio-studio --version` → `raw-radio-studio 0.1.3  (JUCE 9.0.3, Tracktion Engine 3.5.0)` |
| Откат | путь rollback появится в `HANDOFF` §1 после установки P0-кандидата |

> **Как понять, что установлена сборка с P0:** откройте FX на треке с внешним плагином и
> **уменьшите окно FX** — должен появиться не «вылезающий» нативный редактор, а карточка
> `Editor WxH does not fit` / `Enlarge the FX window or use Open in window.`; окно FX/Markup
> должно перетаскиваться за заголовок. В C3-сборке без P0 (бинорь `81ac5706…`) этого нет —
> установите P0-кандидата (или соберите из `c877ab9`).

---

## 1. Безопасность и подготовка

> **НЕ трогать боевой `~/concerts/concert-2026-12-12`** — ни в GUI, ни CLI. Все проверки — на
> копиях в `$TMPDIR`; `raw/` в копиях read-only, меняется только `studio/` и настройки приложения.

```bash
export WORK="${TMPDIR%/}/raw-radio-p0"
mkdir -p "$WORK"
export APP="/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
"$APP" --version
shasum -a 256 "$APP"        # сверить с HANDOFF §1 (P0-кандидат; без выдуманных sha)

# маленькая копия (109 MB, 3 трека mic/room_l/room_r, 231.408 с)
cp -R ~/concerts/rap-061226-nik-7 "$WORK/rap-p0"
```

Создайте два региона так, чтобы регион A начинался в 0 (удобно для restore при старте):
`--add-region 0:10 --add-region 20:30` (секунды; пишет только `studio/` копии):

```bash
"$APP" --open-project "$WORK/rap-p0" --add-region 0:10 --add-region 20:30
# ожидается: ... authored: 0 marker(s), 2 region(s); exit 0
```

Для проверки на реальной сессии с 8/22 сценами можно сделать APFS-клон концерта
(`cp -Rc ~/concerts/concert-2026-12-12 "$WORK/concert-2026-12-12"`) — тяжёлый, но CoW; боевой
каталог не открывать. Для P0 достаточно малой копии.

Открыть копию: приложение → тулбар **Concert** (иконка `waveform`) → **Open concert session...** →
выбрать **`$WORK/rap-p0`** (не оригинал).

**Сначала сделайте бэкап настроек приложения** (для теста «старые настройки без X/Y»):
```bash
SETTINGS="$HOME/Library/Application Support/raw-radio-studio/raw-radio-studio.settings"
cp "$SETTINGS" "$WORK/settings.backup.xml"
```

**Три реальных плагина** для P0-1 (список — `"$APP" --list-plugins`; на этой машине 42 плагина):
возьмите (1) **VST3** `Michael Willis and Rob vd Berg | Dragonfly Hall Reverb`, (2) **AU**
`Apple | AUMatrixReverb` или `Apple | AUReverb2`, (3) ещё один плагин с собственным редактором из
списка (подойдёт `Apple | AUDynamicsProcessor` или `Apple | AUNBandEQ`; если у выбранного
редактор resizable — используйте его для проверки self-resize). Точные размеры редакторов
смотрите в карточке `Editor WxH does not fit`.

---

## 2. P0-1: fit-or-hide нативного редактора FX

- [ ] Выбрать трек `mic` (Track 1), открыть **FX** (кнопка в тулбаре или FX-чип на стрипе).
- [ ] Через **`Add plugin...`** вставить VST3 Dragonfly Hall Reverb (поиск → `Scan` при
      необходимости → строка `Michael Willis and Rob vd Berg / Dragonfly Hall Reverb (VST3)` →
      `Insert`). При вставке — отдельное окно не открывать (встроенный редактор).
- [ ] Выбрать Dragonfly в цепи: справа — встроенный редактор в рамке 1 px/inset 8; измерить/запомнить
      его размер (карточка покажет `Editor WxH does not fit`, если он уже не влезает).
- [ ] **Уменьшить окно FX** (тянуть край/угол, минимум 840×560) так, чтобы редактор перестал
      помещаться целиком. Ожидается:
  - нативный редактор **полностью исчезает** (ни одного пикселя за рамкой/за пределами окна FX
    и главного окна);
  - справа — карточка **`Editor WxH does not fit`** с текстом
    **`Enlarge the FX window or use Open in window.`**;
  - кнопка **`Open in window`** в шапке правой зоны остаётся активной и открывает отдельное
    окно плагина.
- [ ] **Увеличить окно FX** обратно — редактор **возвращается** в рамку без пересоздания (тот же
      инстанс; состояние/параметр, изменённый до уменьшения, сохранился).
- [ ] Повторить то же для AU-плагина (`AUMatrixReverb`/`AUReverb2`) и третьего плагина из списка:
      у каждого — увеличение окна возвращает редактор, уменьшение — карточка/скрытие, ничего не
      рисуется вне окна.
- [ ] **Resizable-редактор:** выберите плагин с resizable-редактором; если он поддерживает
      собственную ручку ресайза — растяните его за пределы viewport. Ожидается: после
      self-resize редактор скрывается карточкой `does not fit` (не вылезает); при возврате в
      границы — снова виден.
- [ ] **Ресайз главного окна:** при открытом FX с встроенным редактором уменьшите главное окно —
      окно FX clamp'ится в `reduced(20)`, редактор либо целиком влезает, либо скрывается
      карточкой; при возврате размера главного окна редактор снова виден.
- [ ] **`Open in window` / `Embed`:** при карточке `does not fit` нажмите `Open in window` —
      откроется отдельное окно плагина; `Embed` вернёт встроенный редактор (или карточку, если
      окно всё ещё мало); одновременно двух редакторов нет.
- [ ] **`Escape`** в хроме окна FX не должен ломать встроенный редактор/окно; `Esc` внутри
      редактора не закрывает окно FX (клавиши у плагина).

---

## 3. P0-2: drag/resize FX и Markup, `Esc`-отмена

### 3.1 Окно FX

- [ ] Потянуть окно FX за **пустую часть заголовка** (`FX - TRK n …`, не за чипы `Track | Clip`,
      `clipBox`, счётчик, кнопки): окно перемещается; порог начала drag — **3 px**; курсор —
      «рука». Перетащить к краю — окно остаётся целиком внутри главного окна (`reduced(20)`).
- [ ] Потянуть **левый/верхний край или угол** (6 px край / 12 px угол): окно ресайзится,
      **противоположное ребро закреплено**; минимум **840×560**; окно не выходит за главное окно.
- [ ] Во время drag или resize нажать **`Esc`** — жест отменяется, окно возвращается к полной
      **предыдущей** геометрии (и позиция, и размер); отменённый жест не сохраняется.
- [ ] Клик по контролу заголовка (чип/`clipBox`/кнопка) не начинает drag окна; кнопки работают.
- [ ] Временно уменьшить главное окно (чтобы окно FX clamp'илось) и вернуть его размер — окно FX
      возвращается к сохранённому пользовательскому размеру/позиции (не «сжалось навсегда»).

### 3.2 Окно Markup

- [ ] Открыть панель **`Markup`** (иконка-закладка в тулбаре).
- [ ] Потянуть за пустую часть заголовка/строку подписей (не за строки списка и кнопки) — окно
      перемещается; тянуть край/угол — ресайзится; минимум **420×280**, default **560×420**;
      clamp в `reduced(20)`; `Esc` во время drag/resize отменяет жест.
- [ ] Проверить, что строки/кнопки панели (`Add marker`, `Make region`, меню региона) работают
      после перемещения/ресайза.
- [ ] `PluginBrowser` и `RoutingPanel` в P0 не перетаскиваются/не ресайзятся — это P3 (ожидаемое
      поведение).

---

## 4. Persist геометрии между запусками и старые настройки

- [ ] Переместить и изменить размер окна FX (например, 1100×700 в точке (150, 120)), закрыть FX.
- [ ] Переместить/ресайзить окно Markup.
- [ ] Полностью закрыть приложение (**Cmd+Q**) и запустить снова; открыть копию сессии.
  - FX: окно открывается в той же позиции и того же размера (не по центру, не 1000×640).
  - Markup: то же — позиция и размер сохранены.
- [ ] Проверить настройки приложения (не проекта):
  ```bash
  grep -nE 'fxWindow|markupWindow|scenesFollowRegions' "$SETTINGS"
  # ожидаются ключи: ui.fxWindowX, ui.fxWindowY, ui.fxWindowWidth, ui.fxWindowHeight,
  # ui.markupWindowX, ui.markupWindowY, ui.markupWindowWidth, ui.markupWindowHeight
  ```
  В `studio/session.tracktionedit` этих ключей нет (геометрия — только app settings).
- [ ] **Старые настройки без X/Y:** закрыть приложение; из `$SETTINGS` удалить строки
      `ui.fxWindowX`, `ui.fxWindowY`, `ui.markupWindowX`, `ui.markupWindowY` (оставив Width/Height
      или удалив и их); запустить приложение → окна открываются **по центру** с сохранённым/
      дефолтным размером; мусорные значения (например, X=999999) — тоже центр/clamp, не
      вылетают за экран. После теста вернуть `$WORK/settings.backup.xml` при необходимости.
- [ ] `Esc`-отмена drag/resize не должна перезаписывать сохранённую геометрию (после рестарта —
      предыдущая сохранённая, а не отменённая).

---

## 5. P0-3: persist `Scenes follow regions` и восстановление сцены

На копии `$WORK/rap-p0` есть регионы A (0–10 с) и B (20–30 с). Сцена есть — сделайте её:

- [ ] В FX/пульте задайте заметное изменение микса (например, громкость трека 1 `mic` = −6 дБ
      или параметр built-in), откройте **Markup** → меню строки региона A → **`Store current mix
      as scene`**; ожидается `Stored mix scene on region "<label>".` и бейдж `scene`.
- [ ] Верните микс в исходное (0 дБ) или измените его, чтобы сцена A отличалась от текущего.
- [ ] В **Markup** включите тумблер **`Scenes follow regions`** вручную (при плейхеде в A):
      по плану ручное включение **сохраняет прежнее поведение** — снимает Base и **не меняет**
      текущий микс немедленно. Проверить, что микс не «прыгнул»; в настройках —
      `ui.scenesFollowRegions=1`.
- [ ] Закрыть приложение и запустить снова; открыть `$WORK/rap-p0` (Opening with setting ON):
  - при плейхеде/старте в регионе A (0–10 с) — применяется сцена A через `persist=false`
    (микс соответствует сцене A; статус `Scene: …`); `studio/session.tracktionedit` не
    переписан сценой (сравнить `shasum` до/после; `mix/regions/<id>.json` не изменён);
  - если плейхед в разрыве (например, после seek в 15 с), активного региона нет (`Base`),
    при входе в A/клике по строке A — сцена применяется на следующем `tick()`.
- [ ] Выключить тумблер **`Scenes follow regions`**, перезапустить — после открытия сессии тумблер
      **OFF**, поведение как раньше.
- [ ] Ручной тоггл снова ON → OFF → перезапуск: настройка сохраняет фактическое состояние
      (чекбокс/файл согласованы).
- [ ] Без настройки `ui.scenesFollowRegions` (удалить ключ из settings) — после открытия режим
      OFF (default), микс не меняется.
- [ ] **Ошибка восстановления:** если в копии подменить сцену на невалидную (или удалить
      обязательный плагин из сцены) — при открытии с ON показывается **одно** уведомление об
      ошибке, режим/настройка выключаются (чекбокс OFF), повторных попыток на каждом тике нет.
      (Если вручную неудобно — покрыто тестами `region scenes: an invalid scene fails once…`.)
- [ ] **Busy-дефер:** при активном офлайн-рендере (экспорт) загрузка/переключение сцены не
      применяется до безопасного тика; после завершения — применяется. (Покрыто тестом
      `region scenes: enabling keeps the mix, restoring applies the active region scene`.)

---

## 6. Автотесты (опционально)

```bash
scripts/local-macos-build.sh --test --jobs 4

# unit: 198 кейсов (новые P0: fx window fit / overlay geometry x3 / follow-regions setting)
./build-macos/raw_radio_studio_tests_artefacts/Release/raw_radio_studio_tests

# integration: новые P0-кейсы (region scenes restore/busy/gap/invalid; fx window size)
./build-macos/raw_radio_studio_integration_tests_artefacts/Release/raw_radio_studio_integration_tests \
  -tc="region scenes*,fx window*"
```

Ожидается: fast-set 3/3; unit **198** (по отчёту P0), `grep -c add_test CMakeLists.txt` = **12**,
`ui_ascii` OK. Новые unit-кейсы:
`fx window: editor host reports fit and hides a too-large editor`,
`overlay geometry: clamp keeps a window inside a shrinking area`,
`overlay geometry: header drag moves and edge resize respects the minimum size`,
`overlay geometry: missing or garbage keys fall back to the default centre`,
`region scenes: the follow-regions setting defaults off and tolerates garbage`; integration:
`region scenes: enabling keeps the mix, restoring applies the active region scene`,
`region scenes: restore in a gap keeps the base and switches when entering a region`,
`region scenes: a new edit while enabled restores the active scene and defers while busy`,
`region scenes: an invalid scene fails once and leaves the mode off on restore`
[файл: `grep TEST_CASE tests/test_studio.cpp tests/test_integration.cpp`]. Канонические числа —
гейт 2 (Linux, Release+ASan `ctest` 12/12).

---

## 7. Известные остаточные миноры P0 (follow-up, не блокеры)

- безусловный hide/show редактора при self-resize (перепроверка `editorBoundsFitViewport` есть;
  возможен лишний кадр скрытия/показа);
- клик по ребру окна без реального drag (не должно быть ложного изменения геометрии — проверить,
  если заметите);
- `switchToRegion`-ретрай (остаточный пункт ревью);
- `PluginBrowser`/`Routing` не перетаскиваются — P3; i18n EN/RU — P0.5; данные микса v3 — P1
  (`PLAN_STUDIO_LEVEL.md`).

**Что зафиксировать в отчёте:** версия/sha установленного P0-кандидата (сверка с `HANDOFF` §1),
результаты по P0-1 (3 плагина, карточка/скрытие/возврат, self-resize, ресайз главного окна),
P0-2 (FX/Markup drag/resize/Esc/persist/старые настройки), P0-3 (persist тумблера, restore
активной сцены, `persist=false`, OFF/ON, ошибка), автотесты (если запускались).

См. также: [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §1, [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md)
§0/§1.1/§1.4.1/§5, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §1/§7.8,
[`USAGE_RU.md`](USAGE_RU.md) §14–§15 / [`USAGE.md`](USAGE.md) §14–§15.
