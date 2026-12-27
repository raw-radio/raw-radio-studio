# Ручное тестирование: MP3-экспорт в студии (LAME 3.100, ID3v2.3, 320 kbps CBR)

Практический чек-лист ручной приёмки **MP3-компаньона микса** (merge `fe4632f`, 2026-12-27;
контракт — [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.13.1 **FR-MM-13**, **FR-MST-7/8**, **NG11**,
**NFR-L-6**; решение **D35**, ADR [`adr/0007-mp3-encoding-lame.md`](adr/0007-mp3-encoding-lame.md);
использование — `USAGE_RU.md` §21 / `USAGE.md` §21; лицензии — [`REBUILD_WITH_LAME.md`](REBUILD_WITH_LAME.md)).

**Основа:** `src/studio/Id3Tags.{h,cpp}`, `LameEncoder.{h,cpp}`, `Mp3Export.{h,cpp}`,
`ExportSettings.{h,cpp}`, `ExportCli.h`, `WavExport.{h,cpp}`, `RegionExport.{h,cpp}`,
`RenderReport.{h,cpp}`, `src/ui/ExportSettingsDialog.{h,cpp}`, `src/ui/MainComponent.cpp`,
`src/ui/MarkerListPanel.cpp`; `third_party/lame/`, `scripts/check-lame-bundle.sh`,
`packaging/{macos/make-dmg.sh,linux/make-deb.sh,linux/make-appimage.sh}`.

**Статус (2026-12-27):** доставлено в коде (merge `fe4632f`); **в установленную 0.1.6 не входит** —
приёмка идёт на сборке **0.1.7** (`Docs: HANDOFF_MIX_MASTERING.md` §7.46). AppImage — прошлый smoke
до подключения guard, пересборка до релиза (`devops`).

**Доставленные факты:** LAME 3.100 encoder-only как отдельная shared-библиотека (dmg
`.app/Contents/Frameworks/libmp3lame.0.dylib`, deb `/usr/lib/raw-radio-studio/libmp3lame.so.0`,
AppImage `usr/lib/`), dynamic link + relink-док; свой ID3v2.3 writer (заголовок synchsafe,
**размеры кадров plain uint32 BE**); MP3 320 kbps CBR joint stereo из mastered WAV, decode-verify
fail-closed; отчёт `report.json` — опциональный блок `mp3`; по умолчанию MP3 **включён**;
`Export settings…` (тумблер + 7 полей тегов); CLI `--mp3`/`--no-mp3`/`--mp3-tags`; stems/
multitrack/A-B — WAV only; TP-предупреждение при активном потолке.

**Безопасность:** всё делать на **копиях** в `$TMPDIR/raw-radio-mp3/`; оригиналы `~/concerts/*`
и релиз не трогать. Для CLI — копия проекта (студия пишет в `studio/Renders/`).
```bash
W="${TMPDIR%/}/raw-radio-mp3"; mkdir -p "$W"
cp -R ~/concerts/rap-061226-nik-7 "$W/rap-mp3"          # малая копия (3 трека), при наличии
# либо любая музыкальная сессия с 1–2 регионами, открытая в GUI
```

**Что нужно:** сборка 0.1.7; Python 3 + `mutagen` (для проверки тегов; на 105 использован 1.46.0),
`ffprobe` (опционально), `otool -L`/`ldd`/`readelf -d`/`nm` по платформе.

---

## [M0] Артефакт и библиотека LAME

- [ ] macOS: `otool -L /Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio | grep mp3lame`
      → `@rpath/libmp3lame.0.dylib (compatibility version 0.0.0, current version 0.0.0)`; файл
      существует в `Contents/Frameworks/`; `otool -l … | grep -A2 LC_RPATH` → `@executable_path/../Frameworks`.
- [ ] macOS: `nm -gU /Applications/raw-radio-studio.app/Contents/Frameworks/libmp3lame.0.dylib | grep mpg123_`
      → **пусто** (`mpglib` не вендорен).
- [ ] Linux `.deb`: `dpkg -L raw-radio-studio | grep mp3lame` → `/usr/lib/raw-radio-studio/libmp3lame.so.0`;
      `ldd …/raw-radio-studio | grep mp3lame`; `nm -D --undefined-only …/libmp3lame.so.0 | grep mpg123_` → пусто.
- [ ] AppImage: `./squashfs-root/usr/lib/libmp3lame.so.0` внутри образа; `readelf -d` → `NEEDED libmp3lame.so.0`.
- [ ] `LICENSES/` рядом с артефактом: `LAME-LGPL-2.0.txt`, `LGPL-2.1.txt`, `LAME-LICENSE-NOTE.txt`, `README.md`;
      `NOTICE` с блоком LAME 3.100; `docs/REBUILD_WITH_LAME.md` в комплекте.
- [ ] `scripts/check-lame-bundle.sh` → OK (вызывается в make-dmg/deb/appimage); попытка собрать без
      библиотеки — guard падает.
- [ ] About (EN и RU): строка `LAME 3.100 (LGPL-2.0-or-later, https://lame.sourceforge.io/)`.

## [M1] Диалог `Export settings…`

- [ ] `Markup` → `Export settings...` доступен при открытой сессии; серый при отсутствии Edit и во
      время любого экспорта/замера A/B (`anyExportBusy()`).
- [ ] Диалог 440×384: тумблер **`Also write MP3 (320 kbps) with mix exports`** — по умолчанию **ON**
      в новой сессии; 7 полей: Title, Artist, Album artist, Album, Genre, Year, Comment; подсказки
      (`Title` — только whole-session; `Year as 4 digits (for example 2026)`); строка-примечание
      о сохранении в сессии и приоритете CLI.
- [ ] `Reset to defaults` → тумблер ON, поля пусты (сессия не пишется до OK). `Cancel`/`Esc` —
      ничего не меняет.
- [ ] Валидация: год `202` / `20x6` → ошибка `Invalid tags: …` в диалоге, фокус в поле; поле >255
      символов; управляющий символ — не сохраняются. `Year = 2026`, пустые поля — OK.
- [ ] `OK` → статус `Export settings saved`; одна undo-транзакция `Export settings`; `Cmd+Z`
      возвращает прежние значения; save → reopen сессии — настройки и теги сохранились
      (`rrsExportSettings` в `.tracktionedit`); в recipe/сцены/`notes.json` не попали.
- [ ] `OK` при невыбранном Edit (сессия закрыта между открытием диалога и OK) — безопасно, без падения.

## [M2] Экспорт микса из GUI (WAV + report + MP3)

- [ ] **Export WAV** (whole session): `<имя>.wav` + `<имя>.report.json` + `<имя>.mp3` рядом;
      статус проходит `Encoding MP3...`; прогресс/Cancel работают.
- [ ] **Export region** (Shift-drag на линейке): `<NN>_<label>.wav/.report.json/.mp3`; метка в NFC
      (кириллица).
- [ ] **`Export mix` из `Markup`** для региона **№1** и отдельно для **региона №2+**: у второго
      `TRCK` = `2/N` (не `1/1`), `title` = метка региона.
- [ ] `report.json`: блок `mp3` присутствует и содержит `file`, `bitrateKbps: 320`, `cbr: true`,
      `sampleRate`, `channels`, `tagVersion: "ID3v2.3"`, `sizeBytes`, `durationSeconds`,
      `measured {valid, integratedLufs, truePeakDb, samplePeakDb, error}`, `truePeakOverCeilingDb`;
      `measured.valid = true`.
- [ ] Отключить тумблер → экспорт → MP3 нет, в `report.json` **нет** ключа `mp3` (отчёт
      байт-совместим с прежним форматом), WAV и отчёт на месте.
- [ ] Битые теги в сессии (вручную поправить `rrsExportSettings` в `.tracktionedit` на
      невалидный год/управляющий символ) → экспорт идёт, статус-предупреждение
      `MP3 skipped: invalid export tags: …`, WAV+report есть, MP3 нет (не тихое отключение).
- [ ] Отмена (Cancel) во время `Encoding MP3...`: временные файлы удалены, прежние файлы не
      тронуты, новых `.mp3`/`.part`/temp нет.
- [ ] Перезапись существующих файлов: экспорт поверх — все три файла заменены (новый `mtime`/
      размер), прежние `.bak-*` не остались.
- [ ] Cancel/ошибка кодека (если воспроизводимо) — WAV и отчёт остаются валидными, ошибка в
      статусе, полуфабрикат MP3 не установлен.

## [M3] MP3-файл: формат, теги, длительность

- [ ] `ffprobe -hide_banner file.mp3` (или `audiocheck`): кодек `mp3`, `320 kb/s` CBR, `48000 Hz`,
      `stereo` (моно-источник с одним каналом выхода → `mono`), длительность = WAV + 1..2 кадра
      (≈ +0.024…+0.048 с при 48 кГц; сверка с `durationSeconds` WAV из `report.json`).
- [ ] Поток без `Xing`/`Info`-заголовка (нет VBR-тега): `xxd file.mp3 | head` после ID3 — сразу
      MPEG-синхросигнал `FF FB …`.
- [ ] Теги (`python3` + `mutagen`):
  ```bash
  python3 - <<'PY' file.mp3
  import sys, mutagen.mp3
  m = mutagen.mp3.MP3(sys.argv[1])
  print(m.info.bitrate, m.info.sample_rate, m.info.channels, m.info.length)
  print(m.tags.version, dict(m.tags))
  PY
  ```
  `TIT2` = Title (whole session) или метка региона; `TRCK` = `1/1` (сессия) или `NN/Total`
  (регионы); `TPE1`/`TPE2`/`TALB`/`TCON`/`TYER`/`COMM` — из шаблона; пустые поля отсутствуют.
- [ ] Кириллица в тегах читается плеерами (macOS Music/QuickTime, VLC, `ffplay`) без кракозябр
      (UTF-16LE+BOM); файл декодируется и играет.
- [ ] **Длинные теги ≥ 128 байт**: в Title вставить 64+ символа кириллицей (или 130 символов
      латиницы) и длинный Comment → экспорт; mutagen/плеер показывают полный текст, `sizeBytes`
      корректно, файл играет (golden-тест покрывает размеры кадров plain BE: `00 00 00 83` для
      payload 131 и `00 00 00 87` для COMM 130).
- [ ] Обложек (`APIC`) и номера диска нет; `TSSE`/времени в теге нет (детерминизм: повторный
      экспорт с теми же тегами даёт идентичный ID3-блок).
- [ ] Частота: сессия 44.1 кГц → MP3 44.1 кГц; 48 кГц → 48 кГц; (если есть 96 кГц WAV-источник) —
      MP3 48 кГц; сессия <32 кГц → отказ с ошибкой (MP3 не пишется).

## [M4] True-peak и отчёт

- [ ] Обычный mastering-рендер (потолок активен, `normaliseByLUFS && limitTruePeak`): измеренный
      TP MP3 ≤ −1.0 dBTP (обычно с запасом); `warning` в блоке `mp3` отсутствует.
- [ ] `--plain-render` (потолок не активен): `warning` не появляется даже при TP MP3 выше −1.0
      (предупреждение только при активном потолке).
- [ ] Искусственно (очень плотный материал с потолком −1.0 dBTP): если TP MP3 > потолка — в
      `report.json` `mp3.warning` + `truePeakOverCeilingDb > 0`, экспорт **успешен**, WAV на месте
      (это предупреждение, не ошибка).

## [M5] CLI

```bash
BIN=/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio
PROJ="$W/rap-mp3"   # копия!
```

- [ ] `--export-session "$W/out/mix.wav"`: `mix.wav` + `mix.report.json` + `mix.mp3`; вывод
      `exported: mp3 …`; `title` из шаблона сессии или `mix` (имя WAV), `TRCK 1/1`.
- [ ] `--no-mp3 --export-session "$W/out/wavonly.wav"`: только WAV+report, ключа `mp3` нет.
- [ ] `--mp3 --export-session …` при выключенном в сессии MP3: MP3 пишется (CLI > сессия).
- [ ] `--export-regions "$W/out/regions"`: на каждый регион WAV+report+MP3, `TRCK NN/Total`.
- [ ] `--mp3-tags '{"artist":"RAW Test","year":"2026","comment":"checked"}' --export-session …`:
      теги перекрыты, остальные из сессии/пустые; в сессию не записано (повторный экспорт без
      флага — прежние теги).
- [ ] `--mp3-tags '{"title":"X"}' --export-regions …` → **exit 2**, сообщение `title is not
      allowed with --export-regions (regions use the region label)`.
- [ ] `--mp3 --no-mp3` → exit 2 (`--mp3 cannot be combined with --no-mp3`).
- [ ] `--mp3-tags '{bad'` → exit 2 до рендера; `--mp3-tags '{"year":"20"}'` → exit 2 до рендера.
- [ ] `--mp3-tags '{}'` без `--export-session`/`--export-regions` → exit 2.
- [ ] `--verify` с любым из `--mp3`/`--no-mp3`/`--mp3-tags` → exit 2.
- [ ] `--export-stems` и `--export-multitrack`: MP3 не создаётся (только WAV), даже при `--mp3`.
- [ ] `--selftest-midi` (если применимо): WAV only, MP3 нет.

## [M6] Регрессии

- [ ] Без MP3 (тумблер OFF или `--no-mp3`) WAV и `report.json` идентичны прежнему поведению
      (WAV-битрейт 24/48, `ok:true`, поля `targets`/`measured`/`masterChain` на месте).
- [ ] `Export stems` по-прежнему пишет только WAV; A/B `Measure` не создаёт MP3.
- [ ] Открытие старой сессии без `rrsExportSettings`: MP3 включён по умолчанию, теги пустые,
      ошибок/предупреждений нет.

---

## Итог приёмки

| Пункт | Статус | Замечания |
|---|---|---|
| M0 артефакт/LAME | [ ] | |
| M1 диалог настроек | [ ] | |
| M2 GUI-экспорт | [ ] | |
| M3 формат/теги/длительность | [ ] | |
| M4 true-peak/отчёт | [ ] | |
| M5 CLI | [ ] | |
| M6 регрессии | [ ] | |

**Известные ограничения (не дефекты):** длительность MP3 = WAV + 1..2 кадра (LAME 576 + POSTDELAY);
TP-предупреждение не исправляется (WAV — эталон); stems/multitrack — WAV only; контрольные суммы,
упаковка, upload — вне студии (NG11); AppImage пересобрать до релиза.
