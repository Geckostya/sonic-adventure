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

/* as he digs, his steps and depth lie where the path's address does, so what
 * a path gives there differs with where the program is loaded */
#define ASKS_FOR_A_PATH(request)                                               \
    ((request) == PLAYER_MODE_PATH || (request) == PLAYER_MODE_PATH_SPIN ||    \
     (request) == PLAYER_MODE_JOIN_PATH ||                                     \
     (request) == PLAYER_MODE_PATH_SLIDE || (request) == PLAYER_MODE_HANG ||   \
     (request) == PLAYER_MODE_LEDGE || (request) == PLAYER_MODE_HOLD)
#define SWEEP_SKIPS(mode, request, situation)                                  \
    (((mode) == KNUCKLES_DIG_DOWN || (mode) == KNUCKLES_DIG_UP) &&             \
     ((situation) == SITUATION_ON_A_PATH ||                                    \
      (situation) == SITUATION_HANGING || ASKS_FOR_A_PATH(request)))

/* a target to home in on, a full charge with his claws, and a turn of the
 * stick in the glide */
static void knuckles_situation_step(int which, struct player *record, int i);
#define OWN_SITUATION_STEP(which, record, i)                                   \
    knuckles_situation_step(which, record, i)
#include "character_situations.h"

static void knuckles_situation_step(int which, struct player *record, int i)
{
    record->upgrades = 0x7fff;
    if (which == 0) {
        near_tasks[0].work = &touched_work;
        near_tasks[0].distance = 90.0F;
        near_tasks[1].work = &prop_work;
        near_tasks[1].distance = i < 20 ? 60.0F : 4.0F;
        if (i == 1) {
            CHARGE(record) = KNUCKLES_CHARGED;
        }
    } else if (which == 1) {
        pad_records[0].on |= pad_action_buttons;
        if (i == 1) {
            CHARGE(record) = KNUCKLES_CHARGED - 6;
        }
    } else {
        pad_sticks[0].stroke = 1.0F;
        pad_sticks[0].ang = (Angle)((i / 8) * 0x6000);
        pad_records[0].on |= pad_jump_buttons;
    }
}

#define MODES (KNUCKLES_EDIT + 1)

/* the actions, given motions before any test runs */
__attribute__((constructor)) static void knuckles_actions_fill(void)
{
    int i;

    /* what his quills bend from and into, of each of his two heads */
    bend_from(&knuckles_head_model);
    bend_from(&knuckles_b_head_model);
    bend_into(&knuckles_head_sway_model);
    for (i = 0; i < (int)(sizeof knuckles_actions / sizeof knuckles_actions[0]);
         i++) {
        if (knuckles_actions[i].action != NULL &&
            knuckles_actions[i].action->object == NULL) {
            knuckles_actions[i].action->object =
                i & 1 ? &knuckles_b_object : &knuckles_object;
        }
    }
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
        0xe2e5e6f2, 0xe2e5e6f2, 0xed87fdc5, 0x0d3cf275, 0xbcfa4ae9, 0xd008fc64,
        0x89b2c7ec, 0x791ec778, 0xe33c35c0, 0x9dce309d, 0xb13caed8, 0xa4f8ae06,
        0xdf39e8a4, 0xf44fa9e9, 0x504ec69b, 0x31934319, 0x30dd2f03, 0xa3449a20,
        0x23116499, 0x0cefde40, 0x4adce3a8, 0x0c7d2205, 0xe2e5e6f2, 0x7bf6e542,
        0x0a9a6b58, 0x0a9a6b58, 0x767f5255, 0x0a9a6b58, 0x30dd2f03, 0x0a9a6b58,
        0x9dce309d, 0x0a9a6b58, 0xd8625bca, 0x77aa3c5f, 0x1633433d, 0x07527ba1,
        0x14683d3d, 0xdf39e8a4, 0x5be8ec19, 0x9dce309d, 0x9dce309d, 0x9e3afd42,
        0x9e3afd42, 0x97a0c367, 0x97a0c367, 0x6c520609, 0xa1f16e44, 0x4b8fa242,
        0x0a9a6b58, 0xdca31da7, 0x285e49ba, 0xa29abb19, 0xfc7689c4,
    };
#else
    static const Uint32 pinned[MODES - 1] = {
        0xc642faef, 0xc642faef, 0x9cab08ec, 0x2b6eb9cc, 0xeaf2a54c, 0x110c543a,
        0x5d69aa95, 0x80027771, 0x0de5428d, 0xab6531b8, 0xdf7fdd7a, 0x481c9920,
        0xff2f894d, 0xf44fa9e9, 0xe1f7182e, 0x31934319, 0xb40987e6, 0xdd291965,
        0x23116499, 0x29cd109a, 0x1ed850ed, 0xfbae30d8, 0xc642faef, 0x7bf6e542,
        0x290d4d5a, 0x290d4d5a, 0xe83d3f4c, 0x290d4d5a, 0xb40987e6, 0x290d4d5a,
        0xab6531b8, 0x290d4d5a, 0x8e7c4a57, 0x26d3375a, 0x645771bc, 0xd6fe5014,
        0x4bfc9c88, 0xff2f894d, 0x54eecc3c, 0xab6531b8, 0xab6531b8, 0xc4f21ca3,
        0xc4f21ca3, 0x97a0c367, 0x97a0c367, 0xd7c930d1, 0x4bdf8846, 0x4b8fa242,
        0x290d4d5a, 0xdca31da7, 0x285e49ba, 0xa29abb19, 0xfc7689c4,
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

/* ---- the hunt for the master emerald's pieces ---------------------------- */

static int hunter; /* whose game it is. 0 is Sonic */
static struct task *killed;
static int clears, stops, restarts, times_drawn, radar_sprites;
static int radar_sprite;
static NJS_POINT3 radar_pos, restarted_at;
static Float radar_scale, radar_alpha, floor_below;

int get_character(void)
{
    return hunter;
}

void task_kill(struct task *task)
{
    killed = task;
}

void stage_clear(void)
{
    clears++;
}

void time_stop(void)
{
    stops++;
}

void restart_save(NJS_POINT3 *pos, struct angles *ang)
{
    (void)ang;
    restarts++;
    restarted_at = *pos;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    (void)x;
    (void)y;
    (void)z;
    (void)slope;
    return floor_below;
}

void time_get_whole(Uint8 *minutes, Uint8 *seconds)
{
    *minutes = 2;
    *seconds = 34;
}

void hud_draw_time(struct hud_layout *layout, int minutes, int seconds)
{
    (void)layout;
    CHECK_INT(minutes, 2);
    CHECK_INT(seconds, 34);
    times_drawn++;
}

void knuckles_draw_radar_sprite(NJS_POINT3 *pos, int sprite, Float scale,
                                Float alpha)
{
    radar_sprites++;
    radar_sprite = sprite;
    radar_pos = *pos;
    radar_scale = scale;
    radar_alpha = alpha;
}

/* Knuckles stands in Red Mountain's third act, and the hunt is on */
static void hunt(void)
{
    character_start(knuckles_step, CHARACTER_KNUCKLES);
    PLAYER_VARS(&work)->character = CHARACTER_KNUCKLES;
    hunter = CHARACTER_KNUCKLES;
    stage_act = STAGE_ACT(STAGE_MOUNTAIN, 2);
    floor_below = -20000.0F;
    memset(story_flags, 0, sizeof story_flags);
    memset(&work.pos, 0, sizeof work.pos);
    demo_playing = FALSE;
    edit_mode = 0;
    hud_hidden = 0;
    debug_hidden = -1;
    drawn = 1;
    made = 0;
    clears = stops = restarts = times_drawn = radar_sprites = 0;
    killed = NULL;
    CHECK(knuckles_pick_pieces());
}

static NJS_POINT3 place(Float x, Float y, Float z)
{
    NJS_POINT3 pos;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    return pos;
}

TEST(a_hunt_picks_a_piece_of_each_group)
{
    int i, buried = 0, second = 0;

    hunt();
    for (i = 0; i < 500; i++) {
        CHECK(knuckles_pick_pieces());
        CHECK_INT(knuckles_pieces[0].id & PIECE_GROUP, PIECE_FIRST);
        CHECK((knuckles_pieces[0].id & 15) < 6);
        /* none is buried until he can dig */
        CHECK_INT(knuckles_pieces[1].id & PIECE_GROUP, PIECE_SECOND);
        CHECK((knuckles_pieces[1].id & 15) < 6);
        CHECK_INT(knuckles_pieces[2].id & PIECE_GROUP, PIECE_THIRD);
        CHECK((knuckles_pieces[2].id & 15) < 3);
    }
    story_flags[FLAG_KNUCKLES_SHOVEL_CLAWS] = TRUE;
    for (i = 0; i < 500; i++) {
        CHECK(knuckles_pick_pieces());
        CHECK((knuckles_pieces[1].id & 15) < 6);
        if ((knuckles_pieces[1].id & PIECE_GROUP) == PIECE_BURIED) {
            buried++;
        } else {
            CHECK_INT(knuckles_pieces[1].id & PIECE_GROUP, PIECE_SECOND);
            second++;
        }
    }
    CHECK(buried > 150);
    CHECK(second > 150);
}

TEST(only_knuckles_hunts_and_only_where_pieces_lie)
{
    hunt();
    hunter = CHARACTER_SONIC;
    CHECK(!knuckles_pick_pieces());
    CHECK(!knuckles_pieces_picked);
    hunter = CHARACTER_KNUCKLES;
    stage_act = STAGE_ACT(STAGE_MOUNTAIN, 0);
    CHECK(!knuckles_pick_pieces());
    CHECK(!knuckles_pieces_picked);
}

TEST(the_mountains_demo_always_picks_the_same)
{
    hunt();
    demo_playing = TRUE;
    CHECK(knuckles_pick_pieces());
    CHECK_INT(knuckles_pieces[0].id, 0x13);
    CHECK_INT(knuckles_pieces[1].id, 0x24);
    CHECK_INT(knuckles_pieces[2].id, 0x40);
    demo_playing = FALSE;
}

TEST(the_nearest_found_piece_is_named)
{
    NJS_POINT3 from = place(0.0F, 0.0F, 0.0F);
    NJS_POINT3 pos = place(7.0F, 7.0F, 7.0F);
    NJS_POINT3 far_off = place(50.0F, 0.0F, 0.0F);
    NJS_POINT3 close_by = place(0.0F, 0.0F, 20.0F);
    Float distance = 1.0F;

    hunt();
    CHECK(!knuckles_nearest_piece(&from, &pos, &distance));
    CHECK_FLOAT(pos.x, 7.0F);
    CHECK_FLOAT(distance, 1.0F);
    /* only an id's low byte counts, and only the hunt's own three */
    CHECK(knuckles_find_piece(knuckles_pieces[0].id | 0x500, &far_off));
    CHECK(!knuckles_find_piece(PIECE_ID_FIRST - 1, &far_off));
    CHECK(!knuckles_find_piece(PIECE_ID_LAST + 1, &far_off));
    CHECK(!knuckles_find_piece(PIECE_THIRD | 15, &far_off));
    CHECK(knuckles_nearest_piece(&from, &pos, &distance));
    CHECK_FLOAT(distance, 50.0F);
    CHECK(knuckles_find_piece(knuckles_pieces[2].id, &close_by));
    CHECK(knuckles_nearest_piece(&from, &pos, &distance));
    CHECK_FLOAT(distance, 20.0F);
    CHECK_FLOAT(pos.z, 20.0F);
    /* a taken one no longer counts, nor can it be found again */
    CHECK(knuckles_take_piece(knuckles_pieces[2].id, &close_by));
    CHECK(!knuckles_find_piece(knuckles_pieces[2].id, &close_by));
    CHECK(knuckles_nearest_piece(&from, &pos, &distance));
    CHECK_FLOAT(distance, 50.0F);
    PLAYER_VARS(&work)->character = CHARACTER_SONIC;
    CHECK(!knuckles_nearest_piece(&from, &pos, &distance));
}

TEST(a_buried_piece_is_near_within_30)
{
    NJS_POINT3 from = place(0.0F, 0.0F, 0.0F);
    NJS_POINT3 at = place(29.0F, 0.0F, 0.0F);

    hunt();
    knuckles_pieces[1].id = PIECE_BURIED | 2;
    CHECK(!knuckles_buried_piece_near(&from));
    CHECK(knuckles_find_piece(PIECE_BURIED | 2, &at));
    CHECK(knuckles_buried_piece_near(&from));
    at.x = 30.0F;
    CHECK(knuckles_find_piece(PIECE_BURIED | 2, &at));
    CHECK(!knuckles_buried_piece_near(&from));
    at.x = 5.0F;
    CHECK(knuckles_find_piece(PIECE_BURIED | 2, &at));
    knuckles_pieces[1].id = PIECE_SECOND | 2;
    CHECK(!knuckles_buried_piece_near(&from));
}

TEST(a_taken_piece_moves_the_restart_point)
{
    NJS_POINT3 found = place(10.0F, 20.0F, 30.0F);
    NJS_POINT3 mark = place(1.0F, 2.0F, 3.0F);
    NJS_POINT3 from = place(100.0F, 100.0F, 100.0F);
    int first, third;

    hunt();
    first = knuckles_pieces[0].id;
    third = knuckles_pieces[2].id;
    CHECK(knuckles_find_piece(first, &found));
    floor_below = 4.0F;
    CHECK(knuckles_take_piece(first, &from));
    CHECK_INT(knuckles_pieces_taken, 1);
    CHECK_INT(restarts, 1);
    CHECK_FLOAT(restarted_at.y, 20.0F);
    CHECK_FLOAT(knuckles_finish_pos.x, 10.0F);
    CHECK_FLOAT(knuckles_finish_pos.y, 4.0F);
    /* its glow, its sprite, the time and his voice */
    CHECK_INT(made, 4);
    CHECK_FLOAT(made_works[0].pos.x, 100.0F);
    CHECK_FLOAT(made_works[1].pos.x, 285.0F);
    CHECK_FLOAT(made_works[1].pos.y, 418.0F);
    CHECK_INT(made_works[2].ang.x, 2);
    CHECK_INT(made_works[2].ang.y, 34);
    CHECK_INT(TASK_TIMER(&made_works[3]), 60);
    CHECK_INT(made_works[3].ang.x, 1158);
    CHECK(!knuckles_take_piece(first, &from));
    CHECK_INT(knuckles_pieces_taken, 1);
    /* a marked piece restarts him at its mark, set once */
    CHECK(knuckles_mark_piece(third, &mark));
    CHECK(!knuckles_mark_piece(third, &from));
    floor_below = -10000.0F;
    made = 0;
    CHECK(knuckles_take_piece(third, &from));
    CHECK_FLOAT(restarted_at.x, 1.0F);
    CHECK_FLOAT(knuckles_finish_pos.y, 2.0F);
    CHECK_FLOAT(made_works[1].pos.x, 285.0F + 70.0F);
    /* the last piece shows no time, and his voice comes sooner */
    made = 0;
    CHECK(knuckles_take_piece(knuckles_pieces[1].id, &from));
    CHECK_INT(made, 3);
    CHECK_INT(TASK_TIMER(&made_works[2]), 11);
    CHECK_INT(made_works[2].ang.x, 1160);
}

TEST(a_buried_piece_flies_from_him)
{
    NJS_POINT3 from = place(100.0F, 100.0F, 100.0F);

    hunt();
    work.pos.x = 6.0F;
    knuckles_pieces[1].id = PIECE_BURIED;
    CHECK(knuckles_take_piece(PIECE_BURIED, &from));
    CHECK_FLOAT(made_works[0].pos.x, 6.0F);
}

TEST(no_hunt_takes_no_calls)
{
    NJS_POINT3 at = place(0.0F, 0.0F, 0.0F);
    int id;

    hunt();
    id = knuckles_pieces[0].id;
    knuckles_pieces_picked = FALSE;
    CHECK(!knuckles_find_piece(id, &at));
    CHECK(!knuckles_mark_piece(id, &at));
    CHECK(!knuckles_take_piece(id, &at));
    knuckles_pieces_picked = TRUE;
    hunter = CHARACTER_SONIC;
    CHECK(!knuckles_find_piece(id, &at));
    CHECK(!knuckles_mark_piece(id, &at));
    CHECK(!knuckles_take_piece(id, &at));
}

static struct task radar;
static struct task_work radar_work;

static void radar_begin(void)
{
    hunt();
    memset(&radar, 0, sizeof radar);
    memset(&radar_work, 0, sizeof radar_work);
    radar.work = &radar_work;
    knuckles_radar_start(&radar);
    CHECK(radar.step == knuckles_radar_step);
    CHECK_INT(made, 1);
    CHECK(made_steps[0] == knuckles_icons_step);
}

/* the sprite the radar shows for the last piece, distance away */
static int sprite_at(Float distance)
{
    NJS_POINT3 pos = place(distance, 0.0F, 0.0F);

    CHECK(knuckles_find_piece(knuckles_pieces[2].id, &pos));
    radar_sprites = 0;
    knuckles_radar_step(&radar);
    CHECK_INT(radar_sprites, 3);
    CHECK_FLOAT(radar_pos.x, 285.0F + 70.0F);
    return radar_sprite;
}

TEST(the_radar_shows_how_near_a_piece_is)
{
    radar_begin();
    knuckles_radar_step(&radar);
    CHECK_INT(radar_sprites, 3);
    CHECK_INT(radar_sprite, 2);
    CHECK_FLOAT(radar_alpha, 0.2F);
    CHECK_INT(sprite_at(401.0F), 2);
    CHECK_INT(sprite_at(400.0F), 5);
    CHECK_FLOAT(radar_alpha, 1.0F);
    CHECK_INT(sprite_at(300.0F), 5);
    CHECK_INT(sprite_at(299.0F), 4);
    CHECK_INT(sprite_at(100.0F), 4);
    CHECK_INT(sprite_at(99.0F), 1);
    CHECK_INT(sprite_at(50.0F), 1);
    CHECK_INT(sprite_at(49.0F), 7);
    CHECK_INT(sprite_at(30.0F), 7);
    CHECK_INT(sprite_at(29.0F), 0);
    hud_hidden = -1;
    radar_sprites = 0;
    knuckles_radar_step(&radar);
    CHECK_INT(radar_sprites, 0);
}

/* steps from one beep to the next, distance from the piece */
static int beep_every(Float distance)
{
    int i;

    sprite_at(distance);
    TASK_TIMER(&radar_work) = 0;
    for (i = 1; i < 200; i++) {
        heard = 0;
        knuckles_radar_step(&radar);
        if (heard != 0) {
            return i;
        }
    }
    return 0;
}

TEST(the_radar_beeps_quicker_nearer)
{
    radar_begin();
    CHECK_INT(beep_every(401.0F), 0);
    CHECK_INT(beep_every(400.0F), 61);
    CHECK_INT(beep_every(200.0F), 19);
    CHECK_INT(beep_every(120.0F), 11);
    CHECK_INT(beep_every(10.0F), 9);
    /* the beep swells the sprite, which sinks back */
    knuckles_radar_step(&radar);
    CHECK_INT(RADAR_VARS(&radar_work)->pulse[2], 76 - 8 - 5 - 4);
}

TEST(the_radar_ends_with_the_hunt)
{
    radar_begin();
    edit_mode = 1;
    knuckles_pieces_picked = FALSE;
    knuckles_radar_step(&radar);
    CHECK(killed == NULL);
    edit_mode = 0;
    knuckles_radar_step(&radar);
    CHECK_PTR(killed, &radar);
    killed = NULL;
    stage_act = STAGE_ACT(STAGE_MOUNTAIN, 0);
    knuckles_radar_start(&radar);
    CHECK_PTR(killed, &radar);
}

TEST(the_third_piece_stops_the_time_and_clears_the_act)
{
    int i;

    radar_begin();
    knuckles_pieces_taken = 3;
    knuckles_finish_pos = place(3.0F, 4.0F, 5.0F);
    knuckles_radar_step(&radar);
    CHECK_INT(stops, 1);
    CHECK_INT(work.timer, KNUCKLES_TIMER_HELD);
    CHECK(radar.step == knuckles_finish_step);
    for (i = 0; i < 4; i++) {
        CHECK_INT(work.collision->shapes[i].push, PUSH_FIRM(PUSH_ALL));
    }
    for (i = 0; i < FINISH_STEPS; i++) {
        knuckles_finish_step(&radar);
        CHECK_INT(clears, 0);
    }
    knuckles_finish_step(&radar);
    CHECK_INT(clears, 1);
    CHECK_FLOAT(work.pos.y, 4.0F);
    CHECK(!knuckles_pieces_picked);
    CHECK_PTR(killed, &radar);
}

TEST(each_piece_taken_gets_an_icon_in_a_row)
{
    struct task icons = {0};
    struct task_work icons_work;
    struct task *icon;
    int i;

    hunt();
    memset(&icons_work, 0, sizeof icons_work);
    icons.work = &icons_work;
    knuckles_icons_step(&icons);
    CHECK_INT(made, 0);
    knuckles_pieces_taken = 2;
    knuckles_icons_step(&icons);
    CHECK_INT(made, 2);
    CHECK_FLOAT(made_works[0].scl.x, 588.0F);
    CHECK_FLOAT(made_works[1].scl.x, 518.0F);
    CHECK(killed == NULL);
    knuckles_pieces_taken = 3;
    knuckles_icons_step(&icons);
    CHECK_INT(made, 3);
    CHECK_PTR(killed, &icons);
    /* it waits, flies in, and settles at its place */
    icon = &made_tasks[1];
    for (i = 0; i < 17; i++) {
        knuckles_icon_step(icon);
    }
    CHECK_INT(radar_sprites, 0);
    knuckles_icon_step(icon);
    CHECK_INT(radar_sprites, 1);
    CHECK_FLOAT(radar_pos.x, 688.0F - 15.0F);
    for (i = 0; i < 300; i++) {
        knuckles_icon_step(icon);
    }
    CHECK_NEAR(radar_pos.x, 518.0F, 0.1F);
    CHECK_FLOAT(radar_alpha, 1.0F);
    CHECK_INT(radar_sprite, 3);
}

TEST(a_taken_sprite_flies_to_the_corner)
{
    struct task *sprite;
    int i;

    hunt();
    sprite = task_create(TASK_WORK, 6, knuckles_taken_icon_step);
    sprite->work->pos.x = 285.0F;
    sprite->work->pos.y = 418.0F;
    for (i = 0; i < 9; i++) {
        knuckles_taken_icon_step(sprite);
    }
    CHECK_NEAR(radar_pos.x, 285.0F + (403.0F * 0.5F), 0.01F);
    CHECK_NEAR(radar_pos.y, 418.0F - (348.0F * 0.25F), 0.01F);
    CHECK(killed == NULL);
    for (i = 9; i < 17; i++) {
        knuckles_taken_icon_step(sprite);
    }
    CHECK_PTR(killed, sprite);
}

TEST(the_time_blinks_and_ends)
{
    struct task *shown;
    int i;

    hunt();
    shown = task_create(TASK_WORK, 6, knuckles_time_step);
    shown->work->ang.x = 2;
    shown->work->ang.y = 34;
    for (i = 1; i <= 180; i++) {
        int before = times_drawn;

        knuckles_time_step(shown);
        CHECK_INT(times_drawn - before, (i & 0x98) != 0);
    }
    CHECK(killed == NULL);
    knuckles_time_step(shown);
    CHECK_PTR(killed, shown);
    killed = NULL;
    TASK_TIMER(shown->work) = 0;
    hud_hidden = -1;
    knuckles_time_step(shown);
    CHECK_PTR(killed, shown);
}

TEST(his_activity_is_told_by_his_mode)
{
    hunt();
    work.mode = KNUCKLES_DIG_DOWN;
    CHECK_INT(knuckles_get_activity(0), KNUCKLES_DIGGING_DOWN);
    work.mode = KNUCKLES_DIG_OUT;
    CHECK_INT(knuckles_get_activity(0), KNUCKLES_DIGGING_DOWN + 2);
    work.mode = KNUCKLES_PUNCH;
    CHECK_INT(knuckles_get_activity(0), KNUCKLES_PUNCHING);
    work.mode = KNUCKLES_CLIMB;
    CHECK_INT(knuckles_get_activity(0), KNUCKLES_CLIMBING);
    work.mode = KNUCKLES_CLIMB_OUT;
    CHECK_INT(knuckles_get_activity(0), KNUCKLES_CLIMBING_OUT);
    work.mode = KNUCKLES_GLIDE;
    CHECK_INT(knuckles_get_activity(0), KNUCKLES_GLIDING);
    work.mode = KNUCKLES_GLIDE_TURN;
    CHECK_INT(knuckles_get_activity(0), KNUCKLES_GLIDING);
    work.mode = KNUCKLES_WALK;
    CHECK_INT(knuckles_get_activity(0), 0);
    work.mode = KNUCKLES_CLIMB;
    PLAYER_VARS(&work)->character = CHARACTER_SONIC;
    CHECK_INT(knuckles_get_activity(0), 0);
}

/* ---- the way the head and eyes turn -------------------------------------- */

#include "look_cases.h"

static const struct look_traits look_traits = {knuckles_look_step,
                                               CHARACTER_KNUCKLES,
                                               0x2000,
                                               0x200,
                                               0x1b00,
                                               0x800,
                                               -0xd00,
                                               FALSE,
                                               TRUE};

LOOK_TESTS(look_traits)

TEST(a_look_goes_ahead_without_the_tasks_work)
{
    look_goes_ahead_without_the_tasks_work(&look_traits);
}

TEST(a_look_is_made_for_its_nodes)
{
    struct player_look *look;

    reset();
    CHECK_INT(knuckles_look_create(1, knuckles_look_nodes), TRUE);
    CHECK_INT(made, 1);
    CHECK_INT(made_levels[0], 2);
    CHECK(made_steps[0] == knuckles_look_step);
    CHECK_INT(PLAYER_VARS(made_tasks[0].work)->player, 1);
    look = &PLAYER_LOOK(&made_tasks[0])->look;
    CHECK_PTR(look->head, knuckles_look_nodes[0]);
    CHECK_PTR(look->eye0, knuckles_look_nodes[1]);
    CHECK_PTR(look->eye1, knuckles_look_nodes[2]);
    CHECK_INT(look->head_y, 0);
    tasks_refused = TRUE;
    CHECK_INT(knuckles_look_create(0, knuckles_look_nodes), FALSE);
}

/* ---- the sway of his dreadlocks ------------------------------------------ */

#include "sway_cases.h"

static NJS_MODEL other_model;
static NJS_POINT3 other_points[2];

static void place_dreadlocks(NJS_OBJECT *object)
{
    sway_place(knuckles_actions, object, CHARACTER_KNUCKLES);
    knuckles_sway_models.own = &sway_model;
    knuckles_sway_models.b_own = &other_model;
    knuckles_sway_models.swayed = &swayed_model;
    memset(other_points, 0, sizeof other_points);
    other_model.points = other_points;
    other_model.nbPoint = 2;
    knuckles_head[0].model = knuckles_b_head[0].model = NULL;
}

TEST(his_dreadlocks_bob_with_his_speed)
{
    place_dreadlocks(&knuckles_object);
    sway_check_bob(knuckles_sway_step, 1.0F, 5.0F, 0.98F, 0x1400, 150);
    place_dreadlocks(&knuckles_object);
    sway_check_bob(knuckles_sway_step, 9.0F, 5.0F, 0.98F, 0x1400, 200);
}

TEST(his_dreadlocks_ends_turn_by_where_they_are)
{
    Angle ang;

    place_dreadlocks(&knuckles_object);
    sway_point(0, 1.0F, 0.2F, 0.0F); /* the whole turn from 0.2 up */
    sway_point(1, -4.0F, 5.0F, 3.0F);
    sway_point(2, -2.1F, 0.19F, 3.0F); /* half behind -2 */
    sway_point(3, -5.0F, -4.0F, 0.0F);
    sway_point(4, -2.0F, 0.1F, 2.1F); /* a quarter past 2 to a side */
    sway_point(5, 4.0F, -3.0F, -2.1F);
    sway_point(6, -2.0F, 0.1F, 2.0F); /* and the rest stay */
    sway_point(7, 3.0F, -3.0F, -2.0F);
    knuckles_sway_step(&swaying);
    CHECK_PTR(knuckles_head[0].model, &swayed_model);
    CHECK_PTR(knuckles_b_head[0].model, &swayed_model);
    sway_check_still(0);
    motion.speed.x = 2.0F;
    knuckles_sway_step(&swaying);
    ang = swaying_work.ang.z;
    CHECK(ang > 0x800);
    sway_check(0, -1.0F, -3.0F, ang);
    sway_check(1, -1.0F, -3.0F, ang);
    sway_check(2, -1.0F, -3.0F, ang >> 1);
    sway_check(3, -1.0F, -3.0F, ang >> 1);
    sway_check(4, -1.0F, -3.0F, ang >> 2);
    sway_check(5, -1.0F, -3.0F, ang >> 2);
    sway_check_still(6);
    sway_check_still(7);
    sway_check_still(SWAY_POINTS - 1);
    swaying.destructor(&swaying);
    CHECK_PTR(knuckles_head[0].model, &sway_model);
    CHECK_PTR(knuckles_b_head[0].model, &other_model);
}

TEST(his_other_head_sways_its_own_points)
{
    place_dreadlocks(&knuckles_b_object);
    sway_point(0, 7.0F, 7.0F, 7.0F);
    other_points[0].x = 1.0F;
    other_points[0].y = 2.0F;
    other_points[0].z = 3.0F;
    knuckles_sway_step(&swaying);
    knuckles_sway_step(&swaying); /* at rest, a copy */
    CHECK_NEAR(sway_to[0].x, 1.0F, 1e-5F);
    CHECK_NEAR(sway_to[0].y, 2.0F, 1e-5F);
    CHECK_FLOAT(sway_to[0].z, 3.0F);
    sway_check_still(2);
}

TEST(his_dreadlocks_rest_as_another_tree_is_posed)
{
    static NJS_OBJECT another;

    place_dreadlocks(&another);
    knuckles_sway_step(&swaying);
    CHECK_INT(swaying_work.mode, SWAY_INIT);
    CHECK_PTR(knuckles_head[0].model, NULL);
}

#include "knuckles_moves.h"

/* ---- the bars and ledges he goes along ------------------------------------
 */

#include "hang_cases.h"

static const struct hang_traits bar_traits = {
    knuckles_hang_move,
    CHARACTER_KNUCKLES,
    KNUCKLES_HANG,
    2.0F,
    {0.0F, 32.0F},
    62.0F,
    {ACTION_HANG_AT_0, ACTION_HANG_AT_32},
    0};

HANG_TESTS(bar_traits)

static const struct hang_traits ledge_traits = {knuckles_ledge_move,
                                                CHARACTER_KNUCKLES,
                                                KNUCKLES_LEDGE,
                                                2.0F,
                                                {16.0F, 30.0F},
                                                30.0F,
                                                {0, 0},
                                                SE_LEDGE_VOICE};

LEDGE_TESTS(ledge_traits)

#include "edit_cases.h"

EDIT_TESTS(knuckles_edit, CHARACTER_KNUCKLES)

/* ---- his attack as a request comes ---- */

#include "request_cases.h"

REQUEST_TEST(a_request_ends_an_attack, knuckles_try_request, CHARACTER_KNUCKLES,
             "bkebkeeebbbbkkbeeeeeeekbkkkkekekkkekebekkkkkkkkkke")

REQUEST_TEST(a_request_ends_an_attack_with_full_hands,
             knuckles_try_request_holding, CHARACTER_KNUCKLES,
             "bkkkkkkkkkkkkkkkkkkekkkkkkkkekekkkekebekkkkkkkkkke")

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

static const struct grab_traits grab_traits = {CHARACTER_KNUCKLES,
                                               knuckles_try_grab,
                                               knuckles_try_take_lifted,
                                               knuckles_try_throw,
                                               knuckles_try_release,
                                               KNUCKLES_GRIP,
                                               KNUCKLES_LIFT,
                                               KNUCKLES_HOLD_STAND,
                                               KNUCKLES_PUT_DOWN,
                                               KNUCKLES_THROW,
                                               KNUCKLES_AIR_THROW,
                                               KNUCKLES_STAND,
                                               KNUCKLES_FALL,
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
