/* src/draw/light.c: the stage's directional light, and the lights tasks
 * bring */
#include "check.h"

#include "draw/light.c"

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[8];
static NJS_LIGHT *made, *deleted;
static Int made_type;
static int created, kills, directions, ranges, angles;
static Uint16 stage_act;
static NJS_VECTOR easy;
static Float easy_intensity, easy_ambient, easy_color[3];

void njCreateLight(NJS_LIGHT *l, Int type)
{
    made = l;
    made_type = type;
    created++;
}

void njDeleteLight(NJS_LIGHT *l)
{
    deleted = l;
}

void njSetLightIntensity(NJS_LIGHT *l, Float spc, Float dif, Float amb)
{
    l->attr.ispc = spc;
    l->attr.idif = dif;
    l->attr.iamb = amb;
}

void njSetLightColor(NJS_LIGHT *l, Float r, Float g, Float b)
{
    l->attr.argb.r = r;
    l->attr.argb.g = g;
    l->attr.argb.b = b;
}

void njSetLightDirection(NJS_LIGHT *l, Float x, Float y, Float z)
{
    l->vctr.x = x;
    l->vctr.y = y;
    l->vctr.z = z;
    directions++;
}

void njSetLightRange(NJS_LIGHT *l, Float nrang, Float frang)
{
    l->attr.nrang = nrang;
    l->attr.frang = frang;
    ranges++;
}

void njSetLightAngle(NJS_LIGHT *l, Angle iang, Angle oang)
{
    l->attr.iang = iang;
    l->attr.oang = oang;
    angles++;
}

void njSetEasyLight(Float x, Float y, Float z)
{
    easy.x = x;
    easy.y = y;
    easy.z = z;
}

void njSetEasyLightIntensity(Float inten, Float ambient)
{
    easy_intensity = inten;
    easy_ambient = ambient;
}

void njSetEasyLightColor(Float r, Float g, Float b)
{
    easy_color[0] = r;
    easy_color[1] = g;
    easy_color[2] = b;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void task_kill(struct task *task)
{
    kills++;
}

static struct task child, parent;
static struct task_work child_work, parent_work;
static Bool no_room, no_work;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *of)
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_PTR(of, &parent);
    if (no_room) {
        return NULL;
    }
    memset(&child, 0, sizeof child);
    memset(&child_work, 0, sizeof child_work);
    child.step = step;
    child.work = no_work ? NULL : &child_work;
    return &child;
}

static void setup(void)
{
    made = deleted = NULL;
    created = kills = directions = ranges = angles = 0;
    no_room = no_work = FALSE;
    stage_act = 0x203;
    memset(&parent_work, 0, sizeof parent_work);
    parent.work = &parent_work;
    njInitMatrix(stack, 8, 0);
}

TEST(the_stages_light)
{
    struct task task;
    struct task_work work;

    setup();
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    light_stage_step(&task);
    CHECK_PTR(made, &dir_light);
    CHECK_INT(made_type, NJD_PHONG_DIR);
    CHECK_INT(work.mode, LIGHT_KEEP);
    CHECK_FLOAT(dir_light.attr.ispc, 0.8F);
    CHECK_FLOAT(dir_light.attr.idif, 1.0F);
    CHECK_FLOAT(dir_light.attr.iamb, 0.25F);
    CHECK_INT(dir_light.attr.iang, NJM_DEG_ANG(15));
    CHECK_INT(dir_light.attr.oang, NJM_DEG_ANG(70));
    CHECK_FLOAT(dir_light.vctr.x, 0.866025F);
    CHECK_FLOAT(dir_light.vctr.y, -0.6F);
    CHECK_FLOAT(dir_light.vctr.z, 0.0F);
    dir_light.attr.argb.r = 0.1F;
    dir_light.attr.argb.g = 0.2F;
    dir_light.attr.argb.b = 0.3F;
    dir_light.attr.idif = 0.7F;
    njTranslate(NULL, 100.0F, 100.0F, 100.0F); /* a way doesn't move */
    njRotateY(NULL, 0x4000);
    light_stage_step(&task);
    CHECK_NEAR(easy.x, 0.0F, 0.0001F);
    CHECK_NEAR(easy.y, -0.6F, 0.0001F);
    CHECK_NEAR(easy.z, -0.866025F, 0.0001F);
    CHECK_FLOAT(easy_intensity, 0.7F);
    CHECK_FLOAT(easy_ambient, 0.5F);
    CHECK_FLOAT(easy_color[0], 0.1F);
    CHECK_FLOAT(easy_color[1], 0.2F);
    CHECK_FLOAT(easy_color[2], 0.3F);
    CHECK_INT(work.mode, LIGHT_KEEP);
    CHECK_INT(created, 1);
    CHECK_INT(_stack_size_, 1);
    CHECK_INT(kills, 0);
    work.mode = LIGHT_END;
    light_stage_step(&task);
    CHECK_INT(kills, 1);
    task.destructor(&task);
    CHECK_PTR(deleted, &dir_light);
}

/* which settings each type of light takes */
static void check_type(Int type, int way, int range, int cone)
{
    NJS_LIGHT light;
    struct light_spec spec = {0,
                              0.1F,
                              0.2F,
                              0.3F,
                              {9.0F, 0.4F, 0.5F, 0.6F},
                              {0},
                              {1.0F, 2.0F, 3.0F},
                              4.0F,
                              5.0F,
                              6,
                              7};

    setup();
    memset(&light, 0, sizeof light);
    spec.type = type;
    CHECK_PTR(light_create(&parent, &light, &spec), &child);
    CHECK_INT(created, 0);
    child.step(&child);
    CHECK_PTR(made, &light);
    CHECK_INT(made_type, type);
    CHECK_FLOAT(light.attr.ispc, 0.1F);
    CHECK_FLOAT(light.attr.idif, 0.2F);
    CHECK_FLOAT(light.attr.iamb, 0.3F);
    CHECK_FLOAT(light.attr.argb.r, 0.4F);
    CHECK_FLOAT(light.attr.argb.g, 0.5F);
    CHECK_FLOAT(light.attr.argb.b, 0.6F);
    CHECK_INT(directions, way);
    CHECK_INT(ranges, range);
    CHECK_INT(angles, cone);
    CHECK_FLOAT(light.vctr.x, way ? 1.0F : 0.0F);
    CHECK_FLOAT(light.vctr.y, way ? 2.0F : 0.0F);
    CHECK_FLOAT(light.vctr.z, way ? 3.0F : 0.0F);
    CHECK_FLOAT(light.attr.nrang, range ? 4.0F : 0.0F);
    CHECK_FLOAT(light.attr.frang, range ? 5.0F : 0.0F);
    CHECK_INT(light.attr.iang, cone ? 6 : 0);
    CHECK_INT(light.attr.oang, cone ? 7 : 0);
    child.step(&child);
    CHECK_INT(child_work.mode, LIGHT_KEEP);
    stage_act = 0x204;
    child.step(&child);
    CHECK_INT(child_work.mode, LIGHT_END);
    CHECK_INT(kills, 0);
    child.step(&child);
    CHECK_INT(kills, 1);
    CHECK_INT(created, 1);
    child.destructor(&child);
    CHECK_PTR(deleted, &light);
}

TEST(a_tasks_light)
{
    check_type(NJD_AMBIENT, 0, 0, 0);
    check_type(NJD_DIR_LIGHT, 1, 0, 0);
    check_type(NJD_POINT_LIGHT, 0, 1, 0);
    check_type(NJD_SPOT_LIGHT, 1, 1, 1);
}

/* the offset isn't turned with the parent: light_create's @bug */
TEST(where_a_tasks_light_stands)
{
    NJS_LIGHT light;
    struct light_spec spec;

    memset(&spec, 0, sizeof spec);
    spec.pos.x = 1.0F;
    spec.pos.y = 2.0F;
    spec.pos.z = 3.0F;
    setup();
    parent_work.pos.x = 10.0F;
    parent_work.pos.y = 20.0F;
    parent_work.pos.z = 30.0F;
    parent_work.ang.y = 0x4000;
    CHECK_PTR(light_create(&parent, &light, &spec), &child);
    CHECK_FLOAT(child_work.pos.x, 11.0F);
    CHECK_FLOAT(child_work.pos.y, 22.0F);
    CHECK_FLOAT(child_work.pos.z, 33.0F);
    CHECK_INT(_stack_size_, 1);
    parent.work = NULL;
    CHECK_PTR(light_create(&parent, &light, &spec), &child);
    CHECK_FLOAT(child_work.pos.x, 0.0F);
    CHECK_PTR(VARS(&child_work)->light, &light);
    CHECK_PTR(VARS(&child_work)->spec, &spec);
    no_work = TRUE;
    CHECK_PTR(light_create(&parent, &light, &spec), &child);
    no_room = TRUE;
    CHECK_PTR(light_create(&parent, &light, &spec), NULL);
}
