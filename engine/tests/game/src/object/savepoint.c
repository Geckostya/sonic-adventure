/* src/object/savepoint.c: the savepoint and the restart point it saves */
#include "check.h"

#include "object/savepoint.c"

#include "src/object/objects.h"

static Uint16 stage_act = 0x0201;
static Uint8 clock_time[3] = {4, 5, 6};
static int rings_held = 33;
static int records;
static NJS_MODEL lamp_models[2];
static NJS_MATERIAL lamp_materials[2];
static NJS_POINT3 sparkle_at;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void time_get(Uint8 *minutes, Uint8 *seconds, Uint8 *frames)
{
    *minutes = clock_time[0];
    *seconds = clock_time[1];
    *frames = clock_time[2];
}

void time_set(Uint8 minutes, Uint8 seconds, Uint8 frames)
{
    say("time %d %d %d;", minutes, seconds, frames);
}

int ring_count(void)
{
    return rings_held;
}

void ring_add(int count)
{
    say("rings %d;", count);
}

void player_grant_invincibility(Uint8 player)
{
    say("invincible %d;", player);
}

void *heap_alloc(int size)
{
    void *block = malloc((size_t)size);

    memset(block, 0xff, (size_t)size);
    records++;
    return block;
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    records--;
    free(block);
}

static int time_draws;

void hud_draw_time(struct hud_layout *layout, int minutes, int seconds)
{
    CHECK_PTR(layout, &time_layout);
    CHECK_INT(minutes, 4);
    CHECK_INT(seconds, 5);
    CHECK_FLOAT(port_wide_anchor, WIDE_RIGHT);
    time_draws++;
}

void sparkle_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale, Angle spin)
{
    sparkle_at = *pos;
    CHECK_VEC(*speed, 0.0F, -0.3F, 0.0F, 0.0F);
    CHECK_FLOAT(scale, 0.1F);
    CHECK_INT(spin, NJM_DEG_ANG(5));
    say("sparkle;");
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

static Float material[4];
static Float lamp_color[3]; /* the last opaque one */

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    if (alpha == 1.0F) {
        lamp_color[0] = red;
        lamp_color[1] = green;
        lamp_color[2] = blue;
    }
    material[0] = alpha;
    material[1] = red;
    material[2] = green;
    material[3] = blue;
}

/* the gate, then each part an override draws */
void draw_object(NJS_OBJECT *object, const struct draw_override *overrides)
{
    CHECK_PTR(object, &savepoint_gate);
    note_draw(object);
    for (; overrides->object != NULL; overrides++) {
        njPushMatrix(NULL);
        overrides->draw(overrides->object);
        njPopMatrix(1);
    }
}

#define RECORD (EXTRA(SELF)->savepoint)
#define LAMP(i) (RECORD->lamps[i]->work)

static void begin(void)
{
    world_begin();
    savepoint_lamp_plus_x->model = &lamp_models[0];
    savepoint_lamp_minus_x->model = &lamp_models[1];
    lamp_models[0].mats = &lamp_materials[0];
    lamp_models[1].mats = &lamp_materials[1];
}

static void start(void)
{
    begin();
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_WAIT);
}

static void run_through(Float x, Float z, Angle heading)
{
    present[0] = TRUE;
    place(&player_get(0)->speed, x, 0.0F, z);
    place(&PLAYER(0)->pos, 11.0F, 21.0F, 31.0F);
    PLAYER(0)->ang.y = heading;
    touch(&units[0].collision, &players[0].task);
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_SPIN);
    units[0].collision.flags = 0;
}

TEST(a_restart_point_holds_for_its_act)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct angles ang = {7, 8, 9};
    NJS_POINT3 back;
    struct angles back_ang;

    CHECK_INT(restart_keep_this_act(), FALSE);
    restart_save(&pos, &ang);
    CHECK_INT(restart_keep_this_act(), TRUE);
    CHECK_LOG("%s", "");
    restart_restore(&back, &back_ang);
    CHECK_LOG("time 4 5 6;rings -33;invincible 0;");
    CHECK_VEC(back, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(back_ang.x, 7);
    CHECK_INT(back_ang.y, 8);
    CHECK_INT(back_ang.z, 9);
    stage_act = 0x0202;
    CHECK_INT(restart_keep_this_act(), FALSE);
    stage_act = 0x0201; /* coming back doesn't bring it back */
    CHECK_INT(restart_keep_this_act(), FALSE);
    CHECK_FLOAT(restart_point.pos.x, 0.0F);
}

TEST(clear_zeroes_every_byte)
{
    static const struct restart_point zeroes;

    memset(&restart_point, 0xff, sizeof restart_point);
    restart_clear();
    CHECK_MEM(&restart_point, &zeroes, sizeof zeroes);
}

TEST(clear_forgets_the_point)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct angles ang = {7, 8, 9};

    stage_act = 0;
    restart_save(&pos, &ang);
    CHECK_INT(restart_keep_this_act(), TRUE);
    restart_clear();
    CHECK_INT(restart_keep_this_act(), FALSE);
}

TEST(sets_itself_up)
{
    begin();
    SELF->placement = (struct placement *)&placed_by;
    savepoint_step(SELF);
    CHECK_LOG("keep;");
    CHECK_INT(WORK->mode, SAVEPOINT_WAIT);
    CHECK_INT(made, 3);
    CHECK_INT(RECORD->ang.x, 0x4000);
    CHECK_INT(RECORD->ang.y, -0x4000);
    CHECK_INT(RECORD->ang.z, 0);
    CHECK_INT(RECORD->timer, 0);
    CHECK_FLOAT(RECORD->color[2], 0.0F);
    CHECK_VEC(LAMP(0)->pos, -5.0F, 29.8F, 30.0F, 1.0e-4F);
    CHECK_VEC(LAMP(1)->pos, 25.0F, 29.8F, 30.0F, 1.0e-4F);
    CHECK_INT(units[0].shapes[0].flags, SHAPE_RECTANGLE);
    RECORD->lamps[0]->step(RECORD->lamps[0]);
    SELF->destructor(SELF);
    CHECK_INT(records, 0);
    CHECK_PTR(RECORD, NULL);
    savepoint_destroy(SELF);
    CHECK_INT(records, 0);
}

TEST(a_turned_gates_lamps_stand_on_it)
{
    begin();
    WORK->ang.y = 0x4000;
    savepoint_step(SELF);
    CHECK_LOG("%s", ""); /* no placement to keep */
    CHECK_VEC(LAMP(0)->pos, 10.0F, 29.8F, 45.0F, 1.0e-3F);
    CHECK_VEC(LAMP(1)->pos, 10.0F, 29.8F, 15.0F, 1.0e-3F);
}

TEST(a_leaning_gates_lamps_stand_on_it)
{
    begin();
    WORK->ang.z = 0x4000;
    savepoint_step(SELF);
    CHECK_VEC(LAMP(0)->pos, 0.2F, 5.0F, 30.0F, 1.0e-3F);
    CHECK_VEC(LAMP(1)->pos, 0.2F, 35.0F, 30.0F, 1.0e-3F);
}

TEST(a_used_placement_starts_lit)
{
    begin();
    used = TRUE;
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_DONE);
    CHECK_INT(RECORD->ang.x, 0);
    touch(&units[0].collision, &players[0].task);
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_DONE);
    CHECK_INT(restart_point.saved, FALSE);
}

TEST(does_nothing_once_it_leaves)
{
    begin();
    leaves = TRUE;
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_INIT);
    CHECK_INT(records, 0);
}

TEST(player_0s_touch_saves_the_place)
{
    start();
    run_through(2.0F, 0.0F, 0x4000);
    CHECK_LOG("used;sound %d;", SE_TOUCH);
    CHECK_INT(restart_point.saved, TRUE);
    CHECK_VEC(restart_point.pos, 11.0F, 21.0F, 31.0F, 0.0F);
    CHECK_INT(restart_point.ang.y, 0x4000);
    CHECK_INT(restart_point.stage_act, 0x0201);
    CHECK_INT(RECORD->timer, SHOW_TIME);
    CHECK_NEAR(RECORD->speed.y, 3640, 1);
    CHECK_INT(registers, 1);
}

TEST(passing_backward_spins_the_other_way)
{
    start();
    run_through(2.0F, 0.0F, 0xc000);
    CHECK_NEAR(RECORD->speed.y, -3640, 1);
}

TEST(no_one_elses_touch_saves)
{
    start();
    present[1] = TRUE;
    touch(&units[0].collision, &players[1].task);
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_WAIT);
    units[0].collision.flags = 0;
    toucher.owner = &players[0].task;
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_WAIT);
    CHECK_INT(restart_point.saved, FALSE);
}

TEST(a_second_touch_doesnt_save_again)
{
    start();
    run_through(2.0F, 0.0F, 0x4000);
    world_log[0] = 0;
    touch(&units[0].collision, &players[0].task);
    PLAYER(0)->pos.x = 99.0F;
    savepoint_step(SELF);
    CHECK_LOG("sparkle;");
    CHECK_FLOAT(restart_point.pos.x, 11.0F);
}

TEST(the_lamps_tasks_turn_with_the_lamps)
{
    start();
    WORK->ang.x = 0x10;
    WORK->ang.y = 0x20;
    WORK->ang.z = 0x30;
    RECORD->ang.x = 0x100;
    RECORD->ang.y = 0x200;
    RECORD->ang.z = 0x300;
    savepoint_step(SELF);
    CHECK_INT(LAMP(0)->ang.x, 0x110);
    CHECK_INT(LAMP(0)->ang.y, 0x20 - 0x200);
    CHECK_INT(LAMP(0)->ang.z, 0x330);
    CHECK_INT(LAMP(1)->ang.x, 0x110);
    CHECK_INT(LAMP(1)->ang.y, 0x220);
    CHECK_INT(LAMP(1)->ang.z, 0x330);
}

TEST(the_lamps_spin_then_swing_to_rest)
{
    int spin;
    int steps;

    start();
    run_through(4.0F, 0.0F, 0x4000);
    spin = RECORD->speed.y;
    world_log[0] = 0;
    savepoint_step(SELF);
    CHECK_INT(RECORD->ang.y, -0x4000 + spin);
    CHECK_INT(RECORD->ang.x, 0x4000); /* no swing yet */
    CHECK_NEAR(RECORD->speed.y, spin * SPIN_KEPT, 1);
    CHECK_VEC(sparkle_at, 11.0F, 25.0F, 31.0F, 0.0F);
    for (steps = 0; WORK->mode == SAVEPOINT_SPIN; steps++) {
        CHECK(steps < 3000);
        spin = RECORD->speed.y;
        savepoint_step(SELF);
        CHECK(RECORD->speed.y < spin || spin == 0);
    }
    CHECK_LOG("sparkle;sparkle;sparkle;");
    CHECK_INT(WORK->mode, SAVEPOINT_DONE);
    CHECK_INT(RECORD->speed.x, 0);
    CHECK_INT(RECORD->speed.y, 0);
    CHECK_NEAR(RECORD->ang.x, 0, 22); /* less than the push can move */
}

/* a still player's touch starts no spin, and the lamps swing down at once */
TEST(a_still_touch_swings_the_lamps)
{
    start();
    run_through(0.0F, 0.0F, 0x4000);
    CHECK_INT(RECORD->speed.y, 0);
    savepoint_step(SELF);
    /* past 45 degrees, the push is by the angle left to 101 */
    CHECK_NEAR(RECORD->speed.x, -(NJM_DEG_ANG(101) - 0x4000) * 3640 / 81920, 1);
    CHECK_INT(RECORD->ang.x, 0x4000);
    RECORD->ang.x = 0x1000;
    RECORD->speed.x = 0;
    savepoint_step(SELF);
    CHECK_NEAR(RECORD->speed.x, -0x1000 * 3640 / 81920, 1);
}

static void swing(int ang, int speed_x, int speed_y)
{
    RECORD->ang.x = ang;
    RECORD->speed.x = speed_x;
    RECORD->speed.y = speed_y;
    savepoint_step(SELF);
}

/* the push at 45 degrees and past it, by a spin, and at the spin that has
 * none */
TEST(the_swings_push)
{
    int spin;

    start();
    run_through(0.0F, 0.0F, 0x4000);
    swing(NJM_DEG_ANG(45), 0, 0);
    CHECK_INT(RECORD->speed.x, -(3640 * 8192 / 81920));
    swing(NJM_DEG_ANG(45) + 1, 0, 0);
    CHECK_NEAR(RECORD->speed.x, -(3640 * (NJM_DEG_ANG(101) - 8193) / 81920), 1);
    swing(0x1000, 0, 1000);
    CHECK_NEAR(RECORD->speed.x, -((3640 - 995) * 0x1000 / 81920), 1);
    for (spin = SWING_SPIN; (Sint16)(spin * SPIN_KEPT) < SWING_SPIN; spin++) {
    }
    swing(0x1000, 5, spin);
    CHECK_INT(RECORD->speed.y, SWING_SPIN);
    CHECK_INT(RECORD->speed.x, 5);
}

/* square across the gate counts as forward, on both sides */
TEST(a_pass_along_the_gate)
{
    static const struct {
        int heading;
        Bool forward;
    } ways[] = {{0x8000, TRUE}, {0x8040, FALSE}, {0, TRUE}, {-0x40, FALSE}};
    int i;

    start();
    present[0] = TRUE;
    place(&player_get(0)->speed, 2.0F, 0.0F, 0.0F);
    for (i = 0; i < 4; i++) {
        PLAYER(0)->ang.y = ways[i].heading;
        CHECK_FLOAT(savepoint_pass_speed(SELF, WORK),
                    ways[i].forward ? 2.0F : -2.0F);
    }
}

TEST(the_time_shows_for_300_steps_blinking_first)
{
    int before;
    int i;

    start();
    run_through(2.0F, 0.0F, 0x4000);
    WORK->mode = SAVEPOINT_DONE;
    for (i = 1; i <= 320; i++) {
        before = time_draws;
        savepoint_step(SELF);
        if (i > 300 || (i < 120 && (i / 10) % 2 == 1)) {
            CHECK_INT(time_draws, before);
        } else {
            CHECK_INT(time_draws, before + 1);
        }
        CHECK_FLOAT(port_wide_anchor, WIDE_MIDDLE);
    }
    CHECK_INT(RECORD->timer, 0);
}

TEST(draws_its_lamps_lit_once_touched)
{
    start();
    RECORD->ang.x = 0;
    RECORD->ang.y = 0x4000;
    RECORD->color[0] = 0.5F;
    RECORD->color[1] = 0.6F;
    RECORD->color[2] = 0.7F;
    savepoint_lamp_plus_x->pos[0] = 15.0F;
    savepoint_lamp_minus_x->pos[0] = -15.0F;
    savepoint_draw(SELF);
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &savepoint_gate);
    CHECK_PTR(VARS(WORK)->object, &savepoint_gate);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &lamp_models[0]);
    CHECK_VEC(drawn[1].at, 25.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[1].x, 0.0F, 0.0F, -1.0F, 1.0e-4F);
    CHECK_PTR(drawn[2].what, &lamp_models[1]);
    CHECK_VEC(drawn[2].at, -5.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[2].x, 0.0F, 0.0F, 1.0F, 1.0e-4F);
    CHECK_INT(lamp_materials[0].attr_texId, LAMP_UNLIT);
    CHECK_INT(lamp_materials[1].attr_texId, LAMP_UNLIT);
    CHECK_FLOAT(lamp_color[0], 0.5F);
    CHECK_FLOAT(lamp_color[1], 0.6F);
    CHECK_FLOAT(lamp_color[2], 0.7F);
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[1], 0.0F);
    WORK->mode = SAVEPOINT_SPIN;
    savepoint_draw(SELF);
    CHECK_INT(lamp_materials[0].attr_texId, LAMP_LIT);
    CHECK_INT(lamp_materials[1].attr_texId, LAMP_LIT);
    CHECK_POPPED();
    draws = 0;
    out_of_view = TRUE;
    savepoint_draw(SELF);
    CHECK_INT(draws, 0);
}

TEST(in_the_editors_hands_it_only_draws)
{
    begin();
    editing = TRUE;
    savepoint_step(SELF);
    CHECK_INT(WORK->mode, SAVEPOINT_WAIT);
    CHECK_INT(records, 1);
    CHECK_INT(made, 1);
    CHECK_INT(draws, 3);
    savepoint_step(SELF);
    CHECK_INT(records, 1);
    CHECK_INT(draws, 6);
    CHECK_INT(registers, 0);
}

TEST(its_last_modes)
{
    start();
    WORK->mode = SAVEPOINT_DRAW;
    savepoint_step(SELF);
    CHECK_INT(draws, 3);
    CHECK_INT(registers, 0);
    WORK->mode = SAVEPOINT_KILL;
    savepoint_step(SELF);
    WORK->mode = 99;
    savepoint_step(SELF);
    CHECK_LOG("placement kill;placement kill;");
}
