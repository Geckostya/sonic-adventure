/* src/object/knuckles_trigger.c: Knuckles' item trigger boxes, which do
 * nothing in the game */
#include "check.h"

#include "object/knuckles_trigger.c"

#include "src/object/objects.h"

static NJS_ARGB color, color_at_draw;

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

static void begin(int type)
{
    world_begin();
    WORK->ang.x = type;
    place(&WORK->scl, 2.0F, 3.0F, 4.0F);
}

TEST(settings_are_held_to_their_ranges)
{
    begin(0x101);
    place(&WORK->scl, 0.5F, 0.0F, -3.0F);
    knuckles_trigger_take_settings(WORK);
    CHECK_VEC(WORK->scl, 1.0F, 1.0F, 1.0F, 0.0F);
    CHECK_INT(TYPE(WORK), TRIGGER_RINGSPR);
    CHECK_INT(VARS(WORK)->one_shot, 1);
    WORK->ang.x = 0x5002;
    place(&WORK->scl, 41.0F, 50.0F, 60.0F);
    knuckles_trigger_take_settings(WORK);
    CHECK_VEC(WORK->scl, 40.0F, 40.0F, 40.0F, 0.0F);
    CHECK_INT(TYPE(WORK), TRIGGER_BAD);
    CHECK_INT(VARS(WORK)->one_shot, 0);
    WORK->ang.x = 0xf00;
    place(&WORK->scl, 1.5F, 20.0F, 39.0F);
    knuckles_trigger_take_settings(WORK);
    CHECK_VEC(WORK->scl, 1.5F, 20.0F, 39.0F, 0.0F);
    CHECK_INT(TYPE(WORK), TRIGGER_NOITEM);
    CHECK_INT(VARS(WORK)->one_shot, 1);
    WORK->ang.x = 0x200;
    knuckles_trigger_take_settings(WORK);
    CHECK_INT(VARS(WORK)->one_shot, 1);
    WORK->ang.x = 0xff;
    knuckles_trigger_take_settings(WORK);
    CHECK_INT(TYPE(WORK), TRIGGER_BAD);
}

TEST(in_the_game_it_only_waits_to_leave)
{
    begin(0);
    knuckles_trigger_start(SELF);
    CHECK(SELF->step == knuckles_trigger_step);
    CHECK_INT(leave_asks, 1);
    CHECK_INT(draws, 0);
    CHECK_LOG("");
    leaves = TRUE;
    SELF->step(SELF);
    CHECK_INT(leave_asks, 2);
    player_work[0] = NULL;
    SELF->step(SELF);
    CHECK_INT(leave_asks, 2);
    CHECK_LOG("placement kill;");
}

TEST(the_editor_draws_and_labels_it)
{
    static const int columns[9] = {8, 17, 25, 37, 17, 17, 17, 17, 17};

    begin(0x100);
    edit_mode = TRUE;
    editing = TRUE;
    player_work[0] = NULL;
    knuckles_trigger_start(SELF);
    CHECK_INT(draws, 1);
    CHECK_INT(WORK->tick, 2);
    CHECK_LOG("print 8 <             >;print 16 -> TYPE ;print 16 R_NOITEM;"
              "print 16 (ONE SHOT);print 17 -> ROT Y;print 18 ->      ;"
              "print 19 -> SCL X;print 20 -> SCL Y;print 21 -> SCL Z;");
    WORK->tick = 0xe;
    WORK->ang.x = 1;
    SELF->step(SELF);
    CHECK_LOG("print 8 <KN ITEM COLLI>;print 16 -> TYPE ;print 16 O_RINGSPR;"
              "print 16 (REGULAR);print 17 -> ROT Y;print 18 ->      ;"
              "print 19 -> SCL X;print 20 -> SCL Y;print 21 -> SCL Z;");
    CHECK_INT(prints, 18);
    CHECK_MEM(print_columns, columns, sizeof columns);
    CHECK_MEM(print_columns + 9, columns, sizeof columns);
    WORK->ang.x = 2;
    SELF->step(SELF);
    CHECK(strstr(world_log, "!!! BAD !!!") != NULL);
    world_log[0] = 0;
    editing = FALSE;
    SELF->step(SELF);
    CHECK_LOG("");
    editing = TRUE;
    frame_step = 1;
    draws = 0;
    SELF->step(SELF);
    CHECK_LOG("");
    CHECK_INT(draws, 0);
}

TEST(it_blinks_between_its_two_colors)
{
    static const Float colors[3][6] = {{1.0F, 0.6F, 0.6F, 1.0F, 0.0F, 0.0F},
                                       {1.0F, 0.6F, 0.6F, 1.0F, 1.0F, 0.0F},
                                       {0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F}};
    int type;

    for (type = 0; type < 3; type++) {
        begin(type);
        knuckles_trigger_take_settings(WORK);
        WORK->tick = 6;
        knuckles_trigger_draw(SELF);
        CHECK_FLOAT(color_at_draw.a, 0.01F);
        CHECK_FLOAT(color_at_draw.r, colors[type][0]);
        CHECK_FLOAT(color_at_draw.g, colors[type][1]);
        CHECK_FLOAT(color_at_draw.b, colors[type][2]);
        knuckles_trigger_draw(SELF);
        CHECK_FLOAT(color_at_draw.r, colors[type][3]);
        CHECK_FLOAT(color_at_draw.g, colors[type][4]);
        CHECK_FLOAT(color_at_draw.b, colors[type][5]);
        WORK->tick = 15;
        knuckles_trigger_draw(SELF);
        CHECK_FLOAT(color_at_draw.g, colors[type][4]);
        CHECK_FLOAT(color.a, 0.0F);
    }
}

TEST(it_draws_turned_and_scaled)
{
    begin(0);
    WORK->ang.y = 0x4000;
    knuckles_trigger_draw(SELF);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 3.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, 4.0F, 0.0F, 0.0F, 1e-4F);
    CHECK_POPPED();
}
