/* src/player/big.c's tests: Big started by the step, and each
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
#include "player/big.c"

#include "player_fakes.h"
#include "player_sweep.h"
#include "plane_world.h"
#include "character_run.h"

/* fishing: the lure back with a fish, empty, and the line snapped; then the
 * water over his eyes, which stays: coming up from it to breathe on the
 * floor brings the position to NaN too, see FINDINGS.md */
static void big_situation_step(int which, struct player *record, int i);
#define OWN_SITUATION_STEP(which, record, i)                                   \
    big_situation_step(which, record, i)
#include "character_situations.h"

static struct task caught_task;
static struct task_work caught_work;
static struct task_motion caught_motion;

static void big_situation_step(int which, struct player *record, int i)
{
    record->upgrades = 0x7fff;
    if (i == 0) {
        fishing_flags = 0;
        big_catch = NULL;
        anim_frames = 40;
    }
    if (which == 2) {
        record->shadow.above_flags |= WORLD_LIQUID;
        record->shadow.above = 100.0F;
        return;
    }
    if (i == 6) {
        memset(&caught_task, 0, sizeof caught_task);
        memset(&caught_work, 0, sizeof caught_work);
        caught_task.work = &caught_work;
        caught_task.motion = &caught_motion;
        caught_work.scl.y = 1.0F;
        FISH_VARS(&caught_work)->kind = 2;
        big_catch = &caught_task;
        BIG_FLAGS(record) |= BIG_FISHING_OVER;
        fishing_flags =
            which == 0 ? FISHING_LANDED | FISHING_HOOKED : FISHING_SNAPPED;
    }
    if (i == 26) {
        BIG_FLAGS(record) |= BIG_FISHING_OVER;
        fishing_flags = which == 0 ? FISHING_LANDED : FISHING_GOAL;
    }
}

#define MODES (BIG_EDIT + 1)

static NJS_MODEL belt; /* of no points */
static NJS_OBJECT belt_piece;

/* the actions, given motions before any test runs */
__attribute__((constructor)) static void big_actions_fill(void)
{
    /* the life belt's two parts, whose points the step blends */
    big_belt_torso->model = &belt;
    big_belt_torso->child = &belt_piece;
    belt_piece.model = &belt;
    /* what his ears bend from and into */
    bend_from(&big_head_model);
    bend_into(&big_head_sway_model);
    actions_fill(big_actions,
                 (int)(sizeof big_actions / sizeof big_actions[0]));
}

TEST(the_start_readies_the_character_standing)
{
    struct player *record = character_start(big_step, CHARACTER_BIG);

    CHECK(record != NULL);
    CHECK_INT(work.mode, BIG_STAND);
    CHECK_INT(PLAYER_VARS(&work)->character, CHARACTER_BIG);
    CHECK(record->anim.actions == big_actions);
    CHECK(work.collision != NULL);
    CHECK(player_task.destructor != NULL);
    CHECK(player_task.draw != NULL);
}

TEST(left_alone_standing_it_stays_on_the_floor)
{
    CHECK_INT(character_after(big_step, CHARACTER_BIG, 0, 30), BIG_STAND);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK(work.flags & PLAYER_ON_LAND);
}

TEST(jump_pressed_standing_it_leaves_the_floor_upward)
{
    struct player *record = motion.record;

    character_after(big_step, CHARACTER_BIG, 2, 1);
    record = motion.record;
    CHECK(record->speed.y > 0.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
}

TEST(the_stick_ahead_standing_it_walks_ahead)
{
    character_after(big_step, CHARACTER_BIG, 1, 10);
    CHECK_INT(work.mode, BIG_WALK);
    CHECK(motion.record->speed.x > 0.0F);
}

/* each mode from the ground and the air under every script, its steps
 * folded: one fingerprint a mode */
TEST(each_mode_keeps_its_fingerprint)
{
#ifdef SA_US
    static const Uint32 pinned[MODES - 1] = {
        0x5b6e9991, 0xc8078661, 0xd7c4cc38, 0x67420ac8, 0x2674b991, 0xcd8903e9,
        0x02f88c12, 0xff724ea1, 0x778b6b5d, 0x6637c0b6, 0xd7e0f7f0, 0x1ecf1c64,
        0xdbacb3cc, 0xce598e99, 0x1ecf1c64, 0xc5c4299b, 0x1ecf1c64, 0xc5c4299b,
        0x24adead0, 0xc5c4299b, 0xd4655fa6, 0x890c15c7, 0x6356f67f, 0x53601436,
        0x5cc8d752, 0x6637c0b6, 0x06311905, 0x24adead0, 0x5bf9ac1d, 0x5bf9ac1d,
        0xc5c4299b, 0xa976ffa1, 0x5db8e139, 0xc5c4299b, 0x331e4bf1, 0x331e4bf1,
        0xe9dad462, 0xa224b83c, 0x9eac4819, 0x6620e859, 0xcec33a65, 0xc5c4299b,
        0x3ab6a501, 0xda8c13c6, 0xc80ab029, 0xa1113b99, 0xc5c4299b, 0xd7e0f7f0,
        0xf70e0450, 0x24adead0, 0x0c59a719, 0xc5c4299b, 0xf4cc65fd, 0x69afc495,
        0x7b009499,
    };
#else
    static const Uint32 pinned[MODES - 1] = {
        0xd8f8f276, 0x8fd6b866, 0xba26718e, 0x3aedd207, 0x31e09b02, 0x890df7ca,
        0x6fca6bbf, 0x674a32fe, 0x5882452a, 0xd8f0e905, 0x9882f66b, 0x20950cf3,
        0x7e1992af, 0xce598e99, 0x236dc1da, 0xfee03244, 0x20950cf3, 0xfee03244,
        0xdabf422f, 0xfee03244, 0xf3e81199, 0x35c91078, 0xc6c7766e, 0xc5721919,
        0xd6642a4d, 0xd8f0e905, 0x542fa832, 0xdabf422f, 0xec02f11a, 0xec02f11a,
        0xfee03244, 0xa976ffa1, 0x5db8e139, 0xfee03244, 0x331e4bf1, 0x331e4bf1,
        0xe9dad462, 0xa224b83c, 0x9eac4819, 0x9607f74b, 0xcec33a65, 0xfee03244,
        0x3ab6a501, 0xda8c13c6, 0xc80ab029, 0xa1113b99, 0xfee03244, 0x9882f66b,
        0x1d9499ec, 0xdabf422f, 0x0c59a719, 0xfee03244, 0xf4cc65fd, 0x69afc495,
        0x7b009499,
    };
#endif
    Uint32 got[MODES - 1];
    Bool same = TRUE;
    int i;

    character_sweep(big_step, CHARACTER_BIG, MODES, got);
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
#include "src/player/pins/big.inc"
    };
    static Uint32 got[REQUESTS + SITUATIONS];

    situations_sweep(big_step, CHARACTER_BIG, MODES, BIG_EDIT, got);
    CHECK(situations_match(got, pinned));
}

/* ---- the way the head and eyes turn -------------------------------------- */

#include "look_cases.h"

static const struct look_traits look_traits = {
    big_look_step, CHARACTER_BIG, 0x1800, 0x400, 0x800,
    0x800,         -0x800,        TRUE,   FALSE};

LOOK_TESTS(look_traits)

TEST(a_look_goes_ahead_without_the_tasks_work)
{
    look_goes_ahead_without_the_tasks_work(&look_traits);
}

TEST(a_look_is_made_for_its_nodes)
{
    struct player_look *look;

    reset();
    CHECK_INT(big_look_create(1, big_look_nodes), TRUE);
    CHECK_INT(made, 1);
    CHECK_INT(made_levels[0], 2);
    CHECK(made_steps[0] == big_look_step);
    CHECK_INT(PLAYER_VARS(made_tasks[0].work)->player, 1);
    look = &PLAYER_LOOK(&made_tasks[0])->look;
    CHECK_PTR(look->head, big_look_nodes[0]);
    CHECK_PTR(look->eye0, big_look_nodes[1]);
    CHECK_PTR(look->eye1, big_look_nodes[2]);
    CHECK_INT(look->head_y, 0);
    tasks_refused = TRUE;
    CHECK_INT(big_look_create(0, big_look_nodes), FALSE);
}

TEST(the_eyes_slide_over_the_face)
{
    static const NJS_VECTOR normals[2] = {{0.893132F, -0.339211F, 0.295384F},
                                          {0.893042F, -0.339211F, -0.295656F}};

    look_slides_the_eyes(&look_traits, &normals[0], &normals[1]);
}

/* ---- the bars and ledges he goes along ------------------------------------
 */

#include "hang_cases.h"

static const struct hang_traits ledge_traits = {
    big_ledge_move, CHARACTER_BIG, BIG_LEDGE, 2.0F,
    {16.0F, 30.0F}, 30.0F,         {0, 0},    SE_LEDGE_VOICE};

LEDGE_TESTS(ledge_traits)

/* ---- his attack as a request comes ---- */

#include "request_cases.h"

REQUEST_TEST(a_request_ends_an_attack, big_try_request, CHARACTER_BIG,
             "gkggggggggggkkggggekkkkgkkkkkkgkkkkggkgkkkkkkkkkkg")

REQUEST_TEST(a_request_ends_an_attack_with_full_hands, big_try_request_holding,
             CHARACTER_BIG,
             "bkkkkkkkkkkkkkkkkkkkkkkkkkkkkkgkkkkkkkgkkkkkkkkkkg")

/* ---- what he grabs, carries and throws ---- */

#include "grab_cases.h"

#ifdef SA_US
Bool us_player_face_hit_8c06cb40(struct task_work *own,
                                 struct task_motion *own_motion)
{
    CHECK_PTR(own, &work);
    CHECK_PTR(own_motion, &motion);
    return hands_face_it;
}
#endif

static const struct grab_traits grab_traits = {CHARACTER_BIG,
                                               big_try_grab,
                                               big_try_take_lifted,
                                               big_try_throw,
                                               big_try_release,
                                               BIG_GRIP,
                                               BIG_LIFT,
                                               BIG_HOLD_STAND,
                                               BIG_PUT_DOWN,
                                               BIG_THROW,
                                               BIG_AIR_THROW,
                                               BIG_STAND,
                                               BIG_FALL,
                                               ACTION_GRIP_START,
                                               ACTION_LIFT,
                                               ACTION_LIFT_SMALL,
                                               ACTION_PUT_DOWN,
                                               ACTION_THROW,
                                               ACTION_THROW_AT,
                                               ACTION_AIR_THROW,
                                               ACTION_AIR_THROW_AT,
                                               ACTION_FALL,
                                               FALSE,
                                               FALSE,
                                               8.0F,
                                               8.0F,
                                               16.0F,
                                               12.0F,
                                               3.0F,
                                               3.0F,
                                               4.0F,
                                               SE_LIFT,
                                               SE_THROW};

GRAB_TESTS(grab_traits)

RELEASE_TESTS(grab_traits)

#ifdef SA_US
TEST(he_gives_up_a_lift_he_does_not_face)
{
    struct player *record = hands_hold(&grab_traits, FALSE);

    hands_face_it = FALSE;
    record->anim.frame = 8.0F;
    CHECK(!big_try_take_lifted(&work, &motion, record));
    CHECK_INT(work.mode, BIG_STAND);
    CHECK_PTR(record->held, NULL);
    CHECK(!(work.flags & PLAYER_HOLDING));
}
#endif
