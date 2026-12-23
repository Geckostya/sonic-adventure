/* modules/adv0100/egg_carrier.c: each act's start on the Egg Carrier, the
 * switch and the doorway that lead between them, and the transformation */
#include "check.h"

#include "adv0100/egg_carrier.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static int act, previous, character, start_mode, people, resets_of_player;
static int destroyed, resets, music, sources, palettes, entrance;
static int fades, faded_to, gone_to, sounds, held_sound, holds, switched;
static struct task *last_destroyed;
static Bool sunk, may_play, switch_on, in_doorway;
static int played[16];
static Float played_at[16], action_at, camera_at, clip;
static int actions;
static NJS_POINT3 action_x;

void task_destroy(struct task *task)
{
    last_destroyed = task;
    destroyed++;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)((STAGE_EGG_CARRIER << 8) | act);
}

Uint16 stage_get_previous_stage_act(void)
{
    return (Uint16)((STAGE_EGG_CARRIER << 8) | previous);
}

int get_character(void)
{
    return character;
}

Bool event_flag_check(int flag)
{
    return event_flags[flag];
}

Bool event_check_music(void)
{
    return may_play;
}

Bool egg_carrier_has_sunk(void)
{
    return sunk;
}

void egg_carrier_people_init(void)
{
    people++;
}

void camera_set_start_mode(Sint8 mode)
{
    start_mode = mode;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_RESET);
    resets_of_player++;
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 0.0F);
    CHECK_FLOAT(z, 0.0F);
}

int player_in_cylinder(NJS_POINT3 *pos, Float radius, Float height)
{
    CHECK_FLOAT(pos->x, -80.0F);
    CHECK_FLOAT(pos->y, 80.0F);
    CHECK_FLOAT(pos->z, 0.0F);
    CHECK_FLOAT(radius, 50.0F);
    CHECK_FLOAT(height, 20.0F);
    return in_doorway;
}

Bool light_read_disc_sources(Uint16 stage, int number)
{
    CHECK_INT(number, 0);
    sources = stage;
    return TRUE;
}

Bool light_read_disc_palettes(Uint16 stage, int number)
{
    CHECK_INT(number, 0);
    palettes = stage;
    return TRUE;
}

Bool switch_is_on(Uint32 id)
{
    CHECK_INT((int)id, 0);
    return switch_on;
}

void switch_set(Uint32 id, Bool on)
{
    CHECK_INT((int)id, 0);
    CHECK_INT(on, FALSE);
    switched++;
}

void stage_set_entrance(Sint8 number)
{
    entrance = number;
}

void stage_fade_to(Uint8 stage, Uint8 to)
{
    CHECK_INT(stage, STAGE_EGG_CARRIER);
    faded_to = to;
    fades++;
}

void story_go_to(int stage, int to)
{
    CHECK_INT(stage, STAGE_EGG_CARRIER);
    gone_to = to;
}

void stream_reset(void)
{
    resets++;
}

void stream_request_and_save_music(int number)
{
    CHECK_INT(resets, 1);
    music = number;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    played[sounds % 16] = se;
    played_at[sounds % 16] = change_frame;
    sounds++;
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(id, (int)(size_t)IT);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 2);
    held_sound = se;
    holds++;
    return 0;
}

void njClipZ(Float near, Float far)
{
    CHECK_FLOAT(near, -3.0F);
    clip = far;
}

Bool camera_play_action(NJS_CACTION *action, Float frame)
{
    CHECK_PTR(action, &egg_carrier_change_camera);
    CHECK_FLOAT(clip, -10000.0F);
    camera_at = frame;
    return TRUE;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &ec_transform_texlist);
    return 1;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &egg_carrier_change_action);
    action_at = frame;
    action_x = placed(1.0F, 0.0F, 0.0F);
    actions++;
}

/* a task of a step in an act, not yet stepped */
static void place(void (*step)(struct task *task), int number, int who)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(event_flags, 0, FLAG_COUNT);
    for (i = 0; i < FIELD_ACT_TASKS; i++) {
        field_act_tasks[i] = NULL;
    }
    act = number;
    character = who;
    previous = 0;
    start_mode = music = entrance = faded_to = gone_to = held_sound = -1;
    sources = palettes = -1;
    people = resets_of_player = destroyed = resets = 0;
    fades = sounds = holds = switched = actions = 0;
    sunk = switch_on = in_doorway = FALSE;
    may_play = TRUE;
    egg_carrier_sunk = FALSE;
    captain_switch_was = 0;
    task_create(TASK_WORK, 2, step);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the field task, its act started, on an Egg Carrier that has sunk or not */
static void begin(int number, int who, Bool down)
{
    place(egg_carrier_step, number, who);
    sunk = down;
    event_flags[FLAG_MONORAIL_CALLED] = 9;
    event_flags[FLAG_LIFT] = event_flags[FLAG_GATE] = 9;
    run(1);
    CHECK_INT(made, 1);
    run(1);
    CHECK_INT(IT->mode, FIELD_RUN);
}

/* each character with a story here, its transform flag and its lift's */
static const struct {
    int who, change, lift;
} stories[6] = {
    {CHARACTER_SONIC, FLAG_SONIC_EC_TRANSFORM, FLAG_SONIC_EC_EGG_LIFT},
    {CHARACTER_TAILS, FLAG_TAILS_EC_TRANSFORM, FLAG_TAILS_EC_EGG_LIFT},
    {CHARACTER_KNUCKLES, FLAG_KNUCKLES_EC_TRANSFORM, FLAG_KNUCKLES_EC_EGG_LIFT},
    {CHARACTER_AMY, FLAG_AMY_EC_TRANSFORM, FLAG_AMY_EC_EGG_LIFT},
    {CHARACTER_E102, FLAG_E102_EC_TRANSFORM, FLAG_E102_EC_EGG_LIFT},
    {CHARACTER_BIG, FLAG_BIG_EC_TRANSFORM, FLAG_BIG_EC_EGG_LIFT}};

/* ---- each act's start ---------------------------------------------------- */

TEST(the_field_starts_with_its_people)
{
    place(egg_carrier_step, 5, CHARACTER_SONIC);
    field_act_tasks[0] = TASK;
    sunk = TRUE;
    run(1);
    CHECK_INT(people, 1);
    CHECK_INT(start_mode, CAMERA_MODE_KNUCKLES);
    CHECK_INT(egg_carrier_sunk, TRUE);
    CHECK_PTR(field_act_tasks[0], NULL);
    CHECK_INT(FIELD_ACT(IT), 5);
    CHECK_INT(resets_of_player, 0);
    run(1);
    CHECK_INT(resets_of_player, 1);
    run(3);
    CHECK_INT(resets_of_player, 1);
    CHECK_INT(holds, 0); /* act 5 has no sound */
}

TEST(the_deck_flies_over_clouds)
{
    int number, down;

    for (number = 0; number < 3; number++) {
        for (down = 0; down < 2; down++) {
            begin(number, CHARACTER_SONIC, down);
            CHECK_INT(made, down ? 2 : 4);
            CHECK_INT(sources, down ? STAGE_BEACH : STAGE_EGG_CARRIER);
            CHECK_INT(palettes, sources);
            CHECK_INT(event_flags[FLAG_SONIC_EC_TRANSFORM], number > 0);
            CHECK_INT(event_flags[FLAG_MONORAIL_CALLED], number == 2 ? 9 : 0);
            if (down) {
                CHECK_PTR(field_act_tasks[0], NULL);
                CHECK_PTR(field_act_tasks[1], NULL);
            } else {
                CHECK(field_act_tasks[0]->step == egg_carrier_back_fire_step);
                CHECK(field_act_tasks[1]->step == egg_carrier_clouds_step);
            }
            run(1);
            CHECK_INT(held_sound, down ? 1064 : 1060);
            CHECK_INT(holds, 1);
        }
    }
}

TEST(the_deck_opens_with_each_story)
{
    int i, number, open;

    for (i = 0; i < 6; i++) {
        for (number = 0; number < 3; number++) {
            for (open = 0; open < 2; open++) {
                int lift = open ? LIFT_READY_NOW : LIFT_NO_COMMAND;
                int gate = open ? GATE_OPEN_NOW : GATE_SHUT_NOW;

                place(egg_carrier_step, number, stories[i].who);
                run(1);
                if (open) {
                    event_flags[stories[i].lift] = 1;
                } else { /* every other's */
                    int j;

                    for (j = 0; j < 6; j++) {
                        event_flags[stories[j].lift] = i != j;
                    }
                }
                event_flags[FLAG_LIFT] = event_flags[FLAG_GATE] = 9;
                run(1);
                CHECK_INT(event_flags[stories[i].change], number > 0);
                CHECK_INT(event_flags[FLAG_LIFT], number == 1 ? 9 : lift);
                CHECK_INT(event_flags[FLAG_GATE], number == 1 ? 9 : gate);
            }
        }
    }
}

TEST(a_new_act_ends_the_last_ones_tasks)
{
    struct task *clouds;

    begin(0, CHARACTER_SONIC, FALSE);
    clouds = field_act_tasks[1];
    act = 5;
    run(1);
    CHECK_INT(destroyed, 2);
    CHECK_PTR(last_destroyed, clouds);
    CHECK_PTR(field_act_tasks[0], NULL);
    CHECK_PTR(field_act_tasks[1], NULL);
    CHECK_INT(FIELD_ACT(IT), 5);
    CHECK_INT(resets_of_player, 2);
    act = 4;
    run(1);
    TASK->destructor(TASK);
    CHECK_INT(destroyed, 3);
    begin(4, CHARACTER_SONIC, FALSE);
    IT->mode = FIELD_END;
    run(1);
    CHECK_INT(destroyed, 1);
    CHECK_INT(resets_of_player, 2);
    CHECK_INT(IT->mode, FIELD_START);
}

/* ---- the music ----------------------------------------------------------- */

TEST(the_music_starts_after_11_steps)
{
    int number;

    for (number = 0; number < 7; number++) {
        int i;

        begin(number, CHARACTER_SONIC, FALSE);
        CHECK(children[1].task.step == music_step);
        for (i = 0; i < 10; i++) {
            STEP_CHILD(1);
        }
        CHECK_INT(resets + destroyed, 0);
        STEP_CHILD(1);
        CHECK_INT(music, number == 6 ? MUSIC_TITL_EGG : MUSIC_EGCARER1);
        CHECK_INT(destroyed, 1);
        CHECK_PTR(last_destroyed, &children[1].task);
    }
    begin(0, CHARACTER_SONIC, FALSE);
    may_play = FALSE; /* an event has its own */
    CHILD(1)->timer = 0;
    STEP_CHILD(1);
    CHECK_INT(resets, 0);
    CHECK_INT(destroyed, 1);
}

/* ---- the captain's room -------------------------------------------------- */

TEST(the_captains_switch_starts_the_change)
{
    begin(3, CHARACTER_SONIC, FALSE);
    CHECK_INT(switched, 1);
    run(1);
    CHECK_INT(held_sound, 1062);
    CHECK_INT(fades, 0);
    switch_on = TRUE;
    run(1);
    CHECK_INT(fades, 1);
    CHECK_INT(faded_to, 6);
    run(3);
    CHECK_INT(fades, 1);
    switch_on = FALSE;
    run(1);
    CHECK_INT(fades, 1);
    switch_on = TRUE;
    run(1);
    CHECK_INT(fades, 2);
    CHECK_INT(event_flags[FLAG_SONIC_EC_TRANSFORM], 0);
}

TEST(the_switch_of_the_sunken_ship_only_sets_a_flag)
{
    int i;

    for (i = 0; i < 6; i++) {
        begin(3, stories[i].who, TRUE);
        switch_on = TRUE;
        run(2);
        CHECK_INT(event_flags[stories[i].change], 1);
        switch_on = FALSE;
        run(1);
        switch_on = TRUE;
        run(1);
        CHECK_INT(event_flags[stories[i].change], 0);
        CHECK_INT(fades, 0);
    }
}

TEST(a_doorway_leads_to_the_captains_room)
{
    begin(4, CHARACTER_SONIC, FALSE);
    CHECK_PTR(field_act_tasks[0], &children[2].task);
    run(1);
    CHECK_INT(held_sound, 1062);
    STEP_CHILD(2);
    CHECK_INT(gone_to, -1);
    in_doorway = TRUE;
    STEP_CHILD(2);
    CHECK_INT(gone_to, 3);
    CHECK_INT(entrance, 1);
    gone_to = -1;
    STEP_CHILD(2);
    CHECK_INT(gone_to, -1);
}

/* ---- the transformation -------------------------------------------------- */

TEST(the_change_fades_to_the_other_shape)
{
    static const struct {
        int previous, who, to, entrance;
    } cases[] = {{0, CHARACTER_SONIC, 1, -1},   {0, CHARACTER_KNUCKLES, 2, -1},
                 {1, CHARACTER_SONIC, 0, -1},   {2, CHARACTER_KNUCKLES, 0, -1},
                 {3, CHARACTER_SONIC, 3, 0},    {4, CHARACTER_SONIC, 4, -1},
                 {5, CHARACTER_KNUCKLES, 5, -1}};
    int i;

    for (i = 0; i < 7; i++) {
        int flag = cases[i].who == CHARACTER_SONIC ? FLAG_SONIC_EC_TRANSFORM
                                                   : FLAG_KNUCKLES_EC_TRANSFORM;

        begin(6, cases[i].who, FALSE);
        previous = cases[i].previous;
        CHECK(field_act_tasks[0]->step == change_step);
        run(400);
        CHECK_INT(fades, 0);
        CHECK_INT(held_sound, 1063);
        run(1);
        CHECK_INT(fades, 1);
        CHECK_INT(faded_to, cases[i].to);
        CHECK_INT(entrance, cases[i].entrance);
        CHECK_INT(event_flags[flag], 1);
        run(5);
        CHECK_INT(fades, 1);
        CHECK_INT(event_flags[flag], 1);
    }
}

TEST(the_transformation_plays_forward)
{
    static const Float at[5] = {0.0F, 40.0F, 120.0F, 130.0F, 192.0F};
    int i;

    place(change_step, 6, CHARACTER_TAILS);
    run(1);
    CHECK_INT(IT->mode, CHANGE_FORWARD);
    CHECK_FLOAT(action_at, 0.0F);
    CHECK_FLOAT(camera_at, 0.0F);
    CHECK_FLOAT(clip, -3000.0F);
    CHECK_AT(action_x, -1.0F, 0.0F, 0.0F);
    run(456);
    CHECK_FLOAT(action_at, 228.0F);
    run(10);
    CHECK_FLOAT(action_at, 228.5F);
    CHECK_FLOAT(camera_at, 233.0F);
    run(100);
    CHECK_FLOAT(camera_at, 239.0F);
    CHECK_INT(sounds, 5);
    for (i = 0; i < 5; i++) {
        CHECK_INT(played[i], i ? 701 : 706);
        CHECK_FLOAT(played_at[i], at[i]);
    }
    CHECK_INT(actions, 567);
}

TEST(a_transformed_ship_goes_back)
{
    static const Float at[5] = {228.0F, 192.0F, 130.0F, 120.0F, 40.0F};
    int i;

    for (i = 0; i < 6; i++) {
        place(change_step, 6, stories[i].who);
        event_flags[stories[i].change] = 1;
        run(1);
        CHECK_INT(IT->mode, CHANGE_BACK);
    }
    CHECK_FLOAT(action_at, 229.0F);
    CHECK_FLOAT(camera_at, 0.0F);
    run(10);
    CHECK_FLOAT(action_at, 224.0F);
    CHECK_FLOAT(camera_at, 5.0F);
    run(500);
    CHECK_FLOAT(action_at, 0.0F);
    CHECK_FLOAT(camera_at, 239.0F);
    CHECK_INT(sounds, 5);
    for (i = 0; i < 5; i++) {
        CHECK_INT(played[i], i ? 701 : 706);
        CHECK_FLOAT(played_at[i], at[i]);
    }
}
