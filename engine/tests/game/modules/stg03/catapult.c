/* modules/stg03/catapult.c: the posts' slide, the catch, and the launch */
#include "check.h"

#include "stg03/catapult.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static NJS_OBJECT root, posts[2], arms[2];
static NJS_MOTION motion;
static struct task_work hero;
static PDS_PERIPHERAL pad;
static Bool leaves;
static int mode_set, modes, launches, hums, shakes, fires, draws;
static Angle faced, launched_ang;
static Float launched_speed, last_frame;
static NJS_POINT3 drawn_at, drawn_side;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, TASK);
    CHECK_FLOAT(range, 372100.0F);
    return leaves;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    mode_set = mode;
    modes++;
}

void player_set_angles(Uint8 player, Angle x, Angle y, Angle z)
{
    CHECK_INT(player, 0);
    CHECK_INT(x, 0);
    CHECK_INT(z, 0);
    faced = y;
}

void player_launch_speed(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                         Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 30);
    CHECK_FLOAT(speed->y, 0.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    CHECK_INT(ang[0], 0);
    CHECK_INT(ang[2], 0);
    launched_speed = speed->x;
    launched_ang = ang[1];
    launches++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 68);
    CHECK_INT(id + priority + volume, 0);
    fires++;
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, SE_MACHINE_RUN);
    CHECK_INT(id, (int)(size_t)IT);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(y, 200.0F);
    CHECK_FLOAT(z, 300.0F);
    CHECK_INT(updates, 2);
    hums++;
    return 0;
}

void vibration_start(int port, int power, int freq, int time)
{
    CHECK_INT(port, 0);
    CHECK_INT(power, 4);
    CHECK_INT(freq, 15);
    CHECK_INT(time, 0);
    shakes++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &catapult_action);
    last_frame = frame;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

/* a catapult at 100, 200, 300, not yet stepped, with its posts at 20 and -20
 * and player 0 far off */
static void place(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&root, 0, sizeof root);
    memset(posts, 0, sizeof posts);
    memset(arms, 0, sizeof arms);
    memset(&hero, 0, sizeof hero);
    memset(&pad, 0, sizeof pad);
    root.child = &posts[0];
    posts[0].sibling = &posts[1];
    posts[0].child = &arms[0];
    posts[1].child = &arms[1];
    posts[0].pos[0] = 20.0F;
    posts[1].pos[0] = -20.0F;
    motion.nbFrame = 3;
    catapult_action.object = &root;
    catapult_action.motion = &motion;
    player_work[0] = &hero;
    per_info[0] = &pad;
    leaves = FALSE;
    edit_mode = 0;
    frame_step = 0;
    mode_set = -1;
    modes = launches = hums = shakes = fires = draws = 0;
    task_create(TASK_WORK, 2, catapult_step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    IT->scl.x = 2.5F;
}

static void begin(int mode)
{
    place();
    STEP_CHILD(0);
    IT->mode = (Sint8)mode;
}

/* player 0 stands off the catapult's center */
static void stand(Float x, Float y, Float z)
{
    hero.pos.x = 100.0F + x;
    hero.pos.y = 200.0F + y;
    hero.pos.z = 300.0F + z;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- its life ------------------------------------------------------------ */

TEST(it_starts)
{
    place();
    IT->tick = FIRST_POST_BACK;
    leaves = TRUE;
    run(1);
    CHECK_INT(IT->mode, CATAPULT_INIT);
    leaves = FALSE;
    run(1);
    CHECK_INT(IT->mode, CATAPULT_SLIDE);
    CHECK_INT(IT->tick, SECOND_POST_BACK);
    CHECK_FLOAT(IT->scl.x, 8.5F);
    CHECK_FLOAT(IT->scl.y, 0.0F);
    CHECK_FLOAT(IT->scl.z, 3.0F);
    CHECK_INT(draws, 0);
    TASK->destructor(TASK);
    IT->mode = CATAPULT_IDLE;
    run(1);
    CHECK_INT(draws, 0);
}

TEST(the_editor_shows_it)
{
    place();
    edit_mode = 1;
    IT->ang.y = 0x4000;
    IT->scl.y = 2.0F;
    run(2);
    CHECK_INT(draws, 2);
    CHECK_FLOAT(last_frame, 2.0F);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 299.0F);
    CHECK_INT(IT->mode, CATAPULT_INIT);
    frame_step = 1;
    run(1);
    CHECK_INT(draws, 2);
}

/* ---- the slide ----------------------------------------------------------- */

TEST(the_posts_slide_apart_and_back_and_never_meet)
{
    int i;

    begin(CATAPULT_SLIDE);
    run(1);
    CHECK_FLOAT(posts[0].pos[0], 20.5F);
    CHECK_FLOAT(posts[1].pos[0], -20.5F);
    run(68);
    CHECK_FLOAT(posts[0].pos[0], 54.5F);
    CHECK_FLOAT(posts[1].pos[0], -54.5F);
    CHECK_INT(IT->tick, SECOND_POST_BACK);
    run(1); /* they turn about */
    CHECK_FLOAT(posts[0].pos[0], 54.5F);
    CHECK_INT(IT->tick, FIRST_POST_BACK);
    run(1);
    CHECK_FLOAT(posts[0].pos[0], 54.0F);
    CHECK_FLOAT(posts[1].pos[0], -54.0F);
    for (i = 0; i < 1000; i++) {
        run(1);
        CHECK(posts[0].pos[0] - posts[1].pos[0] >= 17.0F);
        CHECK(posts[0].pos[0] <= 54.5F);
        CHECK(posts[1].pos[0] >= -54.5F);
    }
}

TEST(meeting_posts_each_turn_about)
{
    int ways;

    for (ways = 0; ways < 4; ways++) {
        begin(CATAPULT_SLIDE);
        IT->tick = (Uint8)ways;
        posts[0].pos[0] = 10.0F;
        posts[1].pos[0] = -7.9F;
        run(1);
        CHECK_INT(IT->tick, 3 - ways);
        CHECK_FLOAT(posts[0].pos[0], ways & FIRST_POST_BACK ? 10.5F : 9.5F);
        CHECK_FLOAT(posts[1].pos[0], ways & SECOND_POST_BACK ? -7.4F : -8.4F);
        begin(CATAPULT_SLIDE);
        IT->tick = (Uint8)ways;
        posts[0].pos[0] = 10.0F;
        posts[1].pos[0] = -8.0F;
        run(1);
        CHECK_INT(IT->tick, ways);
    }
}

TEST(a_post_turns_about_at_either_end)
{
    begin(CATAPULT_SLIDE);
    IT->tick = FIRST_POST_BACK;
    posts[0].pos[0] = -54.27F;
    posts[1].pos[0] = 54.27F;
    run(1);
    CHECK_INT(IT->tick, SECOND_POST_BACK);
    CHECK_FLOAT(posts[0].pos[0], -54.27F);
    CHECK_FLOAT(posts[1].pos[0], 54.27F);
}

TEST(it_minds_a_player_within_100)
{
    begin(CATAPULT_SLIDE);
    stand(100.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(IT->mode, CATAPULT_SLIDE);
    stand(99.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(IT->mode, CATAPULT_NEAR_PLAYER);
    stand(100.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(IT->mode, CATAPULT_NEAR_PLAYER);
    stand(101.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(IT->mode, CATAPULT_SLIDE);
    CHECK_INT(modes, 0);
}

/* ---- the posts' close ---------------------------------------------------- */

TEST(the_posts_close_in_on_player_0)
{
    begin(CATAPULT_NEAR_PLAYER);
    posts[0].pos[0] = 54.0F;
    posts[1].pos[0] = -54.0F;
    stand(10.0F, 60.0F, 0.0F); /* over the box */
    run(1);
    CHECK_NEAR(posts[1].pos[0], -40.25F, 1e-4F);
    CHECK_NEAR(posts[0].pos[0], 45.25F, 1e-4F);
    run(40);
    CHECK_NEAR(posts[1].pos[0], 1.0F, 1e-4F);
    CHECK_NEAR(posts[0].pos[0], 19.0F, 1e-4F);
    CHECK_INT(IT->mode, CATAPULT_NEAR_PLAYER);
    posts[0].pos[0] = 19.49F; /* the last half unit is one move */
    posts[1].pos[0] = 0.51F;
    run(1);
    CHECK_NEAR(posts[1].pos[0], 1.0F, 1e-4F);
    CHECK_NEAR(posts[0].pos[0], 19.0F, 1e-4F);
}

TEST(closing_posts_keep_apart_and_within_reach)
{
    static const struct {
        Float player, first, second, first_to, second_to;
    } cases[] = {{90.0F, 54.0F, 36.0F, 54.27F, 36.0F},
                 {-90.0F, -36.0F, -54.0F, -36.27F, -54.27F},
                 {60.0F, 0.0F, -17.0F, 17.25F, -18.0F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(CATAPULT_NEAR_PLAYER);
        stand(cases[i].player, 0.0F, 30.0F);
        posts[0].pos[0] = cases[i].first;
        posts[1].pos[0] = cases[i].second;
        run(1);
        CHECK_NEAR(posts[0].pos[0], cases[i].first_to, 1e-4F);
        CHECK_NEAR(posts[1].pos[0], cases[i].second_to, 1e-4F);
    }
}

/* ---- the catch ----------------------------------------------------------- */

TEST(it_catches_a_player_in_its_box)
{
    static const struct {
        Angle ang;
        Float x, y, z;
        Bool caught;
    } cases[] = {
        {0, 54.0F, 0.0F, 0.0F, TRUE},      {0, 54.3F, 0.0F, 0.0F, FALSE},
        {0, -54.0F, 0.0F, 0.0F, TRUE},     {0, 0.0F, 49.9F, 0.0F, TRUE},
        {0, 0.0F, 50.1F, 0.0F, FALSE},     {0, 0.0F, -49.9F, 0.0F, TRUE},
        {0, 0.0F, 0.0F, 21.0F, TRUE},      {0, 0.0F, 0.0F, 21.1F, FALSE},
        {0, 0.0F, 0.0F, -21.1F, FALSE}, /* and turned */
        {0x4000, 0.0F, 0.0F, 54.0F, TRUE}, {0x4000, 54.0F, 0.0F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 11; i++) {
        begin(CATAPULT_NEAR_PLAYER);
        IT->ang.y = cases[i].ang;
        arms[0].ang[1] = 0x100;
        stand(cases[i].x, cases[i].y, cases[i].z);
        run(1);
        CHECK_INT(IT->mode,
                  cases[i].caught ? CATAPULT_CATCH : CATAPULT_NEAR_PLAYER);
        CHECK_INT(modes, cases[i].caught);
        if (cases[i].caught) {
            CHECK_INT(mode_set, PLAYER_MODE_BALL);
            CHECK_INT(faced, cases[i].ang + 0x8100);
        }
    }
}

TEST(it_pulls_player_0_in)
{
    static const struct {
        Angle ang;
        NJS_POINT3 from, to;
    } cases[] = {{0, {50.0F, 10.0F, 20.0F}, {49.5F, 9.0F, 15.0F}},
                 {0, {-50.0F, -5.0F, -20.0F}, {-49.5F, 0.0F, -15.0F}},
                 {0, {41.0F, 0.0F, 1.0F}, {41.0F, 0.0F, 0.75F}},
                 {0x4000, {20.0F, 10.0F, -50.0F}, {15.0F, 9.0F, -49.5F}}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(CATAPULT_CATCH);
        IT->ang.y = cases[i].ang;
        stand(cases[i].from.x, cases[i].from.y, cases[i].from.z);
        run(1);
        CHECK_AT(hero.pos, 100.0F + cases[i].to.x, 200.0F + cases[i].to.y,
                 300.0F + cases[i].to.z);
        CHECK_INT(IT->mode, CATAPULT_CATCH);
        CHECK_INT(hums, 1);
        CHECK_INT(shakes, 1);
    }
}

TEST(it_holds_player_0_once_at_its_line)
{
    int mode;

    begin(CATAPULT_CATCH);
    stand(5.0F, 0.0F, 0.6F);
    run(1);
    CHECK_INT(IT->mode, CATAPULT_CATCH);
    run(1); /* 0.45 */
    CHECK_INT(IT->mode, CATAPULT_HOLD);
    CHECK_FLOAT(hero.pos.z, 300.0F);
    CHECK_INT(modes, 0);
    for (mode = CATAPULT_CATCH; mode <= CATAPULT_HOLD; mode++) {
        begin(mode);
        pad.press = PDD_DGT_TA;
        stand(0.0F, 0.0F, 40.0F); /* knocked out of the box */
        run(1);
        CHECK_INT(IT->mode, CATAPULT_NEAR_PLAYER);
        CHECK_INT(mode_set, PLAYER_MODE_RESET);
    }
}

/* ---- the arms ------------------------------------------------------------ */

TEST(the_arms_swing_45_degrees_either_way_in_a_hold)
{
    int i;

    begin(CATAPULT_HOLD);
    IT->ang.y = 0x1000;
    stand(0.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(arms[0].ang[1], 182);
    CHECK_INT(arms[1].ang[1], 182);
    CHECK_INT(faced, 0x9000 + 182);
    run(44);
    CHECK_INT(arms[0].ang[1], 45 * 182);
    CHECK_INT(IT->submode, ARM_OUT);
    run(1);
    CHECK_INT(arms[0].ang[1], 0x2000);
    CHECK_INT(IT->submode, ARM_BACK);
    for (i = 0; IT->submode == ARM_BACK && i < 200; i++) {
        run(1);
    }
    CHECK_INT(i, 91);
    CHECK_INT((Uint16)arms[0].ang[1], 0xe000);
    CHECK_INT((Uint16)arms[1].ang[1], 0xe000);
    IT->submode = ARM_STILL;
    run(1);
    CHECK_INT((Uint16)arms[0].ang[1], 0xe000);
}

TEST(the_arms_turn_back_out_of_a_hold)
{
    begin(CATAPULT_SLIDE);
    arms[0].ang[1] = 0x300;
    run(1);
    CHECK_INT(arms[0].ang[1], 0x300 - 364);
    CHECK_INT(arms[1].ang[1], 0x300 - 364);
    run(3);
    CHECK_INT(arms[0].ang[1], 0);
}

/* ---- the launch ---------------------------------------------------------- */

TEST(a_or_b_launches_player_0)
{
    static const struct {
        Uint32 press;
        Bool fires;
    } cases[] = {{PDD_DGT_TA, TRUE}, {PDD_DGT_TB, TRUE}, {PDD_DGT_TX, FALSE}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(CATAPULT_HOLD);
        stand(0.0F, 0.0F, 0.0F);
        IT->ang.y = 0x1000;
        arms[0].ang[1] = 0x400;
        pad.press = cases[i].press;
        run(1);
        CHECK_INT(IT->mode, cases[i].fires ? CATAPULT_FIRE : CATAPULT_HOLD);
        CHECK_INT(launches, 0);
        run(1);
        CHECK_INT(launches, cases[i].fires);
        CHECK_INT(fires, cases[i].fires);
        if (cases[i].fires) {
            CHECK_FLOAT(launched_speed, 8.5F);
            /* the press' step has the arms turn back already */
            CHECK_INT(launched_ang, 0x9400 - 364);
            run(1); /* again while it's in the box */
            CHECK_INT(launches, 2);
            stand(60.0F, 0.0F, 0.0F);
            run(1);
            CHECK_INT(launches, 2);
            CHECK_INT(IT->mode, CATAPULT_NEAR_PLAYER);
        }
    }
}

TEST(its_action_plays_from_the_catch_to_the_launch)
{
    int mode, i;

    for (mode = CATAPULT_SLIDE; mode <= CATAPULT_FIRE; mode++) {
        begin(mode);
        for (i = 1; i <= 4; i++) {
            stand(0.0F, 0.0F, mode == CATAPULT_NEAR_PLAYER ? 30.0F : 10.0F);
            IT->mode = (Sint8)mode;
            run(1);
            CHECK_INT(draws, i);
            CHECK_FLOAT(last_frame,
                        mode < CATAPULT_CATCH ? 0.0F : (Float)(i % 3));
        }
    }
}
