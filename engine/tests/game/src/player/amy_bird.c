/* src/player/amy_bird.c: the bird that circles over Amy */
#include "check.h"
#include "fakes/xmtrx.h"

#include "player/amy_bird.c"

static NJS_MATRIX stack[4];
static struct task bird, player_task;
static struct task_work work, player;
static NJS_MOTION motion;
static NJS_OBJECT object;
static int kills, draws, shadows, reflected, action, character, stage_act;
static Bool in_event, carries, no_task;
static Float drawn_frame;
static NJS_POINT3 drawn_at, drawn_x;
static struct task_work shadow_work;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 3);
    bird.work = &work;
    bird.step = step;
    return no_task ? NULL : &bird;
}

void task_kill(struct task *of)
{
    CHECK_PTR(of, &bird);
    kills++;
}

void draw_action(NJS_ACTION *of, Float frame)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F}, ex = {1.0F, 0.0F, 0.0F};

    CHECK_PTR(of, bird_flap_action);
    drawn_frame = frame;
    njCalcPoint(NULL, &zero, &drawn_at);
    njCalcVector(NULL, &ex, &drawn_x);
    draws++;
}

Float shadow_draw(struct task_work *of, Float scale)
{
    CHECK_FLOAT(scale, 0.4F);
    shadow_work = *of;
    shadows++;
    return 0.0F;
}

#ifdef SA_US
struct task *us_player_task_8c07cfa0(Uint8 which)
{
    CHECK_INT(which, 0);
    return &player_task;
}
#endif

struct task *twinkle_reflect(struct task *of)
{
    CHECK_PTR(of, &bird);
    reflected++;
    return NULL;
}

int amy_get_action(int which)
{
    return action;
}

Bool amy_carries_drum(int which)
{
    return carries;
}

Bool event_in_control(void)
{
    return in_event;
}

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 turn = (Sint16)(to - from);

    if (turn > step) {
        return (Uint16)(from + step);
    }
    return (Uint16)(turn < -step ? from - step : to);
}

static void setup(void)
{
    njInitMatrix(stack, 4, 0);
    player_work[0] = &player;
    player_task.step = bird_draw;
    motion.nbFrame = 20;
    bird_flap_action[0].motion = &motion;
    bird_flap_action[0].object = &object;
    bird.work = &work;
}

TEST(the_bird_starts_over_her_facing_her_way)
{
    setup();
    player.pos.x = 5.0F;
    player.pos.y = 6.0F;
    player.ang.y = 0x1000;
    bird_init(&bird);
    CHECK_FLOAT(work.pos.x, 5.0F);
    CHECK_FLOAT(work.pos.y, 18.0F);
    CHECK_INT(work.ang.y, 0x7000);
    CHECK(bird.draw == bird_draw);
    CHECK(bird.step == bird_step);
    CHECK_INT(reflected, 0);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 1);
    bird_init(&bird);
    CHECK_INT(reflected, 1);
}

TEST(the_bird_eases_round_its_circle)
{
    setup();
    player.pos.x = 5.0F;
    player.pos.y = 6.0F;
    work.pos.x = 5.0F;
    work.pos.y = 18.0F;
    work.ang.y = 0x7000;
    work.ang.x = 0x4000 - 16;
    work.ang.z = 0x3c00;
    bird_step(&bird);
    CHECK_INT(work.ang.x, 0x4000);
    CHECK_INT(work.ang.z, 0x4000);
    CHECK_INT(work.ang.y, 0x7400);
    CHECK_NEAR(work.pos.x, 5.0F, 0.001F);
    CHECK_NEAR(work.pos.y, 18.25F, 0.001F);
    CHECK_NEAR(work.pos.z, 0.75F, 0.001F);
    /* half a frame, and half of the 0.7906 it moved */
    CHECK_NEAR(VARS(&work)->frame, 0.8953F, 0.001F);
    CHECK_INT(draws, 1);
    CHECK_NEAR(drawn_frame, 0.8953F, 0.001F);
    CHECK_NEAR(drawn_at.z, 0.75F, 0.001F);
    CHECK_INT(stub_calls("task_step_children"), 1);
    CHECK_INT(kills, 0);
#ifdef SA_US
    CHECK_INT(shadows, 1);
    CHECK_INT(shadow_work.ang.y, -0x7400);
    CHECK_FLOAT(shadow_work.pos.y, work.pos.y);
    CHECK_INT(stub_calls("model_weld"), 1);
#else
    CHECK_INT(shadows, 0);
#endif
    CHECK_INT(_stack_size_, 1);
}

TEST(from_200_away_it_jumps_to_its_place)
{
    setup();
    player.pos.x = 197.1F;
    player.pos.y = -12.0F;
    work.ang.z = -0x400;
    bird_step(&bird);
    CHECK_NEAR(work.pos.x, 200.1F, 0.001F);
    CHECK_FLOAT(VARS(&work)->frame, 0.0F);
    work.pos.x = 0.0F;
    player.pos.x = 196.0F;
    work.ang.z = -0x400;
    bird_step(&bird);
    CHECK_NEAR(work.pos.x, 199.0F * 0.25F, 0.01F);
}

TEST(the_flap_starts_over_at_its_last_frame)
{
    setup();
    work.pos.x = 3.0F;
    work.pos.y = 12.0F;
    work.ang.x = -16;
    work.ang.z = -0x400;
    VARS(&work)->frame = 19.25F;
    bird_step(&bird);
    CHECK_NEAR(VARS(&work)->frame, 19.75F, 0.001F);
    work.ang.x = -16;
    work.ang.z = -0x400;
    bird_step(&bird);
    CHECK_FLOAT(VARS(&work)->frame, 0.0F);
}

TEST(as_she_takes_a_drum_it_goes_to_its_perch)
{
    setup();
    action = AMY_TAKING_DRUM;
    player.pos.x = 10.0F;
    player.ang.z = 0x4000;
    work.ang.y = 0x4000;
    bird_step(&bird);
    /* her y is turned to -x: 3, 0, 0 */
    CHECK_NEAR(work.pos.x, 0.3F, 0.001F);
    CHECK_NEAR(work.pos.y, 0.0F, 0.001F);
    CHECK_NEAR(work.pos.z, 0.0F, 0.001F);
    /* it turns to face the way it goes, at half a turn */
    CHECK_INT(work.ang.y, 0x4400);
    CHECK_NEAR(VARS(&work)->frame, 0.65F, 0.001F);
    CHECK_INT(draws, 1);
    CHECK_INT(work.ang.x, 0);
}

TEST(while_she_carries_a_drum_it_stays_with_her)
{
    setup();
    carries = TRUE;
    player.pos.z = 9.0F;
    bird_step(&bird);
    CHECK_FLOAT(work.pos.z, 9.0F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK_INT(draws, 0);
}

TEST(an_event_stops_it_and_no_player_ends_it)
{
    setup();
    in_event = TRUE;
    bird_step(&bird);
    CHECK_INT(draws, 0);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(kills, 0);
    player_task.step = NULL;
    bird_step(&bird);
#ifdef SA_US
    CHECK_INT(kills, 1);
#else
    CHECK_INT(kills, 0);
#endif
    kills = 0;
    player_work[0] = NULL;
    bird_step(&bird);
    CHECK_INT(kills, 1);
}

static Bool paused;

Bool stage_paused(void)
{
    return paused;
}

TEST(it_is_drawn_on_the_first_step_and_paused_with_its_shadow)
{
    setup();
    work.pos.y = 3.0F;
    work.ang.y = 0x4000;
    frame_step = 1;
    bird_draw(&bird);
    CHECK_INT(draws, 0);
    frame_step = 0;
    bird_draw(&bird);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(drawn_at.y, 3.0F);
    CHECK_NEAR(drawn_x.z, -1.0F, 0.001F);
    CHECK_INT(shadows, 0);
    paused = TRUE;
    bird_draw(&bird);
#ifdef SA_US
    CHECK_INT(shadows, 1);
#else
    CHECK_INT(shadows, 0);
#endif
}

static Bool flies(int stage, int act)
{
    struct task *made;

    stage_act = STAGE_ACT(stage, act);
    made = amy_bird_create();
    CHECK(made == NULL || (made == &bird && bird.step == bird_init));
    return made != NULL;
}

TEST(it_flies_only_in_her_later_acts_and_the_fields)
{
    character = CHARACTER_AMY;
    game_mode = GAME_MODE_ACTION;
    CHECK_INT(flies(STAGE_TWINKLE, 0), FALSE);
    CHECK_INT(flies(STAGE_TWINKLE, 1), TRUE);
    CHECK_INT(flies(STAGE_TWINKLE, 2), TRUE);
    CHECK_INT(flies(STAGE_TWINKLE, 3), FALSE);
    CHECK_INT(flies(STAGE_FINAL, 0), TRUE);
    CHECK_INT(flies(STAGE_FINAL, 1), FALSE);
    CHECK_INT(flies(STAGE_SHELTER, 0), TRUE);
    CHECK_INT(flies(STAGE_SHELTER, 1), TRUE);
    CHECK_INT(flies(STAGE_SHELTER, 2), FALSE);
    CHECK_INT(flies(STAGE_CHAOS0, 0), FALSE);
    CHECK_INT(flies(STAGE_STATION_SQUARE - 1, 5), FALSE);
    CHECK_INT(flies(STAGE_STATION_SQUARE, 0), TRUE);
    CHECK_INT(flies(STAGE_CART - 1, 9), TRUE);
    CHECK_INT(flies(STAGE_CART, 0), FALSE);
}

TEST(it_flies_only_for_amy_in_play)
{
    character = CHARACTER_AMY;
    game_mode = GAME_MODE_FIELD;
    CHECK_INT(flies(STAGE_STATION_SQUARE, 0), TRUE);
    game_mode = GAME_MODE_TRIAL;
    CHECK_INT(flies(STAGE_STATION_SQUARE, 0), TRUE);
    game_mode = 0;
    CHECK_INT(flies(STAGE_STATION_SQUARE, 0), FALSE);
    game_mode = GAME_MODE_ACTION;
    character = CHARACTER_BIG;
    CHECK_INT(flies(STAGE_STATION_SQUARE, 0), FALSE);
    character = CHARACTER_AMY;
    in_event = TRUE;
    CHECK_INT(flies(STAGE_STATION_SQUARE, 0), FALSE);
    /* an event stops it in a field only */
    CHECK_INT(flies(STAGE_FINAL, 0), TRUE);
    no_task = TRUE;
    CHECK_INT(flies(STAGE_FINAL, 0), FALSE);
}
