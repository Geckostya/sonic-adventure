/* making characters playable, src/progress/playable.c: which characters
 * can be, a character made playable once, the notice's task, its delay of
 * 20 quiet steps that a busy message or an event starts again, the line it
 * shows in each release and language, its sound, its memory, and the save
 * as it ends.
 *
 * the texts are the build's stand-ins: TEXT_n is the byte n */
#include "check.h"

#include <stdlib.h>
#include <string.h>

#include "progress/playable.c"

/* ---- the tasks ------------------------------------------------------------ */

#define TASKS 16
static struct task tasks[TASKS];
static struct task_work works[TASKS];
static int task_count;
static Uint16 created_flags;
static int created_level;
static void (*created_step)(struct task *task);
static Bool pool_empty;
static struct task *killed;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    created_flags = flags;
    created_level = level;
    created_step = step;
    if (pool_empty) {
        return NULL;
    }
    CHECK(task_count < TASKS);
    task = &tasks[task_count];
    memset(task, 0, sizeof *task);
    memset(&works[task_count], 0x5a, sizeof works[0]);
    task->work = &works[task_count++];
    return task;
}

void task_kill(struct task *task)
{
    killed = task;
}

/* ---- the game ------------------------------------------------------------- */

static Bool busy;
static Bool in_control;
static char **shown;
static char shown_line[64];
static int shows;
static int sounds;
static int sound_se = -1;
static int saves;
static Uint32 playable;
static int sets;

Bool message_busy(void)
{
    return busy;
}

Bool event_in_control(void)
{
    return in_control;
}

void message_show_timed(char **lines)
{
    shown = lines;
    strcpy(shown_line, lines[0]);
    shows++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    sound_se = se;
    sounds++;
    return 0;
}

void story_save(void)
{
    saves++;
}

Bool playable_check(int character)
{
    return (playable >> character) & 1;
}

void playable_set(int character)
{
    playable |= 1U << character;
    sets++;
}

static void *allocated[4];
static int alloc_sizes[4];
static int allocs;
static void *freed[4];
static int frees;

void *heap_alloc(int size)
{
    void *block = calloc(1, (size_t)size);

    alloc_sizes[allocs & 3] = size;
    allocated[allocs++ & 3] = block;
    return block;
}

void heap_free(void *block)
{
    freed[frees++ & 3] = block;
    free(block);
}

#ifdef SA_US
int us_language_8c754bfc;
#endif

/* step the notice n times */
static void step(struct task *task, int n)
{
    while (n-- > 0) {
        task->step(task);
    }
}

/* ---- which characters ------------------------------------------------------- */

TEST(each_character_with_a_story_can_be_made_playable)
{
    static const int characters[] = {CHARACTER_SONIC,    CHARACTER_TAILS,
                                     CHARACTER_KNUCKLES, CHARACTER_AMY,
                                     CHARACTER_E102,     CHARACTER_BIG};
    int i;

    for (i = 0; i < 6; i++) {
        struct task *task = playable_unlock(characters[i]);

        CHECK(task != NULL);
        CHECK_INT(playable, (1U << characters[i]) | ((1U << characters[i]) - 1) &
                                                        playable);
        CHECK_PTR(VARS(task->work)->name, &playable_names[i]);
        CHECK_INT(VARS(task->work)->name->character, characters[i]);
    }
    CHECK_INT(sets, 6);
}

TEST(other_characters_cannot)
{
    static const int others[] = {CHARACTER_EGGMAN, CHARACTER_TIKAL,
                                 CHARACTER_COUNT, -1, 100};
    int i;

    for (i = 0; i < 5; i++) {
        CHECK_PTR(playable_unlock(others[i]), NULL);
    }
    CHECK_INT(sets, 0);
    CHECK_INT(task_count, 0);
    CHECK_INT(playable_notice_active(), FALSE);
}

TEST(a_character_already_playable_is_not_again)
{
    playable = 1U << CHARACTER_AMY;
    CHECK_PTR(playable_unlock(CHARACTER_AMY), NULL);
    CHECK_INT(sets, 0);
    CHECK_INT(task_count, 0);
    CHECK(playable_unlock(CHARACTER_BIG) != NULL);
    CHECK_PTR(playable_unlock(CHARACTER_BIG), NULL);
    CHECK_INT(task_count, 1);
}

TEST(the_names_table_ends_at_minus_1)
{
    CHECK_INT(playable_names[6].character, -1);
    CHECK_PTR(playable_names[6].english, NULL);
    CHECK_PTR(playable_names[6].japanese, NULL);
    CHECK_STR(playable_names[0].japanese, TEXT_1);
    CHECK_STR(playable_names[0].english, TEXT_8);
    CHECK_STR(playable_names[5].japanese, TEXT_6);
    CHECK_STR(playable_names[5].english, TEXT_13);
}

/* ---- the notice's task ---------------------------------------------------- */

TEST(the_notice_task_waits_20_steps)
{
    struct task *task = playable_unlock(CHARACTER_TAILS);

    CHECK_INT(created_flags, TASK_WORK);
    CHECK_INT(created_level, 5);
    CHECK(created_step == notice_step);
    CHECK(task->step == notice_step);
    CHECK(task->draw == notice_draw);
    CHECK(task->destructor == notice_destroy);
    CHECK_INT(task->work->mode, NOTICE_WAIT);
    CHECK_INT(VARS(task->work)->timer, 20);
    CHECK_INT(playable_notice_active(), TRUE);
    /* nothing on its own draw */
    task->draw(task);
    step(task, 19);
    CHECK_INT(shows, 0);
    CHECK_INT(task->work->mode, NOTICE_WAIT);
    CHECK_INT(VARS(task->work)->timer, 1);
    step(task, 1);
    CHECK_INT(shows, 1);
    CHECK_INT(task->work->mode, NOTICE_SHOW);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_se, SE_NOTICE);
}

TEST(a_busy_message_or_an_event_starts_the_delay_again)
{
    static const struct {
        Bool busy;
        Bool control;
    } blocks[] = {{TRUE, FALSE}, {FALSE, TRUE}, {TRUE, TRUE}};
    int i;

    for (i = 0; i < 3; i++) {
        struct task *task;

        playable = 0;
        task = playable_unlock(CHARACTER_SONIC);
        step(task, 19);
        busy = blocks[i].busy;
        in_control = blocks[i].control;
        step(task, 5);
        CHECK_INT(VARS(task->work)->timer, 20);
        busy = in_control = FALSE;
        step(task, 19);
        CHECK_INT(task->work->mode, NOTICE_WAIT);
        step(task, 1);
        CHECK_INT(task->work->mode, NOTICE_SHOW);
    }
    CHECK_INT(shows, 3);
}

TEST(the_notice_shows_its_line_from_the_heap)
{
    struct task *task = playable_unlock(CHARACTER_KNUCKLES);
    char **lines;

    step(task, 20);
    lines = VARS(task->work)->lines;
    CHECK_PTR(shown, lines);
    CHECK_INT(allocs, 2);
    CHECK_INT(alloc_sizes[0], 64);
    CHECK_INT(alloc_sizes[1], (int)(2 * sizeof(char *)));
    CHECK_PTR(lines, allocated[1]);
    CHECK_PTR(lines[0], allocated[0]);
    CHECK_PTR(lines[1], NULL);
#ifdef SA_US
    CHECK_STR(shown_line, "\t" TEXT_3 " " TEXT_7);
#else
    CHECK_STR(shown_line, "\t\x03 \x07");
#endif
}

TEST(the_line_of_each_character)
{
    /* the US lines are whole literals, which end where the stand-in names
     * do; the JP side prints the name into its own line */
    static const struct {
        int character;
        const char *line;
    } lines[] = {
#ifdef SA_US
        {CHARACTER_SONIC, "\t" TEXT_1 " " TEXT_7},
        {CHARACTER_TAILS, "\t" TEXT_2 " " TEXT_7},
        {CHARACTER_KNUCKLES, "\t" TEXT_3 " " TEXT_7},
        {CHARACTER_AMY, "\t" TEXT_4 " " TEXT_7},
        /* the US line names E102 in letters */
        {CHARACTER_E102, "\tE102 \x07"},
        {CHARACTER_BIG, "\t" TEXT_6 " " TEXT_7},
#else
        {CHARACTER_SONIC, "\t\x01 \x07"},    {CHARACTER_TAILS, "\t\x02 \x07"},
        {CHARACTER_KNUCKLES, "\t\x03 \x07"}, {CHARACTER_AMY, "\t\x04 \x07"},
        {CHARACTER_E102, "\t\x05 \x07"},     {CHARACTER_BIG, "\t\x06 \x07"},
#endif
    };
    int i;

    for (i = 0; i < 6; i++) {
        struct task *task = playable_unlock(lines[i].character);

        step(task, 20);
        CHECK_STR(shown_line, lines[i].line);
    }
}

#ifdef SA_US
TEST(us_lines_by_language)
{
    static const char *sonic[] = {
        "\t" TEXT_1 " " TEXT_7, "\tNow, you can play with SONIC!",
        "\tOn peut jouer avec SONIC d'ici", "\tAhora puedes jugar con SONIC",
        "\tJetzt ist SONIC spielbereit"};
    static const char *e102[] = {
        "\tE102 \x07", "\tNow, you can play with E102!",
        "\tOn peut jouer avec E-102 d'ici", "\tAhora puedes jugar con E-102",
        "\tJetzt ist E-102 spielbereit"};
    int language;

    for (language = 0; language < 5; language++) {
        struct task *task;

        us_language_8c754bfc = language;
        playable = 0;
        task = playable_unlock(CHARACTER_SONIC);
        step(task, 20);
        CHECK_STR(shown_line, sonic[language]);
        task = playable_unlock(CHARACTER_E102);
        step(task, 20);
        CHECK_STR(shown_line, e102[language]);
        task_count = 0;
    }
}

TEST(us_lines_of_characters_never_made_playable_are_empty)
{
    int language;

    for (language = 0; language < 5; language++) {
        CHECK_STR(playable_lines[CHARACTER_EGGMAN][language], "");
        CHECK_STR(playable_lines[CHARACTER_TIKAL][language], "");
        CHECK(playable_lines[CHARACTER_BIG][language][0] == '\t');
    }
    CHECK_STR(playable_lines[CHARACTER_KNUCKLES][1],
              "\tNow, you can play with KNUCKLES!");
    CHECK_STR(playable_lines[CHARACTER_AMY][4], "\tJetzt ist AMY spielbereit");
    CHECK_STR(playable_lines[CHARACTER_TAILS][2],
              "\tOn peut jouer avec TAILS d'ici");
    CHECK_STR(playable_lines[CHARACTER_BIG][3], "\tAhora puedes jugar con BIG");
}
#endif

TEST(the_notice_frees_its_line_and_ends_when_the_message_goes)
{
    struct task *task = playable_unlock(CHARACTER_BIG);
    char **lines;
    char *line;

    step(task, 20);
    lines = VARS(task->work)->lines;
    line = lines[0];
    busy = TRUE;
    step(task, 50);
    CHECK_INT(frees, 0);
    CHECK_PTR(killed, NULL);
    CHECK_INT(shows, 1);
    busy = FALSE;
    step(task, 1);
    CHECK_INT(frees, 2);
    CHECK_PTR(freed[0], line);
    CHECK_PTR(freed[1], lines);
    CHECK_PTR(killed, task);
}

TEST(an_event_does_not_hold_the_shown_notice)
{
    struct task *task = playable_unlock(CHARACTER_BIG);

    step(task, 20);
    in_control = TRUE;
    step(task, 1);
    CHECK_PTR(killed, task);
}

TEST(destroying_the_notice_saves_the_story)
{
    struct task *task = playable_unlock(CHARACTER_SONIC);

    CHECK_INT(saves, 0);
    task->destructor(task);
    CHECK_INT(saves, 1);
    CHECK_INT(playable_notice_active(), FALSE);
}

TEST(destroying_it_before_the_notice_shows_saves_too)
{
    struct task *task = playable_unlock(CHARACTER_SONIC);

    step(task, 5);
    task->destructor(task);
    CHECK_INT(saves, 1);
    CHECK_INT(shows, 0);
}

TEST(without_a_task_the_character_is_still_made_playable)
{
    pool_empty = TRUE;
    CHECK_PTR(playable_unlock(CHARACTER_TAILS), NULL);
    CHECK_INT(playable, 1U << CHARACTER_TAILS);
    CHECK_INT(playable_notice_active(), FALSE);
}
