/* modules/b_chaos6/sky.c: the dome, the sheet of cloud and the two volumes of
 * puffs */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
void simple_draw(NJS_OBJECT *object);
#define njSetConstantMaterial set_material
#define njSimpleDrawObject simple_draw
#include "b_chaos6/sky.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static struct task_work camera_body;
struct task_work *camera_work = &camera_body;

static NJS_MATRIX stack[16];
static NJS_MESHSET meshes;
static NJS_MODEL model;
static NJS_COLOR uvs[4];
static int act, domes, sheets, finds, saves, puffs;
static Float far_clip, material;
static NJS_POINT3 dome_at, dome_x, sheet_at, sheet_x;
static Sint16 found;
static struct {
    NJS_POINT3 at;
    Float alpha, sx, sy;
    int frame;
    Angle ang;
} drawn[2 * CLOUDS];

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(0x1400 | act);
}

void present_found(void *block, Uint32 bytes)
{
    CHECK_INT((int)bytes, 2);
    found = *(Sint16 *)block;
    finds++;
}

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    far_clip = f;
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_control_clear(Uint32 control)
{
    CHECK_INT((int)control, (int)NJD_CONTROL_3D_DEPTH_QUEUE);
}

void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(r + g + b, 0.0F);
    material = a;
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->r, 1.0F);
    material = mat->a;
}

void simple_draw(NJS_OBJECT *object)
{
    CHECK_FLOAT(far_clip, -10000.0F);
    if (object == &sky_dome_object) {
        dome_at = placed(0.0F, 0.0F, 0.0F);
        dome_x = placed(1.0F, 0.0F, 0.0F);
        CHECK_INT(saves, 1);
        domes++;
    } else {
        CHECK_PTR(object, &cloud_sheet_object);
        CHECK_FLOAT(material, 0.5F);
        sheet_at = placed(0.0F, 0.0F, 0.0F);
        sheet_x = placed(1.0F, 1.0F, 0.0F);
        sheets++;
    }
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_PTR(sprite, &chaos6_cloud_sprite);
    CHECK((attr & NJD_SPRITE_ANGLE) != 0);
    CHECK(puffs < 2 * CLOUDS);
    drawn[puffs].at = sprite->p;
    drawn[puffs].alpha = material;
    drawn[puffs].sx = sprite->sx;
    drawn[puffs].sy = sprite->sy;
    drawn[puffs].ang = sprite->ang;
    drawn[puffs].frame = (int)n;
    puffs++;
}

static void begin(void (*step)(struct task *task), int stage_act)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&camera_body, 0, sizeof camera_body);
    camera_body.pos.x = 10.0F;
    camera_body.pos.y = 20.0F;
    camera_body.pos.z = 30.0F;
    meshes.vertuv = uvs;
    model.meshsets = &meshes;
    cloud_sheet_object.model = &model;
    act = stage_act;
    frame_step = frame_split = 0;
    domes = sheets = finds = saves = puffs = 0;
    task_create(TASK_WORK, 1, step);
}

/* ---- the dome and the sheet --------------------------------------------- */

TEST(each_act_has_its_sky)
{
    static const struct {
        int dome, sheet;
    } acts[] = {{1, 1}, {1, 1}, {1, 1}, {1, 0}, {0, 0}, {0, 0}, {0, 0}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(chaos6_sky_step, i);
        STEP_CHILD(0);
        CHECK_INT(domes + sheets, 0);
        STEP_CHILD(0);
        CHECK_INT(domes, acts[i].dome);
        CHECK_INT(sheets, acts[i].sheet);
        children[0].task.draw(&children[0].task);
        CHECK_INT(domes, 2 * acts[i].dome);
        CHECK_INT(sheets, 2 * acts[i].sheet);
        CHECK_INT(saves, 0);
        children[0].task.destructor(&children[0].task);
    }
}

TEST(they_keep_over_the_camera)
{
    begin(chaos6_sky_step, 0);
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_AT(dome_at, 10.0F, 0.0F, 30.0F);
    CHECK_AT(dome_x, 10.707F, 0.0F, 30.707F);
    CHECK_AT(sheet_at, 10.0F, 2300.0F, 30.0F);
    CHECK_AT(sheet_x, 13.0F, 2301.0F, 30.0F);
    CHECK_FLOAT(far_clip, -3000.0F);
}

TEST(the_sheet_scrolls)
{
    int i;

    begin(chaos6_sky_step, 0);
    STEP_CHILD(0);
    CHECK_INT(VARS(CHILD(0))->scroll, 253);
    STEP_CHILD(0);
    CHECK_INT(uvs[0].tex.v, 253 + 2040);
    CHECK_INT(uvs[2].tex.v, 253 + 2040);
    CHECK_INT(uvs[1].tex.v, 253);
    CHECK_INT(uvs[3].tex.v, 253);
    CHECK_INT(VARS(CHILD(0))->scroll, 251);
    for (i = 0; i < 125; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(VARS(CHILD(0))->scroll, 1);
    STEP_CHILD(0);
    CHECK_INT(VARS(CHILD(0))->scroll, 254);
}

TEST(a_split_frames_later_steps_only_scroll)
{
    begin(chaos6_sky_step, 0);
    STEP_CHILD(0);
    frame_step = 1;
    STEP_CHILD(0);
    CHECK_INT(domes, 1);
    frame_split = 1;
    STEP_CHILD(0);
    CHECK_INT(domes, 1);
    CHECK_INT(finds, 1);
    CHECK_INT(found, 251);
    CHECK_INT(VARS(CHILD(0))->scroll, 249);
    frame_step = 0;
    STEP_CHILD(0);
    CHECK_INT(domes, 2);
    CHECK_INT(finds, 1);
}

/* ---- the puffs ---------------------------------------------------------- */

TEST(puffs_scatter_by_luck)
{
    struct cloud *cloud = chaos6_near_clouds;

    begin(chaos6_clouds_step, 1);
    rolls[0] = 0.0F;
    rolls[1] = 0.25F;
    rolls[2] = 0.75F;
    rolls[3] = 0.5F;
    rolls[4] = 0.7F;
    rolls[5] = 0.25F;
    STEP_CHILD(0);
    CHECK_FLOAT(cloud->pos.x, -400.0F);
    CHECK_FLOAT(cloud->pos.y, -50.0F);
    CHECK_FLOAT(cloud->pos.z, 200.0F);
    CHECK_NEAR(cloud->scale, 1.1F, 1e-5F);
    CHECK_INT(cloud->frame, 2);
    CHECK_INT(cloud->ang, 0x4000);
    CHECK_INT(cloud->blink, 0x4000);
    CHECK_FLOAT(chaos6_far_clouds[49].pos.x, 0.0F);
    CHECK_INT(chaos6_far_clouds[49].frame, 1);
    CHECK_INT(puffs, 0);
}

/* puff 0 of a volume at the camera, moved by x, y and z from it */
static Float faded(Float x, Float y, Float z)
{
    static struct cloud cloud;
    static struct cloud_volume volume;

    memset(&cloud, 0, sizeof cloud);
    memset(&volume, 0, sizeof volume);
    volume.size.x = volume.size.z = VOLUME_WIDTH;
    volume.size.y = VOLUME_HEIGHT;
    volume.clouds = &cloud;
    volume.count = 1;
    cloud.pos.x = x + 400.0F;
    cloud.pos.y = y + 100.0F;
    cloud.pos.z = z + 400.0F;
    cloud.blink = 0x4000;
    chaos6_cloud_place(&volume);
    CHECK_INT(cloud.blink, 0x4400);
    CHECK_AT(cloud.at, 10.0F + x, 20.0F + y, 30.0F + z);
    return cloud.alpha;
}

TEST(a_puff_shows_neither_near_nor_far)
{
    begin(chaos6_clouds_step, 1);
    CHECK_FLOAT(faded(39.0F, 0.0F, 0.0F), 0.0F);
    CHECK_NEAR(faded(60.0F, 0.0F, 0.0F), 0.5F, 1e-4F);
    CHECK_NEAR(faded(0.0F, -70.0F, 0.0F), 0.75F, 1e-4F);
    CHECK_NEAR(faded(0.0F, 0.0F, -81.0F), 1.0F, 1e-4F);
    CHECK_NEAR(faded(120.0F, 0.0F, 150.0F), 1.0F, 1e-4F);
    CHECK_NEAR(faded(199.0F, 0.0F, 0.0F), 1.0F, 1e-4F);
    CHECK_NEAR(faded(180.0F, 0.0F, 240.0F), 0.5F, 1e-4F);
    CHECK_FLOAT(faded(300.0F, 0.0F, 300.0F), 0.0F);
}

TEST(a_puff_wraps_round_its_box)
{
    struct cloud cloud = {0};
    struct cloud_volume volume = {{0.0F, 0.0F, 0.0F},
                                  {0.0F, 0.0F, 0.0F},
                                  {800.0F, 200.0F, 800.0F},
                                  NULL,
                                  1,
                                  1.0F};

    begin(chaos6_clouds_step, 1);
    volume.clouds = &cloud;
    volume.origin.x = 10.0F - 100.0F; /* 100 behind the camera */
    volume.origin.y = 20.0F + 450.0F;
    volume.origin.z = 30.0F + 750.0F;
    chaos6_cloud_follow(&volume);
    CHECK_NEAR(volume.offset.x, 700.0F, 1e-2F);
    CHECK_NEAR(volume.offset.y, 50.0F, 1e-2F);
    CHECK_NEAR(volume.offset.z, 750.0F, 1e-2F);
    cloud.pos.x = 300.0F;
    cloud.pos.y = -90.0F;
    cloud.pos.z = -300.0F;
    chaos6_cloud_place(&volume);
    CHECK_AT(cloud.at, 10.0F - 200.0F, 20.0F + 60.0F, 30.0F + 50.0F);
    cloud.pos.x = -300.0F;
    cloud.pos.y = 160.0F;
    volume.offset.x = 100.0F;
    cloud.pos.z = 300.0F;
    chaos6_cloud_place(&volume);
    CHECK_AT(cloud.at, 10.0F + 200.0F, 20.0F - 90.0F, 30.0F - 150.0F);
}

TEST(faint_puffs_do_not_draw)
{
    struct cloud clouds[3] = {{0}};
    struct cloud_volume volume = {{0.0F, 0.0F, 0.0F},
                                  {0.0F, 0.0F, 0.0F},
                                  {0.0F, 0.0F, 0.0F},
                                  NULL,
                                  3,
                                  0.5F};

    begin(chaos6_clouds_step, 1);
    volume.clouds = clouds;
    clouds[0].alpha = 0.019F;
    clouds[1].alpha = 0.03F;
    clouds[1].scale = 2.0F;
    clouds[1].frame = 2;
    clouds[1].ang = 0x1234;
    clouds[1].at.y = 9.0F;
    clouds[2].alpha = 1.0F;
    chaos6_cloud_draw(&volume);
    CHECK_INT(puffs, 2);
    CHECK_NEAR(drawn[0].alpha, 0.015F, 1e-5F);
    CHECK_NEAR(drawn[0].sx, 2.4F, 1e-5F);
    CHECK_NEAR(drawn[0].sy, 1.6F, 1e-5F);
    CHECK_INT(drawn[0].frame, 2);
    CHECK_INT(drawn[0].ang, 0x1234);
    CHECK_FLOAT(drawn[0].at.y, 9.0F);
    CHECK_FLOAT(drawn[1].alpha, 0.5F);
    CHECK_FLOAT(material, 0.0F);
    volume.alpha = 0.009F;
    clouds[2].alpha = 100.0F;
    chaos6_cloud_draw(&volume);
    CHECK_INT(puffs, 2);
}

TEST(the_volumes_drift_sway_and_bob)
{
    int i;

    begin(chaos6_clouds_step, 1);
    puffs = 0;
    STEP_CHILD(0);
    puffs = 0;
    STEP_CHILD(0);
    CHECK_FLOAT(chaos6_near_volume.origin.x, 100.0F);
    CHECK_FLOAT(chaos6_near_volume.origin.y, 0.0F);
    CHECK_FLOAT(chaos6_far_volume.origin.y, 20.0F);
    CHECK_FLOAT(chaos6_near_volume.origin.z, 5.0F);
    for (i = 0; i < 64; i++) {
        puffs = 0;
        STEP_CHILD(0);
    }
    CHECK_NEAR(chaos6_far_volume.origin.x, 0.0F, 1e-2F);
    CHECK_NEAR(chaos6_near_volume.origin.y, 0.0F, 1e-2F);
    CHECK_NEAR(chaos6_far_volume.origin.y, -20.0F, 1e-2F);
    CHECK_FLOAT(chaos6_far_volume.origin.z, 325.0F);
    for (i = 0; i < 95; i++) {
        puffs = 0;
        STEP_CHILD(0);
    }
    CHECK_FLOAT(chaos6_near_volume.origin.z, 800.0F);
    puffs = 0;
    STEP_CHILD(0);
    CHECK_FLOAT(chaos6_near_volume.origin.z, 5.0F);
}

TEST(the_puffs_end_with_their_act)
{
    begin(chaos6_clouds_step, 1);
    puffs = 0;
    STEP_CHILD(0);
    children[0].task.draw(&children[0].task);
    children[0].task.destructor(&children[0].task);
    puffs = 0;
    STEP_CHILD(0);
    CHECK_INT(killed, 0);
    act = 2;
    puffs = 0;
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
}
