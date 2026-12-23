/* modules/stg09/emerald.c: the Chaos Emerald that ends the stage */
#include "check.h"

#include "stg09/emerald.c"

#include "src/object/objects.h"

static int stage = STAGE_CASINO, reacher, cleared, frame;
static Float reach, bright;
static struct task *capsule_there;
static NJS_POINT3 glow_at;

Uint16 stage_get_stage_act(void)
{
    return STAGE_ACT(stage, 1);
}

int player_in_range(const NJS_POINT3 *pos, Float range)
{
    CHECK_PTR(pos, &WORK->pos);
    reach = range;
    return reacher;
}

Bool event_flag_check(int flag)
{
    return cleared && flag == VARS(WORK)->clear_flag;
}

struct task *capsule_get(void)
{
    return capsule_there;
}

void stage_clear(void)
{
    say("clear;");
}

void race_set_won(void)
{
    say("won;");
}

void race_set_lost(void)
{
    say("lost;");
}

void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

void njControl3D(Uint32 flag)
{
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    CHECK_FLOAT(color->r, color->g);
    CHECK_FLOAT(color->r, color->b);
    if (color->a == -1.0F) {
        bright = color->r;
    } else {
        CHECK_FLOAT(color->r, 0.0F);
    }
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK_FLOAT(sprite->sx, 0.35F);
    CHECK_FLOAT(sprite->sy, 0.35F);
    frame = n;
    njCalcPoint(NULL, &origin, &glow_at);
}

static void begin(void)
{
    world_begin();
    draws = 0;
    WORK->mode = EMERALD_INIT;
    WORK->timer = 0;
    WORK->ang.y = 0;
    place(&WORK->scl, 0.5F, EMERALD_WHITE, 0.1F);
    casino_emerald_step(SELF);
    CHECK_INT(WORK->mode, EMERALD_WAIT);
    CHECK_INT(draws, 0);
}

TEST(it_looks_for_its_stage_s_clear)
{
    static const struct {
        int stage, sonic, tails;
    } flags[3] = {
        {STAGE_WINDY, FLAG_SONIC_CLEAR_WINDY, FLAG_TAILS_CLEAR_WINDY},
        {STAGE_ICECAP, FLAG_SONIC_CLEAR_ICECAP, FLAG_TAILS_CLEAR_ICECAP},
        {STAGE_CASINO, FLAG_SONIC_CLEAR_CASINO, FLAG_TAILS_CLEAR_CASINO}};
    int i;

    for (i = 0; i < 3; i++) {
        stage = flags[i].stage;
        character = CHARACTER_SONIC;
        begin();
        CHECK_INT(VARS(WORK)->clear_flag, flags[i].sonic);
        character = CHARACTER_TAILS;
        begin();
        CHECK_INT(VARS(WORK)->clear_flag, flags[i].tails);
    }
}

TEST(sonic_ends_the_stage_at_it)
{
    begin();
    character = CHARACTER_SONIC;
    casino_emerald_step(SELF);
    CHECK_FLOAT(reach, 21.0F);
    CHECK_LOG("%s", "");
    reacher = 2; /* player 1 alone does not */
    casino_emerald_step(SELF);
    CHECK_LOG("%s", "");
    reacher = 1;
    casino_emerald_step(SELF);
    CHECK_LOG("clear;");
    CHECK_INT(WORK->mode, EMERALD_TAKEN);
    CHECK_INT(draws, 3); /* still drawn as it's taken */
    casino_emerald_step(SELF);
    CHECK_LOG("%s", "");
    CHECK_INT(draws, 3);
}

TEST(tails_races_for_it)
{
    for (reacher = 1; reacher <= 2; reacher++) {
        begin();
        character = CHARACTER_TAILS;
        casino_emerald_step(SELF);
        CHECK_LOG(reacher == 1 ? "won;clear;" : "lost;clear;");
        CHECK_INT(WORK->mode, EMERALD_TAKEN);
    }
}

TEST(a_cleared_stage_has_a_capsule_instead)
{
    begin();
    cleared = TRUE;
    reacher = 1;
    casino_emerald_step(SELF);
    CHECK_INT(WORK->mode, EMERALD_CAPSULE);
    CHECK_INT(draws, 0);
    CHECK_LOG("%s", "");
    capsule_there = &units[9].task; /* one stands already */
    casino_emerald_step(SELF);
    CHECK_INT(made, 1);
    capsule_there = NULL;
    casino_emerald_step(SELF);
    CHECK_INT(made, 2);
    CHECK_PTR(MADE(0)->task.step, capsule_start);
    CHECK_VEC(MADE(0)->body.work.pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(WORK->mode, EMERALD_TAKEN);
}

TEST(its_color_picks_its_model_and_glow)
{
    static const Float colors[5] = {0.0F, 1.0F, 2.0F, 3.0F, 1.9F};
    static NJS_OBJECT *const objects[5] = {
        &casino_emerald_blue_object, &casino_emerald_white_object,
        &casino_emerald_green_object, &casino_emerald_white_object,
        &casino_emerald_white_object};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        draws = 0;
        WORK->scl.y = colors[i];
        casino_emerald_step(SELF);
        CHECK_PTR(drawn[0].what, objects[i]);
        CHECK_VEC(drawn[0].at, 10.0F, 30.0F, 30.0F, 0.0F);
        CHECK_VEC(glow_at, 10.0F, 35.0F, 30.0F, 0.0F);
        CHECK_INT(frame, i == 3 ? 2 : (int)colors[i]);
        CHECK_NEAR(bright, 0.8F, 1e-6F);
        CHECK_INT(PULSE(WORK), (int)(colors[i] + 2.0F));
    }
    CHECK_POPPED();
    PULSE(WORK) = 90; /* degrees */
    casino_emerald_step(SELF);
    CHECK_NEAR(bright, 1.0F, 1e-4F);
    PULSE(WORK) = 270;
    casino_emerald_step(SELF);
    CHECK_NEAR(bright, 0.6F, 1e-4F);
}

TEST(the_editor_marks_its_reach)
{
    begin();
    editing = TRUE;
    reacher = 1;
    casino_emerald_step(SELF);
    CHECK(strstr(world_log, "<- SCALE") != NULL);
    CHECK(strstr(world_log, "<- COLOR") != NULL);
    CHECK(strstr(world_log, "clear") == NULL);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &marker_object);
    CHECK_VEC(drawn[0].x, 1.5F, 0.0F, 0.0F, 1e-5F);
    leaves = TRUE;
    casino_emerald_step(SELF);
    CHECK_INT(draws, 2);
}
