/* src/player/tails.c's tests: Tails started by the step, and each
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

/* tails_moves.h's, which keeps what each after-image is drawn with */
static void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "player/tails.c"
#undef njSetConstantMaterial

#include "player_fakes.h"
#include "player_sweep.h"
#include "plane_world.h"
#include "character_run.h"

/* object/helpers.c's */
Float vector_normalize(NJS_VECTOR *vector)
{
    Float length = njScalor(vector);

    if (length < 0.000001F) {
        vector->x = vector->z = 0.0F;
        vector->y = 1.0F;
    }
    njUnitVector(vector);
    return length;
}

#include "character_situations.h"

#define MODES (TAILS_EDIT + 1)

/* the actions, given motions before any test runs */
__attribute__((constructor)) static void tails_actions_fill(void)
{
    int i;

    /* what his ears and tails bend from and into */
    bend_from(&tails_head_model);
    bend_from(&tails_fly_head_model);
    bend_from(tails_tail_wave_shape);
    bend_into(&tails_head_sway_model);
    bend_into(tails_tail0_wave_model);
    bend_into(tails_tail1_wave_model);
    for (i = 0; i < (int)(sizeof tails_actions / sizeof tails_actions[0]);
         i++) {
        if (tails_actions[i].action != NULL &&
            tails_actions[i].action->object == NULL) {
            tails_actions[i].action->object =
                i == ACTION_FLY || i == ACTION_FLY_FAST ? &tails_fly_object
                                                        : &tails_object;
        }
    }
    actions_fill(tails_actions,
                 (int)(sizeof tails_actions / sizeof tails_actions[0]));
}

TEST(the_start_readies_the_character_standing)
{
    struct player *record = character_start(tails_step, CHARACTER_TAILS);

    CHECK(record != NULL);
    CHECK_INT(work.mode, TAILS_STAND);
    CHECK_INT(PLAYER_VARS(&work)->character, CHARACTER_TAILS);
    CHECK(record->anim.actions == tails_actions);
    CHECK(work.collision != NULL);
    CHECK(player_task.destructor != NULL);
    CHECK(player_task.draw != NULL);
}

TEST(left_alone_standing_it_stays_on_the_floor)
{
    CHECK_INT(character_after(tails_step, CHARACTER_TAILS, 0, 30), TAILS_STAND);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK(work.flags & PLAYER_ON_LAND);
}

TEST(jump_pressed_standing_it_leaves_the_floor_upward)
{
    struct player *record = motion.record;

    character_after(tails_step, CHARACTER_TAILS, 2, 1);
    record = motion.record;
    CHECK(record->speed.y > 0.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
}

TEST(the_stick_ahead_standing_it_walks_ahead)
{
    character_after(tails_step, CHARACTER_TAILS, 1, 10);
    CHECK_INT(work.mode, TAILS_WALK);
    CHECK(motion.record->speed.x > 0.0F);
}

/* each mode from the ground and the air under every script, its steps
 * folded: one fingerprint a mode */
TEST(each_mode_keeps_its_fingerprint)
{
#ifdef SA_US
    static const Uint32 pinned[MODES - 1] = {
        0x139d9540, 0x7667ad84, 0xdb6761b4, 0xb7722a77, 0x188028b5, 0x959a93b2,
        0xa9d3ff07, 0x989b0ca3, 0xf20dfea3, 0x8adb0b8a, 0x9ebd0eb2, 0x47bb6c37,
        0xd8b528cf, 0x516e0db9, 0x5a5a77c6, 0x3b3a54db, 0x6439771b, 0xb083ee19,
        0xb6fcd74b, 0xaab1b50f, 0x42a27392, 0xaab1b50f, 0x3b3a54db, 0xaab1b50f,
        0x9ebd0eb2, 0xaab1b50f, 0x33d062cd, 0xc8d130c4, 0xf12c0da7, 0x12c121ab,
        0x305dd6ff, 0x47bb6c37, 0x03e3921b, 0x9ebd0eb2, 0x9ebd0eb2, 0xe25a5337,
        0xe25a5337, 0x9e09738c, 0x9e09738c, 0xb258df7e, 0xc140c5ff, 0xaab1b50f,
        0xb3d78019, 0x7fd40a39, 0xc8e132af, 0x48cb72c1, 0x39b2c469, 0x9f8dcd93,
        0x0fc09c19, 0x2d867f60, 0xb3c11225, 0x7aa8b0e5, 0xab44ec46, 0x3c544de6,
        0xab6388c4, 0x6529296c, 0x9821dbb1, 0xaab1b50f, 0x2886e7c3, 0x1857f2ba,
        0x788ce699, 0xdf53a419, 0x4c9c5499,
    };
#else
    static const Uint32 pinned[MODES - 1] = {
        0x24acb6e2, 0x5c22aa06, 0x2e8b505b, 0x572239e0, 0x86fe1901, 0xc60f4e18,
        0x0ac307c8, 0x07e9a69c, 0xcfecbde0, 0x694ba408, 0xa90d0fcc, 0xd0bd457d,
        0x5b539443, 0x6ea7559b, 0x98d1242b, 0x6a18cc25, 0x0cec04d9, 0xb083ee19,
        0xbcadbb9d, 0xb14ce7c3, 0xac15979d, 0xb14ce7c3, 0x6a18cc25, 0xb14ce7c3,
        0xa90d0fcc, 0xb14ce7c3, 0x905c078b, 0x3b6a7f3a, 0x98126615, 0x4c91ccc4,
        0x803b82e0, 0xd0bd457d, 0x74866f69, 0xa90d0fcc, 0xa90d0fcc, 0x245b71e8,
        0x245b71e8, 0xbf6b10a7, 0xbf6b10a7, 0x9e0926a9, 0x1d8e544b, 0xb14ce7c3,
        0xb3d78019, 0x7fd40a39, 0xc8e132af, 0x48cb72c1, 0x39b2c469, 0xae95c810,
        0x0fc09c19, 0x7b026464, 0xa99cdb36, 0x25ca937e, 0x92c2dc59, 0xabf7d6c5,
        0xab6388c4, 0x6529296c, 0xbecccaeb, 0xb14ce7c3, 0x2886e7c3, 0x1857f2ba,
        0x788ce699, 0xdf53a419, 0x4c9c5499,
    };
#endif
    Uint32 got[MODES - 1];
    Bool same = TRUE;
    int i;

    character_sweep(tails_step, CHARACTER_TAILS, MODES, got);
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
#include "src/player/pins/tails.inc"
    };
    static Uint32 got[REQUESTS + SITUATIONS];

    situations_sweep(tails_step, CHARACTER_TAILS, MODES, TAILS_EDIT, got);
    CHECK(situations_match(got, pinned));
}

#include "tails_own.h"

/* ---- the way the head and eyes turn -------------------------------------- */

#include "look_cases.h"

static const struct look_traits look_traits = {
    tails_look_step, CHARACTER_TAILS, 0x1800, 0x200, 0x1000,
    0x400,           -0x800,          TRUE,   FALSE};

LOOK_TESTS(look_traits)

TEST(a_look_goes_ahead_without_the_tasks_work)
{
    look_goes_ahead_without_the_tasks_work(&look_traits);
}

TEST(a_look_is_made_for_its_nodes)
{
    struct player_look *look;

    reset();
    CHECK_INT(tails_look_create(1, &tails_look_nodes), TRUE);
    CHECK_INT(made, 1);
    CHECK_INT(made_levels[0], 2);
    CHECK(made_steps[0] == tails_look_step);
    CHECK_INT(PLAYER_VARS(made_tasks[0].work)->player, 1);
    look = &PLAYER_LOOK(&made_tasks[0])->look;
    CHECK_PTR(look->head, tails_look_nodes.head);
    CHECK_PTR(look->eye0, tails_look_nodes.eye0);
    CHECK_PTR(look->eye1, tails_look_nodes.eye1);
    CHECK_INT(look->head_y, 0);
    tasks_refused = TRUE;
    CHECK_INT(tails_look_create(0, &tails_look_nodes), FALSE);
}

TEST(the_eyes_slide_over_the_face)
{
    static const NJS_VECTOR normals[2] = {{0.932285F, 0.061793F, 0.356407F},
                                          {0.932285F, 0.061793F, -0.356407F}};

    look_slides_the_eyes(&look_traits, &normals[0], &normals[1]);
}

/* ---- the sway of his hair ------------------------------------------------ */

#include "sway_cases.h"

static void place_hair(NJS_OBJECT *object)
{
    sway_place(tails_actions, object, CHARACTER_TAILS);
    tails_head_model = tails_fly_head_model = sway_model;
    tails_fly_head_model.nbPoint = 2;
    tails_head_sway_model = swayed_model;
    tails_head[0].model = tails_fly_head[0].model = NULL;
}

TEST(his_hair_bobs_with_his_speed)
{
    place_hair(&tails_object);
    sway_check_bob(tails_sway_step, 1.0F, 4.0F, 0.99F, 0xc00, 260);
    place_hair(&tails_object);
    sway_check_bob(tails_sway_step, 9.0F, 4.0F, 0.99F, 0xc00, 320);
}

TEST(his_hair_turns_by_where_it_is)
{
    Angle ang;

    place_hair(&tails_object);
    sway_point(0, 1.0F, -3.1F, 1.7F); /* low at a side */
    sway_point(1, 4.0F, -5.0F, -2.0F);
    sway_point(2, 1.0F, -3.0F, 1.7F); /* higher there */
    sway_point(3, 5.0F, 2.0F, -3.0F);
    sway_point(4, 2.3F, 1.0F, 1.6F); /* the front, by half */
    sway_point(5, 6.0F, -4.0F, 0.0F);
    sway_point(6, 2.2F, 1.0F, 1.6F); /* and the rest stays */
    sway_point(7, -4.0F, -4.0F, -1.6F);
    tails_sway_step(&swaying);
    CHECK_PTR(tails_head[0].model, &tails_head_sway_model);
    CHECK_PTR(tails_fly_head[0].model, &tails_head_sway_model);
    motion.speed.z = 2.0F;
    tails_sway_step(&swaying);
    ang = swaying_work.ang.z;
    CHECK(ang > 0x800);
    sway_check(0, -0.3F, -1.2F, ang);
    sway_check(1, -0.3F, -1.2F, ang);
    sway_check(2, -2.5F, 0.0F, ang);
    sway_check(3, -2.5F, 0.0F, ang);
    sway_check(4, -0.25F, 0.0F, ang >> 1);
    sway_check(5, -0.25F, 0.0F, ang >> 1);
    sway_check_still(6);
    sway_check_still(7);
    swaying.destructor(&swaying);
    CHECK_PTR(tails_head[0].model, &tails_head_model);
    CHECK_PTR(tails_fly_head[0].model, &tails_fly_head_model);
}

TEST(his_hair_sways_on_his_flying_model_too)
{
    static NJS_OBJECT another;

    place_hair(&tails_fly_object);
    sway_point(1, 1.0F, 1.0F, 5.0F);
    sway_point(2, 1.0F, 1.0F, 5.0F);
    tails_sway_step(&swaying);
    tails_sway_step(&swaying);
    CHECK_NEAR(sway_to[1].x, 1.0F, 1e-5F);
    sway_check_still(2); /* it has two points */
    place_hair(&another);
    tails_sway_step(&swaying);
    CHECK_INT(swaying_work.mode, SWAY_INIT);
    CHECK_PTR(tails_head[0].model, NULL);
}

#include "tails_moves.h"

/* ---- the bars and ledges he goes along ------------------------------------
 */

#include "hang_cases.h"

static const struct hang_traits bar_traits = {
    tails_hang_move,
    CHARACTER_TAILS,
    TAILS_HANG,
    2.0F,
    {0.0F, 32.0F},
    62.0F,
    {ACTION_HANG_SWAPPED, ACTION_HANG},
    0};

HANG_TESTS(bar_traits)

static const struct hang_traits ledge_traits = {
    tails_ledge_move, CHARACTER_TAILS, TAILS_LEDGE, 2.0F,
    {16.0F, 30.0F},   30.0F,           {0, 0},      SE_LEDGE_VOICE};

LEDGE_TESTS(ledge_traits)

/* ---- his attack as a request comes ---- */

#include "request_cases.h"

REQUEST_TEST(a_request_ends_an_attack, tails_try_request, CHARACTER_TAILS,
             "bkebbeeebbbbkbbeeeeeeekbkkkkekeekeeeeeeekekbkkkkke")

REQUEST_TEST(a_request_ends_an_attack_with_full_hands,
             tails_try_request_holding, CHARACTER_TAILS,
             "bkkkkkkkkkkkkbkkkkeekkkkkkkkekekkeekkeekkkkkkkkkke")

/* ---- what he grabs, carries and throws ---- */

#include "grab_cases.h"

static Bool release_it(struct task_work *own, struct task_motion *unused,
                       struct player *record)
{
    (void)unused;
    return tails_try_release(own, record);
}

static const struct grab_traits grab_traits = {CHARACTER_TAILS,
                                               tails_try_grab,
                                               tails_try_take_lifted,
                                               tails_try_throw,
                                               release_it,
                                               TAILS_GRIP,
                                               TAILS_LIFT,
                                               TAILS_HOLD_STAND,
                                               TAILS_PUT_DOWN,
                                               TAILS_THROW,
                                               TAILS_AIR_THROW,
                                               TAILS_STAND,
                                               TAILS_FALL,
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

#define BOARD_SET tails_set_board_action
#define BOARD_CHARACTER CHARACTER_TAILS
#define BOARD_LEFT ACTION_BOARD_LEAN_LEFT
#define BOARD_RIGHT ACTION_BOARD_LEAN_RIGHT
#define BOARD_SLOWEST ACTION_BOARD_SLOW_ONCE
#include "board_cases.h"

/* ---- the poles he circles ---------------------------------------------------
 */

#include "circle_cases.h"

static const struct circle_traits circle_traits = {
    tails_choose_mode,   CHARACTER_TAILS,    TAILS_CIRCLE,  TAILS_CIRCLE_DOWN,
    TAILS_CIRCLE_LEFT,   TAILS_CIRCLE_RIGHT, ACTION_CIRCLE, ACTION_CIRCLE_LEFT,
    ACTION_CIRCLE_RIGHT, ACTION_CIRCLE_LAND};

CIRCLE_TESTS(circle_traits)
