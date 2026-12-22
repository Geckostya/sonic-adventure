/* src/debug/editor.c: the set editor. the US release keeps none of it but a
 * task that does nothing */
#include "check.h"

#include "debug/editor.c"

#include "fakes/xmtrx.h"

#include "src/debug/console.h"

#ifdef SA_US
TEST(nothing_is_ever_held)
{
    struct task task = {0};

    CHECK(!placement_editing(NULL));
    CHECK(!placement_editing(&task));
    CHECK_PTR(editor_work, NULL);
    CHECK_INT(edit_mode, 0);
}
#else
static char calls[512];
static struct task made[64];
static struct task_work works[64];
static int makes;
static Bool no_works;
static struct task task;
static struct task_work work, player, camera;
static struct set_entry entries[PLACEMENT_COUNT + 1];
static Uint32 file_count;
static NJS_OBJECT floors[4];
static struct {
    Bool found, hit;
    Float level;
} heights[4];

#define CALL(...)                                                              \
    snprintf(calls + strlen(calls), sizeof calls - strlen(calls), __VA_ARGS__)

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

#define CHECK_VEC(v, vx, vy, vz)                                               \
    do {                                                                       \
        CHECK_NEAR((v).x, vx, 2e-3F);                                          \
        CHECK_NEAR((v).y, vy, 2e-3F);                                          \
        CHECK_NEAR((v).z, vz, 2e-3F);                                          \
    } while (0)

static void kind_step(struct task *task)
{
}

static int param;
static struct object_kind kinds[3] = {
    {TASK_WORK, 2, 0, 50.0F, &param, kind_step, "RING"},
    {TASK_WORK, 3, KIND_RANGE, 900.0F, NULL, kind_step, "SPRING"},
    {TASK_WORK, 4, KIND_FIXED, 0.0F, NULL, kind_step, "GOAL"}};
static struct object_list list = {3, kinds};

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK(step == kind_step);
    CALL("make %d;", level);
    made[makes].work = no_works ? NULL : &works[makes];
    return &made[makes++];
}

void task_kill(struct task *killed)
{
    CALL("kill %d;", killed == NULL ? -1 : (int)(killed - made));
}

void pad_enable(void)
{
    CALL("pad on;");
}

void pad_disable(void)
{
    CALL("pad off;");
}

void pause_enable(void)
{
    CALL("pause on;");
}

void pause_disable(void)
{
    CALL("pause off;");
}

void camera_take(struct task_work *at, void (*step)(struct camera_view *view))
{
    CHECK_PTR(at, &work);
    CHECK(step == camera_orbit);
    CALL("camera;");
}

void camera_release(void)
{
    CALL("release;");
}

Bool debug_set_flag(Sint16 on)
{
    CALL("flag %d;", on);
    return TRUE;
}

static int floor_of(const NJS_OBJECT *object)
{
    CHECK(object >= floors && object < floors + 4);
    return (int)(object - floors);
}

Bool polygon_find_model_heights(struct height_query *query, NJS_OBJECT *object)
{
    int i = floor_of(object);

    query->below.found = heights[i].found;
    query->below.level = heights[i].level;
    query->below.ang_x = 0x100 * (i + 1);
    query->below.ang_z = 0x200 * (i + 1);
    return heights[i].hit;
}

Bool polygon_find_nearest_height(struct line_query *query, NJS_OBJECT *object,
                                 Uint32 flags)
{
    int i = floor_of(object);

    query->level = heights[i].level;
    return heights[i].hit;
}

static void begin(void)
{
    int i;

    placement_list = &list;
    placement_entries = entries;
    placement_file_count = &file_count;
    player_work[0] = &player;
    camera_work = &camera;
    player.pos.x = 10.0F;
    player.pos.y = 20.0F;
    player.pos.z = 30.0F;
    player.ang.y = 0x1234;
    task.work = &work;
    work.scl.x = work.scl.y = work.scl.z = 1.0F;
    pad_put(0, 0, 0);
    for (i = 0; i < 4; i++) {
        world_objects[i].object = &floors[i];
    }
}

static void step(Uint32 on, Uint32 press)
{
    pad_put(0, on, press);
    console_clear();
    editor_step(&task);
}

static void steps(int count, Uint32 on, Uint32 press)
{
    while (count-- > 0) {
        step(on, press);
    }
}

/* open the editor, over player 0, with task 0 in slot 0 */
static void open_editor(void)
{
    begin();
    step(0, 0);
    CHECK_PTR(editor_work, &work);
    step(0, 0);
    CHECK_INT(work.mode, EDITOR_CLOSED);
    CHECK_CALLS("");
    work.mode = EDITOR_OPENING;
    step(0, 0);
    CHECK_CALLS("camera;make 2;pad off;pause off;");
    CHECK_INT(work.mode, EDITOR_OPEN);
    CHECK_INT(edit_mode, 1);
}

TEST(it_opens_over_the_player)
{
    open_editor();
    CHECK_VEC(work.pos, 10.0F, 20.0F, 30.0F);
    CHECK_INT(work.ang.y, 0x1234);
    CHECK_VEC(works[0].pos, 10.0F, 20.0F, 30.0F);
    CHECK_INT(works[0].ang.y, 0x1234);
    CHECK_VEC(works[0].scl, 1.0F, 1.0F, 1.0F);
    CHECK_PTR(works[0].vars.p[0], &param);
    CHECK(placement_editing(&made[0]));
    CHECK(!placement_editing(&made[1]));
    CHECK_PTR(made[0].placement, &slot_placements[0]);
    CHECK(made[0].destructor == task_idle);
    CHECK_INT((Uint16)slot_placements[0].flags,
              PLACEMENT_LIVE | PLACEMENT_ACTIVE | PLACEMENT_IN_RANGE);
    CHECK_FLOAT(slot_placements[0].leave.range, PLACE_RANGE + 100.0F);
    CHECK_INT(slot_entries[0].id, 0);
}

TEST(a_mode_it_lacks_starts_it_again)
{
    begin();
    work.mode = 2;
    step(0, 0);
    CHECK_INT(work.mode, EDITOR_INIT);
}

TEST(it_closes_from_the_system_mode)
{
    open_editor();
    act_mode = ACT_SYSTEM;
    step(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_CALLS("flag 0;");
    CHECK_INT(work.mode, EDITOR_CLOSING);
    step(0, 0);
    CHECK_CALLS("release;pad on;pause on;");
    CHECK_INT(work.mode, EDITOR_CLOSED);
    CHECK_INT(edit_mode, 0);
    CHECK(!placement_editing(&made[0]));
}

TEST(its_end_clears_the_flag_unless_closed)
{
    begin();
    step(0, 0);
    task.destructor(&task);
    CHECK_CALLS("");
    work.mode = EDITOR_OPENING;
    task.destructor(&task);
    work.mode = EDITOR_OPEN;
    task.destructor(&task);
    work.mode = EDITOR_CLOSING;
    task.destructor(&task);
    CHECK_CALLS("flag 0;flag 0;flag 0;");
}

TEST(the_console_shows_the_cursor)
{
    open_editor();
    work.ang.x = 0x00ab;
    work.scl.z = -2.5F;
    step(0, 0);
    CHECK_SHOWN(0, 10, "ACT MODE:");
    CHECK_SHOWN(9, 10, "PLACE");
    CHECK_SHOWN(9, 11, "POSITION");
    CHECK_SHOWN(10, 12, "RING");
    CHECK_SHOWN(8, 13, "00010.00");
    CHECK_SHOWN(8, 14, "00020.00");
    CHECK_SHOWN(8, 15, "00030.00");
    CHECK_SHOWN(8, 16, "0");
    CHECK_SHOWN(14, 16, "a");
    CHECK_SHOWN(15, 16, "b");
    CHECK_SHOWN(12, 17, "1");
    CHECK_SHOWN(15, 17, "4");
    CHECK_SHOWN(15, 18, "0");
    CHECK_SHOWN(8, 19, "00001.00");
    CHECK_SHOWN(8, 21, "-0002.50");
    CHECK_SHOWN(0, 13, "POS X :");
    CHECK_SHOWN(0, 16, "ANG X :");
    CHECK_SHOWN(0, 19, "SCL X :");
    CHECK_SHOWN(0, 22, "SET DATA TYPE : COMMON SET");
    common_set = FALSE;
    step(0, 0);
    CHECK_SHOWN(0, 22, "SET DATA TYPE : PLAYER DEPENDENT SET");
}

TEST(the_held_axis_blinks)
{
    static const Uint32 buttons[3] = {PDD_DGT_TX, PDD_DGT_TY, PDD_DGT_TB};
    int mode, axis, i;

    open_editor();
    work.ang.y = 0;
    for (mode = 0; mode < SUB_MODES; mode++) {
        for (axis = 0; axis < 3; axis++) {
            sub_mode = (Sint16)mode;
            float_blink_count = angle_blink_count =
                mode == SUB_ROTATION ? 0 : 16;
            step(buttons[axis], 0);
            for (i = 0; i < 9; i++) {
                const char *text =
                    console_find(i / 3 == 1 ? 14 : 8, 13 + i)->text;

                /* the second hex digit is left out, or the ones blanked */
                if (i == (mode * 3) + axis) {
                    CHECK(i / 3 == 1 ? text[0] == 0 : text[4] == ' ');
                } else {
                    CHECK(i / 3 == 1 ? text[0] == '0' : text[4] != ' ');
                }
            }
        }
    }
}

TEST(kinds_change_with_a_and_go_round)
{
    open_editor();
    step(PDD_DGT_TA, PDD_DGT_KU);
    CHECK_INT(editor_kind, 2);
    CHECK_CALLS("kill 0;");
    step(0, 0);
    CHECK_CALLS("make 4;");
    CHECK_SHOWN(10, 12, "GOAL");
    step(PDD_DGT_TA, PDD_DGT_KD);
    CHECK_INT(editor_kind, 0);
    calls[0] = 0;
    /* held right and left change on every fifth step */
    steps(4, PDD_DGT_TA | PDD_DGT_KR, 0);
    CHECK_INT(editor_kind, 0);
    steps(1, PDD_DGT_TA | PDD_DGT_KR, 0);
    CHECK_INT(editor_kind, 1);
    step(0, 0);
    CHECK_FLOAT(slot_placements[0].leave.range, 1000.0F);
    CHECK_INT(slot_entries[0].id, 1);
    steps(5, PDD_DGT_TA | PDD_DGT_KR, 0);
    CHECK_INT(editor_kind, 2);
    steps(10, PDD_DGT_TA | PDD_DGT_KL, 0);
    CHECK_INT(editor_kind, 0);
}

TEST(a_player_dependent_slot_is_marked)
{
    open_editor();
    common_set = FALSE;
    editor_kind = 1;
    slot_create(&work, 3);
    CHECK_INT(slot_entries[3].id, 0x8001);
}

TEST(a_kind_with_no_work_is_held_still)
{
    begin();
    no_works = TRUE;
    step(0, 0);
    work.mode = EDITOR_OPENING;
    step(0, 0);
    step(PDD_DGT_KU, 0);
    sub_mode = SUB_POSITION;
    step(PDD_DGT_TX, 0);
    sub_mode = SUB_ROTATION;
    step(PDD_DGT_TX, 0);
    sub_mode = SUB_SCALE;
    step(PDD_DGT_TX, 0);
    CHECK_PTR(made[0].work, NULL);
}

TEST(modes_go_round)
{
    open_editor();
    calls[0] = 0;
    step(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(sub_mode, SUB_ROTATION);
    step(PDD_DGT_TA, PDD_DGT_TX);
    step(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(sub_mode, SUB_POSITION);
    step(PDD_DGT_TA, PDD_DGT_TB);
    CHECK_INT(act_mode, ACT_MULTI);
    CHECK_CALLS("kill 0;");
    CHECK_INT(slot_count, 0);
    step(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(sub_mode, SUB_ROTATION);
    step(PDD_DGT_TA, PDD_DGT_TB);
    CHECK_INT(act_mode, ACT_SYSTEM);
    step(PDD_DGT_TA, PDD_DGT_TB);
    CHECK_INT(act_mode, ACT_PLACE);
    CHECK_CALLS("make 2;");
    CHECK_INT(slot_count, 1);
    act_mode = 7;
    step(0, 0);
    CHECK_INT(act_mode, ACT_PLACE);
}

static void check_speeds(void)
{
    move_speed = 1.0F;
    step(PDD_DGT_TA, PDD_DGT_TR);
    CHECK_FLOAT(move_speed, 3.0F);
    /* Y keeps the shoulders from acting */
    step(PDD_DGT_TA, PDD_DGT_TR | (act_mode == ACT_PLACE ? PDD_DGT_TY : 0));
    CHECK_FLOAT(move_speed, act_mode == ACT_PLACE ? 3.0F : 5.0F);
    steps(12, PDD_DGT_TA, PDD_DGT_TR);
    CHECK_FLOAT(move_speed, 20.0F);
    step(PDD_DGT_TA, PDD_DGT_TL);
    CHECK_FLOAT(move_speed, 18.0F);
    steps(12, PDD_DGT_TA, PDD_DGT_TL);
    CHECK_FLOAT(move_speed, 1.0F);
}

TEST(the_shoulders_set_the_speed)
{
    open_editor();
    check_speeds();
    act_mode = ACT_MULTI;
    check_speeds();
}

TEST(directions_move_by_the_camera)
{
    static const struct {
        Uint32 on;
        Float x, z;
    } ways[8] = {
        {PDD_DGT_KU, 0.0F, -1.0F},
        {PDD_DGT_KD, 0.0F, 1.0F},
        {PDD_DGT_KL, -1.0F, 0.0F},
        {PDD_DGT_KR, 1.0F, 0.0F},
        {PDD_DGT_KU | PDD_DGT_KL, -0.7071F, -0.7071F},
        {PDD_DGT_KU | PDD_DGT_KR, 0.7071F, -0.7071F},
        {PDD_DGT_KD | PDD_DGT_KL, -0.7071F, 0.7071F},
        {PDD_DGT_KD | PDD_DGT_KR, 0.7071F, 0.7071F},
    };
    int i;

    open_editor();
    move_speed = 3.0F;
    for (i = 0; i < 8; i++) {
        work.pos.x = work.pos.y = work.pos.z = 0.0F;
        step(ways[i].on, 0);
        CHECK_VEC(work.pos, ways[i].x * 3.0F, 0.0F, ways[i].z * 3.0F);
        CHECK_VEC(works[0].pos, ways[i].x * 3.0F, 0.0F, ways[i].z * 3.0F);
    }
    camera.ang.y = 0x4000;
    work.pos.x = work.pos.y = work.pos.z = 0.0F;
    step(PDD_DGT_KU, 0);
    CHECK_VEC(work.pos, -3.0F, 0.0F, 0.0F);
    step(PDD_DGT_TL, 0);
    CHECK_FLOAT(work.pos.y, 3.0F);
    step(PDD_DGT_TR, 0);
    step(PDD_DGT_TR, 0);
    CHECK_FLOAT(work.pos.y, -3.0F);
    /* the held object leans as the cursor does, but keeps its heading */
    work.ang.x = 5;
    work.ang.y = 6;
    work.ang.z = 7;
    step(0, 0);
    CHECK_INT(works[0].ang.x, 5);
    CHECK_INT(works[0].ang.y, 0x1234);
    CHECK_INT(works[0].ang.z, 7);
}

TEST(an_axis_button_edits_a_vector)
{
    static const Float down[] = {100.0F, 10.0F, 1.0F, 0.1F, 0.01F, 0.01F};
    static const int places[] = {3, 2, 1, -1, -2, -2};
    static const Float up[] = {0.1F, 1.0F, 10.0F, 100.0F, 1000.0F, 1000.0F};
    static const int up_places[] = {-1, 1, 2, 3, 4, 4};
    int i;

    open_editor();
    pad_press_repeat[0] = PDD_DGT_KU;
    step(PDD_DGT_TX, 0);
    CHECK_VEC(work.pos, 11.0F, 20.0F, 30.0F);
    CHECK_VEC(works[0].pos, 11.0F, 20.0F, 30.0F);
    step(PDD_DGT_TY, 0);
    pad_press_repeat[0] = PDD_DGT_KD;
    step(PDD_DGT_TB, 0);
    CHECK_VEC(works[0].pos, 11.0F, 21.0F, 29.0F);
    sub_mode = SUB_SCALE;
    step(PDD_DGT_TB, 0);
    CHECK_VEC(works[0].scl, 1.0F, 1.0F, 0.0F);
    CHECK_VEC(works[0].pos, 11.0F, 21.0F, 29.0F);
    pad_press_repeat[0] = 0;
    steps(3, PDD_DGT_TX, PDD_DGT_KL);
    CHECK_FLOAT(float_delta, 1000.0F);
    for (i = 0; i < 6; i++) {
        step(PDD_DGT_TX, PDD_DGT_KR);
        CHECK_FLOAT(float_delta, down[i]);
        CHECK_INT(float_digit, places[i]);
    }
    for (i = 0; i < 6; i++) {
        step(PDD_DGT_TX, PDD_DGT_KL);
        CHECK_FLOAT(float_delta, up[i]);
        CHECK_INT(float_digit, up_places[i]);
    }
}

TEST(an_axis_button_edits_an_angle)
{
    open_editor();
    sub_mode = SUB_ROTATION;
    pad_press_repeat[0] = PDD_DGT_KU;
    step(PDD_DGT_TX, 0);
    CHECK_INT(work.ang.x, 0x10);
    CHECK_INT(works[0].ang.x, 0x10);
    step(PDD_DGT_TY, PDD_DGT_KL);
    CHECK_INT(works[0].ang.y, 0x1334);
    CHECK_INT(angle_digit, 3);
    pad_press_repeat[0] = PDD_DGT_KD;
    step(PDD_DGT_TB, PDD_DGT_KR);
    CHECK_INT(works[0].ang.z, -0x10);
    pad_press_repeat[0] = 0;
    steps(3, PDD_DGT_TX, PDD_DGT_KR);
    CHECK_INT(angle_delta, 1);
    CHECK_INT(angle_digit, 1);
    steps(9, PDD_DGT_TX, PDD_DGT_KL);
    CHECK_INT(angle_delta, 0x10000000);
    CHECK_INT(angle_digit, 8);
}

TEST(b_adds_the_object_to_the_set)
{
    open_editor();
    editor_kind = 1;
    work.ang.x = 1;
    work.ang.y = 2;
    work.ang.z = 3;
    work.scl.x = 4.0F;
    work.scl.y = 5.0F;
    work.scl.z = 6.0F;
    placements[0].tasks = 9;
    placements[0].state = 9;
    step(PDD_DGT_ST, PDD_DGT_TB);
    CHECK_INT(placement_count, 1);
    CHECK_INT(file_count, 1);
    CHECK_INT((Uint16)placements[0].flags, PLACEMENT_ACTIVE);
    CHECK_INT(placements[0].tasks, 0);
    CHECK_INT(placements[0].state, 0);
    CHECK_PTR(placements[0].entry, &entries[0]);
    CHECK_INT(entries[0].id, 1);
    CHECK_INT(entries[0].ang_x, 1);
    CHECK_INT(entries[0].ang_y, 2);
    CHECK_INT(entries[0].ang_z, 3);
    CHECK_VEC(entries[0].pos, 10.0F, 20.0F, 30.0F);
    CHECK_VEC(entries[0].scl, 4.0F, 5.0F, 6.0F);
    CHECK_INT(stub_calls("placement_forget_reaches"), 1);
    common_set = FALSE;
    step(PDD_DGT_ST, PDD_DGT_TB);
    CHECK_INT(entries[1].id, 0x8001);
    CHECK_PTR(placements[1].entry, &entries[1]);
}

/* the image writes on past the last placement here */
TEST(a_full_set_takes_no_more)
{
    open_editor();
    placement_count = PLACEMENT_COUNT;
    file_count = PLACEMENT_COUNT;
    step(PDD_DGT_ST, PDD_DGT_TB);
    CHECK_INT(placement_count, PLACEMENT_COUNT);
    CHECK_INT(file_count, PLACEMENT_COUNT);
}

/* placements of kinds along x, i at 10 + 10 * i from the player */
static void lay(int count)
{
    int i;

    placement_count = (Sint16)count;
    file_count = count;
    for (i = 0; i < count; i++) {
        placements[i].entry = &entries[i];
        placements[i].flags = PLACEMENT_ACTIVE;
        entries[i].id = (Uint16)(i % 2);
        entries[i].pos.x = 20.0F + (i * 10.0F);
        entries[i].pos.y = 20.0F;
        entries[i].pos.z = 30.0F;
        entries[i].ang_y = (Sint16)(0x10 * (i + 1));
        entries[i].scl.x = i + 1.0F;
    }
}

TEST(a_takes_the_nearest_out)
{
    open_editor();
    lay(4);
    work.pos.x = 31.0F;
    calls[0] = 0;
    step(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_CALLS("kill 0;make 3;");
    CHECK_INT(editor_kind, 1);
    CHECK_VEC(work.pos, 30.0F, 20.0F, 30.0F);
    CHECK_INT(work.ang.y, 0x20);
    CHECK_FLOAT(work.scl.x, 2.0F);
    CHECK_PTR(slot_tasks[0]->placement, &slot_placements[0]);
    CHECK_PTR(slot_placements[0].entry, &slot_entries[0]);
    /* the last fills its place */
    CHECK_INT(placement_count, 3);
    CHECK_INT(file_count, 3);
    CHECK_FLOAT(entries[1].pos.x, 50.0F);
    CHECK_PTR(placements[1].entry, &entries[1]);
    CHECK_FLOAT(entries[0].pos.x, 20.0F);
    CHECK_FLOAT(entries[2].pos.x, 40.0F);
}

TEST(a_live_one_is_taken_with_its_task)
{
    static struct task live, last;

    open_editor();
    lay(2);
    placements[0].flags |= PLACEMENT_LIVE;
    placements[0].task = &live;
    placements[1].task = &last;
    calls[0] = 0;
    step(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_CALLS("kill 0;");
    CHECK_PTR(slot_tasks[0], &live);
    CHECK_PTR(live.placement, &slot_placements[0]);
    CHECK_PTR(last.placement, &placements[0]);
    CHECK_PTR(placements[0].task, &last);
}

TEST(what_is_far_or_fixed_stays)
{
    open_editor();
    lay(2);
    entries[0].id = 2;
    entries[1].pos.x = 210.0F;
    calls[0] = 0;
    step(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_CALLS("");
    CHECK_INT(placement_count, 2);
    entries[1].pos.x = 209.0F;
    step(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(placement_count, 1);
    CHECK_INT(entries[0].id, 2);
}

TEST(x_drops_the_cursor_on_the_first_floor)
{
    open_editor();
    world_count = 3;
    heights[1].hit = heights[2].hit = TRUE;
    heights[1].level = 5.0F;
    heights[2].level = 9.0F;
    step(PDD_DGT_ST, PDD_DGT_TX);
    CHECK_FLOAT(work.pos.y, 5.0F);
    CHECK_INT(work.ang.x, 0);
    world_count = 1;
    step(PDD_DGT_ST, PDD_DGT_TX);
    CHECK_FLOAT(work.pos.y, 5.0F);
}

TEST(y_drops_the_cursor_on_the_highest_floor)
{
    int i;

    open_editor();
    world_count = 4;
    for (i = 0; i < 4; i++) {
        heights[i].hit = heights[i].found = TRUE;
    }
    heights[0].level = -500.0F;
    heights[1].level = 50.0F; /* 30 above, out of reach */
    heights[2].level = 49.0F;
    heights[3].level = 10.0F;
    step(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_FLOAT(work.pos.y, 49.0F);
    CHECK_INT(work.ang.x, 0x300);
    CHECK_INT(work.ang.z, 0x600);
    work.pos.y = 20.0F;
    heights[2].found = FALSE;
    step(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_FLOAT(work.pos.y, 10.0F);
    work.pos.y = 20.0F;
    heights[3].hit = FALSE;
    step(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_FLOAT(work.pos.y, -500.0F);
    work.pos.y = 9500.0F;
    step(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_FLOAT(work.pos.y, 50.0F);
    work.pos.y = 10050.0F;
    step(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_FLOAT(work.pos.y, 10050.0F);
}

static void open_multi(int count)
{
    open_editor();
    act_mode = ACT_MULTI;
    calls[0] = 0;
    while (slot_count < count) {
        step(PDD_DGT_ST, PDD_DGT_TA);
    }
    calls[0] = 0;
}

TEST(a_row_grows_and_shrinks)
{
    open_multi(1);
    step(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_CALLS("make 2;");
    CHECK_INT(slot_count, 2);
    steps(20, PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(slot_count, 16);
    CHECK_INT(makes, 16);
    calls[0] = 0;
    step(PDD_DGT_ST, PDD_DGT_TB);
    CHECK_CALLS("kill 15;");
    CHECK_PTR(slot_tasks[15], NULL);
    steps(20, PDD_DGT_ST, PDD_DGT_TB);
    CHECK_INT(slot_count, 0);
    /* with none left, the pad still moves the cursor, but edits nothing */
    pad_press_repeat[0] = PDD_DGT_KU;
    step(PDD_DGT_TX, 0);
    CHECK_FLOAT(work.pos.x, 10.0F);
}

TEST(a_row_stands_away_from_the_camera)
{
    open_multi(3);
    step(0, 0);
    CHECK_VEC(works[0].pos, 10.0F, 20.0F, 30.0F);
    CHECK_VEC(works[1].pos, 10.0F, 25.0F, 25.0F);
    CHECK_VEC(works[2].pos, 10.0F, 25.0F, 20.0F);
    camera.ang.y = 0x4000;
    step(0, 0);
    CHECK_VEC(works[2].pos, 0.0F, 25.0F, 30.0F);
    /* on the highest surface no more than 100 below */
    world_count = 3;
    heights[0].hit = heights[1].hit = TRUE;
    heights[0].level = 90.0F;
    heights[1].level = 60.0F;
    heights[2].level = 300.0F;
    step(0, 0);
    CHECK_FLOAT(works[1].pos.y, 95.0F);
    heights[0].level = heights[1].level = -80.0F;
    step(0, 0);
    CHECK_FLOAT(works[1].pos.y, 25.0F);
    heights[1].level = -79.0F;
    step(0, 0);
    CHECK_FLOAT(works[1].pos.y, -74.0F);
}

TEST(a_row_spaces_out_and_rises)
{
    open_multi(2);
    step(PDD_DGT_ST, PDD_DGT_TX);
    CHECK_FLOAT(multi_height, 5.5F);
    steps(100, PDD_DGT_ST, PDD_DGT_TX);
    CHECK_FLOAT(multi_height, 55.5F); /* nothing stops it */
    steps(112, PDD_DGT_ST, PDD_DGT_TY);
    CHECK_FLOAT(multi_height, 0.0F);
    step(PDD_DGT_TA | PDD_DGT_KR, 0);
    CHECK_FLOAT(multi_spacing, 5.5F);
    CHECK_VEC(works[1].pos, 10.0F, 20.0F, 24.5F);
    steps(100, PDD_DGT_TA | PDD_DGT_KR, 0);
    CHECK_FLOAT(multi_spacing, 50.0F);
    steps(101, PDD_DGT_TA | PDD_DGT_KL, 0);
    CHECK_FLOAT(multi_spacing, 0.0F);
}

TEST(a_row_changes_kind_and_leaves_together)
{
    open_multi(3);
    step(PDD_DGT_TA, PDD_DGT_KU);
    CHECK_CALLS("kill 0;kill 1;kill 2;");
    CHECK_INT(editor_kind, 2);
    step(0, 0);
    CHECK_CALLS("make 4;make 4;make 4;");
    step(PDD_DGT_TA, PDD_DGT_KD);
    CHECK_INT(editor_kind, 0);
    step(0, 0);
    calls[0] = 0;
    step(PDD_DGT_TA, PDD_DGT_TB);
    CHECK_CALLS("kill 6;kill 7;kill 8;");
    CHECK_INT(slot_count, 0);
    CHECK_PTR(slot_tasks[2], NULL);
    CHECK_INT(act_mode, ACT_SYSTEM);
}

TEST(a_row_is_edited_and_added)
{
    open_multi(2);
    pad_press_repeat[0] = PDD_DGT_KU;
    step(PDD_DGT_TX, 0);
    CHECK_FLOAT(works[0].pos.x, 11.0F);
    sub_mode = SUB_ROTATION;
    step(PDD_DGT_TX, 0);
    CHECK_INT(works[0].ang.x, 0x10);
    sub_mode = SUB_SCALE;
    step(PDD_DGT_TX, 0);
    CHECK_FLOAT(works[0].scl.x, 2.0F);
    step(PDD_DGT_KR, 0);
    CHECK_FLOAT(work.pos.x, 12.0F);
    step(PDD_DGT_TA, PDD_DGT_TY);
    CHECK_INT(placement_count, 2);
    CHECK_VEC(entries[0].pos, 12.0F, 20.0F, 30.0F);
    CHECK_VEC(entries[1].pos, 12.0F, 25.0F, 25.0F);
}

TEST(the_system_mode_wakes_the_set_and_switches_it)
{
    open_editor();
    lay(3);
    placements[0].flags = placements[2].flags = PLACEMENT_USED;
    act_mode = ACT_SYSTEM;
    step(0, PDD_DGT_TB);
    CHECK_INT((Uint16)placements[0].flags, PLACEMENT_ACTIVE | PLACEMENT_USED);
    CHECK_INT((Uint16)placements[1].flags, PLACEMENT_ACTIVE);
    CHECK_INT((Uint16)placements[2].flags, PLACEMENT_ACTIVE | PLACEMENT_USED);
    CHECK_INT(placements[3].flags, 0);
    step(0, PDD_DGT_TX);
    CHECK_INT(common_set, FALSE);
    step(0, PDD_DGT_TX);
    CHECK_INT(common_set, TRUE);
}
#endif
