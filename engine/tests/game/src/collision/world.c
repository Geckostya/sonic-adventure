/* the collision world, src/collision/world.c: the land's task through its
 * modes, the act's land loaded and released with its counts (and the
 * texture count that carries into the file count, and the release that
 * frees only the first motion's textures), the change of act, the draw and
 * the play of the moving parts, the listing of the entries to draw with its
 * blocks, clips and cap, the objects tasks put in the world and take out,
 * the collects and lists near the players or a point, turned objects, the
 * pool of objects, gravity and its tilt, and the bounds of a stage's land */
#include "check.h"

#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "collision/world.c"

/* ---- the trace ------------------------------------------------------------ */

static char trace[16384];

static void add(const char *format, ...)
{
    size_t used = strlen(trace);
    va_list args;

    if (used + 96 > sizeof trace) {
        return;
    }
    if (used != 0) {
        trace[used++] = ' ';
    }
    va_start(args, format);
    vsnprintf(trace + used, sizeof trace - used, format, args);
    va_end(args);
}

/* ---- the land ------------------------------------------------------------- */

#define ENTRIES 1100

static struct land_table land;
static struct land_entry entries[ENTRIES];
static struct land_motion motions[4];
static NJS_OBJECT objects[ENTRIES];
static NJS_MODEL models[ENTRIES];
static NJS_TEXLIST tex_land, tex_a, tex_b;
static NJS_MOTION motion_a;
static NJS_ACTION action_a;
static char file_data[4096];

static const char *texname(NJS_TEXLIST *texlist)
{
    return texlist == &tex_land ? "land"
           : texlist == &tex_a  ? "a"
           : texlist == &tex_b  ? "b"
           : texlist == NULL    ? "null"
                                : "?";
}

/* ---- the fakes ------------------------------------------------------------ */

static Bool read_fails;

void *loader_read_alloc(char *name, int result)
{
    add("read:%s", name);
    return read_fails ? NULL : file_data;
}

/* the stop doesn't return: it leaves the call the test made */
static jmp_buf stopped;

void loader_failed(const char *what, const char *name, Sint32 error)
{
    add("failed:%s:%s", what, name);
    longjmp(stopped, 1);
}

Bool njb_relocate(void *file)
{
    add(file == file_data ? "reloc" : file == NULL ? "reloc:null" : "reloc?");
    return TRUE;
}

void loader_free(void *memory)
{
    add(memory == file_data ? "free" : "free?");
}

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    add("load:%s", texname(texlist));
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    add("release:%s", texname(texlist));
    return 1;
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    add("pvm:%s:%s", name, texname(texlist));
}

SOUND_DONE sound_end_act(void)
{
    add("end_act");
#ifdef SA_US
    return 0;
#endif
}

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static Bool us_running = TRUE;

Bool stage_us_running(void)
{
    return us_running;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    add("mat%g,%g,%g,%g", alpha, red, green, blue);
}

void draw_model_init(void)
{
    add("init");
}

void draw_attr_save(void)
{
    add("save");
}

void draw_attr_restore(void)
{
    add("restore");
}

void draw_models_begin(void)
{
    add("begin");
}

void draw_models_end(void)
{
    add("end");
}

void draw_model_unculled(NJS_MODEL *model)
{
    add("model%d", (int)(model - models));
}

Bool matrix_load_parent(void)
{
    add("parent");
    return TRUE;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    add("tex:%s", texname(texlist));
    return 1;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    add("motion%d:%s:%g", (int)(object - objects),
        motion == &motion_a ? "a" : "?", frame);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    add("action:%s:%g", action == &action_a ? "a" : "?", frame);
}

void collision_mesh_forget(NJS_OBJECT *object)
{
    add("forget%d", (int)(object - objects));
}

/* ---- helpers -------------------------------------------------------------- */

static struct task_work camera;
static struct task land_task;
static struct task_work land_work;

/* a land of count entries at stage 1, act 2. entry i is object i, whose
 * model is model i, at the origin with radius 10 and drawn */
static void setup_land(int count, Sint16 flags)
{
    int i;

    memset(&land, 0, sizeof land);
    memset(entries, 0, sizeof entries);
    memset(objects, 0, sizeof objects);
    memset(models, 0, sizeof models);
    memset(motions, 0, sizeof motions);
    for (i = 0; i < ENTRIES; i++) {
        objects[i].model = &models[i];
        entries[i].object = &objects[i];
        entries[i].radius = 10.0F;
        entries[i].flags = LAND_DRAWN | WORLD_SOLID;
    }
    land.count = (Sint16)count;
    land.flags = flags;
    land.entries = entries;
    land.motions = motions;
    land.texlist = &tex_land;
    land.file = "land.bin";
    world_lands[1][2] = &land;
    trace[0] = '\0';
}

static NJS_MATRIX matrix_stack[16];

static void setup(void)
{
    njInitMatrix(matrix_stack, 16, 0);
    camera_work = &camera;
    memset(&camera, 0, sizeof camera);
    port_draw_aspect = 1.0F;
    _nj_far_clip_ = 1000.0F;
    frame_step = 0;
    world_land_blocks = 0;
    player_work[0] = player_work[1] = NULL;
    world_reset(NULL);
    world_reset_near_radius();
    setup_land(3, 0);
}

/* run the land's task through its start, on stage 1 act 2 */
static void start_land(void)
{
    memset(&land_task, 0, sizeof land_task);
    memset(&land_work, 0, sizeof land_work);
    land_task.work = &land_work;
    stage_act = 0x0102;
    world_land_step(&land_task);
    trace[0] = '\0';
}

/* ---- the land's task ------------------------------------------------------ */

TEST(the_task_starts_and_loads_the_acts_land)
{
    setup();
    land.flags = LAND_TEXLIST;
    world_set_near_radius(5.0F);
    world_count = 9;
    world_land_material = 0.5F;
    world_land_shown = FALSE;
    world_object_used[0] = world_object_used[255] = TRUE;
    land_task.work = &land_work;
    memset(&land_work, 0, sizeof land_work);
    stage_act = 0x0102;
    world_land_step(&land_task);
    CHECK_INT(land_work.mode, WORLD_LAND_RUN);
    CHECK_PTR(land_task.draw, world_land_draw);
    CHECK_PTR(land_task.destructor, world_land_destroy);
    CHECK_PTR(world_land_work, &land_work);
    CHECK_PTR(world_land, &land);
    CHECK_INT(world_stage, 1);
    CHECK_INT(world_act, 2);
    CHECK_FLOAT(world_near_radius, NEAR_RADIUS);
    CHECK_INT(world_count, 0);
    CHECK_FLOAT(world_land_material, 0.0F);
    CHECK_INT(world_object_used[0], FALSE);
    CHECK_INT(world_object_used[255], FALSE);
    CHECK_INT(land.users, 1);
    /* it loads, then runs in the same step */
    CHECK(strncmp(trace, "end_act load:land mat0,0,0,0 init save", 38) == 0);
    CHECK(strstr(trace, "begin tex:land") != NULL);
}

TEST(an_act_without_land_is_neither_drawn_nor_listed)
{
    setup();
    world_lands[1][2] = NULL;
    start_land();
    CHECK_PTR(world_land, NULL);
    CHECK_INT(world_land_shown, FALSE);
    CHECK_INT(world_land_enabled, FALSE);
    CHECK_INT(land_work.mode, WORLD_LAND_RUN);
    world_land_step(&land_task);
    CHECK_STR(trace, "mat0,0,0,0 init save restore mat0,0,0,0");
}

TEST(an_unknown_mode_goes_back_to_the_start)
{
    setup();
    start_land();
    land_work.mode = 7;
    world_land_step(&land_task);
    CHECK_INT(land_work.mode, WORLD_LAND_INIT);
    CHECK_STR(trace, "");
    land_work.mode = -1;
    world_land_step(&land_task);
    CHECK_INT(land_work.mode, WORLD_LAND_INIT);
}

TEST(a_change_loads_the_act_it_moved_to)
{
    static struct land_table next;

    setup();
    start_land();
    next.texlist = &tex_a;
    next.flags = LAND_TEXLIST;
    next.entries = entries;
    world_lands[1][3] = &next;
    land.flags = LAND_TEXLIST;
    land.users = 1;
    world_change_act(1);
    CHECK_INT(land_work.mode, WORLD_LAND_CHANGE);
    CHECK_INT(world_act, 3);
    CHECK_STR(trace, "release:land");
    trace[0] = '\0';
    /* the stage's act is not read again */
    stage_act = 0x0500;
    world_land_step(&land_task);
    CHECK_INT(land_work.mode, WORLD_LAND_RUN);
    CHECK_PTR(world_land, &next);
    CHECK_INT(world_stage, 1);
    CHECK(strncmp(trace, "end_act load:a", 14) == 0);
    /* back by one */
    trace[0] = '\0';
    world_change_act(-1);
    CHECK_INT(world_act, 2);
    CHECK_STR(trace, "release:a");
}

#ifdef SA_US
TEST(us_the_act_changes_only_while_the_stage_runs)
{
    setup();
    start_land();
    land.flags = LAND_TEXLIST;
    land.users = 1;
    us_running = FALSE;
    world_change_act(1);
    CHECK_INT(world_act, 2);
    CHECK_INT(land_work.mode, WORLD_LAND_RUN);
    CHECK_STR(trace, "");
    us_running = TRUE;
}
#endif

TEST(the_task_ends_by_releasing_and_forgetting)
{
    setup();
    land.flags = LAND_TEXLIST;
    start_land();
    world_hide_land();
    world_disable_land();
    world_land_destroy(&land_task);
    CHECK_STR(trace, "release:land");
    CHECK_PTR(world_land, NULL);
    CHECK_PTR(world_land_work, NULL);
    CHECK_INT(world_stage, 0);
    CHECK_INT(world_act, 0);
    CHECK_INT(world_land_shown, TRUE);
    CHECK_INT(world_land_enabled, TRUE);
}

/* ---- loading and releasing ------------------------------------------------ */

TEST(an_act_without_land_loads_nothing)
{
    setup();
    world_load_act(11, 0);
    world_release_act(11, 0);
    world_load_act(1, 5);
    CHECK_STR(trace, "");
}

TEST(a_file_is_read_once_and_relocated)
{
    setup_land(2, LAND_FILE);
    entries[0].object = (NJS_OBJECT *)16;
    entries[1].object = (NJS_OBJECT *)32;
    world_load_act(1, 2);
    CHECK_STR(trace, "read:land.bin reloc");
    CHECK_PTR(land.data, file_data);
    CHECK_PTR(entries[0].object, (NJS_OBJECT *)(file_data + 16));
    CHECK_PTR(entries[1].object, (NJS_OBJECT *)(file_data + 32));
    CHECK_PTR(entries[2].object, &objects[2]);
    CHECK_INT(land.users, LAND_FILE_USER);
    /* a second load counts only */
    trace[0] = '\0';
    world_load_act(1, 2);
    CHECK_STR(trace, "");
    CHECK_INT(land.users, 2 * LAND_FILE_USER);
    CHECK_PTR(entries[0].object, (NJS_OBJECT *)(file_data + 16));
    /* the releases count down, and the last frees */
    world_release_act(1, 2);
    CHECK_STR(trace, "");
    CHECK_PTR(land.data, file_data);
    world_release_act(1, 2);
    CHECK_STR(trace, "free");
    CHECK_PTR(land.data, NULL);
    CHECK_INT(land.users, 0);
    /* a release with no load does nothing */
    world_release_act(1, 2);
    CHECK_STR(trace, "free");
    CHECK_INT(land.users, 0);
}

TEST(a_file_relocates_a_motion_for_each_entry)
{
    setup_land(3, LAND_FILE | LAND_MOTIONS);
    land.motion_count = 1;
    entries[0].object = entries[1].object = entries[2].object = NULL;
    motions[0].object = (NJS_OBJECT *)8;
    motions[0].play.motion = (NJS_MOTION *)24;
    motions[2].object = (NJS_OBJECT *)40;
    motions[3].object = (NJS_OBJECT *)48;
    world_load_act(1, 2);
    CHECK_PTR(motions[0].object, (NJS_OBJECT *)(file_data + 8));
    CHECK_PTR(motions[0].play.motion, (NJS_MOTION *)(file_data + 24));
    /* past motion_count, up to the entries' count */
    CHECK_PTR(motions[1].object, (NJS_OBJECT *)file_data);
    CHECK_PTR(motions[2].object, (NJS_OBJECT *)(file_data + 40));
    CHECK_PTR(motions[3].object, (NJS_OBJECT *)48);
}

TEST(a_file_that_fails_to_read)
{
    setup_land(1, LAND_FILE);
    entries[0].object = (NJS_OBJECT *)16;
    read_fails = TRUE;
    if (setjmp(stopped) == 0) {
        world_load_act(1, 2);
    }
    /* the port stops with the file named, before any relocation */
    CHECK_STR(trace, "read:land.bin failed:LAND:land.bin");
    CHECK_PTR(land.data, NULL);
    CHECK_PTR(entries[0].object, (NJS_OBJECT *)16);
    CHECK_INT(land.users, 0);
    read_fails = FALSE;
}

TEST(a_texlist_loads_once_and_counts)
{
    setup_land(1, LAND_TEXLIST);
    world_load_act(1, 2);
    world_load_act(1, 2);
    CHECK_STR(trace, "load:land");
    CHECK_INT(land.users, 2);
    world_release_act(1, 2);
    CHECK_STR(trace, "load:land");
    world_release_act(1, 2);
    CHECK_STR(trace, "load:land release:land");
    CHECK_INT(land.users, 0);
    world_release_act(1, 2);
    CHECK_STR(trace, "load:land release:land");
}

TEST(a_fourth_texture_load_carries_into_the_file_count)
{
    setup_land(1, LAND_TEXLIST);
    world_load_act(1, 2);
    world_load_act(1, 2);
    world_load_act(1, 2);
    CHECK_INT(land.users, 3);
    world_load_act(1, 2);
    CHECK_INT(land.users, LAND_FILE_USER);
    /* the texture count reads 0, so the next load loads again, and no
     * release ever releases the first */
    world_load_act(1, 2);
    CHECK_STR(trace, "load:land load:land");
    trace[0] = '\0';
    land.users = LAND_FILE_USER;
    world_release_act(1, 2);
    CHECK_STR(trace, "");
    CHECK_INT(land.users, LAND_FILE_USER);
}

TEST(a_pvm_loads_once_and_counts)
{
    setup_land(1, LAND_PVM);
    land.pvm = "land";
    world_load_act(1, 2);
    world_load_act(1, 2);
    CHECK_STR(trace, "pvm:land:land");
    CHECK_INT(land.users, 2);
    world_release_act(1, 2);
    world_release_act(1, 2);
    CHECK_STR(trace, "pvm:land:land release:land");
    world_release_act(1, 2);
    CHECK_STR(trace, "pvm:land:land release:land");
}

TEST(a_pvm_land_without_a_pvm_loads_nothing)
{
    setup_land(1, LAND_PVM | LAND_MOTIONS);
    land.motion_count = 1;
    motions[0].texlist = &tex_a;
    world_load_act(1, 2);
    CHECK_STR(trace, "");
    CHECK_INT(land.users, 0);
    land.users = 1;
    world_release_act(1, 2);
    CHECK_STR(trace, "");
    CHECK_INT(land.users, 1);
}

TEST(a_texlist_wins_over_a_pvm_and_the_motions)
{
    setup_land(1, LAND_TEXLIST | LAND_PVM | LAND_MOTIONS);
    land.pvm = "land";
    land.motion_count = 1;
    motions[0].texlist = &tex_a;
    world_load_act(1, 2);
    CHECK_STR(trace, "load:land");
    world_release_act(1, 2);
    CHECK_STR(trace, "load:land release:land");
    setup_land(1, LAND_PVM | LAND_MOTIONS);
    land.pvm = "land";
    land.motion_count = 1;
    motions[0].texlist = &tex_a;
    world_load_act(1, 2);
    CHECK_STR(trace, "pvm:land:land");
}

TEST(the_motions_textures_load_each_time)
{
    setup_land(1, LAND_MOTIONS);
    land.motion_count = 3;
    motions[0].texlist = &tex_a;
    motions[1].texlist = NULL;
    motions[2].texlist = &tex_b;
    motions[3].texlist = &tex_a;
    world_load_act(1, 2);
    world_load_act(1, 2);
    CHECK_STR(trace, "load:a load:b load:a load:b");
    CHECK_INT(land.users, 0);
}

TEST(the_release_frees_the_first_motions_textures_once_an_entry)
{
    setup_land(3, LAND_MOTIONS);
    land.motion_count = 2;
    motions[0].texlist = &tex_a;
    motions[1].texlist = &tex_b;
    world_release_act(1, 2);
    CHECK_STR(trace, "release:a release:a release:a");
    trace[0] = '\0';
    motions[0].texlist = NULL;
    world_release_act(1, 2);
    CHECK_STR(trace, "");
}

TEST(a_file_and_texlist_land_counts_both)
{
    setup_land(1, LAND_FILE | LAND_TEXLIST);
    entries[0].object = NULL;
    world_load_act(1, 2);
    CHECK_INT(land.users, LAND_FILE_USER + 1);
    world_release_act(1, 2);
    CHECK_STR(trace, "read:land.bin reloc load:land free release:land");
    CHECK_INT(land.users, 0);
}

/* ---- running and drawing -------------------------------------------------- */

TEST(the_run_draws_on_a_frames_first_step_and_plays_on_each)
{
    setup();
    land.flags = LAND_MOTIONS;
    land.motion_count = 1;
    motions[0].speed = 1.0F;
    motions[0].frames = 100.0F;
    motions[0].play.action = &action_a;
    motions[0].texlist = &tex_a;
    start_land();
    world_set_land_material(0.25F);
    world_land_run(&land_task);
    CHECK_STR(trace, "mat0,0.25,0.25,0.25 init save begin model2 parent model1 "
                     "parent model0 parent end tex:a action:a:2 restore "
                     "mat0,0,0,0");
    /* a later step of the frame plays only */
    trace[0] = '\0';
    frame_step = 1;
    world_land_run(&land_task);
    CHECK_STR(trace, "mat0,0.25,0.25,0.25 init save restore mat0,0,0,0");
    CHECK_FLOAT(motions[0].frame, 3.0F);
    /* hidden, nothing plays */
    trace[0] = '\0';
    frame_step = 0;
    world_hide_land();
    world_land_run(&land_task);
    CHECK_STR(trace, "mat0,0.25,0.25,0.25 init save restore mat0,0,0,0");
    CHECK_FLOAT(motions[0].frame, 3.0F);
    world_show_land();
    trace[0] = '\0';
    world_land_run(&land_task);
    CHECK_FLOAT(motions[0].frame, 4.0F);
}

TEST(the_tasks_draw_draws_without_playing)
{
    setup();
    land.flags = LAND_MOTIONS;
    land.motion_count = 1;
    motions[0].speed = 1.0F;
    motions[0].frames = 100.0F;
    motions[0].play.action = &action_a;
    start_land();
    motions[0].frame = 5.0F;
    world_land_draw(&land_task);
    CHECK_STR(trace, "mat0,0,0,0 init save begin model2 parent model1 parent "
                     "model0 parent end tex:null action:a:5 restore "
                     "mat0,0,0,0");
    CHECK_FLOAT(motions[0].frame, 5.0F);
    trace[0] = '\0';
    frame_step = 2;
    world_land_draw(&land_task);
    CHECK_STR(trace, "mat0,0,0,0 init save restore mat0,0,0,0");
    trace[0] = '\0';
    frame_step = 0;
    world_hide_land();
    world_land_draw(&land_task);
    CHECK_STR(trace, "mat0,0,0,0 init save restore mat0,0,0,0");
}

TEST(a_textured_land_sets_its_texlist_once)
{
    setup();
    land.flags = LAND_PVM;
    start_land();
    world_land_draw(&land_task);
    CHECK_STR(trace, "mat0,0,0,0 init save begin tex:land model2 parent model1 "
                     "parent model0 parent end restore mat0,0,0,0");
    setup();
    land.flags = LAND_TEXLIST;
    start_land();
    world_land_draw(&land_task);
    CHECK(strstr(trace, "begin tex:land model2") != NULL);
}

#ifdef SA_US
TEST(us_a_model_at_405_is_skipped)
{
    setup();
    objects[1].model = (NJS_MODEL *)405;
    start_land();
    world_land_draw(&land_task);
    CHECK(strstr(trace, "begin model2 parent parent model0 parent end") !=
          NULL);
    setup();
    land.flags = LAND_TEXLIST;
    objects[0].model = (NJS_MODEL *)405;
    start_land();
    world_land_draw(&land_task);
    CHECK(strstr(trace, "model2 parent model1 parent parent end") != NULL);
}
#endif

TEST(the_moving_parts_play_and_go_back_to_0)
{
    setup();
    land.flags = LAND_MOTIONS;
    land.motion_count = 2;
    motions[0].speed = 2.0F;
    motions[0].frames = 10.0F;
    motions[0].frame = 4.0F;
    motions[1].speed = 0.5F;
    motions[1].frames = 4.0F;
    motions[1].frame = 2.0F;
    motions[2].speed = 1.0F;
    start_land();
    motions[0].frame = 4.0F;
    motions[1].frame = 2.0F;
    motions[2].frame = 0.0F;
    world_land_play_motions();
    /* 6 is below 10 - 2 - 1, and 2.5 is 4 - 0.5 - 1 */
    CHECK_FLOAT(motions[0].frame, 6.0F);
    CHECK_FLOAT(motions[1].frame, 0.0F);
    CHECK_FLOAT(motions[2].frame, 0.0F);
    world_land_play_motions();
    CHECK_FLOAT(motions[0].frame, 0.0F);
    CHECK_FLOAT(motions[1].frame, 0.5F);
    motions[0].frame = 4.9F;
    world_land_play_motions();
    CHECK_FLOAT(motions[0].frame, 6.9F);
    /* a file's motions too */
    land.flags = LAND_MOTIONS | LAND_FILE;
    motions[0].frame = 5.0F;
    world_land_play_motions();
    CHECK_FLOAT(motions[0].frame, 0.0F);
    CHECK_FLOAT(motions[1].frame, 1.5F);
    motions[0].frame = 1.0F;
    world_land_play_motions();
    CHECK_FLOAT(motions[0].frame, 3.0F);
    /* without motions, nothing */
    land.flags = 0;
    world_land_play_motions();
    CHECK_FLOAT(motions[0].frame, 3.0F);
}

TEST(a_files_moving_parts_draw_as_motions)
{
    setup();
    start_land();
    land.flags = LAND_MOTIONS | LAND_FILE;
    land.motion_count = 2;
    motions[0].object = &objects[4];
    motions[0].play.motion = &motion_a;
    motions[0].texlist = &tex_a;
    motions[0].frame = 3.0F;
    motions[1].object = &objects[5];
    motions[1].play.motion = &motion_a;
    motions[1].texlist = &tex_b;
    motions[1].frame = 7.0F;
    world_land_draw_motions();
    CHECK_STR(trace, "tex:a motion4:a:3 tex:b motion5:a:7");
    trace[0] = '\0';
    land.flags = LAND_FILE;
    world_land_draw_motions();
    CHECK_STR(trace, "");
}

/* ---- the listing ---------------------------------------------------------- */

static const char *listed(void)
{
    static char buf[256];
    int i;
    size_t used = 0;

    buf[0] = '\0';
    world_land_list_visible();
    for (i = 0; i < world_drawn_count && used + 8 < sizeof buf; i++) {
        used += snprintf(buf + used, sizeof buf - used, "%s%d",
                         i ? " " : "", (int)(world_drawn[i] - entries));
    }
    return buf;
}

TEST(the_listing_takes_drawn_entries_in_reach)
{
    setup();
    start_land();
    /* the far clip is 1000: the point is 500 ahead, along -z, reached
     * within 500 + 10 */
    entries[0].center.z = -500.0F;
    entries[1].center.z = 10.0F;
    entries[2].center.z = 10.1F;
    CHECK_STR(listed(), "0 1");
    CHECK_INT(dat_8c764e6c, -1);
    entries[2].center.z = -1010.0F;
    CHECK_STR(listed(), "0 1 2");
    entries[2].center.z = -1011.0F;
    entries[2].center.x = 0.0F;
    CHECK_STR(listed(), "0 1");
    /* sideways too */
    entries[2].center.z = -500.0F;
    entries[2].center.x = 510.0F;
    CHECK_STR(listed(), "0 1 2");
    entries[2].center.y = -1.0F;
    CHECK_STR(listed(), "0 1");
    /* an entry that isn't drawn isn't listed */
    entries[0].flags = WORLD_SOLID;
    CHECK_STR(listed(), "1");
}

TEST(the_listing_follows_the_cameras_heading)
{
    setup();
    start_land();
    entries[0].center.x = -500.0F;
    entries[1].center.x = 500.0F;
    entries[2].center.z = -500.0F;
    CHECK_STR(listed(), "2");
    camera.ang.y = 0x4000;
    CHECK_STR(listed(), "0");
    camera.ang.y = -0x4000;
    CHECK_STR(listed(), "1");
    camera.pos.x = 1100.0F;
    CHECK_STR(listed(), "");
    /* looking down, the point is below */
    camera.pos.x = 0.0F;
    camera.ang.y = 0;
    camera.ang.x = -0x4000;
    entries[0].center.x = 0.0F;
    entries[0].center.y = -500.0F;
    CHECK_STR(listed(), "0");
}

TEST(a_far_entry_reaches_the_far_clip)
{
    setup();
    start_land();
    entries[0].center.z = 510.0F;
    entries[0].flags |= LAND_FAR;
    entries[1].center.z = 511.0F;
    entries[1].flags |= LAND_FAR;
    entries[2].center.z = 510.0F;
    CHECK_STR(listed(), "0");
    /* with the land's own clip, near entries use it and far ones don't */
    land.flags = LAND_CLIP;
    land.clip = 3000.0F;
    /* the point is 1500 ahead: a near entry within 1500 + 10 of it, a far
     * one within 1000 + 10 */
    entries[2].center.z = -3010.0F;
    entries[0].center.z = -2510.0F;
    entries[1].center.z = -2600.0F;
    CHECK_STR(listed(), "0 2");
    entries[0].center.z = -2511.0F;
    entries[2].center.z = 10.0F;
    CHECK_STR(listed(), "2");
    entries[2].center.z = 10.1F;
    CHECK_STR(listed(), "");
}

TEST(the_listing_skips_blocks_not_drawn)
{
    setup();
    start_land();
    entries[0].blocks = 0x1;
    entries[1].blocks = 0x6;
    entries[2].blocks = 0;
    world_land_blocks = 0;
    CHECK_STR(listed(), "2");
    world_land_blocks = 0x2;
    CHECK_STR(listed(), "1 2");
    world_land_blocks = 0x5;
    CHECK_STR(listed(), "0 1 2");
    world_land_blocks = -1;
    CHECK_STR(listed(), "0 1 2");
    world_land_blocks = 0;
}

TEST(the_listing_stops_at_1024)
{
    setup();
    setup_land(ENTRIES, 0);
    start_land();
    world_land_list_visible();
    CHECK_INT(world_drawn_count, DRAWN);
    CHECK_PTR(world_drawn[DRAWN - 1], &entries[DRAWN - 1]);
    setup_land(DRAWN, 0);
    start_land();
    world_land_list_visible();
    CHECK_INT(world_drawn_count, DRAWN);
    entries[DRAWN - 1].flags = 0;
    world_land_list_visible();
    CHECK_INT(world_drawn_count, DRAWN - 1);
}

TEST(a_wide_screen_grows_the_clip)
{
    setup();
    start_land();
    _nj_screen_.w = 640.0F;
    _nj_screen_.dist = 320.0F;
    entries[0].center.z = -1010.0F;
    entries[1].center.z = -1030.0F;
    entries[2].center.z = -1200.0F;
    CHECK_STR(listed(), "0");
    /* the side edges lie at a tan of half / (dist * aspect), where the
     * test reaches clip * cos. an aspect of 0.75 puts them at 53 degrees,
     * not 45, and the clip grows by cos 45 / cos 53, to about 1178 */
    port_draw_aspect = 0.75F;
    CHECK_STR(listed(), "0 1");
    /* and an aspect above 1 shrinks it, to about 884 */
    port_draw_aspect = 4.0F / 3.0F;
    CHECK_STR(listed(), "");
    entries[0].center.z = -890.0F;
    CHECK_STR(listed(), "0");
    port_draw_aspect = 1.0F;
}

/* ---- the objects tasks add ------------------------------------------------ */

static struct task tasks[300];
static struct task_work works[300];

static struct task *task_n(int n)
{
    tasks[n].work = &works[n];
    return &tasks[n];
}

TEST(an_added_object_marks_its_task)
{
    setup();
    works[0].flags = 0x1;
    world_add(WORLD_SOLID, task_n(0), &objects[0]);
    CHECK_INT(world_added_count, 1);
    CHECK_INT(world_added[0].flags, WORLD_SOLID);
    CHECK_PTR(world_added[0].object, &objects[0]);
    CHECK_PTR(world_added[0].owner, &tasks[0]);
    CHECK_INT(works[0].flags, 0x1 | WORLD_TESTED);
}

TEST(a_turned_object_off_center)
{
    setup();
    models[0].center.x = 15.0F;
    objects[0].ang[1] = 0x10;
    world_add(0, task_n(0), &objects[0]);
    CHECK_INT(world_added[0].flags, WORLD_TURNED);
    /* angles under 16, and their wraps, aren't turned */
    objects[0].ang[1] = 0xf;
    objects[0].ang[0] = 0x10000;
    world_add(0, task_n(0), &objects[0]);
    CHECK_INT(world_added[1].flags, 0);
    objects[0].ang[2] = 0x8000;
    world_add(0, task_n(0), &objects[0]);
    CHECK_INT(world_added[2].flags, WORLD_TURNED);
    /* a center nearer than 15 isn't off */
    models[0].center.x = 9.0F;
    models[0].center.y = 11.9F;
    world_add(0, task_n(0), &objects[0]);
    CHECK_INT(world_added[3].flags, 0);
    models[0].center.y = 12.0F;
    models[0].center.z = 0.0F;
    world_add(WORLD_WATER, task_n(0), &objects[0]);
    CHECK_INT(world_added[4].flags, WORLD_WATER | WORLD_TURNED);
}

TEST(the_world_holds_256_added_objects)
{
    int i;

    setup();
    for (i = 0; i < ADDED + 2; i++) {
        world_add(0, task_n(i), &objects[i]);
    }
    CHECK_INT(world_added_count, ADDED);
    CHECK_PTR(world_added[ADDED - 1].owner, &tasks[ADDED - 1]);
    CHECK_INT(works[ADDED].flags, 0);
}

TEST(remove_takes_out_the_tasks_last_object)
{
    setup();
    world_add(1, task_n(0), &objects[0]);
    world_add(2, task_n(1), &objects[1]);
    world_add(3, task_n(0), &objects[2]);
    world_add(4, task_n(2), &objects[3]);
    world_remove(&tasks[0], &objects[7]);
    CHECK_STR(trace, "forget7");
    CHECK_INT(world_added_count, 3);
    CHECK_PTR(world_added[0].object, &objects[0]);
    CHECK_PTR(world_added[1].object, &objects[1]);
    CHECK_PTR(world_added[2].object, &objects[3]);
    CHECK_INT(world_added[2].flags, 4);
    CHECK_PTR(world_added[2].owner, &tasks[2]);
    world_remove(&tasks[0], &objects[0]);
    CHECK_INT(world_added_count, 2);
    CHECK_PTR(world_added[0].object, &objects[1]);
    /* a task with no object takes nothing out, and forgets nothing */
    trace[0] = '\0';
    world_remove(&tasks[5], &objects[5]);
    CHECK_INT(world_added_count, 2);
    CHECK_STR(trace, "");
    /* the last one */
    world_remove(&tasks[2], &objects[3]);
    CHECK_INT(world_added_count, 1);
    CHECK_PTR(world_added[0].owner, &tasks[1]);
}

/* ---- the collects --------------------------------------------------------- */

static struct task_work player0, player1;

/* an added object of task n at x, with a model of radius r */
static void add_at(int n, Float x, Float r)
{
    objects[n].pos[0] = x;
    models[n].r = r;
    world_add(n + 100, task_n(n), &objects[n]);
}

static const char *found(void)
{
    static char buf[512];
    int i;
    size_t used = 0;

    buf[0] = '\0';
    for (i = 0; i < world_count && used + 12 < sizeof buf; i++) {
        used += snprintf(buf + used, sizeof buf - used, "%s%s%d",
                         i ? " " : "", world_objects[i].owner ? "t" : "e",
                         (int)(world_objects[i].object - objects));
    }
    return buf;
}

TEST(the_collect_measures_from_the_camera_without_players)
{
    setup();
    setup_land(0, 0);
    start_land();
    camera.pos.x = 1000.0F;
    add_at(0, 1000.0F + 409.0F, 10.0F);
    add_at(1, 1000.0F + 410.0F, 10.0F);
    add_at(2, 1000.0F - 400.0F, 0.5F);
    world_collect_near_players();
    CHECK_STR(found(), "t2 t0");
    CHECK_INT(world_near_added_count, 2);
    CHECK_PTR(world_near_added[0].object, &objects[2]);
    CHECK_INT(world_near_added[0].flags, 102);
    CHECK_INT(world_objects[1].flags, 100);
    CHECK_PTR(world_objects[1].owner, &tasks[0]);
}

TEST(the_collect_measures_from_player_0_and_40_round_player_1)
{
    setup();
    setup_land(0, 0);
    start_land();
    player_work[0] = &player0;
    player_work[1] = &player1;
    player0.pos.x = 0.0F;
    player1.pos.x = 2000.0F;
    camera.pos.x = -5000.0F;
    add_at(0, 409.0F, 10.0F);
    add_at(1, 2049.0F, 10.0F);
    add_at(2, 2050.0F, 10.0F);
    add_at(3, 410.0F, 0.0F);
    world_collect_near_players();
    CHECK_STR(found(), "t1 t0");
    /* near both, it is taken once */
    setup();
    setup_land(0, 0);
    start_land();
    player_work[0] = &player0;
    player_work[1] = &player1;
    player1.pos.x = 1.0F;
    add_at(0, 0.0F, 1.0F);
    world_collect_near_players();
    CHECK_STR(found(), "t0");
    CHECK_INT(world_near_added_count, 1);
}

TEST(player_1_alone_is_the_first_point)
{
    setup();
    setup_land(0, 0);
    start_land();
    player_work[1] = &player1;
    player1.pos.x = 2000.0F;
    add_at(0, 2400.0F, 1.0F);
    add_at(1, 0.0F, 1.0F);
    world_collect_near_players();
    CHECK_STR(found(), "t0");
}

TEST(the_near_radius_is_the_one_set)
{
    setup();
    setup_land(0, 0);
    start_land();
    add_at(0, 100.0F, 1.0F);
    world_set_near_radius(98.0F);
    world_collect_near_players();
    CHECK_STR(found(), "");
    world_set_near_radius(99.5F);
    world_collect_near_players();
    CHECK_STR(found(), "t0");
    world_reset_near_radius();
    CHECK_FLOAT(world_near_radius, 400.0F);
}

TEST(only_tested_tasks_are_collected)
{
    setup();
    setup_land(0, 0);
    start_land();
    add_at(0, 0.0F, 1.0F);
    add_at(1, 0.0F, 1.0F);
    works[1].flags &= ~WORLD_TESTED;
    world_collect_near_players();
    CHECK_STR(found(), "t0");
    /* collect_all takes them whatever their flags */
    world_collect_all();
    CHECK_STR(found(), "t1 t0");
}

TEST(a_turned_objects_center_turns)
{
    setup();
    setup_land(0, 0);
    start_land();
    world_set_near_radius(5.0F);
    /* a center 20 along x, turned a quarter about y, lies along -z */
    models[0].center.x = 20.0F;
    models[0].r = 1.0F;
    objects[0].ang[1] = 0x4000;
    world_add(0, task_n(0), &objects[0]);
    CHECK_INT(world_added[0].flags, WORLD_TURNED);
    camera.pos.z = -20.0F;
    world_collect_near_players();
    CHECK_STR(found(), "t0");
    camera.pos.z = 0.0F;
    camera.pos.x = 20.0F;
    world_collect_near_players();
    CHECK_STR(found(), "");
    /* unturned, the center is where the model says */
    world_added[0].flags = 0;
    world_collect_near_players();
    CHECK_STR(found(), "t0");
}

TEST(the_collect_keeps_128_objects)
{
    int i;

    setup();
    setup_land(0, 0);
    start_land();
    for (i = 0; i < 200; i++) {
        add_at(i, 0.0F, 1.0F);
    }
    world_collect_near_players();
    CHECK_INT(world_near_added_count, NEAR_ADDED);
    CHECK_INT(world_count, NEAR_ADDED);
    CHECK_PTR(world_objects[0].object, &objects[199]);
    CHECK_PTR(world_objects[NEAR_ADDED - 1].object, &objects[200 - NEAR_ADDED]);
    world_collect_all();
    CHECK_INT(world_near_added_count, NEAR_ADDED);
    CHECK_INT(world_count, NEAR_ADDED);
}

TEST(the_collect_takes_solid_and_liquid_land)
{
    setup();
    setup_land(6, 0);
    start_land();
    entries[0].center.x = 409.0F;
    entries[1].center.x = 410.0F;
    entries[2].flags = WORLD_WATER;
    entries[3].flags = WORLD_THICK_LIQUID;
    entries[4].flags = WORLD_HURTS | LAND_DRAWN;
    entries[5].flags = WORLD_SOLID;
    entries[5].center.x = -409.9F;
    world_collect_near_players();
    CHECK_STR(found(), "e0 e2 e3 e5");
    CHECK_INT(world_near_land_count, 4);
    CHECK_PTR(world_near_land[1].object, &objects[2]);
    CHECK_INT(world_objects[1].flags, WORLD_WATER);
    CHECK_PTR(world_objects[1].owner, NULL);
    world_collect_all();
    CHECK_STR(found(), "e0 e1 e2 e3 e5");
}

TEST(the_collect_measures_land_from_both_players)
{
    setup();
    setup_land(3, 0);
    start_land();
    player_work[0] = &player0;
    player_work[1] = &player1;
    player1.pos.y = 3000.0F;
    entries[0].center.y = 3049.0F;
    entries[1].center.y = 3050.0F;
    entries[2].center.y = 1.0F;
    world_collect_near_players();
    CHECK_STR(found(), "e0 e2");
}

TEST(the_collect_keeps_128_land_entries)
{
    setup();
    setup_land(200, 0);
    start_land();
    world_collect_near_players();
    CHECK_INT(world_near_land_count, NEAR_LAND);
    CHECK_INT(world_count, NEAR_LAND);
    world_collect_all();
    CHECK_INT(world_near_land_count, NEAR_LAND);
}

TEST(a_disabled_land_is_left_out)
{
    setup();
    start_land();
    add_at(0, 0.0F, 1.0F);
    world_disable_land();
    world_collect_near_players();
    CHECK_STR(found(), "t0");
    CHECK_INT(world_near_land_count, 0);
    world_collect_all();
    CHECK_STR(found(), "t0");
    world_enable_land();
    world_collect_near_players();
    CHECK_STR(found(), "t0 e0 e1 e2");
    /* kept entries aren't listed while disabled */
    world_disable_land();
    world_list_all();
    CHECK_STR(found(), "t0");
    world_list_near(0.0F, 0.0F, 0.0F, 10.0F);
    CHECK_STR(found(), "t0");
    world_enable_land();
    world_list_all();
    CHECK_STR(found(), "t0 e0 e1 e2");
}

TEST(no_land_no_land_entries)
{
    setup();
    world_lands[1][2] = NULL;
    start_land();
    world_land_enabled = TRUE;
    world_collect_all();
    CHECK_STR(found(), "");
    world_collect_near_players();
    CHECK_STR(found(), "");
}

/* ---- the lists ------------------------------------------------------------ */

TEST(the_list_near_a_point)
{
    setup();
    setup_land(3, 0);
    start_land();
    add_at(0, 50.0F, 10.0F);
    add_at(1, 0.0F, 1.0F);
    world_collect_all();
    /* a task's object within r + radius + 30: 10 + 5 + 30 */
    world_list_near(50.0F + 44.9F, 0.0F, 0.0F, 5.0F);
    CHECK_STR(found(), "t0");
    world_list_near(50.0F + 45.0F, 0.0F, 0.0F, 5.0F);
    CHECK_STR(found(), "");
    /* a land entry within its radius + radius */
    world_list_near(0.0F, 14.9F, 0.0F, 5.0F);
    CHECK_STR(found(), "t1 e0 e1 e2");
    world_list_near(0.0F, -15.0F, 0.0F, 5.0F);
    CHECK_STR(found(), "t1");
    CHECK_PTR(world_objects[0].owner, &tasks[1]);
    CHECK_INT(world_objects[0].flags, 101);
}

TEST(the_list_takes_only_kept_objects)
{
    setup();
    setup_land(2, 0);
    start_land();
    add_at(0, 0.0F, 1.0F);
    world_list_near(0.0F, 0.0F, 0.0F, 5.0F);
    CHECK_STR(found(), "");
    world_list_all();
    CHECK_STR(found(), "");
    world_collect_all();
    entries[0].flags = WORLD_HURTS;
    world_list_near(0.0F, 0.0F, 0.0F, 5.0F);
    CHECK_STR(found(), "t0 e0 e1");
    /* the kept copy is listed, not the land: a kept entry made dry since
     * still lists */
    world_near_land[1].flags = WORLD_HURTS;
    world_list_near(0.0F, 0.0F, 0.0F, 5.0F);
    CHECK_STR(found(), "t0 e0");
    world_list_all();
    CHECK_STR(found(), "t0 e0");
}

TEST(the_list_turns_a_turned_objects_center)
{
    setup();
    setup_land(0, 0);
    start_land();
    models[0].center.x = 20.0F;
    models[0].r = 1.0F;
    objects[0].ang[1] = 0x4000;
    world_add(0, task_n(0), &objects[0]);
    world_collect_all();
    world_list_near(0.0F, 0.0F, -20.0F, 0.0F);
    CHECK_STR(found(), "t0");
    world_list_near(51.0F, 0.0F, 0.0F, 0.0F);
    CHECK_STR(found(), "");
    world_list_near(0.0F, 0.0F, -50.9F, 0.0F);
    CHECK_STR(found(), "t0");
}

/* ---- the pool ------------------------------------------------------------- */

TEST(the_pool_lends_from_the_top)
{
    NJS_OBJECT *object;
    int i;

    setup();
    world_object_free_all();
    world_object_pool[255].model = &models[0];
    world_object_pool[255].child = &objects[0];
    world_object_pool[255].sibling = &objects[1];
    object = world_object_alloc();
    CHECK_PTR(object, &world_object_pool[255]);
    CHECK_PTR(object->model, NULL);
    CHECK_PTR(object->child, NULL);
    CHECK_PTR(object->sibling, NULL);
    CHECK_PTR(world_object_alloc(), &world_object_pool[254]);
    world_object_free(object);
    CHECK_PTR(world_object_alloc(), &world_object_pool[255]);
    for (i = 0; i < 254; i++) {
        world_object_alloc();
    }
    CHECK_PTR(world_object_pool[0].model, NULL);
    CHECK_PTR(world_object_alloc(), (NJS_OBJECT *)NULL);
    world_object_free(&world_object_pool[0]);
    CHECK_PTR(world_object_alloc(), &world_object_pool[0]);
    /* an object not of the pool frees nothing */
    world_object_free(&objects[0]);
    CHECK_PTR(world_object_alloc(), (NJS_OBJECT *)NULL);
}

/* ---- gravity -------------------------------------------------------------- */

TEST(gravity_straight_down)
{
    world_gravity.x = 3.0F;
    world_gravity_ang_x = 7;
    world_gravity_ang_z = 9;
    world_reset_gravity();
    CHECK_FLOAT(world_gravity.x, 0.0F);
    CHECK_FLOAT(world_gravity.y, -1.0F);
    CHECK_FLOAT(world_gravity.z, 0.0F);
    CHECK_INT(world_gravity_ang_x, 0);
    CHECK_INT(world_gravity_ang_z, 0);
}

TEST(gravity_tilts)
{
    world_tilt_gravity(0, 0);
    CHECK_NEAR(world_gravity.x, 0.0F, 1e-6F);
    CHECK_NEAR(world_gravity.y, -1.0F, 1e-6F);
    CHECK_NEAR(world_gravity.z, 0.0F, 1e-6F);
    CHECK_INT(world_gravity_ang_x, 0);
    CHECK_INT(world_gravity_ang_z, 0);
    /* an eighth about x pulls toward -z */
    world_tilt_gravity(0x2000, 0);
    CHECK_NEAR(world_gravity.x, 0.0F, 1e-6F);
    CHECK_NEAR(world_gravity.y, -0.70710678F, 1e-5F);
    CHECK_NEAR(world_gravity.z, -0.70710678F, 1e-5F);
    CHECK(abs(world_gravity_ang_x - 0x2000) <= 1);
    CHECK_INT(world_gravity_ang_z, 0);
    /* an eighth about z pulls toward +x */
    world_tilt_gravity(0, 0x2000);
    CHECK_NEAR(world_gravity.x, 0.70710678F, 1e-5F);
    CHECK_NEAR(world_gravity.y, -0.70710678F, 1e-5F);
    CHECK_NEAR(world_gravity.z, 0.0F, 1e-6F);
    CHECK_INT(world_gravity_ang_x, 0);
    CHECK(abs(world_gravity_ang_z - 0x2000) <= 1);
    /* both, the other way */
    world_tilt_gravity(-0x1000, -0x0800);
    CHECK(abs(world_gravity_ang_x + 0x1000) <= 1);
    CHECK(abs(world_gravity_ang_z + 0x0800) <= 1);
    CHECK_NEAR(world_gravity.x * world_gravity.x +
                   world_gravity.y * world_gravity.y +
                   world_gravity.z * world_gravity.z,
               1.0F, 1e-5F);
    CHECK(world_gravity.z > 0.0F);
    CHECK(world_gravity.x < 0.0F);
}

/* ---- the bounds ----------------------------------------------------------- */

TEST(the_bounds_of_each_act)
{
    static struct land_table other;
    static struct land_entry other_entries[1];

    setup();
    setup_land(4, 0);
    stage_act = 0x0100;
    /* a model's sphere, moved by its object */
    models[0].center.x = 1.0F;
    models[0].r = 7.0F;
    objects[0].pos[0] = 100.0F;
    entries[0].radius = 0.0F;
    /* a box's length, at its own center, turned */
    entries[1].radius = 3.0F;
    entries[1].size_y = 4.0F;
    entries[1].size_z = 12.0F;
    entries[1].center.x = 5.0F;
    objects[1].ang[1] = 0x4000;
    /* a sphere already sized is left */
    entries[2].radius = 6.0F;
    entries[2].center.x = 9.0F;
    objects[2].pos[0] = 50.0F;
    /* no model, left */
    objects[3].model = NULL;
    entries[3].radius = 0.0F;
    entries[3].size_y = 2.0F;
    entries[3].center.x = 9.0F;
    other_entries[0].object = &objects[4];
    other_entries[0].radius = 0.0F;
    models[4].r = 2.0F;
    models[4].center.y = 3.0F;
    objects[4].ang[0] = 0x4000;
    other.count = 1;
    other.entries = other_entries;
    world_lands[1][5] = &other;
    world_compute_bounds();
    CHECK_NEAR(entries[0].center.x, 101.0F, 1e-4F);
    CHECK_FLOAT(entries[0].radius, 7.0F);
    CHECK_FLOAT(entries[1].radius, 13.0F);
    CHECK_NEAR(entries[1].center.x, 0.0F, 1e-4F);
    CHECK_NEAR(entries[1].center.z, -5.0F, 1e-4F);
    CHECK_FLOAT(entries[2].radius, 6.0F);
    CHECK_FLOAT(entries[2].center.x, 9.0F);
    CHECK_FLOAT(entries[3].center.x, 9.0F);
    CHECK_FLOAT(entries[3].radius, 0.0F);
    /* act 5's too, turned about x */
    CHECK_FLOAT(other_entries[0].radius, 2.0F);
    CHECK_NEAR(other_entries[0].center.y, 0.0F, 1e-4F);
    CHECK_NEAR(other_entries[0].center.z, 3.0F, 1e-4F);
    /* and the land left is the last act's, which here is none */
    CHECK_PTR(world_land, NULL);
    world_lands[1][5] = NULL;
}

TEST(the_bounds_leave_the_last_acts_land)
{
    static struct land_table last;

    setup();
    setup_land(0, 0);
    stage_act = 0x0100;
    last.count = 0;
    world_lands[1][STAGE_ACTS - 1] = &last;
    world_compute_bounds();
    CHECK_PTR(world_land, &last);
    world_lands[1][STAGE_ACTS - 1] = NULL;
}
