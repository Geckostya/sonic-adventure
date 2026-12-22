/* src/player/amy_drum.c: the drums Amy takes up and sets down */
#include "check.h"
#include "fakes/xmtrx.h"

#include "player/amy_drum.c"

static NJS_MATRIX stack[4];
static struct task tasks[4], toucher_task;
static struct task_work works[4], player;
static struct collision_work collisions[4], toucher;
static int made, room, kills, registers, inits, draws;
static NJS_POINT3 drawn_at;
static NJS_TEXLIST *texture;
static int character;
static Uint16 act;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    if (made >= room) {
        return NULL;
    }
    tasks[made].work = &works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    kills++;
}

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_INT(unused, 1);
    CHECK_PTR(shapes, drum_shapes);
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(count, 2);
    of->work->collision = &collisions[of - tasks];
    inits++;
}

void collision_register(struct task_work *of)
{
    registers++;
}

Angle angle_distance(Angle from, Angle to)
{
    int turn = (Sint16)(to - from);

    return turn < 0 ? -turn : turn;
}

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return act;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture = list;
    return 1;
}

void draw_model(NJS_MODEL *model)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(model, &amy_drum_model);
    njCalcPoint(NULL, &zero, &drawn_at);
    draws++;
}

static void setup(void)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};

    njInitMatrix(stack, 4, 0);
    frame_step = 0;
    room = 4;
    character = CHARACTER_AMY;
    player_work[0] = &player;
    player.pos = pos;
    CHECK_INT(amy_drum_create(&pos), TRUE);
    tasks[0].step(&tasks[0]);
}

/* a player beside the drum, at dx, dy and dz from it, facing ang */
static void touch(Float dx, Float dy, Float dz, Angle ang)
{
    toucher.kind = COLLISION_PLAYER;
    toucher.owner = &toucher_task;
    toucher_task.work = &player;
    player.pos.x = 10.0F + dx;
    player.pos.y = 20.0F + dy;
    player.pos.z = 30.0F + dz;
    player.ang.y = ang;
    works[0].flags |= COLLISION_TOUCHING;
    collisions[0].hit = &toucher;
    amy_drum_clear_touched();
    tasks[0].step(&tasks[0]);
}

TEST(a_drum_takes_its_shapes_first_then_draws)
{
    setup();
    CHECK_INT(inits, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
    tasks[0].step(&tasks[0]);
    CHECK_INT(inits, 1);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
    CHECK_PTR(texture, &amy_texlist);
    CHECK_FLOAT(drawn_at.x, 10.0F);
    CHECK_FLOAT(drawn_at.y, 20.0F);
    CHECK_FLOAT(drawn_at.z, 30.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_drum_draws_on_a_frames_first_step_only)
{
    setup();
    frame_step = 1;
    tasks[0].step(&tasks[0]);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 1);
}

#ifdef SA_US
TEST(a_drum_draws_while_the_game_pauses)
{
    setup();
    CHECK(tasks[0].draw != NULL);
    tasks[0].draw(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 0);
}
#endif

TEST(a_drum_sleeps_past_400_of_the_player)
{
    setup();
    player.pos.x = 410.0F;
    tasks[0].step(&tasks[0]);
    CHECK_INT(draws, 1);
    player.pos.x = 411.0F;
    tasks[0].step(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(kills, 0);
}

TEST(a_drum_ends_with_the_player)
{
    setup();
    player_work[0] = NULL;
    tasks[0].step(&tasks[0]);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
}

TEST(a_player_facing_the_drum_marks_it)
{
    setup();
    /* the drum lies along +x, +z and -x of the player */
    touch(-10.0F, 0.0F, 0.0F, 0);
    CHECK_PTR(amy_drum_get_touched(), &tasks[0]);
    touch(0.0F, 0.0F, -10.0F, 0x4000);
    CHECK_PTR(amy_drum_get_touched(), &tasks[0]);
    touch(10.0F, 0.0F, 0.0F, 0x8000);
    CHECK_PTR(amy_drum_get_touched(), &tasks[0]);
    touch(10.0F, 0.0F, 0.0F, 0);
    CHECK_PTR(amy_drum_get_touched(), NULL);
    amy_drum_clear_touched();
}

TEST(a_mark_needs_less_than_45_degrees_and_2_of_height)
{
    setup();
    touch(-10.0F, 0.0F, 0.0F, 0x1fff);
    CHECK_PTR(amy_drum_get_touched(), &tasks[0]);
    touch(-10.0F, 0.0F, 0.0F, 0x2000);
    CHECK_PTR(amy_drum_get_touched(), NULL);
    touch(-10.0F, 0.0F, 0.0F, -0x2000);
    CHECK_PTR(amy_drum_get_touched(), NULL);
    touch(-10.0F, 1.9F, 0.0F, 0);
    CHECK_PTR(amy_drum_get_touched(), &tasks[0]);
    touch(-10.0F, 2.0F, 0.0F, 0);
    CHECK_PTR(amy_drum_get_touched(), NULL);
    touch(-10.0F, -2.0F, 0.0F, 0);
    CHECK_PTR(amy_drum_get_touched(), NULL);
}

TEST(only_a_players_touch_marks)
{
    setup();
    touch(-10.0F, 0.0F, 0.0F, 0);
    toucher.kind = COLLISION_PLAYER + 1;
    amy_drum_clear_touched();
    tasks[0].step(&tasks[0]);
    CHECK_PTR(amy_drum_get_touched(), NULL);
    toucher.kind = COLLISION_PLAYER;
    works[0].flags = 0;
    tasks[0].step(&tasks[0]);
    CHECK_PTR(amy_drum_get_touched(), NULL);
    works[0].flags = COLLISION_TOUCHING;
    collisions[0].hit = NULL;
    tasks[0].step(&tasks[0]);
    CHECK_PTR(amy_drum_get_touched(), NULL);
}

static void check_set(Uint16 stage_act, int count)
{
    character = CHARACTER_AMY;
    act = stage_act;
    made = 0;
    room = 4;
    drum_touched = &tasks[3];
    CHECK_INT(amy_drum_create_all(), TRUE);
    CHECK_INT(made, count);
    CHECK_PTR(amy_drum_get_touched(), NULL);
}

TEST(an_act_sets_out_its_own_drums)
{
    check_set(STAGE_ACT(STAGE_TWINKLE, 1), 1);
    CHECK_FLOAT(works[0].pos.x, 510.0F);
    check_set(STAGE_ACT(STAGE_TWINKLE, 2), 1);
    CHECK_FLOAT(works[0].pos.z, 480.0F);
    check_set(STAGE_ACT(STAGE_FINAL, 0), 2);
    CHECK_FLOAT(works[0].pos.x, 1485.0F);
    CHECK_FLOAT(works[1].pos.x, 2278.0F);
    CHECK_FLOAT(works[1].pos.y, 5238.0F);
}

TEST(no_drums_for_another_act_or_character)
{
    room = 4;
    character = CHARACTER_AMY;
    drum_touched = &tasks[3];
    act = STAGE_ACT(STAGE_TWINKLE, 0);
    CHECK_INT(amy_drum_create_all(), FALSE);
    act = DRUM_PLACES_END;
    CHECK_INT(amy_drum_create_all(), TRUE);
    CHECK_INT(made, 0);
    drum_touched = &tasks[3];
    act = STAGE_ACT(STAGE_FINAL, 0);
    character = CHARACTER_AMY + 1;
    CHECK_INT(amy_drum_create_all(), FALSE);
    CHECK_INT(made, 0);
    CHECK_PTR(amy_drum_get_touched(), &tasks[3]);
}

TEST(a_failed_drum_leaves_those_before_it)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    character = CHARACTER_AMY;
    act = STAGE_ACT(STAGE_FINAL, 0);
    room = 1;
    drum_touched = &tasks[3];
    CHECK_INT(amy_drum_create_all(), FALSE);
    CHECK_INT(made, 1);
    CHECK_PTR(amy_drum_get_touched(), &tasks[3]);
    CHECK_INT(amy_drum_create(&pos), FALSE);
}
