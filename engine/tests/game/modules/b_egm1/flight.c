/* modules/b_egm1/flight.c: the Egg Hornet's rounds: where he crosses to,
 * his arc, his volleys, his dive, how long he sticks, and his climb */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

#include "b_egm1/flight.c"

#include "modules/b_egm1/hornet.h"

static struct volley fired;
static Uint32 jets_done;

/* ---- the fakes ---------------------------------------------------------- */

void clods_create(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &boss_body.pos);
    say("clods;");
}

void clods_set_mode(enum ground_mode mode)
{
    say("clods %d;", mode);
}

void dust_ring_create(NJS_POINT3 *center)
{
    CHECK_PTR(center, &boss_body.pos);
    say("ring;");
}

void dust_ring_set_mode(enum ground_mode mode)
{
    say("ring %d;", mode);
}

void landing_puffs(NJS_POINT3 *origin)
{
    CHECK_PTR(origin, &boss_body.pos);
    say("puffs;");
}

Bool egg_hornet_barrier_request(struct barrier *barrier, int request)
{
    CHECK_PTR(barrier, &hornet.barrier);
    say("barrier %d;", request);
    return TRUE;
}

void egg_hornet_camera_near(void)
{
    say("near;");
}

void egg_hornet_camera_turn(void)
{
    say("turn;");
}

void egg_hornet_camera_wide(void)
{
    say("wide;");
}

Uint32 egg_hornet_jets_done_steps(void)
{
    return jets_done;
}

void egg_hornet_jets_set_mode(enum jets_mode mode)
{
    say("jets %d;", mode);
}

void egg_hornet_shapes_enable(struct task_work *work, enum shape_row row)
{
    CHECK_PTR(work, &boss_body);
    say("shapes %d;", row);
}

void egg_hornet_voice(int voice)
{
    say("voice %d;", voice);
}

void egg_hornet_volley_create(struct volley *volley)
{
    fired = *volley;
    say("volley;");
}

void rumble_strong(void)
{
    say("rumble;");
}

/* ---- the setting -------------------------------------------------------- */

static void begin(int state)
{
    hornet_begin(state);
    jets_done = 0;
}

static void step(int count)
{
    while (count-- > 0) {
        egg_hornet_flight_step(&boss, &boss_body);
    }
}

/* the steps until he leaves the state he is in */
static int steps_there(void)
{
    int state = hornet.state, count = 0;

    while (hornet.state == state) {
        step(1);
        CHECK(++count < 1000);
    }
    return count;
}

/* ---- his helpers -------------------------------------------------------- */

TEST(he_faces_player_0)
{
    int i;

    for (i = 0; i < 16; i++) {
        Float dx = njCos(i * 0x1000), dz = njSin(i * 0x1000);
        Angle ang;

        begin(FLIGHT_START);
        hero.pos.x = boss_body.pos.x + (dx * 50.0F);
        hero.pos.z = boss_body.pos.z + (dz * 50.0F);
        ang = egg_hornet_face_player(&boss_body);
        CHECK_NEAR(njSin(ang), dx, 1e-3F);
        CHECK_NEAR(njCos(ang), dz, 1e-3F);
        CHECK(ang >= -0xc000);
        CHECK(ang <= 0x4000);
        CHECK_INT(egg_hornet_face_player_unsigned(&boss_body), ang & 0xffff);
    }
}

TEST(he_dives_from_the_dive_to_the_climbs_end)
{
    static const struct {
        int mode, state;
        Bool diving;
    } cases[] = {{EGG_HORNET_FIGHT, FLIGHT_DIVE_AIM, FALSE},
                 {EGG_HORNET_FIGHT, FLIGHT_DIVE, TRUE},
                 {EGG_HORNET_BEATEN, FLIGHT_CLIMB, TRUE},
                 {EGG_HORNET_WAIT, FLIGHT_CLIMB, FALSE},
                 {EGG_HORNET_WRECK, FLIGHT_CLIMB, FALSE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(cases[i].state);
        boss_body.mode = (Sint8)cases[i].mode;
        CHECK_INT(egg_hornet_diving(&boss), cases[i].diving);
    }
}

TEST(angles_blend_the_shorter_way)
{
    CHECK_INT(angle_blend(0x100, 0x200, 0.5F), 0x180);
    CHECK_INT(angle_blend(0x200, 0x100, 0.25F), 0x1c0);
    CHECK_INT(angle_blend(0xff00, 0x100, 0.5F), 0x10000);
    CHECK_INT(angle_blend(0x100, -0x100, 0.25F), 0x10080);
    CHECK_INT(angle_blend(0, 0x8000, 0.5F), 0xc000);
    CHECK_INT(angle_blend_fast(0x1000, 0x2000, 0.125F), 0x1600);
    CHECK_INT(angle_blend_fast(0x1000, 0x2000, 0.5F), 0x2000);
    CHECK_INT(angle_blend_fast(0xff00, 0x100, 0.5F), 0x10100);
    CHECK_INT(angle_blend_fast(0x100, 0xff00, 0.125F), 0x10040);
}

TEST(the_arena_has_three_thirds)
{
    static const struct {
        Float x;
        int zone;
    } cases[] = {{751.0F, ZONE_LOWER},
                 {752.0F, ZONE_MIDDLE},
                 {1008.0F, ZONE_MIDDLE},
                 {1009.0F, ZONE_UPPER}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(FLIGHT_START);
        hero.pos.x = cases[i].x;
        CHECK_INT(player_zone(), cases[i].zone);
        CHECK_INT(egg_hornet_zone(&hero), cases[i].zone);
    }
}

/* ---- the hover and the volleys ------------------------------------------ */

TEST(a_hover_starts_where_he_is)
{
    static const struct {
        int phase, playing, state, wanted;
    } cases[] = {{-1, ACTION_LEAN_1, FLIGHT_FIRE, ACTION_LEAN_1_END},
                 {0, ACTION_LEAN_2, FLIGHT_FIRE, ACTION_LEAN_2_END},
                 {1, ACTION_IDLE, FLIGHT_DIVE_WAIT, 99}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(FLIGHT_START);
        hornet.round_phase = (Sint8)cases[i].phase;
        hornet.motion.current = cases[i].playing;
        hornet.motion.wanted = 99;
        hornet.bob = hornet.pitch = boss_body.ang.x = 5;
        hornet.volleys = 3;
        hero.pos.x += 100.0F; /* at an eighth of a turn */
        step(1);
        CHECK_INT(hornet.state, cases[i].state);
        CHECK_INT(hornet.motion.wanted, cases[i].wanted);
        CHECK_FLOAT(hornet.hover_y, 185.0F);
        CHECK_INT(hornet.bob, 0);
        CHECK_INT(hornet.pitch, 0);
        CHECK_INT(boss_body.ang.x, 0);
        CHECK_NEAR(boss_body.ang.y, 0x2000, 1.0F);
        CHECK_INT(hornet.volleys, 0);
    }
}

TEST(he_bobs_as_he_hovers)
{
    begin(FLIGHT_CHOOSE);
    hornet.hover_y = 185.0F;
    hornet.count = 1000;
    step(30);
    CHECK_INT(hornet.bob, 30 * 0x222);
    CHECK_NEAR(boss_body.pos.y, 175.0F, 0.01F);
    step(60);
    CHECK_NEAR(boss_body.pos.y, 195.0F, 0.01F);
    step(31);
    CHECK_INT(hornet.bob, (121 * 0x222) & 0xffff);
    CHECK_NEAR(boss_body.ang.y & 0xffff, 0, 1.0F);
}

TEST(a_round_crosses_once_before_it_fires)
{
    begin(FLIGHT_START);
    egg_hornet_flight_reset(&boss, &boss_body);
    CHECK_INT(hornet.round_phase, -1);
    CHECK_INT(hornet.state, FLIGHT_START);
    step(2);
    CHECK_LOG("");
    CHECK_INT(hornet.round_phase, 0);
    CHECK_INT(hornet.state, FLIGHT_CHOOSE);
    step(1);
    CHECK_INT(hornet.state, FLIGHT_TURN);
}

TEST(he_fires_as_many_volleys_as_his_limit)
{
    begin(FLIGHT_FIRE);
    hornet.volley_limit = 2;
    step(1);
    CHECK_LOG("volley;");
    CHECK_PTR(fired.owner, &boss_body);
    CHECK_PTR(fired.target, &hero.pos);
    CHECK_INT(fired.interval, 14);
    CHECK_INT(fired.follow_interval, 22);
    CHECK_INT(fired.count, 6);
    CHECK_INT(steps_there(), 140);
    CHECK_INT(hornet.state, FLIGHT_FIRE);
    step(1);
    CHECK_LOG("volley;");
    CHECK_INT(hornet.round_phase, 0);
    CHECK_INT(steps_there(), 1);
    CHECK_INT(hornet.round_phase, 1);
    CHECK_INT(hornet.state, FLIGHT_CHOOSE);
    CHECK_INT(steps_there(), 80);
    CHECK_LOG("");
}

/* ---- the cross ---------------------------------------------------------- */

TEST(he_chooses_a_third_to_cross_to)
{
    static const struct {
        Float x, player_x, share;
        int from, to, wanted, bank;
    } cases[] = {
        {1100.0F, 1100.0F, 0.0F, ZONE_UPPER, ZONE_MIDDLE, ACTION_TURN_2, 1},
        {600.0F, 600.0F, 0.0F, ZONE_LOWER, ZONE_MIDDLE, ACTION_TURN_1, -1},
        {832.0F, 1100.0F, 0.0F, ZONE_MIDDLE, ZONE_UPPER, ACTION_TURN_2, -1},
        {832.0F, 600.0F, 0.9F, ZONE_MIDDLE, ZONE_LOWER, ACTION_TURN_1, 1},
        {832.0F, 832.0F, 0.49F, ZONE_MIDDLE, ZONE_LOWER, ACTION_TURN_1, 1},
        {832.0F, 832.0F, 0.5F, ZONE_MIDDLE, ZONE_UPPER, ACTION_TURN_2, -1}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(FLIGHT_CHOOSE);
        boss_body.pos.x = cases[i].x;
        hero.pos.x = cases[i].player_x;
        roll_all(cases[i].share);
        step(1);
        CHECK_INT(hornet.state, FLIGHT_TURN);
        CHECK_INT(hornet.from_zone, cases[i].from);
        CHECK_INT(hornet.to_zone, cases[i].to);
        CHECK_INT(hornet.motion.wanted, cases[i].wanted);
        CHECK_INT(hornet.bank_amount, cases[i].bank * NJM_DEG_ANG(60));
    }
}

TEST(he_turns_about_and_boosts_before_he_goes)
{
    begin(FLIGHT_TURN);
    boss_body.ang.y = 0x1000;
    hornet.motion.current = ACTION_TURN_1;
    step(5);
    CHECK_LOG("");
    CHECK_INT(hornet.state, FLIGHT_TURN);
    hornet.motion.current = ACTION_IDLE;
    step(1);
    CHECK_LOG("turn;sound 1cb;jets 2;");
    CHECK_INT(boss_body.ang.y, 0x9000);
    CHECK_INT(hornet.state, FLIGHT_BOOST);
    jets_done = 29;
    step(3);
    CHECK_INT(hornet.state, FLIGHT_BOOST);
    jets_done = 30;
    step(1);
    CHECK_LOG("jets 1;");
    CHECK_INT(hornet.state, FLIGHT_CROSS);
    CHECK_INT(hornet.heading, 0x9000);
}

TEST(a_cross_is_an_arc_to_the_thirds_point)
{
    static const struct {
        int from, to, phase;
        Float x, z;
        int lean, way;
    } cases[] = {
        {ZONE_UPPER, ZONE_MIDDLE, 1, 863.0F, 1312.0F, ACTION_LEAN_1, 1},
        {ZONE_LOWER, ZONE_MIDDLE, 1, 863.0F, 1312.0F, ACTION_LEAN_2, -1},
        {ZONE_MIDDLE, ZONE_UPPER, 1, 1098.0F, 1258.0F, ACTION_LEAN_2, -1},
        {ZONE_MIDDLE, ZONE_LOWER, 1, 609.0F, 1228.0F, ACTION_LEAN_1, 1},
        /* a round's first ends 250 past player 0 */
        {ZONE_MIDDLE, ZONE_LOWER, 0, 609.0F, 1350.0F, ACTION_LEAN_1, 1}};
    int i;

    for (i = 0; i < 5; i++) {
        Float across, along;

        begin(FLIGHT_BOOST);
        jets_done = 30;
        hornet.from_zone = cases[i].from;
        hornet.to_zone = cases[i].to;
        hornet.round_phase = (Sint8)cases[i].phase;
        hornet.bank_amount = 1000;
        step(1);
        CHECK_AT(hornet.path->start, 832.0F, 185.0F, 1000.0F);
        CHECK_AT(hornet.path->end, cases[i].x, 190.0F, cases[i].z);
        CHECK_AT(hornet.path->control, (832.0F + cases[i].x) / 2.0F, 187.5F,
                 (1000.0F + cases[i].z) / 2.0F);
        CHECK_INT(hornet.motion.wanted, cases[i].lean);
        CHECK_INT(hornet.arc_step, cases[i].way * 273);
        step(61); /* the middle, at three radii */
        across = boss_body.pos.x - hornet.path->control.x;
        along = boss_body.pos.z - hornet.path->control.z;
        CHECK_NEAR(sqrtf((across * across) + (along * along)),
                   hornet.radius * 3.0F, 0.1F);
        CHECK_NEAR(boss_body.pos.y, 187.5F, 0.01F);
        CHECK_NEAR(hornet.bank, 1000, 1.0F);
        CHECK_INT(steps_there(), 61);
        CHECK_INT(hornet.state, FLIGHT_BRAKE);
        CHECK_NEAR(boss_body.pos.x, cases[i].x, 15.0F);
        CHECK_NEAR(boss_body.pos.z, cases[i].z, 15.0F);
        CHECK_NEAR(boss_body.pos.y, 190.0F, 0.05F);
        CHECK_INT(hornet.bank, 0);
        CHECK_INT(hornet.bank_amount, 0);
        CHECK_FLOAT(hornet.time, 0.0F);
        CHECK_INT(hornet.heading, boss_body.ang.y);
        CHECK(hornet.speed > 1.0F);
    }
}

TEST(a_cross_heads_the_way_it_moves)
{
    NJS_POINT3 last;
    NJS_VECTOR moved;

    begin(FLIGHT_BOOST);
    jets_done = 30;
    hornet.from_zone = ZONE_MIDDLE;
    hornet.to_zone = ZONE_UPPER;
    step(100);
    last = boss_body.pos;
    step(1);
    VECTOR_DIFF(&moved, &boss_body.pos, &last);
    CHECK_NEAR(hornet.speed, njScalor(&moved), 1e-3F);
    CHECK_NEAR(njSin(boss_body.ang.y),
               moved.x / sqrtf((moved.x * moved.x) + (moved.z * moved.z)),
               1e-3F);
}

TEST(he_brakes_and_faces_player_0)
{
    int count;

    begin(FLIGHT_BRAKE);
    hornet.speed = 10.0F;
    hornet.heading = 0;
    hero.pos.x += 1e5F; /* a quarter turn off, wherever he slides */
    hero.pos.z = 1000.0F;
    step(1);
    CHECK_NEAR(boss_body.ang.y & 0xffff, 0x4000 / 20, 40.0F);
    CHECK_NEAR(boss_body.pos.x, 832.0F + (10.0F * 0.0785F), 0.02F);
    CHECK_NEAR(boss_body.pos.z, 1009.97F, 0.02F);
    CHECK_NEAR(hornet.speed, 9.2F, 1e-3F);
    CHECK_INT(hornet.sway, 0);
    count = steps_there();
    CHECK(count == 19 || count == 20);
    CHECK_INT(hornet.state, FLIGHT_START);
    CHECK_INT(hornet.sway, 1);
    CHECK_NEAR(boss_body.ang.y & 0xffff, 0x4000, 900.0F);
}

/* ---- the dive ----------------------------------------------------------- */

TEST(he_waits_shouts_and_aims_before_he_dives)
{
    begin(FLIGHT_DIVE_WAIT);
    hornet.hover_y = 185.0F;
    hornet.sway = 1;
    step(3);
    CHECK_INT(hornet.state, FLIGHT_DIVE_WAIT);
    hornet.sway = 0;
    step(1);
    CHECK_INT(hornet.motion.wanted, ACTION_DIVE);
    CHECK_INT(hornet.state, FLIGHT_DIVE_POSE);
    step(3);
    CHECK_INT(hornet.state, FLIGHT_DIVE_POSE);
    CHECK_LOG("");
    motion_flags = MOTION_HOLDING;
    step(1);
    CHECK_INT(hornet.state, FLIGHT_DIVE_SHOUT);
    step(1);
    CHECK_LOG("voice 173;sound 1cc;barrier 1;");
    CHECK_INT(hornet.state, FLIGHT_DIVE_AIM);
    step(20);
    CHECK_INT(hornet.state, FLIGHT_DIVE_AIM);
    CHECK_LOG("");
    hero_state.last_flags = PLAYER_ON_GROUND;
    boss_body.ang.x = 77;
    step(1);
    CHECK_LOG("wide;");
    CHECK_INT(hornet.state, FLIGHT_DIVE);
    CHECK_INT(hornet.pitch, 77);
}

TEST(he_shouts_and_aims_in_one_step)
{
    begin(FLIGHT_DIVE_SHOUT);
    hero_state.last_flags = PLAYER_ON_GROUND;
    step(1);
    CHECK_INT(hornet.state, FLIGHT_DIVE);
}

TEST(a_dive_ends_just_above_player_0)
{
    static const struct {
        Float z, end_z;
    } cases[] = {{979.0F, 999.0F}, {980.0F, 960.0F}, {1100.0F, 1080.0F}};
    int i, count;

    for (i = 0; i < 3; i++) {
        Float dx, dy, dz, length;

        begin(FLIGHT_DIVE_AIM);
        hornet.hover_y = boss_body.pos.y = 185.0F;
        hero_state.last_flags = PLAYER_ON_GROUND;
        hero.pos.x = 700.0F;
        hero.pos.z = cases[i].z;
        step(1);
        CHECK_AT(hornet.path->end, 700.0F, 110.0F, cases[i].end_z);
        CHECK_AT(hornet.path->control, 775.0F,
                 ((hornet.path->start.y + 110.0F) / 2.0F) + 200.0F,
                 (1000.0F + cases[i].end_z) / 2.0F);
        dx = 132.0F;
        dy = hornet.path->start.y - 110.0F;
        dz = 1000.0F - cases[i].end_z;
        length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        CHECK_NEAR(hornet.time_step, 4.0F / length, 1e-5F);
        fight_log[0] = 0;
        count = steps_there();
        CHECK(hornet.time > 0.4F);
        CHECK_LOG("barrier 2;");
        CHECK_INT(hornet.state, FLIGHT_DIVING);
        count += steps_there();
        CHECK_NEAR((Float)count, length / 4.0F, 1.0F);
        CHECK_LOG("sound 1cd;");
        CHECK_INT(hornet.state, FLIGHT_LAND);
        CHECK_AT(boss_body.pos, 700.0F, 110.0F, cases[i].end_z);
    }
}

TEST(he_pitches_down_through_the_dive)
{
    begin(FLIGHT_DIVE_AIM);
    hornet.hover_y = 185.0F;
    hero_state.last_flags = PLAYER_ON_GROUND;
    hero.pos.z = 1200.0F;
    step(3);
    CHECK_NEAR(hornet.time, hornet.time_step * 2.0F, 1e-5F);
    CHECK((Sint16)boss_body.ang.x < 0); /* it rises at first */
    steps_there();
    steps_there();
    CHECK((Sint16)boss_body.ang.x > 0x2000);
}

TEST(a_path_to_where_it_starts_takes_a_step)
{
    begin(FLIGHT_START);
    hornet.time = 0.5F;
    flight_set_speed(&hornet, 4.0F);
    CHECK_FLOAT(hornet.time_step, 1.0F);
    CHECK_FLOAT(hornet.time, 0.0F);
}

/* ---- the landing and the climb ------------------------------------------ */

TEST(he_lands_and_sticks)
{
    Float lowest = 1e9F, highest = 0.0F;
    int i, widest = 0;

    begin(FLIGHT_LAND);
    boss_body.pos.y = 110.0F;
    boss_body.ang.y = 0x3000;
    step(1);
    CHECK_LOG("rumble;near;ring;clods;shapes 2;puffs;");
    CHECK_INT(hornet.state, FLIGHT_STUCK);
    for (i = 0; i < 179; i++) {
        int turn;

        step(1);
        lowest = fminf(lowest, boss_body.pos.y);
        highest = fmaxf(highest, boss_body.pos.y);
        turn = abs(boss_body.ang.y - 0x3000);
        widest = turn > widest ? turn : widest;
    }
    CHECK_INT(hornet.state, FLIGHT_STUCK);
    CHECK_NEAR(lowest, 110.0F, 0.01F);
    CHECK_NEAR(highest, 110.8F, 0.01F);
    CHECK_NEAR(widest, NJM_DEG_ANG(10), 5.0F);
    step(1);
    CHECK_LOG("turn;");
    CHECK_INT(hornet.state, FLIGHT_CLIMB_START);
}

TEST(a_hit_frees_him_sooner)
{
    begin(FLIGHT_STUCK);
    step(20);
    boss_body.flags = COLLISION_DAMAGED;
    step(1);
    boss_body.flags = 0;
    CHECK_INT(steps_there(), 15);
    CHECK_INT(hornet.state, FLIGHT_CLIMB_START);
}

TEST(he_climbs_back_to_start_a_round)
{
    int count;

    begin(FLIGHT_CLIMB_START);
    boss_body.pos.y = 110.0F;
    boss_body.ang.y = 0x3000;
    boss_body.ang.x = 0x2000;
    hornet.pitch = 0x100;
    hornet.round_phase = 1;
    hero.pos.x += 1e5F; /* always a quarter turn off */
    step(1);
    CHECK_LOG("ring 1;clods 1;");
    CHECK_INT(hornet.motion.wanted, ACTION_CLIMB);
    CHECK_INT(hornet.state, FLIGHT_CLIMB);
    CHECK_AT(hornet.path->end, 832.0F, 190.0F, 1060.0F);
    CHECK_AT(hornet.path->control, 832.0F, 174.0F, 1030.0F);
    CHECK_NEAR(hornet.time_step, 0.025F, 1e-6F); /* 2.5 of 100 */
    step(20);
    CHECK_NEAR(hornet.time, 0.5F, 1e-5F);
    CHECK_NEAR(boss_body.pos.y, 162.0F, 0.01F);
    CHECK_NEAR(boss_body.pos.z, 1030.0F, 0.01F);
    CHECK_NEAR(boss_body.ang.x, 0x2000 - (0x1f00 / 4), 5.0F);
    CHECK_NEAR(boss_body.ang.y, 0x3400, 40.0F);
    CHECK_LOG("");
    count = steps_there();
    CHECK(count == 20 || count == 21);
    CHECK_LOG("shapes 1;");
    CHECK_INT(hornet.state, FLIGHT_START);
    CHECK_INT(hornet.round_phase, -1);
    CHECK_INT(boss_body.ang.x, 0x100);
    CHECK_NEAR(boss_body.ang.y & 0xffff, 0x4000, 40.0F);
    CHECK_NEAR(boss_body.pos.y, 190.0F, 1.0F); /* up to a step past it */
}

TEST(a_whole_round_runs_its_states_in_order)
{
    static const int order[] = {
        FLIGHT_START,      FLIGHT_FIRE,      FLIGHT_CHOOSE,
        FLIGHT_TURN,       FLIGHT_BOOST,     FLIGHT_CROSS,
        FLIGHT_BRAKE,      FLIGHT_START,     FLIGHT_FIRE,
        FLIGHT_RELOAD,     FLIGHT_CHOOSE,    FLIGHT_TURN,
        FLIGHT_BOOST,      FLIGHT_CROSS,     FLIGHT_BRAKE,
        FLIGHT_START,      FLIGHT_DIVE_WAIT, FLIGHT_DIVE_POSE,
        FLIGHT_DIVE_SHOUT, FLIGHT_DIVE,      FLIGHT_DIVING,
        FLIGHT_LAND,       FLIGHT_STUCK,     FLIGHT_CLIMB_START,
        FLIGHT_CLIMB,      FLIGHT_START};
    int i;

    begin(FLIGHT_START);
    egg_hornet_flight_reset(&boss, &boss_body);
    jets_done = 30;
    motion_flags = MOTION_HOLDING;
    hero_state.last_flags = PLAYER_ON_GROUND;
    for (i = 0; i < 26; i++) {
        CHECK_INT(hornet.state, order[i]);
        hornet.sway = 0;
        fight_log[0] = 0;
        steps_there();
    }
}
