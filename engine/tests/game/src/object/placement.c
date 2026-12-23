/* src/object/placement.c: the objects a set file lists get tasks as a player
 * comes near, and lose them as it goes. the set files lie where the loader
 * puts them, at the console's own addresses */
#include "check.h"

#include <stdlib.h>

#include "object/placement.c"

#include "fakes/dreamcast_memory.h"

#define SETS 0x0cb60000U
#define TASKS 8
#define NEVER 2000.0F /* past every range */

enum kind {
    PLAIN,
    RANGED, /* 50 */
    ALWAYS,
    FIRST,
    NO_WORK,
    RANGED_ALWAYS, /* its range wins */
    KINDS
};

static int param;
static struct task tasks[TASKS];
static struct task_work works[TASKS];
static int made;
static int last_level;
static Bool no_task;
static int blocks;
static Bool heap_full;
static Uint16 stage_act;
static int character;
static struct task_work camera, first, second;

static void run(struct task *task)
{
}

static struct object_kind kinds[KINDS] = {
    {TASK_WORK, 3, 0, 0.0F, &param, run, "PLAIN"},
    {TASK_WORK, 2, KIND_RANGE, 2500.0F, NULL, run, "RANGED"},
    {TASK_WORK, 4, KIND_ALWAYS, 0.0F, NULL, run, "ALWAYS"},
    {TASK_WORK, 5, KIND_FIRST, 0.0F, NULL, run, "FIRST"},
    {0, 6, 0, 0.0F, &param, run, "NO WORK"},
    {TASK_WORK, 2, KIND_RANGE | KIND_ALWAYS, 2500.0F, NULL, run, "BOTH"},
};

struct object_list beach_object_list = {KINDS, kinds};

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    if (no_task) {
        return NULL;
    }
    CHECK(made < TASKS);
    task = &tasks[made];
    memset(task, 0, sizeof *task);
    memset(&works[made], 0, sizeof works[0]);
    task->work = flags & TASK_WORK ? &works[made] : NULL;
    task->step = step;
    last_level = level;
    made++;
    return task;
}

void task_destroy(struct task *task)
{
}

void *heap_alloc(int size)
{
    if (heap_full) {
        return NULL;
    }
    blocks++;
    return malloc((size_t)size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

int get_character(void)
{
    return character;
}

#ifdef SA_US
static Bool running;

Bool stage_us_running(void)
{
    return running;
}
#endif

static struct set_entry *entries(int act)
{
    static Uint8 *const areas[] = {SET_AREA_0, SET_AREA_1, SET_AREA_2};

    return (struct set_entry *)((struct set_file *)areas[act] + 1);
}

static void set_count(int act, int count)
{
    ((struct set_file *)entries(act) - 1)->count = count;
}

static void add(int act, int kind, Float x)
{
    struct set_file *file = (struct set_file *)entries(act) - 1;
    struct set_entry *entry = &entries(act)[file->count++];

    memset(entry, 0, sizeof *entry);
    entry->id = SET_PLAYER | kind;
    entry->pos.x = x;
    entry->pos.y = 2.0F;
    entry->pos.z = 3.0F;
    entry->scl.x = 4.0F;
    entry->scl.y = 5.0F;
    entry->scl.z = 6.0F;
    entry->ang_x = -7;
    entry->ang_y = 8;
    entry->ang_z = 9;
}

static struct task manager;
static struct task_work manager_work;

/* an empty stage: player 0 stands at 0, 2, 3, and no player 1 */
static void setup(void)
{
    static Bool mapped;

    if (!mapped) {
        dreamcast_map(SETS, 0x20000);
        mapped = TRUE;
    }
    set_count(0, 0);
    set_count(1, 0);
    set_count(2, 0);
    memset(&manager_work, 0, sizeof manager_work);
    memset(&first, 0, sizeof first);
    memset(&second, 0, sizeof second);
    memset(&camera, 0, sizeof camera);
    first.pos.y = second.pos.y = camera.pos.y = 2.0F;
    first.pos.z = second.pos.z = camera.pos.z = 3.0F;
    manager.work = &manager_work;
    player_work[0] = &first;
    player_work[1] = NULL;
    camera_work = &camera;
    camera.pos.x = NEVER;
    edit_mode = 0;
    frame_redrawing = FALSE;
    fishing_flags = 0;
    character = CHARACTER_SONIC;
    stage_act = STAGE_ACT(STAGE_BEACH, 0);
    made = blocks = 0;
    no_task = heap_full = FALSE;
}

static void step(void)
{
    placement_manager_step(&manager);
}

/* the first step, which loads the act */
static void load(void)
{
    step();
    CHECK_INT(manager_work.mode, MANAGER_PLACE);
    CHECK_INT(made, 0);
#ifdef SA_US
    /* stands in for the call the US add_placements lacks, so that the other
     * cases can test the rest. an_acts_objects_appear goes without it */
    placement_forget_reaches();
#endif
}

/* the manager alone, with no help from the test, gives an act's objects
 * their tasks, at the start and after a change of act. this fails in the US
 * release until its add_placements calls placement_forget_reaches: the
 * scans test the reaches first, and a fresh one's range is 0 */
TEST(an_acts_objects_appear)
{
    int i;

    setup();
    add(0, PLAIN, 10.0F);
    add(0, ALWAYS, NEVER);
    add(1, PLAIN, 300.0F);
    step();
    step();
    CHECK_INT(made, 2);
#ifdef SA_US
    running = TRUE;
#endif
    placement_change_act(1);
    for (i = 0; i < 6; i++) {
        step();
        if (i == 1) { /* the release has ended them */
            CHECK_PTR(tasks[0].step, task_destroy);
            CHECK_PTR(tasks[1].step, task_destroy);
            placements[0].flags &= ~PLACEMENT_LIVE;
            placements[1].flags &= ~PLACEMENT_LIVE;
        }
    }
    CHECK_INT(made, 3);
    CHECK_FLOAT(works[2].pos.x, 300.0F);
}

TEST(a_task_takes_its_entrys_pose)
{
    setup();
    add(0, PLAIN, 10.0F);
    load();
    CHECK_INT(placement_count, 1);
    CHECK_PTR(placement_list, &beach_object_list);
    CHECK_INT(placements[0].flags, (Sint16)PLACEMENT_ACTIVE);
    step();
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].placement, &placements[0]);
    CHECK_PTR(tasks[0].step, run);
    CHECK_INT(last_level, 3);
    CHECK_FLOAT(works[0].pos.x, 10.0F);
    CHECK_FLOAT(works[0].pos.y, 2.0F);
    CHECK_FLOAT(works[0].pos.z, 3.0F);
    CHECK_FLOAT(works[0].scl.x, 4.0F);
    CHECK_FLOAT(works[0].scl.y, 5.0F);
    CHECK_FLOAT(works[0].scl.z, 6.0F);
    CHECK_INT(works[0].ang.x, -7);
    CHECK_INT(works[0].ang.y, 8);
    CHECK_INT(works[0].ang.z, 9);
    CHECK_PTR(works[0].vars.p[0], &param);
    CHECK_PTR(placements[0].task, &tasks[0]);
    CHECK_INT(placements[0].tasks, 1);
    CHECK_FLOAT(placements[0].leave.range, PLACE_RANGE + LEAVE_MARGIN);
    CHECK_INT(placement_get_kind(&tasks[0]), PLAIN);
    step(); /* it has a live one */
    CHECK_INT(made, 1);
    placements[0].flags &= ~PLACEMENT_LIVE; /* as task_destroy does */
    step();
    CHECK_INT(made, 2);
    CHECK_INT(placements[0].tasks, 2);
}

TEST(forgetting_every_reach)
{
    int i;

    memset(placement_reaches, 0, sizeof placement_reaches);
    placement_forget_reaches();
    for (i = 0; i < PLACEMENT_COUNT; i++) {
        CHECK(float_is_inf(REACH(i)->range));
    }
}

/* only an active placement with no live task gets one */
TEST(what_is_not_placed)
{
    static const Sint16 flags[3] = {
        0, PLACEMENT_USED, (Sint16)(PLACEMENT_ACTIVE | PLACEMENT_LIVE)};
    int both, i;

    for (both = 0; both < 2; both++) {
        for (i = 0; i < 3; i++) {
            setup();
            second.pos.x = -NEVER;
            player_work[1] = both ? &second : NULL;
            add(0, PLAIN, 10.0F);
            load();
            placements[0].flags = flags[i];
            step();
            CHECK_INT(made, 0);
        }
    }
}

/* one placed at any distance is so again, however far its reach's copy */
TEST(an_always_kind_comes_back)
{
    int both;

    for (both = 0; both < 2; both++) {
        setup();
        second.pos.x = -NEVER;
        player_work[1] = both ? &second : NULL;
        add(0, ALWAYS, NEVER);
        load();
        step();
        CHECK_INT(made, 1);
        placements[0].flags &= ~PLACEMENT_LIVE;
        step();
        CHECK_INT(made, 2);
    }
}

TEST(each_kinds_range)
{
    static const struct {
        int kind;
        Float x;
        Bool placed;
        Float leave;
    } cases[] = {
        {PLAIN, 400.0F, TRUE, 160100.0F},
        {PLAIN, 400.5F, FALSE, 0.0F},
        {PLAIN, -400.0F, TRUE, 160100.0F},
        {RANGED, 50.0F, TRUE, 2600.0F},
        {RANGED, 51.0F, FALSE, 0.0F},
        {ALWAYS, NEVER, TRUE, 0.0F},
        {FIRST, NEVER, TRUE, 160100.0F},
        {RANGED_ALWAYS, 51.0F, FALSE, 0.0F},
        {RANGED_ALWAYS, 50.0F, TRUE, 2600.0F},
    };
    int both, i;

    for (both = 0; both < 2; both++) {
        for (i = 0; i < 9; i++) {
            setup();
            second.pos.x = -NEVER;
            player_work[1] = both ? &second : NULL;
            add(0, cases[i].kind, cases[i].x);
            load();
            step();
            CHECK_INT(made, cases[i].placed);
            if (cases[i].placed) {
                CHECK_FLOAT(placements[0].leave.range, cases[i].leave);
            }
        }
    }
}

/* each axis counts, before and after a scan has copied the reach */
TEST(the_distance_is_along_all_three_axes)
{
    static const struct {
        Float x, y, z;
        Bool near;
    } offsets[] = {
        {30.0F, 0.0F, 40.0F, TRUE},   {0.0F, 30.0F, 40.0F, TRUE},
        {30.0F, 40.0F, 0.0F, TRUE},   {30.0F, 40.0F, 1.0F, FALSE},
        {30.0F, 41.0F, 0.0F, FALSE},  {0.0F, 0.0F, -51.0F, FALSE},
        {0.0F, -51.0F, 0.0F, FALSE},  {-51.0F, 0.0F, 0.0F, FALSE},
        {-30.0F, -40.0F, 0.0F, TRUE},
    };
    int both, scanned, i;

    for (both = 0; both < 2; both++) {
        for (scanned = 0; scanned < 2; scanned++) {
            for (i = 0; i < 9; i++) {
                setup();
                second.pos.x = -NEVER;
                player_work[1] = both ? &second : NULL;
                add(0, RANGED, 0.0F);
                load();
                if (scanned) {
                    first.pos.x = NEVER;
                    step();
                    CHECK_INT(made, 0);
                    CHECK_FLOAT(REACH(0)->range, 2500.0F);
                }
                first.pos.x = offsets[i].x;
                first.pos.y = 2.0F + offsets[i].y;
                first.pos.z = 3.0F + offsets[i].z;
                step();
                CHECK_INT(made, offsets[i].near);
            }
        }
    }
}

/* player 1 places within 40 of it, whatever the kind's range */
TEST(a_second_player_places_within_40)
{
    static const struct {
        Float x, y, z;
        Bool near;
    } offsets[] = {
        {40.0F, 0.0F, 0.0F, TRUE},   {-41.0F, 0.0F, 0.0F, FALSE},
        {0.0F, 40.0F, 0.0F, TRUE},   {0.0F, 41.0F, 0.0F, FALSE},
        {0.0F, 0.0F, 40.0F, TRUE},   {0.0F, 0.0F, 41.0F, FALSE},
        {24.0F, 0.0F, 32.0F, TRUE},  {24.0F, 0.0F, 33.0F, FALSE},
        {24.0F, 33.0F, 0.0F, FALSE},
    };
    int scanned, i;

    for (scanned = 0; scanned < 2; scanned++) {
        for (i = 0; i < 9; i++) {
            setup();
            first.pos.x = NEVER;
            second.pos.x = -NEVER;
            player_work[1] = &second;
            add(0, PLAIN, 0.0F);
            load();
            if (scanned) {
                step();
            }
            second.pos.x = offsets[i].x;
            second.pos.y = 2.0F + offsets[i].y;
            second.pos.z = 3.0F + offsets[i].z;
            step();
            CHECK_INT(made, offsets[i].near);
        }
    }
}

TEST(a_second_player_away_from_the_origin)
{
    setup();
    first.pos.x = NEVER;
    second.pos.x = 130.0F;
    player_work[1] = &second;
    add(0, PLAIN, 100.0F);
    load();
    step();
    CHECK_INT(made, 1);
    CHECK_PTR(works[0].vars.p[0], &param);
    /* any other editor's mode than 1 keeps to the players */
    setup();
    second.pos.x = -NEVER;
    player_work[1] = &second;
    add(0, PLAIN, 0.0F);
    edit_mode = 2;
    load();
    step();
    CHECK_INT(made, 1);
}

TEST(tails_and_the_editor_leave_the_second_player_out)
{
    int i;

    for (i = 0; i < 2; i++) {
        setup();
        player_work[1] = &second; /* on the spot */
        first.pos.x = NEVER;
        add(0, PLAIN, 0.0F);
        load();
        if (i == 0) {
            PLAYER_VARS(&second)->character = CHARACTER_TAILS;
        } else {
            edit_mode = 1;
        }
        step();
        CHECK_INT(made, 0);
        PLAYER_VARS(&second)->character = CHARACTER_SONIC;
        edit_mode = 0;
        step();
        CHECK_INT(made, 1);
    }
}

TEST(the_camera_stands_in_for_the_player)
{
    int i;

    for (i = 0; i < 6; i++) {
        setup();
        add(0, PLAIN, 0.0F);
        load();
        first.pos.x = NEVER;
        step();
        CHECK_INT(made, 0);
        camera.pos.x = 0.0F;
        switch (i) {
        case 0:
            player_work[0] = NULL;
            break;
        case 1:
            edit_mode = 1;
            break;
        case 2:
            stage_act = STAGE_ACT(STAGE_ALIFE_RACE, 1);
            break;
        case 3:
            character = CHARACTER_BIG;
            fishing_flags = FISHING_CAMERA;
            break;
        case 4:
            character = CHARACTER_BIG; /* not fishing */
            break;
        case 5:
            fishing_flags = FISHING_CAMERA; /* not Big */
            break;
        }
        step();
        CHECK_INT(made, i < 4);
    }
    for (i = 0; i < 2; i++) { /* with a second player, who is far */
        setup();
        add(0, PLAIN, 0.0F);
        load();
        player_work[1] = &second;
        second.pos.x = -NEVER;
        player_work[0] = NULL;
        camera_work = i ? &camera : NULL;
        camera.pos.x = 0.0F;
        step();
        CHECK_INT(made, i);
    }
    setup();
    add(0, PLAIN, 0.0F);
    load();
    player_work[0] = NULL;
    camera_work = NULL;
    step();
    CHECK_INT(made, 0);
}

TEST(a_first_kind_keeps_to_its_range_after_the_first_pass)
{
    int both;

    for (both = 0; both < 2; both++) {
        setup();
        second.pos.x = -NEVER;
        player_work[1] = both ? &second : NULL;
        add(0, FIRST, 1000.0F);
        load();
        step();
        CHECK_INT(made, 1);
        placements[0].flags &= ~PLACEMENT_LIVE;
        step();
        CHECK_INT(made, 1);
        first.pos.x = 700.0F;
        step();
        CHECK_INT(made, 2);
    }
}

TEST(no_task_free_or_no_work)
{
    int both;

    for (both = 0; both < 2; both++) {
        setup();
        second.pos.x = -NEVER;
        player_work[1] = both ? &second : NULL;
        add(0, NO_WORK, 0.0F);
        load();
        no_task = TRUE;
        step();
        CHECK_INT(placements[0].flags, (Sint16)PLACEMENT_ACTIVE);
        CHECK_INT(placements[0].tasks, 0);
        no_task = FALSE;
        step();
        CHECK_INT(made, 1);
        CHECK_PTR(tasks[0].work, NULL);
        CHECK_PTR(placements[0].task, &tasks[0]);
        CHECK_FLOAT(placements[0].leave.range, PLACE_RANGE + LEAVE_MARGIN);
    }
}

static struct task *place(int kind, Float x)
{
    setup();
    add(0, kind, x);
    load();
    step();
    CHECK_INT(made, 1);
    return &tasks[0];
}

TEST(a_task_leaves_past_its_range)
{
    struct task *task = place(RANGED, 0.0F);

    first.pos.x = 50.9F; /* 2600 squared */
    CHECK_INT(placement_try_leave(task), FALSE);
    CHECK_PTR(task->step, run);
    first.pos.x = 51.1F;
    camera.pos.x = 50.9F; /* the camera keeps it too */
    CHECK_INT(placement_try_leave(task), FALSE);
    camera.pos.x = -51.1F;
    frame_redrawing = TRUE;
    CHECK_INT(placement_try_leave(task), FALSE);
    frame_redrawing = FALSE;
    second.pos.x = 39.0F; /* and Sonic as player 1, within 40 */
    player_work[1] = &second;
    CHECK_INT(placement_try_leave(task), FALSE);
    PLAYER_VARS(&second)->character = CHARACTER_TAILS;
    CHECK_INT(placement_try_leave(task), TRUE);
    CHECK_PTR(task->step, task_destroy);
    task->step = run;
    PLAYER_VARS(&second)->character = CHARACTER_SONIC;
    second.pos.x = 41.0F;
    CHECK_INT(placement_try_leave(task), TRUE);
    task->step = run;
    placements[0].flags |= PLACEMENT_IN_RANGE;
    CHECK_INT(placement_try_leave(task), FALSE);
    CHECK_INT(placement_try_leave_saving(task), FALSE);
    CHECK_INT(placement_far_from_camera(task), FALSE);
    placements[0].flags &= ~PLACEMENT_IN_RANGE;
    CHECK_INT(placement_try_leave_by(task, 0.0F), FALSE);
    CHECK_INT(placement_try_leave_by(task, 4000.0F), FALSE);
    player_work[0] = player_work[1] = camera_work = NULL;
    CHECK_INT(placement_try_leave_by(task, 1.0F), TRUE);
}

TEST(a_task_with_no_placement_leaves_at_410)
{
    static struct task task;
    static struct task_work work;

    setup();
    task.work = &work;
    task.step = run;
    work.pos = first.pos;
    first.pos.x = 410.0F;
    CHECK_INT(placement_try_leave(&task), FALSE);
    CHECK_INT(placement_try_leave_saving(&task), FALSE);
    first.pos.x = 410.5F;
    CHECK_INT(placement_try_leave(&task), TRUE);
    task.step = run;
    CHECK_INT(placement_try_leave_saving(&task), TRUE); /* saves nothing */
    CHECK_PTR(task.step, task_destroy);
    CHECK_INT(blocks, 0);
    camera.pos.x = 410.0F;
    CHECK_INT(placement_far_from_camera(&task), FALSE);
    camera.pos.x = 410.5F;
    CHECK_INT(placement_far_from_camera(&task), TRUE);
    placement_set_state(&task, 3);
    CHECK_INT(placement_get_state(&task), 0);
}

TEST(far_from_the_camera)
{
    struct task *task = place(RANGED, 0.0F);

    camera.pos.x = 30.0F;
    camera.pos.y = 2.0F + 41.0F;
    CHECK_INT(placement_far_from_camera(task), FALSE);
    camera.pos.z = 3.0F + 5.0F;
    CHECK_INT(placement_far_from_camera(task), TRUE);
    CHECK_INT(placement_far_from_camera_by(task, 2606.0F), FALSE); /* on it */
    CHECK_INT(placement_far_from_camera_by(task, 2605.0F), TRUE);
    CHECK_INT(placement_far_from_camera_by(task, 0.0F), FALSE);
    works[0].pos.x = 30.0F;
    camera.pos.y = 2.0F;
    CHECK_INT(placement_far_from_camera_by(task, 26.0F), FALSE);
}

/* a saved task comes back where it left, and is looked for there */
TEST(a_saved_pose)
{
    int both;

    for (both = 0; both < 2; both++) {
        struct task *task = place(RANGED, 0.0F);

        second.pos.x = -NEVER;
        player_work[1] = both ? &second : NULL;
        CHECK_INT(placement_try_leave_saving(task), FALSE);
        CHECK_INT(blocks, 0);
        works[0].pos.x = 500.0F;
        works[0].ang.y = 77;
        works[0].scl.z = 88.0F;
        CHECK_INT(placement_try_leave_saving(task), TRUE);
        CHECK_PTR(task->step, task_destroy);
        CHECK_INT(blocks, 1);
        CHECK(placements[0].flags & PLACEMENT_SAVED);
        CHECK(float_is_inf(REACH(0)->range));
        placements[0].flags &= ~PLACEMENT_LIVE;
        step(); /* at its entry's point */
        step();
        CHECK_INT(made, 1);
        first.pos.x = 460.0F;
        step();
        CHECK_INT(made, 2);
        CHECK_INT(blocks, 0);
        CHECK_FLOAT(works[1].pos.x, 500.0F);
        CHECK_INT(works[1].ang.y, 77);
        CHECK_FLOAT(works[1].scl.z, 88.0F);
        CHECK_INT(placements[0].flags & PLACEMENT_SAVED, 0);
        CHECK_FLOAT(placements[0].leave.range, 2600.0F);
    }
}

TEST(a_pose_with_no_room_is_not_saved)
{
    struct task *task = place(RANGED, 0.0F);

    works[0].pos.x = 500.0F;
    heap_full = TRUE;
    CHECK_INT(placement_try_leave_saving(task), TRUE);
    CHECK_INT(placements[0].flags & PLACEMENT_SAVED, 0);
    CHECK_FLOAT(placements[0].leave.range, 2600.0F);
}

/* the set editor's placement lies outside the act's, and has no reach */
TEST(a_placement_of_the_editors)
{
    static struct placement own;
    static struct set_entry entry;
    struct task *task = place(RANGED, 0.0F);

    own.entry = &entry;
    own.leave.range = 1.0F;
    task->placement = &own;
    first.pos.x = 5.0F;
    CHECK_INT(placement_try_leave_saving(task), TRUE);
    CHECK_INT(own.flags, PLACEMENT_SAVED);
    CHECK_FLOAT(own.leave.pose->pos.x, 0.0F);
}

TEST(marks)
{
    struct task *task = place(PLAIN, 0.0F);

    CHECK_INT(placement_used(task), 0);
    placement_set_used(task);
    CHECK_INT(placement_used(task), PLACEMENT_USED);
    CHECK_INT(placement_held(task), 0);
    placement_hold(task);
    CHECK_INT(placement_held(task), PLACEMENT_HELD);
    placement_keep(task);
    CHECK_INT(placements[0].flags,
              (Sint16)(PLACEMENT_ACTIVE | PLACEMENT_LIVE | PLACEMENT_USED |
                       PLACEMENT_HELD | PLACEMENT_KEEP));
    placement_set_state(task, -3);
    CHECK_INT(placement_get_state(task), -3);
    placement_stop(task);
    CHECK_INT(placements[0].flags,
              PLACEMENT_USED | PLACEMENT_HELD | PLACEMENT_KEEP);
    CHECK_PTR(task->step, run);
    step(); /* it makes no more */
    CHECK_INT(made, 1);
    placements[0].flags |= PLACEMENT_ACTIVE | PLACEMENT_LIVE;
    placement_kill(task);
    CHECK_INT(placements[0].flags,
              PLACEMENT_USED | PLACEMENT_HELD | PLACEMENT_KEEP);
    CHECK_PTR(task->step, task_destroy);
}

TEST(a_reset_places_all_but_the_kept)
{
    setup();
    add(0, PLAIN, 0.0F);
    add(0, PLAIN, 0.0F);
    add(0, PLAIN, 0.0F);
    load();
    step();
    CHECK_INT(made, 3);
    placement_keep(&tasks[1]);
    placement_set_state(&tasks[1], 5);
    placement_set_state(&tasks[2], 6);
    placement_stop(&tasks[1]);
    placements[6].flags = PLACEMENT_USED;
    placement_reset();
    CHECK_INT(placements[0].flags, (Sint16)PLACEMENT_ACTIVE);
    CHECK_INT(placements[1].flags, PLACEMENT_KEEP);
    CHECK_INT(placements[1].state, 5);
    CHECK_INT(placements[2].state, 0);
    CHECK_INT(placements[5].flags, (Sint16)PLACEMENT_ACTIVE); /* past them */
    CHECK_INT(placements[6].flags, PLACEMENT_USED);
    /* the walk stops at the array's end */
    placement_count = PLACEMENT_COUNT - 1;
    set_count(0, 9);
    placement_reset();
    CHECK_INT(placements[PLACEMENT_COUNT - 1].flags, (Sint16)PLACEMENT_ACTIVE);
}

TEST(an_act_with_no_set)
{
    int i;

    setup();
    add(0, PLAIN, 0.0F);
    stage_act = STAGE_ACT(STAGE_BEACH, 3);
    placements[0].flags = PLACEMENT_LIVE;
    load();
    CHECK_INT(placement_count, 0);
    CHECK_PTR(placement_entries, NULL);
    CHECK_PTR(placement_file_count, NULL);
    CHECK_PTR(placement_list, &practice_object_list);
    CHECK_INT(placements[0].flags, 0);
    placements[0].flags = PLACEMENT_USED;
    placement_reset();
    CHECK_INT(placements[0].flags, PLACEMENT_USED);
    for (i = 0; i < PLACEMENT_COUNT; i++) {
        placements[i].flags = placements[i].tasks = placements[i].state = 1;
    }
    manager_work.mode = MANAGER_INIT;
    step(); /* a load clears them all */
    for (i = 0; i < PLACEMENT_COUNT; i++) {
        CHECK_INT(placements[i].flags, 0);
        CHECK_INT(placements[i].tasks, 0);
        CHECK_INT(placements[i].state, 0);
    }
}

/* more entries than placements. the US loop stores one past the array, the
 * memory bug the other side repairs, so it runs with one fewer */
TEST(a_full_set)
{
    setup();
#ifdef SA_US
    set_count(0, PLACEMENT_COUNT - 1);
    load();
    CHECK_INT(placement_count, PLACEMENT_COUNT - 1);
    CHECK_INT(placements[PLACEMENT_COUNT - 1].flags, (Sint16)PLACEMENT_ACTIVE);
#else
    set_count(0, PLACEMENT_COUNT + 5);
    load();
    CHECK_INT(placement_count, PLACEMENT_COUNT);
    CHECK_INT(placements[PLACEMENT_COUNT - 1].flags, (Sint16)PLACEMENT_ACTIVE);
    CHECK_INT(placed_stage, STAGE_BEACH);
    CHECK_PTR(placements[PLACEMENT_COUNT - 1].entry,
              &entries(0)[PLACEMENT_COUNT - 1]);
#endif
}

static void change(int by)
{
    int i;

#ifdef SA_US
    running = FALSE;
    placement_change_act(1); /* asked while the stage doesn't run */
    CHECK_INT(change_asked, FALSE);
    running = TRUE;
#endif
    placement_change_act(by);
    CHECK_INT(act_ready, FALSE);
    step();
    CHECK_INT(manager_work.mode, MANAGER_CHANGE);
    for (i = 0; i < 3; i++) {
        step();
        CHECK_INT(manager_work.mode, MANAGER_CHANGE);
    }
    step();
    CHECK_INT(manager_work.mode, MANAGER_PLACE);
    CHECK_INT(act_ready, TRUE);
#ifdef SA_US
    placement_forget_reaches();
#endif
}

TEST(an_act_change)
{
    setup();
    add(0, PLAIN, 0.0F);
    add(0, PLAIN, NEVER);
    add(1, PLAIN, 0.0F);
    add(1, PLAIN, 5.0F);
    add(1, PLAIN, NEVER);
    load();
    step();
    CHECK_INT(made, 1);
    change(1);
    CHECK_PTR(tasks[0].step, task_destroy);
    CHECK_INT(placement_count, 3);
    CHECK_PTR(placement_entries, entries(1));
    CHECK_PTR(placements[2].entry, &entries(1)[2]);
    CHECK_INT(placements[1].flags, (Sint16)PLACEMENT_ACTIVE);
    placements[0].flags &= ~PLACEMENT_LIVE;
    step();
    CHECK_INT(made, 3);
    change(2); /* to an act with none */
    CHECK_INT(placement_count, 0);
    CHECK_PTR(placement_entries, NULL);
    CHECK_PTR(placement_file_count, NULL);
}

/* the release's fate of a held placement as the act changes: the reference
 * loses it, and the US release moves it to the front, where it clears the
 * entry of one already there */
TEST(a_held_placement_through_an_act_change)
{
    setup();
    add(0, PLAIN, NEVER);
    add(0, PLAIN, 0.0F);
    add(1, PLAIN, 1.0F);
    load();
    step();
    CHECK_INT(made, 1);
    placement_hold(&tasks[0]);
    change(1);
    CHECK_PTR(tasks[0].step, run); /* its task lives on */
#ifdef SA_US
    CHECK_INT(placement_count, 2);
    CHECK_PTR(tasks[0].placement, &placements[0]);
    CHECK_PTR(placements[0].entry, &entries(0)[1]);
    CHECK_INT(placements[0].flags, (Sint16)(PLACEMENT_ACTIVE | PLACEMENT_LIVE));
    CHECK_PTR(placements[1].entry, &entries(1)[0]);
    placement_hold(&tasks[0]);
    change(1); /* already in front: its entry and flags go */
    CHECK_INT(placement_count, 1);
    CHECK_PTR(placements[0].entry, NULL);
    CHECK_INT(placements[0].flags, 0);
#else
    CHECK_INT(placement_count, 1);
    CHECK_PTR(tasks[0].placement, &placements[1]);
    CHECK_PTR(placements[0].entry, &entries(1)[0]);
#endif
}

/* compact_placements alone, whose reference side the count of 0 leaves with
 * nothing to do */
TEST(compacting)
{
    static struct task held;

    setup();
    memset(placements, 0, sizeof placements);
    placements[0].flags = PLACEMENT_LIVE;
    placements[0].entry = entries(0);
    placements[1].flags = PLACEMENT_SAVED;
    placements[1].leave.pose = heap_alloc(sizeof(struct placement_pose));
    placements[1].entry = entries(0);
    placements[2].flags = PLACEMENT_HELD | PLACEMENT_LIVE;
    placements[2].state = 9;
    placements[2].task = &held;
    placements[2].entry = &entries(0)[2];
    placement_count = 3;
    compact_placements();
    CHECK_INT(blocks, 0);
    CHECK_INT(placement_count, 1);
    CHECK_INT(placements[0].flags, PLACEMENT_LIVE);
    CHECK_INT(placements[0].state, 9);
    CHECK_PTR(placements[0].entry, &entries(0)[2]);
    CHECK_PTR(placements[1].entry, NULL);
    CHECK_PTR(placements[1].leave.pose, NULL);
    CHECK_INT(placements[1].flags, 0);
}

/* every act of every stage has a list, and a set area of the loader's */
TEST(the_tables)
{
    int stage, act;

    for (stage = 0; stage < STAGE_COUNT; stage++) {
        CHECK(object_lists[stage][0] != NULL);
        for (act = 0; act < STAGE_ACTS; act++) {
            if (set_files[stage][act] != NULL) {
                CHECK(object_lists[stage][act] != NULL);
            }
        }
    }
}
