/* modules/b_egm2/parts.c: where the Egg Walker's twenty shapes are, and when
 * his feet attack */
#include "check.h"

#include "b_egm2/parts.c"

#define OWN_PARTS
#include "modules/b_egm2/walker.h"

/* each node n along x, and 100 up */
Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    memcpy(out, &_unit_matrix_, sizeof *out);
    (*out)[12] = (Float)node;
    (*out)[13] = 100.0F;
    return TRUE;
}

static void begin(void)
{
    walker_begin(EGG_WALKER_WALK);
    memset(part_positions, 0, sizeof part_positions);
    memset(part_ups, 0, sizeof part_ups);
    boss_body.pos.x = 10.0F;
    boss_body.pos.y = 0.0F;
    boss_body.pos.z = 20.0F;
}

TEST(the_parts_go_by_their_nodes)
{
    int i;

    begin();
    boss_body.ang.y = 0x8000; /* as the disc has him */
    egg_walker_parts_update(&boss);
    for (i = 0; i < PARTS; i++) {
        if (parts[i].on_turret) {
            continue;
        }
        CHECK_NEAR(egg_walker_part_pos(i)->x,
                   10.0F + parts[i].node + parts[i].offset.x, 1e-3F);
        CHECK_NEAR(egg_walker_part_pos(i)->y, 100.0F + parts[i].offset.y,
                   1e-3F);
        CHECK_NEAR(egg_walker_part_pos(i)->z, 20.0F + parts[i].offset.z, 1e-3F);
        CHECK_NEAR(part_ups[i].y, 1.0F, 1e-3F);
        CHECK_FLOAT(walker_shapes[i].center.x, egg_walker_part_pos(i)->x);
        CHECK_FLOAT(walker_shapes[i].center.y, egg_walker_part_pos(i)->y);
        CHECK_FLOAT(walker_shapes[i].center.z, egg_walker_part_pos(i)->z);
    }
    CHECK_FLOAT((*egg_walker_body_matrix())[13], 100.0F);
    CHECK_INT(allocated, given_back);
    boss_body.ang.y = 0; /* and turned about */
    egg_walker_parts_update(&boss);
    CHECK_NEAR(egg_walker_part_pos(6)->x, 10.0F - 8.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(10)->z, 20.0F - 15.0F, 0.01F);
}

TEST(three_parts_go_round_with_the_turret)
{
    begin();
    boss_body.ang.y = 0x8000;
    egg_walker_parts_update(&boss);
    CHECK_NEAR(egg_walker_part_pos(PART_COCKPIT)->x, 10.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(PART_COCKPIT)->y, 96.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(PART_COCKPIT)->z, 35.0F, 0.01F);
    walker.turret_yaw = 0x4000;
    egg_walker_parts_update(&boss);
    CHECK_NEAR(egg_walker_part_pos(PART_COCKPIT)->x, -5.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(PART_COCKPIT)->z, 20.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(18)->x, 25.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(18)->y, 114.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(18)->z, 40.0F, 0.01F);
    CHECK_NEAR(egg_walker_part_pos(19)->z, 0.0F, 0.01F);
}

/* each of the three pops a matrix more than it pushed */
TEST(the_turret_parts_take_three_matrices_too_many)
{
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        njPushMatrix(&_unit_matrix_);
    }
    egg_walker_parts_update(&boss);
    CHECK(njPopMatrix(1));
    CHECK(njPopMatrix(1));
    CHECK(!njPopMatrix(1));
}

TEST(a_foot_over_player_0_attacks)
{
    int i;

    begin();
    hero.pos.y = 50.0F;
    for (i = PART_FEET; i < PART_FEET + FEET; i++) {
        walker_shapes[i].center.y = foot_heights[i - PART_FEET] + 55.1F;
        walker_shapes[i].levels = SHAPE_GUARD;
    }
    egg_walker_feet_attack(&boss_body);
    for (i = 0; i < PARTS; i++) {
        CHECK_INT(walker_shapes[i].levels,
                  i >= 6 && i < 14 ? SHAPE_GUARD | SHAPE_ATTACK : 0);
        walker_shapes[i].center.y -= 0.2F;
    }
    egg_walker_feet_attack(&boss_body);
    for (i = PART_FEET; i < PART_FEET + FEET; i++) {
        CHECK_INT(walker_shapes[i].levels, SHAPE_GUARD);
    }
}
