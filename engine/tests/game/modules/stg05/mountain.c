/* modules/stg05/mountain.c: Red Mountain's acts and what each starts, the
 * way from act 0 to act 1, Knuckles' tutorial, the sky, the clouds, act 2's
 * updraft, and the light's and the carrier's tests */
#include "check.h"

#include <ninja.h>

/* the SDK's own, which the link has, taken by the test */
#define njSetConstantMaterial take_material
#define njDrawSprite2D take_sprite
#define njSetLightDirection take_light
#define njSetFogColor take_fog_color
#define njGenerateFogTable3 take_fog
#define njSetFogTable take_fog_table
#define njFogEnable take_fog_on
#define njFogDisable take_fog_off

static void take_material(NJS_ARGB *material);
static void take_sprite(NJS_SPRITE *sprite, Int frame, Float depth,
                        Uint32 attr);
static void take_light(NJS_LIGHT *light, Float x, Float y, Float z);
static void take_fog_color(Uint32 color);
static void take_fog(NJS_FOG_TABLE table, Float near, Float far);
static void take_fog_table(NJS_FOG_TABLE table);
static void take_fog_on(void);
static void take_fog_off(void);

#include "stg05/mountain.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT_FOR
#include "modules/b_chaos0/fight.h"

#include "modules/b_chaos0/children.h"

#define STAGE_TASK (&children[0].task)
#define BODY CHILD(0)

static NJS_MATRIX stack[16];
static Uint16 stage;
static int character, objects_out, prints;
static Bool event_on, editing, near_player, in_view, stage_textures, fogged;
static struct task_work view;
static NJS_OBJECT world_object;
static Sint32 world_flags;
static Float range;
static struct drawn {
    NJS_MODEL *model;
    NJS_POINT3 at, x;
    Float radius, center_x;
    NJS_COLOR *uvs;
} drawn[24];
static int draws;
static NJS_TEXLIST *texture;
static NJS_ARGB materials[4];
static int material_count;
static struct {
    Float x, y, depth;
    Int frame;
} prompts[8];
static NJS_VECTOR lit;
static int winds[2], wind_volume[2];
static NJS_MODEL models[6];
static NJS_MESHSET cloud_mesh;
static PDS_PERIPHERAL pad;

/* ---- the fakes -------------------------------------------------------------
 */

static void take_material(NJS_ARGB *material)
{
    materials[material_count++ & 3] = *material;
}

static void take_sprite(NJS_SPRITE *sprite, Int frame, Float depth, Uint32 attr)
{
    CHECK(prints < 8);
    CHECK_INT(attr, NJD_SPRITE_ALPHA);
    CHECK_PTR(sprite->tlist, &knuckles_tutorial_texlist);
    CHECK_FLOAT(sprite->sx, 1.0F);
    prompts[prints].x = sprite->p.x;
    prompts[prints].y = sprite->p.y;
    prompts[prints].depth = depth;
    prompts[prints].frame = frame;
    prints++;
}

static void take_light(NJS_LIGHT *light, Float x, Float y, Float z)
{
    CHECK_PTR(light, &dir_light);
    lit.x = x;
    lit.y = y;
    lit.z = z;
}

static void take_fog_color(Uint32 color)
{
    say("fog %x;", color);
}

static void take_fog(NJS_FOG_TABLE table, Float near, Float far)
{
    CHECK_PTR(table, mountain_fog);
    say("from %g to %g;", near, far);
}

static void take_fog_table(NJS_FOG_TABLE table)
{
    CHECK_PTR(table, mountain_fog);
}

static void take_fog_on(void)
{
    fogged = TRUE;
}

static void take_fog_off(void)
{
    fogged = FALSE;
}

Uint16 stage_get_stage_act(void)
{
    return stage;
}

int get_character(void)
{
    return character;
}

Bool event_in_control(void)
{
    return event_on;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, STAGE_TASK);
    say(step == cloud_step               ? "clouds;"
        : step == mountain_music_step    ? "music;"
        : step == mountain_idle_step     ? "idle;"
        : step == knuckles_wall_step     ? "wall;"
        : step == knuckles_tutorial_step ? "tutorial;"
                                         : "?;");
    return task_create(flags | TASK_WORK, 9, step);
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, STAGE_TASK);
    say("children;");
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, STAGE_TASK);
    say("no children;");
}

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    say("ends;");
}

void lava_anim_step(struct task *task)
{
    (void)task;
}

void rock_burst_create(void)
{
    say("bursts;");
}

void lens_create(NJS_POINT3 *pos)
{
    CHECK_FLOAT(pos->x, 0.0F);
    CHECK_FLOAT(pos->y, 10000.0F);
    CHECK_FLOAT(pos->z, 0.0F);
    say("sun;");
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    say("wind %d;", se);
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int steps)
{
    int k = se == SE_UPDRAFT;

    CHECK_INT(se, k ? SE_UPDRAFT : SE_WIND);
    CHECK_INT(id, k ? 555 : 666);
    CHECK_INT(priority, 1);
    CHECK_FLOAT(x, hero.pos.x);
    CHECK_FLOAT(y, 1.0F);
    CHECK_FLOAT(z, hero.pos.z);
    CHECK_INT(steps, 4);
    winds[k]++;
    wind_volume[k] = volume;
    return 0;
}

void sound_request_fx(int level)
{
    say("fx %d;", level);
}

void stream_reset(void)
{
    say("reset;");
}

void stream_destroy(void)
{
    say("silence;");
}

void stream_request_music(int music)
{
    say("track %d;", music - MUSIC_REDMNTN1);
}

void stage_end(Sint16 end)
{
    say("end %d;", end);
}

void world_change_act(Sint16 by)
{
    say("world %d;", by);
}

void placement_change_act(Sint16 by)
{
    say("objects %d;", by);
}

void camera_change_act(Sint16 by)
{
    say("camera %d;", by);
}

/* it changes the act, as the stage does */
void stage_change_act(Sint16 by)
{
    stage = (Uint16)(stage + by);
    say("act %d;", by);
}

void stage_place_player(struct task_work *work)
{
    CHECK_PTR(work, &hero);
    say("place;");
}

void light_load_act(void)
{
    say("light;");
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, STAGE_TASK);
    return editing;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_object, 0xaa, sizeof world_object);
    objects_out++;
    return &world_object;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_object);
    objects_out--;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, STAGE_TASK);
    CHECK_PTR(object, &world_object);
    world_flags = flags;
    say("in;");
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, STAGE_TASK);
    CHECK_PTR(object, &world_object);
    say("out;");
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &BODY->pos);
    range = radius;
    return near_player;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    *pos = hero.pos;
    return TRUE;
}

Bool texture_set_stage(void)
{
    return stage_textures;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture = list;
    return 0;
}

void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    say("back %x %x %x;", a, b, c);
}

static struct drawn *see(NJS_MODEL *model)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 ahead = {1.0F, 0.0F, 0.0F};
    struct drawn *d = &drawn[draws];

    CHECK(draws < 24);
    draws++;
    d->model = model;
    njCalcPoint(NULL, &origin, &d->at);
    njCalcPoint(NULL, &ahead, &d->x);
    return d;
}

void draw_model(NJS_MODEL *model)
{
    struct drawn *d = see(model);

    d->radius = model->r;
    d->center_x = model->center.x;
}

void draw_tree(NJS_OBJECT *object)
{
    struct drawn *d = see(object->model);

    if (object == &cloud_object) {
        d->uvs = object->model->meshsets->vertuv;
    }
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &dat_0caaed9c);
    CHECK_FLOAT(frame, carrier_frame);
    see(NULL);
}

void draw_divide_light(Float scale)
{
    CHECK_FLOAT(scale, 0.2F);
    say("dim;");
}

void draw_reset_light(void)
{
    say("undim;");
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, -3808.0F);
    CHECK_FLOAT(y, 1800.0F);
    CHECK_FLOAT(z, -2258.0F);
    CHECK_FLOAT(radius, 1000.0F);
    return in_view;
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return (x * x) + (y * y) + (z * z);
}

/* the console's truncates */
Float njRoundOff(Float n)
{
    return truncf(n);
}

/* ---- the setting --------------------------------------------------------- */

static void begin(int act, int who, void (*step)(struct task *task))
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&view, 0, sizeof view);
    memset(models, 0, sizeof models);
    memset(&pad, 0, sizeof pad);
    camera_work = &view;
    player_motion[0] = &boss_motion;
    per_info[1] = &pad;
    pad_records[0].on = 0;
    mountain_sky_0_object.model = &models[0];
    mountain_sky_1_object.model = &models[1];
    mountain_sky_2_object.model = &models[2];
    mountain_sky_3_object.model = &models[3];
    cloud_object.model = &models[4];
    models[4].meshsets = &cloud_mesh;
    dat_0ca754a8.model = &models[5];
    knuckles_wall_object[0].model = &models[5];
    stage = (Uint16)STAGE_ACT(STAGE_MOUNTAIN, act);
    character = who;
    recording_kind = RECORDING_OFF;
    event_on = editing = near_player = stage_textures = fogged = FALSE;
    in_view = TRUE;
    objects_out = prints = draws = material_count = 0;
    winds[0] = winds[1] = 0;
    updraft_level = 0;
    frame_step = 0;
    hud_hidden = 0;
    mountain_work = NULL;
    task_create(TASK_WORK, 1, step);
}

static void step(void)
{
    prints = draws = 0;
    STAGE_TASK->step(STAGE_TASK);
}

/* ---- the acts ------------------------------------------------------------ */

TEST(each_act_starts_its_fog_wind_and_tasks)
{
    static const struct {
        int act, who;
        const char *log;
        int track; /* the music's child */
        int music;
    } cases[] = {
        {0, CHARACTER_SONIC,
         "bursts;clouds;fog ffffffff;from -550 to -9600;sun;music;wind 946;", 3,
         MUSIC_REDMNTN1},
        {1, CHARACTER_SONIC,
         "clouds;fog ff000000;from -850 to -1200;music;wind 948;idle;", 3,
         MUSIC_REDMNTN2},
        {2, CHARACTER_KNUCKLES,
         "wall;clouds;fog ffffffff;from -500 to -5000;sun;music;wind 946;", 4,
         MUSIC_REDMNTN1},
        {2, CHARACTER_SONIC,
         "clouds;fog ffffffff;from -500 to -5000;sun;music;wind 946;", 3,
         MUSIC_REDMNTN1},
    };
    int i;

    for (i = 0; i < 4; i++) {
        begin(cases[i].act, cases[i].who, mountain_step);
        cloud_scroll_near = cloud_scroll_far = 55;
        step();
        CHECK_LOG(cases[i].log);
        CHECK_INT(BODY->mode, MOUNTAIN_RUN);
        CHECK_PTR(mountain_work, BODY);
        CHECK(fogged);
        CHECK_INT(cloud_scroll_near, 0);
        CHECK_INT(cloud_scroll_far, 0);
        CHECK_PTR(children[cases[i].track].task.step, mountain_music_step);
        CHECK_PTR(children[cases[i].track - 1].task.step, lava_anim_step);
        CHECK_INT(CHILD(cases[i].track)->mode, cases[i].music);
        CHECK_INT(CHILD(cases[i].track)->timer, 3);
    }
    begin(3, CHARACTER_SONIC, mountain_step);
    step();
    CHECK_LOG("");
    CHECK_INT(BODY->mode, MOUNTAIN_RUN);
}

TEST(tails_clears_it_at_once)
{
    begin(1, CHARACTER_TAILS, mountain_step);
    step();
    CHECK(strstr(fight_log, "end 1;") != NULL);
}

TEST(sonic_goes_on_from_act_0_at_its_exit)
{
    static const struct {
        int act, who;
        Float x, y, z;
        Bool goes;
    } cases[] = {{0, CHARACTER_SONIC, 19.9F, 0.0F, 0.0F, TRUE},
                 {0, CHARACTER_SONIC, 0.0F, -19.9F, 0.0F, TRUE},
                 {0, CHARACTER_SONIC, 0.0F, 0.0F, 20.1F, FALSE},
                 {0, CHARACTER_SONIC, 12.0F, 12.0F, 12.0F, FALSE},
                 {0, CHARACTER_KNUCKLES, 0.0F, 0.0F, 0.0F, FALSE},
                 {1, CHARACTER_SONIC, 0.0F, 0.0F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(cases[i].act, cases[i].who, mountain_step);
        BODY->mode = MOUNTAIN_RUN;
        hero.pos.x = -3667.0F + cases[i].x;
        hero.pos.y = cases[i].y;
        hero.pos.z = -2319.0F + cases[i].z;
        step();
        if (cases[i].goes) {
            CHECK_LOG("children;silence;world 1;objects 1;camera 1;act 1;"
                      "place;light;no children;clouds;fog ff000000;"
                      "from -850 to -1200;music;wind 948;idle;");
            CHECK_INT(stage, STAGE_ACT(STAGE_MOUNTAIN, 1));
        } else {
            CHECK_LOG("children;");
        }
    }
}

TEST(it_resumes_and_ends)
{
    begin(0, CHARACTER_SONIC, mountain_step);
    BODY->mode = MOUNTAIN_RESUME;
    step();
    CHECK_INT(BODY->mode, MOUNTAIN_RUN);
    BODY->mode = MOUNTAIN_END;
    mountain_work = BODY;
    step();
    CHECK_PTR(mountain_work, NULL);
    CHECK_INT(BODY->mode, MOUNTAIN_END);
    CHECK_LOG("");
}

TEST(its_track_starts_after_the_event_and_the_wait)
{
    int i;

    begin(0, CHARACTER_SONIC, mountain_music_step);
    BODY->mode = MUSIC_REDMNTN2;
    BODY->timer = 3;
    event_on = TRUE;
    for (i = 0; i < 10; i++) {
        step();
    }
    CHECK_INT(BODY->timer, 3);
    event_on = FALSE;
    for (i = 0; i < 3; i++) {
        step();
    }
    CHECK_LOG("");
    step();
    CHECK_LOG("reset;track 1;ends;");
    begin(0, CHARACTER_TAILS, mountain_music_step);
    step();
    CHECK_LOG("reset;ends;");
}

/* ---- Knuckles' tutorial -------------------------------------------------- */

#define PROMPTS (&children[1].task)
#define SLIDE CHILD(1)

static void step_tutorial(void)
{
    prints = 0;
    PROMPTS->step(PROMPTS);
}

static void begin_tutorial(void)
{
    begin(2, CHARACTER_KNUCKLES, mountain_step);
    hero.pos.x = -3147.0F;
    hero.pos.z = -1398.0F;
    knuckles_tutorial_create(STAGE_TASK);
    CHECK_LOG("tutorial;");
}

TEST(the_tutorial_runs_in_act_2_without_the_recorder)
{
    int k;

    for (k = 0; k < 5; k++) {
        begin(k < 3 ? k : 2, CHARACTER_KNUCKLES, mountain_step);
        recording_kind = k == 3   ? RECORDING_PLAY
                         : k == 4 ? RECORDING_RECORD
                                  : RECORDING_OFF;
        tutorial_on = TRUE;
        knuckles_tutorial_create(STAGE_TASK);
        CHECK_INT(tutorial_on, k == 2);
        CHECK_INT(hud_hidden, k == 2 ? -1 : 0);
        CHECK_INT(made, k == 2 ? 2 : 1);
    }
}

TEST(the_prompts_slide_in_from_both_sides)
{
    int steps;

    begin_tutorial();
    step_tutorial();
    CHECK_INT(prints, 2);
    CHECK_FLOAT(prompts[0].x, 320.0F + 576.0F);
    CHECK_FLOAT(prompts[0].y, 96.0F);
    CHECK_INT(prompts[0].frame, 0);
    CHECK_FLOAT(prompts[0].depth, -11.0F);
    CHECK_FLOAT(prompts[1].x, 320.0F - 576.0F);
    CHECK_FLOAT(prompts[1].y, 384.0F);
    CHECK_INT(prompts[1].frame, 1);
    CHECK_FLOAT(materials[0].a, 0.6F);
    CHECK_FLOAT(materials[0].g, 1.0F);
    CHECK_FLOAT(materials[1].a, 0.0F);
    step_tutorial();
    CHECK_FLOAT(prompts[0].x, 320.0F + 574.0F);
    step_tutorial();
    CHECK_FLOAT(prompts[0].x, 320.0F + 570.0F);
    CHECK_FLOAT(prompts[1].x, 320.0F - 570.0F);
    for (steps = 2; SLIDE->submode == TUTORIAL_IN; steps++) {
        step_tutorial();
        CHECK(steps < 100);
    }
    CHECK_INT(steps, 24);
    CHECK_FLOAT(prompts[0].x, 320.0F);
    CHECK_FLOAT(prompts[1].x, 320.0F);
    CHECK_INT(SLIDE->submode, TUTORIAL_SHOWN);
}

TEST(the_tutorial_holds_knuckles_near_its_middle)
{
    begin_tutorial();
    hero.pos.x += 300.0F;
    hero.pos.z += 400.0F;
    step_tutorial();
    CHECK_NEAR(hero.pos.x, -3147.0F + 36.0F, 0.05F);
    CHECK_NEAR(hero.pos.z, -1398.0F + 48.0F, 0.05F);
    hero.pos.x = -3147.0F - 59.0F;
    hero.pos.z = -1398.0F;
    step_tutorial();
    CHECK_NEAR(hero.pos.x, -3147.0F - 59.0F, 0.05F);
}

TEST(a_short_glide_flashes_the_second_prompt)
{
    int i;

    begin_tutorial();
    step_tutorial();
    hero.mode = KNUCKLES_GLIDE;
    for (i = 0; i < 60; i++) {
        step_tutorial();
    }
    CHECK_INT(SLIDE->timer, 60);
    CHECK_INT(SLIDE->submode, TUTORIAL_SHOWN);
    hero.mode = 0;
    for (i = 0; i < 60; i++) {
        step_tutorial();
        CHECK_INT(prompts[1].frame, 2);
    }
    step_tutorial();
    CHECK_INT(prompts[1].frame, 1);
    CHECK_INT(SLIDE->timer, 0);
    CHECK_LOG("");
}

TEST(a_long_glide_ends_the_tutorial)
{
    int i, steps;

    begin_tutorial();
    step_tutorial();
    hero.mode = KNUCKLES_GLIDE;
    for (i = 0; i < 60; i++) {
        step_tutorial();
    }
    CHECK_LOG("");
    step_tutorial();
    CHECK_LOG("sound c;");
    CHECK_INT(SLIDE->submode, TUTORIAL_OUT);
    step_tutorial();
    CHECK_FLOAT(prompts[0].x, 324.0F);
    CHECK_FLOAT(prompts[1].x, 316.0F);
    for (steps = 1; SLIDE->submode == TUTORIAL_OUT; steps++) {
        step_tutorial();
        CHECK(steps < 100);
    }
    CHECK_INT(steps, 17);
    CHECK_FLOAT(SLIDE->pos.x, 576.0F);
    CHECK_FLOAT(SLIDE->pos.z, -576.0F);
    CHECK_INT(hud_hidden, -1);
    step_tutorial();
    CHECK_INT(tutorial_on, FALSE);
    CHECK_INT(hud_hidden, 0);
    step_tutorial();
    CHECK_INT(prints, 0);
    CHECK_LOG("");
}

TEST(on_a_frames_later_steps_the_prompts_stay_as_drawn)
{
    begin_tutorial();
    step_tutorial();
    SLIDE->tick = 5;
    frame_step = 1;
    step_tutorial();
    CHECK_INT(prints, 0);
    CHECK_INT(SLIDE->tick, 5);
    frame_step = 0;
    step_tutorial();
    CHECK_INT(SLIDE->tick, 4);
}

/* ---- the solid model and Knuckles' wall ---------------------------------- */

TEST(the_solid_models_radius_sizes_it_in_the_world)
{
    static const struct {
        Float radius;
        Sint32 size;
    } cases[] = {{3.0F, WORLD_SMALL},   {3.1F, WORLD_MEDIUM},
                 {10.0F, WORLD_MEDIUM}, {10.1F, WORLD_LARGE},
                 {20.0F, WORLD_LARGE},  {20.1F, WORLD_HUGE}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(0, CHARACTER_SONIC, fun_0c91335e);
        BODY->pos.x = 5.0F;
        BODY->ang.z = 0x700;
        dat_0ca754a8.evalflags = 0xff;
        models[5].r = cases[i].radius;
        step();
        CHECK_LOG("in;");
        CHECK_INT(world_flags, cases[i].size | WORLD_SOLID);
        CHECK_PTR(world_object.model, &models[5]);
        CHECK_INT(world_object.evalflags, 0xfc);
        CHECK_FLOAT(world_object.pos[0], 5.0F);
        CHECK_INT(world_object.ang[2], 0x700);
        CHECK_FLOAT(world_object.scl[1], 1.0F);
    }
}

TEST(the_solid_model_follows_its_task_and_draws)
{
    begin(0, CHARACTER_SONIC, fun_0c91335e);
    models[5].r = 9.0F;
    step();
    BODY->pos.y = 7.0F;
    BODY->ang.y = 0x4000;
    near_player = TRUE;
    step();
    CHECK_FLOAT(world_object.pos[1], 7.0F);
    CHECK_INT(world_object.ang[1], 0x4000);
    CHECK_FLOAT(range, 25.0F);
    CHECK(BODY->flags & WORLD_TESTED);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(drawn[0].at.y, 7.0F);
    CHECK_NEAR(drawn[0].x.z, -1.0F, 1e-4F);
    CHECK_PTR(texture, &obj_mountain_texlist);
    near_player = FALSE;
    texture = NULL;
    stage_textures = TRUE;
    step();
    CHECK(!(BODY->flags & WORLD_TESTED));
    CHECK_PTR(texture, NULL);
    fight_log[0] = 0;
    STAGE_TASK->destructor(STAGE_TASK);
    CHECK_LOG("out;");
    CHECK_INT(objects_out, 0);
    begin(0, CHARACTER_SONIC, fun_0c91335e);
    editing = TRUE;
    step();
    step();
    STAGE_TASK->destructor(STAGE_TASK);
    CHECK_LOG("");
    CHECK_INT(draws, 1);
}

TEST(knuckles_wall_stands_at_the_origin_always_tested)
{
    begin(2, CHARACTER_KNUCKLES, knuckles_wall_step);
    BODY->pos.x = 5.0F;
    step();
    CHECK_LOG("in;");
    CHECK_INT(world_flags, WORLD_UNCLIMBABLE | WORLD_SOLID);
    CHECK_FLOAT(world_object.pos[0], 0.0F);
    CHECK_INT(world_object.evalflags, NJD_EVAL_BREAK);
    CHECK_PTR(world_object.model, &models[5]);
    CHECK(!(BODY->flags & WORLD_TESTED));
    step();
    CHECK(BODY->flags & WORLD_TESTED);
    STAGE_TASK->draw(STAGE_TASK);
    CHECK_INT(draws, 0);
    STAGE_TASK->destructor(STAGE_TASK);
    CHECK_LOG("out;");
    CHECK_INT(objects_out, 0);
    begin(2, CHARACTER_KNUCKLES, knuckles_wall_step);
    editing = TRUE;
    step();
    step();
    STAGE_TASK->destructor(STAGE_TASK);
    CHECK_LOG("");
    CHECK(!(BODY->flags & WORLD_TESTED));
}

/* ---- the sky ------------------------------------------------------------- */

TEST(the_sky_starts_and_draws_each_act)
{
    static const struct {
        const char *first, *next;
        Float x, y, z;
    } cases[] = {
        {"children;", "children;", 0.0F, 0.0F, 0.0F},
        {"back 0 0 0;children;", "children;", -500.0F, 700.0F, 3000.0F},
        {"", "", 0.0F, 100.0F, 0.0F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(i, CHARACTER_SONIC, mountain_sky_step);
        view.pos.y = 751.0F;
        BODY->scl.y = 0.5F;
        BODY->mode = (Sint8)(i * 3);
        models[0].r = 10.0F;
        models[0].center.x = 3.0F;
        step();
        CHECK_LOG(cases[i].first);
        CHECK_INT(BODY->mode, (i * 3) + 1);
        CHECK_INT(draws, 4);
        CHECK_PTR(drawn[0].model, &models[0]);
        CHECK_FLOAT(drawn[0].at.x, cases[i].x);
        CHECK_FLOAT(drawn[0].at.y, cases[i].y);
        CHECK_FLOAT(drawn[0].at.z, cases[i].z);
        CHECK_FLOAT(drawn[0].radius, 50.0F); /* so that it is never culled */
        CHECK_FLOAT(drawn[0].center_x, 15.0F);
        CHECK_FLOAT(models[0].r, 10.0F);
        CHECK_FLOAT(models[0].center.x, 3.0F);
        CHECK_PTR(drawn[3].model, &models[3]);
        CHECK_FLOAT(materials[0].r, 0.5F);
        CHECK_FLOAT(materials[0].a, 0.0F);
        CHECK(fogged);
        step();
        CHECK_LOG(cases[i].next);
        CHECK_INT(BODY->mode, (i * 3) + 1);
    }
}

TEST(act_1_shows_its_sky_only_high_up)
{
    begin(1, CHARACTER_SONIC, mountain_sky_step);
    BODY->mode = SKY_MODE(1, SKY_DRAW);
    view.pos.y = 750.0F;
    step();
    CHECK_INT(draws, 0);
    CHECK_LOG("children;fx 0;");
    begin(0, CHARACTER_SONIC, mountain_sky_step);
    frame_step = 1;
    step();
    CHECK_INT(draws, 0);
    CHECK_LOG("children;fx 0;");
}

TEST(a_new_act_resets_the_sky_and_starts_its_own)
{
    begin(0, CHARACTER_SONIC, mountain_sky_step);
    step();
    stage = STAGE_ACT(STAGE_MOUNTAIN, 1);
    fight_log[0] = 0;
    step();
    CHECK_LOG("no children;");
    CHECK_INT(BODY->mode, SKY_MODE(1, SKY_START));
    step();
    CHECK_INT(BODY->mode, SKY_MODE(1, SKY_DRAW));
    stage = STAGE_ACT(STAGE_MOUNTAIN, 2);
    step();
    CHECK_INT(BODY->mode, SKY_RESTART);
    step();
    CHECK_INT(BODY->mode, SKY_MODE(2, SKY_DRAW));
    stage = STAGE_ACT(STAGE_MOUNTAIN, 0);
    step();
    CHECK_INT(BODY->mode, SKY_RESTART);
    step();
    CHECK_INT(BODY->mode, SKY_MODE(0, SKY_DRAW));
    /* a start of another act becomes this one's */
    BODY->mode = SKY_MODE(2, SKY_START);
    step();
    CHECK_INT(BODY->mode, SKY_MODE(0, SKY_DRAW));
}

TEST(out_of_red_mountain_the_sky_resets)
{
    begin(0, CHARACTER_SONIC, mountain_sky_step);
    step();
    stage = STAGE_ACT(STAGE_MOUNTAIN + 1, 0);
    fight_log[0] = 0;
    step();
    CHECK_LOG("no children;");
    CHECK_INT(BODY->mode, 4 * SKY_MODES);
}

/* ---- the clouds ---------------------------------------------------------- */

TEST(the_clouds_scroll_at_two_speeds_and_wrap)
{
    int i;

    begin(0, CHARACTER_SONIC, cloud_step);
    cloud_scroll_near = 1;
    cloud_scroll_far = 1;
    for (i = 0; i < 4; i++) {
        cloud_uvs[i].color = 0x00100020U + ((Uint32)i << 16);
    }
    step();
    CHECK_INT(draws, 0);
    CHECK_INT(cloud_scroll_near, 1);
    step();
    CHECK_INT(cloud_scroll_near, 0);
    CHECK_INT(cloud_scroll_far, 8191);
    for (i = 0; i < 4; i++) {
        CHECK_INT(cloud_uvs_near[i].color, 0x00100020U + ((Uint32)i << 16));
        CHECK_INT(cloud_uvs_far[i].color,
                  0x00100000U + ((Uint32)i << 16) + 0x20 + 8191);
    }
    step();
    CHECK_INT(cloud_scroll_near, 8191);
    CHECK_INT(cloud_scroll_far, 8189);
    CHECK_INT(draws, 18);
    STAGE_TASK->destructor(STAGE_TASK);
}

TEST(the_clouds_lie_by_the_character_and_the_act)
{
    static const struct {
        int act, who;
        Float camera, near, far;
    } cases[] = {{0, CHARACTER_SONIC, 0.0F, 330.0F, 280.0F},
                 {2, CHARACTER_KNUCKLES, 0.0F, 0.0F, -50.0F},
                 {1, CHARACTER_SONIC, 800.1F, 700.0F, 680.0F},
                 {1, CHARACTER_KNUCKLES, 800.1F, 700.0F, 680.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(cases[i].act, cases[i].who, cloud_draw);
        view.pos.y = cases[i].camera;
        step();
        CHECK_INT(draws, 18);
        CHECK_FLOAT(drawn[0].at.y, cases[i].near);
        CHECK_PTR(drawn[0].uvs, cloud_uvs_near);
        CHECK_FLOAT(drawn[9].at.y, cases[i].far);
        CHECK_PTR(drawn[9].uvs, cloud_uvs_far);
        CHECK(fogged);
    }
    begin(1, CHARACTER_SONIC, cloud_draw);
    view.pos.y = 800.0F;
    step();
    CHECK_INT(draws, 0);
    CHECK(fogged);
    begin(0, CHARACTER_SONIC, cloud_draw);
    frame_step = 1;
    step();
    CHECK_INT(draws, 0);
}

TEST(nine_tiles_lie_round_the_camera)
{
    static const struct {
        Float camera, middle;
    } cases[] = {{0.0F, 0.0F},        {999.0F, 0.0F},       {1001.0F, 2000.0F},
                 {-999.0F, 0.0F},     {-1001.0F, -2000.0F}, {5100.0F, 6000.0F},
                 {-5100.0F, -6000.0F}};
    int i, k;

    for (i = 0; i < 7; i++) {
        begin(0, CHARACTER_SONIC, cloud_draw);
        view.pos.x = cases[i].camera;
        view.pos.z = -cases[i].camera;
        step();
        for (k = 0; k < 9; k++) {
            CHECK_FLOAT(drawn[k].at.x,
                        cases[i].middle + (2000.0F * (Float)((k % 3) - 1)));
            CHECK_FLOAT(drawn[k].at.z,
                        -cases[i].middle + (2000.0F * (Float)((k / 3) - 1)));
        }
    }
}

TEST(a_layer_is_shaded_by_how_near_the_camera_is)
{
    static const struct {
        Float above, near;
    } cases[] = {{0.0F, 0.8F},    {7.9F, 0.8F},  {-20.0F, 0.5F}, {20.0F, 0.5F},
                 {39.0F, 0.025F}, {41.0F, 0.0F}, {-500.0F, 0.0F}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(0, CHARACTER_SONIC, cloud_draw);
        BODY->pos.y = 330.0F;
        view.pos.y = 330.0F + cases[i].above;
        cloud_draw_layer(STAGE_TASK, &cloud_object);
        CHECK_NEAR(BODY->scl.y, cases[i].near, 1e-4F);
        CHECK_NEAR(materials[0].g, -(cases[i].near * 0.8F) - 0.2F, 1e-4F);
        CHECK_FLOAT(materials[1].g, 0.0F);
    }
}

/* ---- the updraft --------------------------------------------------------- */

static void begin_updraft(Float y, Float floor)
{
    begin(2, CHARACTER_KNUCKLES, mountain_sky_step);
    hero.pos.y = y;
    floor_near = floor;
}

TEST(the_updraft_lifts_and_pushes_who_flies_in_it)
{
    begin_updraft(101.0F, -200.0F); /* 50 below its top */
    updraft_level = 39;
    boss_motion.accel.y = -0.2F;
    boss_motion.accel.x = -0.05F;
    mountain_updraft();
    CHECK_INT(updraft_level, 40);
    CHECK_NEAR(boss_motion.accel.y, -0.2F + 0.3F, 1e-5F);
    CHECK_NEAR(boss_motion.accel.x, 0.05F, 1e-5F);
    /* rising, it is lifted by a quarter, and held to it */
    mountain_updraft();
    CHECK_NEAR(boss_motion.accel.y, 41.0F * 0.0075F * 0.25F, 1e-5F);
    CHECK_NEAR(boss_motion.accel.x, 0.1F, 1e-5F);
    CHECK_INT(winds[0], 2);
    CHECK_INT(winds[1], 2);
    CHECK_INT(wind_volume[0], 41 - 64);
    CHECK_INT(wind_volume[1], 41 - 64);
}

TEST(the_updraft_swells_in_it_and_fades_out_of_it)
{
    static const struct {
        Float y, floor;
        int before, after;
    } cases[] = {{101.0F, -200.0F, 89, 90}, {101.0F, -200.0F, 90, 90},
                 {151.0F, -200.0F, 10, 11}, {151.5F, -200.0F, 10, 6},
                 {151.5F, -200.0F, 3, 0},   {101.0F, 3.4F, 10, 11},
                 {101.0F, 3.6F, 10, 6},     {0.5F, -200.0F, 50, 1}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_updraft(cases[i].y, cases[i].floor);
        updraft_level = cases[i].before;
        boss_motion.accel.x = -1.0F;
        mountain_updraft();
        CHECK_INT(updraft_level, cases[i].after);
        if (cases[i].after == cases[i].before - 4 || cases[i].after == 0) {
            CHECK_FLOAT(boss_motion.accel.x, -1.0F); /* no push out of it */
        }
    }
}

TEST(deep_in_the_updraft_its_second_wind_is_still)
{
    begin_updraft(76.0F, -200.0F);
    mountain_updraft();
    CHECK_INT(winds[0], 1);
    CHECK_INT(winds[1], 0);
    begin_updraft(76.1F, -200.0F);
    mountain_updraft();
    CHECK_INT(winds[1], 1);
    begin_updraft(50.0F, 0.0F); /* near the ground it is out of it */
    mountain_updraft();
    CHECK_INT(winds[1], 1);
}

/* ---- the carrier and the light ------------------------------------------- */

TEST(the_carrier_shows_until_sonic_or_tails_clears_the_stage)
{
    static const struct {
        int who, sonic, tails;
        Bool shows;
    } cases[] = {{CHARACTER_SONIC, 0, 1, TRUE},
                 {CHARACTER_SONIC, 1, 0, FALSE},
                 {CHARACTER_TAILS, 1, 0, TRUE},
                 {CHARACTER_TAILS, 0, 1, FALSE},
                 {CHARACTER_KNUCKLES, 0, 0, FALSE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(0, cases[i].who, mountain_step);
        sonic_mountain_clear = (Sint8)cases[i].sonic;
        tails_mountain_clear = (Sint8)cases[i].tails;
        fun_0c913a20(0);
        CHECK_INT(draws, cases[i].shows);
        CHECK_LOG(cases[i].shows ? "dim;undim;" : "");
    }
    sonic_mountain_clear = tails_mountain_clear = 0;
}

TEST(the_carrier_plays_and_turns_by_the_pad)
{
    int i;

    begin(0, CHARACTER_SONIC, mountain_step);
    pad_records[0].on = PDD_DGT_KL;
    fun_0c913a20(0);
    CHECK_INT(carrier_ang, 136);
    CHECK_FLOAT(carrier_frame, 1.0F);
    CHECK_FLOAT(drawn[0].at.x, -3808.0F);
    CHECK_NEAR(drawn[0].x.x, -3807.8F, 1e-2F);
    CHECK_PTR(texture, &dat_0caaeea0);
    CHECK(fogged);
    pad_records[0].on = PDD_DGT_KR;
    fun_0c913a20(1); /* another mode draws none, but plays on */
    fun_0c913a20(1);
    CHECK_INT(draws, 1);
    CHECK_INT(carrier_ang, -136);
    for (i = 3; i < 30; i++) {
        fun_0c913a20(1);
    }
    CHECK_FLOAT(carrier_frame, 0.0F);
    in_view = FALSE;
    fun_0c913a20(0);
    CHECK_INT(draws, 1);
    CHECK(!fogged); /* it leaves the fog off */
}

TEST(the_light_points_down_ahead)
{
    begin(0, CHARACTER_SONIC, fun_0c913bc6);
    step();
    CHECK_NEAR(lit.x, 0.5F, 2e-3F);
    CHECK_NEAR(lit.y, -0.866F, 2e-3F);
    CHECK_NEAR(lit.z, 0.0F, 1e-4F);
    LIGHT(BODY)->yaw = 0x4000;
    step();
    CHECK_NEAR(lit.z, -0.5F, 2e-3F);
}

TEST(the_second_pad_turns_the_light)
{
    static const struct {
        Uint32 on;
        int pitch, yaw;
    } cases[] = {
        {PDD_DGT_TX, 16, 0},
        {PDD_DGT_TX | PDD_DGT_TL, 1, 0},
        {PDD_DGT_TX | PDD_DGT_TR, 256, 0},
        {PDD_DGT_TX | PDD_DGT_TL | PDD_DGT_TR, 257, 0},
        {PDD_DGT_TA, -16, 0},
        {PDD_DGT_TA | PDD_DGT_TL, -1, 0},
        {PDD_DGT_TA | PDD_DGT_TR, -256, 0},
        {PDD_DGT_TY, 0, 16},
        {PDD_DGT_TY | PDD_DGT_TL, 0, 1},
        {PDD_DGT_TY | PDD_DGT_TR, 0, 256},
        {PDD_DGT_TB, 0, -16},
        {PDD_DGT_TB | PDD_DGT_TL, 0, -1},
        {PDD_DGT_TB | PDD_DGT_TR, 0, -256},
        {PDD_DGT_TL | PDD_DGT_TR, 0, 0},
        {PDD_DGT_TX | PDD_DGT_TA | PDD_DGT_TY, 0, 16},
    };
    int i;

    begin(0, CHARACTER_SONIC, fun_0c913c6e);
    step();
    CHECK_NEAR(lit.x, -1.0F, 1e-4F);
    CHECK_NEAR(lit.y, 0.0F, 1e-4F);
    for (i = 0; i < 15; i++) {
        LIGHT(BODY)->pitch = 1000;
        LIGHT(BODY)->yaw = 2000;
        pad.on = cases[i].on;
        step();
        CHECK_INT(LIGHT(BODY)->pitch, 1000 + cases[i].pitch);
        CHECK_INT(LIGHT(BODY)->yaw, 2000 + cases[i].yaw);
    }
}
