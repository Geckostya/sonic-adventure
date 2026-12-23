/* modules/al_race/palm_coconut.c: the coconut a palm drops */
#include "check.h"

#include "al_race/palm_coconut.c"

#include "things.h"

#define CHAO (&players[0].task)
#define NUT PALM_COCONUT(thing(0))

NJS_VECTOR coconut_speed;
static Bool bouncing = TRUE;
static Float after; /* the fall's speed after a bounce */

Bool object_bounce(NJS_POINT3 *pos, NJS_VECTOR *speed, NJS_VECTOR *bounce,
                   Float offset)
{
    CHECK_FLOAT(offset, 2.7F);
    speed->y = after;
    return bouncing;
}

static void begin(struct task *owner)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct angles ang = {5, 0, 0};

    world_begin();
    /* palm_coconut_create stores pos and ang at a 32-bit build's offsets */
    palm_coconut_kind.lane = 6;
    palm_coconut_kind.pos = &pos;
    palm_coconut_kind.ang = &ang;
    palm_coconut_kind.owner = owner;
    scenery_add(&palm_coconut_desc, &palm_coconut_kind);
    CHECK_VEC(thing(0)->work->pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(NUT->lane, 6);
}

static void step(void)
{
    palm_coconut_step(thing(0));
}

/* at rest and touched */
static void touched(void)
{
    begin(CHAO);
    bouncing = FALSE;
    step();
    hitter = CHAO;
    step();
    CHECK_INT(NUT->mode, PALM_COCONUT_TOUCHED);
    world_log[0] = 0;
}

TEST(a_coconut_falls_forward_and_spins)
{
    int i;

    for (i = 0; i < 300; i++) {
        begin(CHAO);
        added = 0;
        CHECK(NUT->speed.x >= -0.5F && NUT->speed.x < -0.25F);
        CHECK_INT(NUT->spin, (Angle)(NUT->speed.x * -364.0F));
    }
    step();
    step();
    CHECK_INT(thing(0)->work->ang.z, 2 * NUT->spin);
}

TEST(a_landing_sounds)
{
    begin(CHAO);
    NUT->speed.y = -1.0F;
    after = 0.5F;
    step();
    CHECK_LOG("near %d;", SE_COCONUT_BOUNCE);
    step(); /* going up */
    CHECK_LOG("%s", "");
    NUT->speed.y = -1.0F;
    after = -1.1F;
    step();
    CHECK_LOG("%s", "");
}

TEST(at_rest_it_calls_its_chao)
{
    NJS_POINT3 pos;

    begin(CHAO);
    bouncing = FALSE;
    place(&thing(0)->work->pos, 7.0F, 8.0F, 9.0F);
    step();
    CHECK_LOG("ask %d 1;", ITEM_GO_TO);
    CHECK_INT(NUT->mode, PALM_COCONUT_LYING);
    CHECK_INT(palm_coconut_get_rest(&pos, 6), 1);
    CHECK_VEC(pos, 7.0F, 8.0F, 9.0F, 0.0F);
    CHECK_INT(palm_coconut_get_rest(&pos, 8), 0);
    CHECK_INT(palm_coconut_get_rest(&pos, -1), 0);
    CHECK_INT(palm_coconut_get_rest(NULL, 6), 0);
    hitter = SELF;
    step();
    CHECK_INT(NUT->mode, PALM_COCONUT_LYING);
    hitter = CHAO;
    hears = 0;
    step();
    CHECK_INT(NUT->mode, PALM_COCONUT_LYING);
    hears = 1;
    step();
    CHECK_INT(NUT->mode, PALM_COCONUT_TOUCHED);
}

TEST(with_no_chao_it_is_left)
{
    begin(NULL);
    bouncing = FALSE;
    step();
    CHECK_INT(NUT->mode, PALM_COCONUT_LEFT);
    step();
    CHECK_INT(NUT->mode, PALM_COCONUT_LEFT);
}

TEST(only_a_touched_coconut_is_eaten)
{
    begin(CHAO);
    CHECK_INT(palm_coconut_tell(thing(0), CHAO, PALM_COCONUT_EAT), 0);
    CHECK_INT(palm_coconut_tell(thing(0), CHAO, PALM_COCONUT_EATEN), 0);
    added = 0;
    touched();
    CHECK_INT(palm_coconut_tell(thing(0), SELF, PALM_COCONUT_EAT), 0);
    CHECK_INT(palm_coconut_tell(thing(0), CHAO, PALM_COCONUT_EAT), 1);
    CHECK_INT(palm_coconut_tell(thing(0), CHAO, PALM_COCONUT_EATEN), 1);
    CHECK_LOG("kill;");
    palm_coconut_destroy(thing(0));
    CHECK_LOG("%s", "");
}

TEST(eating_shrinks_it_then_blinks_it)
{
    static const struct {
        int until;
        Float scale;
    } parts[] = {{15, 1.0F}, {30, 0.75F}, {45, 0.5F}, {46, -1.0F},
                 {48, 0.5F}, {50, -1.0F}, {52, 0.5F}, {54, -1.0F},
                 {56, 0.5F}, {58, -1.0F}, {60, 0.5F}, {61, -1.0F},
                 {63, 0.5F}};
    int i = 0, part;

    touched();
    palm_coconut_tell(thing(0), CHAO, PALM_COCONUT_EAT);
    for (part = 0; part < 13; part++) {
        for (; i < parts[part].until; i++) {
            step();
            CHECK_FLOAT(thing(0)->work->scl.x, parts[part].scale);
            if (i < 60) {
                CHECK_LOG("%s", i & 8 ? "near 620;" : "");
            }
            world_log[0] = 0;
        }
    }
    draws = 0;
    thing(0)->work->scl.x = -1.0F;
    palm_coconut_draw(thing(0));
    CHECK_INT(draws, 0);
    thing(0)->work->scl.x = 0.5F;
    palm_coconut_draw(thing(0));
    CHECK_INT(draws, 1);
    CHECK(drawn[0].y.y > 0.4F);
    CHECK_POPPED();
}

TEST(its_end_lets_its_chao_go)
{
    begin(CHAO);
    palm_coconut_destroy(thing(0));
    CHECK_LOG("ask 0 1;");
}

#if !defined(_WIN64) && !defined(__LP64__)
/* pos and ang go by their offsets on the console, which only a 32-bit build
 * shares */
TEST(what_a_palm_drops_starts_where_it_says)
{
    NJS_POINT3 pos = {7.0F, 8.0F, 9.0F};
    struct angles ang = {5, 6, 7};

    world_begin();
    palm_coconut_create(3, &pos, &ang, CHAO);
    CHECK_PTR(palm_coconut_kind.pos, &pos);
    CHECK_PTR(palm_coconut_kind.ang, &ang);
    CHECK_VEC(thing(0)->work->pos, 7.0F, 8.0F, 9.0F, 0.0F);
    CHECK_INT(NUT->lane, 3);
    CHECK_PTR(NUT->owner, CHAO);
}
#endif
