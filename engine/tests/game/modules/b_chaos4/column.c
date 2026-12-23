/* modules/b_chaos4/column.c: the columns of water, how they bring flyers
 * down, and the wakes */
#include "check.h"

#include <ninja.h>

#include "b_chaos4/column.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define PART(i) (((struct column *)children[0].task.extra)->parts[i])

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct collision_work touch;
static int character, activity, columns, wakes, draws, ripples, plays, shakes,
    last_power, modes_set;
static Float material, shades[2], heights[2];
static Uint32 attr;
static NJS_POINT3 ripple_at, wake_at, wake_x;
static Float wake_shade;

int column_count(void)
{
    return columns;
}

void column_count_add(void)
{
    columns++;
}

void column_count_remove(void)
{
    columns--;
}

int wake_count(void)
{
    return wakes;
}

void wake_count_add(void)
{
    wakes++;
}

void wake_count_remove(void)
{
    wakes--;
}

int get_character(void)
{
    return character;
}

int knuckles_get_activity(int player)
{
    CHECK_INT(player, 0);
    return activity;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_RESET);
    modes_set++;
}

void ripple_create(NJS_POINT3 *pos, NJS_VECTOR *growth, Float size)
{
    ripple_at = *pos;
    CHECK_FLOAT(growth->x, 0.1F);
    CHECK_FLOAT(growth->z, 3.0F);
    CHECK_FLOAT(size, 1.0F);
    ripples++;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, 0x177);
    CHECK_INT(id, 0);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_FLOAT(y, 20.0F);
    CHECK(x == x && z == z);
    CHECK_INT(updates, 30);
    plays++;
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(freq, 30);
    CHECK_INT(time, 1);
    last_power = power;
    shakes++;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(a, 0.0F);
    CHECK_FLOAT(g, r);
    CHECK_FLOAT(b, r);
    material = r;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT((int)and_attr, 0);
    attr = or_attr;
}

void njDrawObject(NJS_OBJECT *object)
{
    if (object == &wake_object) {
        CHECK_INT((int)attr, (int)NJD_FLAG_IGNORE_LIGHT);
        wake_shade = material;
        wake_at = placed(0.0F, 0.0F, 0.0F);
        wake_x = placed(1.0F, 0.0F, 0.0F);
    } else {
        int part = object == &column_upper_object;

        CHECK_PTR(object, column_objects[part]);
        shades[part] = material;
        heights[part] = placed(0.0F, 1.0F, 0.0F).y - 20.0F;
    }
    draws++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&touch, 0, sizeof touch);
    player_work[0] = &hero;
    character = CHARACTER_SONIC;
    activity = columns = wakes = draws = ripples = plays = shakes = last_power =
        modes_set = 0;
    frame_step = 0;
}

static void create(void)
{
    static NJS_POINT3 pos = {10.0F, 99.0F, 30.0F};
    static NJS_VECTOR speed = {1.0F, 0.0F, -2.0F};

    begin();
    column_create(&pos, &speed);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- columns ------------------------------------------------------------ */

TEST(only_five_columns_stand)
{
    NJS_POINT3 pos = {10.0F, 99.0F, 30.0F};

    create();
    CHECK_AT(CHILD(0)->pos, 10.0F, 20.0F, 30.0F);
    CHECK_INT(children[0].collision.kind, COLLISION_ENEMY);
    CHECK_INT(children[0].collision.flags & COLLISION_TARGET, 0);
    columns = 4;
    column_create(&pos, NULL);
    CHECK_INT(made, 2);
    columns = 5;
    column_create(&pos, NULL);
    CHECK_INT(made, 2);
    columns = 0;
    no_memory = TRUE;
    column_create(&pos, NULL);
    CHECK_INT(killed, 1);
    no_tasks = TRUE;
    column_create(&pos, NULL);
    CHECK_INT(killed, 1);
}

TEST(its_parts_rise_and_sink_in_turn)
{
    create();
    step(1);
    CHECK_INT(columns, 1);
    CHECK_INT(plays, 1);
    CHECK_INT(shakes, 1);
    CHECK_INT(last_power, 3);
    CHECK_AT(CHILD(0)->pos, 11.0F, 20.0F, 28.0F);
    CHECK_NEAR(PART(0).height, 0.1F, 1e-5F);
    CHECK_FLOAT(PART(1).height, 0.0F);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(shades[0], -0.5F);
    CHECK_NEAR(heights[0], 0.1F, 1e-4F);
    step(4);
    CHECK_NEAR(children[0].shapes[0].center.y, 20.0F, 1e-3F);
    CHECK_NEAR(children[0].shapes[0].size_y, 20.0F, 1e-3F);
    step(5);
    CHECK_FLOAT(PART(0).height, 1.0F);
    CHECK_INT(PART(0).mode, PART_SINK_BACK);
    CHECK_FLOAT(PART(1).height, 0.0F);
    step(10);
    CHECK_NEAR(PART(0).height, 0.5F, 1e-4F);
    CHECK_FLOAT(PART(1).height, 1.0F);
    CHECK_NEAR(shades[0], -0.75F, 1e-4F);
    CHECK_FLOAT(shades[1], -0.5F);
    CHECK_FLOAT(material, 0.0F);
    CHECK_INT(ripples, 0);
    step(11);
    CHECK_INT(PART(0).mode, PART_DONE);
    CHECK_INT(ripples, 1);
    CHECK_INT(killed, 0);
    step(10);
    CHECK_INT(PART(1).mode, PART_DONE);
    CHECK_INT(ripples, 2);
    while (killed == 0) {
        step(1);
    }
    CHECK_INT(columns, 0);
    CHECK_INT(ripples, 2);
    children[0].task.destructor(&children[0].task);
}

TEST(a_column_draws_once_a_frame)
{
    create();
    frame_step = 1;
    step(3);
    CHECK_INT(draws, 0);
    CHECK_INT(registered, 3);
}

TEST(it_brings_flyers_down)
{
    static const struct {
        int character, activity, flying, kind;
        Bool down;
    } cases[] = {
        {CHARACTER_TAILS, 0, TAILS_FLYING, COLLISION_PLAYER, TRUE},
        {CHARACTER_TAILS, 0, 0, COLLISION_PLAYER, FALSE},
        {CHARACTER_TAILS, 0, TAILS_FLYING, COLLISION_ATTACK, FALSE},
        {CHARACTER_KNUCKLES, KNUCKLES_GLIDING, 0, COLLISION_PLAYER, TRUE},
        {CHARACTER_KNUCKLES, 0, 0, COLLISION_PLAYER, FALSE},
        {CHARACTER_SONIC, KNUCKLES_GLIDING, 1, COLLISION_PLAYER, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        create();
        step(1);
        character = cases[i].character;
        activity = cases[i].activity;
        TAILS_STATE(&hero) = (Sint8)cases[i].flying;
        touch.kind = (Uint16)cases[i].kind;
        children[0].shapes[0].hit = &touch;
        step(1);
        CHECK_INT(shakes, 1); /* no hit without the flag */
        children[0].collision.flags |= COLLISION_HIT;
        step(1);
        CHECK_INT(shakes, 1 + cases[i].down);
        CHECK_INT(last_power, cases[i].down ? 11 : 3);
        CHECK_INT((TAILS_FLAGS(&hero) & TAILS_STOP_FLYING) != 0,
                  cases[i].down && character == CHARACTER_TAILS);
        CHECK_INT(modes_set, cases[i].down && character == CHARACTER_KNUCKLES);
        children[0].shapes[0].hit = NULL;
        step(1);
        CHECK_INT(shakes, 1 + cases[i].down);
    }
}

/* ---- wakes -------------------------------------------------------------- */

TEST(a_wake_spreads_and_fades)
{
    NJS_POINT3 pos = {10.0F, 99.0F, 30.0F};
    struct angles ang = {0, 0x4000, 0};
    int count = 0;

    begin();
    wake_create(&pos, &ang);
    step(1);
    CHECK_INT(wakes, 1);
    step(39);
    CHECK_AT(wake_at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(wake_x, 8.0F, 20.0F, 30.0F); /* 2 wide, half a turn round */
    CHECK_NEAR(wake_shade, 0.6F, 1e-3F);
    CHECK_FLOAT(material, 0.0F);
    CHILD(0)->ang.y = 0;
    children[0].task.draw(&children[0].task);
    CHECK_AT(wake_x, 10.0F, 20.0F, 32.0F);
    frame_step = 1;
    draws = 0;
    while (killed == 0) {
        step(1);
        count++;
    }
    CHECK_INT(draws, 0);
    CHECK_NEAR((Float)count, 160.0F, 1.0F);
    CHECK_INT(wakes, 0);
    children[0].task.destructor(&children[0].task);
}

TEST(only_twenty_one_wakes_spread)
{
    NJS_POINT3 pos = {0};
    struct angles ang = {0};

    begin();
    wakes = 20;
    wake_create(&pos, &ang);
    CHECK_INT(made, 1);
    wakes = 21;
    wake_create(&pos, &ang);
    CHECK_INT(made, 1);
    wakes = 0;
    no_tasks = TRUE;
    wake_create(&pos, &ang);
    CHECK_INT(made, 1);
}
