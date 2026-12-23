/* modules/b_chaos7/ray.c: the ray, its ripples, its sparks and its flash */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/ray.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

/* the cosine and sine of the ray's tilt */
#define ALONG 0.94154F
#define DOWN 0.33689F

NJS_MATRIX chaos7_beam_matrices[8];
NJS_MATRIX chaos7_node_matrices[16];
Sint32 chaos7_volume = 77;
Sint8 chaos7_part_2;

static NJS_MATRIX stack[16];
static NJS_MODEL models[4];
static NJS_MATERIAL materials[4];
static int segments, bodies, tips, others, fogs, saves, held, stops, destroyed;
static int sparks_drawn, texture;
static NJS_POINT3 segment_at, segment_up, tip_at, at, side;
static Float alpha;

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_set_material(Float a, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red, 1.0F);
    CHECK_FLOAT(green, 1.0F);
    CHECK_FLOAT(blue, 1.0F);
    alpha = a;
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->r, 1.0F);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)id;
    CHECK_INT(se, 0x1b7);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 77);
    held++;
    return 0;
}

void sound_stop(int se)
{
    CHECK_INT(se, 0x1b7);
    stops++;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_INT(fogs, -1);
    if (object == &ray_segment_object) {
        segment_at = placed(0.0F, 0.0F, 0.0F);
        segment_up = placed(0.0F, 0.0F, 1.0F);
        segments++;
    } else if (object == &ray_body_object) {
        CHECK_AT(segment_at, placed(0.0F, 0.0F, 0.0F).x,
                 placed(0.0F, 0.0F, 0.0F).y, placed(0.0F, 0.0F, 0.0F).z);
        bodies++;
    } else if (object == &ray_tip_object) {
        tip_at = placed(0.0F, 0.0F, 0.0F);
        tips++;
    } else {
        at = placed(0.0F, 0.0F, 0.0F);
        side = placed(1.0F, 0.0F, 0.0F);
        texture = (int)object->model->mats->attr_texId;
        others++;
    }
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &spark_sprite);
    CHECK_INT((int)n, 0);
    CHECK_INT((int)attr, (int)(NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA));
    texture = spark_frame.texid;
    at = placed(0.0F, 0.0F, 0.0F);
    sparks_drawn++;
}

/* the beam's node and the flash's lie at 100, 200, 300, unturned */
static void begin(void (*start)(struct task *task))
{
    NJS_OBJECT *objects[4];
    int i;

    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    njUnitMatrix(&chaos7_beam_matrices[7]);
    njTranslate(&chaos7_beam_matrices[7], 100.0F, 200.0F, 300.0F);
    njUnitMatrix(&chaos7_node_matrices[13]);
    njTranslate(&chaos7_node_matrices[13], 100.0F, 200.0F, 300.0F);
    objects[0] = &ray_body_object;
    objects[1] = &ray_tip_object;
    objects[2] = &ray_ripple_object;
    objects[3] = &ray_flash_object;
    for (i = 0; i < 4; i++) {
        models[i].mats = &materials[i];
        objects[i]->model = &models[i];
    }
    frame_step = 0;
    chaos7_part_2 = 0;
    segments = bodies = tips = others = fogs = saves = held = stops = 0;
    destroyed = sparks_drawn = 0;
    task_create(TASK_WORK | TASK_MOTION, 2, start);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static int until(int mode)
{
    int count = 0;

    while (CHILD(0)->mode != mode) {
        STEP_CHILD(0);
        CHECK(++count < 100);
    }
    return count;
}

TEST(the_ray_widens_holds_and_thins)
{
    begin(chaos7_ray_start);
    step(1);
    CHECK_INT(held, 1);
    CHECK_FLOAT(children[0].collision.radius, 1e6F);
    CHECK_FLOAT(children[0].shapes[0].radius, 40.0F);
    step(1);
    CHECK_NEAR(alpha, 1.0F / 30.0F, 1e-4F);
    CHECK_NEAR((Float)until(RAY_HOLDING), 29.0F, 1.0F);
    CHECK_NEAR(alpha, 1.0F, 1e-3F);
    RAY_VARS(CHILD(0))->length = 1000.0F;
    step(1);
    CHECK_NEAR(children[0].shapes[0].center.y, -900.0F, 1e-2F);
    CHECK_NEAR(children[0].shapes[0].size_y, 450.0F, 1e-2F);
    CHECK_INT(stops, 0);
    CHILD(0)->mode = RAY_BURSTING;
    step(1);
    CHECK_INT(stops, 1);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == ray_sparks_start);
    CHECK_FLOAT(SPARKS(CHILD(1))->length, 1000.0F);
    CHECK_FLOAT(SPARKS(CHILD(1))->spacing, 10.0F);
    CHECK_NEAR((Float)until(RAY_GONE), 10.0F, 1.0F);
    registered = tips = 0;
    step(5);
    CHECK_INT(registered, 0);
    CHECK_INT(tips, 0);
    begin(chaos7_ray_start);
    step(1);
    CHILD(0)->mode = RAY_BURSTING;
    no_tasks = TRUE;
    step(1);
    CHECK_INT(CHILD(0)->mode, RAY_THINNING);
}

TEST(the_ray_draws_out_to_its_length)
{
    begin(chaos7_ray_start);
    step(1);
    CHILD(0)->mode = RAY_HOLDING;
    CHILD(0)->scl.x = 3.0F;
    RAY_VARS(CHILD(0))->length = 300.0F;
    step(1);
    CHECK_INT(segments, 3);
    CHECK_INT(bodies, 3);
    CHECK_INT(tips, 1);
    CHECK_NEAR(segment_at.x, 100.0F + (440.0F * ALONG), 0.2F);
    CHECK_NEAR(segment_at.y, 200.0F - (440.0F * DOWN), 0.2F);
    CHECK_NEAR(segment_at.z, 300.0F, 0.2F);
    CHECK_NEAR(fabsf(segment_up.z - segment_at.z), 3.0F, 0.01F);
    CHECK_NEAR(tip_at.x, 100.0F + (320.0F * ALONG), 0.2F);
    CHECK_NEAR(tip_at.y, 200.0F - (320.0F * DOWN), 0.2F);
    CHECK_FLOAT(alpha, 0.75F);
    CHECK_INT(fogs, 0);
    CHECK_INT(saves, 0);
    RAY_VARS(CHILD(0))->length = 360.0F; /* no overrun */
    segments = 0;
    step(1);
    CHECK_INT(segments, 3);
    CHECK_NEAR(tip_at.x, 100.0F + (380.0F * ALONG), 0.2F);
    CHILD(0)->scl.x = 5.0F;
    frame_step = 1;
    step(1);
    CHECK_INT(tips, 2);
    CHECK_FLOAT(alpha, 0.75F);
    frame_step = 0;
    step(1);
    CHECK_FLOAT(alpha, 1.0F);
}

TEST(the_ray_turns_with_the_node)
{
    begin(chaos7_ray_start);
    njRotateY(&chaos7_beam_matrices[7], 0x4000);
    step(1);
    RAY_VARS(CHILD(0))->length = 1.0F;
    step(1);
    CHECK_NEAR(segment_at.x, 100.0F, 0.2F);
    CHECK_NEAR(segment_at.y, 200.0F - (200.0F * DOWN), 0.2F);
    CHECK_NEAR(segment_at.z, 300.0F - (200.0F * ALONG), 0.2F);
}

TEST(the_rays_textures_run)
{
    int i;

    begin(chaos7_ray_start);
    step(1);
    for (i = 0; i < 20; i++) {
        step(1);
        CHECK_INT(ray_segment_uvs[0].tex.v, -70 * i);
        CHECK_INT(ray_segment_uvs[1].tex.v, (-70 * i) + 255);
        CHECK_INT(ray_segment_uvs[20].tex.v, -70 * i);
        CHECK_INT(ray_segment_uvs[21].tex.v, (-70 * i) + 255);
        CHECK_INT((int)materials[0].attr_texId, 1 + (((i + 1) / 2) % 4));
        CHECK_INT((int)materials[1].attr_texId, 5 + (((i + 1) / 2) % 4));
    }
    CHECK_INT(ray_segment_uvs[22].tex.v, 0);
    CHECK_INT(registered, 20);
}

TEST(part_twos_ray_is_twice_as_wide)
{
    begin(chaos7_ray_start);
    chaos7_part_2 = 1;
    step(1);
    CHECK_FLOAT(children[0].shapes[0].radius, 80.0F);
    CHILD(0)->mode = RAY_HOLDING;
    CHILD(0)->scl.x = 4.0F;
    RAY_VARS(CHILD(0))->length = 1.0F;
    step(1);
    CHECK_NEAR(fabsf(segment_up.z - segment_at.z), 8.0F, 0.01F);
}

TEST(a_ripple_calls_the_next)
{
    int count;

    begin(chaos7_ray_ripple_start);
    RIPPLE(CHILD(0))->count = 2;
    step(1);
    step(20);
    CHECK_INT(made, 1);
    step(1);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == chaos7_ray_ripple_start);
    CHECK_INT(RIPPLE(CHILD(1))->count, 1);
    for (count = 21; destroyed == 0; count++) {
        step(1);
        CHECK(count < 100);
    }
    CHECK_NEAR((Float)count, 48.0F, 1.0F);
    CHECK_INT(made, 2);
    CHECK_INT(others, count - 1);
    begin(chaos7_ray_ripple_start);
    step(40);
    CHECK_INT(made, 1);
    begin(chaos7_ray_ripple_start);
    RIPPLE(CHILD(0))->count = 1;
    no_tasks = TRUE;
    step(40);
    CHECK_INT(RIPPLE(CHILD(0))->count, 0);
}

TEST(a_ripple_rides_the_rays_axis)
{
    begin(chaos7_ray_ripple_start);
    step(2);
    CHECK_INT(texture, 19);
    CHECK_NEAR(at.x, 100.0F + (280.0F * ALONG), 0.2F);
    CHECK_NEAR(at.y, 200.0F - (280.0F * DOWN), 0.2F);
    CHECK_NEAR(at.z, 300.0F, 0.2F);
    CHECK_NEAR(side.x, at.x - (2.0F * ALONG), 0.02F);
    step(30);
    CHECK_INT(texture, 29);
    frame_step = 1;
    step(1);
    CHECK_INT(others, 31);
}

TEST(sparks_lie_along_the_ray)
{
    struct spark *spark;

    begin(ray_sparks_start);
    SPARKS(CHILD(0))->length = 109.0F;
    SPARKS(CHILD(0))->spacing = 10.0F;
    step(1);
    CHECK_INT(SPARKS(CHILD(0))->count, 10);
    spark = children[0].task.extra;
    CHECK_FLOAT(spark[9].scale, 1.0F);
    CHECK_NEAR(spark[9].pace, 0.25F, 1e-4F);
    /* half a turn round the axis, 40 from it */
    CHECK_NEAR(spark[0].pos.x, 100.0F + (10.0F * ALONG) - (40.0F * DOWN), 0.1F);
    CHECK_NEAR(spark[0].pos.y, 200.0F + (10.0F * DOWN) + (40.0F * ALONG), 0.1F);
    CHECK_NEAR(spark[9].pos.x, 100.0F + (100.0F * ALONG) - (40.0F * DOWN),
               0.1F);
    CHECK_NEAR(spark[9].pos.y, 200.0F + (100.0F * DOWN) + (40.0F * ALONG),
               0.1F);
    CHECK_NEAR(spark[9].pos.z, 300.0F, 0.1F);
    begin(ray_sparks_start);
    chaos7_part_2 = 1;
    SPARKS(CHILD(0))->length = SPARKS(CHILD(0))->spacing = 10.0F;
    step(1);
    spark = children[0].task.extra;
    CHECK_NEAR(spark[0].pos.y, 200.0F + (10.0F * DOWN) + (80.0F * ALONG), 0.1F);
}

TEST(sparks_play_out)
{
    struct spark *spark;

    begin(ray_sparks_start);
    SPARKS(CHILD(0))->length = 50.0F;
    SPARKS(CHILD(0))->spacing = 10.0F;
    step(2);
    spark = children[0].task.extra;
    CHECK_INT(sparks_drawn, 5);
    CHECK_INT(texture, 9);
    CHECK_AT(at, spark[4].pos.x, spark[4].pos.y, spark[4].pos.z);
    spark[1].pace = 100.0F;
    step(1);
    CHECK_INT(sparks_drawn, 9);
    step(35);
    CHECK_INT(texture, 18);
    CHECK_INT(destroyed, 0);
    step(5);
    CHECK(destroyed > 0);
    begin(ray_sparks_start);
    SPARKS(CHILD(0))->length = SPARKS(CHILD(0))->spacing = 10.0F;
    no_memory = TRUE;
    step(1);
    CHECK_INT(destroyed, 1);
}

TEST(a_flash_plays_at_its_node)
{
    int i;

    begin(chaos7_ray_flash_start);
    step(1);
    for (i = 1; i < 32; i++) {
        step(1);
        CHECK_INT(texture, 35 + (i / 2));
    }
    CHECK_AT(at, 0.0F, 50.0F, 300.0F);
    CHECK_AT(side, -5.0F, 50.0F, 300.0F);
    njRotateY(&chaos7_node_matrices[13], 0x4000);
    FLASH(CHILD(0))->anim[1] = 3;
    step(1);
    CHECK_AT(at, 100.0F, 50.0F, 400.0F);
    CHECK_AT(side, 100.0F, 50.0F, 405.0F);
    FLASH(CHILD(0))->anim[1] = 15;
    step(1);
    CHECK_INT(destroyed, 0);
    step(1);
    CHECK_INT(destroyed, 1);
    CHECK_INT(others, 33);
}
