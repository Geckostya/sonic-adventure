# Передача работы: функциональные тесты OpenSA/reshaped

Этого файла достаточно, чтобы продолжить без прежнего контекста.

**Один тест падает намеренно**: `us:src/object/placement::an_acts_objects_appear`,
из-за ошибки, по которой в US-версии порта не появляется ни один расставленный
объект (см. FINDINGS.md). Он пройдёт, когда US-ветка `add_placements` вызовет
`placement_forget_reaches`. Тогда уберите из `load()` и `change()` этого теста
такие же вызовы, которые сейчас её заменяют.

## Утро 23 декабря (новее всего остального)

- **Полный прогон** (начат в ночь на 23-е): 64 бита 25 090 прошли, 32 бита
  25 094, с проверкой памяти 25 250. Падает намеренно только
  `us:src/object/placement::an_acts_objects_appear`. Четыре падения тележек в
  первых двух прогонах (`stg03/cart`, `minicart/e_cart`) исправлены по ходу.
- **Персонажи:** добавлено 18 ситуаций, строк проходится 80–89%, повторный
  замер мутациями в REPORT.md.
- **Подробные тесты модулей:** все боссы; из уровней последними сделаны
  `stg08/{snowman, icecap}`, `stg06/{robo, hatch, cannon_b}`,
  `stg04/{police, tank}`, `stg12/e105`, `stg02/windy`, `stg01/springboard`,
  `stg10/elastic_fence`.
- **Что осталось:** `"$PY" $H/left.py` перечисляет модули без подробных тестов,
  самые ветвистые первыми. Почти всё в `movie/sdk` и `cart_debug` малоценно.
  `"$PY" $H/code.py modules/STG/ИМЯ.c` печатает код модуля без включений и
  данных диска.
- **Порядок работы с модулем:** прочитать код; посмотреть, чего ему не хватает,
  в `build/game-tests/plain/us/tests/modules/smoke/STG/ИМЯ/stubs.c`; написать
  `modules/STG/ИМЯ.c`; `bash $H/tm.sh STG/ИМЯ`; затем `bash $H/ta.sh STG/ИМЯ`
  (64 бита, 32 бита, проверка памяти); коммит.
- **Общие заголовки** в `modules/b_chaos0/`: `children.h` (задачи, их записи и
  куча; `CHILD_FLAGS`, `CHILD_SHAPES`, `OWN_HEAP_CALLOC`, `CHILD_HEAP_ALLOC`),
  `luck.h` (броски `rand`), `reckon.h` (углы и расстояния), `placed.h` (точка
  под текущей матрицей, `CHECK_AT`), `fight.h`, `playing.h`, `invert.h`. Общие
  случаи для похожих модулей: `stg01/band_cases.h`, `stg03/cart_cases.h`,
  `stg05/e100_cases.h`, `stg07/path_camera_cases.h`, `adv00/crowd_cases.h`.
- **Ловушки:** функция, которой нет, молча возвращает 0, и тест проходит не по
  той причине: чистые помощники (`angle_distance`, `player_get`, `atan2f`) надо
  задавать. Вызовы тумана и света SDK обращаются к железу: их подменяют через
  `#define` до включения файла игры (пример в `stg08/icecap.c`). Модели с диска
  пусты: дерево объектов тест строит сам. Тест стека матриц начинает с
  `njInitMatrix(stack, 16, 0)`. После неудачной сборки остаётся старый
  `test.exe`.

## Ночь на 23 декабря

- **Шесть персонажей** (`player/{sonic, knuckles, tails, amy, big, e102}`):
  каждый режим прогоняется с каждой командой (51) и в каждой из 35 ситуаций
  (`src/player/character_situations.h`), отпечатки лежат в
  `src/player/pins/ИМЯ.inc`. Покрытие строк: sonic 73,5%, e102 74,4%, big 71,2%,
  tails 64,8%, amy 63,9%, knuckles 63,1% (до охоты за осколками, она добавлена
  позже). Охота Наклза проверена отдельными тестами.
  - `bash $H/crashes.sh ИМЯ [us|jp]`: какие сочетания падают и на какой строке.
  - `python3 $H/pins.py ИМЯ...`: переписать отпечатки, только если изменение
    задумано. Перед этим собрать тест через `t.sh`.
  - Новые ситуации добавлять в конец `enum situation`, иначе сдвинутся старые.
  - Не достигаются: `*_look_*`, `*_sway_*`, часть задач доски Соника и Тейлза,
    `light_dash`, `light_attack`, `super_*`.
- **Скорость.** `game_tests.py` больше не перечитывает имена всех объектов SDK
  при каждом запуске. `t.sh`, `tm.sh` и `snap.sh` берут обычный Python для
  Windows (`handoff/python.sh`, переменная `PY`): с ним прогоны идут в 2–6 раз
  быстрее, чем с Python из MSYS2. Результаты совпадают. Прямые запуски ниже
  тоже лучше делать через него: `. $H/python.sh; "$PY" tools/game_tests.py`.
- `save/card.c`: 68,3%, 413 выживших, из них 393 в редакторах света и палитры.
  Картинка редактора палитры с тех пор закреплена.
- `src/main.c`: выборка 300 мутантов, 70,4%. Почти все выжившие меняли ответ
  шага режима, теперь его проверяет `CHECK_MODE`.

## Задача

Слова Константина: «Нужно весь его код покрыть функциональными тестами. Тесты
должны покрывать не только базовые сценарии, но и крайние случаи». Согласованный
объём: для общего кода (`src/`) тесты с мутационной проверкой, для модулей
(`modules/`) дымовые тесты и проверки свойств. В конце нужен отчёт на русском.

- Папка: `C:\Projects\OpenSA\reshaped`, ветка `claude/functional-tests`. С
  22 декабря она на GitHub (Константин попросил запушить). Репозиторий
  публичный. PR без его просьбы не открывать, в `main` не сливать.
- `C:\Projects\sonic-adventure` (оригинал) и `C:\Projects\OpenSA\enhanced` не
  трогать. `US_COORDINATION.md` в корне чужой, в коммиты не добавлять.
- Тесты описывают то, что код делает сейчас. Баги игры не чинить, а записывать
  в `FINDINGS.md`.

## Что где лежит (`engine/tests/game/`)

- `src/`, `modules/`: подробные тесты, путь повторяет путь файла игры.
  `src/smoke/`, `modules/smoke/`: сгенерированные дымовые тесты.
- `fakes/`: подменные функции SDK. `check.h`: макросы проверок.
- `equivalent.txt`: мутанты, которые ничего не меняют.
- `FINDINGS.md`: все найденные баги и странности, основа отчёта.
- `handoff/NOTES.md`: как устроен каркас и на чём легко ошибиться, оценки
  мутационной проверки, заметки о выживших. **Прочитать до первого теста.**
- `handoff/mutants/*.txt`: логи мутационной проверки, `src/player/fishing.c` =
  `player_fishing.txt`. `handoff/*.sh`, `*.py`: скрипты запуска.
  Там, где `NOTES.md` упоминает `$S`, смотреть в `handoff/`.

## Готово

- Все файлы `src/` с логикой имеют подробные тесты (исключение проверить:
  раздел «Осталось», пункт 6).
- Дымовые тесты: 1241 файл, около 7500 проверок. 94 функции исключены, причины
  в `src/smoke/left_out.txt`.
- Подробные тесты модулей: 118 файлов. Полностью `al_main`, логика `al_race`, почти
  весь `shooting`, 8 файлов `stg09`, 5 `minicart`, 2 `adv02`, по одному в
  `adv0100` и `sboard`. Остальные папки покрыты только дымовыми тестами.
- 32-битная сборка (`--m32`): полный прогон был зелёным после исправлений.

## Сначала: перепроверка поворотов

В `fakes/transform.c` функции `njRotateXYZ` и `njRotateZXY` поворачивали оси в
обратном порядке. Исправлено по `sdk/ninja/njRotateXYZ.c`, `njRotateZXY.c` и
`engine/dc/ninja/`. После исправления:

- 26 файлов тестов, чьи исходники вызывают эти функции напрямую, прогнаны в
  обычной сборке и проходят. Три ожидания (`draw/action.c`,
  `draw/action_link.c`, `modules/shooting/tornado.c`) были подогнаны под старый
  порядок и исправлены.
- **Не проверено:** все остальные тесты (функции могут вызываться косвенно),
  дымовые тесты, ASan и `--m32` после исправления.
- Мутационные оценки файлов с этими функциями сняты со старым порядком.

Если тест упал на повороте, вывести ожидание заново из порядка (XYZ: точка
поворачивается вокруг x, потом y, потом z; ZXY: z, x, y), а не переписать
фактическое значение.

## Состояние на вечер 22 декабря (раздел новее остальных)

- Пункты 2 и 3 ниже сделаны: `shooting` закончен, ASan пройден.
- `stg09`: подробные тесты у 21 файла, добавлены dice, cannon, drop_target, hook,
  emerald, gold_coin, launcher, bumper, chao, obstacle, sling, invisible, manf.
  Дальше по пользе: stopper, table_lamps, table_neon, rides, flipper, fan.
- Рыбалка: 80,7%, осталось 269 выживших (не 524).
- Черновик отчёта: `REPORT.md`. В конце обновить числа.
- Полный прогон на Windows (обычный, затем `--m32`): логи
  `build/handoff/full_plain.log`, `full_m32.log`.

## Поздний вечер 22 декабря (новее всего остального)

- Выжившие мутанты разобраны для объектов, отрисовки, эффектов, игроков, Хаоса,
  животных, `stage` и врагов. Повторно эти файлы не мутировались.
- `stg09`: добавлены stopper, table_lamps, table_neon, flipper, lanes, rides, fan.
  Не начаты: slot_sign, transfer_gate, roll_up, shutter и другие.
- `adv03/kinds.c` теста не требует: это таблица без логики.
- `src/debug/host.c` проверен, тест дополнен (пункт 6 сделан).
- `src/save/card.c` мутируется дольше трёх часов, лог пишется только в конце.
- Самое полезное дальше: `player/{sonic, knuckles, tails, amy, big, e102}`. По
  малой выборке оценка `sonic` 12,5%. 8,4% у `player_collide` значит меньше: это
  один из пяти тестов `player.c`, мутированный без остальных.

## Осталось, по порядку

1. Полный обычный прогон, починка упавшего. Весь набор не укладывается в
   10 минут, запускать в фоне.
2. `modules/shooting/{scene_zako, scene_renzako, shooting}.c`: последние файлы
   с логикой в `shooting`. Образцы: `modules/shooting/zako.c`, `foes.h`.
   Их выстрел и падение почти повторяют `zako` и `renzako`.
3. ASan для новых тестов `shooting/{carrier, carrier_hodai, kirai, scenery,
   camera, tornado}`: под ним они ещё не запускались.
4. `modules/adv03/kinds.c`, затем логика `stg09` и остальных модулей.
5. Мутации: дочитать `src/save/card.c` и `src/main.c` (остановлены на
   середине, логов нет), затем 115 файлов из `handoff/unmut.txt` за вычетом
   тех, у кого уже есть лог в `mutants/`.
6. Проверить, что у `src/debug/host.c` есть подробный тест (файл
   `src/debug/host.c` среди тестов есть, полнота не проверена).
7. Финальный прогон: обычный, `--asan`, `--m32`, `--coverage`. Отчёт на русском:
   баги из `FINDINGS.md`, классы выживших мутантов, чего тесты не видят
   (данные с диска на хосте пустые, поэтому логика, которой они управляют,
   проверена только на таблицах из самих тестов).

## Что можно отдать независимо

Куски не пересекаются по файлам. Двум исполнителям нельзя одновременно запускать
мутации (общая папка `build/m`) и править `fakes/`, `check.h`,
`equivalent.txt`; второму лучше работать в своей копии папки.

- **А. Выжившие мутанты.** Для каждого: добавить проверку в тест или, если
  поведение не меняется, строку в `equivalent.txt` с причиной. Очередь:
  `player/fishing` (524 выживших), `save/mail` (193), `debug/fog_editor` (303),
  `debug/seq_editor` (87), `system/texture` (31), `animal/animal` (46,9%),
  `chao/chao` (55,2%), `stage/stage` (28), затем `enemy/{leon, saru, zero}` и
  `object/{balloon, line_ring_v, spring, switch, ring, knuckles_trigger}`.
  Правятся только `src/<файл>.c` среди тестов.
- **Б. Логика `stg09`** (Казинополис). Готовые примеры: `modules/stg09/`.
- **В. `shooting`:** пункт 2 выше, три файла.
- **Г. Черновик отчёта** по `FINDINGS.md`: ничего не запускает.

## Команды (Git Bash)

В начале каждой команды:

    cd /c/Projects/OpenSA/reshaped
    export MSYSTEM=CLANG64 PATH=/c/msys64/clang64/bin:/c/msys64/usr/bin:$PATH
    H=engine/tests/game/handoff

Запуск:

    bash $H/t.sh object/ring              # тест src/, перед ним clang-format
    bash $H/tm.sh --asan shooting/tornado # тест модуля под ASan
    bash $H/tv.sh shooting/tornado        # с выводом упавших проверок
    python3 tools/game_tests.py [--asan|--m32] [ЧАСТЬ_ПУТИ ...]   # без имён: всё

Мутации, только по одному запуску за раз, в фоне:

    bash $H/snap.sh player/fishing   # лог: build/handoff/m2_player_fishing.txt
    python3 $H/surv.py src/player/fishing.c $H/mutants/player_fishing.txt

`t.sh` и `tm.sh` форматируют файл на месте. На `collision/world.c` и
`event/event.c` это даёт лишние правки одних комментариев: их откатывать.

## Состояние git и платформы (22 декабря, 12:45)

- Репозиторий `Geckostya/sonic-adventure` (**публичный**), remote `origin`.
  Ветка отходит от `us-match` (a3a5fca): 148 коммитов и этот. Файлы игры не
  изменены. Вне `engine/tests/game/` добавлены `engine/mk/game_tests.mk`,
  `tools/game_tests.py`, `tools/game_mutate.py`, `tools/gen_smoke_tests.py`,
  и в `engine/engine.mk` изменена одна строка.
- Не закоммичен только `US_COORDINATION.md`: он чужой.
- Осталось: разделы «Сначала» и «Осталось».
- Полный обычный прогон (пункт 1) запущен на ПК 22 декабря в 12:35 на cf6400a,
  вывод в `build/handoff/full.txt` (не в git). Когда писался этот раздел, он ещё
  не закончился; если файл пуст, прогон прервали, запустить заново.

Каркасу не нужны ни диск, ни окно. Перед первым запуском в свежем клоне
нужны нулевые тела данных, их пишет make:

    make stub-includes
    python3 tools/game_tests.py                          # всё
    python3 tools/game_tests.py --asan shooting/tornado
    python3 tools/game_tests.py --coverage --all-sources # build/game-tests/coverage.txt
    python3 tools/game_mutate.py -j 12 src/save/card.c

Цели `make game-test`, `game-coverage` и `game-mutate` сейчас не работают («No
rule to make target»): корневой `Makefile` читает `engine/engine.mk` только для
целей из `ENGINE_GOALS`, а этих там нет. Осталось добавить их туда.

| шаг | где |
|---|---|
| обычный прогон, `--asan`, `--coverage`, мутации | ПК (MSYS2 CLANG64); в `game_tests.py` есть ветка для Linux (нужны clang, lld, llvm), но **на Linux ни разу не запускали** |
| `--m32` | **только Windows**: цель i686-w64-windows-gnu и `C:/msys64/mingw32` |
| `handoff/*.sh`, `cls.py`, `faults.py`, `triage.py` | пути ПК прописаны внутри; на Linux звать `tools/*.py` напрямую или поправить пути |
| новые тесты, черновик отчёта (задача Г) | где угодно |
| запуск в окне | не нужен ни одному шагу |

На Linux сначала прогнать весь набор без изменений: ожидания снимались на
Windows, где `long` 32-битный, поэтому часть падений там может быть от платформы.

## Linux, облако (22 декабря, вечер)

Работа шла в облачной сессии на Ubuntu 24.04 (clang 18, x86-64), ветка та же,
`claude/functional-tests`. Всё запушено.

### Что сделано

- **Обычный прогон на Linux зелёный:** 20 066 проверок, 0 падений, 1586 файлов.
  Причины падений были в каркасе, не в игре:
  - `fakes/fault.h` и `fakes/dreamcast_memory.h` были только под Windows. На
    Linux память даёт `mmap`, а падение ловит обработчик SIGSEGV в `check.c`,
    который спрашивает `fault.h` через `game_fault_hook`. `fault.h` теперь
    разбирает и EVEX (memcpy glibc на AVX-512).
  - `RAND_MAX` glibc 2^31-1, поэтому `RAND_SCALE` выходил отрицательным и
    выбор наугад «до попадания» не кончался. Вне Windows тесты получают
    `RAND_MAX` 0x7fff и `rand` как в Windows (`fakes/rand.h`, `rand.c`,
    `srand.c`), так что ожидания, снятые на Windows, совпадают.
  - `same_place.h` и случаи «только 32 бита» смотрят и на `__LP64__`
    (Linux не определяет `_WIN64`): `#if !defined(_WIN64) && !defined(__LP64__)`.
  - `hud_counters` читал спрайт со стека уже вернувшейся функции;
    `player_accel` берёт `atan2f` через double, как Windows: glibc в одном
    курсе отличается последним битом; `sound.c` не знал `intptr_t`.
  - 17 дымовых тестов модулей падали и на Windows бы падали (идут по нулям до
    метки конца, ждут сервер карты памяти, делят на ноль, берут motion/extra
    размещённой задачи за свою большую запись). Они в `src/smoke/left_out.txt`
    с причинами, файлы перегенерированы `tools/gen_smoke_tests.py`.
  - Два бага игры добавлены в `FINDINGS.md` (раздел «Found on Linux»):
    двойное освобождение в `advertise/bitmap_test` и обрезание указателя до
    32 бит в `al_race/scoreboard.c:standings_index_of` (касается порта).
  - `make game-test`, `game-coverage`, `game-mutate` снова работают:
    `game-%` добавлено в `ENGINE_GOALS` корневого `Makefile`.
- **ASan на Linux:** 12 236 прошли. Нужен пакет `libclang-rt-18-dev`.
  Проверка утечек выключена (`__asan_default_options` в `check.c`): на
  Windows её нет, а игра и тесты оставляют блоки до выхода. ASan на Linux
  держит адреса от 0x7fff8000 под свою тень, а там железо консоли
  (0xa05f0000, 0xff000000, 0xffd80000, 0xe1000000, 0x8cca0000). Случай,
  которому они нужны, выходит с кодом 77, и `game_tests.py` считает его
  отдельно («can't run under AddressSanitizer here»), а `game_mutate.py` не
  считает убийством. Так выпало 7 831 случай: все дымовые (`smoke.h`
  отображает железо) и случаи `src/draw/text`, `src/object/download`.
  ASan нашёл 5 переполнений в самих тестах (iron_ball, playable, movie,
  select, hud_fakes), исправлены. Тесты `shooting/{carrier, carrier_hodai,
  kirai, scenery, camera, tornado}` под ASan проходят (пункт 3 «Осталось»).
- **Рыбалка (`player/fishing.c`):** 80,7 % (было 64,1 %): 1122 убито,
  269 выжили, 61 эквивалентный. Лог: `handoff/mutants/player_fishing.txt`.
  Новые случаи: цель, катушки, повороты удочки, натяжение, качание наживки,
  заброс, HUD. Фейки `sound_play` и `camera_override` теперь проверяют нули в
  аргументах. `lure()` сбрасывает `pad_sticks`, иначе случаи не проходили
  в одном процессе (так их сначала гоняет `game_mutate.py`).

### Что осталось

1. Рыбалка: 269 выживших. До строки 1830 их 6, это границы чисел с плавающей
   точкой, которых поворот не даёт ровно. 1830–2700: 83 (вода, дно, стены
   `fishing_lure_swim`/`drift`, `fishing_find_surfaces`, приз). После 2700:
   179, их ещё не разбирали.
2. Остальная очередь задачи А (`save/mail`, `debug/fog_editor`, ...) и пункты
   2, 4–7 раздела «Осталось» выше не тронуты.
3. В `equivalent.txt` для рыбалки записаны только мутанты, которые
   доказуемо ничего не меняют. Причина у каждого в строке.

### Команды на Linux

    make stub-includes                       # один раз в свежем клоне
    python3 tools/game_tests.py              # всё, около 20 минут на 4 ядрах
    python3 tools/game_tests.py --asan       # нужен libclang-rt-18-dev
    python3 tools/game_mutate.py -j 4 --lines 1830-2700 engine/tests/game/src/player/fishing.c
    GAME_TESTS=player/fishing make game-test

`clang-format` из Ubuntu 24.04 (18) не читает `.clang-format` репозитория
(ключ `NumericLiteralCase`), поэтому новые тесты отформатированы вручную.
Перед коммитом на ПК стоит прогнать `t.sh` или `clang-format -i` на
изменённых файлах тестов.

### Только на Windows

- `--m32` (цель i686-w64-windows-gnu и `C:/msys64/mingw32`).
- ASan для дымовых тестов и для `src/draw/text`, `src/object/download`:
  на Linux их адреса заняты тенью ASan.
- Полный прогон на Windows после этих правок не делался. Правки каркаса
  закрыты `#ifdef _WIN32` или не меняют поведение на Windows, но
  `player_accel.c` теперь задаёт свой `atan2f` и на Windows (через double,
  ожидания с ним совпадают), а `select.c` при пустом сценарии затемнения
  возвращает 0 вместо чтения перед массивом. Стоит прогнать всё на ПК.
