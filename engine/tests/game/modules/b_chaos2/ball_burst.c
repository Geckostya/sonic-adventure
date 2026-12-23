/* modules/b_chaos2/ball.c: the ball bursts into drops and a core, and the
 * drops crawl back */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/ball.c"

#include "modules/b_chaos2/ball_world.h"

#define DROP_OF(i) ((struct drop *)children[i].task.extra)
#define CORE_TASK DROPS
#define FLASH_TASK (DROPS + 1)
#define SPEED(i) children[i].motion.speed

static void burst(int count)
{
    while (count-- > 0) {
        chaos2_burst(&boss, &body, &chaos, &chaos);
    }
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

static void begin(void)
{
    world_begin(BOSS_BURST);
    hero.pos.x = 1000.0F;
    chaos.figures = FIGURE_BALL;
    burst_phase = 0;
    burst_wobble = 0.0F;
    core_work = NULL;
    burst(1);
    roll_all(0.5F);
    rolls[0] = 0.0F; /* the first drop starts unturned about z */
    roll = 0;
}

/* start a drop, and put it at (x, y, z) flying straight up */
static void fly(Float x, Float y, Float z)
{
    begin();
    step(0, 1);
    CHILD(0)->pos.x = x;
    CHILD(0)->pos.y = y;
    CHILD(0)->pos.z = z;
    SPEED(0).x = SPEED(0).z = 0.0F;
    SPEED(0).y = 1.0F;
    splashes = 0;
}

/* ---- the burst ---------------------------------------------------------- */

TEST(it_bursts_into_24_drops_and_a_core)
{
    int i;

    begin();
    CHECK_INT(made, DROPS + 4);
    for (i = 0; i < DROPS; i++) {
        CHECK_PTR(children[i].task.step, drop_step);
        CHECK_NEAR(CHILD(i)->pos.y, 19.591F, 1e-3F);
        CHECK_INT(DROP_OF(i)->heading, 0);
    }
    CHECK_PTR(children[CORE_TASK].task.step, core_step);
    CHECK_FLOAT(CHILD(CORE_TASK)->pos.y, 0.0F);
    CHECK_PTR(children[FLASH_TASK].task.step, chaos2_flash_step);
    CHECK_NEAR(CHILD(FLASH_TASK)->pos.y, 19.591F, 1e-3F);
    CHECK_PTR(children[DROPS + 2].task.step, chaos2_blight_step);
    CHECK_FLOAT(CHILD(DROPS + 2)->scl.y, 1.0F);
    CHECK_PTR(children[DROPS + 3].task.step, chaos2_light_step);
    CHECK_INT(chaos.figures, 0);
    CHECK_INT(chaos.flags, CHAOS_NO_BEADS);
    CHECK_INT(shapes_row, SHAPES_NONE);
    CHECK_INT(brain_shown, 0);
    CHECK_INT(played[0x15a], 1);
    CHECK_FLOAT(chaos.scale.x, 0.0F);
}

TEST(drops_head_within_ninety_degrees_of_the_player)
{
    world_begin(BOSS_BURST);
    to_player = 0x2000;
    roll_all(0.5F);
    rolls[0] = 0.0F;
    rolls[1] = 0.25F;
    rolls[2] = 0.75F;
    burst(1);
    CHECK_NEAR((Float)DROP_OF(0)->heading, 24576.0F, 1.5F);
    CHECK_NEAR((Float)DROP_OF(1)->heading, 16384.0F, 1.5F);
    CHECK_NEAR((Float)DROP_OF(2)->heading, 0.0F, 1.5F);
    CHECK_INT(DROP_OF(3)->heading, 0x2000);
}

TEST(five_blights_and_one_light_start)
{
    int i;

    begin();
    for (i = 1; i <= 400; i++) {
        burst(1);
        CHECK_INT(made, DROPS + 4 + (i / 61 < 4 ? i / 61 : 4));
    }
    CHECK_PTR(children[DROPS + 7].task.step, chaos2_blight_step);
}

TEST(the_puddle_grows_with_the_drops_that_are_back)
{
    begin();
    drops_left = 6;
    burst(1);
    CHECK_NEAR(chaos.scale.x, 1.5F, 1e-4F);
    CHECK_NEAR(chaos.scale.y, 1.5F, 1e-4F);
    CHECK_INT(chaos.figures, 0);
    puddle_joined = 1;
    burst_phase = 0;
    burst(1);
    CHECK_INT(puddle_joined, 0);
    CHECK_INT(chaos.figures, FIGURE_PUDDLE);
    {
        Float wave = 0.15F * 0.92F * 0.42262F;

        CHECK_NEAR(chaos.scale.x, 1.5F * (1.0F + wave) * (1.0F + wave), 1e-3F);
        CHECK_FLOAT(chaos.scale.z, chaos.scale.x);
        CHECK_NEAR(chaos.scale.y, 1.5F * (1.0F + wave) * (1.0F - wave), 1e-3F);
    }
    puddle_joined = 1; /* still wobbling, it doesn't start again */
    burst(1);
    CHECK_NEAR(burst_wobble, 0.15F * 0.92F * 0.92F, 1e-5F);
}

TEST(it_ends_once_all_are_back)
{
    begin();
    drops_left = 1;
    burst(1);
    CHECK_INT(childless, 0);
    drops_left = 0;
    burst(1);
    CHECK_INT(childless, 1);
    CHECK_INT(boss_next_mode, BOSS_FORM);
    CHECK_INT(boss_last_mode, BOSS_BURST);
    CHECK_INT(boss_return_mode, BOSS_LEAP);
    CHECK_INT(body.submode, MODE_DONE);
}

/* ---- a drop ------------------------------------------------------------- */

TEST(a_drop_starts_by_the_ball_and_hops)
{
    begin();
    step(0, 1);
    /* 14.5 out, less a step of its hop */
    CHECK_AT(CHILD(0)->pos, 14.5F + 0.2259F, 19.591F + 0.8765F, 0.0F);
    CHECK_FLOAT(DROP_OF(0)->size, 3.0625F);
    CHECK_NEAR(SPEED(0).y, 0.9037F - 0.0272F, 1e-3F);
    CHECK_NEAR(SPEED(0).x, 0.2259F, 1e-3F);
    CHECK_NEAR(SPEED(0).z, 0.0F, 1e-4F);
    CHECK_INT(children[0].collision.count, 2);
    CHECK_INT(children[0].collision.kind, COLLISION_ITEM);
    CHECK_FLOAT(children[0].shapes[0].radius, 3.0625F);
    CHECK_FLOAT(children[0].shapes[1].radius, 3.0625F);
    CHECK_FLOAT(children[0].shapes[0].center.y, 3.0625F);
    CHECK_INT(splashes, 1);
    CHECK_INT(splash_count, 8);
    CHECK_FLOAT(splash_size, 4.0F);
    CHECK_INT(registered, 1);
    CHECK_INT(played[0x158], 0); /* a known bug mutes its hops */
}

TEST(a_drop_lands_five_times_then_crawls_back)
{
    int count = 0;

    begin();
    CHILD(0)->pos.x = -40.0F; /* so it lands short of the edge */
    step(0, 1);
    while (CHILD(0)->mode != DROP_LAND) {
        int before = splashes;

        step(0, 1);
        CHECK(++count < 600);
        if (splashes > before && CHILD(0)->mode == DROP_HOP) {
            CHECK_INT(splash_count, 6);
            CHECK_NEAR(splash_size, 3.0625F * 0.3F, 1e-4F);
        }
    }
    CHECK_INT(DROP_OF(0)->bounces, 5);
    CHECK_INT(splashes, 6);
    CHECK_INT(splash_count, 8);
    CHECK_NEAR(splash_size, 3.0625F * 0.6F, 1e-4F);
    CHECK(CHILD(0)->pos.x > 40.0F && CHILD(0)->pos.x < 80.0F);
    CHILD(0)->pos.x = 12.0F;
    CHILD(0)->pos.z = 16.0F; /* 20 from the boss */
    step(0, 1);
    CHECK_AT(CHILD(0)->pos, 11.85F, 0.0F, 15.8F);
    CHECK_FLOAT(children[0].shapes[0].center.y, 0.0F);
    CHECK_PTR(tree, &chaos_blob);
    step(0, 38);
    CHECK_INT(CHILD(0)->mode, DROP_CRAWL);
    CHECK_INT(drops_left, 24);
    step(0, 4);
    CHECK_INT(drops_left, 23);
    CHECK_INT(puddle_joined, 1);
    CHECK_INT(played[0x15b], 1);
    count = 0;
    while (destroyed == 0) {
        step(0, 1);
        CHECK(++count < 200);
    }
    CHECK_NEAR((Float)count, 112.0F, 2.0F); /* 3.0625 * .97 ^ n < .1 */
    CHECK_INT(drops_left, 23);
}

TEST(only_every_other_drop_back_sounds)
{
    begin();
    step(0, 1);
    CHILD(0)->mode = DROP_BACK;
    drops_left = 23;
    step(0, 1);
    CHECK_INT(drops_left, 22);
    CHECK_INT(played[0x15b], 0);
}

TEST(a_drop_falls_at_the_edge_or_when_recalled)
{
    fly(89.0F, 10.0F, 0.0F);
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, DROP_FLY);
    fly(60.0F, 10.0F, -68.0F);
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, DROP_FALL);
    CHECK_INT(splashes, 1);
    CHECK_FLOAT(splash_size, 1.2F);
    CHECK_NEAR(SPEED(0).y, -0.0272F, 1e-4F);
    step(0, 40);
    CHECK_INT(CHILD(0)->mode, DROP_CRAWL); /* at its first landing */
    fly(5.0F, 10.0F, 0.0F);
    drops_recalled = 1;
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, DROP_FALL);
}

TEST(a_struck_drop_flies_at_the_core)
{
    fly(30.0F, 10.0F, 0.0F);
    step(CORE_TASK, 1);
    CHILD(CORE_TASK)->pos.y = 40.0F;
    to_player = 0x1000;
    hero.ang.y = 0x9000 + 0x1fff; /* just under 45 degrees off */
    CHILD(0)->flags |= COLLISION_DAMAGED;
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, DROP_THROW);
    CHILD(0)->flags &= ~COLLISION_DAMAGED;
    CHILD(0)->pos.x = 30.0F;
    CHILD(0)->pos.y = 10.0F;
    step(0, 1);
    CHECK_AT(SPEED(0), -1.0F, 1.0F, 0.0F);
    CHECK_INT(children[0].collision.kind, COLLISION_ATTACK);
    CHECK((children[0].shapes[0].flags & SHAPE_OFF) != 0);
    CHECK_INT(children[0].shapes[1].flags & SHAPE_OFF, 0);
    CHECK_INT(played[0x15c], 1);
    step(0, 29);
    CHECK_AT(CHILD(0)->pos, 0.0F, 40.0F, 0.0F);
    CHECK_INT(trails, 30);
    CHECK_INT(CHILD(0)->mode, DROP_THROWN);
    step(0, 20);
    CHECK_INT(CHILD(0)->mode, DROP_THROWN);
    step(0, 1); /* it missed, and goes over 60 high */
    CHECK_INT(CHILD(0)->mode, DROP_FALL);
    CHECK_AT(SPEED(0), 0.0F, 0.0F, 0.0F);
    CHECK_INT(children[0].shapes[0].flags & SHAPE_OFF, 0);
    CHECK((children[0].shapes[1].flags & SHAPE_OFF) != 0);
    CHECK_INT(DROP_OF(0)->bounces, 5);
}

TEST(struck_from_the_wrong_side_it_is_knocked_off)
{
    static const struct {
        Angle to_player, facing;
    } cases[] = {{0x1000, 0x9000 + 0x2000},
                 {0x1000, 0x1000},
                 {0xc000, 0x4000}}; /* a known bug: he does face the boss */
    int i;

    for (i = 0; i < 3; i++) {
        fly(0.0F, 10.0F, 0.0F);
        to_player = cases[i].to_player;
        hero.ang.y = cases[i].facing;
        CHILD(0)->flags |= COLLISION_DAMAGED;
        step(0, 1);
        CHECK_INT(CHILD(0)->mode, DROP_FLY);
        CHECK_INT(DROP_OF(0)->heading, cases[i].facing);
        CHECK_INT(DROP_OF(0)->bounces, 5);
        CHECK_NEAR(SPEED(0).x, 50.0F / 66.39F * njCos(cases[i].facing), 1e-3F);
        CHECK_NEAR(SPEED(0).z, 50.0F / 66.39F * njSin(cases[i].facing), 1e-3F);
        CHECK_NEAR(SPEED(0).y, 0.8765F, 1e-3F);
    }
}

TEST(a_drops_draw_wobbles_and_shadows_it)
{
    begin();
    step(0, 1);
    sprites = balls = 0;
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 25.0F;
    DROP_OF(0)->size = 5.0F;
    DROP_OF(0)->wobble = 0.1F;
    DROP_OF(0)->phase = 0;
    children[0].task.draw(&children[0].task);
    CHECK_PTR(tree, &chaos2_drop_object);
    CHECK_AT(tree_at, 10.0F, 30.0F, 0.0F);
    CHECK_AT(tree_x, 11.8F, 30.0F, 0.0F);
    CHECK_AT(tree_y, 10.0F, 32.0F, 0.0F);
    CHECK_INT(balls, 1);
    CHECK_INT(sprites, 1);
    CHECK_NEAR(sprite_size, 0.24F, 1e-4F);
    DROP_OF(0)->phase = 0x4000;
    CHILD(0)->flags = DROP_LANDED;
    children[0].task.draw(&children[0].task);
    CHECK_PTR(tree, &chaos_blob);
    CHECK_AT(tree_at, 10.0F, 25.0F, 0.0F);
    CHECK_AT(tree_x, 12.0F, 25.0F, 0.0F);
    CHECK_AT(tree_y, 10.0F, 26.8F, 0.0F);
    CHECK_INT(balls, 1);
    CHECK_INT(sprites, 1);
}

TEST(a_drops_sprite_goes_round_its_eight_frames)
{
    begin();
    step(0, 29);
    CHECK_NEAR(DROP(CHILD(0))->frame, 29.0F * 8.0F / 30.0F, 1e-4F);
    step(0, 2);
    CHECK_NEAR(DROP(CHILD(0))->frame, 8.0F / 30.0F, 1e-4F);
    CHECK_INT(DROP_OF(0)->phase & 0xffff, (31 * 3640) & 0xffff);
}

/* ---- the core ----------------------------------------------------------- */

TEST(the_core_rises_then_hovers_out_of_reach)
{
    begin();
    step(CORE_TASK, 1);
    CHECK_NEAR(CHILD(CORE_TASK)->pos.y, 20.3F, 1e-4F);
    CHECK_INT(children[CORE_TASK].collision.count, 0);
    step(CORE_TASK, 34);
    CHECK_INT(CHILD(CORE_TASK)->mode, CORE_HOVER);
    CHECK_INT(children[CORE_TASK].collision.count, 1);
    step(CORE_TASK, 5);
    CHECK_FLOAT(CHILD(CORE_TASK)->pos.y, 30.0F);
    hero.pos.x = 0.0F;
    hero.pos.y = 5.0F;
    step(CORE_TASK, 1);
    CHECK_NEAR(CHILD(CORE_TASK)->pos.y, 31.5F, 1e-4F);
    hero.pos.y = 50.0F;
    step(CORE_TASK, 25);
    CHECK_FLOAT(CHILD(CORE_TASK)->pos.y, 60.0F);
    hero.pos.y = 0.0F;
    step(CORE_TASK, 10);
    CHECK_NEAR(CHILD(CORE_TASK)->pos.y, 57.0F, 1e-3F);
    CHECK_INT(CHILD(CORE_TASK)->mode, CORE_HOVER);
}

TEST(the_core_shows_a_brain_every_31_steps)
{
    int before;

    begin();
    before = made;
    step(CORE_TASK, 30);
    CHECK_INT(made, before);
    step(CORE_TASK, 1);
    CHECK_INT(made, before + 1);
    CHECK_INT(brain_shown, 1);
    STEP_CHILD(before);
    CHECK_INT(brains, 1);
    CHECK_AT(brain_at, 0.0F, 29.3F, 0.0F);
    step(CORE_TASK, 31);
    CHECK_INT(made, before + 2);
}

TEST(a_struck_core_calls_the_drops_back)
{
    int count = 0;

    begin();
    step(CORE_TASK, 40);
    CHILD(CORE_TASK)->flags |= COLLISION_DAMAGED;
    step(CORE_TASK, 1);
    CHECK_INT(drops_recalled, 1);
    CHECK_INT(brain_shown, 0);
    CHECK_INT(CHILD(CORE_TASK)->mode, CORE_DROP);
    splashes = 0;
    while (destroyed == 0) {
        step(CORE_TASK, 1);
        CHECK(++count < 100);
    }
    CHECK_INT(splashes, 1);
    CHECK_INT(splash_count, 16);
    CHECK_INT(puddle_joined, 1);
    /* the port keeps where it last was for a drop thrown late */
    CHECK(core_work != CHILD(CORE_TASK));
    CHECK(core_work->pos.y < -5.0F);
}

TEST(the_core_falls_once_half_the_drops_are_back)
{
    begin();
    step(CORE_TASK, 40);
    drops_left = 12;
    step(CORE_TASK, 1);
    CHECK_INT(CHILD(CORE_TASK)->mode, CORE_HOVER);
    drops_left = 11;
    step(CORE_TASK, 1);
    CHECK_INT(CHILD(CORE_TASK)->mode, CORE_DROP);
    CHECK_INT(drops_recalled, 0);
    step(CORE_TASK, 1);
    CHECK_NEAR(children[CORE_TASK].motion.speed.y, 5.0F * 0.0272222F, 1e-5F);
}

TEST(a_recalled_core_blinks)
{
    static const struct {
        int recalled, steps, frame;
        Bool later;
        Float red;
    } cases[] = {{0, 1, 0, FALSE, 0.0F}, {1, 1, 0, FALSE, 1.0F},
                 {1, 2, 0, FALSE, 0.0F}, {1, 2, 1, TRUE, 1.0F},
                 {1, 1, 1, TRUE, 0.0F},  {1, 1, 1, FALSE, 1.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        step(CORE_TASK, 1);
        drops_recalled = (Sint8)cases[i].recalled;
        chaos.steps = cases[i].steps;
        frame_step = cases[i].frame;
        frame_later_draws = cases[i].later;
        CHILD(CORE_TASK)->pos.x = 7.0F;
        children[CORE_TASK].task.draw(&children[CORE_TASK].task);
        CHECK_PTR(tree, &chaos2_core_object);
        CHECK_AT(tree_at, 7.0F, 20.3F, 0.0F);
        CHECK_FLOAT(material[0], 0.0F);
        CHECK_FLOAT(material[1], cases[i].red);
        CHECK_FLOAT(material[3], cases[i].red);
    }
}
