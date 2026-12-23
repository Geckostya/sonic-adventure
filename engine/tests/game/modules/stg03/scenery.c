/* modules/stg03/scenery.c: the solid models, the lamp and its glows, the
 * candles' flames and the flags */
#include "check.h"

#include <ninja.h>
/* the library's own, which the hardware reads */
#define njSetConstantMaterial set_material
static void set_material(NJS_ARGB *material);

#include "stg03/scenery.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static struct task_work hero, camera;
static Bool leaves, editing, brackets;
static Uint16 stage_act;
static int trees, draws, starts, flames, waves, prints, blends, materials;
static Float asked_range, wave_frame, flame_size;
static NJS_OBJECT *last_trees[4];
static NJS_MODEL *last_models[4];
static NJS_POINT3 tree_at[4], tree_side[4], model_at[4], model_side[4];
static NJS_POINT3 flame_at[3], flame_side[3];
static int flame_frames[3], modes[2];
static NJS_ARGB last_material;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, TASK);
    asked_range = range;
    return leaves;
}

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, TASK);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

Bool model_start(struct task *task)
{
    CHECK_PTR(task, TASK);
    starts++;
    return TRUE;
}

void draw_tree(NJS_OBJECT *object)
{
    last_trees[trees % 4] = object;
    tree_at[trees % 4] = placed(0.0F, 0.0F, 0.0F);
    tree_side[trees % 4] = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void draw_model(NJS_MODEL *model)
{
    last_models[draws % 4] = model;
    model_at[draws % 4] = placed(0.0F, 0.0F, 0.0F);
    model_side[draws % 4] = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void draw_shape_motion(NJS_OBJECT *object, NJS_MOTION *motion,
                       NJS_MOTION *shape, Float frame)
{
    CHECK_PTR(object, FLAG(IT)->action->object);
    CHECK_PTR(motion, FLAG(IT)->action->motion);
    CHECK_PTR(shape, FLAG(IT)->shape);
    wave_frame = frame;
    waves++;
}

void present_untimed(int untimed)
{
    CHECK_INT(untimed, !brackets);
    brackets = untimed;
}

static void set_material(NJS_ARGB *material)
{
    last_material = *material;
    materials++;
}

void njColorBlendingMode(Int target, Int mode)
{
    CHECK(target == NJD_SOURCE_COLOR || target == NJD_DESTINATION_COLOR);
    modes[target == NJD_DESTINATION_COLOR] = mode;
    blends++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &twinkle_candle_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_ANGLE);
    CHECK_INT(brackets, TRUE);
    CHECK_INT(modes[0], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(modes[1], NJD_COLOR_BLENDING_ONE);
    CHECK_FLOAT(last_material.a, -1.0F);
    CHECK_FLOAT(sp->sx, sp->sy);
    flame_size = sp->sx;
    flame_frames[flames % 3] = n;
    flame_at[flames % 3] = placed(0.0F, 0.0F, 0.0F);
    flame_side[flames % 3] = placed(1.0F, 0.0F, 0.0F);
    flames++;
}

void njPrintC(Int loc, const char *text)
{
    CHECK_STR(text, prints == 1 || prints == 2 ? "> ROTATION" : "> NOT USE");
    CHECK_INT(loc, EDITOR_LABEL(EDITOR_ROW_ANG_X + prints));
    prints++;
}

/* a task at 100, 200, 300, not yet stepped */
static void place(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    player_work[0] = &hero;
    camera_work = &camera;
    leaves = editing = brackets = FALSE;
    stage_act = STAGE_TWINKLE_MIRRORS;
    edit_mode = 0;
    frame_step = 0;
    trees = draws = starts = flames = waves = prints = blends = materials = 0;
    task_create(TASK_WORK, 2, step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- the solid models ---------------------------------------------------- */

static const struct {
    void (*step)(struct task *task);
    NJS_OBJECT *object;
    int shape;
    Float radius, reach, range;
} solids[8] = {
    {twinkle_fence_1_step, &twinkle_fence_1_object, SHAPE_RECTANGLE, 2.125F,
     56.0F, 372100.0F},
    {twinkle_fence_2_step, &twinkle_fence_2_object, SHAPE_RECTANGLE, 3.625F,
     50.0F, 372100.0F},
    {twinkle_plant_1_step, &twinkle_plant_1_object, SHAPE_CYLINDER2, 8.0F, 6.0F,
     168100.0F},
    {twinkle_plant_2_step, &twinkle_plant_2_object, SHAPE_CYLINDER2, 8.0F, 6.0F,
     168100.0F},
    {twinkle_plant_3_step, &twinkle_plant_3_object, SHAPE_CYLINDER2, 6.0F, 7.0F,
     168100.0F},
    {twinkle_plant_4_step, &twinkle_plant_4_object, SHAPE_CYLINDER2, 6.0F, 7.0F,
     168100.0F},
    {twinkle_plant_5_step, &twinkle_plant_5_object, SHAPE_RECTANGLE2, 10.0F,
     12.0F, 168100.0F},
    {twinkle_plant_6_step, &twinkle_plant_6_object, SHAPE_RECTANGLE2, 10.0F,
     12.0F, 168100.0F},
};

TEST(fences_and_plants_are_solid)
{
    int i;

    for (i = 0; i < 8; i++) {
        place(solids[i].step);
        leaves = TRUE;
        run(1);
        CHECK_FLOAT(asked_range, solids[i].range);
        CHECK_INT(IT->mode, SCENERY_INIT);
        leaves = FALSE;
        IT->ang.x = 5;
        IT->ang.y = 0x4000;
        IT->scl.x = IT->scl.y = IT->scl.z = 3.0F;
        run(1);
        CHECK_INT(IT->ang.x, 0);
        CHECK_FLOAT(IT->scl.x + IT->scl.y + IT->scl.z, 0.0F);
        CHECK_INT(children[0].shapes[0].flags, solids[i].shape);
        CHECK_FLOAT(children[0].shapes[0].radius, solids[i].radius);
        CHECK_FLOAT(children[0].collision.radius, solids[i].reach);
        CHECK_INT(children[0].collision.count, 1);
        CHECK_INT(registered + trees, 0);
        run(1);
        CHECK_INT(registered, 1);
        CHECK_INT(trees, 1);
        CHECK_PTR(last_trees[0], solids[i].object);
        CHECK_AT(tree_at[0], 100.0F, 200.0F, 300.0F);
        CHECK_AT(tree_side[0], 100.0F, 200.0F, 299.0F);
        frame_step = 1;
        run(1);
        CHECK_INT(registered, 2);
        CHECK_INT(trees, 1);
        TASK->destructor(TASK);
        CHECK_INT(killed, 1);
    }
}

TEST(the_editor_labels_a_solid_model)
{
    place(twinkle_plant_3_step);
    edit_mode = 1;
    IT->ang.z = 0x4000;
    run(1);
    CHECK_INT(trees, 1);
    CHECK_PTR(last_trees[0], &twinkle_plant_3_object);
    CHECK_AT(tree_side[0], 100.0F, 201.0F, 300.0F);
    CHECK_INT(prints, 0);
    CHECK_INT(IT->mode, SCENERY_INIT);
    editing = TRUE;
    run(1);
    CHECK_INT(prints, 6);
}

TEST(windows_and_girders_are_plain_models)
{
    place(twinkle_bow_window_step);
    run(1);
    CHECK_INT(starts, 1);
    CHECK_PTR(MODEL(IT)->object, &twinkle_bow_window_object);
    place(twinkle_girder_step);
    run(1);
    CHECK_INT(starts, 1);
    CHECK_PTR(MODEL(IT)->object, &twinkle_girder_object);
}

/* ---- the lamp and the candles -------------------------------------------- */

/* a stand at 0, 1, 0 with three parts, at 10, 0, 0 and on by 10 */
static NJS_OBJECT parts[3];
static NJS_MODEL part_models[4];

static void build(NJS_OBJECT *stand)
{
    int i;

    stand->pos[1] = 1.0F;
    stand->model = &part_models[0];
    stand->child = &parts[0];
    for (i = 0; i < 3; i++) {
        parts[i].pos[0] = 10.0F * (Float)(i + 1);
        parts[i].model = &part_models[1 + i];
        parts[i].sibling = i < 2 ? &parts[i + 1] : NULL;
    }
}

TEST(a_lamps_two_glows_face_the_camera)
{
    place(twinkle_lamp_step);
    build(&twinkle_lamp_object);
    leaves = TRUE;
    run(1);
    CHECK_FLOAT(asked_range, 656100.0F);
    CHECK_INT(IT->mode, SCENERY_INIT);
    leaves = FALSE;
    IT->ang.y = 0x4000;
    camera.ang.y = 0x8000;
    run(1);
    CHECK_INT(draws, 0);
    run(1);
    CHECK_INT(draws, 3);
    CHECK_PTR(last_models[0], &part_models[0]);
    CHECK_PTR(last_models[1], &part_models[1]);
    CHECK_PTR(last_models[2], &part_models[2]);
    CHECK_AT(model_at[0], 100.0F, 201.0F, 300.0F);
    CHECK_AT(model_side[0], 100.0F, 201.0F, 299.0F);
    CHECK_AT(model_at[1], 100.0F, 201.0F, 290.0F);
    CHECK_AT(model_side[1], 99.0F, 201.0F, 290.0F);
    CHECK_AT(model_at[2], 100.0F, 201.0F, 280.0F);
    CHECK_AT(model_side[2], 99.0F, 201.0F, 280.0F);
    frame_step = 1;
    run(1);
    CHECK_INT(draws, 3);
    TASK->destructor(TASK);
    CHECK_INT(killed, 1);
    place(twinkle_lamp_step);
    edit_mode = 1;
    run(1);
    CHECK_INT(draws, 3);
    CHECK_INT(IT->mode, SCENERY_INIT);
}

static const struct {
    void (*step)(struct task *task);
    NJS_OBJECT *object;
    Float size;
    NJS_POINT3 flames[3];
} candles[2] = {
    {twinkle_candle_1_step,
     &twinkle_candle_1_object,
     0.4F,
     {{3.5F, 16.0F, -6.0F}, {7.0F, 18.0F, 0.0F}, {3.5F, 16.0F, 6.0F}}},
    {twinkle_candle_2_step,
     &twinkle_candle_2_object,
     0.3F,
     {{3.0F, 11.5F, -5.0F}, {5.0F, 13.0F, 0.0F}, {3.0F, 11.5F, 5.0F}}},
};

TEST(candles_stand_only_in_the_mirrors)
{
    int i;

    for (i = 0; i < 2; i++) {
        place(candles[i].step);
        stage_act = STAGE_TWINKLE_MIRRORS - 1;
        run(1);
        CHECK_INT(IT->mode, SCENERY_INIT);
        stage_act = STAGE_TWINKLE_MIRRORS;
        leaves = TRUE;
        run(1);
        CHECK_INT(IT->mode, SCENERY_INIT);
        leaves = FALSE;
        run(1);
        CHECK_INT(IT->mode, SCENERY_RUN);
        CHECK_INT(draws, 0);
        TASK->destructor(TASK);
        CHECK_INT(killed, 1);
    }
}

TEST(a_stands_candles_turn_their_round_side)
{
    int i;

    for (i = 0; i < 2; i++) {
        place(candles[i].step);
        build(candles[i].object);
        edit_mode = 1;
        IT->ang.y = 0x4000;
        camera.ang.y = 0x4000;
        run(1);
        CHECK_INT(draws, 4);
        CHECK_INT(flames, 0);
        CHECK_PTR(last_models[0], &part_models[0]);
        CHECK_PTR(last_models[3], &part_models[3]);
        CHECK_AT(model_side[0], 100.0F, 201.0F, 299.0F);
        CHECK_AT(model_at[1], 100.0F, 201.0F, 290.0F);
        CHECK_AT(model_side[1], 101.0F, 201.0F, 290.0F);
        CHECK_AT(model_at[2], 100.0F, 201.0F, 280.0F);
        CHECK_AT(model_at[3], 100.0F, 201.0F, 270.0F);
        frame_step = 1; /* on any step of a frame */
        run(1);
        CHECK_INT(draws, 8);
    }
}

TEST(a_stands_flames_burn)
{
    int i, j;

    for (i = 0; i < 2; i++) {
        place(candles[i].step);
        build(candles[i].object);
        rolls[0] = 0.0F;
        rolls[1] = 0.99F;
        rolls[2] = 0.5F;
        run(1);
        CHECK_INT(IT->timer, 0);
        CHECK_INT(CANDLE(IT)->flame[0], 15);
        CHECK_INT(CANDLE(IT)->flame[1], 8);
        camera.ang.y = 0x4000;
        run(1);
        CHECK_INT(draws, 4);
        CHECK_INT(flames, 3);
        CHECK_INT(flame_frames[0], 1);
        CHECK_INT(flame_frames[1], 0);
        CHECK_INT(flame_frames[2], 9);
        CHECK_FLOAT(flame_size, candles[i].size);
        for (j = 0; j < 3; j++) {
            Float x = 100.0F + candles[i].flames[j].x;
            Float y = 200.0F + candles[i].flames[j].y;
            Float z = 300.0F + candles[i].flames[j].z;

            CHECK_AT(flame_at[j], x, y, z);
            CHECK_AT(flame_side[j], x, y, z + (j == 1 ? 1.0F : -1.0F));
        }
        CHECK_INT(brackets, FALSE);
        CHECK_INT(modes[0], NJD_COLOR_BLENDING_BOTHSRCALPHA);
        CHECK_INT(modes[1], NJD_COLOR_BLENDING_BOTHSRCALPHA);
        CHECK_INT(blends, 4);
        CHECK_INT(materials, 2);
        CHECK_FLOAT(last_material.a, 1.0F);
        CHECK_FLOAT(last_material.r, 1.0F);
        run(6);
        CHECK_INT(flame_frames[2], 15);
        run(1);
        CHECK_INT(flame_frames[2], 0);
        run(8);
        CHECK_INT(flame_frames[0], 0);
        frame_step = 1;
        run(1);
        CHECK_INT(flames, 48);
        frame_later_draws = TRUE; /* for the second picture */
        run(1);
        CHECK_INT(flames, 51);
        TASK->draw(TASK); /* the pause leaves them out */
        CHECK_INT(flames, 51);
        frame_later_draws = FALSE;
        IT->ang.y = 0x4000;
        frame_step = 0;
        run(1);
        CHECK_AT(flame_at[1], 100.0F, 200.0F + candles[i].flames[1].y,
                 300.0F - candles[i].flames[1].x);
    }
}

/* ---- the flags ----------------------------------------------------------- */

static NJS_OBJECT flag_object;
static NJS_MOTION flag_motion;

static const struct {
    void (*step)(struct task *task);
    NJS_ACTION *action;
    NJS_MOTION *shape;
    Float near;
    int glows;
} flags[3] = {{twinkle_flag_1_step, &twinkle_flag_1_action,
               &twinkle_flag_1_shape, 300.0F, 0},
              {twinkle_flag_2_step, &twinkle_flag_2_action,
               &twinkle_flag_2_shape, 400.0F, 0},
              {twinkle_flag_lamp_step, &twinkle_flag_lamp_action,
               &twinkle_flag_lamp_shape, 200.0F, 3}};

static void place_flag(int i)
{
    place(flags[i].step);
    flag_motion.nbFrame = 2;
    flags[i].action->object = &flag_object;
    flags[i].action->motion = &flag_motion;
    hero.pos = IT->pos;
}

TEST(a_flag_waves_only_near_player_0)
{
    int i;

    for (i = 0; i < 3; i++) {
        place_flag(i);
        leaves = TRUE;
        run(1);
        CHECK_FLOAT(asked_range, 2280100.0F);
        CHECK_INT(IT->mode, SCENERY_INIT);
        leaves = FALSE;
        IT->scl.x = 0.1F;
        IT->scl.y = 10.0F;
        run(1);
        CHECK_NEAR(IT->scl.x, 0.5F, 1e-6F);
        CHECK_FLOAT(IT->scl.y, flags[i].near + 10.0F);
        CHECK_PTR(FLAG(IT)->action, flags[i].action);
        CHECK_PTR(FLAG(IT)->shape, flags[i].shape);
        CHECK_INT(waves + trees, 0);
        hero.pos.x = 100.0F + flags[i].near + 9.0F;
        run(1);
        CHECK_INT(waves, 1);
        CHECK_INT(trees, flags[i].glows);
        hero.pos.x += 1.0F;
        trees = 0;
        run(1);
        CHECK_INT(waves, 1);
        CHECK_INT(trees, 1 + flags[i].glows);
        CHECK_PTR(last_trees[0], &flag_object);
        CHECK_AT(tree_at[0], 100.0F, 200.0F, 300.0F);
        TASK->destructor(TASK);
        CHECK_INT(killed, 1);
    }
}

TEST(a_flags_frame_loops_near_or_far)
{
    int i;

    for (i = 0; i < 3; i++) {
        place_flag(i);
        IT->scl.x = 0.1F;
        run(1);
        run(1);
        CHECK_NEAR(FLAG(IT)->frame, 0.5F, 1e-6F);
        hero.pos.x = 5000.0F;
        run(2);
        CHECK_NEAR(FLAG(IT)->frame, 1.5F, 1e-6F);
        hero.pos.x = 100.0F;
        frame_step = 1;
        run(1);
        CHECK_INT(waves, 1);
        CHECK_NEAR(FLAG(IT)->frame, 1.5F, 1e-6F);
        frame_step = 0;
        run(1);
        CHECK_NEAR(wave_frame, 1.5F, 1e-6F);
        CHECK_FLOAT(FLAG(IT)->frame, 0.0F);
    }
}

TEST(the_editor_holds_a_flags_frame)
{
    int i;

    for (i = 0; i < 3; i++) {
        place_flag(i);
        edit_mode = 1;
        IT->scl.x = 0.5F;
        IT->scl.y = 10.0F;
        run(2);
        CHECK_INT(waves, 2);
        CHECK_FLOAT(FLAG(IT)->frame, 0.0F);
        CHECK_INT(IT->mode, SCENERY_INIT);
    }
}

TEST(a_flag_lamps_glows_face_the_camera)
{
    static const NJS_POINT3 at[3] = {{103.5F, 254.0F, 305.97F},
                                     {93.0F, 254.0F, 300.0F},
                                     {103.5F, 254.0F, 294.03F}};
    int i;

    place_flag(2);
    IT->ang.y = 0x4000;
    camera.ang.y = 0x8000;
    run(2);
    CHECK_INT(trees, 3);
    for (i = 0; i < 3; i++) {
        CHECK_PTR(last_trees[i], &twinkle_flag_lamp_glow_object);
        CHECK_AT(tree_at[i], at[i].x, at[i].y, at[i].z);
        CHECK_AT(tree_side[i], at[i].x - 1.0F, at[i].y, at[i].z);
    }
}
