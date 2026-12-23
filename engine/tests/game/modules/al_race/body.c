/* modules/al_race/body.c: a racing Chao's heading, lean, shadow and name */
#include "check.h"

#include "draw/tree.h"

static void note_shadow(NJS_OBJECT *object);

#define draw_tree(object) note_shadow(object)
#include "al_race/body.c"
#undef draw_tree

#include "src/object/objects.h"

static struct alife_chao chao;
static struct chao record;
static struct racer racer;
static int entry; /* its lane's entry's kind, or -1 without one */
static NJS_POINT3 shadow, name_at;
static Float shadow_size, alpha;
static Uint32 name_color;

static void note_shadow(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, x = {1.0F, 0.0F, 0.0F};

    CHECK_PTR(object, shadow_object);
    njCalcPoint(NULL, &origin, &shadow);
    njCalcVector(NULL, &x, &x);
    shadow_size = njScalor(&x);
    say("shadow;");
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    if (a != 0.0F) {
        alpha = a;
        CHECK_FLOAT(r, -1.0F);
    }
}

void alife_chao_show(struct task_work *work, struct alife_chao *of)
{
    say("chao;");
}

int race_get_entry_kind(int *kind, int lane)
{
    CHECK_INT(lane, 3);
    if (entry < 0) {
        return 0;
    }
    *kind = entry;
    return 1;
}

void chao_name_draw_at(struct chao *of, NJS_POINT3 *pos, Float scale,
                       NJS_COLOR *color)
{
    CHECK_PTR(of, &record);
    CHECK_FLOAT(scale, 0.85F);
    name_at = *pos;
    name_color = color->color;
    say("name;");
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    way = way > step ? step : way < -step ? -step : way;
    return (from + way) & 0xffff;
}

static void begin(void)
{
    world_begin();
    memset(&chao, 0, sizeof chao);
    memset(&racer, 0, sizeof racer);
    memset(&WORK->ang, 0, sizeof WORK->ang);
    SELF->motion = (struct task_motion *)&chao;
    chao.record = &record;
    racer.lane = 3;
    RACER_VARS(WORK)->racer = &racer;
    WORK->flags = WORK->mode = 0;
    chao.terrain.query.sides[SIDE_BELOW].found = 1;
    chao.terrain.query.sides[SIDE_BELOW].level = 20.0F;
    world_log[0] = 0;
}

TEST(it_faces_its_target)
{
    static const int ways[4][3] = {
        {50, 0, 0}, {0, 50, 0xc000}, {-50, 0, 0x8000}, {0, -50, 0x4000}};
    Angle off = 5;
    int i;

    begin();
    CHECK_INT(race_chao_angle_to_target(NULL, &off), 0);
    CHECK_INT(off, 5);
    for (i = 0; i < 4; i++) {
        place(&chao.target, 10.0F + ways[i][0], 99.0F, 30.0F + ways[i][1]);
        race_chao_face_target(WORK, &chao);
        CHECK_NEAR((WORK->ang.y + 0x10) & 0xffff, ways[i][2] + 0x10, 2.0F);
        WORK->ang.y += 0x10100;
        CHECK_INT(race_chao_angle_to_target(SELF, &off), 1);
        CHECK_INT(off, 0x100);
        WORK->ang.y -= 0x200;
        race_chao_angle_to_target(SELF, &off);
        CHECK_INT(off, -0x100);
    }
}

TEST(its_gait_is_cleared)
{
    begin();
    racer.gait = racer.voice = 9;
    race_chao_clear_gait(WORK, &chao);
    CHECK_INT(racer.gait, GAIT_FOOT);
    CHECK_INT(racer.voice, 0);
}

TEST(it_leans_with_the_ground)
{
    begin();
    chao.terrain.query.sides[SIDE_BELOW].ang_x = 0x1000;
    chao.terrain.query.sides[SIDE_BELOW].ang_z = -0x1000;
    WORK->flags = CHAO_TILT;
    race_chao_lean(WORK, &chao);
    CHECK_INT(WORK->ang.x, 364);
    CHECK_INT((Sint16)WORK->ang.z, -364);
    race_chao_lean(WORK, &chao);
    CHECK_INT(WORK->ang.x, 728);
    /* and back, slower about z, without ground or a lean */
    chao.terrain.query.sides[SIDE_BELOW].found = 0;
    race_chao_lean(WORK, &chao);
    CHECK_INT(WORK->ang.x, 364);
    CHECK_INT((Sint16)WORK->ang.z, -546);
    chao.terrain.query.sides[SIDE_BELOW].found = 1;
    WORK->flags = 0;
    race_chao_lean(WORK, &chao);
    CHECK_INT(WORK->ang.x, 0);
    CHECK_INT((Sint16)WORK->ang.z, -364);
}

TEST(a_shadow_fades_as_it_rises)
{
    static const Float rises[4][3] = {{0.0F, 0.5F, 1.0F},
                                      {-9.0F, 0.5F, 1.0F},
                                      {7.142857F, 0.35F, 0.0001F},
                                      {50.0F, 0.2F, -1.0F}};
    int i;

    begin();
    racer.flags = RACER_SHOWN;
    for (i = 0; i < 4; i++) {
        WORK->pos.y = 20.0F + rises[i][0];
        race_chao_show(WORK, &chao);
        CHECK_LOG("chao;shadow;");
        CHECK_VEC(shadow, 10.0F, 20.1F, 30.0F, 1e-4F);
        CHECK_NEAR(shadow_size, rises[i][1], 1e-4F);
        CHECK_NEAR(alpha, rises[i][2], 1e-3F);
    }
    WORK->mode = MODE_SWIM;
    race_chao_show(WORK, &chao);
    CHECK_FLOAT(alpha, -0.8F);
    WORK->mode = MODE_RUN;
    alpha = 9.0F;
    chao.terrain.flags = TERRAIN_WATER_BELOW;
    race_chao_show(WORK, &chao);
    CHECK_FLOAT(alpha, -0.8F);
    world_log[0] = 0;
    chao.terrain.query.sides[SIDE_BELOW].found = 0;
    race_chao_show(WORK, &chao);
    CHECK_LOG("chao;");
    CHECK_POPPED();
}

TEST(a_name_is_shown_once_a_step)
{
    begin();
    race_chao_show(WORK, &chao);
    CHECK_LOG("%s", "");
    racer.flags = RACER_NAMED;
    entry = ENTRY_RIVAL;
    race_chao_show(WORK, &chao);
    CHECK_LOG("name;");
    CHECK_VEC(name_at, 10.0F, 26.5F, 30.0F, 0.0F);
    CHECK_INT((Sint32)name_color, (Sint32)0xff0000fa);
    CHECK_INT(racer.flags, 0);
    race_chao_show(WORK, &chao);
    CHECK_LOG("%s", "");
    entry = ENTRY_RIVAL + 1;
    racer.flags = RACER_NAMED;
    race_chao_show(WORK, &chao);
    CHECK_INT((Sint32)name_color, (Sint32)0xff000000);
    entry = -1;
    racer.flags = RACER_NAMED;
    race_chao_show(WORK, &chao);
    CHECK_INT((Sint32)name_color, (Sint32)0xff000000);
}
