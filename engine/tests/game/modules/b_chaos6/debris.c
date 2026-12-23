/* modules/b_chaos6/debris.c: the pieces that fly out from the boss */
#include "check.h"

#include <ninja.h>

#include "b_chaos6/debris.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work body;
static NJS_OBJECT *drawn;
static NJS_POINT3 at, tip;
static int draws;

void draw_tree(NJS_OBJECT *object)
{
    drawn = object;
    at = placed(0.0F, 0.0F, 0.0F);
    tip = placed(0.0F, 1.0F, 0.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(&body, 0, sizeof body);
    body.pos.x = 100.0F;
    body.pos.y = 800.0F;
    body.pos.z = 300.0F;
    boss_work = &body;
    draws = 0;
}

TEST(each_kind_has_its_pieces)
{
    static const struct {
        int kind, first, last;
    } cases[] = {{0, 3, 6}, {1, 0, 2}, {-1, 0, 2}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        rolls[1] = 0.999F;
        chaos6_debris_scatter(cases[i].kind, 2);
        CHECK_INT(made, 2);
        CHECK_INT(VARS(CHILD(0))->piece, cases[i].first);
        CHECK_INT(VARS(CHILD(1))->piece, cases[i].last);
    }
}

TEST(they_spread_evenly_round_him)
{
    begin();
    chaos6_debris_scatter(1, 4);
    CHECK_INT(CHILD(0)->ang.y, 0);
    CHECK_NEAR((Float)CHILD(1)->ang.y, 16384.0F, 1.0F);
    CHECK_NEAR((Float)CHILD(3)->ang.y, 49152.0F, 1.0F);
    begin();
    no_tasks = TRUE;
    chaos6_debris_scatter(1, 4);
    CHECK_INT(made, 0);
    no_tasks = FALSE;
    chaos6_debris_scatter(1, 0);
    CHECK_INT(made, 0);
}

TEST(a_piece_starts_out_and_up_from_him)
{
    begin();
    chaos6_debris_scatter(1, 4);
    STEP_CHILD(0);
    /* 30 out, tilted 28.125 degrees, and 10 above that */
    CHECK_AT(CHILD(0)->pos, 126.458F, 824.142F, 300.0F);
    CHECK_NEAR(children[0].motion.speed.x, 0.66144F, 1e-4F);
    CHECK_NEAR(children[0].motion.speed.y, 0.35355F, 1e-4F);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.0F);
    CHECK_INT(CHILD(0)->ang.x, 0);
    STEP_CHILD(1);
    CHECK_AT(CHILD(1)->pos, 100.0F, 824.142F, 273.542F);
    CHECK_INT(draws, 0);
}

/* the tilt's turn reads rand twice, and the second counts */
TEST(luck_changes_its_tilt_and_size)
{
    begin();
    chaos6_debris_scatter(1, 1);
    roll = 0;
    rolls[1] = 0.5F; /* 15 degrees more */
    rolls[2] = 0.5F; /* 37.5 out */
    rolls[3] = 0.5F; /* 12.5 up */
    rolls[4] = 0.5F; /* a speed of .9375 */
    rolls[5] = 0.25F; /* a quarter turn about x */
    rolls[6] = 0.5F;
    rolls[7] = 0.5F;
    STEP_CHILD(0);
    CHECK_AT(CHILD(0)->pos, 127.38F, 838.12F, 300.0F);
    CHECK_NEAR(children[0].motion.speed.x, 0.6845F, 1e-3F);
    CHECK_NEAR(children[0].motion.speed.y, 0.6406F, 1e-3F);
    CHECK_INT(CHILD(0)->ang.x, 0x4000);
    CHECK_INT(CHILD(0)->ang.z, 0x8000);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.25F);
}

TEST(a_piece_tumbles_and_falls_below_the_deck)
{
    int count = 0;

    begin();
    chaos6_debris_scatter(1, 1);
    STEP_CHILD(0);
    CHILD(0)->ang.x = 0x4000 - 512;
    CHILD(0)->ang.z = -512;
    CHILD(0)->scl.x = 2.0F;
    STEP_CHILD(0);
    CHECK_PTR(drawn, &chaos6_debris_0_object);
    CHECK_AT(CHILD(0)->pos, 127.119F, 824.469F, 300.0F);
    CHECK_AT(at, 127.119F, 824.469F, 300.0F);
    CHECK_AT(tip, 127.119F, 824.469F, 302.0F); /* up turned to z */
    CHECK_NEAR(children[0].motion.speed.y, 0.32633F, 1e-4F);
    while (killed == 0) {
        STEP_CHILD(0);
        CHECK(++count < 500);
    }
    CHECK(CHILD(0)->pos.y < 744.0F);
    CHECK(CHILD(0)->pos.y > 740.0F);
    CHECK_INT(draws, count); /* the last step draws none */
}
