/* modules/b_chaos7/chaos7.c: the stage's modes, the floor on the sea, the
 * music's wait and the sky */
#include "check.h"

#include <ninja.h>

void set_fog_color(Uint32 c);
void set_fog_table(NJS_FOG_TABLE fog);
void set_intensity(NJS_LIGHT *l, Float spc, Float dif, Float amb);
void set_light_color(NJS_LIGHT *l, Float r, Float g, Float b);
void set_direction(NJS_LIGHT *l, Float x, Float y, Float z);
Sint32 release_texture(NJS_TEXLIST *texlist);
#define njSetFogColor set_fog_color
#define njSetFogTable set_fog_table
#define njSetLightIntensity set_intensity
#define njSetLightColor set_light_color
#define njSetLightDirection set_direction
#define njReleaseTexture release_texture
#include "b_chaos7/chaos7.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

struct texture_pvm chaos7_fight_pvms[3];
struct task_work *camera_work;
struct task *stage_task;

static NJS_MATRIX stack[16];
static struct task_work hero, view;
static struct player record;
static NJS_OBJECT ground;
static NJS_MODEL model, sea_model;
static NJS_MATERIAL sea_material;
static NJS_TEXLIST loaded_list;
static int act, event, stepped, dropped, clips, sounds, chaoses, places;
static int destroyed, supers, resets, asked, stream_ends, released, loads;
static int removes, frees, gone, downs, near, sources, palettes;
static char *loaded;
static int fogs, saves, skies, seas, no_clips, depths;
static Uint32 back_color, fog_color;
static Float fog_near, fog_far, intensity[3], light_color[3], direction[3];
static NJS_POINT3 sky_at, sea_at;

Uint16 stage_get_stage_act(void)
{
    return (Uint16)act;
}

Bool event_in_control(void)
{
    return event;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, &children[0].task);
    return task_create(flags, 0, step);
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    stepped++;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    dropped++;
}

void task_destroy(struct task *task)
{
    (void)task;
    destroyed++;
}

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    CHECK_FLOAT(f, -5000.0F);
    clips++;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 0x409);
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    sounds++;
    return 0;
}

void chaos_start(void)
{
    chaoses++;
}

void chaos7_place_boss(struct task *task, int place)
{
    CHECK(task->step == chaos7_boss_step);
    CHECK_INT(place, 0);
    places++;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_SUPER);
    supers++;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &record;
}

void player_down(int player)
{
    CHECK_INT(player, 0);
    downs++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_FLOAT(radius, 80.0F);
    return near;
}

void stream_reset(void)
{
    resets++;
}

void stream_request_and_save_music(int music)
{
    CHECK_INT(resets, 1);
    asked = music;
}

void stream_destroy(void)
{
    stream_ends++;
}

Bool light_read_disc_sources(Uint16 stage, int lit)
{
    CHECK_INT(stage, STAGE_CHAOS7);
    sources = lit;
    return TRUE;
}

Bool light_read_disc_palettes(Uint16 stage, int lit)
{
    CHECK_INT(stage, STAGE_CHAOS7);
    palettes = lit;
    return TRUE;
}

Sint32 release_texture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &chaos7_breath_texlist);
    CHECK_INT(loads, 0);
    released++;
    return 1;
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK(texlist == &loaded_list || texlist == &chaos7_breath_texlist);
    loaded = name;
    loads++;
}

NJS_OBJECT *world_object_alloc(void)
{
    return &ground;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT((int)flags, WORLD_LARGE | WORLD_MOVES);
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &ground);
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &ground);
    removes++;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &ground);
    frees++;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    gone++;
}

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    CHECK(col1 == col2);
    CHECK(col1 == col3);
    back_color = col1;
}

void set_fog_color(Uint32 c)
{
    fog_color = c;
}

void set_fog_table(NJS_FOG_TABLE fog)
{
    CHECK_PTR(fog, chaos7_fog);
}

void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f)
{
    CHECK_PTR(fog, chaos7_fog);
    fog_near = n;
    fog_far = f;
}

void set_intensity(NJS_LIGHT *l, Float spc, Float dif, Float amb)
{
    CHECK_PTR(l, &dir_light);
    intensity[0] = spc;
    intensity[1] = dif;
    intensity[2] = amb;
}

void set_light_color(NJS_LIGHT *l, Float r, Float g, Float b)
{
    CHECK_PTR(l, &dir_light);
    light_color[0] = r;
    light_color[1] = g;
    light_color[2] = b;
}

void set_direction(NJS_LIGHT *l, Float x, Float y, Float z)
{
    CHECK_PTR(l, &dir_light);
    direction[0] = x;
    direction[1] = y;
    direction[2] = z;
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_control_set(Uint32 control)
{
    CHECK(control == NJD_CONTROL_3D_NO_CLIP_CHECK);
    no_clips++;
}

void draw_control_clear(Uint32 control)
{
    depths += control == NJD_CONTROL_3D_DEPTH_QUEUE;
}

void draw_tree(NJS_OBJECT *object)
{
    if (object == &chaos7_sky_object) {
        sky_at = placed(0.0F, 0.0F, 0.0F);
        skies++;
    } else {
        CHECK_PTR(object, &sea_object);
        sea_at = placed(0.0F, 0.0F, 0.0F);
        seas++;
    }
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&record, 0, sizeof record);
    memset(&view, 0, sizeof view);
    memset(chaos7_fight_pvms, 0, sizeof chaos7_fight_pvms);
    player_work[0] = &hero;
    camera_work = &view;
    sea_model.mats = &sea_material;
    sea_object.model = &sea_model;
    act = STAGE_ACT(STAGE_CHAOS7, 0);
    event = FALSE;
    chaos7_won = 0;
    stepped = dropped = clips = sounds = chaoses = places = 0;
    destroyed = supers = resets = stream_ends = released = loads = 0;
    removes = frees = gone = downs = near = 0;
    fogs = saves = skies = seas = no_clips = depths = 0;
    asked = -1;
    loaded = NULL;
    task_create(TASK_WORK, 0, step);
    stage_task = &children[0].task;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(the_first_act_starts_its_floor_and_boss)
{
    begin(chaos7_step);
    chaos7_part_2 = 1;
    step(1);
    CHECK_INT(clips, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(chaoses, 1);
    CHECK_INT(places, 1);
    CHECK_INT(chaos7_part_2, 0);
    CHECK_INT(made, 3);
    CHECK(children[1].task.step == sea_floor_step);
    CHECK(children[2].task.step == chaos7_boss_step);
    CHECK_INT(CHILD(0)->mode, CHAOS7_OPENING);
    begin(chaos7_step);
    act = STAGE_ACT(STAGE_CHAOS7, 1);
    step(3);
    CHECK_INT(made, 1);
    CHECK_INT(CHILD(0)->mode, CHAOS7_START);
}

TEST(the_opening_waits_for_its_events)
{
    begin(chaos7_step);
    step(1);
    event = TRUE;
    hero.pos.y = -5.0F;
    step(50);
    CHECK_INT(CHILD(0)->mode, CHAOS7_OPENING);
    CHECK_FLOAT(hero.pos.y, 0.0F);
    CHECK_INT(stepped, 50);
    event = FALSE;
    hero.pos.y = 5.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, CHAOS7_OPENING_END);
    CHECK_FLOAT(hero.pos.y, 5.0F);
    step(1);
    CHECK_INT(CHILD(0)->mode, CHAOS7_OPENING_END);
    event = TRUE;
    hero.pos.y = -5.0F;
    step(3);
    CHECK_INT(CHILD(0)->mode, CHAOS7_OPENING_END);
    CHECK_FLOAT(hero.pos.y, 0.0F);
    event = FALSE;
    CHECK_INT(dropped, 0);
    step(1);
    CHECK_INT(CHILD(0)->mode, CHAOS7_FIGHT);
    CHECK_INT(dropped, 1);
}

TEST(an_opening_with_no_events_takes_four_steps)
{
    begin(chaos7_step);
    step(4);
    CHECK_INT(CHILD(0)->mode, CHAOS7_OPENING_END);
    step(1);
    CHECK_INT(CHILD(0)->mode, CHAOS7_FIGHT);
}

TEST(the_fight_loads_its_textures_and_tasks)
{
    static char first[] = "FIRST", second[] = "SECOND";

    begin(chaos7_fight_start);
    chaos7_fight_pvms[0].name = first;
    chaos7_fight_pvms[1].name = second;
    chaos7_fight_pvms[0].texlist = chaos7_fight_pvms[1].texlist = &loaded_list;
    chaos7_won = 1;
    step(1);
    CHECK_INT(released, 1);
    CHECK_INT(loads, 2);
    CHECK_PTR(loaded, second);
    CHECK_INT(chaos7_won, 0);
    CHECK_INT(made, 4);
    CHECK(children[2].task.step == chaos7_fight_step);
    CHECK_INT(CHILD(3)->mode, MUSIC_CHAOS_P1);
    STEP_CHILD(1);
    CHECK_INT(supers, 0);
    STEP_CHILD(1);
    CHECK_INT(supers, 1);
    CHECK_INT(destroyed, 1);
}

TEST(music_waits_sixty_steps)
{
    int i;

    begin(chaos7_step);
    chaos7_part_2_start();
    CHECK_INT(stream_ends, 1);
    CHECK_INT(sources, 1);
    CHECK_INT(palettes, 1);
    CHECK_INT(released, 1);
    CHECK_INT(strcmp(loaded, "CHAOS7_0BREATH2ND"), 0);
    for (i = 0; i < 60; i++) {
        STEP_CHILD(1);
    }
    CHECK_INT(asked, -1);
    STEP_CHILD(1);
    CHECK_INT(asked, MUSIC_CHAOS_P2);
    CHECK_INT(destroyed, 1);
    chaos7_part_2_end();
    CHECK_INT(stream_ends, 2);
    CHECK_INT(sources, 0);
    CHECK_INT(palettes, 0);
}

TEST(the_fight_holds_him_out_of_the_sea)
{
    begin(chaos7_step);
    CHILD(0)->mode = CHAOS7_FIGHT;
    hero.pos.y = -3.0F;
    step(1);
    CHECK_FLOAT(hero.pos.y, 0.0F);
    CHECK_INT(stepped, 1);
    CHILD(0)->mode = CHAOS7_IDLE;
    hero.pos.y = -3.0F;
    step(1);
    CHILD(0)->mode = CHAOS7_STILL;
    step(1);
    CHECK_FLOAT(hero.pos.y, -3.0F);
    CHECK_INT(stepped, 1);
    CHECK_INT(stream_ends, 0);
    CHILD(0)->mode = CHAOS7_END;
    step(1);
    CHECK_INT(stream_ends, 1);
}

TEST(a_restart_starts_the_act_again)
{
    begin(chaos7_step);
    CHILD(0)->mode = CHAOS7_FIGHT;
    chaos7_restart();
    CHECK_INT(stream_ends, 1);
    CHECK_INT(dropped, 1);
    CHECK_INT(places, 1);
    CHECK_INT(CHILD(0)->mode, CHAOS7_OPENING);
}

static void begin_floor(void)
{
    begin(sea_floor_step);
    hero.pos.x = 10.0F;
    hero.pos.y = 20.0F;
    hero.pos.z = 30.0F;
    record.upgrades = (Sint16)PLAYER_SONIC_SUPER;
    sea_floor_object.model = &model;
    sea_floor_object.evalflags = 0xff;
}

TEST(the_floor_waits_and_then_follows_him)
{
    begin_floor();
    step(1);
    CHECK_FLOAT(ground.pos[0], 10.0F);
    CHECK_FLOAT(ground.pos[1], 0.0F);
    CHECK_FLOAT(ground.pos[2], 30.0F);
    CHECK_FLOAT(ground.scl[0], 1.0F);
    CHECK_PTR(ground.model, &model);
    CHECK_INT((int)ground.evalflags,
              0xff & ~(int)(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG));
    hero.pos.x = 500.0F;
    event = TRUE; /* these don't count */
    step(1000);
    event = FALSE;
    step(598);
    CHECK_FLOAT(ground.pos[0], 10.0F);
    near = TRUE;
    step(1);
    CHECK_FLOAT(ground.pos[0], 500.0F);
    CHECK_FLOAT(ground.pos[1], 0.0F);
    CHECK((CHILD(0)->flags & WORLD_TESTED) != 0);
    near = FALSE;
    hero.pos.z = -7.0F;
    step(1);
    CHECK_FLOAT(ground.pos[2], -7.0F);
    CHECK((CHILD(0)->flags & WORLD_TESTED) == 0);
}

TEST(the_floor_sinks_once_he_is_not_super)
{
    int i;

    begin_floor();
    record.upgrades = 0;
    step(660);
    CHECK_INT(CHILD(0)->mode, FLOOR_HOLD);
    step(1);
    CHECK_INT(CHILD(0)->mode, FLOOR_SINKING);
    step(10);
    CHECK_NEAR(ground.pos[1], -1.0F, 1e-3F);
    for (i = 10; downs == 0; i++) {
        step(1);
        CHECK(i < 200);
    }
    CHECK_NEAR((Float)i, 101.0F, 1.0F);
    chaos7_won = 1;
    downs = 0;
    step(5);
    CHECK_INT(downs, 0);
    CHECK_NEAR(ground.pos[1], -0.1F * (Float)i, 1e-2F);
}

TEST(the_floor_tests_him_every_second_step)
{
    begin_floor();
    step(661);
    CHECK_INT(CHILD(0)->mode, FLOOR_HOLD);
    record.upgrades = 0;
    step(1);
    CHECK_INT(CHILD(0)->mode, FLOOR_HOLD);
    step(1);
    CHECK_INT(CHILD(0)->mode, FLOOR_SINKING);
    begin_floor();
    record.upgrades = 0;
    chaos7_won = 1;
    step(2000);
    CHECK_INT(CHILD(0)->mode, FLOOR_HOLD);
}

TEST(the_floor_goes_with_the_act)
{
    begin_floor();
    sea_floor_destroy(&children[0].task);
    CHECK_INT(removes, 0);
    begin_floor();
    step(1);
    act = STAGE_ACT(STAGE_CHAOS7, 1);
    step(1);
    CHECK_INT(gone, 1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removes, 1);
    CHECK_INT(frees, 1);
    CHECK_INT(killed, 1);
}

TEST(the_sky_starts_its_acts_light)
{
    begin(chaos7_sky_step);
    view.pos.x = 100.0F;
    view.pos.y = 200.0F;
    view.pos.z = 300.0F;
    step(1);
    CHECK(back_color == 0xff467882U);
    CHECK(fog_color == 0xff19cec9U);
    CHECK_FLOAT(fog_near, -3500.0F);
    CHECK_FLOAT(fog_far, -4000.0F);
    CHECK_FLOAT(intensity[0], 0.8F);
    CHECK_FLOAT(intensity[1], 0.9F);
    CHECK_FLOAT(intensity[2], 0.2F);
    CHECK_FLOAT(light_color[2], 0.95F);
    CHECK_FLOAT(direction[1], -0.866025F);
    CHECK_INT(skies, 1);
    CHECK_INT(stepped, 1);
    CHECK_AT(sky_at, 100.0F, 0.0F, 300.0F);
    CHECK_INT(saves, 0);
    CHECK_INT(fogs, 1);
    CHECK_INT(no_clips, 1);
    CHECK_INT(depths, 1);
    begin(chaos7_sky_step);
    act = STAGE_ACT(STAGE_CHAOS7, 1);
    step(1);
    CHECK_INT(CHILD(0)->mode, SKY_MODE(1, SKY_DRAW));
    CHECK(back_color == 0xff000000U);
    CHECK(fog_color == 0);
    CHECK_FLOAT(fog_near, -300.0F);
    CHECK_FLOAT(fog_far, -5000.0F);
    CHECK_FLOAT(intensity[0], 0.0F);
    CHECK_FLOAT(intensity[1], 1.0F);
    CHECK_FLOAT(light_color[0], 0.1F);
    CHECK_FLOAT(direction[2], -0.384867F);
    CHECK_INT(skies, 1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(stream_ends, 1);
}

TEST(the_sea_bobs_and_plays_its_textures)
{
    int i;

    begin(chaos7_sky_step);
    for (i = 1; i <= 30; i++) {
        step(1);
        CHECK_INT((int)sea_material.attr_texId, 98 + (i % 14));
        CHECK_AT(sea_at, 0.0F, 5.0F * njSin(i * 0x100), 0.0F);
    }
    step(34);
    CHECK_NEAR(sea_at.y, 5.0F, 1e-3F);
}

TEST(the_sky_moves_to_a_new_act)
{
    begin(chaos7_sky_step);
    step(5);
    act = STAGE_ACT(STAGE_CHAOS7, 1);
    step(1);
    CHECK_INT(skies, 5);
    CHECK_INT(CHILD(0)->mode, SKY_MODE(1, SKY_LIGHT));
    step(3);
    CHECK_INT(skies, 8);
    act = STAGE_ACT(STAGE_CHAOS7, 0);
    step(1);
    CHECK_INT(skies, 8);
    CHECK_INT(CHILD(0)->mode, SKY_MODE(0, SKY_LIGHT));
    step(1);
    CHECK(fog_color == 0xff19cec9U);
}

TEST(off_the_stage_the_sky_resets)
{
    begin(chaos7_sky_step);
    step(5);
    act = STAGE_ACT(STAGE_CHAOS7 + 1, 0);
    step(1);
    CHECK_INT(skies, 5);
    CHECK_INT(CHILD(0)->mode, SKY_MODE(SKY_NO_ACT, SKY_LIGHT));
    CHECK_INT(saves, 0);
}
