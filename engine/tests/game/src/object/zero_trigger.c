/* src/object/zero_trigger.c: the boxes that rule Zero's comings and
 * goings */
#include "check.h"

#include "object/zero_trigger.c"

#include "src/object/objects.h"

static Bool zero_there = TRUE;
static NJS_POINT3 zero_at;
static Bool obeys = TRUE;
static struct zero_start start;
static NJS_VECTOR pushed;
static NJS_ARGB color;
static NJS_ARGB color_at_draw;
static int lines;

Bool zero_get_pos(NJS_POINT3 *pos)
{
    *pos = zero_at;
    return zero_there;
}

Bool zero_kill(void)
{
    say("zero kill;");
    return obeys;
}

Bool zero_leave(void)
{
    say("zero leave;");
    return obeys;
}

Bool zero_appear(struct zero_start *how)
{
    say("zero appear;");
    start.how = how->how;
    start.pos = how->pos;
    return obeys;
}

void zero_blind(void)
{
    say("zero blind;");
}

void zero_push(NJS_VECTOR *push)
{
    say("zero push;");
    pushed = *push;
}

Bool amy_call_hidden(void)
{
    say("hidden;");
    return TRUE;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    color.a = a;
    color.r = r;
    color.g = g;
    color.b = b;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    CHECK_PTR(object, &marker_box_object);
    note_draw(object);
    color_at_draw = color;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &zero_trigger_line);
    CHECK_INT(n, 1);
    CHECK_INT(attr, 0);
    lines++;
}

/* a box of a type, twice the marker's size, at 10, 20, 30. Amy stands with
 * her middle at its own */
static void begin(int type)
{
    world_begin();
    WORK->ang.x = type;
    place(&WORK->scl, 2.0F, 2.0F, 2.0F);
    place(&PLAYER(0)->pos, 10.0F, 15.0F, 30.0F);
    zero_at = WORK->pos;
    SELF->step = zero_trigger_step;
}

static void step(void)
{
    world_log[0] = 0;
    SELF->step(SELF);
}

TEST(settings_are_held_to_their_ranges)
{
    begin(0x1206);
    WORK->ang.z = 0x432f;
    place(&WORK->scl, 0.5F, 0.0F, -3.0F);
    zero_trigger_take_settings(WORK);
    CHECK_VEC(WORK->scl, 1.0F, 1.0F, 1.0F, 0.0F);
    CHECK_INT(TYPE(WORK), TRIGGER_NO_ENTRY);
    CHECK_INT(WORK->ang.z, 0x4320);
    place(&WORK->scl, 41.0F, 50.0F, 60.0F);
    WORK->ang.x = 7;
    zero_trigger_take_settings(WORK);
    CHECK_VEC(WORK->scl, 40.0F, 40.0F, 40.0F, 0.0F);
    CHECK_INT(TYPE(WORK), TRIGGER_BAD);
    place(&WORK->scl, 1.5F, 20.0F, 39.0F);
    WORK->ang.x = 0xff;
    zero_trigger_take_settings(WORK);
    CHECK_VEC(WORK->scl, 1.5F, 20.0F, 39.0F, 0.0F);
    CHECK_INT(TYPE(WORK), TRIGGER_BAD);
}

TEST(each_type_does_its_own)
{
    static const char *const does[8] = {
        "zero kill;", "zero leave;", "zero appear;", "zero blind;hidden;",
        "zero kill;", "zero leave;", "zero push;",   ""};
    int type;

    for (type = 0; type < 8; type++) {
        begin(type);
        step();
        CHECK_STR(world_log, does[type]);
        /* the types that end their work wait to leave range */
        CHECK(SELF->step ==
              ((type <= TRIGGER_APPEAR || type == TRIGGER_ZERO_KILL ||
                type == TRIGGER_ZERO_OUT)
                   ? zero_trigger_done
                   : zero_trigger_step));
    }
    begin(TRIGGER_KILL);
    step();
    leave_asks = 0;
    step();
    CHECK_LOG("");
    CHECK_INT(leave_asks, 1);
}

TEST(a_type_zero_does_not_obey_tries_again)
{
    int type;

    obeys = FALSE;
    for (type = 0; type < 6; type++) {
        begin(type);
        step();
        CHECK(world_log[0] != 0);
        CHECK(SELF->step == zero_trigger_step);
    }
}

TEST(a_box_reaches_past_its_sides_for_amy)
{
    static const NJS_POINT3 ways[6] = {{1.0F, 0.0F, 0.0F}, {-1.0F, 0.0F, 0.0F},
                                       {0.0F, 1.0F, 0.0F}, {0.0F, -1.0F, 0.0F},
                                       {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, -1.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(TRIGGER_BLIND);
        PLAYER(0)->pos.x += ways[i].x * 13.5F;
        PLAYER(0)->pos.y += ways[i].y * 13.5F;
        PLAYER(0)->pos.z += ways[i].z * 13.5F;
        step();
        CHECK_LOG("zero blind;hidden;");
        PLAYER(0)->pos.x += ways[i].x * 0.1F;
        PLAYER(0)->pos.y += ways[i].y * 0.1F;
        PLAYER(0)->pos.z += ways[i].z * 0.1F;
        step();
        CHECK_LOG("");
    }
}

TEST(a_box_reaches_twice_as_far_past_for_zero)
{
    begin(TRIGGER_ZERO_KILL);
    zero_at.x += 17.2F;
    step();
    CHECK_LOG("");
    zero_at.x -= 0.2F;
    step();
    CHECK_LOG("zero kill;");
    begin(TRIGGER_ZERO_OUT);
    zero_there = FALSE;
    step();
    CHECK_LOG("");
}

static Float just_after(Float value)
{
    return nextafterf(value, 1.0e9F);
}

/* the reach holds its edge, and past it is nothing */
TEST(a_box_reaches_to_its_very_edge)
{
    static const Float edge = (2.0F * HALF_BOX) + ZERO_REACH;
    int i;

    for (i = 0; i < 6; i++) {
        Float at = i < 3 ? edge : just_after(edge);

        begin(TRIGGER_ZERO_KILL);
        place(&WORK->pos, 0.0F, 0.0F, 0.0F);
        place(&zero_at, i % 3 == 0 ? at : 0.0F, i % 3 == 1 ? at : 0.0F,
              i % 3 == 2 ? at : 0.0F);
        step();
        CHECK_LOG("%s", i < 3 ? "zero kill;" : "");
    }
}

TEST(a_turned_box_is_measured_turned)
{
    begin(TRIGGER_BLIND);
    WORK->ang.y = 0x4000;
    place(&WORK->scl, 4.0F, 1.0F, 1.0F);
    PLAYER(0)->pos.z += 20.0F;
    step();
    CHECK_LOG("zero blind;hidden;");
    PLAYER(0)->pos.z -= 20.0F;
    PLAYER(0)->pos.x += 20.0F;
    step();
    CHECK_LOG("");
}

TEST(zero_is_pushed_out_the_nearest_side)
{
    static const struct {
        NJS_POINT3 at;
        NJS_VECTOR push;
    } sides[] = {
        {{15.0F, 1.0F, 2.0F}, {2.1F, 0.0F, 0.0F}},
        {{-15.0F, 1.0F, 2.0F}, {-2.1F, 0.0F, 0.0F}},
        {{1.0F, 15.0F, 2.0F}, {0.0F, 2.1F, 0.0F}},
        {{1.0F, -15.0F, 2.0F}, {0.0F, -2.1F, 0.0F}},
        {{1.0F, 2.0F, 15.0F}, {0.0F, 0.0F, 2.1F}},
        {{1.0F, 2.0F, -15.0F}, {0.0F, 0.0F, -2.1F}},
        /* as near two sides, it goes up or down */
        {{15.0F, 1.0F, 15.0F}, {0.0F, 16.1F, 0.0F}},
        {{15.0F, 15.0F, 1.0F}, {0.0F, 2.1F, 0.0F}},
        {{1.0F, 15.0F, 15.0F}, {0.0F, 2.1F, 0.0F}},
        /* and from the middle, down */
        {{0.0F, 0.0F, 0.0F}, {0.0F, -17.1F, 0.0F}},
    };
    int i;

    for (i = 0; i < 10; i++) {
        begin(TRIGGER_NO_ENTRY);
        zero_at.x += sides[i].at.x;
        zero_at.y += sides[i].at.y;
        zero_at.z += sides[i].at.z;
        step();
        CHECK_LOG("zero push;");
        CHECK_VEC(pushed, sides[i].push.x, sides[i].push.y, sides[i].push.z,
                  1e-4F);
    }
}

TEST(a_turned_boxs_push_turns_too)
{
    begin(TRIGGER_NO_ENTRY);
    WORK->ang.y = 0x4000;
    zero_at.z -= 15.0F;
    step();
    CHECK_VEC(pushed, 0.0F, 0.0F, -2.1F, 1e-4F);
    WORK->ang.y = 0x2000;
    zero_at = WORK->pos;
    zero_at.x += 10.0F;
    zero_at.z -= 10.0F;
    step();
    /* 14.14 out along the box's x: 2.96 of push, half turned */
    CHECK_VEC(pushed, 2.0915F, 0.0F, -2.0915F, 1e-3F);
    zero_at.z += 20.0F; /* and as far along its z */
    step();
    CHECK_VEC(pushed, 2.0915F, 0.0F, 2.0915F, 1e-3F);
}

TEST(a_push_measures_each_side_by_its_scale)
{
    begin(TRIGGER_NO_ENTRY);
    place(&WORK->scl, 4.0F, 3.0F, 1.0F);
    zero_at.x += 14.0F;
    step();
    CHECK_VEC(pushed, 0.0F, 0.0F, -12.1F, 1e-4F);
    place(&WORK->scl, 4.0F, 1.0F, 3.0F);
    step();
    CHECK_VEC(pushed, 0.0F, -12.1F, 0.0F, 1e-4F);
    place(&WORK->scl, 1.0F, 4.0F, 3.0F);
    zero_at.x -= 13.0F;
    step();
    CHECK_VEC(pushed, 11.1F, 0.0F, 0.0F, 1e-4F);
}

TEST(zero_comes_in_above_amy)
{
    begin(TRIGGER_APPEAR);
    WORK->ang.z = 0xf;
    step();
    CHECK_INT(start.how, ZERO_STAND);
    CHECK_VEC(start.pos, 10.0F, 65.0F, 30.0F, 0.0F);
}

TEST(or_zero_comes_in_at_the_boxs_offset)
{
    begin(TRIGGER_APPEAR);
    WORK->ang.z = 0x4320;
    step();
    CHECK_VEC(start.pos, 10.0F, 40.0F, 60.0F, 1e-3F);
    begin(TRIGGER_APPEAR);
    WORK->ang.z = 0x0f0f;
    step();
    CHECK_VEC(start.pos, 160.0F, 20.0F, 30.0F, 1e-3F);
}

TEST(out_of_range_or_with_no_player_nothing_happens)
{
    begin(TRIGGER_KILL);
    leaves = TRUE;
    step();
    CHECK_LOG("");
    player_work[0] = NULL;
    step();
    CHECK_LOG("placement kill;");
}

/* the start runs the box's step, then sets it. so a box that does its work
 * at once goes on as if it had not */
TEST(a_box_set_off_as_it_starts_is_not_done)
{
    begin(TRIGGER_KILL);
    SELF->step = zero_trigger_start;
    zero_trigger_start(SELF);
    CHECK_LOG("zero kill;");
    CHECK(SELF->step == zero_trigger_step);
    step();
    CHECK_LOG("zero kill;");
    CHECK(SELF->step == zero_trigger_done);
}

TEST(the_editor_draws_and_labels_the_box)
{
    static const int columns[8] = {8, 17, 25, 17, 17, 17, 17, 17};

    begin(TRIGGER_KILL);
    edit_mode = TRUE;
    editing = TRUE;
    step();
    CHECK_INT(draws, 1);
    CHECK_INT(WORK->tick, 2);
    CHECK_LOG("print 8 <          >;print 16 -> TYPE ;print 16 (A>E_KILL);"
              "print 17 -> ROT Y;print 18 ->      ;print 19 -> SCL X;"
              "print 20 -> SCL Y;print 21 -> SCL Z;");
    WORK->tick = 0xe;
    WORK->ang.x = TRIGGER_APPEAR;
    step();
    CHECK_LOG("print 8 <EROB COLLI>;print 16 -> TYPE ;print 16 (A>E_APPER);"
              "print 17 -> ROT Y;print 18 -> OFFSET(0xAFH0);"
              "print 19 -> SCL X;print 20 -> SCL Y;print 21 -> SCL Z;");
    CHECK_INT(prints, 16);
    CHECK_MEM(print_columns, columns, sizeof columns);
    CHECK_MEM(print_columns + 8, columns, sizeof columns);
    WORK->ang.x = 99;
    step();
    CHECK(strstr(world_log, "!!! BAD !!!") != NULL);
    editing = FALSE;
    step();
    CHECK_LOG("");
    frame_step = 1;
    editing = TRUE;
    draws = 0;
    WORK->tick = 0;
    step();
    CHECK_LOG("");
    CHECK_INT(draws, 0);
    CHECK_INT(WORK->tick, 0);
}

TEST(a_box_draws_who_sets_it_off_then_what_it_does)
{
    static const Float who[2][3] = {{1.0F, 0.6F, 0.6F}, {0.0F, 1.0F, 0.0F}};
    static const Float does[8][3] = {{1.0F, 0.0F, 0.0F}, {1.0F, 1.0F, 0.0F},
                                     {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 0.0F},
                                     {1.0F, 0.0F, 0.0F}, {1.0F, 1.0F, 0.0F},
                                     {1.0F, 0.5F, 0.0F}, {0.0F, 0.0F, 0.0F}};
    int type;

    for (type = 0; type < 7; type++) {
        const Float *first = who[type > TRIGGER_BLIND];

        begin(type);
        zero_trigger_take_settings(WORK);
        WORK->tick = 6;
        zero_trigger_draw(SELF);
        CHECK_FLOAT(color_at_draw.a, 0.01F);
        CHECK_FLOAT(color_at_draw.r, first[0]);
        CHECK_FLOAT(color_at_draw.g, first[1]);
        CHECK_FLOAT(color_at_draw.b, first[2]);
        zero_trigger_draw(SELF);
        CHECK_FLOAT(color_at_draw.r, does[type][0]);
        CHECK_FLOAT(color_at_draw.g, does[type][1]);
        CHECK_FLOAT(color_at_draw.b, does[type][2]);
        WORK->tick = 15;
        zero_trigger_draw(SELF);
        CHECK_FLOAT(color_at_draw.r, does[type][0]);
        CHECK_FLOAT(color.a, 0.0F);
    }
    begin(TRIGGER_BAD);
    zero_trigger_take_settings(WORK);
    zero_trigger_draw(SELF);
    CHECK_FLOAT(color_at_draw.g, 0.0F);
}

TEST(a_box_draws_turned_and_scaled)
{
    begin(TRIGGER_KILL);
    WORK->ang.y = 0x4000;
    place(&WORK->scl, 2.0F, 3.0F, 4.0F);
    zero_trigger_draw(SELF);
    CHECK_INT(draws, 1);
    CHECK_INT(lines, 0);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 3.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, 4.0F, 0.0F, 0.0F, 1e-4F);
    CHECK_POPPED();
}

TEST(an_offset_draws_a_line_and_a_small_box)
{
    begin(TRIGGER_APPEAR);
    zero_trigger_take_settings(WORK);
    zero_trigger_draw(SELF);
    CHECK_INT(draws, 1);
    WORK->ang.z = 0x4320;
    draws = 0;
    zero_trigger_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_INT(lines, 1);
    CHECK_VEC(zero_trigger_line_points[0], 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(zero_trigger_line_points[1], 10.0F, 40.0F, 60.0F, 1e-3F);
    CHECK_VEC(drawn[1].at, 10.0F, 40.0F, 60.0F, 1e-3F);
    CHECK_VEC(drawn[1].x, 0.3F, 0.0F, 0.0F, 1e-4F);
    WORK->ang.z = 0x0200;
    zero_trigger_draw(SELF);
    CHECK_VEC(zero_trigger_line_points[1], 30.0F, 20.0F, 30.0F, 1e-3F);
    CHECK_POPPED();
}
