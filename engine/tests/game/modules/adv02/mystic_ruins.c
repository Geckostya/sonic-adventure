/* modules/adv02/mystic_ruins.c: each act's tasks and music, what player 0
 * comes back holding, the sky, its light and fog, and the textures that
 * scroll and cycle */
#include "check.h"

#include <ninja.h>
/* calls that write the hardware's registers */
#define njSetFogColor set_fog_color
#define njSetFogDensity set_density
#define njSetFogTable set_fog_table
#define njGenerateFogTable3 make_fog
#define njFogEnable fog_on
#define njFogDisable fog_off
static void set_fog_color(Uint32 color);
static void set_density(Uint32 density);
static void set_fog_table(NJS_FOG_TABLE table);
static void make_fog(NJS_FOG_TABLE fog, Float near, Float far);
static void fog_on(void);
static void fog_off(void);

#include "adv02/mystic_ruins.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define UVS 6

Angle light_ry, light_rz;

static NJS_MATRIX stack[16];
static struct task_work camera;
static int act, story_time, held_kind, kinds_set, messages, destroyed, handed;
static int resets, music, sources, palettes, jungles, updates, updated_for;
static int fogs, colors, saves, trees, untimed, founds;
static Bool may_play, fog;
static Uint32 fog_color;
static Float fog_near, clip_far;
static struct task *last_destroyed;
static NJS_TEXLIST *texture, *tree_texture[2];
static NJS_OBJECT *tree[2];
static NJS_POINT3 tree_at[2], tree_side[2];
static NJS_MODEL models[SCROLLS];
static NJS_MESHSET meshsets[SCROLLS];
static NJS_COLOR uvs[SCROLLS][UVS];
static NJS_MATERIAL mats[8];
static NJS_MODEL cycled[8];

void task_destroy(struct task *task)
{
    last_destroyed = task;
    destroyed++;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)((STAGE_MYSTIC_RUINS << 8) | act);
}

int story_get_time(void)
{
    return story_time;
}

void mystic_ruins_messages_load(void)
{
    messages++;
}

void camera_set_start_mode(Sint8 mode)
{
    CHECK_INT(mode, CAMERA_MODE_KNUCKLES);
}

int player_get_held_kind(Uint8 player)
{
    CHECK_INT(player, 0);
    return held_kind;
}

void player_set_held_kind(Uint8 player, Sint8 kind)
{
    CHECK_INT(player, 0);
    held_kind = kind;
    kinds_set++;
}

void player_hand_task(Uint8 player, struct task *task)
{
    CHECK_INT(player, 0);
    CHECK_PTR(task, &children[2].task);
    CHECK(task->step == handy_key_step);
    CHECK_FLOAT(task->work->scl.x, (Float)KEY_ICE_STONE);
    handed++;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_RESET);
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 0.0F);
    CHECK_FLOAT(z, 0.0F);
}

Bool event_check_music(void)
{
    return may_play;
}

void stream_reset(void)
{
    resets++;
}

void stream_request_and_save_music(int number)
{
    music = number;
}

Bool light_read_disc_sources(Uint16 stage, int number)
{
    CHECK_INT(stage, STAGE_MYSTIC_RUINS);
    sources = number;
    light_ry = light_rz = -7; /* the file's */
    return TRUE;
}

Bool light_read_disc_palettes(Uint16 stage, int number)
{
    CHECK_INT(stage, STAGE_MYSTIC_RUINS);
    palettes = number;
    return TRUE;
}

void jungle_fog_init(void)
{
    jungles++;
}

void jungle_fog_update(int time)
{
    updated_for = time;
    updates++;
}

void njClipZ(Float near, Float far)
{
    CHECK_FLOAT(near, -3.0F);
    clip_far = far;
}

static void set_fog_color(Uint32 color)
{
    fog_color = color;
    colors++;
}

static void set_density(Uint32 density)
{
    CHECK_INT((int)density, 0xff12);
}

static void make_fog(NJS_FOG_TABLE table, Float near, Float far)
{
    CHECK_PTR(table, fog_table);
    CHECK_FLOAT(far, -8000.0F);
    fog_near = near;
}

static void set_fog_table(NJS_FOG_TABLE table)
{
    CHECK_PTR(table, fog_table);
    fogs++;
}

static void fog_on(void)
{
    fog = TRUE;
}

static void fog_off(void)
{
    CHECK_INT(saves, 1);
    fog = FALSE;
}

void draw_control_save(void)
{
    CHECK_INT(saves, 0);
    saves++;
}

void draw_control_restore(void)
{
    CHECK_INT(saves, 1);
    saves--;
}

void draw_control_set(Uint32 flags)
{
    CHECK_INT((int)flags, (int)NJD_CONTROL_3D_NO_CLIP_CHECK);
}

void draw_control_clear(Uint32 flags)
{
    CHECK_INT((int)flags, (int)NJD_CONTROL_3D_DEPTH_QUEUE);
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture = texlist;
    return 1;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_INT(fog, FALSE);
    CHECK_INT(saves, 1);
    tree[trees % 2] = object;
    tree_texture[trees % 2] = texture;
    tree_at[trees % 2] = placed(0.0F, 0.0F, 0.0F);
    tree_side[trees % 2] = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void present_untimed(int begin)
{
    CHECK_INT(begin, !untimed);
    untimed = begin;
}

void present_found(void *data, Uint32 size)
{
    (void)data;
    (void)size;
    CHECK_INT(untimed, TRUE);
    founds++;
}

/* a task of a step in an act, not yet stepped */
static void place(void (*step)(struct task *task), int number)
{
    int i, j;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&camera, 0, sizeof camera);
    memset(mystic_ruins_act_tasks, 0, sizeof mystic_ruins_act_tasks);
    camera_work = &camera;
    camera.pos.x = 100.0F;
    camera.pos.y = 200.0F;
    camera.pos.z = 300.0F;
    act = number;
    story_time = TIME_DAY;
    held_kind = 0;
    music = sources = palettes = updated_for = -1;
    kinds_set = messages = destroyed = handed = resets = 0;
    jungles = updates = fogs = colors = saves = trees = 0;
    untimed = founds = 0;
    may_play = fog = TRUE;
    fog_color = 0;
    fog_near = clip_far = 0.0F;
    light_ry = light_rz = 0;
    frame_split = frame_step = 0;
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 2; j++) {
            light_turns[i / 3][i % 3][j] = 100 + (10 * i) + j;
        }
    }
    task_create(TASK_WORK, 2, step);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- the field's acts ---------------------------------------------------- */

TEST(each_act_starts_with_its_tasks)
{
    static void (*const station[])(struct task *) = {
        runway_step,         station_door_step,  west_rock_step,
        workshop_step,       station_panel_step, workshop_door_step,
        station_ladder_step, station_cycle_init, station_cycle_2_init};
    static void (*const island[])(struct task *) = {island_land_step,
                                                    island_cycle_init};
    static void (*const jungle[])(struct task *) = {
        pyramid_step, sand_entry_step, scroll_step};
    static const struct {
        void (*const *steps)(struct task *);
        int count, music;
    } acts[4] = {{station, 9, MUSIC_MSTCLN},
                 {island, 2, MUSIC_MSTCLN},
                 {jungle, 3, MUSIC_MSTCLN},
                 {NULL, 0, MUSIC_FINALEG1}};
    int i, j;

    for (i = 0; i < 4; i++) {
        place(mystic_ruins_step, i);
        run(1);
        CHECK_INT(messages, 1);
        CHECK_INT(made, 1);
        run(1);
        CHECK_INT(IT->mode, MYSTIC_RUINS_RUN);
        for (j = 0; j < MYSTIC_RUINS_ACT_TASKS; j++) {
            if (j < acts[i].count) {
                CHECK(mystic_ruins_act_tasks[j]->step == acts[i].steps[j]);
            } else {
                CHECK_PTR(mystic_ruins_act_tasks[j], NULL);
            }
        }
        CHECK_INT(made, 2 + acts[i].count);
        CHECK(children[made - 1].task.step == mystic_ruins_music_step);
        CHECK_INT(CHILD(made - 1)->mode, acts[i].music);
        CHECK_INT(CHILD(made - 1)->timer, 10);
        run(3);
        CHECK_INT(made, 2 + acts[i].count);
        TASK->destructor(TASK);
        CHECK_INT(destroyed, acts[i].count);
    }
}

TEST(a_new_act_takes_three_steps)
{
    place(mystic_ruins_step, MYSTIC_RUINS_ISLAND);
    run(2);
    act = MYSTIC_RUINS_BASE;
    run(1);
    CHECK_INT(IT->mode, MYSTIC_RUINS_END);
    CHECK_INT(destroyed, 0);
    run(1);
    CHECK_INT(destroyed, 2);
    CHECK_PTR(mystic_ruins_act_tasks[0], NULL);
    CHECK_PTR(mystic_ruins_act_tasks[1], NULL);
    CHECK_INT(IT->mode, MYSTIC_RUINS_START);
    run(1);
    CHECK_INT(IT->mode, MYSTIC_RUINS_RUN);
    CHECK_INT(FIELD_ACT(IT), MYSTIC_RUINS_BASE);
    CHECK_INT(messages, 1);
}

TEST(the_music_starts_after_11_steps)
{
    int i;

    for (i = 0; i < 2; i++) {
        place(mystic_ruins_music_step, 0);
        IT->mode = 12;
        IT->timer = 10;
        may_play = !i;
        run(10);
        CHECK_INT(resets + destroyed, 0);
        run(1);
        CHECK_INT(music, i ? -1 : 12); /* an event has its own */
        CHECK_INT(resets, i ? 1 : 2);
        CHECK_INT(destroyed, 1);
        CHECK_PTR(last_destroyed, TASK);
    }
}

/* ---- what player 0 holds ------------------------------------------------- */

TEST(some_held_things_come_back)
{
    int kind;

    for (kind = 0; kind < 12; kind++) {
        Bool stays = kind == HELD_ICE_STONE || kind == HELD_WINDY_STONE ||
                     kind == HELD_GOLD_STATUE || kind == HELD_SILVER_STATUE ||
                     kind == HELD_KILL_SWITCH;

        place(mystic_ruins_step, 0);
        held_kind = kind;
        run(1);
        CHECK_INT(held_kind, stays ? kind : 0);
        CHECK_INT(kinds_set, !stays);
        CHECK_INT(made, kind == HELD_ICE_STONE ? 2 : 1);
    }
}

TEST(the_ice_stone_comes_back_on_the_6th_step)
{
    int i;

    place(mystic_ruins_step, 0);
    held_kind = HELD_ICE_STONE;
    run(1);
    for (i = 0; i < 5; i++) {
        STEP_CHILD(1);
        CHECK_INT(handed + killed, 0);
    }
    STEP_CHILD(1);
    CHECK_INT(handed, 1);
    CHECK_INT(killed, 1);
}

/* ---- the sky ------------------------------------------------------------- */

TEST(each_act_has_its_light)
{
    int number, time;

    for (number = 0; number < 4; number++) {
        for (time = 0; time < 3; time++) {
            place(mystic_ruins_sky_step, number);
            story_time = time;
            run(1);
            CHECK_INT(sources, -1);
            run(1);
            CHECK_INT(sources, number == 3 ? 3 : time);
            CHECK_INT(palettes, sources);
            CHECK_INT(light_ry,
                      number == 3 ? -7 : 100 + (30 * number) + (10 * time));
            CHECK_INT(light_rz,
                      number == 3 ? -7 : 101 + (30 * number) + (10 * time));
        }
    }
}

TEST(each_act_has_its_fog)
{
    static const Uint32 by_time[3] = {0xffa0a0a0, 0xff907858, 0xff001058};
    int number, time;

    for (number = 0; number < 4; number++) {
        for (time = 0; time < 3; time++) {
            place(mystic_ruins_sky_step, number);
            story_time = time;
            run(2);
            CHECK_FLOAT(clip_far, number == 3 ? -1000.0F : -2000.0F);
            CHECK_INT(fogs, number != 2);
            CHECK_INT(jungles, number == 2);
            CHECK_INT(colors, number < 2);
            CHECK_INT((int)fog_color, number < 2 ? (int)by_time[time] : 0);
            CHECK_FLOAT(fog_near, number < 2    ? -500.0F
                                  : number == 3 ? -5000.0F
                                                : 0.0F);
            CHECK_INT(trees + updates, 0);
            run(1);
            CHECK_INT(updates, number == 2);
            CHECK_INT(updated_for, number == 2 ? time : -1);
        }
    }
}

TEST(each_act_has_its_sky)
{
    static NJS_TEXLIST *const texlists[3] = {
        &mr_sky00_texlist, &mr_sky01_texlist, &mr_sky02_texlist};
    int number, time;

    for (number = 0; number < 4; number++) {
        for (time = 0; time < 3; time++) {
            place(mystic_ruins_sky_step, number);
            run(2);
            story_time = time; /* as it stands now */
            run(1);
            CHECK_INT(trees, number == 0 ? 2 : number < 3);
            CHECK_INT(fog, TRUE);
            CHECK_INT(saves, 0);
            if (number == 3) {
                continue;
            }
            CHECK_PTR(tree[0], mystic_ruins_sky_models[number][time]);
            CHECK_PTR(tree_texture[0], texlists[number]);
            CHECK_AT(tree_at[0], 100.0F, 0.0F, 300.0F);
            CHECK_AT(tree_side[0], number == 2 ? 102.0F : 101.0F, 0.0F, 300.0F);
            if (number == 0) {
                CHECK_PTR(tree[1], &station_sea_object);
                CHECK_PTR(tree_texture[1], &adv_mr00_texlist);
                CHECK_AT(tree_at[1], 0.0F, 0.0F, 0.0F);
            }
            TASK->draw(TASK);
            CHECK_INT(trees, number == 0 ? 4 : 2);
        }
    }
}

TEST(the_sky_starts_over_with_a_new_act)
{
    place(mystic_ruins_sky_step, 0);
    run(3);
    act = 1;
    run(1);
    CHECK_INT(IT->mode, MYSTIC_RUINS_END);
    CHECK_INT(trees, 2); /* the old act's is gone at once */
    run(1);
    CHECK_INT(SKY_ACT(IT), 0);
    run(1);
    CHECK_INT(SKY_ACT(IT), 1);
    CHECK_INT(fogs, 2);
    run(1);
    CHECK_INT(trees, 3);
    TASK->destructor(TASK);
}

/* ---- textures that scroll ------------------------------------------------ */

/* five models of six UVs, of which the scroll moves 2 to 6, the last model's
 * backward */
static void place_scroll(void)
{
    int i;

    place(scroll_step, 2);
    memset(uvs, 0, sizeof uvs);
    for (i = 0; i < SCROLLS; i++) {
        meshsets[i].vertuv = uvs[i];
        models[i].meshsets = &meshsets[i];
        uv_scrolls[i].model = &models[i];
        uv_scrolls[i].count = 2 + i;
        uv_scrolls[i].backward = i == 4;
    }
}

/* each UV's v that moves is v, or back where the model's go backward */
static void check_uvs(int v, int back)
{
    int i, j;

    for (i = 0; i < SCROLLS; i++) {
        for (j = 0; j < UVS; j++) {
            CHECK_INT(uvs[i][j].tex.v, j >= 2 + i ? 0 : i == 4 ? back : v);
            CHECK_INT(uvs[i][j].tex.u, 0);
        }
    }
}

TEST(the_waters_scroll_a_texture_round)
{
    place_scroll();
    run(1);
    check_uvs(1, -1);
    run(254);
    check_uvs(255, -255);
    run(1);
    check_uvs(-1, 1); /* 256 back from 255 */
    CHECK_INT(SCROLL(IT), 0);
    run(1);
    check_uvs(0, 0);
    CHECK_INT(founds, 0);
}

TEST(the_scrolls_end_moves_the_backward_one_on)
{
    place_scroll();
    run(10);
    TASK->destructor(TASK);
    check_uvs(0, -20);
}

TEST(a_split_frame_keeps_the_uvs_it_found)
{
    int split, step;

    for (split = 0; split < 2; split++) {
        for (step = 0; step < 2; step++) {
            place_scroll();
            frame_split = split;
            frame_step = step;
            run(1);
            CHECK_INT(founds, split && step ? SCROLLS : 0);
            CHECK_INT(untimed, FALSE);
            check_uvs(1, -1);
        }
    }
    frame_split = frame_step = 0;
}

/* ---- textures that cycle ------------------------------------------------- */

TEST(three_cycles_change_textures)
{
    static const struct {
        void (*init)(struct task *task);
        NJS_OBJECT **objects;
        int count, delay, textures, first;
    } cycles[3] = {
        {station_cycle_init, station_cycle_objects, 2, 5, 10, 130},
        {station_cycle_2_init, station_cycle_2_objects, 4, 5, 15, 140},
        {island_cycle_init, island_cycle_objects, 2, 2, 14, 76}};
    int i, j, n;

    for (i = 0; i < 3; i++) {
        place(cycles[i].init, 0);
        memset(mats, 0, sizeof mats);
        for (j = 0; cycles[i].objects[j]; j++) {
            cycles[i].objects[j]->model = &cycled[j];
            cycled[j].mats = &mats[j];
        }
        CHECK_INT(j, cycles[i].count);
        run(1);
        CHECK_INT((int)mats[0].attr_texId, 0);
        for (n = 1; n < 2 * cycles[i].delay * cycles[i].textures; n++) {
            run(1);
            for (j = 0; j < cycles[i].count; j++) {
                CHECK_INT((int)mats[j].attr_texId,
                          cycles[i].first +
                              (n / cycles[i].delay % cycles[i].textures));
            }
        }
        CHECK_INT(founds, 0);
        frame_split = frame_step = 1;
        run(1);
        CHECK_INT(founds, cycles[i].count);
        frame_split = frame_step = 0;
    }
}
