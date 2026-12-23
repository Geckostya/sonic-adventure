/* src/player/amy.c's tests: Amy started by the step, and each
 * mode run from the ground and the air under scripts of the pad in a world
 * of a floor and a wall, with player.c's own moves and collisions under
 * it. the runs are character_run.h's */
#include "check.h"

/* player.c's actions and welds, which read the character's models, give
 * way to character_run.h's stand-ins */
#define player_anim_step player_anim_step_models
#define player_update_welds player_update_welds_models
#include "player/player.c"
#undef player_anim_step
#undef player_update_welds
void player_anim_step(struct player_anim *anim);
void player_update_welds(struct task_work *work, struct task_motion *motion,
                         struct player *record);
#include "player/amy.c"

#include "player_fakes.h"
#include "player_sweep.h"
#include "plane_world.h"
#include "character_run.h"

/* the stick spun one way and the other with the button held, an event's
 * motion, and a target under her hammer */
static void amy_situation_step(int which, struct player *record, int i);
#define OWN_SITUATION_STEP(which, record, i)                                   \
    amy_situation_step(which, record, i)
#include "character_situations.h"

static struct event_motion amy_event_motion;

static void amy_situation_step(int which, struct player *record, int i)
{
    record->upgrades = 0x7fff;
    if (which == 0) {
        Angle at = (Angle)((i < 24 ? i : 48 - i) * 0x1700);

        pad_records[0].on |= pad_action_buttons;
        pad_records[0].x1 = (Sint16)(120.0F * njCos(at));
        pad_records[0].y1 = (Sint16)(120.0F * njSin(at));
        pad_sticks[0].stroke = 1.0F;
        pad_sticks[0].ang = at;
    } else if (which == 1) {
        amy_event_motion.action = *amy_actions[0].action;
        event.motions = i < 20 ? &amy_event_motion : NULL;
        event.previous = i < 10 ? &amy_event_motion : NULL;
        amy_event_motion.blend = i & 1;
        event.motion_frame = (Float)i;
    } else {
        near_tasks[0].work = &touched_work;
        near_tasks[0].distance = 40.0F;
        near_tasks[1].work = &prop_work;
        near_tasks[1].distance = 20.0F;
        prop_collision.kind = COLLISION_ENEMY;
        anim_frames = 60;
    }
}

#define MODES AMY_MODES

/* her hammer and its head, under her thumb, which her models' data would
 * give. the draw scales them */
static NJS_OBJECT hammer;
static NJS_OBJECT hammer_head;

/* the actions, given motions before any test runs */
__attribute__((constructor)) static void amy_actions_fill(void)
{
    int i;

    hammer.child = &hammer_head;
    amy_thumb_minus_z->sibling = &hammer;
    /* and the two her upgrade picks between, each with a head */
    amy_hammer.child = &hammer_head;
    amy_long_hammer.child = &hammer_head;
    /* what her quills and skirt bend from and into */
    bend_from(&amy_head_model);
    bend_from(&amy_skirt_model);
    bend_into(amy_head_sway_model);
    bend_into(amy_skirt_moved_model);
    for (i = 0; i < (int)(sizeof amy_actions / sizeof amy_actions[0]); i++) {
        if (amy_actions[i].action != NULL &&
            amy_actions[i].action->object == NULL) {
            amy_actions[i].action->object = &amy_object;
        }
    }
    actions_fill(amy_actions,
                 (int)(sizeof amy_actions / sizeof amy_actions[0]));
}

TEST(the_start_readies_the_character_standing)
{
    struct player *record = character_start(amy_step, CHARACTER_AMY);

    CHECK(record != NULL);
    CHECK_INT(work.mode, AMY_STAND);
    CHECK_INT(PLAYER_VARS(&work)->character, CHARACTER_AMY);
    CHECK(record->anim.actions == amy_actions);
    CHECK(work.collision != NULL);
    CHECK(player_task.destructor != NULL);
    CHECK(player_task.draw != NULL);
}

TEST(left_alone_standing_it_stays_on_the_floor)
{
    CHECK_INT(character_after(amy_step, CHARACTER_AMY, 0, 30), AMY_STAND);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK(work.flags & PLAYER_ON_LAND);
}

TEST(jump_pressed_standing_it_leaves_the_floor_upward)
{
    struct player *record = motion.record;

    character_after(amy_step, CHARACTER_AMY, 2, 1);
    record = motion.record;
    CHECK(record->speed.y > 0.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
}

TEST(the_stick_ahead_standing_it_walks_ahead)
{
    character_after(amy_step, CHARACTER_AMY, 1, 10);
    CHECK_INT(work.mode, AMY_WALK);
    CHECK(motion.record->speed.x > 0.0F);
}

/* each mode from the ground and the air under every script, its steps
 * folded: one fingerprint a mode */
TEST(each_mode_keeps_its_fingerprint)
{
#ifdef SA_US
    static const Uint32 pinned[MODES - 1] = {
        0xeb2b4181, 0xeb2b4181, 0x2ecd915f, 0xc1a4f429, 0x35c6831b, 0x8b1d3dd0,
        0xed181cc0, 0xe8df25f7, 0xda158385, 0x67217c50, 0x563fd0cc, 0x10bcf093,
        0x81e7f319, 0xee97134b, 0xc408a866, 0x9d1c2b16, 0x7a3faed3, 0xc408a866,
        0xee97134b, 0x8d644398, 0x8ca2d23b, 0x1a4e9667, 0x3b2f8bca, 0xc408a866,
        0xee97134b, 0xc408a866, 0xda158385, 0xc408a866, 0x4aa61d1f, 0x6e8a99d3,
        0x2588f0b3, 0x6d820f90, 0x87c82330, 0x67217c50, 0xe8c59367, 0xda158385,
        0xda158385, 0x333ec6b2, 0x333ec6b2, 0x333ec6b2, 0x333ec6b2, 0x0eb2c33f,
        0xdb1b110e, 0xc408a866, 0xc408a866, 0x0daaf31e, 0xdb9d8a29, 0xc4d2e399,
        0x0642f416,
    };
#else
    static const Uint32 pinned[MODES - 1] = {
        0x2fdd0924, 0x2fdd0924, 0x0643170c, 0x46aadfb7, 0x523785c2, 0xd7266829,
        0xc81a9791, 0x01d1ac24, 0xeaa7bb18, 0x6722abd1, 0x62ac5259, 0x549f906e,
        0x81e7f319, 0x2750664e, 0x44d1ca6c, 0x9d1c2b16, 0xbeef1dc1, 0x44d1ca6c,
        0x2750664e, 0x4b321d45, 0x44d1ca6c, 0x3efde2a2, 0x34196cd9, 0x44d1ca6c,
        0x2750664e, 0x44d1ca6c, 0xeaa7bb18, 0x44d1ca6c, 0x97d02c2a, 0xc2639532,
        0xb6d85326, 0x2622d009, 0x77dca3e9, 0x6722abd1, 0x05f0eb3a, 0xeaa7bb18,
        0xeaa7bb18, 0x81e75363, 0x81e75363, 0x81e75363, 0x81e75363, 0x794a6880,
        0x3bddd804, 0x44d1ca6c, 0x44d1ca6c, 0x0daaf31e, 0xdb9d8a29, 0xc4d2e399,
        0x0723769a,
    };
#endif
    Uint32 got[MODES - 1];
    Bool same = TRUE;
    int i;

    character_sweep(amy_step, CHARACTER_AMY, MODES, got);
    for (i = 0; i < MODES - 1; i++) {
        if (got[i] != pinned[i]) {
            printf("mode %d: 0x%08x, pinned 0x%08x\n", i + 1, (unsigned)got[i],
                   (unsigned)pinned[i]);
            same = FALSE;
        }
    }
    CHECK_INT(same, TRUE);
}

/* each request, then each situation of character_situations.h, in every
 * mode */
TEST(requests_and_situations_keep_their_fingerprints)
{
    static const Uint32 pinned[REQUESTS + SITUATIONS] = {
#include "src/player/pins/amy.inc"
    };
    static Uint32 got[REQUESTS + SITUATIONS];

    situations_sweep(amy_step, CHARACTER_AMY, MODES, AMY_EDIT, got);
    CHECK(situations_match(got, pinned));
}

#include "amy_own.h"

/* ---- the way the head and eyes turn -------------------------------------- */

#include "look_cases.h"

static const struct look_traits look_traits = {
    amy_look_step, CHARACTER_AMY, 0x2000, 0x200, 0x800,
    0x800,         -0xd00,        FALSE,  TRUE};

LOOK_TESTS(look_traits)

TEST(a_look_goes_ahead_without_the_tasks_work)
{
    look_goes_ahead_without_the_tasks_work(&look_traits);
}

TEST(a_look_is_made_for_its_nodes)
{
    struct player_look *look;

    reset();
    CHECK_INT(amy_look_create(1, amy_look_nodes), TRUE);
    CHECK_INT(made, 1);
    CHECK_INT(made_levels[0], 2);
    CHECK(made_steps[0] == amy_look_step);
    CHECK_INT(PLAYER_VARS(made_tasks[0].work)->player, 1);
    look = &PLAYER_LOOK(&made_tasks[0])->look;
    CHECK_PTR(look->head, amy_look_nodes[0]);
    CHECK_PTR(look->eye0, amy_look_nodes[1]);
    CHECK_PTR(look->eye1, amy_look_nodes[2]);
    CHECK_INT(look->head_y, 0);
    tasks_refused = TRUE;
    CHECK_INT(amy_look_create(0, amy_look_nodes), FALSE);
}

/* ---- the bars and ledges he goes along ------------------------------------
 */

#include "hang_cases.h"

static const struct hang_traits ledge_traits = {
    amy_ledge_move, CHARACTER_AMY, AMY_LEDGE, 1.0F,
    {15.0F, 31.0F}, 31.0F,         {0, 0},    SE_LEDGE_VOICE};

LEDGE_TESTS(ledge_traits)

#include "edit_cases.h"

EDIT_TESTS(amy_edit, CHARACTER_AMY)

/* ---- his attack as a request comes ---- */

#include "request_cases.h"

REQUEST_TEST(a_request_ends_an_attack, amy_try_request, CHARACTER_AMY,
             "bkebkeeebkbbkkbeeeeeeekbkkkkkkekbkkkekkkkkkkkkkkke")

REQUEST_TEST(a_request_ends_an_attack_with_full_hands, amy_try_request_holding,
             CHARACTER_AMY,
             "bbkkkkkkkkkkkkkkkkkekkkkkkkkkkekbkkkekkkkkkkkkkkke")

/* ---- what he grabs, carries and throws ---- */

#include "grab_cases.h"

#ifdef SA_US
void us_player_face_hit_8c06cb40(struct task_work *own,
                                 struct task_motion *own_motion)
{
    CHECK_PTR(own, &work);
    CHECK_PTR(own_motion, &motion);
}
#endif

#ifdef SA_US
#define HEAD_ON_ONLY FALSE
#else
#define HEAD_ON_ONLY TRUE
#endif

static const struct grab_traits grab_traits = {CHARACTER_AMY,
                                               amy_try_grab,
                                               amy_try_take_lifted,
                                               amy_try_throw,
                                               amy_try_release,
                                               AMY_GRIP,
                                               AMY_LIFT,
                                               AMY_HOLD_STAND,
                                               AMY_PUT_DOWN,
                                               AMY_THROW,
                                               AMY_AIR_THROW,
                                               AMY_STAND,
                                               AMY_FALL,
                                               ACTION_GRIP_START,
                                               ACTION_LIFT,
                                               ACTION_LIFT,
                                               ACTION_PUT_DOWN,
                                               ACTION_THROW,
                                               ACTION_THROW_AT,
                                               ACTION_AIR_THROW,
                                               ACTION_AIR_THROW_AT,
                                               ACTION_FALL,
                                               HEAD_ON_ONLY,
                                               !HEAD_ON_ONLY,
                                               12.0F,
                                               12.0F,
                                               24.0F,
                                               20.0F,
                                               2.0F,
                                               0.8F,
                                               3.0F,
                                               SE_LIFT,
                                               SE_THROW};

GRAB_TESTS(grab_traits)

RELEASE_TESTS(grab_traits)
