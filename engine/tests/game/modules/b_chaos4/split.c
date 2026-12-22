/* modules/b_chaos4/split.c: Chaos 4 splits into four pieces that hop after
 * player 0, then gathers again */
#include "check.h"

#include "b_chaos4/split.c"

#define OWN_TASK_KILL
#include "modules/b_chaos4/chaos4.h"

#include "modules/b_chaos0/children.h"

static NJS_MATRIX stack[16];
static struct task_work eye;
static int splashes, looks, trails;
static NJS_POINT3 splash_at;

void chaos4_splash_create(NJS_POINT3 *pos)
{
    splash_at = *pos;
    splashes++;
}

void chaos4_camera_look_at(NJS_POINT3 *pos)
{
    CHECK(pos != NULL);
    looks++;
}

void chaos_effect_trail(NJS_POINT3 *from, NJS_POINT3 *to, int count)
{
    CHECK_PTR(from, to);
    CHECK_INT(count, 1);
    trails++;
}

void chaos4_emeralds_create(void)
{
    say("emeralds;");
}

void chaos_emerald_return_all(void)
{
    say("emeralds back;");
}

static void begin(void)
{
    swamp_begin(BOSS_SPLIT);
    children_begin();
    njInitMatrix(stack, 16, 0);
    splashes = looks = trails = 0;
    chaos4_pos = &boss_body.pos;
    camera_work = &eye;
    brain_shown = 1;
}

static int split_until(int submode)
{
    int steps = 0;

    do {
        chaos4_split(&boss_body, &boss_motion, &chaos);
        CHECK(++steps < 500);
    } while (boss_body.submode != submode);
    return steps;
}

TEST(he_splits_into_four_and_gathers)
{
    int i;

    begin();
    own.draw = DRAW_BODY;
    boss_body.pos.y = 12.0F;
    chaos4_split(&boss_body, &boss_motion, &chaos);
    CHECK_LOG("shapes 1;ripple;emeralds;");
    CHECK_INT(own.draw, DRAW_BLOB);
    CHECK_FLOAT(boss_body.scl.x, 1.0F);
    CHECK_FLOAT(chaos.target.y, 20.0F);
    CHECK_INT(brain_shown, 0);
    CHECK_INT(split_until(SPLIT_PIECES), 120);
    CHECK_LOG("shapes 0;");
    CHECK_INT(own.draw, 0);
    CHECK_INT(made, 4);
    CHECK_FLOAT(CHILD(3)->pos.y, 0.0F);
    CHECK_INT(((struct split_piece *)children[3].task.extra)->index, 3);
    for (i = 0; i < 300; i++) { /* he waits for the pieces */
        chaos4_split(&boss_body, &boss_motion, &chaos);
    }
    CHECK_INT(boss_body.submode, SPLIT_PIECES);
    boss_body.submode = SPLIT_GATHER;
    split_until(SPLIT_WAIT);
    CHECK_INT(split_until(SPLIT_FORM), 91);
    CHECK_LOG("shapes 1;emeralds back;");
    CHECK_INT(own.draw, DRAW_BLOB);
    CHECK_FLOAT(boss_body.scl.x, 0.0F);
    CHECK_INT(split_until(SPLIT_START), 151);
    CHECK_NEAR(boss_body.scl.z, 151.0F / 150.0F, 1e-3F);
    CHECK_INT(own.draw, DRAW_BODY);
    CHECK_INT(brain_shown, 1);
    MODES(BOSS_SWIM, BOSS_SPLIT);
}

static struct split_piece *piece_begin(int index)
{
    begin();
    roll_all(0.31F); /* no trail */
    split_piece_create(&boss_body, index);
    return children[0].task.extra;
}

/* step the piece until its mode, and give the steps */
static int piece_until(int mode)
{
    int steps = 0;

    do {
        STEP_CHILD(0);
        CHECK(++steps < 1000);
    } while (CHILD(0)->mode != mode);
    return steps;
}

TEST(a_piece_is_thrown_out_and_waits_its_turn)
{
    struct split_piece *piece = piece_begin(2);

    CHECK_NEAR(piece_until(PIECE_WAIT), 37, 1); /* up 3 and down again */
    CHECK_FLOAT(CHILD(0)->pos.y, 0.0F);
    CHECK_NEAR(CHILD(0)->pos.z, 36.0F, 1.0F);
    CHECK_FLOAT(CHILD(0)->pos.x, 0.0F);
    CHECK_FLOAT(piece->speed.z, 0.0F);
    CHECK_INT(piece_until(PIECE_HOPPING), 121); /* 60 for each before it */
    CHECK_NEAR(piece->speed.y, 3.0F, 1e-5F);
    piece = piece_begin(0);
    piece_until(PIECE_WAIT);
    CHECK(CHILD(0)->pos.x > 35.0F);
    CHECK_INT(piece_until(PIECE_HOPPING), 1);
    piece = piece_begin(1);
    STEP_CHILD(0);
    CHECK_FLOAT(CHILD(0)->pos.x, -1.0F);
    CHECK_INT(CHILD(0)->ang.y & 0xffff, 0x8000);
    piece = piece_begin(3);
    STEP_CHILD(0);
    CHECK_FLOAT(piece->speed.z, -1.0F);
}

TEST(a_piece_hops_three_times_at_player_0)
{
    struct split_piece *piece = piece_begin(3);
    int i;

    CHILD(0)->mode = PIECE_HOPPING;
    CHILD(0)->pos.y = 20.0F;
    piece->speed.y = -1.0F;
    STEP_CHILD(0);
    CHECK_LOG("sound 16e;splash 64 1.5 0;");
    CHECK_FLOAT(piece->speed.x, 2.5F);
    CHECK_FLOAT(piece->speed.y, 1.5F);
    CHECK_INT(looks, 1);
    CHECK_INT(trails, 0);
    CHECK_INT(splashes, 1); /* he is over 19 */
    CHECK_FLOAT(splash_at.y, 20.0F);
    CHECK_NEAR(splash_at.x, CHILD(0)->pos.x - 1.9F, 0.01F);
    CHECK(piece->wobble_speed.x > 0.0F && piece->wobble_speed.y < 0.0F);
    hero.pos.x = CHILD(0)->pos.x;
    hero.pos.z = 1000.0F;
    for (i = 0; PIECE_VARS(CHILD(0))->landings == 1; i++) {
        CHECK(i < 100);
        STEP_CHILD(0);
    }
    CHECK_NEAR(piece->speed.z, 0.75F, 0.01F); /* then it only steers */
    CHECK_NEAR(piece->speed.x, 1.75F, 0.1F);
    for (; CHILD(0)->mode == PIECE_HOPPING; i++) {
        CHECK(i < 200);
        STEP_CHILD(0);
    }
    CHECK_INT(PIECE_VARS(CHILD(0))->landings, 4);
    CHECK_INT(CHILD(0)->mode, PIECE_SINK);
    piece_until(PIECE_SUNK);
    CHECK_FLOAT(piece->speed.x, 0.0F);
    CHECK_INT(boss_body.submode, SPLIT_GATHER); /* the last to sink */
}

TEST(only_the_last_piece_gathers_him)
{
    piece_begin(2);
    boss_body.submode = SPLIT_PIECES;
    CHILD(0)->mode = PIECE_SINK;
    CHILD(0)->pos.y = -20.0F;
    STEP_CHILD(0);
    CHECK_INT(CHILD(0)->mode, PIECE_SUNK);
    CHECK_INT(boss_body.submode, SPLIT_PIECES);
    STEP_CHILD(0);
    CHECK_INT(killed, 0);
    boss_body.submode = SPLIT_GATHER;
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
    CHECK_INT(made, 101);
    CHECK_PTR(children[100].task.step, return_drop_step);
}

TEST(a_drop_flows_back_to_him)
{
    struct return_drop *drop;
    int i;

    begin();
    boss_body.pos.x = 100.0F;
    roll_all(0.0F);
    rolls[2] = 0.5F;
    return_drop_create(&hero.pos, &boss_body.pos);
    drop = children[0].task.extra;
    CHILD(0)->pos.x = 0.0F;
    STEP_CHILD(0);
    CHECK_FLOAT(drop->speed.z, 2.5F);
    CHECK_FLOAT(drop->speed.x, 0.0F);
    CHECK_INT(DROP_VARS(CHILD(0))->timer, 150);
    STEP_CHILD(0);
    CHECK_NEAR(drop->speed.z, 2.325F, 1e-4F);
    CHECK_NEAR(drop->speed.x, 0.1F, 1e-5F);
    CHECK_NEAR(CHILD(0)->pos.x, 0.1F, 1e-5F);
    for (i = 1; CHILD(0)->mode == DROP_FLOW; i++) {
        CHECK(i < 200);
        STEP_CHILD(0);
    }
    CHECK_INT(i, 151);
    CHECK_INT(killed, 0);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
    no_memory = TRUE;
    return_drop_create(&hero.pos, &boss_body.pos);
    CHECK_INT(killed, 2);
}
