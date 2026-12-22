/* src/stage/scene_changer.c: a box that leads to another stage or act */
#include <stdio.h>
#include <string.h>

#include "check.h"

#include "stage/scene_changer.c"

#include "fakes/xmtrx.h"

static char notes[512];
static struct task self;
static struct task_work work;
static struct task_work player;
static struct collision_work record;
static struct collision_shape shape;
static Bool editing;
static Bool leaving;
static Bool pads_on;
static struct task *killed;
static struct collision_work *registered;
static int here;
static NJS_POINT3 drawn_at;
static NJS_POINT3 drawn_corner;

#define NOTE(...)                                                              \
    do {                                                                       \
        size_t length_ = strlen(notes);                                        \
        snprintf(notes + length_, sizeof(notes) - length_, __VA_ARGS__);       \
    } while (0)

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &self);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, &self);
    return leaving;
}

Bool pad_is_enabled(void)
{
    return pads_on;
}

void task_kill(struct task *task)
{
    killed = task;
}

void collision_register(struct task_work *by)
{
    registered = by->collision;
}

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    NOTE("collision:%d:%d:%d ", kind, unused, count);
    shape = *shapes;
    record.shapes = &shape;
    task->work->collision = &record;
}

void stage_set_entrance(Sint8 entrance)
{
    NOTE("entrance:%d ", entrance);
}

Uint16 stage_get_stage_act(void)
{
    return here;
}

void stage_end(Sint16 end)
{
    NOTE("end:%d ", end);
}

void stage_set_next_stage_act(Uint8 stage, Uint8 act)
{
    NOTE("next:%d:%d ", stage, act);
}

void stream_destroy(void)
{
    NOTE("nostream ");
}

void world_change_act(Sint16 by)
{
    NOTE("world:%d ", by);
}

void placement_change_act(Sint16 by)
{
    NOTE("placements:%d ", by);
}

void camera_change_act(Sint16 by)
{
    NOTE("camera:%d ", by);
}

void stage_change_act(Sint16 by)
{
    NOTE("stage:%d ", by);
}

void stage_place_player(struct task_work *placed)
{
    CHECK_PTR(placed, &player);
    NOTE("place ");
}

void njPrintC(Int loc, const char *text)
{
    NOTE("%d,%d:%s ", (int)(loc >> 16), (int)(loc & 0xffff), text);
}

void debug_print_stage_name(Int loc, Sint16 stage_act)
{
    NOTE("%d,%d:name:%x ", (int)(loc >> 16), (int)(loc & 0xffff),
         (unsigned)(Uint16)stage_act);
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    NOTE("material:%.1f:%.1f:%.1f:%.1f ", a, r, g, b);
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 center = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 corner = {1.0F, 1.0F, 1.0F};

    CHECK_PTR(object, &marker_box_object);
    njCalcPoint(NULL, &center, &drawn_at);
    njCalcPoint(NULL, &corner, &drawn_corner);
    NOTE("box ");
}

static void setup(void)
{
    self.work = &work;
    player_work[0] = &player;
    pads_on = TRUE;
    here = STAGE_ACT(STAGE_MYSTIC_RUINS, 2);
}

TEST(another_stage_ends_the_act_as_a_clear)
{
    setup();
    scene_changer_go(STAGE_ACT(STAGE_STATION_SQUARE, 0x35));
    CHECK_STR(notes, "entrance:3 end:1 next:26:5 ");
}

TEST(the_same_stage_changes_act_in_place)
{
    setup();
    scene_changer_go(STAGE_ACT(STAGE_MYSTIC_RUINS, 0x10));
    CHECK_STR(notes, "entrance:1 nostream world:-2 placements:-2 camera:-2 "
                     "stage:-2 place ");
}

TEST(an_entrance_fills_four_bits)
{
    setup();
    here = STAGE_ACT(STAGE_MYSTIC_RUINS, 0);
    scene_changer_go(STAGE_ACT(STAGE_MYSTIC_RUINS, 0xff));
    CHECK_STR(notes, "entrance:15 nostream world:15 placements:15 camera:15 "
                     "stage:15 place ");
}

/* a scale of s makes a box of s + 1 by 5 each way, stood on its place */
TEST(a_box_takes_its_scale)
{
    setup();
    work.scl.x = 1.0F;
    work.scl.y = 2.0F;
    work.scl.z = 3.0F;
    work.pos.y = 100.0F;
    scene_changer_init(&self);
    CHECK_INT(shape.flags & 0xf, SHAPE_RECTANGLE);
    CHECK_FLOAT(shape.radius, 10.0F);
    CHECK_FLOAT(shape.size_y, 15.0F);
    CHECK_FLOAT(shape.size_z, 20.0F);
    CHECK_FLOAT(work.pos.y, 115.0F);
    CHECK_FLOAT(record.radius, 725.0F);
    CHECK_FLOAT(scene_changer_shape.radius, 5.0F);
    CHECK(self.step == scene_changer_step);
    CHECK(self.destructor == scene_changer_destroy);
    CHECK_STR(notes, "collision:6:1:1 ");
    self.destructor(&self);
}

TEST(the_editor_leaves_the_box_as_placed)
{
    setup();
    editing = TRUE;
    work.scl.x = 1.0F;
    work.pos.y = 100.0F;
    scene_changer_init(&self);
    CHECK_STR(notes, "");
    CHECK_FLOAT(work.pos.y, 100.0F);
    CHECK_FLOAT(work.scl.x, 1.0F);
    CHECK(self.step == scene_changer_step);
}

TEST(a_touch_goes_to_the_boxs_place)
{
    setup();
    work.ang.z = STAGE_ACT(STAGE_PAST, 0x12);
    scene_changer_init(&self);
    notes[0] = 0;
    self.step(&self);
    CHECK_STR(notes, "");
    CHECK_PTR(registered, &record);
    CHECK_PTR(killed, NULL);

    registered = NULL;
    record.flags = COLLISION_HIT;
    self.step(&self);
    CHECK_STR(notes, "entrance:1 end:1 next:34:2 ");
    CHECK_PTR(killed, &self);
    CHECK_PTR(registered, NULL);
}

TEST(no_touch_counts_while_the_pads_are_off)
{
    setup();
    scene_changer_init(&self);
    notes[0] = 0;
    record.flags = COLLISION_HIT;
    pads_on = FALSE;
    self.step(&self);
    CHECK_STR(notes, "");
    CHECK_PTR(killed, NULL);
    CHECK_PTR(registered, &record);
}

TEST(a_box_out_of_range_does_nothing)
{
    setup();
    scene_changer_init(&self);
    notes[0] = 0;
    record.flags = COLLISION_HIT;
    leaving = TRUE;
    self.step(&self);
    CHECK_STR(notes, "");
    CHECK_PTR(killed, NULL);
    CHECK_PTR(registered, NULL);
}

TEST(the_editor_shows_the_box_and_its_place)
{
    static NJS_MATRIX stack[8];

    setup();
    njInitMatrix(stack, 8, 0);
    editing = TRUE;
    work.pos.x = 10.0F;
    work.pos.y = 20.0F;
    work.pos.z = 30.0F;
    work.scl.x = 1.0F;
    work.scl.y = 2.0F;
    work.scl.z = 3.0F;
    work.ang.y = 0x4000;
    work.ang.z = STAGE_ACT(STAGE_PAST, 0x12);
    scene_changer_init(&self);
    self.step(&self);
    CHECK(strstr(notes, "17,22:name:2212 ") != NULL);
    CHECK(strstr(notes, "-> ROTATION Y") != NULL);
    CHECK(strstr(notes, "-> STAGE & ENTRANCE & ACT") != NULL);
    CHECK(strstr(notes, "-> SCALE Z material") == NULL);
    CHECK(strstr(notes, "material:0.1:1.0:0.8:0.2 box "
                        "material:0.0:0.0:0.0:0.0 ") != NULL);
    CHECK_NEAR(drawn_at.x, 10.0F, 0.001F);
    CHECK_NEAR(drawn_at.y, 35.0F, 0.001F);
    CHECK_NEAR(drawn_at.z, 30.0F, 0.001F);
    /* x turns to -z, and z to x */
    CHECK_NEAR(drawn_corner.x, 14.0F, 0.01F);
    CHECK_NEAR(drawn_corner.y, 38.0F, 0.01F);
    CHECK_NEAR(drawn_corner.z, 28.0F, 0.01F);
    /* the matrix is as it was */
    njCalcPoint(NULL, &work.pos, &drawn_at);
    CHECK_NEAR(drawn_at.x, 10.0F, 0.001F);
    CHECK_INT(_stack_size_, 1);
}
