---
name: audio-playbook
description: Audio processing playbook for raw-radio-studio — mixing, mastering, vocal chains, rap sessions, concert mixes, loudness/true-peak, Pre-Gain calibration, fade automation, MP3/ID3/delivery, XR18 console chain and wet-pass, audio structure/reference analysis, plugin and doc research. Use when the user mentions сведение, мастеринг, микс, вокал, рэп, концерт, XR18, wet-pass, MP3, loudness, LUFS, сцены, fade, automations, delivery, rap-061226, concert-19-12-2026, анализ структуры/референсов, плагины, research, or asks how to process audio in the studio.
---

# audio-playbook — аудио-сессии raw-radio-studio

Когда: обработка/доводка звука в студии (анализ, рецепт, `--apply-mix`, рендер, LUFS/TP, Pre-Gain,
fade, MP3/ID3, доставка, XR18, анализ структуры/референсов, поиск плагинов/доков, research).

Сначала прочитать (дешёво, в этом порядке):
1. `docs/AUDIO_PLAYBOOK.md` — воркфлоу, проверенные числа, ловушки, журнал;
2. `docs/presets/*.json` — `concert-mix-v8.json`, `rap-vocal-v2.json`, `xr18-vocal-chain.json`;
3. `scripts/ops-audio/README.md` — готовые скрипты пайплайна (не писать заново);
4. внешние источники/кандидаты плагинов — `docs/SOURCES.md` (+ `docs/PLUGIN_SET.md`; research →
   `scout`, результат 3–10 строк в `docs/SOURCES.md`, не в HANDOFF).

Ключевые правила:
- **Бэкап `studio.before-*`** перед `--apply-mix`; GUI-сессия закрыта (один писатель); `~/concerts` —
  только по явному разрешению владельца.
- **Сцена vs live:** CLI `--export-regions` применяет сохранённую сцену; GUI `Export mix` — live-микс
  (несохранённые правки → `Store current mix as scene` / `Scenes follow regions`).
- Цели: концерт **−13.5 LUFS / −1.0 dBTP**, рэп **−14.0 / −1.0**; ceiling важнее цели.
- **Pre-Gain-калибровка:** `limitTruePeak` = hold-back → LUFS < цели поднимать Pre-Gain
  (`AUPeakLimiter-pg<N>.json`) на `(TP−LUFS − 12.3)/0.5` дБ, шаг 0.25; probe → замер → повтор.
- Активная volume-автоматизация перекрывает фейдер (`points: []`); `solo` в рендере отключается;
  `rrsMonitorLimiter` в рендер не входит; MP3 (0.1.7) включён, `--no-mp3`; TP-warning MP3 — не ошибка.
- XR18: только со снимком/откатом (`~/concerts/_acceptance/loopback/osc_set.py`, dry-run);
  лимитер на канал не ставить.
- **CAPTURE:** аудио-работа → **3–10 строк в журнал** `docs/AUDIO_PLAYBOOK.md` §7; research →
  `docs/SOURCES.md`; код/сборка/релиз → `docs/DEV_PLAYBOOK.md` + `HANDOFF_MIX_MASTERING.md`.
