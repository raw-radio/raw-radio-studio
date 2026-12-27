# docs/presets — машиночитаемые пресеты растительного/студийного аудио-пайплайна

JSON-снимки рабочих значений, полученных в сессиях 2026-12-26/27 (источник истины по числам —
отчёты сессий и скрипты в `scripts/ops-audio/`; контекст и порядок работы — `docs/AUDIO_PLAYBOOK.md`).

| Файл | Что |
|---|---|
| `concert-mix-v8.json` | сводка микса `concert-19-12-2026-full` v8: цели, тримы/HPF/EQ/комп/pan/master, per-block mute, карты Pre-Gain, замеры v8-БИ, теги доставки |
| `rap-vocal-v2.json` | Quality V2 для `rap-061226-*`: цели −14.0/−1.0, RMS вокала −22.5, цепочка (HPF→EQ→comp→air→де-эсс→reverb), mastering/Pre-Gain, fade-out, теги, доставка |
| `xr18-vocal-chain.json` | одобренная владельцем цепочка XR18 для записи через пульт (path A): канал-стрип, FX1–FX4, tap POST на USB Sends, dry-дубль, ограничения |

Как использовать: значения читать глазами/сравнивать, а **применять** — производным рецептом
`MixRecipe v5` (JSON) через `raw-radio-studio --open-project <сессия> --apply-mix <recipe.json>`
(валидация — `scripts/ops-audio/validate_recipe.py`; сцены per-region; Pre-Gain лимитера — через
`AUPeakLimiter-pg<N>.json`). Это **описание**, а не готовый рецепт: полные рецепты со сценами
генерируют скрипты `make_plan_v2.py` / `make_rap_recipes_v2.py` (Epic 10 / GUI-пресеты — planned).
