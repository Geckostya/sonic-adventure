/* controller sampling and game input, src/system/pad.c: the pads found in
 * port order, the slot after the last pad, the players' records while the
 * pads or a player's own pad don't drive them, the quit chord, the sticks'
 * dead zone, stroke and angle, the stick's directions and their repeats,
 * and each release's controller test */
#include "check.h"

#include <math.h>
#include <string.h>

#include "system/pad.c"

/* ---- collaborators ------------------------------------------------------ */

/* each port's record, which njGetPeripheral hands out */
static PDS_PERIPHERAL ports[4];
static Uint32 asked_ports[8];
static int asks;
static int recordings;
static struct task_work camera;
struct task_work *camera_work;

const NJS_PERIPHERAL *njGetPeripheral(Uint32 port)
{
    asked_ports[asks++ & 7] = port;
    return &ports[port / 6];
}

void recording_update(void)
{
    recordings++;
}

/* a pad in port, holding on, pressing press, its stick at x, y */
static void plug(int port, Uint32 on, Uint32 press, Sint16 x, Sint16 y)
{
    memset(&ports[port], 0, sizeof ports[port]);
    ports[port].support = PDD_DEV_CONTROLLER;
    ports[port].on = on;
    ports[port].press = press;
    ports[port].x1 = x;
    ports[port].y1 = y;
    ports[port].id = 0x100 + port;
}

static void unplug(int port)
{
    memset(&ports[port], 0, sizeof ports[port]);
    ports[port].id = 0x900 + port;
}

static void unplug_all(void)
{
    int port;

    for (port = 0; port < 4; port++) {
        unplug(port);
    }
}

#define QUIT (PDD_DGT_TA | PDD_DGT_TB | PDD_DGT_TX | PDD_DGT_TY | PDD_DGT_ST)

/* ---- defaults and switches ---------------------------------------------- */

TEST(default_buttons)
{
    CHECK_INT(pad_action_buttons, PDD_DGT_TB | PDD_DGT_TX);
    CHECK_INT(pad_jump_buttons, PDD_DGT_TA);
    CHECK_INT(pad_choose_buttons, PDD_DGT_TA | PDD_DGT_ST);
    CHECK_INT(pad_cancel_buttons, PDD_DGT_TB);
    CHECK_INT(pad_grab_buttons, PDD_DGT_TB | PDD_DGT_TX | PDD_DGT_TY);
    CHECK_INT(pad_camera_buttons, 0);
    CHECK_INT(pad_debug_buttons, 0);
    CHECK_INT(pad_is_enabled(), TRUE);
    CHECK_INT(pad_player_is_enabled(0), TRUE);
    CHECK_INT(pad_player_is_enabled(1), TRUE);
    CHECK_INT(pad_quit_pressed(0), FALSE);
}

TEST(mash_and_direction_masks)
{
    CHECK_INT(PAD_MASH_BUTTONS & (PDD_DGT_TC | PDD_DGT_TZ), 0);
    CHECK_INT(PAD_DIRECTIONS, 0xf0);
    CHECK_INT(PAD_BUTTONS(0xffffffffU, 0x80000000U), (Sint32)0x80000000U);
}

TEST(enable_and_disable)
{
    pad_disable();
    CHECK_INT(pad_is_enabled(), FALSE);
    pad_enable();
    CHECK_INT(pad_is_enabled(), TRUE);
}

TEST(enable_and_disable_a_player)
{
    pad_disable_player(1);
    CHECK_INT(pad_player_is_enabled(0), TRUE);
    CHECK_INT(pad_player_is_enabled(1), FALSE);
    pad_disable_player(0);
    CHECK_INT(pad_player_is_enabled(0), FALSE);
    pad_enable_player(1);
    CHECK_INT(pad_player_is_enabled(1), TRUE);
    CHECK_INT(pad_player_is_enabled(0), FALSE);
}

TEST(any_other_player_number_means_both)
{
    static const Uint8 others[] = {2, 7, 0x80, PAD_BOTH_PLAYERS};
    int i;

    for (i = 0; i < 4; i++) {
        pad_disable_player(others[i]);
        CHECK_INT(pad_player_is_enabled(0), FALSE);
        CHECK_INT(pad_player_is_enabled(1), FALSE);
        pad_enable_player(others[i]);
        CHECK_INT(pad_player_is_enabled(0), TRUE);
        CHECK_INT(pad_player_is_enabled(1), TRUE);
    }
}

TEST(quit_can_be_set_until_the_next_scan)
{
    unplug_all();
    pad_set_quit_pressed(TRUE);
    CHECK_INT(pad_quit_pressed(123), TRUE);
    pad_scan();
    CHECK_INT(pad_quit_pressed(0), FALSE);
}

/* ---- pad_scan: ports and slots ------------------------------------------ */

TEST(scan_asks_each_port_in_order_and_records_once)
{
    unplug_all();
    pad_scan();
    CHECK_INT(asks, 4);
    CHECK_INT(asked_ports[0], NJD_PORT_A0);
    CHECK_INT(asked_ports[1], NJD_PORT_B0);
    CHECK_INT(asked_ports[2], NJD_PORT_C0);
    CHECK_INT(asked_ports[3], NJD_PORT_D0);
    CHECK_INT(recordings, 1);
}

TEST(scan_with_no_pads)
{
    int slot;

    unplug_all();
    pad_scan();
    for (slot = 0; slot < 4; slot++) {
        CHECK_PTR(per_info[slot], &pad_none);
        CHECK_INT(pad_ports[slot], -1);
        CHECK_INT(pad_port_used[slot], FALSE);
    }
}

TEST(scan_packs_pads_into_slots_in_port_order)
{
    unplug_all();
    plug(1, 0, 0, 0, 0);
    plug(3, 0, 0, 0, 0);
    pad_scan();
    CHECK_PTR(per_info[0], &ports[1]);
    CHECK_PTR(per_info[1], &ports[3]);
    CHECK_INT(pad_ports[0], 1);
    CHECK_INT(pad_ports[1], 3);
    CHECK_INT(pad_ports[2], -1);
    CHECK_INT(pad_ports[3], -1);
    CHECK_INT(pad_port_used[0], FALSE);
    CHECK_INT(pad_port_used[1], TRUE);
    CHECK_INT(pad_port_used[2], FALSE);
    CHECK_INT(pad_port_used[3], TRUE);
    /* past the pads: zeros */
    CHECK_PTR(per_info[2], &pad_none);
    CHECK_PTR(per_info[3], &pad_none);
}

TEST(scan_slot_after_the_last_pad_holds_port_ds_record)
{
    unplug_all();
    plug(0, 0, 0, 0, 0);
    pad_scan();
    CHECK_PTR(per_info[0], &ports[0]);
    CHECK_PTR(per_info[1], &ports[3]);
    CHECK_PTR(per_info[2], &pad_none);
    CHECK_INT(pad_ports[1], -1);
}

TEST(scan_four_pads)
{
    int port;

    for (port = 0; port < 4; port++) {
        plug(port, 0, 0, 0, 0);
    }
    pad_scan();
    for (port = 0; port < 4; port++) {
        CHECK_PTR(per_info[port], &ports[port]);
        CHECK_INT(pad_ports[port], port);
        CHECK_INT(pad_port_used[port], TRUE);
    }
}

TEST(scan_needs_every_controller_bit)
{
    unplug_all();
    plug(0, 0, 0, 0, 0);
    ports[0].support = PDD_DEV_CONTROLLER & ~(PDD_DEV_CONTROLLER & -PDD_DEV_CONTROLLER);
    pad_scan();
    CHECK_INT(pad_port_used[0], FALSE);
    /* more bits than a controller's are still one */
    ports[0].support = 0xffffffffU;
    pad_scan();
    CHECK_INT(pad_port_used[0], TRUE);
}

TEST(scan_controller_bits_by_release)
{
    /* Shinobi 1.41, which the US release links, asks a controller only for
     * A, B, Start and the first stick */
    unplug_all();
    plug(0, 0, 0, 0, 0);
    ports[0].support = 0x000c000e;
    pad_scan();
#ifdef SA_US
    CHECK_INT(pad_port_used[0], TRUE);
#else
    CHECK_INT(pad_port_used[0], FALSE);
#endif
    ports[0].support = 0x000f06fe;
    pad_scan();
    CHECK_INT(pad_port_used[0], TRUE);
}

/* ---- pad_scan: the players' records ------------------------------------- */

TEST(scan_copies_the_first_two_pads_to_players_0_and_1)
{
    unplug_all();
    plug(0, PDD_DGT_TA, PDD_DGT_TA, 10, -20);
    plug(2, PDD_DGT_TB, 0, 0, 0);
    pad_scan();
    CHECK_MEM(&pad_records[0], &ports[0], sizeof ports[0]);
    CHECK_MEM(&pad_records[1], &ports[2], sizeof ports[2]);
}

/* an idle record: no button, its old keeping what on held */
static void check_idle(const PDS_PERIPHERAL *record, Uint32 old)
{
    CHECK_INT(record->old, old);
    CHECK_INT(record->on, 0);
    CHECK_INT(record->off, 0xffffffffU);
    CHECK_INT(record->press, 0);
    CHECK_INT(record->release, 0);
    CHECK_INT(record->x1, 0);
    CHECK_INT(record->y1, 0);
    CHECK_INT(record->l, 0x8000);
    CHECK_INT(record->r, 0x8000);
    CHECK_INT(record->x2, -32768);
    CHECK_INT(record->y2, -32768);
}

TEST(scan_other_players_records_are_idle)
{
    int player;

    unplug_all();
    plug(0, 0, 0, 0, 0);
    for (player = 2; player < PLAYER_COUNT; player++) {
        pad_records[player].on = (Uint32)player;
        pad_records[player].press = 1;
        pad_records[player].x1 = 5;
        pad_records[player].id = 77;
    }
    pad_scan();
    for (player = 2; player < PLAYER_COUNT; player++) {
        check_idle(&pad_records[player], (Uint32)player);
        /* fields it doesn't set keep theirs */
        CHECK_INT(pad_records[player].id, 77);
    }
    /* a second scan: old takes the on of 0 */
    pad_scan();
    check_idle(&pad_records[2], 0);
}

TEST(scan_with_a_players_pad_off_idles_that_player)
{
    unplug_all();
    plug(0, PDD_DGT_TA, PDD_DGT_TA, 100, 100);
    plug(1, PDD_DGT_TB, PDD_DGT_TB, 100, 100);
    pad_scan();
    pad_disable_player(1);
    pad_scan();
    CHECK_MEM(&pad_records[0], &ports[0], sizeof ports[0]);
    check_idle(&pad_records[1], PDD_DGT_TB);
    pad_disable_player(0);
    pad_scan();
    check_idle(&pad_records[0], PDD_DGT_TA);
}

TEST(scan_with_the_pads_off_idles_every_player)
{
    int player;

    unplug_all();
    plug(0, PDD_DGT_TA, PDD_DGT_TA, 100, 100);
    pad_scan();
    pad_disable();
    pad_scan();
    check_idle(&pad_records[0], PDD_DGT_TA);
    for (player = 1; player < PLAYER_COUNT; player++) {
        CHECK_INT(pad_records[player].on, 0);
        CHECK_INT(pad_records[player].off, 0xffffffffU);
    }
}

/* ---- the quit chord ----------------------------------------------------- */

TEST(quit_needs_all_five_held_one_just_pressed)
{
    unplug_all();
    plug(0, QUIT, PDD_DGT_ST, 0, 0);
    pad_scan();
    CHECK_INT(pad_quit_pressed(0), TRUE);
    /* held on, none just pressed: the scan after doesn't count */
    ports[0].press = 0;
    pad_scan();
    CHECK_INT(pad_quit_pressed(0), FALSE);
    /* four of five */
    ports[0].on = QUIT & ~PDD_DGT_TY;
    ports[0].press = PDD_DGT_TA;
    pad_scan();
    CHECK_INT(pad_quit_pressed(0), FALSE);
    /* a press of another button doesn't count */
    ports[0].on = QUIT | PDD_DGT_TC;
    ports[0].press = PDD_DGT_TC;
    pad_scan();
    CHECK_INT(pad_quit_pressed(0), FALSE);
    /* with more held, it still does */
    ports[0].press = PDD_DGT_TX | PDD_DGT_TC;
    pad_scan();
    CHECK_INT(pad_quit_pressed(0), TRUE);
}

TEST(quit_from_any_slot)
{
    int port;

    for (port = 0; port < 4; port++) {
        int other;

        for (other = 0; other < 4; other++) {
            plug(other, 0, 0, 0, 0);
        }
        plug(port, QUIT, PDD_DGT_TA, 0, 0);
        pad_scan();
        CHECK_INT(pad_quit_pressed(0), TRUE);
    }
}

TEST(quit_from_port_ds_record_past_the_last_pad)
{
    /* port D's record sits in the slot after the pads even when it isn't
     * a controller, and the chord counts there too */
    unplug_all();
    plug(0, 0, 0, 0, 0);
    ports[3].on = QUIT;
    ports[3].press = QUIT;
    pad_scan();
    CHECK_INT(pad_quit_pressed(0), TRUE);
}

/* ---- the buttons -------------------------------------------------------- */

TEST(buttons_copy_on_and_press)
{
    unplug_all();
    plug(0, PDD_DGT_TA | PDD_DGT_TB, PDD_DGT_TB, 0, 0);
    pad_scan();
    CHECK_INT(pad_held[0], PDD_DGT_TA | PDD_DGT_TB);
    CHECK_INT(pad_press_repeat[0], PDD_DGT_TB);
    CHECK_INT(pad_held_live[0], PDD_DGT_TA | PDD_DGT_TB);
    CHECK_INT(pad_press_live[0], PDD_DGT_TB);
}

TEST(buttons_live_masks_are_0_with_the_pads_off)
{
    unplug_all();
    plug(0, PDD_DGT_TA, PDD_DGT_TA, 0, 0);
    pad_disable();
    pad_scan();
    CHECK_INT(pad_held[0], PDD_DGT_TA);
    CHECK_INT(pad_held_live[0], 0);
    CHECK_INT(pad_press_live[0], 0);
}

TEST(stick_presses_a_direction_past_78)
{
    static const struct {
        Sint16 x, y;
        Uint32 held;
    } sticks[] = {
        {0, 78, 0},
        {0, 79, PDD_DGT_KD},
        {0, -78, 0},
        {0, -79, PDD_DGT_KU},
        {78, 0, 0},
        {79, 0, PDD_DGT_KR},
        {-79, 0, PDD_DGT_KL},
        {127, -128, PDD_DGT_KR | PDD_DGT_KU},
        {-128, 127, PDD_DGT_KL | PDD_DGT_KD},
    };
    int i;

    for (i = 0; i < (int)(sizeof sticks / sizeof sticks[0]); i++) {
        unplug_all();
        plug(0, 0, 0, sticks[i].x, sticks[i].y);
        pad_held[0] = 0;
        pad_scan();
        CHECK_INT(pad_held[0], sticks[i].held);
        /* newly held: pressed too */
        CHECK_INT(pad_press_repeat[0], sticks[i].held);
    }
}

TEST(stick_direction_pressed_only_when_it_starts)
{
    unplug_all();
    plug(0, 0, 0, 100, 0);
    pad_scan();
    CHECK_INT(pad_press_repeat[0], PDD_DGT_KR);
    pad_scan();
    CHECK_INT(pad_held[0], PDD_DGT_KR);
    CHECK_INT(pad_press_repeat[0], 0);
}

TEST(held_direction_repeats_after_30_scans_then_every_6)
{
    int scan;
    int repeats[64];
    int count = 0;

    unplug_all();
    plug(0, PDD_DGT_KL, PDD_DGT_KL, 0, 0);
    pad_scan();
    ports[0].press = 0;
    for (scan = 1; scan <= 60; scan++) {
        pad_scan();
        if (pad_press_repeat[0] & PDD_DGT_KL) {
            repeats[count++] = scan;
        }
    }
    /* the scan counter passes 30 at the 31st held scan, then drops by 6 */
    CHECK_INT(count, 5);
    CHECK_INT(repeats[0], 31);
    CHECK_INT(repeats[1], 37);
    CHECK_INT(repeats[4], 55);
    CHECK_INT(pad_held[0], PDD_DGT_KL);
}

TEST(repeat_restarts_on_a_new_direction_and_stops_when_let_go)
{
    int scan;

    unplug_all();
    plug(0, PDD_DGT_KU, PDD_DGT_KU, 0, 0);
    pad_scan();
    ports[0].press = 0;
    for (scan = 0; scan < 25; scan++) {
        pad_scan();
    }
    /* another direction pressed: the count starts again */
    ports[0].press = PDD_DGT_KD;
    ports[0].on = PDD_DGT_KU | PDD_DGT_KD;
    pad_scan();
    ports[0].press = 0;
    for (scan = 0; scan < 30; scan++) {
        pad_scan();
        CHECK_INT(pad_press_repeat[0], 0);
    }
    pad_scan();
    CHECK_INT(pad_press_repeat[0], PDD_DGT_KU | PDD_DGT_KD);
    /* let go: no repeat, and the count is 0 */
    ports[0].on = 0;
    pad_scan();
    CHECK_INT(pad_repeat_scans[0], 0);
}

TEST(repeat_ignores_other_buttons)
{
    int scan;

    unplug_all();
    plug(0, PDD_DGT_TA, 0, 0, 0);
    for (scan = 0; scan < 40; scan++) {
        pad_scan();
        CHECK_INT(pad_press_repeat[0], 0);
    }
}

TEST(each_slot_has_its_own_repeat)
{
    int scan;

    unplug_all();
    plug(0, PDD_DGT_KR, 0, 0, 0);
    plug(1, 0, 0, 0, 0);
    for (scan = 0; scan < 31; scan++) {
        pad_scan();
    }
    CHECK_INT(pad_press_repeat[0], PDD_DGT_KR);
    CHECK_INT(pad_press_repeat[1], 0);
    CHECK_INT(pad_repeat_scans[1], 0);
}

/* ---- the sticks --------------------------------------------------------- */

TEST(stick_inside_the_dead_zone_is_centered)
{
    static const Sint16 inside[][2] = {
        {0, 0}, {12, 0}, {-12, 0}, {0, 12}, {0, -12}, {12, -12}};
    int i;

    for (i = 0; i < 6; i++) {
        unplug_all();
        plug(0, 0, 0, inside[i][0], inside[i][1]);
        pad_scan();
        CHECK_INT(pad_sticks_read[0].ang, 0);
        CHECK_FLOAT(pad_sticks_read[0].stroke, 0.0F);
        CHECK_INT(pad_sticks[0].ang, 0);
    }
}

/* the stick as the game reads it, in double. each axis moves toward 0 by
 * the dead zone, an axis at 0 too, which it moves to -0xc00 */
static void model_stick(Sint16 x1, Sint16 y1, Angle camera_y, Uint16 *ang,
                        double *stroke)
{
    double x = x1 * 256.0;
    double y = y1 * 256.0;
    double squared;

    x += x >= 0.0 ? -0xc00 : 0xc00;
    y += y >= 0.0 ? -0xc00 : 0xc00;
    squared = (x * x) + (y * y);
    *stroke = squared * sqrt(squared) / pow(32768.0 - 0xc00, 3);
    *ang = (Uint16)((Angle)(atan2(y, x) * (65536.0 / (2 * M_PI))) - camera_y);
}

static void check_stick(Sint16 x1, Sint16 y1, Angle camera_y)
{
    Uint16 ang;
    double stroke;

    model_stick(x1, y1, camera_y, &ang, &stroke);
    unplug_all();
    plug(0, 0, 0, x1, y1);
    pad_scan();
    CHECK_NEAR((Uint16)(pad_sticks_read[0].ang - ang + 2) , 2, 2);
    CHECK_NEAR(pad_sticks_read[0].stroke, stroke, stroke * 1e-5);
    CHECK_INT(pad_sticks[0].ang, pad_sticks_read[0].ang);
    CHECK_FLOAT(pad_sticks[0].stroke, pad_sticks_read[0].stroke);
}

TEST(stick_dead_zone_comes_off_a_centered_axis_too)
{
    /* pushed straight right, the stick's y is 0, inside the zone, and still
     * moves to -0xc00: the angle leans 0x585 below 0 */
    unplug_all();
    plug(0, 0, 0, 100, 0);
    pad_scan();
    CHECK_NEAR(pad_sticks_read[0].ang,
               0x10000 + atan2(-3072.0, 22528.0) * (65536.0 / (2 * M_PI)), 1);
    /* straight left, x moves to -22528, y still to -3072 */
    plug(0, 0, 0, -100, 0);
    pad_scan();
    CHECK_NEAR(pad_sticks_read[0].ang,
               0x10000 + atan2(-3072.0, -22528.0) * (65536.0 / (2 * M_PI)),
               1);
    /* straight up the screen, -y: x moves to -3072 */
    plug(0, 0, 0, 0, -100);
    pad_scan();
    CHECK_NEAR(pad_sticks_read[0].ang,
               0x10000 + atan2(-22528.0, -3072.0) * (65536.0 / (2 * M_PI)),
               1);
}

TEST(stick_matches_its_model_over_the_whole_range_property)
{
    int x;
    int y;

    for (x = -128; x <= 127; x += 5) {
        for (y = -128; y <= 127; y += 7) {
            if (x >= -12 && x <= 12 && y >= -12 && y <= 12) {
                continue;
            }
            check_stick((Sint16)x, (Sint16)y, 0);
        }
    }
}

TEST(stick_edges_of_the_dead_zone)
{
    /* 12 << 8 is the zone itself: inside. 13 is past it */
    check_stick(13, 0, 0);
    check_stick(0, 13, 0);
    check_stick(-13, 0, 0);
    check_stick(0, -13, 0);
    check_stick(127, 127, 0);
    check_stick(-128, -128, 0);
}

TEST(stick_angle_less_the_cameras_turn)
{
    camera_work = &camera;
    camera.ang.y = 0x1000;
    check_stick(30, 90, 0x1000);
    camera.ang.y = 0x7000;
    check_stick(30, 90, 0x7000);
    camera.ang.y = -0x10000 + 0x4000;
    check_stick(-50, 20, -0x10000 + 0x4000);
}

TEST(stick_without_a_camera_takes_no_turn)
{
    camera_work = NULL;
    check_stick(60, -60, 0);
}

TEST(sticks_of_the_first_two_slots_only)
{
    int player;

    unplug_all();
    plug(0, 0, 0, 100, 0);
    plug(1, 0, 0, 0, 100);
    plug(2, 0, 0, 100, 100);
    pad_scan();
    CHECK(pad_sticks_read[0].stroke > 0.0F);
    CHECK(pad_sticks_read[1].stroke > 0.0F);
    CHECK_INT(pad_sticks[1].ang, pad_sticks_read[1].ang);
    for (player = 2; player < PLAYER_COUNT; player++) {
        CHECK_FLOAT(pad_sticks_read[player].stroke, 0.0F);
        CHECK_INT(pad_sticks[player].ang, 0);
    }
}

TEST(sticks_zeroed_while_a_pad_doesnt_drive)
{
    unplug_all();
    plug(0, 0, 0, 100, 0);
    plug(1, 0, 0, 0, 100);
    pad_disable_player(0);
    pad_scan();
    CHECK(pad_sticks_read[0].stroke > 0.0F);
    CHECK_FLOAT(pad_sticks[0].stroke, 0.0F);
    CHECK(pad_sticks[1].stroke > 0.0F);
    pad_enable_player(0);
    pad_disable();
    pad_scan();
    CHECK(pad_sticks_read[1].stroke > 0.0F);
    CHECK_FLOAT(pad_sticks[0].stroke, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.0F);
    CHECK_INT(pad_sticks[1].ang, 0);
}

TEST(stick_reads_the_slot_not_the_record)
{
    /* the sticks read per_info, before the players' records are idled:
     * with the pads off, the read stick still moves */
    unplug_all();
    plug(0, 0, 0, -100, 0);
    pad_disable();
    pad_scan();
    CHECK(pad_sticks_read[0].ang > 0x8000 && pad_sticks_read[0].ang < 0x9000);
}
