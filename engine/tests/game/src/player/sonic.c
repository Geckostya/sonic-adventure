/* src/player/sonic.c's tests: Sonic started by his step, and each of his
 * modes run from the ground and the air under scripts of the pad in a
 * world of a floor and a wall, with player.c's own moves and collisions
 * under him */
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
#include "player/sonic.c"

#include "player_fakes.h"
#include "player_sweep.h"
#include "plane_world.h"
#include "character_run.h"

/* asked to hang while he circles a task, to circle while he hangs, or to
 * hold one as he hangs, he forgets the task he was just given and the next
 * step reads through NULL. a leap from a task he hung on forgets it too, so
 * he can't hold one there. an event as he rolls down a slope makes
 * his speed NaN */
#define SWEEP_SKIPS(mode, request, situation)                                  \
    (((mode) >= SONIC_CIRCLE && (mode) <= SONIC_CIRCLE_RIGHT &&                \
      (request) == PLAYER_MODE_DANGLE) ||                                      \
     ((mode) >= SONIC_DANGLE && (mode) <= SONIC_DANGLE_CLIMB &&                \
      ((request) == PLAYER_MODE_CIRCLE || (request) == PLAYER_MODE_HOLD)) ||   \
     ((mode) == SONIC_DANGLE_LEAP && HOLDS_FROM_THE_START(situation)) ||       \
     (((mode) == SONIC_SLOPE_ROLL || (mode) == SONIC_SLOPE_ROLL_FALL) &&       \
      (situation) == SITUATION_EVENTS))

/* near things to attack, near rings to dash along, and a long charge with
 * every item, the action button let go at the end */
static void sonic_situation_step(int which, struct player *record, int i);
#define OWN_SITUATION_STEP(which, record, i)                                   \
    sonic_situation_step(which, record, i)
#include "character_situations.h"

static void sonic_situation_step(int which, struct player *record, int i)
{
    int k;

    record->upgrades = which == 1 ? PLAYER_SONIC_LIGHT_SHOES : 0x7fff;
    if (which != 1) {
        near_tasks[0].work = &touched_work;
        near_tasks[0].distance = 40.0F;
        near_tasks[1].work = &prop_work;
        near_tasks[1].distance = 20.0F;
        prop_collision.kind = COLLISION_ITEM;
    }
    if (which != 2) {
        for (k = 0; k < 3; k++) {
            near_rings[k].work = k == 1 ? &prop_work : &touched_work;
            near_rings[k].distance = k == 1 ? 9.0F : 200.0F;
        }
        if (i == 25) {
            near_rings[0].work = NULL;
        }
    }
    if (i == 2) {
        if (which == 2) {
            record->own.sonic.curled_steps = 299;
        } else {
            work.flags |= SONIC_CHARGED;
        }
    }
    if (which == 0 && i >= 12) {
        record->own.sonic.curled_steps |= 32;
    }
}

#define MODES (SONIC_EDIT + 1)

/* his actions, given motions before any test runs */
__attribute__((constructor)) static void sonic_actions_fill(void)
{
    actions_fill(sonic_actions,
                 (int)(sizeof sonic_actions / sizeof sonic_actions[0]));
}

TEST(sonics_start_makes_him_stand_ready)
{
    struct player *record = character_start(sonic_step, CHARACTER_SONIC);

    CHECK_INT(work.mode, SONIC_STAND);
    CHECK_INT(PLAYER_VARS(&work)->character, CHARACTER_SONIC);
    CHECK(record->anim.actions == sonic_actions);
    CHECK(work.collision != NULL);
    CHECK(player_task.destructor == sonic_destroy);
    CHECK(player_task.draw == sonic_draw);
    /* player_init's bubbles, then his look, his mouth and his sway */
    CHECK_INT(made, 4);
    CHECK(made_steps[1] == sonic_look_step);
    CHECK(made_steps[2] == sonic_mouth_start);
    CHECK(made_steps[3] == sonic_sway_step);
    CHECK_INT(PLAYER_VARS(&made_works[2])->player, 0);
}

/* standing on the floor, he steps once under the script's first step */
static struct player *standing(int script)
{
    struct player *record = character_start(sonic_step, CHARACTER_SONIC);

    prop_setup(record);
    record->held = NULL;
    work.flags |= PLAYER_ON_LAND;
    script_step(script, 0);
    sonic_step(&player_task);
    return record;
}

TEST(jump_pressed_standing_he_jumps_up)
{
    struct player *record = standing(2);

    CHECK_INT(work.mode, SONIC_JUMP);
    CHECK(record->speed.y > 0.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
}

TEST(the_stick_ahead_standing_he_walks)
{
    struct player *record = standing(1);
    int i;

    for (i = 1; i < 10; i++) {
        script_step(1, i);
        sonic_step(&player_task);
    }
    CHECK_INT(work.mode, SONIC_WALK);
    CHECK(record->speed.x > 0.0F);
}

TEST(let_go_standing_he_stays)
{
    standing(0);
    CHECK_INT(work.mode, SONIC_STAND);
    CHECK_FLOAT(work.pos.y, 0.0F);
}

/* each mode from the ground and the air under every script, its steps
 * folded: one fingerprint a mode */
TEST(each_mode_keeps_its_fingerprint)
{
#ifdef SA_US
    static const Uint32 pinned[MODES - 1] = {
        0x56947d06, 0x1e410f45, 0x349bdfb6, 0xd1bf82e4, 0x14266cd7, 0xa1a50e93,
        0x3a2d40c6, 0xa2f5be06, 0x585090cc, 0x5286f554, 0x7db80a55, 0x9c6350dd,
        0x8b0ce6d9, 0x4b821c73, 0x480ebeb6, 0xcb7a7c93, 0xc355ab57, 0xf5456ad1,
        0xacfd4fde, 0x73350a19, 0x95b1c561, 0x2c430d26, 0xf5456ad1, 0x2c430d26,
        0x8b0ce6d9, 0x2c430d26, 0x1f88c294, 0x35cc2e62, 0xe151e92a, 0x5e90fd48,
        0x7f24fe3c, 0x480ebeb6, 0x074a028f, 0x8b0ce6d9, 0x8b0ce6d9, 0xc081a185,
        0xc081a185, 0x9e10d185, 0x9e10d185, 0xbe30ba4d, 0xdb894c7e, 0x2c430d26,
        0x94f2b072, 0x904acf5a, 0x8dce6819, 0xfed8c03a, 0xd10209d9, 0x02df0fff,
        0xc8876cf7, 0xd744b158, 0x58c9ac87, 0xdc962099, 0xe6f51bff, 0xf4da2847,
        0xc0d65671, 0x98759a5b, 0xa1ecfafb, 0x49a76279, 0x78930a19, 0x98759a5b,
        0x03e36014, 0x5a963a08, 0x4c9c5499, 0xcb728859, 0xd116584f, 0xf1a7f003,
        0xa139cc7d, 0x1443bad0, 0x69bec5af, 0x5fa622fc, 0x8b6683df, 0xd6b0142f,
        0xceb135f3, 0x06157301, 0x5c7e5f17, 0xf679256f, 0x3c053e4b, 0xd1872afa,
        0x0302ab62, 0x2c430d26, 0x1faa77f7, 0x89001f4a, 0xa797d855,
    };
#else
    static const Uint32 pinned[MODES - 1] = {
        0x1e088574, 0x818ae14f, 0x03e0aa78, 0x01de8012, 0xc6dfe1f4, 0xb7d8d8b1,
        0x15ccd712, 0x29e1a470, 0x815d887e, 0x502e5776, 0x56824cc6, 0x40ba39cf,
        0x44160c5f, 0xe0762e75, 0xf0932d40, 0x02b74c57, 0x103b605d, 0x0c89ca5f,
        0x490b4a0c, 0x73350a19, 0x1a1d24a6, 0xca09af86, 0x0c89ca5f, 0xca09af86,
        0x44160c5f, 0xca09af86, 0x83c5bf92, 0xbbd1b604, 0x8f6057d4, 0x1d265f5a,
        0x2aa3ceb6, 0xf0932d40, 0x1bd9c3d5, 0x44160c5f, 0x44160c5f, 0xf21305e3,
        0xf21305e3, 0xad802c91, 0xad802c91, 0x7bb2dc76, 0x561411be, 0xca09af86,
        0xcf247b7b, 0x904acf5a, 0x8dce6819, 0xfed8c03a, 0xd10209d9, 0x02df0fff,
        0xc8876cf7, 0xd744b158, 0x58c9ac87, 0xdc962099, 0xe6f51bff, 0xf4da2847,
        0xc0d65671, 0x98759a5b, 0xa1ecfafb, 0x49a76279, 0x78930a19, 0x98759a5b,
        0x8c955e4d, 0x703f7c10, 0x4c9c5499, 0xf542eefb, 0x93da66ef, 0x87f17833,
        0x4b941ef6, 0xbe441160, 0xbc842545, 0x8245db09, 0x7477edbd, 0xc494bb4d,
        0x2542f81d, 0x9f6dd84b, 0xa1ba0585, 0x61a21dc5, 0x223226c1, 0x5f89f11c,
        0x051e3c11, 0xca09af86, 0x1faa77f7, 0x89001f4a, 0xa797d855,
    };
#endif
    Uint32 got[MODES - 1];
    Bool same = TRUE;
    int i;

    character_sweep(sonic_step, CHARACTER_SONIC, MODES, got);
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
#include "src/player/pins/sonic.inc"
    };
    static Uint32 got[REQUESTS + SITUATIONS];

    situations_sweep(sonic_step, CHARACTER_SONIC, MODES, SONIC_EDIT, got);
    CHECK(situations_match(got, pinned));
}

/* ---- the way the head and eyes turn -------------------------------------- */

#include "look_cases.h"

static const struct look_traits look_traits = {
    sonic_look_step, CHARACTER_SONIC, 0x2000, 0x200, 0x1b00,
    0x800,           -0xd00,          FALSE,  TRUE};

LOOK_TESTS(look_traits)

TEST(a_look_goes_ahead_without_the_tasks_work)
{
    look_goes_ahead_without_the_tasks_work(&look_traits);
}

TEST(a_look_is_made_for_its_nodes)
{
    struct player_look *look;

    reset();
    CHECK_INT(sonic_look_create(1, sonic_look_nodes), TRUE);
    CHECK_INT(made, 1);
    CHECK_INT(made_levels[0], 2);
    CHECK(made_steps[0] == sonic_look_step);
    CHECK_INT(PLAYER_VARS(made_tasks[0].work)->player, 1);
    look = &PLAYER_LOOK(&made_tasks[0])->look;
    CHECK_PTR(look->head, sonic_look_nodes[0]);
    CHECK_PTR(look->eye0, sonic_look_nodes[1]);
    CHECK_PTR(look->eye1, sonic_look_nodes[2]);
    CHECK_INT(look->head_y, 0);
    tasks_refused = TRUE;
    CHECK_INT(sonic_look_create(0, sonic_look_nodes), FALSE);
}

/* ---- the bars and ledges he goes along ------------------------------------
 */

#include "hang_cases.h"

static const struct hang_traits bar_traits = {
    sonic_hang_move,
    CHARACTER_SONIC,
    SONIC_HANG,
    2.0F,
    {0.0F, 32.0F},
    62.0F,
    {ACTION_HANG, ACTION_HANG_HALFWAY},
    0};

HANG_TESTS(bar_traits)

static const struct hang_traits ledge_traits = {
    sonic_ledge_move, CHARACTER_SONIC, SONIC_LEDGE, 2.0F,
    {16.0F, 30.0F},   30.0F,           {0, 0},      SE_LEDGE_VOICE};

LEDGE_TESTS(ledge_traits)

#include "edit_cases.h"

EDIT_TESTS(sonic_edit, CHARACTER_SONIC)

/* ---- his attack as a request comes ---- */

#include "request_cases.h"

REQUEST_TEST(a_request_ends_an_attack, sonic_try_request, CHARACTER_SONIC,
             "bkebbeeebbbbkbbeeeeeeeebkkkkeeeebeeeebeekebbkekkke")

REQUEST_TEST(a_request_ends_an_attack_with_full_hands,
             sonic_try_request_holding, CHARACTER_SONIC,
             "bkkkkkkkkkkkkbkkkkkekkekkkkkekekbeekkbekkkbkkekkke")

/* ---- what he grabs, carries and throws ---- */

#include "grab_cases.h"

static const struct grab_traits grab_traits = {CHARACTER_SONIC,
                                               sonic_try_grab,
                                               sonic_try_take_lifted,
                                               sonic_try_throw,
                                               sonic_try_release,
                                               SONIC_GRIP,
                                               SONIC_LIFT,
                                               SONIC_HOLD_STAND,
                                               SONIC_PUT_DOWN,
                                               SONIC_THROW,
                                               SONIC_AIR_THROW,
                                               SONIC_STAND,
                                               SONIC_FALL,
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
                                               SE_LIFT,
                                               SE_THROW};

GRAB_TESTS(grab_traits)

RELEASE_TESTS(grab_traits)

/* ---- his board ------------------------------------------------------------
 */

#define BOARD_SET sonic_set_board_action
#define BOARD_CHARACTER CHARACTER_SONIC
#define BOARD_LEFT ACTION_BOARD_LEAN_MINUS
#define BOARD_RIGHT ACTION_BOARD_LEAN_PLUS
#define BOARD_SLOWEST ACTION_BOARD_STRAIGHTEN
#include "board_cases.h"

/* ---- the poles he circles ---------------------------------------------------
 */

#include "circle_cases.h"

static const struct circle_traits circle_traits = {
    sonic_choose_mode,   CHARACTER_SONIC,    SONIC_CIRCLE,  SONIC_CIRCLE_DOWN,
    SONIC_CIRCLE_LEFT,   SONIC_CIRCLE_RIGHT, ACTION_CIRCLE, ACTION_CIRCLE_LEFT,
    ACTION_CIRCLE_RIGHT, ACTION_CIRCLE_LAND};

CIRCLE_TESTS(circle_traits)
