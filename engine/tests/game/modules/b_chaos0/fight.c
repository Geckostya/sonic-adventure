/* modules/b_chaos0/fight.c: when Chaos 0 attacks, what he does next, his
 * hurts and which shapes each mode turns on */
#include "check.h"

#include "b_chaos0/fight.c"

#include "modules/b_chaos0/fight.h"

static void walking(Float health, Float distance)
{
    fight_begin();
    chaos.health = health;
    chaos.flags = CHAOS0_CAN_ATTACK;
    boss_body.mode = boss_next_mode = BOSS_WALK;
    hero.pos.x = distance;
}

static void choose(void)
{
    chaos0_choose_attack(&boss_body, &boss_motion, &chaos);
}

TEST(he_attacks_at_once_within_30)
{
    walking(3.0F, 30.0F);
    choose();
    CHECK_INT(boss_next_mode, BOSS_WALK);
    CHECK_INT(boss_repeats, 0);
    CHECK_INT(boss_attack_checks, 1);
    hero.pos.x = 29.9F;
    choose();
    CHECK_INT(boss_next_mode, BOSS_PUNCH);
    CHECK_INT(boss_last_mode, BOSS_WALK);
    CHECK_INT(boss_return_mode, BOSS_WALK);
    CHECK_INT(boss_repeats, 2);
    CHECK_INT(boss_attack_checks, 2); /* the count goes on */
}

TEST(he_attacks_farther_off_after_180_checks)
{
    int i;

    walking(3.0F, 79.0F);
    for (i = 0; i < 180; i++) {
        choose();
    }
    CHECK_INT(boss_next_mode, BOSS_WALK);
    choose();
    CHECK_INT(boss_next_mode, BOSS_PUNCH);
    CHECK_INT(boss_attack_checks, 0);
    /* at 3, 80 is too far. at 2, 120 is */
    walking(3.0F, 80.0F);
    boss_attack_checks = 500;
    choose();
    CHECK_INT(boss_next_mode, BOSS_WALK);
    walking(2.0F, 119.0F);
    boss_attack_checks = 500;
    choose();
    CHECK_INT(boss_next_mode, BOSS_PUNCH);
    CHECK_INT(boss_return_mode, BOSS_SPIN);
    CHECK_INT(boss_repeats, 3);
    walking(2.0F, 120.0F);
    boss_attack_checks = 500;
    choose();
    CHECK_INT(boss_next_mode, BOSS_WALK);
}

TEST(he_never_attacks_off_the_ground)
{
    walking(1.0F, 1.0F);
    chaos.flags = 0;
    boss_attack_checks = 500;
    choose();
    CHECK_INT(boss_next_mode, BOSS_WALK);
    CHECK_INT(boss_attack_checks, 501);
}

TEST(an_attack_while_he_punches_asks_for_no_mode)
{
    walking(3.0F, 1.0F);
    boss_body.mode = BOSS_PUNCH;
    CHECK(chaos0_attack_due(&boss_body, &chaos, &hero, 80.0F));
    CHECK_INT(boss_next_mode, BOSS_WALK);
    /* and punching, he isn't asked at all */
    choose();
    CHECK_INT(boss_attack_checks, 1);
}

static void spin_ends(Float health, Float distance)
{
    walking(health, distance);
    boss_body.mode = boss_next_mode = BOSS_SPIN;
    choose();
    CHECK_INT(boss_next_mode, BOSS_SPIN); /* not until it ends */
    boss_body.submode = MODE_DONE;
    choose();
    CHECK_INT(boss_last_mode, BOSS_SPIN);
    CHECK_INT(boss_return_mode, BOSS_SPIN);
}

TEST(after_a_spin_he_walks_or_jumps_across)
{
    spin_ends(2.0F, 50.1F);
    CHECK_INT(boss_next_mode, BOSS_WALK);
    spin_ends(2.0F, 50.0F);
    CHECK_INT(boss_next_mode, BOSS_JUMP);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_ACROSS);
}

TEST(at_1_every_second_spin_ends_on_a_pole)
{
    chaos0_spins = 0;
    spin_ends(1.0F, 60.0F);
    CHECK_INT(boss_next_mode, BOSS_WALK);
    spin_ends(1.0F, 60.0F);
    CHECK_INT(boss_next_mode, BOSS_JUMP);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_POLE);
    spin_ends(1.0F, 40.0F);
    CHECK_INT(boss_next_mode, BOSS_JUMP);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_ACROSS);
}

TEST(beaten_he_chooses_nothing)
{
    walking(0.0F, 1.0F);
    boss_attack_checks = 500;
    choose();
    CHECK_INT(boss_attack_checks, 500);
    CHECK_INT(boss_next_mode, BOSS_WALK);
}

static Bool struck(int mode, int submode, Float height)
{
    walking(3.0F, 10.0F);
    boss_body.mode = boss_next_mode = mode;
    boss_body.submode = submode;
    boss_body.pos.y = height;
    boss_body.flags = COLLISION_DAMAGED;
    motion_flags = 0x7f;
    return chaos0_take_hit(&boss_body, &chaos);
}

TEST(a_hurt_melts_him_or_throws_him_down)
{
    CHECK(struck(BOSS_WALK, 2, 0.0F));
    CHECK_INT(boss_next_mode, BOSS_HIT);
    CHECK_INT(boss_last_mode, BOSS_WALK);
    CHECK_INT(boss_return_mode, BOSS_FLOW_ACROSS);
    CHECK_INT(motion_flags, 0x7c);
    CHECK(threw);
    CHECK_FLOAT(thrown.x, -2.0F);
    CHECK_FLOAT(thrown.y, 2.0F);
    CHECK_FLOAT(thrown.z, 0.0F);
    CHECK(struck(BOSS_PUNCH, 4, 0.0F)); /* his arm is out */
    CHECK_INT(boss_next_mode, BOSS_FALL);
    CHECK_INT(boss_return_mode, BOSS_PUNCH);
    CHECK(struck(BOSS_PUNCH, 2, 59.9F));
    CHECK_INT(boss_next_mode, BOSS_HIT);
    CHECK(struck(BOSS_PUNCH, 2, 60.0F)); /* up on a pole */
    CHECK_INT(boss_next_mode, BOSS_FALL);
}

TEST(unhurt_nothing_changes)
{
    walking(3.0F, 10.0F);
    motion_flags = 3;
    boss_body.flags = (Uint16)~COLLISION_DAMAGED;
    CHECK(!chaos0_take_hit(&boss_body, &chaos));
    CHECK_INT(motion_flags, 3);
    CHECK(!threw);
    CHECK_INT(boss_next_mode, BOSS_WALK);
}

/* the shapes on, a digit each */
static int shapes_on(int row)
{
    int i, on = 0;

    chaos0_set_shapes(&boss_body, row);
    for (i = 0; i < BOSS_SHAPES; i++) {
        on = (on * 10) + !(boss_shapes[i].flags & SHAPE_OFF);
    }
    return on;
}

TEST(each_row_turns_its_shapes_on)
{
    fight_begin();
    CHECK_INT(shapes_on(SHAPES_FORMED), 11000);
    CHECK_INT(shapes_on(SHAPES_PUNCH), 11010);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].size_y, 0.0F);
    CHECK_INT(shapes_on(SHAPES_SPIN), 11001);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].center.y, 5.0F);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].size_y, 5.0F);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].radius, 0.0F);
    CHECK_INT(shapes_on(SHAPES_BARRIER), 1100);
    CHECK_INT(shapes_on(SHAPES_FLAT), 1);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].center.y, 2.0F);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].size_y, 2.0F);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].radius, 5.0F);
    CHECK_INT(shapes_on(SHAPES_MELTING), 1000);
    CHECK_INT(shapes_on(SHAPES_NONE), 0);
    /* below 0, the row last given */
    CHECK_INT(shapes_on(SHAPES_BARRIER), 1100);
    CHECK_INT(shapes_on(-1), 1100);
}

/* his pose: each node at its number along x */
Bool pose_get_matrix(Uint32 node, NJS_MATRIX *matrix)
{
    njUnitMatrix(matrix);
    njTranslate(matrix, (Float)node, 0.0F, 0.0F);
    return TRUE;
}

static NJS_MATRIX hand_matrix;
static int trees;

NJS_MATRIX *tree_calc_matrices(NJS_MATRIX *matrix, NJS_OBJECT *object, int node)
{
    (void)matrix;
    CHECK_PTR(object, &chaos0_stretch_object);
    CHECK_INT(node, 7);
    njGetMatrix(&hand_matrix);
    return &hand_matrix;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &chaos0_stretch_object);
    trees++;
}

static NJS_MATRIX stack[16];

TEST(his_hands_follow_his_pose)
{
    fight_begin();
    njInitMatrix(stack, 16, 0);
    boss_body.pos.x = 5.0F;
    boss_body.pos.y = 2.0F;
    boss_body.ang.y = 0x8000; /* his figure's own way */
    chaos.figures = FIGURE_BODY;
    chaos0_hands[0].x = 77.0F;
    chaos0_arm_pose(&boss_body, &chaos);
    CHECK_FLOAT(chaos0_hands_last[0].x, 77.0F);
    CHECK_NEAR(chaos0_hands[0].x, 39.0F, 1e-3F);
    CHECK_NEAR(chaos0_hands[0].y, 11.5F, 1e-3F);
    CHECK_NEAR(chaos0_hands[1].x, 28.0F, 1e-3F);
    CHECK(boss_shapes[SHAPE_HAND].flags & SHAPE_OFF);
    CHECK_INT(trees, 0);
    /* the arm out without his body is no stretch */
    chaos.figures = FIGURE_STRETCH;
    chaos0_arm_pose(&boss_body, &chaos);
    CHECK_INT(trees, 0);
}

TEST(the_stretched_arm_reaches_by_the_pace)
{
    fight_begin();
    njInitMatrix(stack, 16, 0);
    boss_body.ang.y = 0x8000;
    chaos.figures = FIGURE_BODY | FIGURE_STRETCH;
    chaos.reach = 40.0F;
    chaos.motion.pace = 0.6F;
    boss_shapes[SHAPE_HAND].flags = SHAPE_OFF;
    chaos0_arm_pose(&boss_body, &chaos);
    CHECK_NEAR(chaos0_stretch_arm.scl[0], 4.0F, 1e-4F);
    CHECK_NEAR(dat_0c9262bc.scl[0], 0.25F, 1e-4F);
    CHECK_NEAR(dat_0c926514.scl[0], 0.25F, 1e-4F);
    CHECK(!(boss_shapes[SHAPE_HAND].flags & SHAPE_OFF));
    CHECK_NEAR(chaos0_hands[1].x, 26.0F, 1e-3F);
    CHECK_NEAR(boss_shapes[SHAPE_HAND].center.x, 26.0F, 1e-3F);
    CHECK_NEAR(boss_shapes[SHAPE_HAND].center.y, 9.5F, 1e-3F);
    /* off by atan(26 / 40) */
    CHECK_NEAR((Sint16)chaos.facing, -(Sint32)(33.0239F * 65536.0F / 360.0F),
               8);
    CHECK_INT(trees, 1);
}
