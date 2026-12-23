/* modules/stg10/final.c: Final Egg's start of each act, its characters'
 * voices, each act's view and fog, and its light */
#include "check.h"

#include <ninja.h>
/* calls that write the hardware's registers, or the lights they keep */
#define njSetFogColor set_fog_color
#define njSetFogTable set_fog_table
#define njGenerateFogTable3 make_fog
#define njFogEnable fog_on
#define njSetDepthQueue set_queue
#define njCreateLight new_light
#define njDeleteLight delete_light
#define njSetLightDirection aim_light
#define njSetLightColor color_light
#define njSetLightIntensity set_light
#define njLightOn light_on
static void set_fog_color(Uint32 color);
static void set_fog_table(NJS_FOG_TABLE table);
static void make_fog(NJS_FOG_TABLE fog, Float near, Float far);
static void fog_on(void);
static void set_queue(Float near, Float far);
static void new_light(NJS_LIGHT *light, Int type);
static void delete_light(NJS_LIGHT *light);
static void aim_light(NJS_LIGHT *light, Float x, Float y, Float z);
static void color_light(NJS_LIGHT *light, Float r, Float g, Float b);
static void set_light(NJS_LIGHT *light, Float spc, Float dif, Float amb);
static void light_on(NJS_LIGHT *light);

#include "stg10/final.c"

#include "modules/b_chaos0/children.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

static int act, character, music, held_sound, voice, voices;
static Bool in_event;
static int resets, switches, zeros, picks, textures, relights, fogs;
static int saves, cleared, stepped, views, lights, deleted, aimed;
static Float fog_near, fog_far, clip_near, clip_far;
static NJS_LIGHT *last_light;

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(0x0a00 | act);
}

Bool event_in_control(void)
{
    return in_event;
}

int get_character(void)
{
    return character;
}

void stream_reset(void)
{
    resets++;
}

void stream_request_and_save_music(int number)
{
    CHECK(resets > 0); /* the last is stopped first */
    music = number;
}

void stream_request_voice(int number)
{
    voice = number;
    voices++;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    held_sound = se;
    return 0;
}

void switch_reset(void)
{
    switches++;
}

void zero_appear_reset(void)
{
    zeros++;
}

void color_door_pick(void)
{
    picks++;
}

void final_texture_start(void)
{
    textures++;
}

void light_load_act(void)
{
    relights++;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    stepped++;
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

void draw_control_clear(Uint32 flags)
{
    CHECK_INT((int)flags, NJD_CONTROL_3D_DEPTH_QUEUE);
    cleared++;
}

void camera_set_perspective(Angle ang)
{
    CHECK_INT(ang, NJM_DEG_ANG(60));
    views++;
}

void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    CHECK_INT((int)(a | b | c), 0);
}

void njClipZ(Float near, Float far)
{
    clip_near = near;
    clip_far = far;
}

static void set_queue(Float near, Float far)
{
    CHECK_FLOAT(near, -100.0F);
    CHECK_FLOAT(far, -500.0F);
}

static void set_fog_color(Uint32 color)
{
    CHECK_INT((int)color, (int)0xff000000);
}

static void make_fog(NJS_FOG_TABLE fog, Float near, Float far)
{
    CHECK_PTR(fog, final_fog);
    fog_near = near;
    fog_far = far;
}

static void set_fog_table(NJS_FOG_TABLE table)
{
    CHECK_PTR(table, final_fog);
}

static void fog_on(void)
{
    fogs++;
}

static void new_light(NJS_LIGHT *light, Int type)
{
    CHECK_PTR(light, &final_light);
    CHECK_INT(type, NJD_DIR_LIGHT);
    lights++;
}

static void delete_light(NJS_LIGHT *light)
{
    CHECK_PTR(light, &final_light);
    deleted++;
}

static void aim_light(NJS_LIGHT *light, Float x, Float y, Float z)
{
    CHECK_PTR(light, last_light);
    CHECK_FLOAT(x, 0.866025F);
    CHECK_FLOAT(y, -0.6F);
    CHECK_FLOAT(z, 0.0F);
    aimed++;
}

static void color_light(NJS_LIGHT *light, Float r, Float g, Float b)
{
    CHECK_PTR(light, last_light);
    CHECK_FLOAT(r, 0.9F);
    CHECK_FLOAT(g, 1.0F);
    CHECK_FLOAT(b, 0.4F);
}

static void set_light(NJS_LIGHT *light, Float spc, Float dif, Float amb)
{
    last_light = light;
    CHECK_FLOAT(spc, 0.0F);
    CHECK_FLOAT(dif, 1.0F);
    CHECK_FLOAT(amb, 0.2F);
}

static void light_on(NJS_LIGHT *light)
{
    CHECK_PTR(light, &final_light);
    CHECK_INT(aimed, 1); /* set up by now */
    lights += 10;
}

/* a task of a step in an act, not yet stepped */
static void place(void (*step)(struct task *task), int number, int who)
{
    children_begin();
    act = number;
    character = who;
    in_event = FALSE;
    music = held_sound = voice = -1;
    voices = resets = switches = zeros = picks = textures = relights = 0;
    fogs = saves = cleared = stepped = views = lights = deleted = aimed = 0;
    fog_near = fog_far = clip_near = clip_far = 0.0F;
    world_land_blocks = 0;
    last_light = NULL;
    task_create(TASK_WORK, 2, step);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the stage's music and sound of an act */
static const struct {
    int music, sound;
} acts[3] = {
    {MUSIC_FINALEG1, 979}, {MUSIC_FINALEG2, 985}, {MUSIC_FINALEG1, -1}};

/* ---- the stage ----------------------------------------------------------- */

TEST(each_act_starts_with_its_music)
{
    int i;

    for (i = 0; i < 3; i++) {
        place(final_step, i, CHARACTER_KNUCKLES);
        run(1);
        CHECK_INT(IT->mode, FINAL_RUN);
        CHECK_INT(music, acts[i].music);
        CHECK_INT(held_sound, acts[i].sound);
        CHECK_INT(resets, 1);
        CHECK_INT(switches, 1);
        CHECK_INT(textures, 1);
        CHECK_INT(zeros, i == 0);
        CHECK_INT(relights + picks, 0);
        CHECK_INT(world_land_blocks, i == 2 ? -1 : 0);
        CHECK_INT(made, i == 2 ? 2 : 1);
        run(3);
        CHECK_INT(resets, 1);
    }
    CHECK(children[1].task.step == gacha_robot_list_step);
}

TEST(a_later_act_only_resets_the_switches)
{
    place(final_step, 3, CHARACTER_SONIC);
    run(1);
    CHECK_INT(IT->mode, FINAL_RUN);
    CHECK_INT(switches, 1);
    CHECK_INT(resets + textures, 0);
    act = 4;
    run(1);
    CHECK_INT(switches, 1);
    CHECK_INT(relights, 0);
    CHECK_INT(final_act_then, 4);
}

TEST(amys_act_0_waits_for_its_event)
{
    place(final_step, 0, CHARACTER_AMY);
    in_event = TRUE;
    run(1);
    CHECK_INT(IT->mode, FINAL_WAIT);
    CHECK_INT(picks, 1);
    CHECK_INT(zeros, 1);
    run(5);
    CHECK_INT(resets, 0);
    in_event = FALSE;
    run(1);
    CHECK_INT(IT->mode, FINAL_RUN);
    CHECK_INT(music, MUSIC_FINALEG1);
    run(1);
    CHECK_INT(resets, 1);
}

TEST(a_new_act_starts_once)
{
    int i;

    for (i = 0; i < 3; i++) {
        place(final_step, 3, CHARACTER_KNUCKLES);
        run(1);
        act = i;
        run(1);
        CHECK_INT(relights, 1);
        CHECK_INT(music, acts[i].music);
        CHECK_INT(held_sound, acts[i].sound);
        run(2);
        CHECK_INT(relights, 1);
        CHECK_INT(resets, 1);
    }
    IT->mode = FINAL_END;
    act = 0;
    run(1);
    CHECK_INT(relights, 1);
}

/* ---- the voices ---------------------------------------------------------- */

TEST(act_2_has_voices_for_two)
{
    int who;

    for (who = CHARACTER_SONIC; who <= CHARACTER_BIG; who++) {
        place(final_step, 2, who);
        run(1);
        CHECK_INT(made,
                  who == CHARACTER_SONIC || who == CHARACTER_E102 ? 3 : 2);
        if (who == CHARACTER_SONIC) {
            CHECK(children[2].task.step == final_sonic_voice_step);
        } else if (who == CHARACTER_E102) {
            CHECK(children[2].task.step == final_e102_voice_step);
        }
    }
}

TEST(e102_hears_two_voices)
{
    place(final_e102_voice_step, 2, CHARACTER_E102);
    run(180);
    CHECK_INT(voices, 0);
    run(1);
    CHECK_INT(voices, 1);
    CHECK_INT(voice, 450);
    run(239);
    CHECK_INT(voices, 1);
    run(1);
    CHECK_INT(voices, 2);
    CHECK_INT(voice, 449);
    CHECK_INT(killed, 0);
    run(1);
    CHECK_INT(killed, 1);
}

TEST(sonic_hears_one_voice_three_times_once)
{
    int i;

    final_voices_heard = FALSE;
    place(final_sonic_voice_step, 2, CHARACTER_SONIC);
    run(1);
    CHECK_INT(final_voices_heard, TRUE);
    run(119);
    CHECK_INT(voices, 0);
    run(1);
    CHECK_INT(voices, 1);
    CHECK_INT(voice, 445);
    for (i = 2; i <= 3; i++) {
        run(419);
        CHECK_INT(voices, i - 1);
        run(1);
        CHECK_INT(voices, i);
    }
    CHECK_INT(killed, 0);
    run(1);
    CHECK_INT(killed, 1);
    place(final_sonic_voice_step, 2, CHARACTER_SONIC); /* a retry */
    run(2);
    CHECK_INT(killed, 1);
    CHECK_INT(voices, 0);
    final_voices_heard = FALSE;
}

/* ---- the sky ------------------------------------------------------------- */

TEST(each_act_has_its_fog)
{
    static const struct {
        int fogs;
        Float near, far, clip;
    } views_of[7] = {{1, -800.0F, -1200.0F, -1400.0F},
                     {1, -400.0F, -800.0F, -1000.0F},
                     {1, -400.0F, -600.0F, -600.0F},
                     {0, 0.0F, 0.0F, 0.0F},
                     {0, 0.0F, 0.0F, 0.0F},
                     {0, 0.0F, 0.0F, 0.0F},
                     {0, 0.0F, 0.0F, 0.0F}};
    int i, first;

    for (i = 0; i < 7; i++) {
        for (first = 0; first < 2; first++) {
            place(final_sky_step, first ? i : 9, CHARACTER_SONIC);
            run(1);
            if (!first) { /* it comes to the act later */
                CHECK_INT(views, 0);
                act = i;
                run(1);
            }
            CHECK_INT(views, i < 6);
            CHECK_INT(fogs, views_of[i].fogs);
            CHECK_FLOAT(fog_near, views_of[i].near);
            CHECK_FLOAT(fog_far, views_of[i].far);
            CHECK_FLOAT(clip_near, views_of[i].fogs ? -3.0F : 0.0F);
            CHECK_FLOAT(clip_far, views_of[i].clip);
            CHECK_INT(SKY_VARS(IT)->act, i);
            CHECK_INT(IT->mode, SKY_RUN);
            views = 0;
            run(3);
            CHECK_INT(views, 0);
            CHECK_INT(stepped, first ? 4 : 5);
            CHECK_INT(cleared, stepped);
        }
    }
}

TEST(the_sky_ends_in_any_other_mode)
{
    int mode, i;

    for (mode = SKY_END; mode <= SKY_END + 1; mode++) {
        for (i = 0; i < 7; i++) {
            place(final_sky_step, i, CHARACTER_SONIC);
            IT->mode = (Sint8)mode;
            run(1);
            CHECK_INT(killed, 1);
            CHECK_INT(stepped, 1);
            CHECK_INT(views, 0);
        }
    }
}

/* ---- the light ----------------------------------------------------------- */

TEST(the_light_shines_down_the_stage)
{
    place(final_light_step, 0, CHARACTER_SONIC);
    run(1);
    CHECK_INT(lights, 11);
    CHECK_PTR(last_light, &final_light);
    CHECK_INT(IT->mode, LIGHT_RUN);
    run(2);
    CHECK_INT(lights, 11);
    CHECK_PTR(last_light, &dir_light);
    CHECK_INT(aimed, 3);
    TASK->destructor(TASK);
    CHECK_INT(deleted, 1);
    CHECK_INT(killed, 0);
    IT->mode = LIGHT_END;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(aimed, 3);
}
