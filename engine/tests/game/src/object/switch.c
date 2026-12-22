/* src/object/switch.c: floor buttons that turn numbered flags on and off */
#include "check.h"

#include "object/switch.c"

#include "src/object/objects.h"

static struct task *stood_on; /* what player 0 stands on */
static NJS_OBJECT plate;
static int plates;
static Float in_range; /* how far off the nearest player is */
static int hitter; /* the character whose hit it is */
static int palette;

NJS_OBJECT *world_object_alloc(void)
{
    plates++;
    return &plate;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &plate);
    plates--;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_SMALL | WORLD_NO_SLOPE);
    CHECK_PTR(task, SELF);
    say("add plate;");
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(object, &plate);
    say("remove plate;");
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    return in_range < radius;
}

Bool player_stands_on(Uint8 player, struct task *task)
{
    return player == 0 && stood_on == task;
}

int player_nearest(NJS_POINT3 *pos)
{
    return 0;
}

int player_task_character(struct task *task)
{
    return hitter;
}

void lockon_release(struct task *target)
{
    say("release;");
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    memset(task->force, 0xff, sizeof(struct task_force));
    return NULL;
}

int debug_print(Int loc, const char *format, ...)
{
    char text[64];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    njPrintC(loc, text);
    return 0;
}

void draw_set_palette(int number)
{
    palette = number;
}

static int drawn_glow[2];

void njDrawModel(NJS_MODEL *model)
{
    note_draw(model);
    if (model == &switch_base_model) {
        CHECK_INT(palette, DRAW_PLAYER_PALETTE);
    } else {
        CHECK_INT(palette, 0);
        drawn_glow[0] = switch_button_materials[3].diffuse.argb.r;
        drawn_glow[1] = switch_button_materials[4].diffuse.argb.b;
    }
}

void njControl3D(Uint32 flag)
{
    CHECK_INT(flag, NJD_CONTROL_3D_CONSTANT_ATTR | NJD_CONTROL_3D_ENABLE_ALPHA |
                        NJD_CONTROL_3D_OFFSET_MATERIAL |
                        NJD_CONTROL_3D_DEPTH_QUEUE | NJD_CONTROL_3D_MODEL_CLIP);
}

/* the inverse of a turn and a move */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX from;
    NJS_MATRIX to;
    Float *a = (Float *)&from;
    Float *b = (Float *)&to;
    int i;
    int j;

    CHECK_PTR(m, NULL);
    njGetMatrix(&from);
    njUnitMatrix(&to);
    for (i = 0; i < 3; i++) {
        b[12 + i] = 0.0F;
        for (j = 0; j < 3; j++) {
            b[(j * 4) + i] = a[(i * 4) + j];
            b[12 + i] -= a[12 + j] * a[(i * 4) + j];
        }
    }
    njSetMatrix(NULL, &to);
    return TRUE;
}

#define ID 5

/* a switch of kind that has run its first step */
static void begin(int kind, Float time)
{
    world_begin();
    WORK->scl.x = (Float)kind;
    WORK->scl.y = (Float)ID;
    WORK->scl.z = time;
    switch_step(SELF);
    CHECK_LOG("add plate;");
    CHECK_INT(WORK->mode, MODE_RUN);
}

static void step(int steps)
{
    while (steps-- > 0) {
        switch_step(SELF);
    }
}

/* let go, and let the switch come up again */
static void lift(void)
{
    stood_on = NULL;
    step(PRESS_STEPS + 1);
}

/* step on it for one step. the switch acts on it in the next */
static void press(void)
{
    stood_on = SELF;
    PLAYER(0)->pos = WORK->pos;
    step(1);
    stood_on = NULL;
}

TEST(sets_itself_up)
{
    struct task_force *force;

    world_begin();
    WORK->ang.x = 1;
    WORK->ang.y = 2;
    WORK->ang.z = 3;
    WORK->tick = 9;
    WORK->submode = 1;
    WORK->timer = 9;
    VARS(WORK)->held = 9;
    VARS(WORK)->glow = 9;
    switch_step(SELF);
    CHECK_INT(units[0].collision.kind, COLLISION_ITEM);
    CHECK_INT(units[0].collision.flags, 0);
    CHECK_FLOAT(units[0].collision.radius, 50.0F);
    CHECK_FLOAT(plate.pos[0], 10.0F);
    CHECK_FLOAT(plate.pos[1], 18.0F);
    CHECK_FLOAT(plate.pos[2], 30.0F);
    CHECK_INT(plate.ang[0], 1);
    CHECK_INT(plate.ang[1], 2);
    CHECK_INT(plate.ang[2], 3);
    CHECK_FLOAT(plate.scl[0], 1.0F);
    CHECK_FLOAT(plate.scl[1], 1.0F);
    CHECK_FLOAT(plate.scl[2], 1.0F);
    CHECK_PTR(plate.model, &switch_plate_model);
    CHECK_INT(WORK->tick, 0);
    CHECK_INT(WORK->submode, 0);
    CHECK_INT(WORK->timer, 0);
    CHECK_INT(VARS(WORK)->held, 0);
    CHECK_INT(VARS(WORK)->glow, 0);
    force = SELF->force;
    CHECK_VEC(force->speed, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(force->turn.x | force->turn.y | force->turn.z, 0);
    CHECK_PTR(SELF->draw, switch_draw);
    SELF->destructor(SELF);
    CHECK_LOG("add plate;remove plate;");
    CHECK_INT(plates, 0);
}

TEST(holds_the_kind_and_id_to_their_ranges)
{
    world_begin();
    WORK->scl.x = 9.0F;
    WORK->scl.y = 32.0F;
    switch_step(SELF);
    CHECK_INT(VARS(WORK)->kind, SWITCH_UNDEFINED);
    CHECK_INT(VARS(WORK)->id, 31);
}

TEST(the_flags)
{
    int i;

    switch_set(0, TRUE);
    switch_set(31, TRUE);
    CHECK_INT(switch_is_on(0), TRUE);
    CHECK_INT(switch_is_on(1), FALSE);
    CHECK_INT(switch_is_on(31), TRUE);
    switch_set(0, FALSE);
    CHECK_INT(switch_is_on(0), FALSE);
    CHECK_INT(switch_changed(0), TRUE);
    CHECK_INT(switch_changed(1), FALSE);
    switch_reset();
    for (i = 0; i < SWITCH_COUNT; i++) {
        CHECK_INT(switch_flags[i], 0);
    }
}

static void check_toggles(int kind)
{
    begin(kind, 0.0F);
    press();
    CHECK_INT(switch_is_on(ID), FALSE);
    step(1);
    CHECK_INT(switch_is_on(ID), TRUE);
    CHECK_LOG("sound %d;", SE_SWITCH);
    stood_on = SELF;
    step(50); /* held, it doesn't flip again */
    CHECK_INT(switch_is_on(ID), TRUE);
    lift();
    CHECK_INT(switch_is_on(ID), TRUE);
    CHECK_LOG("%s", "");
    press();
    step(1);
    CHECK_INT(switch_is_on(ID), FALSE);
    CHECK_LOG("sound %d;", SE_SWITCH);
}

TEST(a_toggle_flips_once_a_press)
{
    check_toggles(SWITCH_TOGGLE);
}

TEST(an_undefined_kind_toggles)
{
    check_toggles(SWITCH_UNDEFINED);
}

TEST(a_push_switch_is_on_for_18_steps_after)
{
    begin(SWITCH_PUSH, 0.0F);
    press();
    CHECK_INT(WORK->tick, PRESS_STEPS);
    step(PRESS_STEPS);
    CHECK_INT(switch_is_on(ID), TRUE);
    CHECK_INT(WORK->submode, 1);
    CHECK_INT(VARS(WORK)->glow, 255);
    step(1);
    CHECK_INT(switch_is_on(ID), FALSE);
    CHECK_INT(WORK->submode, 0);
    CHECK_INT(VARS(WORK)->glow, 225);
    CHECK_LOG("sound %d;sound %d;", SE_SWITCH, SE_SWITCH);
}

TEST(on_only_stays_on)
{
    begin(SWITCH_ON_ONLY, 0.0F);
    press();
    step(200);
    CHECK_INT(switch_is_on(ID), TRUE);
    press();
    step(200);
    CHECK_INT(switch_is_on(ID), TRUE);
    CHECK_LOG("sound %d;", SE_SWITCH);
    switch_set(ID, FALSE); /* another object turns it off */
    step(1);
    CHECK_INT(WORK->submode, 0);
}

TEST(the_lamp_fades_to_20)
{
    static const int glow[] = {225, 195, 165, 135, 105, 75, 45, 20, 20};
    int i;

    begin(SWITCH_ON_ONLY, 0.0F);
    VARS(WORK)->glow = 255;
    for (i = 0; i < 9; i++) {
        step(1);
        CHECK_INT(VARS(WORK)->glow, glow[i]);
    }
    VARS(WORK)->glow = 50;
    step(1);
    CHECK_INT(VARS(WORK)->glow, 20);
}

/* on while it's down, then for its time from the last step it was down */
TEST(a_timed_switch_runs_out)
{
    begin(SWITCH_TIMED, 100.0F);
    press();
    step(PRESS_STEPS);
    CHECK_INT(switch_is_on(ID), TRUE);
    CHECK_INT(WORK->timer, 100);
    step(99);
    CHECK_INT(switch_is_on(ID), TRUE);
    CHECK_INT(WORK->timer, 1);
    step(1);
    CHECK_INT(switch_is_on(ID), FALSE);
    CHECK_INT(WORK->submode, 0);
}

/* one on with no time left stays on */
TEST(a_timed_switch_without_time)
{
    begin(SWITCH_TIMED, 100.0F);
    press();
    step(PRESS_STEPS + 5);
    WORK->timer = 0;
    step(2);
    CHECK_INT(WORK->timer, 0);
    CHECK_INT(switch_is_on(ID), TRUE);
}

TEST(a_timed_switchs_time_is_held_to_its_range)
{
    static const struct {
        Float time;
        int steps;
    } cases[] = {{0.0F, 5},         {5.0F, 5},     {5.5F, 5},     {6.0F, 6},
                 {29999.0F, 29999}, {30000.0F, 5}, {40000.0F, 5}, {-20.0F, 5}};
    int i;

    begin(SWITCH_TIMED, 0.0F);
    for (i = 0; i < 8; i++) {
        WORK->scl.z = cases[i].time;
        switch_start_timer(WORK);
        CHECK_INT(WORK->timer, cases[i].steps);
    }
}

TEST(a_timed_lamp_blinks_faster_near_the_end)
{
    begin(SWITCH_TIMED, 0.0F);
    WORK->submode = 1;
    WORK->timer = 140;
    switch_next_blink(WORK);
    CHECK_INT(VARS(WORK)->blink, 7); /* 100 * 0.06, then one */
    WORK->submode = 0;
    switch_next_blink(WORK);
    CHECK(VARS(WORK)->blink == 4 || VARS(WORK)->blink == 5); /* 100 * 0.04 */
    WORK->timer = 40;
    switch_next_blink(WORK);
    CHECK_INT(VARS(WORK)->blink, 1);
}

TEST(a_timed_lamp_sounds_as_it_flips)
{
    int lit = 1;
    int flips = 0;
    int i;

    begin(SWITCH_TIMED, 30.0F);
    press();
    step(PRESS_STEPS);
    world_log[0] = 0;
    for (i = 0; i < 29; i++) {
        step(1);
        if (WORK->submode != lit) {
            lit = WORK->submode;
            flips++;
            CHECK_LOG("sound %d;", SE_SWITCH);
        } else {
            CHECK_LOG("%s", "");
        }
    }
    CHECK_INT(flips, 14); /* every other step */
}

TEST(a_timed_switch_follows_anothers_change)
{
    begin(SWITCH_TIMED, 50.0F);
    switch_set(ID, TRUE);
    step(1);
    CHECK_INT(switch_changed(ID), FALSE);
    CHECK_INT(WORK->submode, 1);
    CHECK_INT(WORK->timer, 49);
    switch_set(ID, FALSE);
    step(1);
    CHECK_INT(WORK->submode, 0);
    CHECK_INT(VARS(WORK)->blink, 0);
    CHECK_INT(WORK->timer, 49); /* the time left stands still */
    step(1);
    CHECK_INT(WORK->timer, 49);
}

TEST(feet_press_within_7_of_the_middle)
{
    begin(SWITCH_PUSH, 0.0F);
    stood_on = SELF;
    PLAYER(0)->pos = WORK->pos;
    PLAYER(0)->pos.x += 7.01F;
    PLAYER(0)->pos.y += 50.0F;
    step(1);
    CHECK_INT(WORK->tick, 0);
    PLAYER(0)->pos.x = WORK->pos.x + 7.0F; /* just 7 is outside */
    step(1);
    CHECK_INT(WORK->tick, 0);
    PLAYER(0)->pos.x = WORK->pos.x + 5.0F;
    PLAYER(0)->pos.z += 5.0F;
    step(1);
    CHECK_INT(WORK->tick, 0);
    CHECK_POPPED();
    PLAYER(0)->pos = WORK->pos;
    PLAYER(0)->pos.x += 7.01F;
    PLAYER(0)->pos.x -= 0.02F;
    step(1);
    CHECK_INT(WORK->tick, PRESS_STEPS);
}

/* on a wall, across is along the wall */
TEST(a_turned_switch_measures_in_its_own_frame)
{
    begin(SWITCH_PUSH, 0.0F);
    WORK->ang.z = 0x4000;
    stood_on = SELF;
    PLAYER(0)->pos = WORK->pos;
    PLAYER(0)->pos.x += 20.0F; /* out from the wall */
    step(1);
    CHECK_INT(WORK->tick, PRESS_STEPS);
    WORK->tick = 0;
    PLAYER(0)->pos = WORK->pos;
    PLAYER(0)->pos.y += 8.0F;
    step(1);
    CHECK_INT(WORK->tick, 0);
}

TEST(an_attack_presses_it_and_frees_the_lockon)
{
    begin(SWITCH_PUSH, 0.0F);
    WORK->flags = COLLISION_DAMAGED;
    units[0].collision.hit = &toucher;
    toucher.kind = COLLISION_ATTACK;
    step(1);
    CHECK_INT(WORK->tick, PRESS_STEPS);
    CHECK_LOG("release;");
}

TEST(only_amys_own_hit_presses_it)
{
    begin(SWITCH_PUSH, 0.0F);
    WORK->flags = COLLISION_DAMAGED;
    units[0].collision.hit = &toucher;
    toucher.kind = COLLISION_PLAYER;
    hitter = CHARACTER_SONIC;
    step(1);
    CHECK_INT(WORK->tick, 0);
    hitter = CHARACTER_AMY;
    step(1);
    CHECK_INT(WORK->tick, PRESS_STEPS);
    CHECK_LOG("%s", "");
}

TEST(the_world_tests_the_plate_near_a_player)
{
    begin(SWITCH_PUSH, 0.0F);
    in_range = 69.0F;
    step(1);
    CHECK_INT(WORK->flags, WORLD_TESTED);
    in_range = 70.0F;
    step(1);
    CHECK_INT(WORK->flags, 0);
    CHECK_INT(registers, 2);
}

TEST(draws_the_button_down_while_on)
{
    int i;

    begin(SWITCH_PUSH, 0.0F);
    VARS(WORK)->glow = 77;
    for (i = 3; i < 5; i++) {
        switch_button_materials[i].attrflags = 1;
        switch_button_materials[i].diffuse.color = 0;
    }
    switch_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &switch_base_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &switch_button_model);
    CHECK_VEC(drawn[1].at, 10.0F, 19.7F, 30.0F, 1.0e-5F);
    CHECK_INT(drawn_glow[0], 77);
    CHECK_INT(drawn_glow[1], 77);
    for (i = 3; i < 5; i++) {
        CHECK_INT(switch_button_materials[i].attrflags,
                  NJD_FLAG_IGNORE_LIGHT | NJD_FLAG_IGNORE_SPECULAR | 1);
        CHECK_INT(switch_button_materials[i].diffuse.color, 0x644d4d4d);
    }
    switch_set(ID, TRUE);
    WORK->ang.z = 0x4000;
    switch_draw(SELF);
    CHECK_VEC(drawn[3].at, 11.2F, 20.0F, 30.0F, 1.0e-4F);
    CHECK_POPPED();
}

TEST(doesnt_draw_far_off_or_out_of_view)
{
    begin(SWITCH_PUSH, 0.0F);
    in_range = 410.0F;
    switch_draw(SELF);
    in_range = 409.0F;
    out_of_view = TRUE;
    switch_draw(SELF);
    CHECK_INT(draws, 0);
}

TEST(the_editor_sets_it_up_each_step)
{
    begin(SWITCH_TIMED, 0.0F);
    editing = TRUE;
    WORK->scl.y = 9.0F;
    switch_step(SELF);
    CHECK_LOG("remove plate;add plate;print 16 <- ANGLE X;"
              "print 17 <- ANGLE Y;print 18 <- ANGLE Z;"
              "print 19 <- KIND:OFF AFTER A WHILE;print 20 <- ID;"
              "print 21 <- TIMER;");
    CHECK_INT(VARS(WORK)->id, 9);
    CHECK_INT(plates, 1);
    CHECK_INT(draws, 2);
    CHECK_INT(registers, 0);
    WORK->scl.x = 0.0F;
    switch_step(SELF);
    CHECK_LOG("remove plate;add plate;print 16 <- ANGLE X;"
              "print 17 <- ANGLE Y;print 18 <- ANGLE Z;"
              "print 19 <- KIND:TOGGLE TYPE;print 20 <- ID;");
}

TEST(the_editor_starts_it_and_leaves_other_modes)
{
    world_begin();
    editing = TRUE;
    switch_step(SELF);
    CHECK_INT(WORK->mode, MODE_RUN);
    WORK->mode = 7;
    world_log[0] = 0;
    switch_step(SELF);
    CHECK(strstr(world_log, "plate") == NULL);
    editing = FALSE;
    world_log[0] = 0;
    switch_step(SELF);
    CHECK_LOG("%s", "");
}

TEST(does_not_run_its_rules_in_the_editors_hands)
{
    begin(SWITCH_PUSH, 0.0F);
    editing = TRUE;
    stood_on = SELF;
    PLAYER(0)->pos = WORK->pos;
    switch_run(SELF);
    CHECK_INT(WORK->tick, 0);
    CHECK_INT(VARS(WORK)->glow, 0);
}
