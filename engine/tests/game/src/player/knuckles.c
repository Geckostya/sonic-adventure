/* src/player/knuckles.c's tests: Knuckles started by the step, and each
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
#include "player/knuckles.c"

#include "player_fakes.h"
#include "player_sweep.h"
#include "plane_world.h"
#include "character_run.h"

/* as he digs, his steps and depth lie where the path's address does */
#define SWEEP_SKIPS(mode, request, situation)                                 \
    (((mode) == KNUCKLES_DIG_DOWN || (mode) == KNUCKLES_DIG_UP) &&            \
     (situation) == SITUATION_ON_A_PATH)
#include "character_situations.h"

#define MODES (KNUCKLES_EDIT + 1)

/* the actions, given motions before any test runs */
__attribute__((constructor)) static void knuckles_actions_fill(void)
{
    actions_fill(knuckles_actions,
                 (int)(sizeof knuckles_actions / sizeof knuckles_actions[0]));
}

TEST(the_start_readies_the_character_standing)
{
    struct player *record = character_start(knuckles_step, CHARACTER_KNUCKLES);

    CHECK(record != NULL);
    CHECK_INT(work.mode, KNUCKLES_STAND);
    CHECK_INT(PLAYER_VARS(&work)->character, CHARACTER_KNUCKLES);
    CHECK(record->anim.actions == knuckles_actions);
    CHECK(work.collision != NULL);
    CHECK(player_task.destructor != NULL);
    CHECK(player_task.draw != NULL);
}

TEST(left_alone_standing_it_stays_on_the_floor)
{
    CHECK_INT(character_after(knuckles_step, CHARACTER_KNUCKLES, 0, 30),
              KNUCKLES_STAND);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK(work.flags & PLAYER_ON_LAND);
}

TEST(jump_pressed_standing_it_leaves_the_floor_upward)
{
    struct player *record = motion.record;

    character_after(knuckles_step, CHARACTER_KNUCKLES, 2, 1);
    record = motion.record;
    CHECK(record->speed.y > 0.0F);
    CHECK_INT(work.flags & PLAYER_ON_LAND, 0);
}

TEST(the_stick_ahead_standing_it_walks_ahead)
{
    character_after(knuckles_step, CHARACTER_KNUCKLES, 1, 10);
    CHECK_INT(work.mode, KNUCKLES_WALK);
    CHECK(motion.record->speed.x > 0.0F);
}

/* each mode from the ground and the air under every script, its steps
 * folded: one fingerprint a mode */
TEST(each_mode_keeps_its_fingerprint)
{
#ifdef SA_US
    static const Uint32 pinned[MODES - 1] = {
        0x350d5b56, 0x350d5b56, 0xc3c91189, 0x78292ac9, 0xd4bb4bf4, 0xbfbee4b9,
        0x0a0f01a7, 0x87e78bf3, 0xe63d0ceb, 0x98951f71, 0xb3a9c830, 0xcc7442fe,
        0x56a998d3, 0x0257175a, 0x0c396dff, 0x31934319, 0x0ca799a9, 0xe665bbbf,
        0x23116499, 0x0cefde40, 0x7f306253, 0x1154a455, 0x350d5b56, 0x10aec079,
        0xbf0a15a6, 0xbf0a15a6, 0x5bfdf770, 0xbf0a15a6, 0x0ca799a9, 0xbf0a15a6,
        0x98951f71, 0xbf0a15a6, 0xe1a9bb2e, 0x81889ee3, 0x85f44d91, 0x133247f6,
        0x66d66322, 0x56a998d3, 0x97ef78ed, 0x98951f71, 0x98951f71, 0xf48309bd,
        0xf48309bd, 0x69afed9c, 0x69afed9c, 0xb1286be1, 0x0a86daea, 0x4f6962a3,
        0xbf0a15a6, 0xdca31da7, 0x285e49ba, 0xa29abb19, 0x74d105a0,
    };
#else
    static const Uint32 pinned[MODES - 1] = {
        0xe3914c03, 0xe3914c03, 0x420477f8, 0xec8b4c20, 0x7013f391, 0xbfbee4b9,
        0xcd056f1e, 0x0e722972, 0x0bf61fa6, 0xa8339bbc, 0xb3a9c830, 0xcc7442fe,
        0xef553bd6, 0x0257175a, 0x55e8e422, 0x31934319, 0x08df3884, 0x8f2276ba,
        0x23116499, 0x29cd109a, 0x25c48f86, 0x7440d360, 0xe3914c03, 0x10aec079,
        0xabe5ac0c, 0xabe5ac0c, 0xa82bbbe9, 0xabe5ac0c, 0x08df3884, 0xabe5ac0c,
        0xa8339bbc, 0xabe5ac0c, 0x9153497b, 0x944b398e, 0x5a8b5cb0, 0x14d9b633,
        0xd127004f, 0xef553bd6, 0x966744e0, 0xa8339bbc, 0xa8339bbc, 0xbc7ac338,
        0xbc7ac338, 0x69afed9c, 0x69afed9c, 0xb1286be1, 0x82ed52d0, 0xfa0abc44,
        0xabe5ac0c, 0xdca31da7, 0x285e49ba, 0xa29abb19, 0x74d105a0,
    };
#endif
    Uint32 got[MODES - 1];
    Bool same = TRUE;
    int i;

    character_sweep(knuckles_step, CHARACTER_KNUCKLES, MODES, got);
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
#include "src/player/pins/knuckles.inc"
    };
    static Uint32 got[REQUESTS + SITUATIONS];

    situations_sweep(knuckles_step, CHARACTER_KNUCKLES, MODES, KNUCKLES_EDIT,
                     got);
    CHECK(situations_match(got, pinned));
}
