/* modules/stg07/aoki_switch.c: each kind of the floor switch, its lamp and
 * its press, its plate in the world, and what the set editor shows */
#include "check.h"

#include <ninja.h>

/* the control bits, which the SDK keeps to itself */
#define njControl3D fake_control
static void fake_control(Uint32 flag);

#include "stg07/aoki_switch.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#include <stdarg.h>
#include <stdio.h>

#define IT CHILD(0)
#define TASK (&children[0].task)
#define ID 5
#define FLAG (aoki_switch_flags[ID])
#define LAMP (aoki_switch_button_materials[LAMP_MATERIAL])

/* the button's materials, which the disc holds */
NJS_MATERIAL aoki_switch_button_materials[8];

static NJS_MATRIX stack[16];
static struct task_force force;
static NJS_OBJECT world_plate;
static Bool editing, stands;
static Float away;
static int sounds, plates, plates_out, plates_freed;
static int bases, buttons, controls, labels;
static Uint32 control[2];
static NJS_POINT3 base_at, base_ahead, button_at;
static char label[4][64];

static void fake_control(Uint32 flag)
{
    control[controls++ % 2] = flag;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

int player_in_range(const NJS_POINT3 *pos, Float range)
{
    CHECK_PTR(pos, &IT->pos);
    CHECK(range == 30.0F || range == 410.0F);
    return away < range;
}

Bool player_stands_on(Uint8 player, struct task *task)
{
    CHECK_INT(player, 0);
    CHECK_PTR(task, TASK);
    return stands;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_SWITCH);
    CHECK_INT(id + priority + volume, 0);
    sounds++;
    return 0;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_plate, 0x55, sizeof world_plate);
    return &world_plate;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_plate);
    CHECK_INT(plates_out, 1 + plates_freed);
    plates_freed++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_SMALL);
    CHECK_PTR(task, TASK);
    CHECK_PTR(object, &world_plate);
    plates++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, TASK);
    CHECK_PTR(object, &world_plate);
    plates_out++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void njEasyDrawModel(NJS_MODEL *model)
{
    CHECK_PTR(model, &aoki_switch_base_model);
    base_at = placed(0.0F, 0.0F, 0.0F);
    base_ahead = placed(0.0F, 0.0F, 1.0F);
    bases++;
}

void njDrawModel(NJS_MODEL *model)
{
    CHECK_PTR(model, &aoki_switch_button_model);
    CHECK_INT(controls % 2, 1); /* between the two */
    button_at = placed(0.0F, 0.0F, 0.0F);
    buttons++;
}

int debug_print(Int loc, const char *format, ...)
{
    va_list args;

    CHECK_INT(loc, EDITOR_LABEL(EDITOR_ROW_SCL_X + labels));
    va_start(args, format);
    (void)vsnprintf(label[labels++], sizeof label[0], format, args);
    va_end(args);
    return 0;
}

/* a switch of a kind at 100, 200, 300, not yet stepped, with player 0 on
 * none */
static void place(Float kind, Float time)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(aoki_switch_flags, 0, sizeof aoki_switch_flags);
    memset(aoki_switch_button_materials, 0,
           sizeof aoki_switch_button_materials);
    memset(&force, 0x55, sizeof force);
    editing = stands = FALSE;
    frame_step = frame_split = frame_redrawing = frame_later_draws = 0;
    away = 0.0F;
    sounds = plates = plates_out = plates_freed = 0;
    bases = buttons = controls = labels = 0;
    task_create(TASK_WORK, 2, aoki_switch_step);
    TASK->force = &force;
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    IT->scl.x = kind;
    IT->scl.y = (Float)ID;
    IT->scl.z = time;
}

static void run(int count)
{
    while (count-- > 0) {
        labels = 0;
        STEP_CHILD(0);
    }
}

static void begin(int kind, Float time)
{
    place((Float)kind, time);
    run(1);
}

/* player 0 stands on it for one step, and the switch is down from the next,
 * for 15 */
static void press(void)
{
    stands = TRUE;
    run(1);
    stands = FALSE;
}

/* ---- its start and its end ----------------------------------------------- */

TEST(the_switch_starts_with_a_plate)
{
    place(0.0F, 0.0F);
    IT->ang.x = 1;
    IT->ang.y = 2;
    IT->ang.z = 3;
    IT->tick = 9;
    IT->submode = 1;
    run(1);
    CHECK_INT(IT->mode, MODE_RUN);
    CHECK_INT(IT->tick | IT->timer | IT->submode, 0);
    CHECK_INT(VARS(IT)->held | VARS(IT)->glow, 0);
    CHECK_INT(plates, 1);
    CHECK_FLOAT(world_plate.pos[0], 100.0F);
    CHECK_FLOAT(world_plate.pos[1], 200.0F);
    CHECK_FLOAT(world_plate.pos[2], 300.0F);
    CHECK_INT(world_plate.ang[0], 1);
    CHECK_INT(world_plate.ang[1], 2);
    CHECK_INT(world_plate.ang[2], 3);
    CHECK_FLOAT(world_plate.scl[0], 1.0F);
    CHECK_FLOAT(world_plate.scl[1], 1.0F);
    CHECK_FLOAT(world_plate.scl[2], 1.0F);
    CHECK_PTR(world_plate.model, &aoki_switch_plate_model);
    CHECK_FLOAT(force.speed.x + force.speed.y + force.speed.z, 0.0F);
    CHECK_INT(force.turn.x | force.turn.y | force.turn.z, 0);
    CHECK_INT(bases, 0);
    TASK->destructor(TASK);
    CHECK_INT(plates_freed, 1);
}

TEST(its_kind_and_id_have_bounds)
{
    static const struct {
        Float x, y;
        int kind, id;
    } cases[] = {{0.9F, 0.9F, 0, 0},
                 {3.0F, 31.0F, 3, 31},
                 {4.0F, 32.0F, 4, 31},
                 {5.0F, 900.0F, 4, 31},
                 {1.0F, 65536.0F, 1, 0}}; /* 16 bits of its id */
    int i;

    for (i = 0; i < 5; i++) {
        place(cases[i].x, 0.0F);
        IT->scl.y = cases[i].y;
        run(1);
        CHECK_INT(VARS(IT)->kind, cases[i].kind);
        CHECK_INT(VARS(IT)->id, cases[i].id);
    }
}

TEST(the_plate_is_tested_with_a_player_near)
{
    begin(SWITCH_TOGGLE, 0.0F);
    IT->flags = 1;
    away = 29.0F;
    run(1);
    CHECK_INT(IT->flags, 1 | WORLD_TESTED);
    away = 30.0F;
    run(1);
    CHECK_INT(IT->flags, 1);
}

/* ---- its press ----------------------------------------------------------- */

TEST(a_press_lasts_15_steps)
{
    int i;

    begin(SWITCH_PUSH, 0.0F);
    press();
    CHECK_INT(FLAG, SWITCH_CHANGED); /* not yet */
    for (i = 0; i < 15; i++) {
        run(1);
        CHECK_INT(FLAG, SWITCH_ON | SWITCH_CHANGED);
    }
    CHECK_INT(sounds, 1);
    run(1);
    CHECK_INT(FLAG, SWITCH_CHANGED);
    CHECK_INT(sounds, 2);
    run(5);
    CHECK_INT(sounds, 2);
}

TEST(each_press_toggles)
{
    int kind;

    for (kind = SWITCH_TOGGLE; kind <= SWITCH_UNDEFINED; kind += 4) {
        begin(kind, 0.0F);
        press();
        run(1);
        CHECK(FLAG & SWITCH_ON);
        CHECK_INT(IT->submode, 1);
        stands = TRUE; /* standing on, it stays */
        run(40);
        CHECK(FLAG & SWITCH_ON);
        stands = FALSE;
        run(16);
        CHECK(FLAG & SWITCH_ON);
        CHECK_INT(IT->submode, 1);
        press();
        run(1);
        CHECK(!(FLAG & SWITCH_ON));
        CHECK_INT(IT->submode, 0);
        CHECK_INT(sounds, 2);
    }
}

TEST(an_on_only_switch_stays_on)
{
    begin(SWITCH_ON_ONLY, 0.0F);
    run(3);
    CHECK_INT(FLAG, 0);
    press();
    run(30);
    CHECK_INT(FLAG, SWITCH_ON | SWITCH_CHANGED);
    CHECK_INT(IT->submode, 1);
    press();
    run(30);
    CHECK(FLAG & SWITCH_ON);
    CHECK_INT(sounds, 1);
}

TEST(switches_of_one_id_share_its_flag)
{
    begin(SWITCH_ON_ONLY, 0.0F);
    FLAG = SWITCH_ON;
    run(1);
    CHECK_INT(IT->submode, 1);
    FLAG = 0;
    aoki_switch_flags[ID + 1] = SWITCH_ON;
    run(1);
    CHECK_INT(IT->submode, 0);
}

/* ---- a timed switch ------------------------------------------------------ */

/* a timed switch, on and up again, its time to run from the next step */
static void begin_timed(Float time)
{
    begin(SWITCH_TIMED, time);
    IT->tick = 1;
    run(1);
    CHECK_INT(FLAG, SWITCH_ON | SWITCH_CHANGED);
    CHECK_INT(IT->submode, 1);
    CHECK_INT(IT->tick, 0);
    CHECK_INT(sounds, 1);
}

TEST(a_timed_switch_goes_off_after_its_time)
{
    static const struct {
        Float set;
        int steps;
    } cases[] = {{100.0F, 100}, {5.9F, 5},  {6.0F, 6},     {5.0F, 5},
                 {0.0F, 5},     {-9.0F, 5}, {30000.0F, 5}, {29999.0F, 29999}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_timed(cases[i].set);
        CHECK_INT((Uint16)IT->timer, cases[i].steps);
        run(cases[i].steps - 1);
        CHECK(FLAG & SWITCH_ON);
        CHECK_INT(IT->timer, 1);
        run(1);
        CHECK_INT(FLAG, SWITCH_CHANGED);
        CHECK_INT(IT->submode, 0);
        run(1);
        CHECK_INT(FLAG, 0);
        CHECK_INT(VARS(IT)->blink, 0);
        sounds = 0;
        run(50);
        CHECK_INT(sounds, 0);
    }
}

TEST(its_lamp_blinks_every_other_step_at_the_last)
{
    int i;

    begin_timed(45.0F);
    for (i = 1; i < 45; i++) {
        run(1);
        CHECK_INT(IT->submode, i / 2 % 2 == 0);
        CHECK_INT(sounds, 1 + (i / 2));
    }
}

TEST(its_lamp_blinks_slower_with_time_left)
{
    begin_timed(1000.0F);
    CHECK_INT(VARS(IT)->blink, 58);
    run(58);
    CHECK_INT(IT->submode, 1);
    run(1);
    CHECK_INT(IT->submode, 0);
    CHECK_INT(VARS(IT)->blink, 37);
    run(37);
    CHECK_INT(IT->submode, 0);
    run(1);
    CHECK_INT(IT->submode, 1);
    CHECK_INT(VARS(IT)->blink, 52);
}

TEST(a_timed_switch_follows_another_of_its_id)
{
    begin(SWITCH_TIMED, 200.0F);
    aoki_switch_set(ID, TRUE);
    run(1);
    CHECK_INT(FLAG, SWITCH_ON);
    CHECK_INT(IT->submode, 1);
    CHECK_INT(IT->timer, 199);
    run(9);
    CHECK_INT(IT->timer, 190);
    aoki_switch_set(ID, FALSE);
    run(1);
    CHECK_INT(FLAG, 0);
    CHECK_INT(IT->submode, 0);
    CHECK_INT(VARS(IT)->blink, 0);
    CHECK_INT(IT->timer, 190);
    CHECK_INT(sounds, 0);
}

TEST(a_new_press_starts_the_time_over)
{
    begin_timed(200.0F);
    run(50);
    CHECK_INT(IT->timer, 150);
    press();
    run(15);
    CHECK_INT(IT->timer, 200);
    run(1);
    CHECK_INT(IT->timer, 199);
}

/* ---- its lamp and its draw ----------------------------------------------- */

TEST(the_lamp_fades_to_20)
{
    static const int glows[] = {225, 195, 165, 135, 105, 75, 45, 20, 20};
    int i;

    begin(SWITCH_ON_ONLY, 0.0F);
    FLAG = SWITCH_ON;
    run(3);
    CHECK_INT(VARS(IT)->glow, 255);
    FLAG = 0;
    for (i = 0; i < 9; i++) {
        run(1);
        CHECK_INT(VARS(IT)->glow, glows[i]);
    }
    VARS(IT)->glow = 50;
    run(1);
    CHECK_INT(VARS(IT)->glow, 20);
}

TEST(the_button_stands_up_while_off)
{
    static const Uint32 lamp =
        NJD_FLAG_IGNORE_LIGHT | NJD_FLAG_USE_ALPHA | NJD_FLAG_IGNORE_SPECULAR;
    int i;

    begin(SWITCH_ON_ONLY, 0.0F);
    IT->ang.y = 0x4000;
    VARS(IT)->glow = 77;
    run(1);
    CHECK_INT(bases, 1);
    CHECK_AT(base_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(base_ahead, 101.0F, 200.0F, 300.0F);
    CHECK_AT(button_at, 100.0F, 200.6F, 300.0F);
    for (i = 0; i < 2; i++) {
        NJS_MATERIAL *material = &aoki_switch_button_materials[3 + i];

        CHECK_INT((int)material->attrflags, (int)lamp);
        CHECK_INT(material->diffuse.argb.r, 77);
        CHECK_INT(material->diffuse.argb.g, 77);
        CHECK_INT(material->diffuse.argb.b, 77);
        CHECK_INT(material->diffuse.argb.a, 200);
    }
    CHECK_INT((int)aoki_switch_button_materials[2].attrflags, 0);
    CHECK_INT((int)aoki_switch_button_materials[5].attrflags, 0);
    CHECK_INT((int)(control[0] ^ control[1]),
              (int)NJD_CONTROL_3D_CONSTANT_TEXTURE_MATERIAL);
    CHECK(control[1] & NJD_CONTROL_3D_CONSTANT_TEXTURE_MATERIAL);
    FLAG = SWITCH_ON;
    run(1);
    CHECK_AT(button_at, 100.0F, 200.0F, 300.0F);
}

TEST(the_switch_draws_with_a_player_within_410)
{
    begin(SWITCH_TOGGLE, 0.0F);
    away = 409.0F;
    run(1);
    CHECK_INT(buttons, 1);
    away = 410.0F;
    run(1);
    CHECK_INT(buttons, 1);
}

TEST(a_split_frame_draws_the_switch_once_a_picture)
{
    static const struct {
        int split, step, later, draws;
    } cases[] = {{0, 0, 0, 1}, {0, 1, 0, 1}, {1, 0, 0, 1},
                 {1, 1, 0, 0}, {1, 1, 1, 1}, {1, 2, 1, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(SWITCH_TOGGLE, 0.0F);
        frame_split = cases[i].split;
        frame_step = cases[i].step;
        frame_later_draws = cases[i].later;
        run(1);
        CHECK_INT(buttons, cases[i].draws);
    }
    for (i = 0; i < 4; i++) {
        begin(SWITCH_TOGGLE, 0.0F);
        frame_redrawing = i & 1;
        frame_later_draws = i >> 1;
        TASK->draw(TASK);
        CHECK_INT(buttons, i != 3);
    }
    frame_step = frame_split = frame_redrawing = frame_later_draws = 0;
}

/* ---- the set editor ------------------------------------------------------ */

TEST(the_editor_sets_the_switch_up_each_step)
{
    static const char *const names[5] = {
        "<- KIND:TOGGLE TYPE", "<- KIND:PUSH TYPE", "<- KIND:OFF AFTER A WHILE",
        "<- KIND:TURN ON ONLY", "<- KIND:UNDEFIND TYPE"};
    int i;

    place(0.0F, 0.0F);
    editing = TRUE;
    run(1);
    CHECK_INT(labels, 2);
    CHECK_INT(bases, 0);
    for (i = 0; i < 5; i++) {
        IT->scl.x = (Float)i;
        IT->pos.x = (Float)i;
        IT->tick = 5;
        run(1);
        CHECK_STR(label[0], names[i]);
        CHECK_STR(label[1], "<- ID");
        CHECK_INT(labels, i == SWITCH_TIMED ? 3 : 2);
        CHECK_FLOAT(world_plate.pos[0], (Float)i);
        CHECK_INT(IT->tick, 0);
        CHECK_INT(buttons, 1 + i);
        CHECK_INT(plates, 2 + i);
        CHECK_INT(plates_freed, 1 + i);
    }
    IT->scl.x = 2.0F;
    run(1);
    CHECK_STR(label[2], "<- TIMER");
    CHECK_INT(sounds, 0);
}

TEST(the_run_leaves_an_edited_switch_be)
{
    begin(SWITCH_ON_ONLY, 0.0F);
    editing = TRUE;
    IT->tick = 3;
    aoki_switch_run(TASK);
    CHECK_INT(IT->tick, 3);
    CHECK_INT(FLAG, 0);
    CHECK(IT->flags & WORLD_TESTED);
}
