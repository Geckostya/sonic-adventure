/* src/chaos/chaos.c: what the Chaos fights share. track_points.c tests
 * chaos_track_points */
#include <stdlib.h>

#include "check.h"

#include "chaos/chaos.c"

#include "fakes/xmtrx.h"

struct chaos_form chaos_forms[CHAOS_FORMS];

static NJS_MATRIX stack[8];
static struct task task, source;
static struct task_work work, source_work, player;
static struct chaos chaos;
static int blocks, places;
static Bool full;
static NJS_MODEL puddle_model, blob_model;
static NJS_MATERIAL puddle_material, blob_material;

void *heap_alloc(int size)
{
    blocks++;
    return memset(malloc((size_t)size + 1), 0xff, (size_t)size + 1);
}

void heap_free(void *mem)
{
    blocks--;
    free(mem);
}

/* the short turn, as its contract has it */
Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

void stage_place_player(struct task_work *placed)
{
    CHECK_PTR(placed, &player);
    places++;
    placed->pos.x = 10.0F;
    placed->pos.z = 20.0F;
}

/* the ground slopes up along x and z from 100, by its slopes. ground_from is
 * the lowest height it is asked for from */
static NJS_POINT3 ground_at;
static Float ground_slope, ground_slope_z, ground_from;

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    ground_at.x = x;
    ground_at.y = y;
    ground_at.z = z;
    ground_from = y < ground_from ? y : ground_from;
    return 100.0F + (x * ground_slope) + (z * ground_slope_z);
}

static Uint16 made_flags;
static int made_level;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    if (full) {
        return NULL;
    }
    made_flags = flags;
    made_level = level;
    task.work = &work;
    task.step = step;
    return &task;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, &source);
    return task_create(flags, -1, step);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static void setup(void)
{
    memset(&work, 0, sizeof work);
    memset(&source_work, 0, sizeof source_work);
    memset(&player, 0, sizeof player);
    memset(&chaos, 0, sizeof chaos);
    source.work = &source_work;
    player_work[0] = &player;
    chaos_puddle.model = &puddle_model;
    chaos_blob.model = &blob_model;
    puddle_model.mats = &puddle_material;
    blob_model.mats = &blob_material;
    full = FALSE;
    blocks = places = 0;
    ground_slope = ground_slope_z = 0.0F;
    njInitMatrix(stack, 8, 0);
}

TEST(a_trees_nodes)
{
    NJS_OBJECT nodes[6], *list[8];
    int i;

    memset(nodes, 0, sizeof nodes);
    memset(list, 0xff, sizeof list);
    nodes[0].child = &nodes[1];
    nodes[1].child = &nodes[2];
    nodes[2].sibling = &nodes[3];
    nodes[3].child = &nodes[4];
    nodes[0].sibling = &nodes[5]; /* three up from 4 */
    CHECK_INT(chaos_list_nodes(nodes, list), 6);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(list[i], &nodes[i]);
    }
    CHECK_PTR(list[6], NULL);
    CHECK_INT(chaos_list_nodes(&nodes[5], list), 1);
    CHECK_PTR(list[1], NULL);
}

TEST(a_fights_setup)
{
    static const int textures[CHAOS_FORMS] = {2, 8, 8, 15, 0, 0};
    int form;

    for (form = 0; form < CHAOS_FORMS; form++) {
        setup();
        chaos_forms[form].hits = (Sint8)(form + 3);
        chaos_forms[form].start.x = 50.0F;
        chaos_forms[form].start.y = 60.0F;
        chaos_forms[form].start.z = 60.0F;
        chaos_travel = 5.0F;
        chaos.unk_3e = 1;
        chaos.colors[0].a = chaos.colors[0].r = 1.0F;
        chaos.colors[0].g = chaos.colors[0].b = 1.0F;
        camera_swing_done = 1;
        work.mode = 7;
        chaos_setup(&work, &chaos, form);
        CHECK_INT(chaos_current_form, form);
        CHECK_FLOAT(chaos_travel, 0.0F);
        CHECK_PTR(chaos_params, &chaos_forms[form]);
        CHECK_INT(chaos.unk_3e, 0);
        CHECK_INT(chaos.figures, 1);
        check_point(&chaos.scale, 1.4F, 1.4F, 1.4F);
        CHECK_FLOAT(chaos.health, (Float)(form + 3));
        CHECK_FLOAT(chaos.colors[0].a + chaos.colors[0].r, 0.0F);
        CHECK_FLOAT(chaos.colors[0].g + chaos.colors[0].b, 0.0F);
        CHECK_INT(boss_next_mode, 7);
        CHECK_INT(puddle_material.attr_texId, textures[form]);
        CHECK_INT(blob_material.attr_texId, textures[form]);
        check_point(&work.scl, 1.0F, 1.0F, 1.0F);
        CHECK_INT(camera_swing_done, 0);
        CHECK_INT(stub_calls("chaos_emerald_clear"), form + 1);
        CHECK_INT(places, form == CHAOS_4);
        if (form == CHAOS_4) {
            check_point(&work.pos, 50.0F, 60.0F, 60.0F);
            CHECK_NEAR((Float)player.ang.y, 8192.0F, 1.0F);
            CHECK_INT(work.ang.y, -player.ang.y);
        } else {
            check_point(&work.pos, 0.0F, 0.0F, 0.0F);
        }
    }
}

/* a puddle of points 5 out each 45 degrees, and one in the middle */
#define POINTS 9
static NJS_POINT3 points[POINTS], normals[POINTS];
static NJS_MODEL deformed;
static NJS_OBJECT puddle;

static void puddle_setup(void)
{
    int i;

    setup();
    memset(puddle_ground, 0, sizeof puddle_ground);
    puddle.model = &deformed;
    deformed.points = points;
    deformed.normals = normals;
    deformed.nbPoint = POINTS;
    for (i = 0; i < POINTS; i++) {
        points[i].x = i == 8 ? 0.0F : 5.0F * njCos(i * 0x2000);
        points[i].y = (Float)i;
        points[i].z = i == 8 ? 0.0F : 5.0F * njSin(i * 0x2000);
        normals[i].x = normals[i].z = 0.0F;
        normals[i].y = 1.0F;
    }
    for (i = 0; i < 8; i++) {
        puddle_rim[i] = (Sint16)i;
    }
    work.pos.x = 30.0F;
    work.pos.y = 100.0F;
    work.pos.z = 40.0F;
    chaos.puddle_mode = PUDDLE_MAKE;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_INT(chaos.puddle_mode, PUDDLE_FLOW);
    CHECK_INT(blocks, 1);
}

static void puddle_free(void)
{
    int i;

    memset(points, 0x41, sizeof points);
    chaos.puddle_mode = PUDDLE_FREE;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_INT(blocks, 0);
    check_point(&points[8], 0.0F, 8.0F, 0.0F);
    for (i = 0; i < 8; i++) {
        check_point(&points[i], 5.0F * njCos(i * 0x2000), (Float)i,
                    5.0F * njSin(i * 0x2000));
    }
}

TEST(a_puddle_keeps_its_points)
{
    int i;

    puddle_setup();
    for (i = 0; i < 8; i++) {
        CHECK_NEAR((Float)(puddle_points[i].ang & 0xffff), (Float)(i * 0x2000),
                   2.0F);
        CHECK_NEAR(puddle_points[i].weight, 1.0F, 0.001F);
        CHECK_FLOAT(puddle_points[i].pos.y, (Float)i);
    }
    CHECK_FLOAT(puddle_points[8].weight, 0.0F);
    for (i = 0; i < TRAIL_STEPS; i++) {
        check_point(&puddle_trail[i], 30.0F, 100.0F, 40.0F);
    }
    puddle_free();
}

/* the points behind the heading trail its last places: those square to it
 * by none, and the one straight behind by the whole 17 steps */
TEST(a_puddle_trails)
{
    int i;

    puddle_setup();
    work.ang.y = 0;
    for (i = 1; i <= 20; i++) {
        work.pos.x = 30.0F + (Float)i;
        chaos_puddle_deform(&work, &chaos, &puddle);
    }
    check_point(&points[0], 5.0F, points[0].y, 0.0F);
    CHECK_NEAR(points[1].x, 5.0F * 0.7071F, 0.01F);
    CHECK_NEAR(points[2].x, 0.0F, 1.01F); /* square, by a rounding */
    CHECK_NEAR(points[4].x, -5.0F - 17.0F, 0.01F);
    CHECK_NEAR(points[4].z, 0.0F, 0.01F);
    CHECK_NEAR(points[3].x, (-5.0F * 0.7071F) - 9.0F, 1.01F);
    CHECK_NEAR(points[5].x, (-5.0F * 0.7071F) - 9.0F, 1.01F);
    /* along z too, and the other way about */
    work.ang.y = 0x8000;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_NEAR(points[4].x, -5.0F, 0.01F);
    CHECK_NEAR(points[0].x, 5.0F - 16.0F, 0.01F);
    /* a reset puts the trail at the work */
    chaos.puddle_mode = PUDDLE_RESET;
    memset(points, 0x41, sizeof points);
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_INT(chaos.puddle_mode, PUDDLE_FLOW);
    for (i = 1; i < POINTS; i++) {
        CHECK_FLOAT(points[i].y, (Float)i);
    }
    check_point(&points[8], 0.0F, 8.0F, 0.0F);
    CHECK_NEAR(points[0].x, 5.0F, 0.01F);
    work.pos.z = 47.0F;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_NEAR(points[0].x, 5.0F, 0.01F);
    CHECK_NEAR(points[0].z, -7.0F, 0.01F);
    puddle_free();
}

/* the trail's steps lie 5 degrees apart, past a quarter turn off */
TEST(a_puddles_trail_by_the_angle)
{
    int i;

    puddle_setup();
    work.ang.y = 0;
    puddle_points[0].ang = 0x4000 + 100;
    puddle_points[4].ang = 0x4000 + 911;
    puddle_points[6].ang = -0x4000 - 911;
    for (i = 1; i <= 20; i++) {
        work.pos.x = 30.0F + (Float)i;
        points[8].x = points[8].y = points[8].z = 55.0F;
        chaos_puddle_deform(&work, &chaos, &puddle);
    }
    CHECK_NEAR(points[0].x, 5.0F, 0.01F);
    CHECK_NEAR(points[4].x, -5.0F - 1.0F, 0.01F);
    CHECK_NEAR(points[6].x, -1.0F, 0.01F);
    check_point(&points[8], 0.0F, 8.0F, 0.0F);
    puddle_free();
}

/* the rim eases to the ground by 0.1 a call, and the work to its lowest */
TEST(a_puddle_follows_the_ground)
{
    int i;

    puddle_setup();
    ground_slope = 0.05F; /* 101.25 to 101.75 under the rim */
    ground_from = 1000.0F;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_FLOAT(ground_from, 103.0F);
    CHECK_FLOAT(ground_at.y, 103.1F);
    CHECK_NEAR(work.pos.y, 100.1F, 0.001F);
    for (i = 0; i < 8; i++) {
        CHECK_NEAR(puddle_ground[i], 0.1F, 0.001F);
    }
    CHECK_NEAR(puddle_ground[8], 1.4F, 0.001F);
    for (i = 0; i < 40; i++) {
        chaos_puddle_deform(&work, &chaos, &puddle);
    }
    CHECK_NEAR(work.pos.y, 101.25F, 0.001F);
    CHECK_NEAR(puddle_ground[0], 0.5F, 0.001F);
    CHECK_NEAR(puddle_ground[4], 0.0F, 0.001F);
    CHECK_NEAR(puddle_ground[2], 0.25F, 0.01F);
    CHECK_NEAR(puddle_highest, 0.5F, 0.001F);
#ifdef SA_US
    /* the US release's puddle keeps its own heights over any ground */
    for (i = 0; i < POINTS; i++) {
        CHECK_NEAR(points[i].y, (Float)i, 0.001F);
    }
#else
    CHECK_NEAR(points[0].y, 0.5F, 0.01F);
    CHECK_NEAR(points[4].y, 4.0F, 0.01F);
    CHECK_NEAR(points[8].y, 8.25F, 0.01F);
    /* between two rim points, by its share of the way, and by its weight */
    puddle_points[1].ang = 0x1000;
    puddle_points[1].weight = 0.5F;
    normals[0].y = 0.01F; /* one that doesn't face up keeps its height */
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_NEAR(points[0].y, 0.0F, 0.001F);
    CHECK_NEAR(points[1].y,
               1.0F + (0.25F * (puddle_ground[0] + puddle_ground[1])) + 0.125F,
               0.01F);
    puddle_points[1].ang = 0x3000;
    puddle_points[1].weight = 1.0F;
    puddle_ground[1] = 10.0F;
    puddle_ground[2] = 20.0F;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_NEAR(points[1].y,
               1.0F + (0.5F * (puddle_ground[1] + puddle_ground[2])), 0.01F);
    puddle_points[1].ang = 0x2001; /* the least past the rim's point */
    puddle_ground[1] = 0.0F;
    puddle_ground[2] = 8192.0F;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_NEAR(points[1].y, 1.0F + puddle_ground[1] + 1.0F, 0.01F);
    for (i = 1; i < 3; i++) {
        puddle_ground[i] = 0.0F;
    }
#endif
    /* and down again as slowly */
    ground_slope = 0.0F;
    chaos_puddle_deform(&work, &chaos, &puddle);
    CHECK_NEAR(work.pos.y, 101.15F, 0.001F);
    CHECK_NEAR(puddle_ground[0], 0.4F, 0.001F);
    puddle_free();
}

TEST(a_puddle_follows_a_slope_along_z)
{
    int i;

    puddle_setup();
    ground_slope_z = 0.05F; /* 101.75 to 102.25 */
    for (i = 0; i < 40; i++) {
        chaos_puddle_deform(&work, &chaos, &puddle);
    }
    CHECK_NEAR(work.pos.y, 101.75F, 0.001F);
    CHECK_NEAR(puddle_ground[2], 0.5F, 0.001F);
    CHECK_NEAR(puddle_ground[6], 0.0F, 0.001F);
    puddle_free();
}

static NJS_COLOR line_color;
static NJS_VECTOR line_scale;

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    NJS_VECTOR one = {1.0F, 1.0F, 1.0F};
    int i;

    CHECK_INT(n, 3);
    CHECK_INT(p->num, 3);
    CHECK_PTR(p->p, chaos_axis_lines);
    CHECK_PTR(p->tex, NULL);
    for (i = 1; i < 6; i++) {
        CHECK(p->col[i].color == p->col[0].color);
    }
    line_color = p->col[0];
    njCalcVector(NULL, &one, &line_scale);
}

TEST(the_axes_draw)
{
    NJS_COLOR color;

    setup();
    color.color = 0x12345678;
    chaos_axis_color.color = 0x55667788;
    njPushMatrix(NULL);
    chaos_draw_axes(3.0F, &color);
    CHECK_INT(_stack_size_, 2);
    njPopMatrix(1);
    CHECK_INT(line_color.color, 0x12345678);
    check_point(&line_scale, 3.0F, 3.0F, 3.0F);
    chaos_draw_axes(1.0F, NULL);
    CHECK_INT(line_color.color, 0x55667788);
    CHECK_INT(_stack_size_, 1);
}

static void a_step(struct task *stepped)
{
}

TEST(tasks_at_a_tasks_place)
{
    NJS_POINT3 offset = {1.0F, 2.0F, 3.0F};

    setup();
    source_work.pos.x = 10.0F;
    CHECK_PTR(chaos_create_task(5, a_step, &source, NULL), &task);
    CHECK_INT(made_flags, TASK_WORK);
    CHECK_INT(made_level, 5);
    CHECK_PTR(task.step, a_step);
    check_point(&work.pos, 10.0F, 0.0F, 0.0F);
    check_point(&source_work.pos, 10.0F, 0.0F, 0.0F);
    /* the offset moves the source, not the task */
    chaos_create_task(5, a_step, &source, &offset);
    check_point(&work.pos, 10.0F, 0.0F, 0.0F);
    check_point(&source_work.pos, 11.0F, 2.0F, 3.0F);
    CHECK_PTR(chaos_create_child(9, a_step, &source, NULL), &task);
    CHECK_INT(made_flags, 9);
    check_point(&work.pos, 11.0F, 2.0F, 3.0F);
    chaos_create_child(9, a_step, &source, &offset);
    check_point(&work.pos, 11.0F, 2.0F, 3.0F);
    check_point(&source_work.pos, 12.0F, 4.0F, 6.0F);
    full = TRUE;
    CHECK_PTR(chaos_create_child(9, a_step, &source, &offset), NULL);
    CHECK_PTR(chaos_create_task(9, a_step, &source, &offset), NULL);
    check_point(&source_work.pos, 12.0F, 4.0F, 6.0F);
}

TEST(the_water_animates)
{
    NJS_TEXNAME textures[4];
    NJS_TEXLIST texlist;
    int i;

    setup();
    memset(textures, 0, sizeof textures);
    texlist.textures = textures;
    chaos.texlist = &texlist;
    puddle_texture = 3;
    for (i = 0; i < 6; i++) {
        chaos_surface_textures[i].texaddr = (Uint32)(100 + i);
    }
    for (i = 1; i <= 60; i++) {
        chaos_animate_surface(&chaos);
        CHECK_INT(textures[3].texaddr, 100 + ((i / 4) % 6));
        CHECK_INT(textures[2].texaddr, 0);
    }
}

static NJS_ARGB *material_set;
static Uint32 control, attr_and, attr_or;

void njControl3D(Uint32 flag)
{
    control = flag;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
    attr_and = and_attr;
    attr_or = or_attr;
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    material_set = color;
}

TEST(a_hit_chaos_blinks)
{
    NJS_OBJECT node;
    NJS_MODEL model;
    NJS_MATERIAL material;

    setup();
    chaos_record = &chaos;
    node.model = NULL;
    chaos_set_material(&node);
    node.model = &model;
    model.mats = &material;
    material.attrflags = 0xfffffffe;
    material_set = NULL;
    chaos_set_material(&node); /* not one that blinks */
    CHECK_PTR(material_set, NULL);
    CHECK_INT(chaos.flags, 0);
    material.attrflags = 1;
    chaos.steps = 1;
    chaos_set_material(&node);
    CHECK_PTR(material_set, NULL); /* no hit */
    CHECK_INT(chaos.flags, CHAOS_BLINKED);
    chaos.blink = 1;
    chaos_set_material(&node);
    CHECK_PTR(material_set, &chaos_blink_color);
    material_set = NULL;
    chaos.steps = 2;
    chaos_set_material(&node);
    chaos.steps = 3;
    chaos.blink = 2;
    chaos_set_material(&node);
    CHECK_PTR(material_set, NULL);
    chaos.flags = -1;
    material.attrflags = 0;
    chaos_set_material(&node); /* the next puts the color back */
    CHECK_PTR(material_set, &chaos.colors[0]);
    CHECK_INT(chaos.flags, ~CHAOS_BLINKED);
    material_set = NULL;
    chaos_set_material(&node);
    CHECK_PTR(material_set, NULL);
}

TEST(a_tether_holds_a_point)
{
    static NJS_POINT3 point;
    NJS_POINT3 center = {100.0F, 50.0F, 200.0F};

    setup();
    CHECK_PTR(chaos_tether_create(&point, &center, 10.0F), &task);
    CHECK_INT(made_level, 0);
    point.x = 106.0F;
    point.y = 7.0F;
    point.z = 208.0F; /* just within */
    task.step(&task);
    CHECK_INT(work.mode, TETHER_HOLD);
    check_point(&point, 106.0F, 7.0F, 208.0F);
    point.x = 100.0F;
    point.z = 185.0F;
    point.y = 300.0F;
    task.step(&task);
    check_point(&point, 100.0F, 300.0F, 190.0F);
    CHECK_FLOAT(ground_at.y, 60.0F);
    CHECK_NEAR(ground_at.z, 190.0F, 0.01F);
    point.x = 130.0F;
    point.y = 99.0F; /* under the ground, at 100 */
    point.z = 230.0F;
    task.step(&task);
    check_point(&point, 107.071F, 100.0F, 207.071F);
    full = TRUE;
    CHECK_PTR(chaos_tether_create(&point, &center, 10.0F), NULL);
}

TEST(a_draws_beginning)
{
    setup();
    material_set = NULL;
    chaos_draw_begin();
    CHECK(material_set != NULL);
    CHECK(control ==
          (NJD_CONTROL_3D_CONSTANT_TEXTURE_MATERIAL |
           NJD_CONTROL_3D_MODEL_CLIP | NJD_CONTROL_3D_DEPTH_QUEUE |
           NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_ENABLE_ALPHA |
           NJD_CONTROL_3D_CONSTANT_ATTR));
    CHECK(attr_and == 0xffffffff);
    CHECK_INT(attr_or, NJD_FILTER_BILINEAR);
}

TEST(distances_across)
{
    NJS_POINT3 from = {1.0F, 100.0F, 2.0F}, to = {4.0F, -7.0F, 6.0F};

    CHECK_FLOAT(chaos_distance_across(&from, &to), 5.0F);
    CHECK_FLOAT(chaos_distance_across_squared(&from, &to), 25.0F);
}
