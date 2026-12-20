/* the camera in a rival battle, src/camera/battle.c: its start with each
 * battle's distance and the height over player 0, the step's guards, the
 * BETWEEN and FACE views and the zero vector, the ORBIT that pad 0 steers
 * and stretches, the aim that swings it round player 0 no faster than its
 * turn, the US release's clamp to the Egg Carrier's deck, and what it hands
 * the camera. the math it calls is faked with its contracts in math.h and
 * util.h */
#include "check.h"

#include <math.h>
#include <string.h>

#include "fakes/xmtrx.h"
#include "camera/battle.c"
#include "stage/stage.h"

/* ---- the collaborators ------------------------------------------------------- */

static struct camera_state state;
struct camera_state *const camera_state = &state;
static struct task_work camera_room;
static struct task_work players[2];
struct task_work *player_work[8];
static struct player record;
static Bool record_there = TRUE;

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return record_there ? &record : NULL;
}

static void (*override_step)(struct camera_view *view);
static int override_adjust = -1;
static int override_type = -1;
static int overrides;

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    override_step = step;
    override_adjust = adjust;
    override_type = type;
    overrides++;
}

void fill_bytes(void *mem, int value, int count)
{
    CHECK(count > 0);
    memset(mem, value, count);
}

Float vector_magnitude(NJS_VECTOR *v)
{
    return sqrtf((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
}

Float vector_unit_across(NJS_VECTOR *v, NJS_VECTOR *out)
{
    Float length = sqrtf((v->x * v->x) + (v->z * v->z));

    out->x = v->x / length;
    out->z = v->z / length;
    return 1.0F / length;
}

Float point_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = to->x - from->x;
    Float z = to->z - from->z;

    return sqrtf((x * x) + (z * z));
}

Angle angle_arc_tan2(Float y, Float x)
{
    if (x == 0.0F && y == 0.0F) {
        return (Angle)0x80000000;
    }
    return (Angle)lrintf(atan2f(y, x) * (32768.0F / 3.14159265F));
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 difference;

    from = (Uint16)from;
    to = (Uint16)to;
    difference = (Sint16)(to - from);
    if (difference <= step && difference >= -step) {
        return to;
    }
    return (Uint16)((difference & 0x8000) ? from - step : from + step);
}

static Uint16 stage_act_now;

Uint16 stage_get_stage_act(void)
{
    return stage_act_now;
}

static PDS_PERIPHERAL pad0;
static NJS_MATRIX matrix_room[8];

static struct task rival_task;
static struct rival rival_extra;

/* a battle of kind with player 0 at (px, 0, pz) and the rival at (rx, 0,
 * rz), its eyes 10 high and the camera's distance 100 */
static void battle(int kind, Float px, Float pz, Float rx, Float rz)
{
    njInitMatrix(matrix_room, 8, 0);
    per_info[0] = &pad0;
    camera_work = &camera_room;
    player_work[0] = &players[0];
    player_work[1] = &players[1];
    players[0].pos.x = px;
    players[0].pos.z = pz;
    players[1].pos.x = rx;
    players[1].pos.z = rz;
    record.consts.eye_height = 10.0F;
    state.distance = 100.0F;
    rival_extra.kind = (Sint8)kind;
    rival_task.extra = &rival_extra;
    camera_start_battle(&rival_task);
}

static void step(void)
{
    override_step(NULL);
}

static void check_point(const NJS_POINT3 *p, Float x, Float y, Float z)
{
    CHECK(fabsf(p->x - x) < 0.01F);
    CHECK(fabsf(p->y - y) < 0.01F);
    CHECK(fabsf(p->z - z) < 0.01F);
}

/* ---- the start --------------------------------------------------------------- */

TEST(the_start_overrides_the_camera_and_sets_up)
{
    memset(&battle_camera, 0x77, sizeof battle_camera);
    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 100.0F, 0.0F);
    CHECK(override_step == battle_camera_step);
    CHECK_INT(override_adjust, 0);
    CHECK_INT(override_type, CAMERA_LOOK_AT);
    CHECK_INT(battle_camera.mode, BATTLE_CAMERA_BETWEEN);
    CHECK_PTR(battle_camera.task, &rival_task);
    CHECK_INT(battle_camera.turn.x, AIM_TURN);
    CHECK_INT(battle_camera.turn.y, AIM_TURN);
    CHECK_INT(battle_camera.turn.z, 0);
    CHECK_INT(battle_camera.ang.y, 0);
    CHECK_FLOAT(battle_camera.pos.x, 0.0F);
    CHECK_PTR(battle_camera.player, NULL);
    CHECK_FLOAT(battle_camera.offset.x, 0.0F);
    CHECK_FLOAT(battle_camera.offset.y, 10.0F + (100.0F * RISE));
    CHECK_FLOAT(battle_camera.offset.z, 0.0F);
}

TEST(the_start_without_player_0)
{
    record_there = FALSE;
    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 100.0F, 0.0F);
    CHECK_FLOAT(battle_camera.offset.x, 0.0F);
    CHECK_FLOAT(battle_camera.offset.y, 50.0F);
    CHECK_FLOAT(battle_camera.offset.z, 50.0F);
}

TEST(each_battles_distance)
{
    static const struct {
        int kind;
        Float distance;
    } kinds[] = {
        {BATTLE_SONIC_E102, 70.0F},     {BATTLE_SONIC_KNUCKLES, 50.0F},
        {BATTLE_E102_SONIC, 70.0F},     {BATTLE_KNUCKLES_SONIC, 50.0F},
        {BATTLE_E102_TAILS, 70.0F},     {BATTLE_KNUCKLES_TAILS, 50.0F},
    };
    int i;

    for (i = 0; i < 6; i++) {
        battle(kinds[i].kind, 0.0F, 0.0F, 1.0F, 0.0F);
        CHECK_FLOAT(battle_distance, kinds[i].distance);
    }
}

TEST(another_kind_keeps_the_last_distance)
{
    battle(BATTLE_E102_SONIC, 0.0F, 0.0F, 1.0F, 0.0F);
    battle(100, 0.0F, 0.0F, 1.0F, 0.0F);
    CHECK_FLOAT(battle_distance, 70.0F);
    battle(-1, 0.0F, 0.0F, 1.0F, 0.0F);
    CHECK_FLOAT(battle_distance, 70.0F);
}

TEST(keep_and_turn)
{
    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 1.0F, 0.0F);
    override_step = NULL;
    camera_keep_battle();
    CHECK(override_step == battle_camera_step);
    CHECK_INT(overrides, 2);
    CHECK_INT(override_type, CAMERA_LOOK_AT);
    CHECK_INT(override_adjust, 0);
    camera_set_battle_turn(0x1234);
    CHECK_INT(battle_camera.turn.y, 0x1234);
    CHECK_INT(battle_camera.turn.x, AIM_TURN);
}

TEST(get_pos)
{
    NJS_POINT3 pos;

    camera_room.pos.x = 1.0F;
    camera_room.pos.y = 2.0F;
    camera_room.pos.z = 3.0F;
    camera_work = &camera_room;
    camera_get_pos(&pos);
    check_point(&pos, 1.0F, 2.0F, 3.0F);
}

/* ---- the guards ---------------------------------------------------------------- */

TEST(no_step_without_a_camera_or_players)
{
    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 100.0F, 0.0F);
    state.pos.x = 77.0F;
    camera_work = NULL;
    step();
    CHECK_FLOAT(state.pos.x, 77.0F);
    CHECK_PTR(battle_camera.player, NULL);
    camera_work = &camera_room;
    player_work[0] = NULL;
    step();
    CHECK_PTR(battle_camera.player, NULL);
    CHECK_PTR(battle_camera.rival, &players[1]);
    player_work[0] = &players[0];
    player_work[1] = NULL;
    step();
    CHECK_PTR(battle_camera.player, &players[0]);
    CHECK_PTR(battle_camera.rival, NULL);
    player_work[1] = &players[1];
    record_there = FALSE;
    step();
    CHECK_FLOAT(state.pos.x, 77.0F);
    record_there = TRUE;
    step();
    CHECK(state.pos.x != 77.0F);
}

/* ---- BETWEEN ---------------------------------------------------------------- */

TEST(between_snaps_behind_player_0_with_a_wide_turn)
{
    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 100.0F, 0.0F);
    camera_set_battle_turn(0x8000);
    battle_camera.turn.x = 0x8000;
    state.ang_x = state.ang_y = state.ang_z = 9;
    step();
    /* 50 beyond player 0, away from the rival, 30 up */
    check_point(&state.pos, -50.0F, 30.0F, 0.0F);
    /* the far side: as far past player 0 as the camera was from the rival */
    check_point(&state.target, 150.0F, 0.0F, 0.0F);
    CHECK_INT((Uint16)battle_camera.ang.y, 0xc000);
    CHECK_INT(state.ang_x, 0);
    CHECK_INT(state.ang_y, 0);
    CHECK_INT(state.ang_z, 0);
    CHECK_FLOAT(battle_camera.offset.y, 30.0F);
    CHECK_FLOAT(battle_camera.offset.z, 50.0F);
}

TEST(between_with_e102_rises_from_its_eyes)
{
    battle(BATTLE_E102_SONIC, 0.0F, 0.0F, 0.0F, 100.0F);
    PLAYER_VARS(&players[0])->character = CHARACTER_E102;
    camera_set_battle_turn(0x8000);
    step();
    CHECK_FLOAT(battle_camera.offset.y, 10.0F + (100.0F * RISE) + 10.0F);
    check_point(&state.pos, 0.0F, 26.0F, -70.0F);
    check_point(&state.target, 0.0F, 0.0F, 170.0F);
}

TEST(between_aims_at_both_feet)
{
    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 100.0F, 0.0F);
    players[0].pos.y = 10.0F;
    players[1].pos.y = 30.0F;
    camera_set_battle_turn(0x8000);
    step();
    /* the aim moves the target across only */
    CHECK_FLOAT(state.target.y, 20.0F);
    CHECK_FLOAT(state.pos.y, 40.0F);
}

TEST(the_aim_turns_no_faster_than_its_turn)
{
    Float sine;
    Float cosine;

    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 100.0F, 0.0F);
    step();
    /* the heading is 0xc000; from 0 the camera turns 0x100 */
    CHECK_INT((Uint16)battle_camera.ang.y, 0xff00);
    CHECK_INT(battle_camera.last_ang.y, 0);
    check_point(&battle_camera.last_pos, -50.0F, 30.0F, 0.0F);
    _builtin_fsca(0xff00, &sine, &cosine);
    check_point(&state.pos, 50.0F * sine, 30.0F, 50.0F * cosine);
    check_point(&state.target, -150.0F * sine, 0.0F, -150.0F * cosine);
    /* the pitch down to the target, 0x100 at a time */
    CHECK_INT((Uint16)battle_camera.ang.x, 0xff00);
    step();
    CHECK_INT((Uint16)battle_camera.ang.y, 0xfe00);
    CHECK_INT((Uint16)battle_camera.last_ang.y, 0xff00);
}

TEST(the_aim_reaches_a_heading_within_its_turn)
{
    battle(BATTLE_SONIC_KNUCKLES, 0.0F, 0.0F, 100.0F, 0.0F);
    battle_camera.ang.y = 0xc080;
    step();
    CHECK_INT((Uint16)battle_camera.ang.y, 0xc000);
    battle_camera.ang.y = 0xbf00;
    step();
    CHECK_INT((Uint16)battle_camera.ang.y, 0xc000);
    battle_camera.ang.y = 0xbe00;
    step();
    CHECK_INT((Uint16)battle_camera.ang.y, 0xbf00);
}

/* ---- FACE ------------------------------------------------------------------- */

TEST(face_looks_at_player_0s_feet_past_the_rival)
{
    battle(BATTLE_SONIC_E102, 0.0F, 0.0F, 0.0F, -100.0F);
    battle_camera.mode = BATTLE_CAMERA_FACE;
    camera_set_battle_turn(0x8000);
    battle_camera.turn.x = 0x8000;
    players[0].pos.y = 5.0F;
    players[1].pos.y = 500.0F;
    step();
    CHECK_FLOAT(battle_camera.offset.y, 16.0F);
    CHECK_FLOAT(battle_camera.offset.z, 70.0F);
    check_point(&state.pos, 0.0F, 21.0F, 70.0F);
    /* as far past player 0 as the camera stood from the rival: 170 */
    check_point(&state.target, 0.0F, 5.0F, -170.0F);
    CHECK_INT((Uint16)battle_camera.ang.y, 0);
}

TEST(face_on_a_zero_vector_aims_from_where_it_was)
{
    battle(BATTLE_SONIC_E102, 10.0F, 10.0F, 10.0F, 10.0F);
    battle_camera.mode = BATTLE_CAMERA_FACE;
    battle_camera.pos.x = 10.0F;
    battle_camera.pos.z = 40.0F;
    battle_camera.pos.y = 3.0F;
    battle_camera.target.x = 10.0F;
    battle_camera.target.z = -20.0F;
    camera_set_battle_turn(0x8000);
    step();
    /* the aim still runs: heading 0, 30 out from player 0 */
    check_point(&battle_camera.last_pos, 10.0F, 3.0F, 40.0F);
    check_point(&state.pos, 10.0F, 3.0F, 40.0F);
    check_point(&state.target, 10.0F, 0.0F, -20.0F);
    CHECK_INT((Uint16)battle_camera.ang.y, 0);
}

/* ---- ORBIT ------------------------------------------------------------------- */

static void orbit(Uint32 on)
{
    battle(BATTLE_SONIC_KNUCKLES, 5.0F, 7.0F, 100.0F, 0.0F);
    battle_camera.mode = BATTLE_CAMERA_ORBIT;
    pad0.on = on;
}

TEST(the_orbit_circles_player_0)
{
    static const Angle headings[] = {0, 0x4000, 0x8000, 0x1234};
    int i;

    for (i = 0; i < 4; i++) {
        NJS_POINT3 from_player;
        NJS_POINT3 to_target;
        Float s;
        Float c;
        Float ps;
        Float pc;

        orbit(0);
        battle_camera.ang.y = headings[i];
        step();
        host_sincos(headings[i], &s, &c);
        host_sincos(ORBIT_PITCH, &ps, &pc);
        from_player.x = state.pos.x - 5.0F;
        from_player.y = state.pos.y;
        from_player.z = state.pos.z - 7.0F;
        to_target.x = state.target.x - 5.0F;
        to_target.y = state.target.y;
        to_target.z = state.target.z - 7.0F;
        /* the camera and the target sit 50 either side of a point the
         * eyes' height above player 0, pitched: their difference is 100
         * long, their sum 32, and across the difference heads ang.y */
        {
            NJS_POINT3 d;
            NJS_POINT3 sum;

            d.x = from_player.x - to_target.x;
            d.y = from_player.y - to_target.y;
            d.z = from_player.z - to_target.z;
            sum.x = from_player.x + to_target.x;
            sum.y = from_player.y + to_target.y;
            sum.z = from_player.z + to_target.z;
            CHECK(fabsf(sqrtf((d.x * d.x) + (d.y * d.y) + (d.z * d.z)) -
                        100.0F) < 0.01F);
            CHECK(fabsf(sqrtf((sum.x * sum.x) + (sum.y * sum.y) +
                              (sum.z * sum.z)) -
                        32.0F) < 0.01F);
            CHECK(fabsf((d.x * c) - (d.z * s)) < 0.01F);
            CHECK(fabsf(d.y - (-100.0F * ps)) < 0.01F ||
                  fabsf(d.y - (100.0F * ps)) < 0.01F);
            CHECK(fabsf(sum.y - (32.0F * pc)) < 0.01F);
            CHECK(ps != 0.0F);
        }
        CHECK_FLOAT(battle_camera.offset.z, -50.0F);
        CHECK_FLOAT(battle_camera.offset.y, 16.0F);
        CHECK_FLOAT(battle_camera.offset.x, 0.0F);
        CHECK_INT(_stack_size_, 1);
    }
}

TEST(the_orbit_turns_with_the_triggers)
{
    static const struct {
        Uint32 on;
        Angle turn;
        Float stretch;
    } pads[] = {
        {PDD_DGT_TL, -ORBIT_TURN, 0.0F},
        {PDD_DGT_TR, ORBIT_TURN, 0.0F},
        {PDD_DGT_TL | PDD_DGT_TR, -ORBIT_TURN, 0.0F},
        {PDD_DGT_TY | PDD_DGT_TL, 0, ORBIT_STEP},
        {PDD_DGT_TY | PDD_DGT_TR, 0, -ORBIT_STEP},
        {PDD_DGT_TY | PDD_DGT_TL | PDD_DGT_TR, 0, ORBIT_STEP},
        {PDD_DGT_TY, 0, 0.0F},
        {PDD_DGT_TA | PDD_DGT_TX, 0, 0.0F},
    };
    int i;

    for (i = 0; i < 8; i++) {
        orbit(pads[i].on);
        battle_camera.ang.y = 0x1000;
        step();
        CHECK_INT(battle_camera.ang.y, 0x1000 + pads[i].turn);
        CHECK_FLOAT(battle_distance, 50.0F + pads[i].stretch);
    }
}

TEST(a_stretch_shows_on_the_next_step)
{
    orbit(PDD_DGT_TY | PDD_DGT_TL);
    step();
    CHECK_FLOAT(battle_camera.offset.z, -50.0F);
    pad0.on = 0;
    step();
    CHECK_FLOAT(battle_camera.offset.z, -52.0F);
}

/* ---- the deck ------------------------------------------------------------------ */

TEST(the_egg_carriers_deck)
{
    static const struct {
        int stage;
        Float z, at;
    } decks[] = {
#ifdef SA_US
        {STAGE_EGG_CARRIER, 4000.0F, 3560.0F},
        {STAGE_EGG_CARRIER, 3000.0F, 3180.0F},
        {STAGE_EGG_CARRIER, 3400.0F, 3400.0F},
        {STAGE_EGG_CARRIER, 3560.0F, 3560.0F},
        {STAGE_EGG_CARRIER, 3180.0F, 3180.0F},
#else
        {STAGE_EGG_CARRIER, 4000.0F, 4000.0F},
        {STAGE_EGG_CARRIER, 3000.0F, 3000.0F},
#endif
        {STAGE_STATION_SQUARE, 4000.0F, 4000.0F},
        {STAGE_MYSTIC_RUINS, 3000.0F, 3000.0F},
    };
    int i;

    for (i = 0; i < (int)(sizeof decks / sizeof decks[0]); i++) {
        stage_act_now = (Uint16)STAGE_ACT(decks[i].stage, 2);
        /* the camera 50 beyond player 0 in z, away from the rival */
        battle(BATTLE_SONIC_KNUCKLES, 0.0F, decks[i].z - 50.0F, 0.0F,
               decks[i].z - 150.0F);
        camera_set_battle_turn(0x8000);
        step();
        CHECK_FLOAT(state.pos.z, decks[i].at);
    }
}

TEST(the_distance_starts_at_50)
{
    CHECK_FLOAT(battle_distance, 50.0F);
}
