# DEV_PLAYBOOK — как делать в этом репо (сборка, тесты, процесс, грабли)

Короткая выжимка для агентов/сессий. Канон — `docs/DEVELOPMENT.md` (гейты, DoD, ревью),
`AGENTS.md` (карта репо, железные правила), `docs/HANDOFF_MIX_MASTERING.md` (живое состояние).
Здесь — минимальный набор, чтобы не перечитывать всё.

## 1. Сборка и тесты

```bash
git submodule update --init          # JUCE, Tracktion Engine, Signalsmith Stretch (пины — DEPENDENCIES.md)
# Mac (throttled smoke; --test = fast set: unit + concert_check_helpers + ui_ascii, ~3–14 с):
scripts/local-macos-build.sh --test                 # холодная: --jobs 2 (дефолт)
scripts/local-macos-build.sh --jobs 4 --test        # инкремент: --jobs 4 (~2×)
# Linux-машина (105) — КАНОНИЧЕСКИЕ числа (gate 2):
cmake -S . -B ../build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo -DRAW_RADIO_STUDIO_ENABLE_ASAN=ON
cmake --build ../build-asan --parallel 12
ctest --test-dir ../build-asan --output-on-failure          # ожидается 12/12
```

- **12 CTests**: `grep -c add_test CMakeLists.txt` → `12`; `--test` на Mac гоняет **fast-set 3/3**
  (unit + `concert_check_helpers` + `ui_ascii`). `--test-all` на Mac виснет на integration (нет
  CoreAudio-контекста) — полный `ctest` только на Linux.
- **Канонический gate-2 (решение 2026-12-22):** инкрементальная ASan-сборка + полный `ctest` **12/12**
  на 105; Release 12/12 — опционально (перед релизом/dmg). CI — **не гейт** (только
  `workflow_dispatch` или тег `v*`; `gh workflow run ci.yml --ref main`, ~6 мин warm; красный
  опциональный прогон — находка, не блок).
- `python3 tools/check_ui_ascii.py src --i18n` — ASCII/EN-keys-проверка UI (должно быть OK).
- `git submodule update --init` — non-recursive; Tracktion→JUCE вложенный по SSH ломает
  `--recurse-submodules`.
- Синк на 105: `rsync -a` сохраняет старые mtime → `rsync --no-times` / `touch` / удалить объекты,
  иначе `cmake --build` тихо пропустит файл (в логе должно быть видно пересборку).

## 2. Процесс пакета изменений

1. **Ветка от `main`** (одна логическая правка); коммиты **DCO**: `git commit -s` (без CLA).
2. **Self-check** (diff, RT-safety: без аллокаций/локов/логов в аудио-callback, см. `AGENTS.md`).
3. **Code review** — отдельным агентом `code-reviewer`, не автором: `approve` на конкретном
   коммите обязателен; замечания → фиксы **новыми коммитами** → ревью **дельты** (история не
   переписывается). Blocker/major закрываются до мержа (major — или follow-up с ID требования).
4. **Gate 2**: ASan `ctest` 12/12 на 105 (может идти параллельно с дельта-ревью финального sha).
5. **Merge** `--no-ff --signoff` (в практике — `merge: …` + `-s`); затем docs-коммит (`docs-writer`).
6. **Релиз**: bump версии (`CMakeLists.txt` VERSION + CHANGELOG) → тег `vX.Y.Z-alpha` → push.
7. **devops**: сборка снимка → `make-dmg.sh` → атомарная установка → запись sha256/`--version` в
   HANDOFF → **owner acceptance** (ручные чек-листы `MANUAL_TEST_*.md`) — **не выдавать за принятое**
   до фактической приёмки.

Детали гейтов/DoD — `DEVELOPMENT.md` §1–§3; живое состояние/очередь — `HANDOFF_MIX_MASTERING.md`
(верхний снимок) и `EPIC*_GAPS.md`; требования — `STUDIO_SPEC.md`.

## 3. Грабли (проверенные)

- **Смена версии в `CMakeLists.txt` = полная Mac-пересборка** (compile-дефиниции меняют все TU):
  замеры 0.1.5 — 5636 с (~1:34), 0.1.6 — 5959 с (~1:41:39) на throttled Mac (дефолт `--test`).
  Планировать заранее; инкрементальные пакеты без bump — минуты.
- **Параллельная ветка/сборка в том же дереве ломает сборку** (0.1.6: линковка integration упала
  из-за WIP соседней сессии). Рабочий приём: `git archive <sha>` в `$TMPDIR/opencode/rrs-<NN>-clean`
  + симлинки `third_party/*` (или отдельный `git worktree`); не дели дерево между сессиями.
- `playback_selftest` — известный флейк ASan (11/12 → повтор даёт 12/12); зафиксировано в
  `EPIC7_GAPS.md`. Прочие известные флейки — `Epic 5: MIDI input…`.
- **LAME** (`third_party/lame/`, shared `libmp3lame`) санитайзерами **не** оборачивается
  (`raw_radio_studio_apply_sanitizers` только на main/tests/integration) — ASan/LSan по нему не
  гейт; LGPL-инварианты проверяет `scripts/check-lame-bundle.sh` (тексты, нет mpglib/frontend,
  нет `mpg123_*`, динамическая линковка `DT_NEEDED`/`@rpath`).
- `~/concerts` (сессии владельца) — **только чтение/по явному разрешению**; перед любым
  `--apply-mix`/открытием — бэкап `studio.before-*`.
- Temp-артефакты в `$TMPDIR/opencode` (`rrs-*-clean`, `*-analysis`, WAV-пробы) чистить после
  доставки; `$TMPDIR` не место хранения.
- Секреты/токены и приватные адреса (105, логины) **не коммитить** (публичный репо); в доки — только
  имена переменных/плейсхолдеры.
- Доки — через `docs-writer`, в том же пакете/отдельным docs-коммитом: `USAGE*`, `STUDIO_SPEC.md`,
  `EPIC*_GAPS.md`, `HANDOFF*` (не переписывать чужой живой текст без причины).
- `.opencode/` — gitignored: локальные скиллы/агенты (`docs/skills/*` + копия в `.opencode/skills/`).

## 4. Карта знаний

| Тема | Куда |
|---|---|
| Звук/обработка/сессии | `docs/AUDIO_PLAYBOOK.md`, `docs/presets/`, `scripts/ops-audio/` |
| Внешние исследования/плагины/XR18 | `docs/SOURCES.md`, `docs/PLUGIN_SET.md` |
| Код/процесс/сборка | этот файл, `docs/DEVELOPMENT.md`, `AGENTS.md` |
| Требования/решения | `docs/STUDIO_SPEC.md`, `docs/adr/` |
| Живой статус | `docs/EPIC*_GAPS.md`, `docs/HANDOFF_MIX_MASTERING.md` |
| Скиллы | `docs/skills/` (`audio-playbook`, `studio-dev`) |

## 5. CAPTURE (правило ведения)

После пакета: код/сборка/релиз — факты в `HANDOFF_MIX_MASTERING.md`/`EPIC*_GAPS.md`; операционные
уроки — 1–3 строки в `docs/DEV_PLAYBOOK.md` §3 (если это новая грабля); аудио-сессия — 3–10 строк
в `docs/AUDIO_PLAYBOOK.md` §7; research/источники — 3–10 строк в `docs/SOURCES.md`.
