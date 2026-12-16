# Ручное тестирование C1 + C2 на установленной сборке 0.1.3

Практическая инструкция для проверки доставленного пакета **(a) «Внешние плагины как
встроенные», части 1–2 (C1 — состояние внешних VST в сценах/рецептах/рендерах, C2 —
клип-плагины)** на установленной сборке. Покрывает GUI (C1), CLI (`--open-project`,
`--apply-mix`, `--export-regions`, `--export-stems`, `--measure`, `--list-plugins`) и автотесты.

**Проверяемая сборка:**

| Что | Значение |
|---|---|
| Приложение | `/Applications/raw-radio-studio.app` |
| Версия | **0.1.3** (`raw-radio-studio --version` → `raw-radio-studio 0.1.3  (JUCE 9.0.3, Tracktion Engine 3.5.0)`) |
| Бинарь | `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio`, sha256 `9a42d7eaae4ca13788eb3f0331f0ebb442fb1c7737fcb4272a648e79a95fd2e6` |
| Артефакт | `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 477 612 B**, mtime **2026-12-16 15:28:53**, sha256 `fc63626262dd17d8598d0c0dadd30b81e7a033f25cace8bf26a8c5f327d571ca` |
| Статус | установлено, ожидает приёмки владельцем |
| Откат (C1) | `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261216T122905Z/` |

> **Важно (C3):** GUI-окна FX для **клип-плагинов** (Track/Clip, единое окно с нативным
> редактором) в этой сборке **нет** — это C3, впереди. Клип-плагины проверяются через
> `MixRecipe`/сцены/CLI (C2) и автотестами; в GUI клип-плагины пока не редактируются.

> **Сверка сборки (выполнить до тестов):**
> ```bash
> APP="/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
> "$APP" --version
> shasum -a 256 "$APP"
> # ожидается: 9a42d7eaae4ca13788eb3f0331f0ebb442fb1c7737fcb4272a648e79a95fd2e6
> shasum -a 256 <repo>/dist/raw-radio-studio-0.1.3-macos-arm64.dmg
> # ожидается: fc63626262dd17d8598d0c0dadd30b81e7a033f25cace8bf26a8c5f327d571ca
> ls "${TMPDIR%/}/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261216T122905Z/Contents"
> ```

---

## 0. Что проверяем

- **C1:** внешний VST (Dragonfly Hall Reverb на возврате `Reverb` концертной сессии) попал в
  сцену региона как **v2** (`version: 2`, external-запись с `state`), сцена применяется/снимается,
  save/reopen сохраняет state, live-сцены (`Scenes follow regions`) переключают state, undo/redo
  работает; CLI `--apply-mix` v2 с external state (трек/шина/мастер), `--export-regions` /
  `--export-stems --region` применяют сцену и откатывают, pre-scan срабатывает; warnings для
  optional/missing; v1-рецепт по-прежнему работает.
- **C2:** `clipPlugins[]` в MixRecipe v2 на аудиоклипе (`AudioClipBase`): встроенный эффект
  (`lowpass` и др.) и внешний VST (Dragonfly) с `state`; лимит **5** плагинов на клип; адресация
  `(trackIndex, clipId)`; missing clip (optional warning / required error); сцены региона с
  `clipPlugins`; `--export-regions` / `--export-stems --region`; повторный apply идемпотентен.
- **Не проверяется вручную:** capture-warning «state > 2 MiB» (нужен плагин, отдающий такой
  state — покрыто тестами); MIDI-клип как clip target (покрыто тестами); GUI окна FX
  клип-плагинов (C3).

---

## 1. Безопасность: только копии

> **НЕ трогать боевой `~/concerts/concert-2026-12-12`.** Не открывать его в GUI (автосохранение
> сцен/правок), не запускать на нём `--open-project`/`--apply-mix`/экспорт. Всё тестирование — на
> копиях в `$TMPDIR`. `raw/` (аудио/`record.json`) в проверках read-only; все изменения — только в
> `studio/` копии.

```bash
export WORK="${TMPDIR%/}/raw-radio-c1c2"
mkdir -p "$WORK"
export APP="/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
df -h "$WORK" | tail -1
```

Копии:

```bash
# 1) Клон боевого концерта (APFS clonefile: ~25G в ду ~ 204 файла, но блоки общие;
#    новые блоки пишутся только при изменении файлов копии — фактически меняются studio/*).
cp -Rc ~/concerts/concert-2026-12-12 "$WORK/concert-2026-12-12"

# 2) Маленькая сессия для CLI-шагов (109 MB, 3 канала mic/room_l/room_r, 231.408 с,
#    изначально 0 маркеров/регионов; клип-иды на исходнике 1015/1020/1025).
cp -R ~/concerts/rap-061226-nik-7 "$WORK/rap-c1"
cp -R ~/concerts/rap-061226-nik-7 "$WORK/rap-c2"
cp -R ~/concerts/rap-061226-nik-7 "$WORK/rap-c2-limit"
```

- `cp -c` — `clonefile(2)` на APFS. Если система/диск не поддерживают клонирование, `cp` сообщит
  об ошибке; тогда для GUI-шага C1 нужен другой способ (копия всего концерта тяжёлая) — можно
  пропустить GUI-шаг на концерте и проверять C1 на маленькой копии `rap-c1`, добавив внешний
  плагин в GUI (панель **Plugins**) и создав регион; CLI-шаги ниже от копии не зависят.
- Не копируйте `concert-2026-12-12` через `rsync --delete` в исходный каталог и не запускайте
  команды с путями без `$WORK` для боевого концерта.

### CLI: что важно знать

- Флага `--help` нет. `"$APP" --version` печатает версию; `"$APP" --open-project` без значения
  печатает usage (`error: usage: --open-project ...`) и выходит с кодом 2.
- `--open-project <dir>` принимает концертный проект (`<cm-project>/`) или корень записи
  (`<recording-root>/` с `record.json`): **копии** `$WORK/concert-2026-12-12`,
  `$WORK/rap-*`. Без `--verify` открытие/выводы пишут только `studio/` этой копии.
- `--apply-mix`, `--export-regions`, `--export-session`, `--export-stems`,
  `--export-multitrack` требуют `--open-project`. Относительные пути к JSON/файлам считаются от
  текущего каталога; в инструкции везде абсолютные пути `"$WORK/..."`.
- Коды выхода: `0` — успех (warnings не ошибка); `1` — отказ применения/аудио-ошибка;
  `2` — ошибка аргументов/JSON (ничего не открывается и не пишется).
- `--verify` — строго read-only (`--verify` несовместим с `--apply-mix`, `--export-*`,
  `--add-marker/--add-region`, `--no-scenes`); печатает JSON с полями `ok`, `checks`, `clips`,
  `warnings`.
- `--list-plugins` (без сессии) сканирует и печатает `manufacturer | name | format` и
  `plugins listed: N`. На этой машине: `Michael Willis and Rob vd Berg | Dragonfly Hall Reverb |
  VST3` (`plugins listed: 42`).
- `--measure <file.wav>` печатает JSON `{ integratedLufs, loudnessRangeLu, truePeakDb,
  samplePeakDb, durationSeconds }`.
- **Закройте GUI-приложение перед запуском CLI на той же копии** (и наоборот), чтобы не было
  параллельной записи `session.tracktionedit`.

---

## 2. C1 — GUI (на клоне `$WORK/concert-2026-12-12`)

Исходное состояние копии: 8 сцен регионов в `studio/mix/regions/1..8.json` — **v1**, без
`clipPlugins`; `Dragonfly Hall Reverb` стоит на возврате `Reverb`; в сценах v1 его state не
сохранён (ленивая миграция: сцена станет v2 только при явном «Store current mix as scene» /
новом capture). Проверить:

```bash
grep -o '"version": [0-9]*' "$WORK/concert-2026-12-12/studio/mix/regions/1.json"
# ожидается: "version": 1
grep -c 'clipPlugins' "$WORK/concert-2026-12-12/studio/mix/regions/1.json"
# ожидается: 0
```

### 2.1 Открыть копию

- [ ] Запустить `/Applications/raw-radio-studio.app`.
- [ ] Тулбар: кнопка **Concert** (иконка `waveform`) → **Open concert session...** → выбрать
      **`$WORK/concert-2026-12-12`** (именно копию, не `~/concerts/...`).
- [ ] Ожидается: сессия открыта (дорожки каналов + возврат `Reverb`), в панели **Markup**
      (иконка-закладка рядом с `Plugins`/`Routing`) — 8 регионов: `Группа 1 - песня 1` … `3` и
      `Aftershock - песня 2` … `6`; у строк регионов есть бейдж `scene` (сцены есть, пока v1).
      Если открыть `--verify` на копии (после закрытия GUI): `"ok": true` (до изменения клипов).

### 2.2 Сцена региона хранит state внешнего VST

- [ ] Выбрать дорожку возврата **`Reverb`**, открыть **FX** (кнопка **FX** в тулбаре или чип
      `FX` на полосе трека в микшере).
- [ ] В списке `Chain` выбрать **Dragonfly Hall Reverb**, нажать **Edit** — откроется отдельное
      окно плагина.
- [ ] Запомнить/записать значение заметного параметра (например, dry/wet или размера), изменить
      его на явно другое значение; закрыть окно плагина.
- [ ] В панели **Markup** у региона **`Группа 1 - песня 1`** нажать кнопку строки с иконкой
      скачивания (тултип «Export this region (mix / multitrack / stems)») → **Store current mix
      as scene**.
      Ожидается: в строке статуса `Stored mix scene on region "Группа 1 - песня 1".`
      (возможны `warning:` о state > 2 MiB/пустых vendor/name — для Dragonfly не ожидается).
- [ ] Проверить, что сцена стала v2 и несёт state (JSON-аудит-копия обновляется при Store):

```bash
python3 - "$WORK/concert-2026-12-12/studio/mix/regions/1.json" <<'EOF'
import json, sys
d = json.load(open(sys.argv[1]))
print("version:", d.get("version"))
found = False
for b in d.get("buses", []):
    for p in b.get("plugins", []):
        if p.get("name") == "Dragonfly Hall Reverb":
            found = True
            print("bus:", b.get("name"), "vendor:", p.get("vendor"),
                  "ordinal:", p.get("ordinal"), "optional:", p.get("optional"),
                  "state_b64_len:", len(p.get("state", "")))
if not found:
    print("Dragonfly not found in buses[].plugins[]")
EOF
```

Ожидается: `version: 2`, строка `bus: Reverb vendor: Michael Willis and Rob vd Berg ordinal: 0
optional: True state_b64_len: >0` (state непустой base64).

- [ ] Изменить тот же параметр Dragonfly в окне **Edit** ещё раз на другое значение.
- [ ] В **Markup** у того же региона: меню строки → **Apply scene** (пункт доступен, раз сцена
      есть). Ожидается: `Applied mix scene to region "Группа 1 - песня 1".`; значение параметра в
      окне VST вернулось к сохранённому в сцене.
- [ ] **Save/reopen:** нажать кнопку **Save session** (иконка дискеты в тулбаре), закрыть
      сессию/приложение (или `Open concert session...` заново на ту же копию). Повторно применить
      сцену (**Apply scene**) — значение снова восстанавливается из сохранённой сцены.
- [ ] **Undo/redo:** после **Apply scene** (когда сцена реально меняет state VST) нажать
      **Undo** (`Cmd+Z`) — состояние плагина откатывается на прежнее (проверить в окне **Edit**);
      затем **Redo** (`Cmd+Shift+Z`) — снова применяется. (Если после Apply были другие
      undo-действия, сначала отмените их; каждое состояние плагина — отдельная undo-транзакция.)

### 2.3 Live-сцены (`Scenes follow regions`)

- [ ] В панели **Markup** включить тумблер **Scenes follow regions**. Ожидается: контроллер
      берёт активный регион (под плейхедом или по клику строки), в строке статуса появляется
      `Scene: <label>` (если у региона есть сцена) или `Base mix`.
- [ ] Активировать регион 1 (клик по строке `Группа 1 - песня 1`), изменить заметный параметр
      Dragonfly, подождать **≥ 1 с** (автосохранение с debounce 800 мс).
- [ ] Кликнуть строку другого региона (например, `Группа 1 - песня 2`) — применяется его сцена
      или `Base mix`; затем вернуться на регион 1 — изменённое значение параметра вернулось
      (оно автосохранено в сцену региона 1).
- [ ] Выключить **Scenes follow regions** (текущее состояние сцены/микса остаётся).

### 2.4 Замечания по GUI

- Смена state через нативный редактор VST идёт в engine; ручной сценарий проверяет именно
  capture/apply сцены и живой режим. **Известное ограничение:** undo/redo восстанавливает
  state-chunk, но не layout/changed-param маркеры; правки нативных редакторов не оборачиваются
  в undo автоматически (кроме применения состояния через сцену/API).
- Все действия — только на копии `$WORK/...`; боевой `~/concerts/concert-2026-12-12` не должен
  измениться (проверить `stat`/`shasum` его `studio/session.tracktionedit` до/после, если
  сомневаетесь).

---

## 3. C1 — CLI (на `$WORK/rap-c1` и клоне концерта)

### 3.1 Взять base64-state Dragonfly из сохранённой v2-сцены

Используется сцена региона 1, сохранённая в шаге 2.2 на клоне `$WORK/concert-2026-12-12`:

```bash
python3 - "$WORK/concert-2026-12-12/studio/mix/regions/1.json" \
           "$WORK/dragonfly_state.b64" <<'EOF'
import json, sys
d = json.load(open(sys.argv[1]))
if d.get("version") != 2:
    raise SystemExit("scene is not v2: " + str(d.get("version")))
for b in d.get("buses", []):
    for p in b.get("plugins", []):
        if p.get("name") == "Dragonfly Hall Reverb":
            open(sys.argv[2], "w").write(p["state"])
            print("saved base64 length", len(p["state"]))
            raise SystemExit(0)
raise SystemExit("Dragonfly Hall Reverb not found in the scene buses")
EOF
```

Если GUI-шаг пропущен: вместо этого добавьте Dragonfly на трек в GUI `rap-c1` через панель
**Plugins**, сохраните и сделайте Store scene на регионе (после его создания), либо возьмите
`state` из другой v2-сцены/рецепта, где Dragonfly присутствует.

### 3.2 Собрать рецепты v2 с external state (трек / шина / мастер)

Шаблоны (vendor/name сверены с `--list-plugins`; `state` подставляется скриптом):

```bash
python3 - "$WORK" <<'EOF'
import json, os, sys
work = sys.argv[1]
state = open(work + "/dragonfly_state.b64").read().strip()
vendor, name = "Michael Willis and Rob vd Berg", "Dragonfly Hall Reverb"

track = {"version": 2, "plugins": [{"trackIndex": 1, "vendor": vendor, "name": name,
                                    "ordinal": 0, "optional": True, "state": state}]}
bus = {"version": 2, "buses": [{"name": "Reverb", "returnGainDb": -4.0,
                                "plugins": [{"vendor": vendor, "name": name,
                                             "ordinal": 0, "optional": True, "state": state}]}]}
master = {"version": 2, "masterPlugins": [{"vendor": vendor, "name": name,
                                           "ordinal": 0, "optional": True, "state": state}]}
for fname, doc in (("c1-track-v2.json", track), ("c1-bus-v2.json", bus),
                   ("c1-master-v2.json", master)):
    json.dump(doc, open(work + "/" + fname, "w"))
    print("wrote", fname)
EOF
```

Тот же формат — `clipPlugins[]` (C2) с `vendor`/`name`/`ordinal`/`optional`/`state` вместо
`plugins[]`; `masterPlugins[]` принимает external только в v2, в v1 — отказ.

### 3.3 Применить рецепт v2 на трек (без внешнего скана для built-in; здесь внешний — скан будет)

Сделать baseline-стем до изменения (или взять другой чистый клон) и применить:

```bash
# baseline: стем трека 1 на отрезке 0..10 с (pre-master, 24/48)
"$APP" --open-project "$WORK/rap-c1" --export-stems "$WORK/c1-base" --tracks 1 --range 0:10

# применить v2 external state на трек 1
"$APP" --open-project "$WORK/rap-c1" --apply-mix "$WORK/c1-track-v2.json"
echo "exit=$?"
```

Ожидается: строка `plugins scanned: N` (скан запускается, т.к. рецепт называет внешний плагин),
`mix applied: 0 tracks, 0 buses, 0 sends, 1 plugins` (или `... 0 plugins`, если Dragonfly уже
был на треке 1), `exit=0`, без `warning:`/`error:` (плагин установлен). Для трека/шины/мастера
проверять на отдельных клонах (чтобы не накапливать изменения).

```bash
# экспорт после: тот же отрезок
"$APP" --open-project "$WORK/rap-c1" --export-stems "$WORK/c1-after" --tracks 1 --range 0:10

# сравнить формы сигнала/громкость файлов
for f in "$WORK"/c1-base/*.wav "$WORK"/c1-after/*.wav; do
  echo "== $f"; "$APP" --measure "$f"
done
```

Ожидается: для реверба `integratedLufs`/`truePeakDb` (и, вероятно, длительность/хвост)
отличаются; `shasum` файлов разный. Для шины/мастера — аналогично (проверять в отдельных
копиях; для шины с каналом 1 или мастера эффект слышен на всех треках).

**Идемпотентность:** повторно тот же `--apply-mix` → `mix applied: ... 0 plugins`, warnings
нет, код 0; файл `studio/session.tracktionedit` не переписывается, если рецепт только внешний и
всё сошлось (проверить `stat -f '%m'` до/после с паузой ≥1 с — mtime не меняется).

### 3.4 Предупреждения и ошибки missing-плагинов

Собрать два рецепта (optional и required) на несуществующий плагин:

```bash
python3 - "$WORK" <<'EOF'
import json, sys
w = sys.argv[1]
base = {"version": 2}
a = dict(base, plugins=[{"trackIndex": 1, "vendor": "No Such Vendor",
                         "name": "No Such Plugin", "optional": True}])
b = dict(base, plugins=[{"trackIndex": 1, "vendor": "No Such Vendor",
                         "name": "No Such Plugin"}])
json.dump(a, open(w + "/c1-missing-optional.json", "w"))
json.dump(b, open(w + "/c1-missing-required.json", "w"))
EOF

"$APP" --open-project "$WORK/rap-c1" --apply-mix "$WORK/c1-missing-optional.json"; echo "exit=$?"
"$APP" --open-project "$WORK/rap-c1" --apply-mix "$WORK/c1-missing-required.json"; echo "exit=$?"
```

Ожидается:
- optional: `warning: plugins[0]: plugin "No Such Vendor" / "No Such Plugin" is not in the
  scanned list`, `mix applied: 0 tracks, 0 buses, 0 sends, 0 plugins`, `exit=0`;
- required: `error: plugins[0]: plugin "No Such Vendor" / "No Such Plugin" is not in the scanned
  list`, `exit=1`, `session.tracktionedit` не изменён (проверить `shasum` до/после).

**v1 остаётся строгим и работает:**

```bash
printf '%s\n' '{ "version": 1, "tracks": [ { "index": 1, "gainDb": -6.0 } ] }' > "$WORK/c1-v1.json"
"$APP" --open-project "$WORK/rap-c1" --apply-mix "$WORK/c1-v1.json"; echo "exit=$?"
# ожидается: mix applied: 1 tracks, 0 buses, 0 sends, 0 plugins; exit=0

printf '%s\n' '{ "version": 1, "clipPlugins": [] }' > "$WORK/c1-v1-clip.json"
"$APP" --open-project "$WORK/rap-c1" --apply-mix "$WORK/c1-v1-clip.json"; echo "exit=$?"
# ожидается: parse error ... clipPlugins: requires version 2; exit=2 (проект не изменён)
```

(В v1 также запрещены `ordinal`/`state` и external-записи в `masterPlugins[]`.)

### 3.5 Сцены: `--export-regions` / `--export-stems --region` применяют и откатывают

На клоне `$WORK/concert-2026-12-12`, где регион 1 хранит v2-сцену (шаг 2.2). Сначала зафиксировать
хэш Edit (после того как копия уже открывалась и сохранялась):

```bash
EDIT="$WORK/concert-2026-12-12/studio/session.tracktionedit"
shasum -a 256 "$EDIT" > "$WORK/edit-before-export.sha"

# быстрый точечный путь: stems только трека 1 в регионе 1 (применяет сцену на время рендера)
"$APP" --open-project "$WORK/concert-2026-12-12" \
       --export-stems "$WORK/c1-stems-scene" --region 1 --tracks 1

# тот же рендер без сцен
"$APP" --open-project "$WORK/concert-2026-12-12" \
       --export-stems "$WORK/c1-stems-noscene" --region 1 --tracks 1 --no-scenes

# полный батч всех регионов (долго: 8 треков-песен; можно пропустить для быстрой проверки)
"$APP" --open-project "$WORK/concert-2026-12-12" --export-regions "$WORK/c1-regions-out"

shasum -a 256 "$EDIT" > "$WORK/edit-after-export.sha"
diff -u "$WORK/edit-before-export.sha" "$WORK/edit-after-export.sha" && echo "Edit unchanged"
```

Ожидается:
- `--export-stems --region 1`: строки прогресса, в конце `exported: stems ... (1 files)`,
  `stems exported: 1`, `scene: 1 "Группа 1 - песня 1"`; exit 0;
- с `--no-scenes`: тот же экспорт, **без** строки `scene:`; WAV отличается от варианта со сценой,
  если текущий микс в копии отличается от сцены (например, после Store вы меняли параметр
  Dragonfly и не откатывали);
- `--export-regions "$WORK/c1-regions-out"`: `exported: 1/8 <path> <sec>s  scene: 1 "..."` …
  `exported: 8/8 ...`, затем `regions exported: 8`; exit 0; файлы `NN_<label>.wav` + `.report.json`;
- после рендеров `Edit unchanged` (guard откатывает сцену; `persist=false`);
- `raw/` копии не тронут: `record.json`/`journal.jsonl`/`audiofiles/` имеют прежние `stat`/шины
  (снимок до/после).

**Если в сцене есть предупреждения** (например, optional-плагин не найден или клип исчез):
они печатаются как `warning: ...` в stdout перед/после `exported:`; ошибок `error:` быть не
должно, код 0. Для принудительной ошибки required-плагина/клипа в сцене потребуется
подменить JSON сцены (тесты покрывают); в ручном сценарии достаточно проверить optional
warning на рецепте (шаг 3.4) и `clipPlugins` на шаге 4.

---

## 4. C2 — CLI: клип-плагины (`clipPlugins[]`)

### 4.1 Получить `trackIndex` и `clipId`

`clipId` — это атрибут `id` у `<AUDIOCLIP ... id="...">` в `studio/session.tracktionedit`
(`EditItemID`). Надёжный скрипт (учитывает многострочные теги; печатает 1-based номер трека):

```bash
python3 - "$WORK/rap-c2" <<'EOF'
import re, sys, os
p = os.path.join(sys.argv[1], "studio", "session.tracktionedit")
s = open(p, encoding="utf-8").read()
for i, t in enumerate(re.findall(r"<TRACK\b.*?</TRACK>", s, re.S), 1):
    tn = re.search(r"<TRACK[^>]*\bname=\"([^\"]*)\"", t)
    for c in re.findall(r"<AUDIOCLIP\b.*?</AUDIOCLIP>", t, re.S):
        tag = re.match(r"<AUDIOCLIP\b[^>]*>", c, re.S).group(0)
        def attr(name):
            m = re.search(r"\b" + name + r"=\"([^\"]*)\"", tag)
            return m.group(1) if m else "?"
        print("track", i, "name", tn.group(1) if tn else "?", "clipId", attr("id"),
              "clipName", attr("name"), "start", attr("start"), "length", attr("length"),
              "plugins", c.count("<PLUGIN"))
EOF
```

На свежей копии `rap-c2` исходно: `track 1 name mic clipId 1015 clipName mic start 0.0
length 231.408 plugins 0`, `track 2 room_l clipId 1020`, `track 3 room_r clipId 1025`.
`trackIndex` в рецепте — 1-based (`1`, `2`, `3`). После split/duplicate/recreate `clipId`
меняется — перезапустите скрипт; старый id станет «missing clip» (см. 4.5).

### 4.2 Проверка span клипа: split и baseline-стемы

Нужен клип A и отдельный участок вне него:

- [ ] Закрыть CLI-шаги на паузе; открыть GUI → **Concert** → **Open concert session...** →
      `$WORK/rap-c2`.
- [ ] Выбрать клип на треке `mic` (Track 1), поставить плейхед ~на 60 с (клик по линейке),
      нажать **`S`** (кнопка-ножницы «Split the selected clip at the playhead») — появятся два
      клипа. Нажать **Save session** (иконка дискеты). Закрыть приложение.
- [ ] Запустить скрипт 4.1: на `track 1` теперь два клипа — первый (`start 0.0`, до ~60 с) —
      `<CLIP_A>` и второй (`start` ~60+, до конца) — `<CLIP_B>`; записать оба id.

Baseline-стемы (pre-master, 24/48) для отрезка первого клипа и второго клипа:

```bash
"$APP" --open-project "$WORK/rap-c2" --export-stems "$WORK/c2-base-a" --range 0:30  --tracks 1
"$APP" --open-project "$WORK/rap-c2" --export-stems "$WORK/c2-base-b" --range 70:100 --tracks 1
```

(Если ваш split оказался не около 60 с, выберите диапазоны внутри `<CLIP_A>` и `<CLIP_B>` по
`start`/`length` из скрипта; в примере ниже — `a` и `b`.)

### 4.3 Встроенный эффект на клипе (`lowpass`) + идемпотентность

Задать id первого клипа трека 1 (из вывода 4.1; на свежей копии исходное имя было `1015`, после
split — новый id) и собрать рецепт:

```bash
CLIP_A_ID=1015   # заменить на реальный id первого клипа трека 1 из 4.1
python3 - "$WORK" "$CLIP_A_ID" <<'EOF'
import json, sys
w, clip = sys.argv[1], sys.argv[2]
doc = {"version": 2, "clipPlugins": [
    {"trackIndex": 1, "clipId": clip, "builtin": "lowpass",
     "params": {"frequency": 10.0}}]}
json.dump(doc, open(w + "/c2-builtin.json", "w"), indent=2)
print(open(w + "/c2-builtin.json").read())
EOF
"$APP" --open-project "$WORK/rap-c2" --apply-mix "$WORK/c2-builtin.json"; echo "exit=$?"
```

Ожидается: скан **не** запускается (`plugins scanned` отсутствует — built-in не требует скана);
`mix applied: 0 tracks, 0 buses, 0 sends, 1 plugins`; `exit=0`; в XML у клипа A появился один
`<PLUGIN ...>` внутри `<AUDIOCLIP>` (проверить скриптом 4.1: `plugins 1` у A, `plugins 0` у B;
тип в XML — `lowpass`, параметр `frequency`). Проверить также, что у клипа B плагинов нет.

Повторить тот же `--apply-mix` ещё раз:

```bash
"$APP" --open-project "$WORK/rap-c2" --apply-mix "$WORK/c2-builtin.json"; echo "exit=$?"
# ожидается: mix applied: 0 tracks, 0 buses, 0 sends, 0 plugins; exit=0; число плагинов не растёт
```

Экспорт после плагина и сравнение с baseline:

```bash
"$APP" --open-project "$WORK/rap-c2" --export-stems "$WORK/c2-after-a" --range 0:30  --tracks 1
"$APP" --open-project "$WORK/rap-c2" --export-stems "$WORK/c2-after-b" --range 70:100 --tracks 1

for f in "$WORK"/c2-base-a/*.wav "$WORK"/c2-after-a/*.wav; do echo "== $f"; "$APP" --measure "$f"; done
shasum -a 256 "$WORK"/c2-base-a/*.wav "$WORK"/c2-after-a/*.wav
shasum -a 256 "$WORK"/c2-base-b/*.wav "$WORK"/c2-after-b/*.wav
```

Ожидается: в отрезке A lowpass с `frequency: 10.0` резко меняет спектр/громкость (LUFS/TP
отличаются; WAV sha256 разный); в отрезке B (другой клип) экспорт **не изменился** (WAV
совпадает с baseline по sha256 или измерения совпадают в пределах детерминированного рендера).
Это и есть проверка «эффект только на span своего клипа».

Другие built-in id: `reverb`, `delay`, `chorus`, `phaser`, `eq`, `compressor`, `lowpass`,
`pitchshift` (`src/studio/BuiltinEffects.h`). Имена параметров — из живого плагина
(`Session::getClipBuiltinPluginParameters`), например: `lowpass` → `frequency`; `reverb` →
`wet level`, `room size`, `damping`; `delay` → `feedback`, `mix proportion`. Неизвестный
`builtin` / параметр → ошибка парсера/валидации до мутаций (exit 2/1).

### 4.4 Внешний VST на клипе (Dragonfly, `state`)

Использовать `$WORK/dragonfly_state.b64` из шага 3.1 (Dragonfly установлен; `--list-plugins`
подтверждает `Michael Willis and Rob vd Berg | Dragonfly Hall Reverb | VST3`). Собрать рецепт
скриптом (чтобы не копировать длинный base64 вручную):

```bash
python3 - "$WORK" "$CLIP_A_ID" <<'EOF'
import json, sys
w, clip = sys.argv[1], sys.argv[2]
state = open(w + "/dragonfly_state.b64").read().strip()
doc = {"version": 2, "clipPlugins": [{
    "trackIndex": 1, "clipId": clip,
    "vendor": "Michael Willis and Rob vd Berg", "name": "Dragonfly Hall Reverb",
    "ordinal": 0, "state": state }]}
json.dump(doc, open(w + "/c2-external.json", "w"), indent=2)
print("wrote c2-external.json; state_b64_len", len(state))
EOF
# CLIP_A_ID — id первого клипа трека 1 из 4.1 (та же переменная из 4.3)
```

```bash
"$APP" --open-project "$WORK/rap-c2" --apply-mix "$WORK/c2-external.json"; echo "exit=$?"
```

Ожидается: запускается `plugins scanned: N` (рецепт называет внешний плагин); `mix applied: ...
1 plugins` (если до этого был вставлен built-in, плагинов в списке клипа станет 2); `exit=0`;
в XML у клипа A `<PLUGIN type="vst" ... name="Dragonfly Hall Reverb"` внутри `<AUDIOCLIP>`
(`plugins` в скрипте 4.1 станет 1 после 4.3 или 2 после 4.4). Повторный apply → `0 plugins`,
`0` новых состояний (идемпотентность; converged рецепт не пишет проект).

Экспорт и проверка: у отрезка A появляется реверб (WAV sha256 и `--measure` отличны от
baseline/после lowpass), отрезок B — без изменений. (State Dragonfly взят из сцены концерта;
если плагин другой версии/состояние несовместимо, `setClipPluginState` сообщит ошибку — на этой
машине версия одна.)

### 4.5 Лимит 5 плагинов на клип

На свежей копии `$WORK/rap-c2-limit` (без плагинов на клипе; взять id её трека 1 скриптом 4.1).
Проверка **required** (6 встроенных без `optional`):

```bash
LIMIT_CLIP_ID=1015   # заменить на id клипа трека 1 копии rap-c2-limit из 4.1
python3 - "$WORK" "$LIMIT_CLIP_ID" <<'EOF'
import json, sys
w, clip = sys.argv[1], sys.argv[2]
ids = ["lowpass", "delay", "reverb", "eq", "compressor", "chorus"]
req = {"version": 2, "clipPlugins": [
    {"trackIndex": 1, "clipId": clip, "builtin": t} for t in ids]}
opt = {"version": 2, "clipPlugins": [
    {"trackIndex": 1, "clipId": clip, "builtin": t, "optional": True} for t in ids]}
json.dump(req, open(w + "/c2-limit-required.json", "w"), indent=2)
json.dump(opt, open(w + "/c2-limit-optional.json", "w"), indent=2)
print("wrote limit recipes for clip", clip)
EOF
```

- [ ] required: `"$APP" --open-project "$WORK/rap-c2-limit" --apply-mix
      "$WORK/c2-limit-required.json"` → `error: clip "<id>" on track 1 needs 6 plugin slot(s) but
      only 5 free (0 of 5 used, maximum 5)`, **exit 1**, плагины не вставлены (проверить
      `plugins 0` скриптом 4.1; файл Edit не изменён).
- [ ] optional: тот же рецепт с `"optional": true` → `warning: clipPlugins[5]: clip "<id>" on
      track 1 is at the plugin limit (5); optional plugin skipped` (пропущен 6-й, `chorus`);
      `mix applied: ... 5 plugins`; **exit 0**; в XML у клипа 5 `<PLUGIN>`. (Required-записи
      получают слоты первыми; optional сверх лимита пропускаются с warning.)

### 4.6 Missing clip: optional warning / required error

Свежая копия или та же (использовать несуществующий `clipId`):

```bash
printf '%s\n' '{ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "no-such-clip", "builtin": "lowpass", "optional": true } ] }' > "$WORK/c2-missing-optional.json"
printf '%s\n' '{ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "no-such-clip", "builtin": "lowpass" } ] }' > "$WORK/c2-missing-required.json"

"$APP" --open-project "$WORK/rap-c2-limit" --apply-mix "$WORK/c2-missing-optional.json"; echo "exit=$?"
"$APP" --open-project "$WORK/rap-c2-limit" --apply-mix "$WORK/c2-missing-required.json"; echo "exit=$?"
```

Ожидается:
- optional: `warning: clipPlugins[0]: missing clip "no-such-clip" on track 1`, `mix applied: 0
  tracks, 0 buses, 0 sends, 0 plugins`, **exit 0**; ничего не меняется (captured-сцены помечают
  clip-записи `optional: true`, поэтому исчезнувший/перенесённый клип — warning, не ошибка);
- required: `error: clipPlugins[0]: missing clip "no-such-clip" on track 1`, **exit 1**, до
  мутаций (Edit не изменён — сравнить `shasum` до/после).

Проверка смены адреса: после split (4.2) старый id исходного клипа больше не существует —
рецепт с ним даст `missing clip "1015"` (optional — warning, required — error); новый id из 4.1
работает. Перенос клипа на другой трек меняет `(trackIndex, clipId)` — аналогично missing clip.

### 4.7 Сцена региона с `clipPlugins`, `--export-regions` и откат

На `$WORK/rap-c2` (после 4.3; можно также после 4.4):

```bash
# добавить регион 0.1..20 с (секунды; запись в studio/ копии)
"$APP" --open-project "$WORK/rap-c2" --add-region 0.1:20; echo "exit=$?"
```

- [ ] Открыть `rap-c2` в GUI (только копию!), в панели **Markup** у созданного региона
      (`region 1`/его label) меню строки → **Store current mix as scene**. Закрыть приложение.
- [ ] Проверить JSON сцены: `ls "$WORK/rap-c2/studio/mix/regions/"`; файл
      `<markerId>.json` содержит `"version": 2`, `"clipPlugins"` и `"clipId": "<CLIP_A>"`.
      (После Store сцена содержит built-in `lowpass` с params; если был добавлен Dragonfly —
      и его external-запись с `state`.)
- [ ] Изменить параметр клипа вне сцены (пример: применить тот же lowpass с `frequency: 20000`
      — плагин найдётся по типу, параметр обновится без дубля: `mix applied: ... 0 plugins`).
- [ ] Экспорт «со сценой» и «без сцен»:

```bash
shasum -a 256 "$WORK/rap-c2/studio/session.tracktionedit" > "$WORK/c2-edit-before.sha"

"$APP" --open-project "$WORK/rap-c2" --export-stems "$WORK/c2-scene-stems" \
       --region 1 --tracks 1
"$APP" --open-project "$WORK/rap-c2" --export-stems "$WORK/c2-noscene-stems" \
       --region 1 --tracks 1 --no-scenes

"$APP" --open-project "$WORK/rap-c2" --export-regions "$WORK/c2-regions-out"
# (в регионе сцены — применяется; без --no-scenes; на один регион быстро)

shasum -a 256 "$WORK/rap-c2/studio/session.tracktionedit" > "$WORK/c2-edit-after.sha"
diff -u "$WORK/c2-edit-before.sha" "$WORK/c2-edit-after.sha" && echo "Edit unchanged"
```

Ожидается:
- `--export-stems --region 1`: `scene: 1 "<label>"`, `stems exported: 1`, exit 0;
- с `--no-scenes`: без строки `scene:`, WAV отличается (в сцене `frequency: 10.0`, вне сцены
  `20000.0`);
- `--export-regions`: `exported: 1/1 <path> ... scene: 1 "<label>"`, `regions exported: 1`,
  exit 0; в `c2-regions-out` — `01_<label>.wav` + `.report.json`; у `region` есть `"scene"` в
  отчёте; `--no-scenes` при `--export-regions` не применяет сцену (проверить отдельным запуском
  в другую папку);
- `Edit unchanged` — сцена применяется на время рендера и откатывается (guard, `persist=false`);
  `raw/` не тронут (снимок до/после).

> **Ограничение (C1/C2):** структурная вставка (новый плагин/шина) сохраняет проект даже на
> временном пути и не откатывается снимком; этот случай проверяется автотестами, в ручном
> сценарии выше сцена только меняет параметры/состояние существующих плагинов. Правки в нативных
> редакторах плагинов не идут через undo (C3).

### 4.8 Быстрая проверка `--list-plugins` и `--measure`

```bash
"$APP" --list-plugins | grep -i 'Dragonfly\|plugins listed'
# Michael Willis and Rob vd Berg | Dragonfly Hall Reverb | VST3
# plugins listed: 42

"$APP" --measure "$WORK/c2-after-a/<file>.wav"
# JSON: integratedLufs, loudnessRangeLu, truePeakDb, samplePeakDb, durationSeconds
```

---

## 5. Автотесты (если хотите прогнать на месте)

Быстрый смоук (unit + `concert_check_helpers` + `ui_ascii`, device-free, на Mac — секунды):

```bash
scripts/local-macos-build.sh --test --jobs 4
```

Точечные прогоны существующих бинарей (`build-macos/` уже собран под текущий код):

```bash
# unit (doctest): 9 кейсов / 505 assertions для "mix recipe*" (включая C2 clipPlugins)
./build-macos/raw_radio_studio_tests_artefacts/Release/raw_radio_studio_tests -tc="mix recipe*"

# integration: 7 кейсов / 575 assertions — клип-плагины C2
./build-macos/raw_radio_studio_integration_tests_artefacts/Release/raw_radio_studio_integration_tests -tc="clip plugins*"

# integration: 14 кейсов / 669 assertions — рецепты/сцены C1 (mix recipe*)
./build-macos/raw_radio_studio_integration_tests_artefacts/Release/raw_radio_studio_integration_tests -tc="mix recipe*"
```

Ожидается: fast-set 3/3 (3 с), unit **186 passed / 27 431 assertions** при полном прогоне,
`clip plugins*` — **7/7 / 575 assertions**. Полный `ctest` на Mac может блокироваться на
integration (CoreAudio) — канонические числа гейта 2 снимаются на Linux-боксе.

---

## 6. Что зафиксировать в отчёте

- Версия/sha бинаря и dmg (совпадают с таблицей выше), путь откатной сборки.
- C1 GUI: результат Store/Apply scene, v2 + `state` в JSON, поведение после reopen, Undo/Redo,
  live-сцены (какие регионы переключались, возврат значения).
- C1 CLI: вывод `--apply-mix` (track/bus/master), `exit`, `--measure`/sha до-после,
  `--export-stems --region` со сценой и `--no-scenes`, `--export-regions` (8 или 1 регион),
  `Edit unchanged`, warnings optional/required.
- C2 CLI: id клипов до/после split, `mix applied ... plugins`, XML-счётчик плагинов у A/B,
  `--measure`/sha A и B (отличие только на A), идемпотентность, лимит 5 (required error /
  optional skip), missing clip optional/required, сцена с `clipPlugins` и откат.
- Автотесты (если запускались): номера прогонов/числа.
- Замечания и отклонения — в `EPIC9_GAPS.md` §5.4n / `HANDOFF_MIX_MASTERING.md`.

См. также: [`USAGE_RU.md`](USAGE_RU.md) §13, [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4m/§5.4n,
[`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.6, [`STUDIO_SPEC.md`](STUDIO_SPEC.md)
1.14.8.
