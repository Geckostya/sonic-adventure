/* src/player/talk.c: what player 0 starts talking to */
#include <stdlib.h>

#include "check.h"

#include "player/talk.c"

#define GRAB 0x4

static struct task manager;
static struct player record;
static struct task_motion motion;
static NJS_POINT3 player_at;
static Angle player_ang;
static Bool no_record, no_memory, no_task;
static int disables, enables, scans, clears, frees;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, 0);
    CHECK_INT(level, 0);
    manager.step = step;
    return no_task ? NULL : &manager;
}

void *heap_alloc(int size)
{
    return no_memory ? NULL : malloc(size);
}

void heap_free(void *mem)
{
    frees++;
    free(mem);
}

void pad_disable_player(Uint8 player)
{
    CHECK_INT(player, PAD_BOTH_PLAYERS);
    disables++;
}

void pad_enable_player(Uint8 player)
{
    CHECK_INT(player, PAD_BOTH_PLAYERS);
    enables++;
}

void pad_scan(void)
{
    CHECK_INT(disables, scans + 1);
    scans++;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return no_record ? NULL : &record;
}

void player_clear_speed(struct task_motion *of, struct player *whose)
{
    CHECK_PTR(of, &motion);
    CHECK_PTR(whose, no_record ? NULL : &record);
    clears++;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    *pos = player_at;
    memset(ang, 0, sizeof *ang);
    ang->y = player_ang;
    return TRUE;
}

Angle angle_arc_tan2(Float y, Float x)
{
    return (Angle)(__builtin_atan2(y, x) * 32768.0 / 3.14159265358979);
}

static NJS_POINT3 at[4];
static Bool active[4];
static char ids[4];

static void setup(void)
{
    CHECK_PTR(talk_create_manager(), &manager);
    pad_grab_buttons = GRAB;
    pad_records[0].press = GRAB;
    player_motion[0] = &motion;
    record.consts.radius = 5.0F;
}

/* talk i, dx, dy and dz from the origin, where the player stands */
static void add(int i, Float dx, Float dy, Float dz, Angle *ang, Float radius,
                int flags)
{
    at[i].x = dx;
    at[i].y = dy;
    at[i].z = dz;
    CHECK_INT(talk_add(&ids[i], &at[i], ang, &active[i], radius, flags), TRUE);
}

/* the talk that starts, or -1 */
static int started(void)
{
    int i, which = -1;

    memset(active, 0, sizeof active);
    talk_current = NULL;
    manager.step(&manager);
    for (i = 0; i < 4; i++) {
        if (active[i]) {
            CHECK_INT(which, -1);
            which = i;
        }
    }
    return which;
}

TEST(a_press_near_a_talk_starts_it)
{
    setup();
    add(0, 10.0F, 0.0F, 0.0F, NULL, 10.0F, 0);
    CHECK_INT(started(), 0);
    CHECK_INT(disables, 1);
    CHECK_INT(scans, 1);
    CHECK_INT(clears, 1);
    CHECK_INT(enables, 0);
}

TEST(nothing_starts_without_a_press_or_while_one_goes_on)
{
    setup();
    CHECK_INT(started(), -1);
    add(0, 10.0F, 0.0F, 0.0F, NULL, 10.0F, 0);
    pad_records[0].press = ~GRAB;
    CHECK_INT(started(), -1);
    pad_records[0].press = GRAB;
    CHECK_INT(started(), 0);
    add(1, 1.0F, 0.0F, 0.0F, NULL, 10.0F, 0);
    manager.step(&manager);
    CHECK_INT(active[1], FALSE);
    CHECK_INT(disables, 1);
}

TEST(a_talk_reaches_its_radius_and_the_players)
{
    setup();
    add(0, 14.9F, 0.0F, 0.0F, NULL, 10.0F, 0);
    CHECK_INT(started(), 0);
    add(0, 0.0F, 500.0F, -14.9F, NULL, 10.0F, 0);
    CHECK_INT(started(), 0);
    add(0, 15.0F, 0.0F, 0.0F, NULL, 10.0F, 0);
    CHECK_INT(started(), -1);
    add(0, 8.0F, 0.0F, 14.0F, NULL, 10.0F, 0);
    CHECK_INT(started(), -1);
    no_record = TRUE;
    add(0, 9.9F, 0.0F, 0.0F, NULL, 10.0F, 0);
    CHECK_INT(started(), 0);
    add(0, 10.0F, 0.0F, 0.0F, NULL, 10.0F, 0);
    CHECK_INT(started(), -1);
}

TEST(no_talk_reaches_past_100)
{
    setup();
    add(0, 99.0F, 0.0F, 0.0F, NULL, 1000.0F, 0);
    CHECK_INT(started(), 0);
    add(0, 100.0F, 0.0F, 0.0F, NULL, 1000.0F, 0);
    CHECK_INT(started(), -1);
}

TEST(the_nearest_talk_starts_and_a_tie_goes_to_the_first)
{
    setup();
    add(0, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    add(1, 0.0F, 0.0F, 6.0F, NULL, 50.0F, 0);
    add(2, 8.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 1);
    add(2, -6.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 1);
}

TEST(a_level_talk_needs_less_than_10_of_height)
{
    setup();
    add(0, 5.0F, 9.9F, 0.0F, NULL, 50.0F, TALK_LEVEL);
    CHECK_INT(started(), 0);
    add(0, 5.0F, 10.0F, 0.0F, NULL, 50.0F, TALK_LEVEL);
    CHECK_INT(started(), -1);
    add(0, 5.0F, -10.0F, 0.0F, NULL, 50.0F, TALK_LEVEL);
    CHECK_INT(started(), -1);
    add(0, 5.0F, -10.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 0);
}

TEST(a_facing_talk_needs_the_player_within_40_degrees)
{
    static const Angle edge = NJM_DEG_ANG(40);

    setup();
    add(0, 10.0F, 0.0F, 0.0F, NULL, 50.0F, TALK_FACING);
    player_ang = 0;
    CHECK_INT(started(), 0);
    player_ang = edge - 8;
    CHECK_INT(started(), 0);
    player_ang = -(edge - 8);
    CHECK_INT(started(), 0);
    player_ang = edge;
    CHECK_INT(started(), -1);
    player_ang = edge + 8;
    CHECK_INT(started(), -1);
    player_ang = -(edge + 8);
    CHECK_INT(started(), -1);
    /* a player's heading of a quarter turn faces +z */
    add(0, 0.0F, 0.0F, 10.0F, NULL, 50.0F, TALK_FACING);
    player_ang = 0x4000;
    CHECK_INT(started(), 0);
    player_ang = 0xc000;
    CHECK_INT(started(), -1);
    add(0, 0.0F, 0.0F, 10.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 0);
}

TEST(a_talk_with_an_angle_must_face_the_player_within_80_degrees)
{
    static const Angle edge = NJM_DEG_ANG(80);
    Angle ang = 0;

    setup();
    /* a talk at 0 faces -x, so at +x of the player it faces him */
    add(0, 10.0F, 0.0F, 0.0F, &ang, 50.0F, 0);
    CHECK_INT(started(), 0);
    ang = edge - 8;
    CHECK_INT(started(), 0);
    ang = 8 - edge;
    CHECK_INT(started(), 0);
    ang = edge;
    CHECK_INT(started(), -1);
    ang = edge + 8;
    CHECK_INT(started(), -1);
    ang = -edge - 8;
    CHECK_INT(started(), -1);
    ang = 0x8000;
    CHECK_INT(started(), -1);
    /* and at a quarter turn it faces +z */
    add(0, 0.0F, 0.0F, -10.0F, &ang, 50.0F, 0);
    ang = 0x4000;
    CHECK_INT(started(), 0);
    ang = 0xc000;
    CHECK_INT(started(), -1);
}

TEST(a_talk_with_no_place_is_the_last_choice)
{
    setup();
    CHECK_INT(talk_add(&ids[0], NULL, NULL, &active[0], 0.0F, 0), TRUE);
    CHECK_INT(talk_add(&ids[1], NULL, NULL, &active[1], 0.0F, 0), TRUE);
    CHECK_INT(started(), 0);
    add(2, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 2);
    add(2, 90.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 0);
}

TEST(adding_a_talk_again_changes_it)
{
    setup();
    add(0, 10.0F, 0.0F, 0.0F, NULL, 1.0F, 0);
    CHECK_INT(started(), -1);
    no_memory = TRUE;
    add(0, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 0);
    CHECK_PTR(talk_list->next, NULL);
}

TEST(a_talk_with_no_memory_is_refused)
{
    setup();
    add(0, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    no_memory = TRUE;
    CHECK_INT(talk_add(&ids[1], &at[1], NULL, &active[1], 1.0F, 0), FALSE);
    CHECK_PTR(talk_list->next, NULL);
}

TEST(ending_a_talk_gives_the_pads_back)
{
    setup();
    talk_end();
    CHECK_INT(enables, 1);
    add(0, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 0);
    talk_end();
    CHECK_INT(active[0], FALSE);
    CHECK_INT(enables, 2);
    /* and it can start again */
    manager.step(&manager);
    CHECK_INT(active[0], TRUE);
}

TEST(a_talk_comes_off_the_list_from_any_place)
{
    int gone, i;

    for (gone = 0; gone < 3; gone++) {
        struct talk *talk, *prev = NULL;
        int left = 0;

        setup();
        for (i = 0; i < 3; i++) {
            add(i, i, 0.0F, 0.0F, NULL, 50.0F, 0);
        }
        talk_remove(&ids[gone]);
        for (talk = talk_list; talk != NULL; talk = talk->next) {
            CHECK_PTR(talk->prev, prev);
            CHECK(talk->id != &ids[gone]);
            prev = talk;
            left++;
        }
        CHECK_INT(left, 2);
    }
    CHECK_INT(frees, 3);
    CHECK_INT(enables, 0);
    talk_remove(&ids[3]);
    CHECK_INT(frees, 3);
}

TEST(removing_the_talk_going_on_ends_it)
{
    setup();
    add(0, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK_INT(started(), 0);
    talk_remove(&ids[0]);
    CHECK_INT(active[0], FALSE);
    CHECK_INT(enables, 1);
    CHECK_PTR(talk_list, NULL);
}

TEST(the_managers_end_frees_the_list)
{
    setup();
    add(0, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    add(1, 10.0F, 0.0F, 0.0F, NULL, 50.0F, 0);
    CHECK(manager.destructor != NULL);
    manager.destructor(&manager);
    CHECK_INT(frees, 2);
    CHECK_PTR(talk_list, NULL);
    manager.destructor(&manager);
    CHECK_INT(frees, 2);
}

TEST(a_manager_that_fails_leaves_the_list_empty)
{
    no_task = TRUE;
    CHECK_PTR(talk_create_manager(), NULL);
    CHECK_PTR(talk_list, NULL);
}
