/* src/player/e102.c's tests: E102 started by the step, and each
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
#include "player/e102.c"

#include "player_fakes.h"
#include "player_sweep.h"
#include "plane_world.h"
#include "character_run.h"

/* his time run out, carried into what he does by the script; and what he
 * holds, slow and fast */
static void e102_situation_step(int which, struct player *record, int i);
#define OWN_SITUATION_STEP(which, record, i)                                   \
    e102_situation_step(which, record, i)
#include "character_situations.h"

static Bool time_over;

Bool time_is_zero(void)
{
    return time_over;
}

static void e102_situation_step(int which, struct player *record, int i)
{
    record->upgrades = 0x7fff;
    time_over = which == 0 && i >= 4;
    if (which == 0 && i == 5) {
        record->own.e102.record[0]->steps = 1000;
        record->own.e102.record[0]->shot_count = 0;
    }
    if (which == 1) {
        work.flags |= PLAYER_HOLDING;
        prop_work.id = CARRY_KIND_SMALL;
        record->held = &prop_task;
        touch_prop();
    }
    if (which == 2) {
        near_tasks[0].work = &touched_work;
        near_tasks[0].distance = 40.0F;
        near_tasks[1].work = &prop_work;
        near_tasks[1].distance = 20.0F;
        prop_collision.kind = COLLISION_ENEMY;
    }
}

#define MODES (E102_EDIT + 1)

/* the fog's registers are the console's */
void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

/* his booster's flame, whose model the draw copies */
static NJS_MATERIAL flame_material;
static NJS_MODEL flame;

/* the actions, given motions before any test runs */
__attribute__((constructor)) static void e102_actions_fill(void)
{
    flame.mats = &flame_material;
    e102_flame->model = &flame;
    actions_fill(e102_actions,
                 (int)(sizeof e102_actions / sizeof e102_actions[0]));
}

TEST(the_start_readies_the_character_standing)
{
    struct player *record = character_start(e102_step, CHARACTER_E102);

    CHECK(record != NULL);
    CHECK_INT(work.mode, E102_STAND);
    CHECK_INT(PLAYER_VARS(&work)->character, CHARACTER_E102);
    CHECK(record->anim.actions == e102_actions);
    CHECK(work.collision != NULL);
    CHECK(player_task.destructor != NULL);
    CHECK(player_task.draw != NULL);
}

TEST(left_alone_standing_it_stays_on_the_floor)
{
    CHECK_INT(character_after(e102_step, CHARACTER_E102, 0, 30), E102_STAND);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK(work.flags & PLAYER_ON_LAND);
}

TEST(jump_pressed_standing_it_leaves_the_floor_upward)
{
    struct player *record = motion.record;

    character_after(e102_step, CHARACTER_E102, 2, 1);
    record = motion.record;
    CHECK(record->speed.y > 0.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
}

TEST(the_stick_ahead_standing_it_walks_ahead)
{
    character_after(e102_step, CHARACTER_E102, 1, 10);
    CHECK_INT(work.mode, E102_WALK);
    CHECK(motion.record->speed.x > 0.0F);
}

/* each mode from the ground and the air under every script, its steps
 * folded: one fingerprint a mode */
TEST(each_mode_keeps_its_fingerprint)
{
#ifdef SA_US
    static const Uint32 pinned[MODES - 1] = {
        0x77626d7c, 0x668282a4, 0x34fe36bb, 0x586639fe, 0xaa14ca64, 0xb5aa6060,
        0xf6effe54, 0x68536967, 0xf8d87360, 0x995e94c2, 0x668282a4, 0xf6810a43,
        0xb82d8e0c, 0xce598e99, 0x2af43a20, 0x0bd4b3e7, 0xe8d7962c, 0x0bd4b3e7,
        0xd0b066d0, 0x0bd4b3e7, 0xa9ee392b, 0x954599b1, 0x601b4971, 0xa8ba8736,
        0xab74990a, 0xf8d87360, 0x9009c657, 0x68536967, 0xfa2b0708, 0xefd39919,
        0x0ec177a2, 0xa854b901, 0xb0848ce8, 0xd7c8e279, 0x4d33b0fd, 0x422aee95,
        0x5190ad24, 0xad632162, 0x68536967, 0xa9ee392b, 0x859ab1a9, 0x07ea6bb1,
        0xc0394b4b, 0x04aac6a1, 0x121ee97b, 0x617c681b, 0x812ef3e0, 0x812ef3e0,
        0xf35eb802, 0x88ff0319, 0x4d8327f6, 0xa29abb19, 0x49f4f919, 0x68536967,
        0x0bd4b3e7, 0x3a262419,
    };
#else
    static const Uint32 pinned[MODES - 1] = {
        0x8eb99316, 0x0f0fd696, 0x00016337, 0x38854ced, 0xb290fea7, 0x76c3f713,
        0xa305b90b, 0xd35198d9, 0xf1a1af7a, 0xe4be07d0, 0x0f0fd696, 0x752b9656,
        0xe684cc76, 0xce598e99, 0x48cdf8d7, 0x589771a9, 0xaefea19e, 0x589771a9,
        0x1949e1b6, 0x589771a9, 0xb16d92d5, 0x64090c72, 0x995cee4e, 0x92b10009,
        0xd50e1775, 0xf1a1af7a, 0x7d75f940, 0xd35198d9, 0x7f7f8c96, 0xefd39919,
        0x4beab9e2, 0xc446b201, 0xa5c1f634, 0x500ef2c4, 0x4bebf707, 0xf21be0d9,
        0x0dd7db66, 0x3da6951e, 0xd35198d9, 0xb16d92d5, 0x631343c2, 0x2699506f,
        0xbdf05ffa, 0x04aac6a1, 0x85a90bb5, 0xdeb8c786, 0x2af93fdc, 0x2af93fdc,
        0x8468df55, 0x88ff0319, 0x646727bd, 0xa29abb19, 0x49f4f919, 0xd35198d9,
        0x589771a9, 0x3a262419,
    };
#endif
    Uint32 got[MODES - 1];
    Bool same = TRUE;
    int i;

    character_sweep(e102_step, CHARACTER_E102, MODES, got);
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
#include "src/player/pins/e102.inc"
    };
    static Uint32 got[REQUESTS + SITUATIONS];

    situations_sweep(e102_step, CHARACTER_E102, MODES, E102_EDIT, got);
    CHECK(situations_match(got, pinned));
}

/* ---- the way the head and eyes turn -------------------------------------- */

#include "look_cases.h"

static const struct look_traits look_traits = {
    e102_look_step, CHARACTER_E102, 0x2000, 0x200, 0x1b00,
    0x800,          -0xd00,         FALSE,  FALSE};

LOOK_TESTS(look_traits)

#include "e102_moves.h"

/* ---- the bars and ledges he goes along ------------------------------------
 */

#include "hang_cases.h"

static const struct hang_traits ledge_traits = {
    e102_ledge_move, CHARACTER_E102, E102_LEDGE, 1.0F,
    {15.0F, 31.0F},  31.0F,          {0, 0},     0};

LEDGE_TESTS(ledge_traits)

/* ---- his attack as a request comes ---- */

#include "request_cases.h"

REQUEST_TEST(a_request_ends_an_attack, e102_try_request, CHARACTER_E102,
             "ggggkggggggggkgkkkekkkkggkkkkkekkkkkekkkkkkkkkkkkk")

REQUEST_TEST(a_request_ends_an_attack_with_full_hands, e102_try_request_holding,
             CHARACTER_E102,
             "gkkkkkkkkkkkkkkkkkekkkkkkkkkkkekkkkkkkkkkkkkkkkkkk")

/* ---- what he grabs, carries and throws ---- */

#include "grab_cases.h"

static const struct grab_traits grab_traits = {CHARACTER_E102,
                                               e102_try_grab,
                                               e102_try_take_lifted,
                                               e102_try_throw,
                                               NULL,
                                               E102_GRIP,
                                               E102_LIFT,
                                               E102_HOLD_STAND,
                                               E102_PUT_DOWN,
                                               E102_THROW,
                                               E102_AIR_THROW,
                                               E102_STAND,
                                               E102_FALL,
                                               ACTION_GRIP_START,
                                               ACTION_LIFT,
                                               ACTION_LIFT,
                                               ACTION_PUT_DOWN,
                                               ACTION_THROW,
                                               ACTION_THROW_AT,
                                               ACTION_AIR_THROW,
                                               ACTION_AIR_THROW_AT,
                                               ACTION_FALL,
                                               FALSE,
                                               TRUE,
                                               12.0F,
                                               12.0F,
                                               24.0F,
                                               20.0F,
                                               2.0F,
                                               0.8F,
                                               3.0F,
                                               0,
                                               0};

GRAB_TESTS(grab_traits)
