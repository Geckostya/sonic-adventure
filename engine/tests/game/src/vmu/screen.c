/* the memory unit screens, src/vmu/screen.c: the screens set up and
 * stepped in turn, the skipped frames, each screen's own update, the pads
 * read for presses, which port shows the game, the logo, the Chao's moods
 * as the player stands, runs, falls, swims, guards, climbs, is hurt or
 * idles, the requests to show a clear or a game over, the sliding puzzle
 * from its title through its shuffle, play, solve, fade and rewards, and
 * the garden's Chao looking about and roaming */
#include "check.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "vmu/screen.c"

/* ---- the trace of draws ------------------------------------------------------- */

static char trace[4096];

static void add(const char *format, ...)
{
    size_t used = strlen(trace);
    va_list args;

    if (used + 64 > sizeof trace) {
        return;
    }
    if (used > 0) {
        trace[used++] = ' ';
    }
    va_start(args, format);
    vsnprintf(trace + used, sizeof trace - used, format, args);
    va_end(args);
}

static const char *anim_name(const struct vmu_frame *anim)
{
    static const struct {
        const struct vmu_frame *anim;
        const char *name;
    } names[] = {
        {anim_ground, "ground"},
        {anim_air, "air"},
        {anim_hurt, "hurt"},
        {anim_game_over, "game_over"},
        {anim_near, "near"},
        {anim_idle, "idle"},
        {anim_water_2, "water_2"},
        {anim_sleep, "sleep"},
        {anim_now_and_then, "now_and_then"},
        {anim_guard, "guard"},
        {anim_guard_2, "guard_2"},
        {anim_question, "question"},
        {anim_climb, "climb"},
        {anim_hurt_2, "hurt_2"},
        {dat_8c174958, "dat_8c174958"},
        {anim_water, "water"},
        {anim_guard_3, "guard_3"},
        {dat_8c1749b8, "dat_8c1749b8"},
        {anim_climb_2, "climb_2"},
        {dat_8c174a08, "dat_8c174a08"},
        {anim_clear, "clear"},
        {anim_puzzle_title, "puzzle_title"},
        {anim_logo, "logo"},
        {anim_thank_you, "thank_you"},
        {anim_good, "good"},
        {anim_wao, "wao"},
        {anim_garden, "garden"},
        {anim_garden_blink, "garden_blink"},
        {anim_garden_left, "garden_left"},
        {anim_garden_right, "garden_right"},
    };
    size_t i;

    for (i = 0; i < sizeof names / sizeof names[0]; i++) {
        if (names[i].anim == anim) {
            return names[i].name;
        }
    }
    return "?";
}

void vmu_set_anim(struct vmu_screen *screen, const struct vmu_frame *anim)
{
    screen->anim = anim;
    screen->frame = 0;
    screen->timer = 0;
    add("set:%s", anim_name(anim));
}

void vmu_clear(Uint8 *pixels)
{
    add("clear");
    (void)pixels;
}

void vmu_step_anim(struct vmu_screen *screen)
{
    add("step");
    (void)screen;
}

void vmu_draw_picture(struct vmu_screen *screen)
{
    add("picture");
    (void)screen;
}

void vmu_draw_chao(struct vmu_screen *screen)
{
    add("chao");
    (void)screen;
}

void vmu_draw_puzzle(struct vmu_screen *screen)
{
    add("puzzle");
    (void)screen;
}

void vmu_draw_tally(struct vmu_screen *screen)
{
    add("tally");
    (void)screen;
}

void vmu_pixelate(struct vmu_screen *screen, struct vmu_point *size)
{
    add("pixelate(%d,%d)", size->x, size->y);
    (void)screen;
}

void vmu_shift(struct vmu_screen *screen, struct vmu_point *by)
{
    CHECK_PTR(by, &screen->pos);
    add("shift(%d,%d)", by->x, by->y);
}

static int writes[SCREENS];

void vmu_write(struct vmu_screen *screen)
{
    writes[screen->port & 3]++;
    add("write");
}

/* ---- the hardware and the game ------------------------------------------------- */

static Sint32 lcd_ready[8];
static Sint32 lcd_direction[8];

static int lcd_index(Uint32 port)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (lcd_ports[i] == port) {
            return i;
        }
    }
    CHECK(FALSE);
    return 0;
}

Sint32 pdVmsLcdIsReady(Uint32 port)
{
    return lcd_ready[lcd_index(port)];
}

Sint32 pdLcdGetDirection(Uint32 port)
{
    return lcd_direction[lcd_index(port)];
}

static int play_ticks;

int play_time_get(void)
{
    return play_ticks;
}

static Bool in_event;

Bool event_in_control(void)
{
    return in_event;
}

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static int character;

int get_character(void)
{
    return character;
}

static int activity;

int knuckles_get_activity(int player)
{
    CHECK_INT(player, 0);
    return activity;
}

static struct player record;
static Bool no_record;

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return no_record ? NULL : &record;
}

static struct task_work player_0;
static struct task_work toucher;
static PDS_PERIPHERAL pads[4];

/* ---- helpers ----------------------------------------------------------------- */

static void setup(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        lcd_ready[i] = 1;
        lcd_direction[i] = i;
    }
    for (i = 0; i < 4; i++) {
        pad_ports[i] = i;
        per_info[i] = &pads[i];
    }
    player_work[0] = &player_0;
    vmu_init();
    trace[0] = '\0';
}

/* the screen of port, in mode, with the update due or not */
static struct vmu_screen *at(int port, int mode, Bool due)
{
    struct vmu_screen *screen = &vmu.screens[port];

    screen->mode = (Sint8)mode;
    vmu.updates = due ? port : port + 1;
    trace[0] = '\0';
    return screen;
}

/* the player in the field of a stage that isn't a garden */
static void in_field(void)
{
    vmu.game_mode = GAME_MODE_FIELD;
    stage_act = STAGE_ACT(STAGE_BEACH, 0);
}

static void in_a_garden(void)
{
    vmu.game_mode = GAME_MODE_FIELD;
    stage_act = STAGE_ACT(STAGE_ALIFE_SS, 0);
}

static Uint16 next_roll(Uint32 *seed)
{
    *seed = (*seed * 0x41c64e6d) + 12345;
    return (*seed >> 16) & 0x7fff;
}

/* ---- setting up and stepping -------------------------------------------------- */

TEST(init_readies_four_screens)
{
    int i;

    lcd_ready[2] = 0;
    lcd_direction[1] = 3;
    vmu.skip = 1;
    vmu.updates = 7;
    vmu.request = 3;
    for (i = 0; i < SCREENS; i++) {
        vmu.screens[i].mode = GARDEN;
        vmu.screens[i].held = 5;
        vmu.screens[i].pressed = 5;
    }
    vmu_init();
    CHECK_INT(vmu.skip, 0);
    CHECK_INT(vmu.updates, 0);
    CHECK_INT(vmu.request, 0);
    for (i = 0; i < SCREENS; i++) {
        CHECK_INT(vmu.screens[i].mode, SCREEN_START);
        CHECK_INT(vmu.screens[i].lcd, lcd_ports[i]);
        CHECK_INT(vmu.screens[i].port, i);
        CHECK_INT(vmu.screens[i].held, 0);
        CHECK_INT(vmu.screens[i].pressed, 0);
    }
    CHECK_INT(vmu.screens[2].ready, 0);
    CHECK_INT(vmu.screens[0].ready, 0);
    CHECK_INT(vmu.screens[1].direction, 3);
    CHECK_STR(trace, "clear clear clear clear");
    CHECK_INT(lcd_ports[0], PDD_PORT_A1);
    CHECK_INT(lcd_ports[3], PDD_PORT_D1);
    CHECK_INT(lcd_ports[7], PDD_PORT_D2);
}

TEST(each_screens_own_update_comes_every_eighth)
{
    struct vmu_screen screen;
    int updates;
    int port;

    for (port = 0; port < 8; port++) {
        int due = 0;

        screen.port = (Sint8)port;
        for (updates = 0; updates < 64; updates++) {
            vmu.updates = updates;
            if (vmu_screen_due(&screen)) {
                CHECK_INT(updates & 7, port);
                due++;
            }
        }
        CHECK_INT(due, 8);
    }
    screen.port = 8;
    vmu.updates = 8;
    CHECK(!vmu_screen_due(&screen));
}

TEST(an_update_steps_and_writes_each_screen)
{
    setup();
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(vmu.game_mode, GAME_MODE_MENU);
    CHECK_INT(vmu.updates, 1);
    CHECK_INT(writes[0] + writes[1] + writes[2] + writes[3], 4);
    /* only port a's start was due, which clears it */
    CHECK_INT(vmu.screens[0].mode, SCREEN_CHOOSE);
    CHECK_INT(vmu.screens[1].mode, SCREEN_START);
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(vmu.screens[1].mode, SCREEN_CHOOSE);
    CHECK_INT(vmu.screens[2].mode, SCREEN_START);
}

TEST(only_the_due_screen_is_probed)
{
    setup();
    lcd_ready[0] = 0;
    lcd_ready[1] = 0;
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(vmu.screens[0].ready, 0);
    CHECK_INT(vmu.screens[1].ready, 1);
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(vmu.screens[1].ready, 0);
}

TEST(a_frame_of_two_vsyncs_skips_every_other_call)
{
    setup();
    frame_interval = 1;
    vmu_frame_update(GAME_MODE_FIELD);
    CHECK_INT(vmu.updates, 0);
    CHECK_INT(vmu.skip, 1);
    CHECK_STR(trace, "");
    vmu_frame_update(GAME_MODE_FIELD);
    CHECK_INT(vmu.updates, 1);
    vmu_frame_update(GAME_MODE_FIELD);
    CHECK_INT(vmu.updates, 1);
    frame_interval = 2;
    vmu_frame_update(GAME_MODE_FIELD);
    vmu_frame_update(GAME_MODE_FIELD);
    CHECK_INT(vmu.updates, 3);
}

TEST(a_request_lasts_one_update)
{
    setup();
    vmu_request(VMU_REQUEST_CLEAR);
    CHECK_INT(vmu.request, VMU_REQUEST_CLEAR);
    vmu_frame_update(GAME_MODE_FIELD);
    CHECK_INT(vmu.request, 0);
    /* a skipped call keeps it */
    frame_interval = 1;
    vmu_request(VMU_REQUEST_GAME_OVER);
    vmu_frame_update(GAME_MODE_FIELD);
    CHECK_INT(vmu.request, VMU_REQUEST_GAME_OVER);
}

TEST(a_screen_with_no_lcd_starts_over)
{
    struct vmu_screen *screen;

    setup();
    screen = at(1, PUZZLE_PLAY, FALSE);
    screen->ready = 0;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    CHECK_STR(trace, "write");
}

TEST(the_pads_presses_are_new_buttons)
{
    struct vmu_screen *screen;

    setup();
    screen = &vmu.screens[2];
    pads[2].on = PDD_DGT_TA | PDD_DGT_TB;
    screen_read_pad(screen);
    CHECK_INT(screen->held, PDD_DGT_TA | PDD_DGT_TB);
    CHECK_INT(screen->pressed, PDD_DGT_TA | PDD_DGT_TB);
    pads[2].on = PDD_DGT_TB | PDD_DGT_ST;
    screen_read_pad(screen);
    CHECK_INT(screen->pressed, PDD_DGT_ST);
    screen_read_pad(screen);
    CHECK_INT(screen->pressed, 0);
    /* the pad whose port matches, wherever it lies */
    pad_ports[0] = 2;
    pad_ports[2] = 0;
    pads[0].on = PDD_DGT_KU;
    screen_read_pad(screen);
    CHECK_INT(screen->held, PDD_DGT_KU);
    /* a port with no pad reads none */
    pad_ports[0] = 9;
    screen_read_pad(screen);
    CHECK_INT(screen->held, 0);
    CHECK_INT(screen->pressed, 0);
}

TEST(the_random_numbers_are_the_c_standards)
{
    Uint32 seed = 1;

    screen_random_value = 0;
    CHECK_INT(screen_random(), 0);
    screen_random_value = 1;
    CHECK_INT(screen_random(), 0x41c6);
    CHECK_INT(screen_random(), next_roll(&seed) * 0 + next_roll(&seed));
    play_ticks = 77;
    screen_seed();
    CHECK_INT(screen_random_value, 77);
}

/* ---- choosing what a screen shows ---------------------------------------------- */

TEST(start_clears_on_its_own_update)
{
    struct vmu_screen *screen;

    setup();
    screen = at(2, SCREEN_START, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    CHECK_STR(trace, "write");
    screen = at(2, SCREEN_START, TRUE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_CHOOSE);
    CHECK_STR(trace, "clear write");
}

TEST(the_game_screen_shows_the_logo_out_of_play)
{
    struct vmu_screen *screen;

    setup();
    vmu.game_mode = GAME_MODE_MENU;
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_LOGO);
    /* the choice writes nothing */
    CHECK_STR(trace, "set:logo");
}

TEST(the_game_screen_shows_the_chao_in_play)
{
    static const int modes[] = {GAME_MODE_ACTION, GAME_MODE_FIELD,
                                GAME_MODE_TRIAL};
    struct vmu_screen *screen;
    int i;

    setup();
    stage_act = STAGE_ACT(STAGE_BEACH, 0);
    for (i = 0; i < 3; i++) {
        vmu.game_mode = modes[i];
        screen = at(0, SCREEN_CHOOSE, FALSE);
        screen_step(screen);
        CHECK_INT(screen->mode, CHAO_START);
        CHECK_STR(trace, "set:ground");
    }
    /* not in an event, and not without a player */
    in_event = TRUE;
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_LOGO);
    in_event = FALSE;
    player_work[0] = NULL;
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_LOGO);
}

TEST(the_game_screen_shows_the_garden_in_one)
{
    static const int gardens[] = {STAGE_ALIFE_SS, STAGE_ALIFE_EG,
                                  STAGE_ALIFE_MR};
    struct vmu_screen *screen;
    int i;

    setup();
    vmu.game_mode = GAME_MODE_FIELD;
    for (i = 0; i < 3; i++) {
        stage_act = STAGE_ACT(gardens[i], 2);
        screen = at(0, SCREEN_CHOOSE, FALSE);
        screen_step(screen);
        CHECK_INT(screen->mode, GARDEN_START);
        CHECK_STR(trace, "");
    }
    stage_act = STAGE_ACT(STAGE_ALIFE_RACE, 0);
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
#ifdef SA_US
    CHECK_INT(screen->mode, GARDEN_START);
#else
    CHECK_INT(screen->mode, CHAO_START);
#endif
    /* a garden stage in another game mode is play, or the logo */
    stage_act = STAGE_ACT(STAGE_ALIFE_SS, 0);
    vmu.game_mode = GAME_MODE_ACTION;
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_START);
    vmu.game_mode = GAME_MODE_FIELD;
    in_event = TRUE;
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_LOGO);
}

TEST(port_b_shows_nothing_and_c_and_d_the_puzzle)
{
    struct vmu_screen *screen;
    int port;

    setup();
    in_field();
    screen = at(1, SCREEN_CHOOSE, FALSE);
    screen->pressed = PDD_DGT_ST;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_CHOOSE);
    CHECK_STR(trace, "");
    for (port = 2; port < 4; port++) {
        screen = at(port, SCREEN_CHOOSE, FALSE);
        screen->pressed = PDD_DGT_TA;
        screen_step(screen);
        CHECK_INT(screen->mode, SCREEN_CHOOSE);
        CHECK_STR(trace, "");
        screen->pressed = PDD_DGT_ST | PDD_DGT_TA;
        screen_step(screen);
        CHECK_INT(screen->mode, PUZZLE_TITLE);
        CHECK_STR(trace, "clear");
    }
}

#ifdef SA_US
TEST(us_the_game_shows_on_the_first_pads_screen)
{
    struct vmu_screen *screen;

    setup();
    in_field();
    pad_ports[0] = 2;
    screen = at(2, SCREEN_CHOOSE, FALSE);
    screen->pressed = PDD_DGT_ST;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_START);
    /* port a's then shows nothing */
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen->pressed = PDD_DGT_ST;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_CHOOSE);
    CHECK_STR(trace, "");
    /* nor b's, and d's still takes the puzzle */
    screen = at(1, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_CHOOSE);
    screen = at(3, SCREEN_CHOOSE, FALSE);
    screen->pressed = PDD_DGT_ST;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_TITLE);
    /* with no first pad on a port, no screen shows the game */
    pad_ports[0] = -1;
    screen = at(0, SCREEN_CHOOSE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_CHOOSE);
}
#endif

TEST(the_logo_gives_way_to_play_and_the_garden)
{
    struct vmu_screen *screen;

    setup();
    vmu.game_mode = GAME_MODE_MENU;
    screen = at(0, SCREEN_LOGO, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_LOGO);
    CHECK_STR(trace, "step picture write");
    in_field();
    screen = at(0, SCREEN_LOGO, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_START);
    CHECK_STR(trace, "set:ground write");
    in_a_garden();
    screen = at(0, SCREEN_LOGO, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    CHECK_STR(trace, "write");
}

/* ---- the chao ----------------------------------------------------------------- */

static struct vmu_screen *chao(int mode)
{
    struct vmu_screen *screen;

    in_field();
    screen = at(0, mode, FALSE);
    return screen;
}

TEST(the_chao_starts_on_the_ground)
{
    struct vmu_screen *screen;

    setup();
    screen = chao(CHAO_START);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "clear set:ground write");
    vmu.game_mode = GAME_MODE_MENU;
    screen->mode = CHAO_START;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    CHECK_STR(trace, "write");
}

TEST(the_chao_leaves_when_play_stops)
{
    static const int modes[] = {CHAO_GROUND, CHAO_AIR,  CHAO_WATER,
                                CHAO_HURT,   CHAO_IDLE, CHAO_START};
    struct vmu_screen *screen;
    int i;

    setup();
    for (i = 0; i < 6; i++) {
        screen = chao(modes[i]);
        in_event = TRUE;
        screen_step(screen);
        CHECK_INT(screen->mode, SCREEN_START);
        CHECK_STR(trace, "write");
        in_event = FALSE;
    }
}

TEST(the_chao_stands_runs_and_falls_with_the_player)
{
    struct vmu_screen *screen;

    setup();
    record.speed.x = 1.0F;
    screen = chao(CHAO_GROUND);
    player_0.flags = 0;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_AIR);
    CHECK_STR(trace, "set:air write");
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_AIR);
    CHECK_STR(trace, "step chao write");
    player_0.flags = PLAYER_ON_TASK;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "set:ground write");
    player_0.flags = PLAYER_ON_LAND;
    trace[0] = '\0';
    play_ticks = 1;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "step chao write");
}

TEST(the_chao_swims_in_water)
{
    struct vmu_screen *screen;

    setup();
    play_ticks = 1;
    player_0.flags = PLAYER_ON_LAND;
    record.speed.x = 1.0F;
    record.shadow.above_flags = WORLD_WATER;
    screen = chao(CHAO_GROUND);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_WATER);
    CHECK_STR(trace, "set:water write");
    /* standing in the water, the ground test comes first, so the Chao
     * turns back and forth between the two at each update */
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "set:ground write");
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_WATER);
    /* off the ground the air test comes first in the same way: the water
     * never shows two updates running */
    player_0.flags = 0;
    screen->mode = CHAO_AIR;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_WATER);
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_AIR);
    CHECK_STR(trace, "set:air write");
    player_0.flags = PLAYER_ON_LAND;
    /* water and anything else isn't water */
    record.shadow.above_flags = WORLD_WATER | 1;
    screen->mode = CHAO_GROUND;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    /* no record, no water */
    no_record = TRUE;
    record.shadow.above_flags = WORLD_WATER;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    /* in the air, the air comes first */
    no_record = FALSE;
    player_0.flags = 0;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_AIR);
}

TEST(a_hurt_player_hurts_the_chao_each_call)
{
    struct vmu_screen *screen;

    setup();
    player_0.flags = PLAYER_HURT | PLAYER_ON_LAND;
    screen = chao(CHAO_AIR);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_HURT);
    CHECK_INT(screen->wait, 100);
    CHECK_STR(trace, "set:hurt write");
    /* the hurt mode itself waits, and draws the chao unstepped */
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->wait, 99);
    CHECK_STR(trace, "chao write");
    screen->wait = 1;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "set:ground write");
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_HURT);
}

TEST(climbing_knuckles_climbs_once)
{
    struct vmu_screen *screen;

    setup();
    player_0.flags = PLAYER_ON_LAND;
    character = CHARACTER_KNUCKLES;
    activity = KNUCKLES_CLIMBING;
    screen_random_value = 0;
    screen = chao(CHAO_GROUND);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_CLIMB);
    CHECK_INT(screen->wait, 100);
    CHECK_STR(trace, "set:climb write");
    /* the climbing mode runs its wait */
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->wait, 99);
    CHECK_STR(trace, "step chao write");
    /* an odd roll climbs the other way */
    {
        Uint32 seed = 0;
        Uint32 odd;

        do {
            odd = ++seed;
        } while (!(next_roll(&odd) & 1));
        screen_random_value = seed;
    }
    screen->mode = CHAO_GROUND;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_STR(trace, "set:climb_2 write");
    /* another activity, or another character, doesn't */
    screen->mode = CHAO_AIR;
    activity = KNUCKLES_CLIMBING + 1;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    activity = KNUCKLES_CLIMBING;
    character = CHARACTER_SONIC;
    screen->mode = CHAO_AIR;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
}

TEST(a_guarding_player_on_the_ground_guards)
{
    struct vmu_screen *screen;
    Uint32 seed;
    int i;

    setup();
    play_ticks = 1;
    record.speed.x = 1.0F;
    player_0.flags = PLAYER_ON_LAND | PLAYER_GUARD;
    for (i = 0; i < 6; i++) {
        static const char *expected[3] = {"set:guard write",
                                          "set:guard_2 write",
                                          "set:guard_3 write"};

        screen_random_value = seed = (Uint32)i * 7777;
        screen = chao(CHAO_GROUND);
        screen_step(screen);
        CHECK_INT(screen->mode, CHAO_GUARD);
        CHECK_INT(screen->wait, 50);
        CHECK_STR(trace, expected[next_roll(&seed) % 3]);
    }
    /* the guard mode then runs its wait */
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->wait, 49);
    /* not in the air */
    player_0.flags = PLAYER_GUARD;
    screen->mode = CHAO_AIR;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_AIR);
}

TEST(a_near_task_brings_the_chao_near)
{
    struct vmu_screen *screen;

    setup();
    play_ticks = 1;
    record.speed.x = 1.0F;
    player_0.flags = PLAYER_ON_LAND;
    near_tasks[0].work = &toucher;
    near_tasks[0].distance = 900.0F;
    near_tasks[1].work = &toucher;
    near_tasks[1].distance = 899.0F;
    near_tasks[2].work = NULL;
    near_tasks[2].distance = 1.0F;
    screen = chao(CHAO_GROUND);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_NEAR);
    CHECK_INT(screen->wait, 59);
    CHECK_STR(trace, "set:near write");
    /* near already: the mode runs its wait */
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->wait, 58);
    CHECK_STR(trace, "step chao write");
    /* at exactly 30, or past the list's end, it isn't near */
    near_tasks[1].work = NULL;
    screen->mode = CHAO_GROUND;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "step chao write");
}

TEST(waiting_moods_go_back_to_the_ground)
{
    static const int modes[] = {CHAO_NO_PLAYER, CHAO_NOW_AND_THEN, CHAO_NEAR,
                                CHAO_GUARD, CHAO_CLIMB};
    struct vmu_screen *screen;
    int i;

    setup();
    for (i = 0; i < 5; i++) {
        screen = chao(modes[i]);
        screen->wait = 2;
        screen_step(screen);
        CHECK_INT(screen->mode, modes[i]);
        CHECK_STR(trace, "step chao write");
        trace[0] = '\0';
        screen_step(screen);
        CHECK_INT(screen->mode, CHAO_GROUND);
        CHECK_STR(trace, "set:ground write");
        /* they don't leave when play stops */
        screen->mode = (Sint8)modes[i];
        screen->wait = 5;
        vmu.game_mode = GAME_MODE_MENU;
        screen_step(screen);
        CHECK_INT(screen->mode, modes[i]);
    }
}

TEST(a_clear_and_a_game_over_show_then_start_over)
{
    struct vmu_screen *screen;

    setup();
    player_0.flags = PLAYER_ON_LAND;
    screen = chao(CHAO_GROUND);
    vmu.request = VMU_REQUEST_CLEAR;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_CLEAR);
    CHECK_INT(screen->wait, 480);
    CHECK_STR(trace, "set:clear write");
    vmu.request = 0;
    screen->wait = 2;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_STR(trace, "step chao write");
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    CHECK_STR(trace, "write");
    screen = chao(CHAO_AIR);
    vmu.request = VMU_REQUEST_GAME_OVER;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GAME_OVER);
    CHECK_INT(screen->wait, 300);
    CHECK_STR(trace, "set:game_over write");
    /* out of play it still runs out */
    vmu.game_mode = GAME_MODE_MENU;
    screen->wait = 1;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
}

TEST(a_request_wins_over_hurt_and_the_waits)
{
    static const int modes[] = {CHAO_HURT, CHAO_IDLE, CHAO_NEAR, CHAO_GUARD};
    struct vmu_screen *screen;
    int i;

    setup();
    player_0.flags = PLAYER_HURT;
    for (i = 0; i < 4; i++) {
        screen = chao(modes[i]);
        screen->wait = 1;
        vmu.request = VMU_REQUEST_GAME_OVER;
        screen_step(screen);
        CHECK_INT(screen->mode, CHAO_GAME_OVER);
    }
}

TEST(an_unknown_request_holds_the_mood)
{
    struct vmu_screen *screen;

    setup();
    player_0.flags = 0;
    screen = chao(CHAO_GROUND);
    vmu.request = 2;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "write");
    vmu.request = 9;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "write");
    screen = chao(CHAO_NEAR);
    screen->wait = 1;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_NEAR);
    CHECK_INT(screen->wait, 1);
}

TEST(a_still_player_idles_the_chao_after_600_updates)
{
    struct vmu_screen *screen;
    int i;

    setup();
    play_ticks = 1;
    player_0.flags = PLAYER_ON_LAND;
    record.speed.x = 0.1F;
    record.speed.y = 0.1F;
    screen = chao(CHAO_GROUND);
    screen->wait = 0;
    for (i = 1; i <= 600; i++) {
        screen_step(screen);
        CHECK_INT(screen->mode, CHAO_GROUND);
    }
    CHECK_INT(screen->wait, 600);
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_IDLE);
    CHECK_STR(trace, "set:idle write");
    /* with bit 4 of the play time, it sleeps */
    play_ticks = 0x11;
    screen->mode = CHAO_GROUND;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_STR(trace, "set:sleep write");
    /* idle, it stays until the player moves past 0.2 */
    record.speed.y = 0.2F;
    record.speed.x = 0.0F;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_IDLE);
    CHECK_STR(trace, "step chao write");
    record.speed.y = 0.3F;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
    CHECK_STR(trace, "set:ground write");
    /* no record keeps it idle */
    screen->mode = CHAO_IDLE;
    no_record = TRUE;
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_IDLE);
}

TEST(a_moving_player_keeps_the_chao_awake)
{
    struct vmu_screen *screen;

    setup();
    play_ticks = 1;
    player_0.flags = PLAYER_ON_LAND;
    record.speed.z = 0.2F;
    screen = chao(CHAO_GROUND);
    screen->wait = 500;
    screen->timer = 3;
    screen_step(screen);
    CHECK_INT(screen->wait, 0);
    CHECK_INT(screen->timer, 3);
    /* past 2 along x the animation hurries */
    record.speed.x = 2.5F;
    screen_step(screen);
    CHECK_INT(screen->timer, 7);
    record.speed.x = 2.0F;
    screen_step(screen);
    CHECK_INT(screen->timer, 7);
    /* with no record the wait stands */
    no_record = TRUE;
    screen->wait = 9;
    screen_step(screen);
    CHECK_INT(screen->wait, 9);
}

TEST(now_and_then_every_2048th_tick)
{
    struct vmu_screen *screen;

    setup();
    player_0.flags = PLAYER_ON_LAND;
    record.speed.x = 1.0F;
    play_ticks = 0x1800;
    screen = chao(CHAO_GROUND);
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_NOW_AND_THEN);
    CHECK_INT(screen->wait, 99);
    CHECK_STR(trace, "set:now_and_then write");
    play_ticks = 0x1801;
    screen->mode = CHAO_GROUND;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, CHAO_GROUND);
}

TEST(no_player_shows_the_game_over_in_action_stages)
{
    struct vmu_screen screen;

    /* chao_react's arm for no player, which in_play keeps from running */
    setup();
    memset(&screen, 0, sizeof screen);
    in_field();
    player_work[0] = NULL;
    screen.mode = CHAO_GROUND;
    CHECK(chao_react(&screen));
    CHECK_INT(screen.mode, SCREEN_START);
}

/* ---- the puzzle --------------------------------------------------------------- */

static void tiles(struct vmu_screen *screen, const char *cells, int blank)
{
    int i;

    for (i = 0; i < PUZZLE_CELLS; i++) {
        screen->tiles[i] = (Sint8)(cells[i] - '0');
    }
    screen->blank = (Sint8)blank;
}

static void check_tiles(struct vmu_screen *screen, const char *cells)
{
    char got[PUZZLE_CELLS + 1];
    int i;

    for (i = 0; i < PUZZLE_CELLS; i++) {
        got[i] = (char)('0' + screen->tiles[i]);
    }
    got[PUZZLE_CELLS] = '\0';
    CHECK_STR(got, cells);
}

TEST(find_the_blank)
{
    struct vmu_screen screen;

    tiles(&screen, "012345678", 4);
    CHECK_INT(puzzle_find_blank(&screen), 4);
    tiles(&screen, "812345670", 8);
    CHECK_INT(puzzle_find_blank(&screen), 0);
    tiles(&screen, "012345678", 9);
    CHECK_INT(puzzle_find_blank(&screen), PUZZLE_CELLS);
}

TEST(slides_along_a_column_or_a_row)
{
    struct vmu_screen screen;

    /* blank 8 in the corner: from the top of its column */
    tiles(&screen, "012345678", 8);
    CHECK(puzzle_slide(&screen, 2));
    check_tiles(&screen, "018342675");
    /* and back from the bottom */
    CHECK(puzzle_slide(&screen, 8));
    check_tiles(&screen, "012345678");
    /* along the row, from the left */
    CHECK(puzzle_slide(&screen, 6));
    check_tiles(&screen, "012345867");
    /* and back from the right */
    CHECK(puzzle_slide(&screen, 8));
    check_tiles(&screen, "012345678");
    /* one cell away */
    CHECK(puzzle_slide(&screen, 5));
    check_tiles(&screen, "012348675");
    /* the blank itself, and a cell off its lines, slide nothing */
    CHECK(!puzzle_slide(&screen, 5));
    CHECK(!puzzle_slide(&screen, 0));
    CHECK(!puzzle_slide(&screen, 7));
    check_tiles(&screen, "012348675");
}

TEST(solved_when_each_cell_holds_its_tile)
{
    struct vmu_screen screen;

    tiles(&screen, "012345678", 4);
    CHECK(puzzle_solved(&screen));
    tiles(&screen, "102345678", 4);
    CHECK(!puzzle_solved(&screen));
    tiles(&screen, "012345687", 4);
    CHECK(!puzzle_solved(&screen));
}

static Bool is_permutation(struct vmu_screen *screen)
{
    int seen = 0;
    int i;

    for (i = 0; i < PUZZLE_CELLS; i++) {
        if (screen->tiles[i] < 0 || screen->tiles[i] >= PUZZLE_CELLS) {
            return FALSE;
        }
        seen |= 1 << screen->tiles[i];
    }
    return seen == (1 << PUZZLE_CELLS) - 1;
}

TEST(a_shuffle_makes_one_slide_a_puzzle_turning_lines)
{
    struct vmu_screen screen;
    int seed;

    for (seed = 0; seed < 50; seed++) {
        int blank;
        int before;

        tiles(&screen, "012345678", seed % PUZZLE_CELLS);
        screen.puzzles = 1;
        screen.along_row = 0;
        screen_random_value = (Uint32)seed * 31;
        before = puzzle_find_blank(&screen);
        puzzle_shuffle(&screen);
        CHECK(is_permutation(&screen));
        CHECK_INT(screen.along_row, 1);
        blank = puzzle_find_blank(&screen);
        /* along_row 0 picks in the blank's column */
        CHECK_INT(blank % PUZZLE_SIDE, before % PUZZLE_SIDE);
        CHECK(blank != before);
        before = blank;
        puzzle_shuffle(&screen);
        CHECK_INT(screen.along_row, 0);
        blank = puzzle_find_blank(&screen);
        CHECK_INT(blank / PUZZLE_SIDE, before / PUZZLE_SIDE);
        CHECK(blank != before);
    }
    /* none for no puzzles */
    tiles(&screen, "012345678", 4);
    screen.puzzles = 0;
    screen.along_row = 0;
    puzzle_shuffle(&screen);
    check_tiles(&screen, "012345678");
    CHECK_INT(screen.along_row, 0);
    /* as many as the puzzles */
    screen.puzzles = 7;
    puzzle_shuffle(&screen);
    CHECK_INT(screen.along_row, 1);
    CHECK(is_permutation(&screen));
}

TEST(a_new_puzzle)
{
    struct vmu_screen screen;
    int seed;

    for (seed = 0; seed < 40; seed++) {
        memset(&screen, 0, sizeof screen);
        screen.anim = anim_air;
        screen.slides = 5;
        screen.puzzles = (Sint8)(seed % 4);
        screen_random_value = (Uint32)seed * 977;
        trace[0] = '\0';
        puzzle_new(&screen);
        CHECK_INT(screen.slides, 0);
        CHECK_INT(screen.puzzles, (seed % 4) + 1);
        CHECK(is_permutation(&screen));
        CHECK(!puzzle_solved(&screen));
        CHECK(screen.blank >= 0 && screen.blank < PUZZLE_CELLS);
        CHECK_INT(screen.cursor, puzzle_find_blank(&screen));
        CHECK(screen.anim != anim_air);
        CHECK_INT(screen.countdown, PUZZLE_WAIT);
        CHECK(strncmp(trace, "set:", 4) == 0);
    }
    /* the count stops at 50 */
    screen.puzzles = PUZZLES_MAX;
    puzzle_new(&screen);
    CHECK_INT(screen.puzzles, PUZZLES_MAX);
}

TEST(a_new_puzzle_avoids_the_middle_blank)
{
    struct vmu_screen screen;
    int blanks[PUZZLE_CELLS] = {0};
    int seed;

    for (seed = 0; seed < 300; seed++) {
        memset(&screen, 0, sizeof screen);
        screen_random_value = (Uint32)seed;
        puzzle_new(&screen);
        blanks[(int)screen.blank]++;
    }
    CHECK_INT(blanks[PUZZLE_CELLS / 2], 0);
    CHECK(blanks[0] > 0);
    CHECK(blanks[8] > 0);
}

TEST(the_cursor_moves_inside_the_grid)
{
    struct vmu_screen screen;

    memset(&screen, 0, sizeof screen);
    tiles(&screen, "012345678", 8);
    screen.cursor = 4;
    screen.pressed = PDD_DGT_KU;
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 1);
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 1);
    screen.pressed = PDD_DGT_KD;
    puzzle_input(&screen);
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 7);
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 7);
    screen.pressed = PDD_DGT_KR;
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 8);
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 8);
    screen.pressed = PDD_DGT_KL;
    puzzle_input(&screen);
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 6);
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 6);
    screen.cursor = 0;
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 0);
    screen.cursor = 3;
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 3);
    /* up and right at once */
    screen.cursor = 4;
    screen.pressed = PDD_DGT_KU | PDD_DGT_KR;
    puzzle_input(&screen);
    CHECK_INT(screen.cursor, 2);
}

TEST(a_slides_and_counts_and_the_play_keys_wind_the_wait)
{
    struct vmu_screen screen;
    static const Uint32 play[] = {PDD_DGT_KR, PDD_DGT_KL, PDD_DGT_KD,
                                  PDD_DGT_KU, PDD_DGT_TA};
    int i;

    memset(&screen, 0, sizeof screen);
    tiles(&screen, "012345678", 8);
    screen.cursor = 7;
    screen.pressed = PDD_DGT_TA;
    puzzle_input(&screen);
    check_tiles(&screen, "012345687");
    CHECK_INT(screen.slides, 1);
    CHECK_INT(screen.countdown, PUZZLE_WAIT);
    /* on the blank itself, nothing slides or counts */
    screen.cursor = 7;
    tiles(&screen, "012345687", 8);
    puzzle_input(&screen);
    CHECK_INT(screen.slides, 1);
    /* the count stops at 99 */
    screen.slides = SLIDES_MAX;
    screen.cursor = 6;
    puzzle_input(&screen);
    CHECK_INT(screen.slides, SLIDES_MAX);
    for (i = 0; i < 5; i++) {
        screen.countdown = 3;
        screen.pressed = play[i];
        puzzle_input(&screen);
        CHECK_INT(screen.countdown, PUZZLE_WAIT);
    }
    screen.countdown = 3;
    screen.pressed = PDD_DGT_TB | PDD_DGT_ST | PDD_DGT_TX;
    puzzle_input(&screen);
    CHECK_INT(screen.countdown, 3);
}

TEST(the_title_waits_for_a_button)
{
    struct vmu_screen *screen;

    setup();
    screen = at(2, PUZZLE_TITLE, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_TITLE_WAIT);
    CHECK_INT(screen->countdown, PUZZLE_WAIT);
    CHECK_STR(trace, "clear set:puzzle_title write");
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->countdown, PUZZLE_WAIT - 1);
    CHECK_STR(trace, "picture write");
    screen->pressed = PDD_DGT_TB;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    /* it runs out */
    screen->mode = PUZZLE_TITLE_WAIT;
    screen->pressed = 0;
    screen->countdown = 1;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
}

TEST(a_or_start_begin_the_round)
{
    static const Uint32 go[] = {PDD_DGT_TA, PDD_DGT_ST};
    struct vmu_screen *screen;
    int i;

    setup();
    for (i = 0; i < 2; i++) {
        screen = at(3, PUZZLE_TITLE_WAIT, FALSE);
        screen->puzzles = 9;
        screen->countdown = 1;
        screen->pressed = go[i] | PDD_DGT_TB;
        play_ticks = 1234 + i;
        screen_step(screen);
        CHECK_INT(screen->mode, PUZZLE_NEW);
        CHECK_INT(screen->puzzles, 0);
        CHECK_INT(screen_random_value, 1234 + i);
        CHECK_INT(screen->countdown, 1);
        CHECK_STR(trace, "picture clear write");
    }
    trace[0] = '\0';
    screen->pressed = 0;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_PLAY);
    CHECK_INT(screen->puzzles, 1);
}

TEST(play_draws_and_counts_until_solved)
{
    struct vmu_screen *screen;

    setup();
    screen = at(2, PUZZLE_PLAY, FALSE);
    tiles(screen, "012345687", 8);
    screen->cursor = 7;
    screen->countdown = 10;
    screen->blink = 0;
    screen->pressed = 0;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_PLAY);
    CHECK_INT(screen->blink, 1);
    CHECK_INT(screen->countdown, 9);
    CHECK_STR(trace, "step chao puzzle tally write");
    screen->cursor = 8;
    screen->pressed = PDD_DGT_TA;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_SOLVED);
    CHECK_INT(screen->blink, 1);
    CHECK_INT(screen->countdown, PUZZLE_WAIT);
}

TEST(play_runs_out)
{
    struct vmu_screen *screen;

    setup();
    screen = at(2, PUZZLE_PLAY, FALSE);
    tiles(screen, "012345687", 8);
    screen->countdown = 1;
    screen->pressed = 0;
    screen->blink = 4;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    CHECK_INT(screen->blink, 4);
}

TEST(b_gives_the_puzzle_up)
{
    struct vmu_screen *screen;
    int i;

    setup();
    screen = at(2, PUZZLE_PLAY, FALSE);
    screen->puzzles = 5;
    screen->blink = 9;
    screen->wait = 9;
    screen->pressed = PDD_DGT_TB | PDD_DGT_TA;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_FADE);
    CHECK_INT(screen->puzzles, 4);
    CHECK_INT(screen->blink, 0);
    CHECK_INT(screen->wait, 0);
    CHECK_STR(trace, "write");
    /* a give-up fades to a new puzzle with no reward */
    for (i = 0; i < FADE_UPDATES - 1; i++) {
        screen_step(screen);
        CHECK_INT(screen->mode, PUZZLE_FADE);
    }
    trace[0] = '\0';
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_NEW);
    CHECK_STR(trace, "clear chao pixelate(3,3) write");
}

TEST(solved_waits_for_a_button_then_fades)
{
    struct vmu_screen *screen;

    setup();
    screen = at(2, PUZZLE_SOLVED, FALSE);
    screen->blink = 5;
    screen->pressed = PDD_DGT_TB;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_SOLVED);
    CHECK_INT(screen->blink, 0);
    CHECK_STR(trace, "clear step chao tally write");
    screen->pressed = PDD_DGT_ST;
    screen->wait = 7;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_FADE);
    CHECK_INT(screen->wait, 0);
    CHECK_INT(screen->blink, 1);
    trace[0] = '\0';
    screen->pressed = 0;
    screen_step(screen);
    CHECK_STR(trace, "clear chao pixelate(0,0) write");
    CHECK_INT(screen->wait, 1);
    screen->wait = 47;
    trace[0] = '\0';
    screen_step(screen);
    CHECK_STR(trace, "clear chao pixelate(2,2) write");
}

TEST(every_fifth_solved_puzzle_earns_a_reward)
{
    static const char *rewards[3] = {"set:good", "set:wao", "set:thank_you"};
    struct vmu_screen *screen;
    int i;

    setup();
    for (i = 1; i <= 15; i++) {
        screen = at(2, PUZZLE_FADE, FALSE);
        screen->puzzles = (Sint8)i;
        screen->blink = 1;
        screen->wait = FADE_UPDATES - 1;
        screen->countdown = 5;
        screen_step(screen);
        if (i % 5 == 0) {
            char expected[64];

            CHECK_INT(screen->mode, PUZZLE_REWARD);
            CHECK_INT(screen->countdown, PUZZLE_WAIT);
            snprintf(expected, sizeof expected,
                     "clear chao pixelate(3,3) %s write", rewards[(i / 5) - 1]);
            CHECK_STR(trace, expected);
        } else {
            CHECK_INT(screen->mode, PUZZLE_NEW);
            CHECK_INT(screen->countdown, 5);
        }
    }
}

TEST(the_last_reward_ends_the_round)
{
    struct vmu_screen *screen;

    setup();
    screen = at(2, PUZZLE_REWARD, FALSE);
    screen->puzzles = 10;
    screen->countdown = 5;
    screen->pressed = 0;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_REWARD);
    CHECK_INT(screen->countdown, 4);
    CHECK_STR(trace, "picture write");
    screen->pressed = PDD_DGT_TA;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_NEW);
    screen->mode = PUZZLE_REWARD;
    screen->puzzles = REWARD_LAST;
    screen->pressed = PDD_DGT_ST;
    screen_step(screen);
    CHECK_INT(screen->mode, PUZZLE_TITLE);
    screen->mode = PUZZLE_REWARD;
    screen->pressed = 0;
    screen->countdown = 1;
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
}

TEST(a_whole_round_through_the_screens_own_updates)
{
    struct vmu_screen *screen;
    int i;

    setup();
    vmu.game_mode = GAME_MODE_MENU;
    screen = &vmu.screens[3];
    /* start clears on d's update, and then start pressed opens the
     * puzzle */
    for (i = 0; i < 4; i++) {
        vmu_frame_update(GAME_MODE_MENU);
    }
    CHECK_INT(screen->mode, SCREEN_CHOOSE);
    pads[3].on = PDD_DGT_ST;
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(screen->mode, PUZZLE_TITLE);
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(screen->mode, PUZZLE_TITLE_WAIT);
    /* start is still held: no new press */
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(screen->mode, PUZZLE_TITLE_WAIT);
    pads[3].on = 0;
    vmu_frame_update(GAME_MODE_MENU);
    pads[3].on = PDD_DGT_TA;
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(screen->mode, PUZZLE_NEW);
    vmu_frame_update(GAME_MODE_MENU);
    CHECK_INT(screen->mode, PUZZLE_PLAY);
    CHECK_INT(screen->puzzles, 1);
}

/* ---- the garden ----------------------------------------------------------------- */

TEST(the_garden_chao_starts_below_the_screen)
{
    struct vmu_screen *screen;
    Uint32 seed = 99;
    Uint16 roll;

    setup();
    in_a_garden();
    screen_random_value = 99;
    roll = next_roll(&seed);
    screen = at(0, GARDEN_START, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, GARDEN);
    CHECK_STR(trace, "clear set:garden write");
    CHECK_INT(screen->look_wait, 60);
    CHECK_INT(screen->roam_wait, 600);
    CHECK_INT(screen->pos.x, (roll & 0x1c) - 16);
    CHECK_INT(screen->pos.y, VMU_HEIGHT);
    CHECK_INT(screen->target.x, screen->pos.x);
    CHECK_INT(screen->target.y, VMU_HEIGHT);
}

TEST(the_garden_chao_leaves_the_garden)
{
    struct vmu_screen *screen;

    setup();
    in_field();
    screen = at(0, GARDEN_START, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
    CHECK_STR(trace, "write");
    screen = at(0, GARDEN, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, SCREEN_START);
}

TEST(the_garden_chao_draws_on_its_own_update)
{
    struct vmu_screen *screen;

    setup();
    in_a_garden();
    screen = at(0, GARDEN, FALSE);
    screen->look_wait = 100;
    screen->roam_wait = 100;
    screen->pos.x = 3;
    screen->pos.y = 4;
    screen->target = screen->pos;
    screen_step(screen);
    CHECK_STR(trace, "write");
    CHECK_INT(screen->look_wait, 99);
    CHECK_INT(screen->roam_wait, 99);
    screen = at(0, GARDEN, TRUE);
    screen_step(screen);
    CHECK_STR(trace, "step picture shift(3,4) write");
}

TEST(the_garden_chao_walks_two_toward_its_target)
{
    struct vmu_screen screen;

    memset(&screen, 0, sizeof screen);
    screen.port = 0;
    vmu.updates = 0;
    screen.roam_wait = 100;
    screen.pos.x = 0;
    screen.pos.y = 0;
    screen.target.x = 5;
    screen.target.y = -3;
    garden_roam(&screen);
    CHECK_INT(screen.pos.x, 2);
    CHECK_INT(screen.pos.y, -2);
    garden_roam(&screen);
    garden_roam(&screen);
    CHECK_INT(screen.pos.x, 6);
    CHECK_INT(screen.pos.y, -2);
    garden_roam(&screen);
    CHECK_INT(screen.pos.x, 4);
    garden_roam(&screen);
    CHECK_INT(screen.pos.x, 6);
    /* not on its update, it stands */
    vmu.updates = 1;
    garden_roam(&screen);
    CHECK_INT(screen.pos.x, 6);
}

TEST(the_garden_chao_picks_where_to_roam)
{
    struct vmu_screen screen;
    int seed;
    int ups = 0;
    int acrosses = 0;

    for (seed = 0; seed < 200; seed++) {
        Uint32 next = (Uint32)seed * 4099;
        Uint16 roll;

        memset(&screen, 0, sizeof screen);
        screen.port = 1;
        vmu.updates = 0;
        screen.roam_wait = 1;
        screen.target.x = 99;
        screen.target.y = 99;
        screen_random_value = next;
        roll = next_roll(&next);
        garden_roam(&screen);
        if (roll & 64) {
            static const int ys[8] = {0, 4, 16, 16, VMU_HEIGHT, VMU_HEIGHT,
                                      VMU_HEIGHT, VMU_HEIGHT};

            CHECK_INT(screen.target.x, 99);
            CHECK_INT(screen.target.y, ys[roll & 7]);
            CHECK_INT(screen.roam_wait,
                      (roll & 63) + 120 + ((roll & 7) >= 4 ? 45 : 0));
            ups++;
        } else {
            CHECK_INT(screen.target.x, (roll & 0x1c) - 16);
            CHECK_INT(screen.target.y, 99);
            CHECK_INT(screen.roam_wait, (roll & 63) + 120);
            acrosses++;
        }
    }
    CHECK(ups > 0 && acrosses > 0);
    /* not until the wait runs out */
    screen.roam_wait = 2;
    screen.target.x = 7;
    garden_roam(&screen);
    CHECK_INT(screen.roam_wait, 1);
    CHECK_INT(screen.target.x, 7);
}

TEST(the_garden_chao_looks_about)
{
    struct vmu_screen screen;
    int seed;

    for (seed = 0; seed < 100; seed++) {
        static const char *looks[8] = {
            "set:garden_blink", "set:garden_blink", "set:garden_blink",
            "set:garden_left",  "set:garden_right", "set:garden",
            "set:garden",       "set:garden"};
        Uint32 next = (Uint32)seed * 131;
        Uint16 roll;

        memset(&screen, 0, sizeof screen);
        screen.look_wait = 1;
        screen_random_value = next;
        roll = next_roll(&next);
        trace[0] = '\0';
        garden_look(&screen);
        CHECK_STR(trace, looks[roll & 7]);
        CHECK_INT(screen.look_wait,
                  ((roll & 7) < 5 ? (roll & 63) : (roll & 15)) + 60);
    }
    screen.look_wait = 2;
    trace[0] = '\0';
    garden_look(&screen);
    CHECK_STR(trace, "");
    CHECK_INT(screen.look_wait, 1);
}

TEST(an_unknown_mode_only_writes)
{
    struct vmu_screen *screen;

    setup();
    screen = at(1, 40, FALSE);
    screen_step(screen);
    CHECK_INT(screen->mode, 40);
    CHECK_STR(trace, "write");
}
