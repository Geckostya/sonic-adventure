/* modules/b_chaos4/util.c: Chaos 4's turn, his splashes and Tikal's hint */
#include "check.h"

#include "b_chaos4/util.c"

#define OWN_TASK_KILL
#define OWN_SET_SHAPES
#include "modules/b_chaos4/chaos4.h"

static struct task splash;
static struct task_work splash_body;
static int kills, retries, hints;
static Uint8 clock_minutes, clock_seconds, clock_frames;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 5);
    memset(&splash, 0, sizeof splash);
    memset(&splash_body, 0, sizeof splash_body);
    splash.work = &splash_body;
    splash.step = step;
    return &splash;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &splash);
    kills++;
}

int stage_get_retries(void)
{
    return retries;
}

void time_get(Uint8 *minutes, Uint8 *seconds, Uint8 *frames)
{
    *minutes = clock_minutes;
    *seconds = clock_seconds;
    *frames = clock_frames;
}

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    CHECK_PTR(pages, hint_pages);
    CHECK_INT(voice, 0xb9);
    hints++;
    return NULL;
}

TEST(he_turns_three_tenths_of_the_way)
{
    swamp_begin(BOSS_SWIM);
    own.heading = 1000;
    own.turn = TURN_NONE;
    chaos4_turn(&boss_body);
    CHECK_INT(boss_body.ang.y, 0);
    own.turn = TURN_HEADING;
    chaos4_turn(&boss_body);
    CHECK_NEAR(boss_body.ang.y, 300, 1);
    chaos4_turn(&boss_body);
    CHECK_NEAR(boss_body.ang.y, 510, 1);
    boss_body.ang.y = 0;
    own.turn = TURN_PLAYER;
    hero.pos.x = 0.0F;
    hero.pos.z = -10.0F; /* the short way round */
    chaos4_turn(&boss_body);
    CHECK_NEAR((Sint16)boss_body.ang.y, -4915, 1);
    boss_body.ang.y = 0;
    own.turn = 3;
    chaos4_turn(&boss_body);
    CHECK_INT(boss_body.ang.y, 0);
}

TEST(a_splash_plays_its_8_frames)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    static struct task_work eye;
    static NJS_MATRIX stack[8];
    struct effect_sprite_work *work;
    int i;

    swamp_begin(BOSS_SWIM);
    njInitMatrix(stack, 8, 0);
    camera_work = &eye;
    kills = 0;
    chaos4_splash_create(&pos);
    work = (struct effect_sprite_work *)splash.work;
    CHECK_INT(work->frames, 8);
    CHECK_FLOAT(work->pos.z, 3.0F);
    roll_all(0.0F); /* a whole frame a step */
    splash.step(&splash);
    CHECK_FLOAT(work->frame, 0.0F);
    for (i = 0; i < 6; i++) {
        splash.step(&splash);
    }
    CHECK_FLOAT(work->frame, 6.0F);
    CHECK_INT(kills, 0);
    splash.step(&splash);
    CHECK_FLOAT(work->frame, 7.0F);
    CHECK_INT(kills, 1);
    work->frame = 0.0F;
    roll_all(0.5F); /* or down to half of one */
    splash.step(&splash);
    CHECK_FLOAT(work->frame, 0.75F);
}

static Bool hinted(int tries, Float health, int minutes, int seconds,
                   int frames)
{
    hint_shown = FALSE;
    hints = 0;
    retries = tries;
    life_gauge_health = health;
    clock_minutes = minutes;
    clock_seconds = seconds;
    clock_frames = frames;
    chaos4_hint();
    chaos4_hint(); /* once a fight */
    return hints;
}

TEST(tikal_hints_after_a_minute_without_a_hit)
{
    CHECK_INT(hinted(0, 5.0F, 1, 0, 0), 0);
    CHECK_INT(hinted(0, 5.0F, 1, 0, 1), 1);
    CHECK_INT(hinted(0, 4.0F, 9, 0, 0), 0);
    CHECK_INT(hinted(1, 4.0F, 0, 0, 0), 1); /* or at once on a retry */
}
