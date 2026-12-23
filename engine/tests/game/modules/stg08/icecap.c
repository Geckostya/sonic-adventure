/* modules/stg08/icecap.c: the stage's acts and the ways between them, the
 * board run's opening and view, the breath, and each act's sky and fog */
#include "check.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <ninja.h>

/* the kit's own fog and light calls, which would reach the hardware */
static void fog_color(Uint32 color);
static void fog_table(NJS_FOG_TABLE fog);
static void fog_generate(NJS_FOG_TABLE fog, Float n, Float f);
static void fog_on(void);
static void fog_off(void);
static void light_power(NJS_LIGHT *light, Float spc, Float dif, Float amb);
static void light_color(NJS_LIGHT *light, Float r, Float g, Float b);
static void light_way(NJS_LIGHT *light, Float x, Float y, Float z);
static void depth_queue(Float dnear, Float dfar);
#define njSetFogColor fog_color
#define njSetFogTable fog_table
#define njGenerateFogTable3 fog_generate
#define njFogEnable fog_on
#define njFogDisable fog_off
#define njSetLightIntensity light_power
#define njSetLightColor light_color
#define njSetLightDirection light_way
#define njSetDepthQueue depth_queue
#include "stg08/icecap.c"

#define CHILD_FLAGS (flags & TASK_WORK)
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define STAGE CHILD(0)
#define CHECK_TOLD(text)                                                       \
    do {                                                                       \
        CHECK_STR(told, text);                                                 \
        told[0] = 0;                                                           \
    } while (0)

static NJS_MATRIX stack[16];
static struct task_work hero, second, camera;
static struct event_work hero_event;
static struct player records_of[2];
static struct player *present[2];
static char told[1024];
static int act, character, stage;
static Angle view_now;
static int breaths, boards, shakes, lights, saves;
static Float fog_near, fog_far, ambient;
static Bool fogged;
static NJS_POINT3 trees[8];
static int tree_count;

static void tell(const char *format, ...)
{
    size_t length = strlen(told);
    va_list list;

    va_start(list, format);
    vsnprintf(told + length, sizeof told - length, format, list);
    va_end(list);
}

/* ---- what the stage asks ------------------------------------------------- */

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(STAGE_ACT(stage, 0) | act);
}

void stage_change_act(Sint16 by)
{
    tell("stage %d;", by);
}

void world_change_act(Sint16 by)
{
    tell("world %d;", by);
}

void placement_change_act(Sint16 change)
{
    tell("things %d;", change);
}

void camera_change_act(Sint16 by)
{
    tell("camera %d;", by);
}

void stream_destroy(void)
{
    tell("silence;");
}

void stream_reset(void)
{
    tell("reset;");
}

void stream_request_music(int music)
{
    tell("music %d;", music - MUSIC_ICECAP1 + 1);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    tell("hold %d;", se);
    return 0;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    tell("sound %d;", se);
    return 0;
}

int loader_must_read_prs(char *name, void *dest)
{
    CHECK_PTR(dest, name[0] == 's' ? SONIC_BOARD_AREA : TAILS_BOARD_AREA);
    boards++;
    return 0;
}

void lens_create(NJS_POINT3 *pos)
{
    CHECK_FLOAT(pos->x, 0.0F);
    CHECK_FLOAT(pos->y, 10000.0F);
    CHECK_FLOAT(pos->z, 0.0F);
    tell("lens;");
}

void snow_slide_release(void)
{
    tell("slides;");
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 5);
    CHECK_INT(freq, 15);
    CHECK_INT(time, 0);
    shakes++;
}

void pad_disable_player(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("pad off;");
}

void pad_enable_player(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("pad on;");
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_INT(type, CAMERA_LOOK_AT);
    if (step == camera_step_board) {
        CHECK_INT(adjust, CAMERA_ADJUST_THREE1);
        tell("board camera;");
    } else {
        CHECK(step == camera_step_fixed);
        CHECK_INT(adjust, CAMERA_ADJUST_NORMAL);
        tell("fixed camera;");
    }
}

void camera_restore(void)
{
    tell("free camera;");
}

Angle camera_get_perspective(void)
{
    return view_now;
}

void camera_set_perspective(Angle ang)
{
    view_now = ang;
}

/* ---- what it asks of the players ----------------------------------------- */

struct player *player_get(Uint8 player)
{
    CHECK(player < 2);
    return present[player];
}

void player_clear_speed(struct task_motion *motion, struct player *record)
{
    CHECK_PTR(motion, player_motion[0]);
    CHECK_PTR(record, &records_of[0]);
    tell("halt;");
}

void player_event_run(Uint8 player, Float x, Float z)
{
    CHECK_INT(player, 0);
    tell("run %.2f %.2f;", (double)x, (double)z);
}

void player_event_stop(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("stop;");
}

void player_event_end(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("event end;");
}

void player_set_heading(Sint8 player, Angle ang)
{
    CHECK_INT(player, 0);
    tell("head %x;", (unsigned)ang);
}

void player_look_at_point(Uint8 player, NJS_POINT3 *pos, Uint32 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT((int)steps, 240);
    tell("look %g %g %g;", (double)pos->x, (double)pos->y, (double)pos->z);
}

void player_mouth_set_script(Sint8 player, int script)
{
    CHECK_INT(player, 0);
    tell("mouth %d;", script);
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(ang[0] | ang[2], 0);
    CHECK_INT(ang[1], 0xb200);
    CHECK_INT(steps, 60);
    tell("fly %.1f %.1f %.1f;", (double)speed->x, (double)speed->y,
         (double)speed->z);
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    if (mode == PLAYER_MODE_BOARD) {
        tell("on board;");
    } else {
        CHECK_INT(mode, PLAYER_MODE_RESET);
        tell("off board;");
    }
}

void player_fall(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("fall;");
}

/* a player turned a quarter, so what was ahead lies along z */
void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    Float x = vector->x;

    CHECK(work == &hero || work == &second);
    vector->x = -vector->z;
    vector->z = x;
}

void snow_create_from(struct dust_params *params)
{
    CHECK_PTR(params, &icecap_breath);
    breaths++;
}

/* ---- the sky's asks ------------------------------------------------------ */

static void fog_color(Uint32 color)
{
    tell("fog %x;", (unsigned)color);
}

static void fog_table(NJS_FOG_TABLE fog)
{
    CHECK_PTR(fog, icecap_fog_table);
}

static void fog_generate(NJS_FOG_TABLE fog, Float n, Float f)
{
    CHECK_PTR(fog, icecap_fog_table);
    fog_near = n;
    fog_far = f;
}

static void fog_on(void)
{
    fogged = TRUE;
}

static void fog_off(void)
{
    fogged = FALSE;
}

static void light_power(NJS_LIGHT *light, Float spc, Float dif, Float amb)
{
    CHECK_PTR(light, &dir_light);
    CHECK_FLOAT(spc, 1.0F);
    CHECK_FLOAT(dif, 1.0F);
    ambient = amb;
}

static void light_color(NJS_LIGHT *light, Float r, Float g, Float b)
{
    CHECK_PTR(light, &dir_light);
    tell("light %.2f %.2f %.2f;", (double)r, (double)g, (double)b);
}

static void light_way(NJS_LIGHT *light, Float x, Float y, Float z)
{
    CHECK_PTR(light, &dir_light);
    CHECK_FLOAT(z, 0.0F);
    CHECK_FLOAT(x - y, 1.0F);
}

static void depth_queue(Float dnear, Float dfar)
{
    CHECK_FLOAT(dnear, -1700.0F);
    CHECK_FLOAT(dfar, -1900.0F);
    tell("depth;");
}

struct task *light_create(struct task *parent, NJS_LIGHT *light,
                          struct light_spec *spec)
{
    CHECK_PTR(parent, &children[0].task);
    CHECK_PTR(light, &icecap_sky_light);
    CHECK_PTR(spec, &icecap_light_spec);
    lights++;
    return NULL;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    tell("children;");
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    tell("back %x %x %x;", (unsigned)col1, (unsigned)col2, (unsigned)col3);
}

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    tell("clip %g;", (double)f);
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK_STR(name, "bg_icecap");
    CHECK_PTR(texlist, &icecap_sky_texlist);
    tell("textures;");
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, tree_count == 0   ? &icecap_sky_object_0
                      : tree_count == 1 ? &icecap_sky_object_1
                                        : &icecap_sky_object_2);
    CHECK(!fogged);
    trees[tree_count++] = placed(1.0F, 0.0F, 0.0F);
}

/* ---- the setting --------------------------------------------------------- */

static void set_scene(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&second, 0, sizeof second);
    memset(&camera, 0, sizeof camera);
    memset(&hero_event, 0, sizeof hero_event);
    memset(records_of, 0, sizeof records_of);
    hero.event = &hero_event;
    player_work[0] = &hero;
    player_work[1] = &second;
    present[0] = &records_of[0];
    present[1] = NULL;
    camera_work = &camera;
    camera.pos.x = 100.0F;
    told[0] = 0;
    stage = STAGE_ICECAP;
    act = 0;
    character = CHARACTER_SONIC;
    view_now = 0;
    breaths = boards = shakes = lights = saves = tree_count = 0;
    fog_near = fog_far = ambient = 0.0F;
    fogged = FALSE;
    fishing_flags = 0;
    frame_redrawing = 0;
}

static void begin(int mode)
{
    set_scene();
    task_create(TASK_WORK, 0, icecap_step);
    STAGE->mode = (Sint8)mode;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static int made_with(void (*step)(struct task *task))
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.step == step) {
            return i;
        }
    }
    return 0;
}

/* ---- the acts' starts ---------------------------------------------------- */

TEST(each_act_starts_its_own_mode_music_and_sound)
{
    static const struct {
        int mode, music;
        const char *told;
    } acts[] = {
        {ICECAP_ACT0, MUSIC_ICECAP1, "hold 973;"},
        {ICECAP_ACT1, MUSIC_ICECAP2, "reset;hold 971;"},
        {ICECAP_ACT2, MUSIC_ICECAP3, "lens;board camera;reset;hold 973;"},
        {ICECAP_ACT3, MUSIC_ICECAP2, "hold 971;"}};
    int i, j, music;

    for (i = 0; i < 4; i++) {
        begin(ICECAP_START);
        act = i;
        run(1);
        CHECK_INT(STAGE->mode, acts[i].mode);
        CHECK_TOLD(acts[i].told);
        CHECK(made_with(icecap_breath_step) != 0);
        CHECK_INT(boards, 2);
        music = made_with(icecap_music_wait_step);
        CHECK(music != 0);
        for (j = 0; j < 9; j++) {
            STEP_CHILD(music);
        }
        CHECK_TOLD("");
        STEP_CHILD(music);
        CHECK_STR(told, acts[i].music == MUSIC_ICECAP1   ? "reset;music 1;"
                        : acts[i].music == MUSIC_ICECAP2 ? "reset;music 2;"
                                                         : "reset;music 3;");
    }
}

TEST(only_sonic_and_tails_have_boards)
{
    static const int loads[] = {CHARACTER_SONIC, CHARACTER_TAILS, CHARACTER_BIG,
                                CHARACTER_KNUCKLES};
    int i;

    for (i = 0; i < 4; i++) {
        begin(ICECAP_START);
        character = loads[i];
        act = 1;
        run(1);
        CHECK_INT(boards, i < 2 ? 2 : 0);
        /* Big has no way on to act 2 */
        CHECK_INT(made_with(icecap_act12_join_step) != 0,
                  loads[i] != CHARACTER_BIG);
    }
    begin(ICECAP_START);
    act = 1;
    run(1);
    i = made_with(icecap_act12_join_step);
    CHECK_AT(CHILD(i)->pos, 1075.0F, 336.0F, 336.0F);
}

TEST(act_2_starts_on_the_board)
{
    int i;

    begin(ICECAP_START);
    act = 2;
    run(1);
    CHECK_INT(view_now, VIEW_NARROW);
    CHECK(made_with(icecap_gate_combo_step) != 0);
    CHECK(made_with(snow_slide_step) != 0);
    CHECK_AT(CHILD(made_with(icecap_act23_join_step))->pos, 410.0F, 365.0F,
             -105.0F);
    told[0] = 0;
    i = made_with(icecap_slide_release_step);
    CHECK(i != 0);
    STEP_CHILD(i);
    CHECK_INT(killed, 1);
    CHECK_TOLD("");
    children[i].task.destructor(&children[i].task);
    CHECK_TOLD("slides;");
}

TEST(the_board_comes_with_its_rider)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin(ICECAP_START);
        character = i == 0   ? CHARACTER_SONIC
                    : i == 1 ? CHARACTER_TAILS
                             : CHARACTER_BIG;
        act = 2;
        run(1);
        told[0] = 0;
        STEP_CHILD(made_with(icecap_board_start_step));
        CHECK_TOLD("on board;");
        CHECK_INT(made_with(sonic_board_start) != 0, i == 0);
        CHECK_INT(made_with(tails_board_start) != 0, i == 1);
        CHECK_INT(killed, 1);
    }
}

TEST(a_wait_ends_one_step_past_its_count)
{
    int i, wait;

    begin(ICECAP_START);
    run(1);
    wait = made_with(icecap_wait_step);
    for (i = 0; i < 10; i++) {
        CHECK_INT(CHILD(wait)->timer, 10 - i);
        STEP_CHILD(wait);
    }
    CHECK_INT(CHILD(wait)->timer, 0);
}

/* ---- the ways on --------------------------------------------------------- */

TEST(act_0_ends_at_its_exit)
{
    begin(ICECAP_ACT0);
    hero.pos.x = 1082.0F;
    hero.pos.y = 336.0F;
    hero.pos.z = 391.5F;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_ACT0);
    CHECK_TOLD("");
    hero.pos.z = 390.5F;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_ACT1);
    CHECK_TOLD("silence;world 1;things 1;camera 1;stage 1;reset;music 2;"
               "hold 971;");
}

TEST(he_falls_out_of_act_0)
{
    begin(ICECAP_ACT0);
    hero.pos.y = -475.0F;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_ACT0);
    hero.pos.y = -475.5F;
    records_of[0].effects = PLAYER_FALLING;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_ACT0);
    records_of[0].effects = 0;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_FALLEN);
    CHECK_TOLD("fall;");
    run(3);
    CHECK_TOLD("");
}

TEST(act_1_ends_at_the_board)
{
    begin(ICECAP_ACT1);
    hero.pos.x = 481.0F;
    hero.pos.y = 366.0F;
    hero.pos.z = -161.5F;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_ACT1);
    hero.pos.z = -162.5F;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_BOARD_WAIT);
    CHECK_TOLD("silence;world 1;things 1;camera 1;stage 1;hold 973;reset;");
    CHECK(children[1].task.step == sonic_board_start);
    CHECK_AT(CHILD(1)->pos, 16.44F, 267.85F, -79.45F);
    CHECK_INT(CHILD(1)->flags, BOARD_STILL);
}

/* ---- the board run's opening --------------------------------------------- */

TEST(the_opening_walks_him_to_the_board)
{
    int i;

    begin(ICECAP_BOARD_WAIT);
    run(5);
    CHECK_INT(STAGE->mode, ICECAP_BOARD_WAIT);
    STAGE->flags = ICECAP_BOARD_TAKEN;
    run(1);
    CHECK_INT(STAGE->flags, 0);
    CHECK_TOLD("pad off;halt;");
    run(1);
    CHECK_TOLD("run 81.37 -66.29;lens;");
    CHECK_INT(made, 3);
    CHECK_INT(shakes, 0);
    run(3);
    CHECK_INT(STAGE->mode, ICECAP_BOARD_STOP);
    CHECK_INT(shakes, 3);
    hero_event.action = EVENT_ACTION_DONE;
    run(1);
    CHECK_TOLD("head 3000;stop;");
    hero_event.action = 0;
    hero.pos.y = 260.0F;
    run(29);
    CHECK_TOLD("");
    run(1);
    CHECK_TOLD("look 343 663 38;fixed camera;");
    CHECK_FLOAT(camera_override_view.target.y, 267.5F);
    CHECK_FLOAT(camera_override_view.pos.y, 385.0F);
    run(9);
    CHECK_TOLD("");
    run(1);
    CHECK_TOLD("mouth 8;sound 1122;music 3;");
    run(39);
    CHECK_FLOAT(camera_override_view.pos.y, 385.0F);
    run(1);
    CHECK_FLOAT(camera_override_view.pos.y, 402.0F);
    CHECK_FLOAT(camera_override_view.target.x, 371.0F);
    run(100);
    CHECK_INT(STAGE->mode, ICECAP_BOARD_LOOK);
    CHECK_TOLD("");
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_BOARD_GO);
    CHECK_TOLD("run 15.75 -79.57;free camera;fixed camera;slides;");
    CHECK_INT(view_now, VIEW_NARROW);
    CHECK_FLOAT(camera_override_view.pos.z, -104.0F);
    for (i = 0; i < 4; i++) {
        run(1);
        CHECK_INT(STAGE->mode, ICECAP_BOARD_GO);
    }
    hero_event.action = EVENT_ACTION_DONE;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_ACT2);
    CHECK_TOLD("event end;pad on;on board;board camera;");
    CHECK_INT(shakes, 3 + 1 + 181 + 5);
}

/* ---- the board run ------------------------------------------------------- */

TEST(his_speed_widens_the_view)
{
    static const struct {
        Float speed;
        int view;
    } views[] = {{0.0F, 0x31c7},
                 {BOARD_FAST / 4.0F, 0x31c7 + 2730},
                 {BOARD_FAST, 0x31c7 + 5461},
                 {20.0F, 0x31c7 + 5461}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(ICECAP_ACT2);
        view_now = VIEW_NARROW;
        records_of[0].speed.x = views[i].speed;
        run(1);
        CHECK(view_now <= VIEW_NARROW + VIEW_TURN);
        run(12);
        CHECK_NEAR((Float)view_now, (Float)views[i].view, 1.0F);
    }
}

TEST(the_jump_sends_him_flying)
{
    struct icecap_boost boost = {0};
    int i;

    begin(ICECAP_ACT2);
    hero.pos.x = 132.0F;
    hero.pos.y = 375.0F;
    hero.pos.z = -12.5F;
    run(1);
    CHECK_TOLD(""); /* in the air */
    hero.flags = PLAYER_ON_LAND;
    hero.pos.z = -11.5F;
    run(1);
    CHECK_TOLD(""); /* too far */
    hero.pos.z = -12.5F;
    run(1);
    CHECK_TOLD("fly 4.0 0.4 0.0;");
    CHECK_INT(made, 2);
    children[1].task.extra = &boost;
    records_of[0].speed.x = 1.0F;
    STEP_CHILD(1);
    CHECK_FLOAT(records_of[0].speed.x, 4.0F);
    present[1] = &records_of[1];
    records_of[0].speed.x = 6.0F;
    STEP_CHILD(1);
    CHECK_FLOAT(records_of[0].speed.x, 6.0F);
    CHECK_FLOAT(records_of[1].speed.x, 4.0F);
    records_of[1].speed.x = 5.0F;
    for (i = 2; i < 101; i++) {
        STEP_CHILD(1);
    }
    CHECK_FLOAT(records_of[1].speed.x, 5.0F);
    CHECK_INT(killed, 0);
    STEP_CHILD(1);
    CHECK_INT(killed, 1);
}

TEST(the_run_ends_at_its_foot)
{
    begin(ICECAP_ACT2);
    hero.pos.x = -3798.0F;
    hero.pos.y = -23289.0F;
    hero.pos.z = -5325.0F;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_ACT2);
    hero.pos.z = -5326.0F;
    run(1);
    CHECK_INT(STAGE->mode, ICECAP_END);
    CHECK_TOLD("off board;free camera;");
    run(3);
    CHECK_TOLD("");
}

/* ---- act 3's land -------------------------------------------------------- */

TEST(act_3_shows_the_land_near_him)
{
    static const struct {
        Float x, y;
        int blocks;
    } spots[] = {{1665.0F, 211.0F, 0x62}, {1666.0F, 211.0F, 0x78},
                 {1665.0F, 210.0F, 0x06}, {1666.0F, 210.0F, 0x18},
                 {1665.0F, 0.0F, 0x06},   {1666.0F, 0.0F, 0x18},
                 {1611.0F, -1.0F, 0x06},  {1612.0F, -1.0F, 0x1c}};
    static struct land_entry entries[4];
    int i, j;

    for (i = 0; i < 16; i++) {
        struct task_work *center = i < 8 ? &hero : &camera;

        begin(ICECAP_ACT3);
        memset(entries, 0, sizeof entries);
        entries[0].blocks = 0x02;
        entries[1].blocks = 0x10;
        entries[2].blocks = 0x40;
        entries[2].flags = WORLD_SOLID;
        entries[3].blocks = 0x02; /* a huge one */
        for (j = 0; j < 3; j++) {
            entries[j].flags |= 0x20000000 | 0x100;
        }
        icecap_act3_land.entries = entries;
        icecap_act3_land.count = 4;
        fishing_flags = i < 8 ? 0 : FISHING_CAMERA;
        hero.pos.x = camera.pos.x = -5000.0F;
        hero.pos.y = camera.pos.y = 1000.0F;
        center->pos.x = spots[i % 8].x;
        center->pos.y = spots[i % 8].y;
        run(1);
        CHECK_INT(world_land_blocks, spots[i % 8].blocks);
        for (j = 0; j < 3; j++) {
            CHECK_INT(entries[j].flags,
                      0x20000100 | ((entries[j].blocks & spots[i % 8].blocks)
                                        ? WORLD_SOLID
                                        : 0));
        }
        CHECK_INT(entries[3].flags, 0);
    }
}

/* ---- the breath ---------------------------------------------------------- */

static void begin_breath(void)
{
    set_scene();
    task_create(TASK_WORK, 2, icecap_breath_step);
    hero.pos.x = 10.0F;
    hero.pos.y = 20.0F;
    hero.pos.z = 30.0F;
    PLAYER_VARS(&hero)->character = CHARACTER_SONIC;
    records_of[0].consts.sprint_speed = 3.0F;
    records_of[0].consts.eye_height = 9.0F;
    records_of[0].consts.center_y = 5.0F;
}

TEST(he_breathes_every_three_seconds)
{
    begin_breath();
    records_of[0].anim.frame = 1.0F;
    run(3);
    CHECK_INT(breaths, 0);
    records_of[0].anim.frame = 0.9F;
    run(1);
    CHECK_INT(breaths, 1);
    run(180);
    CHECK_INT(breaths, 1);
    run(1);
    CHECK_INT(breaths, 2);
    records_of[0].speed.x = 3.1F; /* twice as often */
    run(90);
    CHECK_INT(breaths, 2);
    run(1);
    CHECK_INT(breaths, 3);
    records_of[0].shadow.above_flags = WORLD_WATER;
    run(400);
    CHECK_INT(breaths, 3);
}

TEST(each_breathes_from_his_own_mouth)
{
    begin_breath();
    records_of[0].weld_point4.x = 1.0F;
    records_of[0].weld_point4.y = 2.0F;
    records_of[0].weld_axis4.x = 0.5F;
    records_of[0].weld_axis4.y = 0.25F;
    run(1);
    CHECK_AT(icecap_breath.pos, 10.0F, 27.5F, 32.0F);
    CHECK_NEAR(icecap_breath.speed.z, 0.02F, 1e-6F);
    CHECK_FLOAT(icecap_breath.growth, 0.003F);
    begin_breath();
    PLAYER_VARS(&hero)->character = CHARACTER_TAILS;
    run(1);
    CHECK_AT(icecap_breath.pos, 10.0F, 29.0F, 31.5F);
    CHECK_NEAR(icecap_breath.speed.z, 0.03F, 1e-6F);
    CHECK_FLOAT(icecap_breath.growth, 0.0025F);
    begin_breath();
    PLAYER_VARS(&hero)->character = CHARACTER_BIG;
    run(1);
    CHECK_AT(icecap_breath.pos, 10.0F, 28.0F, 32.8F);
    CHECK_NEAR(icecap_breath.speed.z, 0.06F, 1e-6F);
    CHECK_FLOAT(icecap_breath.growth, 0.004F);
}

TEST(two_players_breathe_apart)
{
    begin_breath();
    present[1] = &records_of[1];
    PLAYER_VARS(&second)->character = CHARACTER_TAILS;
    records_of[1].anim.frame = 2.0F;
    run(1);
    CHECK_INT(breaths, 1);
    records_of[1].anim.frame = 0.0F;
    run(1);
    CHECK_INT(breaths, 2);
    CHECK_AT(icecap_breath.pos, 0.0F, 0.0F, 1.5F);
    CHECK_INT(BREATH(CHILD(0))->wait[0], 179);
    CHECK_INT(BREATH(CHILD(0))->wait[1], 180);
}

/* ---- the sky ------------------------------------------------------------- */

static void begin_sky(int in_act)
{
    set_scene();
    act = in_act;
    task_create(TASK_WORK, 2, icecap_sky_step);
    run(1);
    CHECK(children[0].task.draw == icecap_sky_draw);
}

TEST(each_act_has_its_sky)
{
    static const struct {
        const char *told;
        Float ambient;
        int lights, trees;
        Bool fogged;
    } skies[] = {
        {"back cccccc dddddd eeeeee;textures;depth;clip -1700;fog ffffffff;"
         "light 1.00 1.00 1.00;children;",
         0.36F, 1, 3, TRUE},
        {"back 1040 401074 807474;fog 60;light 0.59 0.75 0.77;children;", 0.22F,
         1, 0, FALSE},
        {"back cccccc dddddd eeeeee;textures;clip -1600;fog ffffffff;"
         "light 1.00 1.00 1.00;",
         0.68F, 0, 3, TRUE},
        {"back 0 0 0;fog 60;light 0.59 0.75 0.77;children;", 0.22F, 1, 0,
         FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_sky(i);
        run(1);
        CHECK_INT(CHILD(0)->mode, SKY_MODE(i, SKY_DRAW));
        CHECK_TOLD(skies[i].told);
        CHECK_FLOAT(ambient, skies[i].ambient);
        CHECK_INT(lights, skies[i].lights);
        CHECK_INT(tree_count, skies[i].trees);
        CHECK_INT(fogged, skies[i].fogged);
        CHECK_INT(saves, 0);
        tree_count = 0;
        run(1);
        CHECK_TOLD(i == 2 ? "" : "children;");
        CHECK_INT(lights, skies[i].lights);
        CHECK_INT(tree_count, skies[i].trees);
    }
}

TEST(the_sky_follows_the_camera)
{
    begin_sky(0);
    run(1);
    CHECK_AT(trees[0], 101.0F, 0.0F, 0.0F);
    CHECK_AT(trees[2], 101.0F, 0.0F, 0.0F);
    CHECK_FLOAT(fog_near, -800.0F);
    CHECK_FLOAT(fog_far, -1400.0F);
    begin_sky(2);
    run(1);
    CHECK_AT(trees[1], 101.0F, 0.0F, 0.0F);
    CHECK_AT(trees[2], 100.0F, 0.0F, 1.0F); /* turned */
}

TEST(the_sky_changes_with_the_act)
{
    int from, to;

    for (from = 0; from < 4; from++) {
        for (to = 0; to < 4; to++) {
            if (from == to) {
                continue;
            }
            begin_sky(from);
            run(1);
            act = to;
            tree_count = 0;
            run(1); /* the reset */
            CHECK_INT(CHILD(0)->mode, SKY_MODE(0, SKY_START));
            CHECK_INT(fogged, from == 0);
            run(1);
            CHECK_INT(CHILD(0)->mode, SKY_MODE(to, SKY_DRAW));
        }
    }
}

TEST(the_sky_ends_off_the_stage)
{
    begin_sky(2);
    run(1);
    told[0] = 0;
    stage = STAGE_ICECAP + 1;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_TOLD("");
    children[0].task.destructor(&children[0].task);
    CHECK_INT(fogged, FALSE);
    begin_sky(0);
    run(1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(fogged, TRUE);
}

TEST(a_redrawn_frame_starts_no_sky)
{
    begin_sky(0);
    frame_redrawing = 1;
    children[0].task.draw(&children[0].task);
    CHECK_TOLD("");
    CHECK_INT(CHILD(0)->mode, SKY_MODE(0, SKY_START));
    frame_redrawing = 0;
    run(1);
    frame_redrawing = 1;
    tree_count = 0;
    children[0].task.draw(&children[0].task);
    CHECK_INT(tree_count, 3);
}

TEST(act_2s_fog_closes_and_opens_as_he_descends)
{
    static const struct {
        Float depth, near, band;
        int trees;
    } depths[] = {
        {0.0F, -1600.0F, -500.0F, 3},     {3999.0F, -1600.0F, -500.0F, 3},
        {4000.0F, -1600.0F, -500.0F, 0},  {4003.0F, -1599.0F, 500.0F, 0},
        {5500.0F, -1100.0F, 500.0F, 0},   {6997.0F, -601.0F, 500.0F, 0},
        {7000.0F, -600.0F, -500.0F, 0},   {15500.0F, -600.0F, -500.0F, 0},
        {15503.0F, -2599.0F, 500.0F, 0},  {17000.0F, -2100.0F, 500.0F, 0},
        {18500.0F, -1600.0F, -500.0F, 0}, {18501.0F, -1600.0F, -500.0F, 2}};
    size_t i;

    for (i = 0; i < sizeof depths / sizeof depths[0]; i++) {
        begin_sky(2);
        hero.pos.y = -depths[i].depth;
        run(1);
        CHECK_NEAR(fog_near, depths[i].near, 0.01F);
        CHECK_NEAR(fog_far - fog_near, depths[i].band, 0.01F);
        CHECK_INT(tree_count, depths[i].trees);
        CHECK_INT(fogged, TRUE);
    }
}
