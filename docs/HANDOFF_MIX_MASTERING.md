# HANDOFF — эпик 9 (mix/mastering): состояние ветки и что делать дальше

> Оперативный хендофф для сессии без контекста. Составлен 2026-12-10 по фактам репозитория
> (`git log`, `HEAD`, `gh run list`, `docs/EPIC9_GAPS.md`, `docs/PLAN_MIX_MASTERING.md`,
> `docs/STUDIO_SPEC.md` 1.14.0); дополнен после ревью пакета `7691d63..660b3fa` (`changes
> requested`, §4). Источник истины по требованиям — спека, по статусам —
> `docs/EPIC9_GAPS.md`; этот файл — снимок «где мы сейчас», он устаревает быстрее обоих.

## 1. Где мы

| Что | Значение |
|-----|----------|
| Ветка | `feat/mix-mastering` |
| HEAD | **`d46fa2c`** — `fix(routing-ui): keep the combo in the brand theme, flush deferred saves on close` (2026-12-11); дельта `97ecc83..d46fa2c` — **`approve` на `d46fa2c`**. Перед ним: `97ecc83` (`changes requested`, M1), `52dc88a` (**`approve`**), `5a5a04c` — **S1 UI R4b** |
| Предыдущие пункты | `94d5906` — фикс-пакет дельты (**`approve`**); `915bb86` — первый фикс-пакет (B1 + четыре мажора, B2 частично); `660b3fa` — пакет R4b-1..3a, по которому ревью дало `changes requested` (§4) |
| CI | **финальный гейт, не per-commit** (решение владельца 2026-12-11): один прогон на кандидате перед приёмкой/мержем. Последний прогон — `48702243462`, `success`, `headSha = d46fa2c` (macos 12/12, ubuntu 12/12, asan 12/12; publish skipped); это CI **прошлого кандидата**, на текущие коммиты S1-фиксов CI не запускался. Зелёный CI — **не** `approve` |
| Ревью | цепочка: `660b3fa` — **`changes requested`**; `915bb86` — дельта `changes requested` (2 мажора + 5 миноров), закрыты в `94d5906` — **`approve` на `94d5906`**; cleanup-пакет `55de332`+`3c2e925` — **`approve` на `3c2e925`**; hygiene-пакет `0832ac5` — **`approve` на `0832ac5`**; S1 UI R4b: `5a5a04c` — `changes requested`, `52dc88a` — **`approve`**, `97ecc83` — `changes requested` (M1, визуальный), `d46fa2c` — **`approve`** (§4). Оговорка: любой следующий коммит аннулирует `approve`; стадийная приёмка R4b-6 (XR18 + наушники) открыта |
| Версия проекта (`CMakeLists.txt`) | **0.1.3** → имя артефакта `raw-radio-studio-0.1.3-macos` |
| Спека | `docs/STUDIO_SPEC.md` **1.14.0** (2026-12-10), решения **D26–D33** |
| Локальные гейты | Канонические — **Release + ASan `ctest` на удалённой Linux-машине** (SSH-таргет `<build-user>@<build-host>` — адрес и логин в приватной заметке, в `docs/` не переносятся), каталоги `~/projects/raw-radio/{src,build,build-asan,verify,artifacts}`. Локальная сборка на Mac **разрешена и проверена** (`scripts/local-macos-build.sh`: Ninja, `build-macos/`, `taskpolicy -b` + `nice -n 20`, `-j 2`, ccache). Замер на Apple Silicon (10 ядер/16 ГБ), **не норматив**: холодная сборка 264 целей **49 мин 13 с** при `-j 2` (configure 105 с, `build-macos` ≈225 МБ), инкремент после правки 15 целей **336 с**, без изменений **2 с**; для инкремента рекомендуется `--jobs 4`. На Mac: `--test` — быстрый device-free набор (unit-бинарь + `concert_check_helpers` + `ui_ascii`, `CTEST_FAST_TIMEOUT=300`), `--test-all` — полный `ctest` (`CTEST_TIMEOUT=900`), integration-сьют виснет без CoreAudio-контекста и гоняется на Linux-машине. Это **смоук**, не гейт и не замена Linux-прогону |
| CTest | **12 тестов** (2 бинаря `test_studio`/`test_integration` + 10 headless-хелперов, включая device-independent `raw_radio_studio_concert_check_helpers`; `grep -c add_test CMakeLists.txt` = 12) |

Прогон на `d46fa2c` **по отчёту агента** (в этом хендоффе не перепроверялся): Release **12/12** и
ASan **12/12**; unit **145** кейсов, integration **169** кейсов. Предыдущие прогоны: `97ecc83` —
unit 145 / integration 168; `52dc88a` — 145/167; `3c2e925` — unit 144 / integration 165;
`94d5906` — 11/11, unit 144 / integration 164; `915bb86` — unit 143 / integration 160.
Прежние «10 тестов / unit 112 / integration 121» относились к состоянию до `d5caf07` (тогда в
`CMakeLists.txt` было 10 `add_test`) и в текущем дереве недействительны. Любая цифра перед
публикацией — только из свежего прогона на боксе.

## 2. Процесс — обязателен; требования без исключений

Каждый пакет изменений (один коммит или серия) проходит гейты **по порядку**, с одним намеренным
исключением: **CI (гейт 4) идёт параллельно code review (гейт 3)**. Мерж и приёмка требуют **и**
`approve`, **и** зелёный CI (`docs/DEVELOPMENT.md`, §1).

| # | Гейт | Кто | Доказательство |
|---|------|-----|----------------|
| 1 | Изменение сделано и самопроверено (один логический пакет, RT-safety) | автор | diff |
| 2 | **Release + ASan `ctest`** на удалённой Linux-машине (12/12 в обоих) — канонические числа. Локальная macOS-сборка (`scripts/local-macos-build.sh`; проверена, тайминги в §1) — необязательный **смоук**, на Mac — `--test`: unit-бинарь + два device-free чека (`concert_check_helpers`, `ui_ascii`); полный прогон — `--test-all` и только на Linux-машине; гейт не заменяет | автор | вывод CTest |
| 3 | **Code review `approve`** независимым `code-reviewer` (не автором) | ревьюер | вердикт с именем коммита |
| 4 | **CI зелёный на финальном кандидате** (`build`: macOS + Ubuntu 24.04, `asan`) — **один прогон на кандидата**, когда пакет реально идёт к владельцу/мержу; обязателен **до мержа и до приёмки** | пайплайн | run кандидата |
| 5 | **Приёмка владельцем** на Mac/реальном железе с упакованной сборкой | владелец | запись в `EPIC9_GAPS.md` |
| 6 | Коммит/мерж (DCO `-s`), тег — только в конце последовательности стадий | автор | git |

Ключевое:

- **Зелёный CI — не ревью.** Гейты 2 и 4 не видят контрактных регрессий и отсутствующих guard'ов
  (§7.1 `EPIC9_GAPS.md`: R2–R4 прошли CI+ASan и всё равно дали блокеры B1–B4).
- **CI — финальный гейт, а не per-commit** (решение владельца 2026-12-11): 11 прогонов за день по ~26 мин
  на промежуточных коммитах ничего не добавляли к локальному Linux-гейту (публичный репо — минуты не
  тарифицируются, экономия во времени ожидания). Итерации — локально: `scripts/local-macos-build.sh
  --test` (~3 с), dmg через `packaging/macos/make-dmg.sh` (такой же неподписанный, как CI), гейт 2 на
  Linux-машине для канонических чисел. CI — **один прогон на финальном кандидате**; без зелёного
  финального CI мерж и приёмка запрещены, `approve` по-прежнему нужен до установки сборки.
- **Артефакт установки:** кандидат из CI → ставится его артефакт; кандидат собран локально → ставится
  локальный dmg, а его `sha256` фиксируется в доках/хендоффе.
- **`94d5906` — принят:** гейты 2, 3 и 4 пройдены (11/11 Release + ASan, `approve`, CI `48635441927`).
- **`55de332` + `3c2e925` — cleanup-ниты и CTest #12 — приняты:** гейты 2, 3 и 4 пройдены (**12/12**
  Release + ASan по отчёту агента; **`approve` на `3c2e925`**; CI `48649607253`). Дальше: hygiene-миноры
  (отдельный пакет со своим ревью) → S1 UI R4b; стадийная приёмка R4b-6 (XR18 + наушники) остаётся
  открытой (§4).
- `approve` выдаётся на **конкретный коммит**; любой следующий коммит его аннулирует → ревью
  **дельты** (`reviewed..HEAD`).
- Без `approve` сборка **не устанавливается** и следующая стадия **не начинается**.
- Блокеры (crash/потеря данных/безопасность/регресс контракта) и мажоры закрываются до мержа;
  мажор можно вынести в follow-up только с записью причины, ID требования и планируемой стадии.

## 3. Что доставлено (по коммитам, проверено в дереве)

| Стадия | Что именно | Опорные коммиты |
|--------|-----------|-----------------|
| **R1** | Импорт cm-сессии (read-only `record.json` v3 → клипы, маркеры/именованные регионы, `studio/` как место состояния); приёмка на реальной `lissa-day-041226` (macOS, 2026-12-06) | `e3e501f`, `0093aa5`, `975c2bf`, `8aed012` |
| **R2-A** | Нативная запись концерта в cm-формате: `record.json` + `journal.jsonl` + `audiofiles/NN_role.wav`, equal lengths, sha256, prealloc/disk-guard, обработка потери устройства, RF64-ремонт (`WavRepair`) | `f55c2ac`, `e0f1962`, `f24c761`, `eaae96c`, `735605b`, `dd374f3`, `a3fa152`, `5630123` |
| **R2-A3** | UI записи: роли-чекбоксы, стерео-пары, диалог, полосы каналов, метры | `fd25f52`, `c6cdd48`, `9b5d989` |
| **R2-A3d/e** | Абсолютные канонические пути клипов + миграция legacy-относительных, восстановление устройства при старте (`applyPersistedDeviceSetup`), `--selftest-playback` | `66ea413`, `2916055`, `11f9fc7`, `810b091` |
| **R2b** | Модель Inputs/Tracks (`InputTrackModel`), запись с курсора (`startModelTake`), уникальные имена тейков, дубль-тейк, trim, Monitor `Console`/`Studio` + monitor gate, панель Inputs/Tracks | `fcb2af7`, `f8b018c`, `b97e089`, `c4bed64`, `c4ee89f`, `6c76b6e`, `eba9762`, `64d8375` (P0: монитор никогда не включается сам) |
| **R3** | Фиксированный пользовательский зум + follow (`TimelineViewState`), окно не перефитится при росте длины, персист вью, zoom-to-selection, rebuild из `record.json` с бэкапом, `--bench-project` | `d91b3b2`, `d5caf07`, `f9173b0` |
| **R4** | Стерео-метры треков, solo с bypass в рендере, мастер-полоса с лимитером, мастер-лимитер **плагином** (`MonitorLimiterPlugin`), stems по выбранным трекам, экспорт с прогрессом/cancel | `a0e89e8`, `b18653b`, `cab5889`, `9afbd8f`, `8fab97a`, `b59c00c`, `2e05e6c` |
| **Коррекция контракта** | Выходная защита = мастер-плагин в графе Edit: `LIM off` = жёсткий **0 dBFS**, `LIM on` = потолок (дефолт −1.0 dBFS, 0…−6), в оффлайн-рендер не попадает (bypass). Старый «клэмп в последнем device-callback» признан архитектурно невозможным и снят (FR-CAP-27) | `3735859`, `86e3a4e`, `07d6bcf` |
| **Gain staging** | Per-track метры pre-FX / post-FX / post-fader, пост-FX makeup (−12…+24 dB, шаг 0.5), подсказки (loss ≥3 dB за 2 с, low input −40 dB за 3 с), identity-маппинг model→engine (insert/MIDI сдвиги), persist | `87fbea5`, `d00d027`, `8fce810` |
| **R4b-1…3a** | Модель `routing.sends[]` (`RoutingModel.{h,cpp}`: `Receiver{REC,MON,MAIN}`, `SourceKind{Input,Track}`, `Tap{PostTrim,PreFader,PostFader}`), персист в Edit-state, пресеты, input monitor bus; затем два фикса: MON пишется только как микс, prune со сдвигом индексов, `close()` сбрасывает `monitorOn`. Ревью пакета — **`changes requested`** (§4) | `7691d63`, `c25ebf8`, `660b3fa` |
| **R4b фикс-пакет** | Закрыты B1 (детерминированная запись `MON`: каждый блок перезаписывает все выходные каналы, `off`/`close()`/гейт дают нули, тест — по буферу через реальный tap), MAJOR-1 (`shiftAfterTrackInsertion` + дефолтные ячейки новому треку/входу), MAJOR-2 (запись во все каналы, а не в 2), MAJOR-3 (аудит-копия `notes.json.routing` для concert-**проекта**, `studioProject != nullptr`; живая recording-сессия получает блок один раз на старте, правки после — нет, FR-RTM-14), MAJOR-4 (строгий `fromVar`: нет `enabled` → ENABLED, мусор → ошибка с фолбэком, дедуп входов). B2 закрыт **частично** — device-monitor принудительно off вне прохода `configureTracks`, внутри прохода он ещё учитывал `monitoringEnabled` (докрыто в `94d5906`); живая recording-сессия тогда была без routing-блока в `notes.json` (FR-RTM-14, докрыто в `94d5906`). Гейты: Release+ASan **11/11**, CI `48620052364` зелёный. Дельта-ревью `660b3fa..915bb86` — **`changes requested`** (2 мажора + 5 миноров, закрыты в `94d5906`, §4) | `915bb86` |
| **R4b дельта-фиксы** | Закрыты оба мажора и все пять миноров дельта-ревью: device-monitor ставится **off внутри** прохода `configureTracks` безусловно (`monitoringEnabled` в этой строке не участвует) + тест-хук читает режим устройства **во время** прохода; аудит-копия **живой recording-сессии** — `writeConcertRecordingNotes()` мержит `routing` + карту каналов + `pair_*` + `inputTrackModel`, вызывается из `beginConcertRecording`, из `writeRoutingAuditCopy` и после финализации (FR-RTM-14); миноры: snap вместо reject при загрузке (`−3.7`→`−3.5`, `−80`→`−60`, ячейка не исчезает), `adoptConcertInputModel` через общий сеттер (дефолтные ячейки `REC`/`MAIN`), `setRoutingModel` валидирует и возвращает `bool` (FR-RTM-6 и на headless-пути), `remapTrackSources` для вставки/удаления в середине, в `writeMonitorBlock` задокументировано ограничение «каналы 2..N своего буфера». Гейты: Release+ASan **11/11**, CI `48635441927` зелёный. Дельта-ревью `915bb86..94d5906` — **`approve` на `94d5906`** (§4) | `94d5906` |
| **R4b cleanup-ниты** | Восемь нитов `approve`-раунда, без изменения аудио-поведения: тест-хук прохода **сбрасывается** в начале каждого `configureTracks` (проверено откатом старой строки — тест падает с `CHECK(2 == 0)`); `applyMonitoringToDevices(bool)` заменён на `forceDeviceMonitorOff()` **без `on`-ветки** (мёртвые хелперы удалены); routing **prune** после `adoptConcertInputModel` (нет `REC`-ячеек вне сессии); `channelCount` аудита — из плана/модели, а не `concertPairs.size()*2`; схемный merge аудита сохраняет чужие ключи (`session` тейк-сайдкара переживает правку); `setInputTrackModel` копирует `previousTracks`; комментарий про нормализацию честный вместо «pass unchanged». Гейты **12/12**, CI `48649607253`; **`approve` на `3c2e925`** | `55de332` |
| **R4b CTest #12** | `raw_radio_studio_concert_check_helpers` (#5 в списке CTest) — device-independent unittest-обвязка skip-классификатора, **13 кейсов** на `3c2e925` (**17** после `0832ac5`). Классификатор (`1930de3`) теперь понимает «мало каналов»: skip с причиной `needs 2 input channels, device exposes 1`, реальные падения остаются fail; `--expect-skip` больше не no-op — CMake-кейсы `*_skip` падают с **exit 3**, если skip не случился. Итого CTest **11 → 12** | `3c2e925`, `1930de3` |
| **R4b hygiene-пакет** | Закрыты `approve`-миноры ревью `3c2e925`: сброс тест-хука прохода перенесён **в первую строку** `configureTracks` (выше всех early-out; проверено откатом в обе стороны — вниз под `edit == nullptr` и возврат `monitoringEnabled ? on : off` по очереди валят ассерт); классификатор концерта **сужен** до точных фраз бинаря — конфиг-отказ (`no input device assigned yet`) теперь **FAIL**, а не «нет звуковой карты» (два кейса это пинят); `--expect-skip` = honest assert (настоящий skip → 0, pass/fail → **exit 3**); удалён мёртвый код `expect_skip`; битый/чужой `studio/notes.json` сохраняется как `.bak.<UTC>` (новейшие 5) с предупреждением и переносом нечитаемых блоков; комментарий про `sparse plan` исправлен. CTest #12 → **17 кейсов**, гейты **12/12**, CI **`48660681842`**; дельта-ревью `3c2e925..0832ac5` — **`approve` на `0832ac5`** (7 миноров — follow-up, не fixed) | `0832ac5` |
| **S1 UI R4b** | `Rec` / `-> Track` / `Mon` (+ уровень −60…+6 дБ, шаг 0.5) в строке Inputs; `src/ui/RoutingListModel.{h,cpp}` — чистые хелперы состояния/шага; тонкий live-API `Session::updateRoutingSend` / `updateMonitorLevel` / `persistRoutingState`; один persist на drag; ячейка OFF остаётся на месте и включается обратно | `5a5a04c` |
| **S1 fixes (ревью)** | Честный текст `Rec` («assigns the record channel… until REC feeds the take writer, recording follows the arm»); повторное включение disabled-ячейки; компактные строки **40 px** (было 30; при панели 280 px видно 5 полных строк); свежесть аудит-копии; `save()` отложен до конца прохода (mid-pass) | `52dc88a` |
| **S1 fixes 2 (`97ecc83`)** | Отложенные сохранения принадлежат своей сессии: `createOrOpenEdit` флашит их в **старый** файл (до ретаргета `editFile`) и сбрасывает флаг, `stop()` тоже применяет; гейт отложенности = `isRecording()` только. Ложный бейдж: `duplicateRecordBadge` считает только **включённые** ячейки. Ghost-ячейки: OFF для несуществующей ячейки — no-op (без записи). Пресет откладывается мид-тейка (`setRoutingModel` идёт тем же путём). `preset: "manual"` вместо пустой строки. Disabled REC round-trip через save/open | `97ecc83` |
| **S1 fixes 3 (`d46fa2c`)** | **M1 (визуальный):** `-> Track` нёс свой `juce::LookAndFeel_V4`, а `Component::findColour` короткозамыкается на LookAndFeel компонента → стоковая палитра V4 вместо брендовой; override перенесён в **`BrandLookAndFeel`** (`getOptionsForComboBoxPopupMenu` → `withStandardItemHeight (20)`), `setLookAndFeel` из `src/` убран, попапы всех комбо — 20 px. m1–m5: flush в `close()` до `edit.reset()` через общий `flushPendingRoutingSave`; провал flush больше не молчит (`studioWarnings` + `lastError`); честные no-op сообщения («already …», без записи); успешный `save()` сбрасывает отложенный флаг — двойного `save()` на авто-стопе нет; коммент-ниты | `d46fa2c` |

Что реально есть в дереве сейчас: `src/studio/{RoutingModel,MonitorLimiterPlugin,TrackGainStagePlugin,StemsExport,WavExport,WavRepair,GainStageHints}.*`,
`src/ui/{StemSelection,CompactMeters,InputMenuModel,TimelineViewState}.*`. Чего **нет**:
`MonitorPanel`, `RoutingTab` — это остаток UI-части R4b (§5).

## 4. Ревью: `changes requested` на `660b3fa`, затем на `915bb86` → **`approve` на `94d5906`** и **`approve` на `3c2e925`**

Вердикт `code-reviewer` на `660b3fa` (2026-12-10): **`changes requested`**; `approve` на `660b3fa`
**не выдано**, установка сборки с этого коммита была **преждевременной**. Фиксы легли пакетами
**`915bb86`** (B1 + четыре мажора, B2 частично) и **`94d5906`** (оба мажора дельты + пять миноров;
что именно закрыто — §3). Дельта-ревью `915bb86..94d5906` — **`approve` на `94d5906`**: блокеров и
мажоров нет, замечания — доковые расхождения (исправлены этим пакетом) и ниты, которые закрыл
отдельный пакет `55de332` (§3). `approve` выдан на конкретный коммит: **любой следующий коммит
его аннулирует**, cleanup-ниты и S1 UI R4b пройдут собственным ревью. Гейты 2 и 4 на `94d5906` —
11/11 Release+ASan и CI `48635441927`.

**Cleanup/nits package `55de332` + `3c2e925`.** Закрыты все восемь нитов `approve`-раунда (хук
прохода сбрасывается и проверен откатом; `forceDeviceMonitorOff()` без `on`-ветки; prune после
`adopt`; `channelCount` из плана; схемный merge аудита; копия `previousTracks`; честный комментарий
про нормализацию) и добавлен CTest #12 `raw_radio_studio_concert_check_helpers` (device-independent,
13 кейсов на этом коммите). Гейты **12/12**, CI **`48649607253`**; дельта-ревью `94d5906..3c2e925` — **`approve` на
`3c2e925`** (блокеров и мажоров нет; оставшиеся миноры уходят отдельным **hygiene-пакетом** — в
доках они не описаны как сделанные). Оговорка: любой следующий коммит аннулирует `approve`; S1 UI R4b пройдёт своим ревью;
**стадийная приёмка R4b-6 (XR18 + наушники) открыта**.

**Hygiene package `0832ac5`.** Закрыты миноры ревью `3c2e925` (что именно — §3): хук выше
early-out'ов и проверен откатом в обе стороны; суженный классификатор (конфиг-отказ → FAIL);
`--expect-skip` как honest assert (pass/fail → exit 3); мёртвый код убран; `.bak` для нечитаемого
`notes.json` с переносом `warnings`; исправленный комментарий про `sparse plan`. CTest #12 → **17**
кейсов; гейты **12/12**, CI **`48660681842`**; дельта-ревью `3c2e925..0832ac5` — **`approve` на
`0832ac5`**. **Семь миноров остаются открытыми follow-up'ами** (не fixed): политика `.bak`
(локальное время/DST, fail-open, `warnings`, коллизии имён, тестовая дыра), асимметрия
`writeStudioNotes` без бэкапа/мержа и косметические ниты — список с привязкой к требованиям в
`EPIC9_GAPS.md` §5.4b «R4b follow-ups». Оговорка: любой следующий коммит аннулирует `approve`;
стадийная приёмка R4b-6 открыта.

**S1 UI R4b `5a5a04c` + правки `52dc88a`.** Первый UI-пакет маршрутизации: списки `Rec` / `-> Track` /
`Mon` (+ уровень) в строке Inputs, тонкий live-API, один persist на drag; правки ревью — честные
формулировки `Rec`, повторное включение disabled-ячейки, строки 40 px, свежесть аудита, отложенный
`save()` mid-pass. Гейты **12/12** (unit 145 / integration 167), CI **`48681854331`**; дельта-ревью —
**`approve` на `52dc88a`**.

**`97ecc83` → `d46fa2c`.** Ревью `52dc88a..97ecc83` дало **`changes requested`** с одним **мажором
M1 — визуальным**: комбо `-> Track` нёс собственный `juce::LookAndFeel_V4`, а
`Component::findColour` **короткозамыкается на LookAndFeel компонента**, поэтому стоковая палитра V4
подменяла брендовую (`bgPanel`/`border`/`accentMuted`), а строки попапа оставались дефолтной высоты.
`d46fa2c` перенёс override в `BrandLookAndFeel` (все комбо получают 20 px строки, ни один компонент не
переопределяет цвета) и закрыл миноры m1–m5 (flush в `close()`, провал flush не молчит, честные
no-op, двойной `save()` устранён). Гейты **12/12** (unit 145 / integration 169), CI **`48702243462`**.
Дельта-ревью `97ecc83..d46fa2c` — **`approve` на `d46fa2c`** (блокеров и мажоров нет; M1 и m1–m5
закрыты). Ревьюер вынес **шесть follow-up'ов (NEW-1…NEW-6)**, которые не блокировали установку и уходят
отдельным пакетом — список с привязкой к требованиям в `EPIC9_GAPS.md` §5.4b «Post-approve follow-ups».
Оговорка: любой следующий коммит аннулирует `approve`; стадийная приёмка R4b-6 (XR18 + наушники) открыта.

**Последствие для сборки (ограничение, не дефект).** После снятия device-monitor единственный путь
мониторинга входа — `MON`-шина, а UI пока не умеет создавать `MON`-ячейки: в сборке до S1 кнопка
`Monitor` даёт **тишину**, кроме пресета `Overdub 1 mic` (он заводит `IN 1 → MON`). Ячейки появятся
вместе со списками `Rec`/`Track`/`Mon` (очередь 1).

| ID | Класс | Находка (на `660b3fa`) | Статус |
|----|-------|------------------------|--------|
| B1 | блокер | при `monitorOn=false`/`close()` последний мониторимый блок оставался в неочищаемом `tempBuffer` JUCE и суммировался в каждый следующий блок; тест проверял только флаги | **закрыт** (`915bb86`) |
| B2 | блокер | `setMonitoringEnabled(true)` включал и Tracktion device-monitor, и `MON`-шину → на `Overdub 1 mic` микрофон слышен дважды; гейт глушил только device-monitor | **закрыт** (`915bb86` частично, `94d5906` полностью): внутри прохода `configureTracks` device-monitor ставится `off` безусловно, тест-хук читает режим устройства **во время** прохода |
| MAJOR-1 | мажор | вставка трека не сдвигала sends и не давала новому треку sends | **закрыт** (`915bb86`) |
| MAJOR-2 | мажор | `mixMonitorBlock` писал максимум 2 канала | **закрыт** (`915bb86`) |
| MAJOR-3 | мажор | у concert-сессий не было аудит-копии routing в `studio/notes.json` | **закрыт**: concert-**проект** — `915bb86`, **живая recording-сессия** — `94d5906` (`writeConcertRecordingNotes()` мержит routing + карту каналов + `pair_*` + `inputTrackModel`, вызывается и из `writeRoutingAuditCopy`, и после финализации — FR-RTM-14) |
| MAJOR-4 | мажор | `fromVar`/`defaults` молча деградировали (нет `enabled` → `false`, мусор → пустая модель «успешно», дубли входов) | **закрыт** (`915bb86`) |

Полные формулировки находок и таблица «находка → фикс» — `docs/EPIC9_GAPS.md` §7.2.
**Дельта-ревью `660b3fa..915bb86`: `changes requested`** — блокеров нет, **2 мажора** (device-monitor
inside the pass; аудит-копия для живой recording-сессии) и 5 миноров (два из них — оверклеймы в
доках, исправлены пакетом `1a2a122`). **Все семь закрыты в `94d5906`** (гейты 11/11, CI
`48635441927`). **Дельта-ревью `915bb86..94d5906` — `approve` на `94d5906`** (без блокеров и мажоров);
оговорка: следующий коммит аннулирует `approve`, cleanup-ниты и S1 пойдут своим ревью (§4).
**Cleanup/nits `55de332` + `3c2e925`:** CTest **12/12**, CI `48649607253`, **`approve` на
`3c2e925`**.
Решения владельца (2026-12-10, окончательные), реализованные пакетом: **`MON`-шина — единственный
путь мониторинга входов в v1** (device-monitor для входов ставится `off` **внутри** прохода `configureTracks`
безусловно с `94d5906`, проверяется тест-хуком; `monitoringEnabled` включает только `MON`, гейт
тейка глушит и её); **у входа
один tap — `post-trim`**; оверлей Epic 3
переименовывается в **`Outputs`**, имя `Routing` отдаётся матрице; панель Monitor — **немодальный
оверлей по кнопке**.

## 5. Дальше по плану

| Очередь | Работа | Требования | Файлы (план) |
|---------|--------|-----------|--------------|
| 0 | **Пакет NEW-1…NEW-6** (follow-up'ы `approve`-раунда `d46fa2c`, не блокировали установку): видимость провала flush в `performClose`/`createOrOpenEdit`, тест no-op `onInputMon`, `save()` вместо pre-check `hasWriteAccess()`, `saveAs()` сбрасывает флаг, формулировка теста. Отдельным пакетом со своим ревью | FR-RTM-14, FR-RTM-11, D33 | `src/ui/MainComponent.cpp`, `src/studio/Session.cpp`, `tests/*` |
| 1 | **REC → take writer** (следующий пакет, FR-RTM-3): писатель читает `REC`-ячейки, `post-trim`, один источник на канал; до него запись идёт по `Arm` | FR-RTM-3/9 | `Session.*`, рекордер |
| **S2** | **Оверлей Monitor** — немодальный, по кнопке `Monitor`: источники + уровень −60…+6 дБ шаг 0.5 + mute | FR-RTM-11 | новый `MonitorPanel.*` |
| **S3** | **Общий уровень монитора** — один на все источники, −60…+6 дБ | FR-RTM-11 | `Session.*`, `MonitorPanel.*` |
| **S4** | **`Monitor on/off` в строке трека** (TrackRow стрипа) | FR-RTM-10 | `MixerPanel.*` |
| **S5** | **Вкладка «Routing»** (три таблицы, tap-dots + легенда, точка по умолчанию) **и переименование оверлея Epic 3 в `Outputs`** | FR-RTM-12/14 | новый `RoutingTab.*`, `RoutingPanel.cpp` (только заголовок/кнопка) |
| **S6** | **Пресеты + undo** (`Concert 18ch` / `Overdub 1 mic` / `Board L/R`, один undoable шаг) | FR-RTM-14 | `RoutingModel.*`, `MainComponent.*` |
| 7 | **Track→MON**: send-плагин + ring buffer, задержка на блок — сейчас модель принимает `TRK→MON`, но **звука нет**; отдельная стадия после фикс-пакета и UI | FR-RTM-7/11/17 | `Session.cpp`, плагин сенда |
| 8 | **R5 — автоматизация** (фейдер/панорама, read/touch/latch/write, один проезд = одна undo, lane-UI на зуме R3) | FR-AUT-1…8 | `Session.*`, lane-UI |
| 9 | **R6 — мастеринг**: LUFS/TP (EBU R128), рендер региона/трека/стемов, доставка `studio/Renders/*.wav` 24/48 + JSON-отчёт, A/B с эталоном `cm` (`<cm-project>/master/*.wav`), решение по dither (R6-9, дефолт off на 24 бит) | FR-MST-1…7, FR-AB-1…5 | `WavExport.*`, новый `Renders/` |
| 10 | **R7 — наставник** (opencode-агент вне приложения, `studio/mentor/context.json`) | FR-MM-16 | docs/skill |
| 11 | **Soak 2 ч × 18 кан. через USB-петлю** + `kill -9` drill — гейт D31; без него живые концерты остаются на `cm-record` | NFR-CAP-1…5 | `docs/RECORDING_SOAK.md` |

## 6. Как поставить сборку (macOS)

```bash
gh run download <runId> -n raw-radio-studio-0.1.3-macos      # артефакт из CI (dmg)
# имя файла: raw-radio-studio-0.1.3-macos-arm64.dmg (или -x86_64; dmg одноархитектурный)
hdiutil attach -nobrowse raw-radio-studio-0.1.3-macos-arm64.dmg
cp -R /Volumes/raw-radio-studio/raw-radio-studio.app /Applications/
hdiutil detach /Volumes/raw-radio-studio
xattr -dr com.apple.quarantine /Applications/raw-radio-studio.app
RRS_DEBUG_GUI=1 open -a raw-radio-studio                      # запуск с диагностикой GUI
```

Артефакты CI (`.github/workflows/ci.yml`): `raw-radio-studio-<версия>-macos` (`dist/*.dmg`),
`raw-radio-studio-<версия>-linux` (`.AppImage` + `.deb`), retention 14 дней; сборки **неподписанные**
(notarization отложена, §8.5 спеки). Сборка под конкретный пакет ревью — только с коммита, у
которого есть `approve` и зелёный CI.

## 7. Ключевые решения (D26–D33, спека §12)

| ID | Решение |
|----|---------|
| D26 | Студия — **единственный** инструмент сведения/мастеринга; внешних DAW нет; только сторонние плагины (своего DSP нет); бит-в-бит воспроизводимость не обещается — детерминизм живёт в `cm` |
| D27 | Импорт cm-сессии — **read-only**, файловый; маркеры → маркеры/именованные регионы; состояние студии — в `<cm-project>/studio/` |
| D28 | Доставка — **только WAV 24 бит на частоте сессии** (сессия/регион/стемы); MP3 320 + ID3 + checksums — вне приложения (`cm`/ffmpeg) |
| D29 | Запись — **нативный рекордер в студии** (свой writer thread, 18–32 моно-канала, метры/армы на канал, пресеты), не супервизор над `cm-record` |
| D30 | Формат записи — cm-совместимый (`record.json` v3 + `journal.jsonl` + `audiofiles/*.wav`); RF64 — писателем JUCE; `verify`/`repair` делегируются CLI `cm-record` |
| D31 | Гейт переключения: живые концерты на `cm-record`, пока не пройден soak (2 ч × 18, 3 ч × 32, 0 xrun, equal lengths, verify/repair зелёные, `kill -9` drill) |
| D32 | Маршрутизация студии: приёмники **`REC` / `MON` / `MAIN`**, типизированные источники **`IN 1..N`** (каналы устройства; XR18 = 18, не предел) и **`TRK 1..N`**, точки съёма **`post-trim` / `pre-fader` / `post-fader`**; списки — основной UI, «Routing» — обзорная матрица; дубли отправок отказывает **модель**; в пульт студия **не пишет** (никаких OSC/MIDI/сеть) |
| D33 | Состояние маршрутизации — **Edit state** (`routing.sends[]` как custom ValueTree в `.tracktionedit`) = единственный источник истины; `studio/notes.json` — только аудит-копия (расходятся → побеждает Edit, копия перезаписывается). `Board L/R` = два моно-трека + линк-пара, **не** стерео-трек; пресет задаёт только sends |

Матрица и инварианты (FR-RTM-1…17):

| Приёмник | Источники | Tap | Правила |
|----------|-----------|-----|---------|
| `REC` | `IN 1..N` | `post-trim` | один источник на канал; два armed-трека с одного входа = **два файла + бейдж-предупреждение**, не ошибка |
| `MON` | `IN` + `TRK` | вход `post-trim` (v1 — **единственный** tap; `post-fader` для входа появится вместе с input-фейдером/FX), трек `post-fader` | своя громкость на источник (−60…+6 дБ, шаг 0.5) + отдельный mute; **монитор никогда не включается сам**; выход на встроенные динамики — подтверждение с предупреждением о петле |
| `MAIN` | `TRK` | `post-fader`/pan | мастер-сумма + мастер-лимитер; `TRK→MON` и `TRK→MAIN` одновременно — намеренно (наушники vs микс) |

Инварианты: **усиление применяется ровно один раз** (при `post-trim` фейдер входа не звучит,
при `post-fader` — звучит; уровень ячейки добавляется один раз); **запись pre-fader** — mute, solo,
фейдеры и уровень монитора не меняют файл; **trim = запись**, **input fader = монитор**,
**track fader = мастер**; `LIM off` = 0 dBFS, `LIM on` = потолок; лимитер — мастер-плагин и в
оффлайн-рендере bypass.

## 8. Известные ограничения (проверено в коде, не переоткрывать)

Полный список — `docs/EPIC9_GAPS.md` §4 (R1 §4.1, R2/R2b §4.2). Главное для текущей работы:

1. **`TRK→MON` не звучит.** Модель принимает send, аудио-пути нет — send-плагин + ring buffer и
   задержка на блок остаются в работе (см. §5, шаг 2).
2. **Дубль-тейк = копия файла.** Tracktion даёт одному входу одну цель записи, второй armed-трек
   получает побайтовую копию — та же performance, не независимый второй дубль.
3. **RF64-writer для merged >4 ГиБ отсутствует.** Мультисегментный тейк (рестарт графа) склеивается в
   обычный WAV; выше 4 ГиБ (≈ 8.28 ч 24/48 моно) — вне контракта. Односегментные тейки идут через
   RF64-путь JUCE.
4. **Per-track output routing на произвольные пары выходов XR18** — `later` (микс уходит в Out 1/2).
5. **LUFS/LUFS-M/TP — R6**, сейчас их нет.
6. **Headless-аудиотест `MON` ограничен.** В хостед-харнессе (`AudioEngine(false)`) tap — это
   `callbacks[0]`, где выход алиасит вход, и alias-guard штатно отключает запись `MON`; математика
   микса покрыта юнит-тестами `monitorCellGain`/`mixMonitorBlock`. Поэтому накопление блока в
   `tempBuffer` (B1, §4) этот путь не ловит — фикс-пакет обязан добавить отдельный тест на
   «MON замолкает при off/close»; «слышно ли» — по-прежнему приёмка на Mac + наушники.
7. Нет runtime-восстановления по журналу, нет счётчика xrun в UI, нет блокирующего алерта при потере
   устройства, `cm-record verify|repair` не обёрнуты, `record.json` в CI со схемой не сверяется,
   32-канальная запись не замерена.
8. **Общий monitor level — в плане, не реализован** (FR-RTM-11). Per-source уровень и mute есть в
   модели (`RoutingModel::Send.gainDb`/`mute`, −60…+6 дБ, шаг 0.5), но **не в UI**, и **общего**
   уровня монитора пока нет. Монитор входов идёт через `MON`-шину (v1, решение владельца
   2026-12-10), поэтому вход **не** проходит через FX/фейдер записываемого трека — в v1 это
   осознанно. Trim `WaveInputDevice::inputGainDb` общий для записи и мониторинга by design (R2b-3).
   **B2 закрыт в `94d5906`:** device-monitor ставится `off` **внутри** прохода `configureTracks`
   безусловно (`monitoringEnabled` в этой строке не участвует), тест-хук читает режим устройства во
   время прохода; `enforceDeviceMonitorOff()` вне прохода остаётся страховкой.
9. Точность `--bench-project` частичная: `scrollFps`/`zoomOpsPerSec` — тайминги view-функций, не
   рендера; SLA на 18-канальной 56-минутной фикстуре **не замерен** (NFR-MM-1…4 не приняты).
10. **Монитор: с S1 `MON`-ячейку можно создать вручную** — в строке Inputs есть `Mon` (+ уровень
    −60…+6 дБ, шаг 0.5); вход слышен, **если ячейка включена и мониторинг включён** (сама ячейка
    монитор не включает). Без ячейки кнопка `Monitor` по-прежнему даёт тишину, кроме пресета
    `Overdub 1 mic`. Трековый `Mon` (`Monitor on/off + level` в стрипе) и общий уровень — S4/S3.
    Device-monitor для входов не используется (`94d5906`) — это ограничение сборки, не дефект.
11. **`Rec` назначает канал записи, но запись пока идёт по arm.** `REC`-ячейки принимает модель и
    показывает/правит UI (`5a5a04c`, `52dc88a`), однако **take writer их не читает**: рекордер
    пишет по `Arm` / `IN→TRK`. Пакет **REC → take writer** — следующий по плану (до S2/S4); до него
    «один источник на канал, `post-trim`» — контракт модели, а не поведение рекордера. Формулировки
    в доках и в тултипе `Rec` именно такие; «records» про REC не пишем.

12. **Провал записи при закрытии/смене сессии пока виден только в `studioWarnings`.** `performClose`
    после `session.close()` печатает «Session closed.» и не читает `lastError`/`studioWarnings`, а
    `createOrOpenEdit` игнорирует результат flush — то есть о неудачном отложенном сохранении
    пользователь узнаёт только из сайдкара, когда правка уже потеряна. UI-поверхность уведомления —
    в работе (**NEW-1/NEW-2**, `EPIC9_GAPS.md` §5.4b «Post-approve follow-ups»). Известное ограничение
    сборки, не дефект новой фичи.

## 9. Тест-сессии (проверено на месте, 2026-12-10)

| Путь | Что внутри |
|------|-----------|
| `~/Downloads/test/test1.tracktionedit` | маленький Edit (13.5 KB), 3 входа — быстрый смоук модели/маршрутизации |
| `~/concerts/rap-061226-nik-7` | `record.json` v3 + `journal.jsonl` + `audiofiles/`: **3 канала** (`mic`, `room_l`, `room_r`), `frames = 11 107 584` ⇒ **231.4 с** |
| `~/concerts/projects/lissa-day-041226` | реальная сессия-эталон: `raw/recording.json`, **4 канала** (`mic_1`, `mic_2`, `room_l`, `room_r`), `frames = 160 599 296` ⇒ **3345.8 с = 55:45**; эталон мастеринга от `cm`: регион «Нико - трек 1» 100.2 с, `report/master.json` — **−13.6 LUFS / −1.9 dBTP** |
| `~/concerts/_acceptance/concert-2026-12-07` | приёмочный набор: `concert-2026-12-07/`, `logs/`, `report/`, `run/` |

18-канальной 56-минутной фикстуры на диске **нет** — её нужно генерировать харнесом (~8.6 ГБ
24/48) прежде чем принимать любые числа SLA.

## 10. Долг документации — что синхронизировано и что осталось

Синхронизировано:

- `71a1244` — статусы R4/R4b в `EPIC9_GAPS.md` (§5.4/§5.4b, §4.2 п.15, новый §7.2), спека 1.14.0
  (FR-RTM-4 v1-факты, поверхность панели Monitor, `Outputs`/`Routing`), `USAGE*`.
- `b8505af` — sanitize сборочного хоста (публичный репо) + честная формулировка `Outputs`/`Routing`
  для текущей сборки в обоих `USAGE*`.
- `f691764`/`512cac4`/`484943c` — новый порядок гейтов (`DEVELOPMENT.md` §1/§2, `AGENTS.md`,
  `PLAN` §0.5/§10, `HANDOFF` §2), разрешённая throttled-сборка на Mac, тогдашнее число CTest **11**
  (README, `DEVELOPMENT.md`, `HANDOFF`; **12** с `3c2e925`), статусы R4-3 `open` / R4-8 `partial` по
  фактам кода.
- `1a2a122` — сняты два оверклейма после ревью дельты (device-monitor, живая recording-сессия).
- `94d5906` — фикс-пакет дельты (2 мажора + 5 миноров); статусы в §3/§4, `EPIC9_GAPS.md` §5.4b
  (R4b-8) и §7.2.
- `965a05a` — замер throttled-сборки на Mac (тайминги, `--jobs 4`, `CTEST_TIMEOUT`); **уточнение**: 900 с
  — это `--test-all` (полный `ctest`), у `--test` свой `CTEST_FAST_TIMEOUT` (300 с). Повторный замер
  `--test`: **3/3 passed за ~3.1 с**, сборка — `ninja: no work to do`, весь запуск ≈12 с.
- этот пакет — CTest **12** (`55de332`/`3c2e925`), skip-классификатор `1930de3` (skip при нехватке
  каналов, `--expect-skip` → exit 3), правило про mtime при `rsync` на сборочную машину.
- `3b1c2ff` — `approve` на `0832ac5`, follow-up'ы (7 миноров) в `EPIC9_GAPS.md` §5.4b.
- `5a5a04c`/`52dc88a` — S1 UI R4b (`Rec`/`Track`/`Mon` в Inputs), `52dc88a` — **`approve`**.
- `97ecc83`/`d46fa2c` — отложенные сохранения, честный бейдж/no-op, ghost-ячейки, бренд-тема комбо
  (M1); дельта-ревью `97ecc83..d46fa2c` идёт. Разрыв `REC`↔take writer — `EPIC9_GAPS.md` §5.4b (R4b-9).

Осталось:

- раздел про маршрутизацию (`Rec`/`Track`/`Mon`, панель Monitor, вкладка `Routing`) в `USAGE*`
  **не описан** — писать, когда UI появится в дереве (сейчас его нет);
- цифры прогона (`0832ac5`: unit 144 / integration 165 / classifier 17, 12/12) в этом файле — **по
  отчёту агента**; после собственного прогона заменить пометку на подтверждённые значения;
- `EPIC9_GAPS.md` §5.4b: `TRK→MON` аудио, общий monitor level, UI-часть и приёмка на XR18 — статусы
  трогать только в пакете, который меняет соответствующий код;
- `STUDIO_SPEC.md` §3.11: FR-LIM-3 (отдельная «active» лампа, разделение current/max-hold) и
  FR-LIM-6 (`notes.json` vs Edit state) по-прежнему расходятся с кодом — фиксировать при пакете R4-8.
- **Семь миноров hygiene-ревью — открытые follow-up'ы** (не fixed): `.bak`-политика аудит-копии
  (локальное время/DST, fail-open, `warnings`, коллизии, тестовая дыра), асимметрия
  `writeStudioNotes` (FR-RTM-14/D33) и косметика — список в `EPIC9_GAPS.md` §5.4b «R4b follow-ups».
- **Шесть follow-up'ов `d46fa2c`-ревью (NEW-1…NEW-6)** — не fixed, пакет в работе: видимость провала
  flush в `performClose`/`createOrOpenEdit` (NEW-1/NEW-2, FR-RTM-14), тест no-op `onInputMon`
  (FR-RTM-11), `save()` вместо pre-check `hasWriteAccess()` на шаре (NEW-4, FR-RTM-14/D33),
  `saveAs()` без сброса флага (NEW-5), формулировка теста (NEW-6) — `EPIC9_GAPS.md` §5.4b
  «Post-approve follow-ups».

## 11. Факты и проверки, на которых построен файл

- `git rev-parse --short HEAD` → `d46fa2c`; `git show --stat` по `d46fa2c`, `97ecc83`, `52dc88a`, `5a5a04c` (S1 UI R4b),
  `3c2e925`, `55de332`, `1930de3`, `94d5906` и `915bb86` — состав пакетов (`src/ui/*`,
  `src/studio/*`, `tests/*`, `CMakeLists.txt`, `docs/EPIC9_GAPS.md`).
- `src/ui/RoutingListModel.h` — `recordStateFor` / `trackForInput` / `nextFreeRecordChannel` /
  `monitorCellFor` / `stepMonitorLevel`; `src/ui/InputsTracksPanel.cpp` — тултип `Rec` «Until REC feeds
  the take writer, recording follows the arm (IN -> track)»; `Session.h` — `updateRoutingSend`,
  `updateMonitorLevel`, `persistRoutingState`; `InputsTracksPanel.h` — `preferredHeight = 280`.
- CI: `48702243462` → `success`, `headSha = d46fa2c` (macos/ubuntu/asan 12/12); ранее `48681854331`
  на `52dc88a` и `48660681842` на `0832ac5`.
- `git show 55de332` — восемь нитов (хук прохода, `forceDeviceMonitorOff()`, prune после `adopt`,
  `channelCount`, схемный merge, копия `previousTracks`, комментарий про нормализацию);
  `git show 1930de3` — `tests/concert_check_helpers.py` + `test_concert_check_helpers.py`
  (13 кейсов на `1930de3`, **17** после `0832ac5`) и skip при нехватке каналов; `git show 3c2e925` —
  регистрация CTest #12; `git show 0832ac5` — hygiene-пакет (хук выше early-out'ов, суженный
  классификатор, honest `--expect-skip`, `.bak` для нечитаемого `notes.json`).
- `git log --oneline` / `git show --stat` по `7691d63`, `c25ebf8`, `660b3fa` — состав пакета R4b;
  `git show --stat` по `a0e89e8` (стерео-метры), `b18653b`/`2e05e6c`/`07d6bcf`/`cab5889` (лимитер),
  `8fab97a`/`b59c00c` (стемы + прогресс/cancel), `87fbea5`/`d00d027`/`8fce810` (gain staging) —
  статусы §3 `EPIC9_GAPS.md`.
- CI: `48649607253` → `success`, `headSha = 3c2e925` (macos 12/12, ubuntu 12/12, asan 12/12);
  ранее `48635441927` на `94d5906` (11/11), `48620052364` на `915bb86` и `48591139689` на `660b3fa`. **Зелёный CI не заменяет ревью** —
  вердикты `changes requested` по `660b3fa` и по дельте (2 мажора + 5 миноров, закрыты в `94d5906`).
- `grep -c add_test CMakeLists.txt` → **12** (2 тестовых бинаря + 10 headless-хелперов, #12 —
  `raw_radio_studio_concert_check_helpers`); было 11 до `3c2e925`; на
  `6c76b6e`/`d91b3b2`/`64d8375` было 10 — отсюда «10/10» в исторических записях `EPIC9_GAPS.md`
  §3.5/§7, это не текущее число.
- `src/studio/RoutingModel.h` — `Receiver{REC,MON,MAIN}`, `SourceKind{Input,Track}`,
  `Tap{PostTrim,PreFader,PostFader}`, `Send` (`enabled`, `gainDb`, `mute`), `Preset`,
  `shiftAfterTrackInsertion`; `Session.h` — `getLinkGroups`, `monitorGateEnabled`, `setMonitorMode`,
  `insertPlugin(int trackIndex, …)` (**только дорожка**); `WavExport.h` — `getProgress()/cancel()`;
  `ui/MixerPanel.h` — `limiterToggle`/`limiterCeiling`; `studio/GainStageHints.h` — порог 3 dB/2 с,
  low input −40 dB/3 с, makeup −12…+24 шаг 0.5; `ui/MixerPanel.cpp` — два бара L/R на стрип.
- `Session::writeStudioNotes` / `writeConcertRecordingNotes` — concert-**проект** пишется через
  `writeStudioNotes` (`915bb86`); **живая recording-сессия** — через `writeConcertRecordingNotes()`,
  который с `94d5906` мержит `routing` + карту каналов + `pair_*` + `inputTrackModel` и вызывается из
  `beginConcertRecording()`, из `writeRoutingAuditCopy()` и после финализации (FR-RTM-14).
- `Session::configureTracks` — с `94d5906` ставит device monitor `off` **безусловно** внутри прохода
  (`monitoringEnabled` в этой строке не участвует); тест-хук под `RRS_STUDIO_TEST_HOOKS` читает режим
  устройства **во время** прохода.
- `Session::forceDeviceMonitorOff()` (после `55de332` — без `on`-ветки) / `beginMonitorGate` — вне
  `configureTracks` device-monitor для входов принудительно off, гейт глушит `MON`-шину.
- `RoutingModel::fromVar` — после `915bb86` нет `enabled` → ENABLED, мусор → ошибка с фолбэком на
  дефолты (MAJOR-4 закрыт).
- `RoutingModel` после `94d5906` — `snapMonitorDb` при загрузке (`−3.7`→`−3.5`, `−80`→`−60`, ячейка не
  теряется), `setRoutingModel` возвращает `bool` и валидирует, `remapTrackSources` для вставки/удаления
  в середине, `adoptConcertInputModel` через общий сеттер (дефолтные ячейки `REC`/`MAIN`).
- `src/studio/MonitorLimiter.{h,cpp}` — `grMax` с затуханием 0.5 с (max-hold); отдельной «active»
  лампы и разделения current/max-hold **нет**, GR выводится текстом (`ui/MeterPanel.cpp`,
  `ui/CompactMeters.cpp`), `LIM`-чип в `ui/MixerPanel.cpp` — только вкл/выкл + потолок.
- `src/ui/PluginBrowser.cpp` — цель вставки выбирается только по аудио-дорожкам (`trackBox`,
  `getNumAudioTracks`), цели «Master» нет → R4-3 открыт.
- `python3` по `record.json`/`recording.json` — каналы и `frames` тест-сессий (§9).
- `ls src/ui` — `MonitorPanel`/`RoutingTab` отсутствуют (UI R4b не начат).
- Версия из `CMakeLists.txt` → `VERSION 0.1.3`; имя артефакта из `.github/workflows/ci.yml` →
  `raw-radio-studio-${{ env.STUDIO_VERSION }}-macos`.
- **Не выполнялось здесь:** сборки, `ctest`, ASan, установка dmg, приёмка на железе — это гейты 2 и 5,
  они закрываются автором и владельцем, а не этим документом. Числа прогона (12/12, unit 144,
  integration 165 на `3c2e925`) — **по отчёту агента**, в этом хендоффе не перепроверялись.
