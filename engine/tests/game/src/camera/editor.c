/* the camera collision editor, src/camera/editor.c: its task's modes from
 * closed to open and back, the asks to open, the destructor, the set mode's
 * take, add, adjust, shape, level, priority, element, mode and speed keys,
 * the cursor's moves in eight directions and up and down, each element's
 * edits with their deltas and clamps (and the angle edit that lands in a
 * position), the system mode's pages, toggle and close, the markers drawn
 * in and out of range, the console's pages and blinking digits, the
 * collision placed at the cursor, and the editor's camera step */
#include "check.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* the matrix calls go to the trace under names of their own, since the
 * fakes' njSin and njCos bring in the fakes' matrix stack */
#define njPushMatrix trace_push
#define njPopMatrix trace_pop
#define njTranslate trace_translate
#define njScale trace_scale
#define njRotateX trace_rotate_x
#define njRotateY trace_rotate_y
#include "camera/editor.c"

/* ---- the trace ---------------------------------------------------------------- */

static char trace[8192];

static void add(const char *format, double a, double b, double c)
{
    size_t used = strlen(trace);

    if (used + 64 > sizeof trace) {
        return; /* full: the rest is dropped */
    }
    if (used > 0) {
        trace[used++] = ' ';
    }
    snprintf(trace + used, sizeof trace - used, format, a, b, c);
}

Bool njPushMatrix(NJS_MATRIX *m)
{
    CHECK_PTR(m, NULL);
    add("push", 0, 0, 0);
    return TRUE;
}

Bool njPopMatrix(Uint32 n)
{
    CHECK_INT(n, 1);
    add("pop", 0, 0, 0);
    return TRUE;
}

void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    CHECK_PTR(m, NULL);
    add("t(%g,%g,%g)", x, y, z);
}

void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    CHECK_PTR(m, NULL);
    add("s(%g,%g,%g)", sx, sy, sz);
}

void njRotateX(NJS_MATRIX *m, Angle ang)
{
    CHECK_PTR(m, NULL);
    add("x%g", (double)ang, 0, 0);
}

void njRotateY(NJS_MATRIX *m, Angle ang)
{
    CHECK_PTR(m, NULL);
    add("y%g", (double)ang, 0, 0);
}

static NJS_MODEL models[5];
NJS_OBJECT marker_object;
NJS_OBJECT marker_square_object;
NJS_OBJECT marker_box_object;
NJS_OBJECT marker_yellow_ball_object;
NJS_OBJECT marker_red_ball_object;

void draw_model(NJS_MODEL *model)
{
    static const char *names[5] = {"sphere", "square", "box", "yellow",
                                   "red"};
    int at = (int)(model - models);

    CHECK(at >= 0 && at < 5);
    add(names[at], 0, 0, 0);
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &cam_axes);
    CHECK_INT(n, 3);
    CHECK_INT(attr, NJD_DRAW_NORMAL);
    add("axes", 0, 0, 0);
}

static int materials;

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_FLOAT(red, 0.0F);
    CHECK_FLOAT(green, 0.0F);
    CHECK_FLOAT(blue, 0.0F);
    materials++;
}

static struct task_work *axes_at;
static int axes_draws;

void debug_draw_axes(struct task_work *work)
{
    axes_at = work;
    axes_draws++;
}

/* ---- the console --------------------------------------------------------------- */

static char printed[64][40];
static Int printed_at[64];
static int prints;
static int printed_d;
static Int printed_d_at;
static Int printed_d_digits;
static int prints_d;

void njPrintC(Int loc, const char *s)
{
    printed_at[prints & 63] = loc;
    strncpy(printed[prints & 63], s, 39);
    prints++;
}

void njPrintD(Int loc, Int val, Int digit)
{
    printed_d_at = loc;
    printed_d = val;
    printed_d_digits = digit;
    prints_d++;
}

/* ---- the camera, the player, the pads ------------------------------------------- */

static struct camera_mode modes[8];
struct camera_mode *camera_modes;
Sint16 camera_mode_count;
Sint16 camera_adjust_count;
static struct camera_collision layout[CAMERA_COLLISIONS_MAX + 1];
static Sint32 layout_count;
Sint32 *camera_collision_count;
struct camera_collision *camera_collisions;
static struct task_work camera_at;
struct task_work *camera_work;
static struct task_work player;
struct task_work *player_work[8];

static void editor_step(struct camera_view *view)
{
    (void)view;
}

static struct task_work *taken_work;
static void (*taken_step)(struct camera_view *);
static int takes;
static int releases;

void camera_take(struct task_work *work, void (*step)(struct camera_view *))
{
    taken_work = work;
    taken_step = step;
    takes++;
}

void camera_release(void)
{
    releases++;
}

void camera_orbit(struct camera_view *view)
{
    (void)view;
}

static int flags_off;

Bool debug_set_flag(Sint16 on)
{
    CHECK_INT(on, 0);
    flags_off++;
    return TRUE;
}

static int pad_offs;
static int pad_ons;
static int pause_offs;
static int pause_ons;

void pad_disable(void)
{
    pad_offs++;
}

void pad_enable(void)
{
    pad_ons++;
}

void pause_disable(void)
{
    pause_offs++;
}

void pause_enable(void)
{
    pause_ons++;
}

/* ---- the task -------------------------------------------------------------------- */

static struct task task;
static struct task_work work;
static int create_flags;
static int create_level;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *))
{
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    create_flags = flags;
    create_level = level;
    return &task;
}

static PDS_PERIPHERAL pad;

static void setup(void)
{
    static const Sint8 levels[8] = {
        CAMERA_LEVEL_NORMAL, CAMERA_LEVEL_AREA,  CAMERA_LEVEL_NORMAL,
        CAMERA_LEVEL_COMP,   CAMERA_LEVEL_COLI,  CAMERA_LEVEL_AREA,
        CAMERA_LEVEL_EVENT,  CAMERA_LEVEL_NORMAL};
    int i;

    for (i = 0; i < 8; i++) {
        modes[i].level = levels[i];
        modes[i].editor = NULL;
    }
    modes[2].editor = editor_step;
    camera_modes = modes;
    camera_mode_count = 8;
    camera_adjust_count = 5;
    camera_collision_count = &layout_count;
    camera_collisions = layout;
    camera_work = &camera_at;
    player_work[0] = &player;
    marker_object.model = &models[0];
    marker_square_object.model = &models[1];
    marker_box_object.model = &models[2];
    marker_yellow_ball_object.model = &models[3];
    marker_red_ball_object.model = &models[4];
    per_info[0] = &pad;
    memset(&pad, 0, sizeof pad);
}

static void step(void)
{
    task.step(&task);
}

/* an open editor with the cursor on the player at (100, 20, -50) */
static void open_editor(void)
{
    setup();
    player.pos.x = 100.0F;
    player.pos.y = 20.0F;
    player.pos.z = -50.0F;
    camera_editor_create();
    step();
    CHECK_INT(camera_editor_request_open(), 0);
    step();
    CHECK_INT(work.mode, CAMERA_EDITOR_OPEN);
    trace[0] = '\0';
    prints = 0;
    takes = 0;
}

/* a step with these held and these pressed */
static void keys(Uint32 on, Uint32 press)
{
    pad.on = on;
    pad.press = press;
    step();
    pad.on = 0;
    pad.press = 0;
}

static Bool near(Float a, Float b)
{
    return fabsf(a - b) < 0.001F;
}

/* ---- the task ----------------------------------------------------------------- */

TEST(create_and_first_step)
{
    setup();
    CHECK_INT(camera_editor_request_open(), -1);
    camera_editor_create();
    CHECK_INT(create_flags, TASK_WORK);
    CHECK_INT(create_level, 1);
    CHECK(task.step == camera_editor_step);
    /* until the task steps, the editor can't open */
    CHECK_INT(camera_editor_request_open(), -1);
    step();
    CHECK_PTR(cam_work, &work);
    CHECK_INT(work.mode, CAMERA_EDITOR_CLOSED);
    CHECK(task.destructor == camera_editor_destroy);
    step();
    step();
    CHECK_INT(work.mode, CAMERA_EDITOR_CLOSED);
    CHECK_INT(takes + pad_offs + pause_offs, 0);
}

TEST(asks_to_open)
{
    setup();
    camera_editor_create();
    step();
    CHECK_INT(camera_editor_request_open(), 0);
    CHECK_INT(work.mode, CAMERA_EDITOR_OPENING);
    /* asked again while opening, or open, it changes nothing */
    CHECK_INT(camera_editor_request_open(), 0);
    CHECK_INT(work.mode, CAMERA_EDITOR_OPENING);
    work.mode = CAMERA_EDITOR_OPEN;
    CHECK_INT(camera_editor_request_open(), 0);
    CHECK_INT(work.mode, CAMERA_EDITOR_OPEN);
    work.mode = CAMERA_EDITOR_CLOSING;
    CHECK_INT(camera_editor_request_open(), -1);
    CHECK_INT(work.mode, CAMERA_EDITOR_CLOSING);
    work.mode = CAMERA_EDITOR_WAIT;
    CHECK_INT(camera_editor_request_open(), 0);
    CHECK_INT(work.mode, CAMERA_EDITOR_WAIT);
}

TEST(opening_sets_everything_up)
{
    setup();
    player.pos.x = 100.0F;
    player.pos.y = 20.0F;
    player.pos.z = -50.0F;
    player.ang.x = 3;
    player.ang.y = 0x4000;
    player.ang.z = 5;
    camera_editor_create();
    step();
    cam_float_delta = 7.0F;
    cam_hex_delta = 7;
    cam_element = ELEMENT_DISTANCE;
    cam_speed = 7.0F;
    cam_level = CAMERA_LEVEL_COLI;
    cam_shown = FALSE;
    cam_page = PAGE_NONE;
    work.submode = CONSOLE_SYSTEM;
    camera_editor_request_open();
    step();
    CHECK_INT(work.mode, CAMERA_EDITOR_OPEN);
    CHECK_INT(work.submode, CONSOLE_SET);
    CHECK_FLOAT(cam_float_delta, 1.0F);
    CHECK_INT(cam_hex_delta, 0x10);
    CHECK_INT(cam_element, ELEMENT_COLPOS);
    CHECK_FLOAT(cam_speed, 1.0F);
    CHECK_INT(cam_level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(cam_shown, TRUE);
    CHECK_INT(cam_page, PAGE_ALL);
    CHECK_FLOAT(work.pos.x, 100.0F);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK_FLOAT(work.pos.z, -50.0F);
    CHECK_INT(work.ang.x, 3);
    CHECK_INT(work.ang.y, 0x4000);
    CHECK_INT(work.ang.z, 5);
    CHECK_FLOAT(cam_edited.col_pos.x, 100.0F);
    CHECK_PTR(taken_work, &work);
    CHECK(taken_step == camera_orbit);
    /* the element's take, then the open's */
    CHECK_INT(takes, 2);
    CHECK_INT(pad_offs, 1);
    CHECK_INT(pause_offs, 1);
    CHECK_INT(flags_off, 0);
    /* the step that opens doesn't run the editor */
    CHECK_INT(prints, 0);
    CHECK_INT(axes_draws, 0);
}

TEST(closing_gives_everything_back)
{
    open_editor();
    work.mode = CAMERA_EDITOR_CLOSING;
    step();
    CHECK_INT(work.mode, CAMERA_EDITOR_CLOSED);
    CHECK_INT(pad_ons, 1);
    CHECK_INT(pause_ons, 1);
    CHECK_INT(flags_off, 1);
    CHECK_INT(releases, 1);
    CHECK_INT(prints, 0);
    /* it can open again */
    CHECK_INT(camera_editor_request_open(), 0);
    step();
    CHECK_INT(work.mode, CAMERA_EDITOR_OPEN);
    CHECK_INT(pad_offs, 2);
}

TEST(waiting_and_unknown_modes_do_nothing)
{
    open_editor();
    work.mode = CAMERA_EDITOR_WAIT;
    step();
    CHECK_INT(work.mode, CAMERA_EDITOR_WAIT);
    work.mode = 9;
    step();
    CHECK_INT(work.mode, 9);
    work.mode = -1;
    step();
    CHECK_INT(work.mode, -1);
    CHECK_INT(prints + takes + releases, 0);
}

TEST(the_destructor_clears_the_flag_unless_closed)
{
    static const Sint8 on[] = {CAMERA_EDITOR_OPENING, CAMERA_EDITOR_OPEN,
                               CAMERA_EDITOR_CLOSING};
    static const Sint8 off[] = {CAMERA_EDITOR_INIT, CAMERA_EDITOR_CLOSED,
                                CAMERA_EDITOR_WAIT, 9};
    int i;

    setup();
    camera_editor_create();
    step();
    for (i = 0; i < 4; i++) {
        work.mode = off[i];
        task.destructor(&task);
    }
    CHECK_INT(flags_off, 0);
    for (i = 0; i < 3; i++) {
        work.mode = on[i];
        task.destructor(&task);
        CHECK_INT(flags_off, i + 1);
    }
    CHECK_INT(pad_ons + pause_ons + releases, 0);
}

/* ---- the set mode: start held ----------------------------------------------- */

static void lay(int i, Float x, Sint8 mode, Uint8 adjust)
{
    memset(&layout[i], 0, sizeof layout[i]);
    layout[i].col_pos.x = 100.0F + x;
    layout[i].col_pos.y = 20.0F;
    layout[i].col_pos.z = -50.0F;
    layout[i].mode = mode;
    layout[i].adjust = adjust;
    layout[i].priority = (Sint8)(i + 1);
}

TEST(start_a_takes_the_nearest_collision_out)
{
    open_editor();
    lay(0, 1000.0F, 0, 0);
    lay(1, 50.0F, 1, 1);
    lay(2, -30.0F, 3, 2);
    lay(3, 300.0F, 4, 3);
    layout_count = 4;
    cam_element = ELEMENT_DIRPOS;
    keys(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(layout_count, 3);
    CHECK_INT(cam_edited.priority, 3);
    CHECK_FLOAT(cam_edited.col_pos.x, 70.0F);
    CHECK_INT(cam_mode, 3);
    CHECK_INT(cam_adjust, 2);
    CHECK_INT(cam_level, CAMERA_LEVEL_COMP);
    /* the rest close up */
    CHECK_INT(layout[0].priority, 1);
    CHECK_INT(layout[1].priority, 2);
    CHECK_INT(layout[2].priority, 4);
    CHECK_INT(cam_element, ELEMENT_COLPOS);
    CHECK(taken_step == camera_orbit);
}

TEST(start_a_takes_nothing_out_of_range)
{
    open_editor();
    lay(0, 200.0F, 0, 0);
    lay(1, -200.0F, 1, 0);
    layout_count = 2;
    cam_edited.priority = 9;
    cam_element = ELEMENT_DISTANCE;
    keys(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(layout_count, 2);
    CHECK_INT(cam_edited.priority, 9);
    /* the element still goes back to the collision's position */
    CHECK_INT(cam_element, ELEMENT_COLPOS);
    CHECK_INT(takes, 1);
    lay(1, 199.9F, 1, 0);
    keys(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(layout_count, 1);
}

TEST(start_a_with_no_collisions_takes_nothing)
{
    open_editor();
    layout_count = 0;
    cam_edited.priority = 9;
    keys(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(layout_count, 0);
    CHECK_INT(cam_edited.priority, 9);
}

TEST(start_a_takes_the_later_of_two_as_near)
{
    open_editor();
    lay(0, 30.0F, 0, 0);
    lay(1, -30.0F, 2, 0);
    lay(2, 500.0F, 0, 0);
    layout_count = 3;
    keys(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(cam_edited.priority, 2);
    CHECK_INT(cam_mode, 2);
    /* even the first, the act's default, can be taken */
    keys(PDD_DGT_ST, PDD_DGT_TA);
    CHECK_INT(cam_edited.priority, 1);
    CHECK_INT(layout_count, 1);
    CHECK_INT(layout[0].priority, 3);
}

TEST(start_b_adds_a_copy_and_places_a_new_one)
{
    open_editor();
    layout_count = 1;
    cam_edited.col_pos.x = 5.0F;
    cam_edited.priority = 7;
    cam_edited.mode = 2;
    cam_edited.distance = 33.0F;
    work.pos.x = 11.0F;
    keys(PDD_DGT_ST, PDD_DGT_TB);
    CHECK_INT(layout_count, 2);
    CHECK_FLOAT(layout[1].col_pos.x, 5.0F);
    CHECK_INT(layout[1].priority, 7);
    CHECK_FLOAT(cam_edited.col_pos.x, 11.0F);
    CHECK_INT(cam_edited.priority, 7);
    CHECK_INT(cam_edited.mode, 2);
    CHECK_FLOAT(cam_edited.distance, 33.0F);
}

TEST(start_b_adds_nothing_to_a_full_layout)
{
    open_editor();
    cam_shown = FALSE;
    layout_count = CAMERA_COLLISIONS_MAX - 1;
    keys(PDD_DGT_ST, PDD_DGT_TB);
    CHECK_INT(layout_count, CAMERA_COLLISIONS_MAX);
    cam_edited.col_pos.x = 5.0F;
    work.pos.x = 12.0F;
    keys(PDD_DGT_ST, PDD_DGT_TB);
    CHECK_INT(layout_count, CAMERA_COLLISIONS_MAX);
    CHECK_FLOAT(cam_edited.col_pos.x, 12.0F);
}

TEST(start_x_steps_the_adjust_mode_round)
{
    int i;

    open_editor();
    cam_adjust = 0;
    for (i = 1; i < 5; i++) {
        keys(PDD_DGT_ST, PDD_DGT_TX);
        CHECK_INT(cam_adjust, i);
        CHECK_INT(cam_edited.adjust, i);
    }
    keys(PDD_DGT_ST, PDD_DGT_TX);
    CHECK_INT(cam_adjust, 0);
    CHECK_INT(cam_edited.adjust, 0);
}

TEST(start_y_steps_the_shape_round)
{
    open_editor();
    cam_edited.type = CAMCOL_SPHERE;
    keys(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_INT(cam_edited.type, CAMCOL_PLANE);
    keys(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_INT(cam_edited.type, CAMCOL_BLOCK);
    keys(PDD_DGT_ST, PDD_DGT_TY);
    CHECK_INT(cam_edited.type, CAMCOL_SPHERE);
}

TEST(start_takes_one_key_at_a_time)
{
    open_editor();
    layout_count = 0;
    cam_adjust = 0;
    cam_edited.type = 0;
    /* B before X and Y */
    keys(PDD_DGT_ST, PDD_DGT_TB | PDD_DGT_TX | PDD_DGT_TY);
    CHECK_INT(layout_count, 1);
    CHECK_INT(cam_adjust, 0);
    keys(PDD_DGT_ST, PDD_DGT_TX | PDD_DGT_TY);
    CHECK_INT(cam_adjust, 1);
    CHECK_INT(cam_edited.type, 0);
    /* start with A held is start */
    keys(PDD_DGT_ST | PDD_DGT_TA, PDD_DGT_TY);
    CHECK_INT(cam_edited.type, 1);
    CHECK_INT(work.submode, CONSOLE_SET);
}

/* ---- the set mode: A held -------------------------------------------------- */

TEST(a_b_turns_to_the_system_mode_and_back)
{
    open_editor();
    keys(PDD_DGT_TA, PDD_DGT_TB);
    CHECK_INT(work.submode, CONSOLE_SYSTEM);
    keys(PDD_DGT_TA, PDD_DGT_TB);
    CHECK_INT(work.submode, CONSOLE_SET);
}

TEST(a_x_steps_the_level_and_finds_a_mode_at_it)
{
    open_editor();
    cam_mode = 0;
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(cam_level, CAMERA_LEVEL_AREA);
    CHECK_INT(cam_mode, 1);
    CHECK_INT(cam_edited.mode, 1);
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(cam_level, CAMERA_LEVEL_COMP);
    CHECK_INT(cam_mode, 3);
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(cam_level, CAMERA_LEVEL_COLI);
    CHECK_INT(cam_mode, 4);
    /* back to NORMAL, wrapping round past the last mode */
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(cam_level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(cam_mode, 7);
    cam_mode = 6;
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(cam_mode, 1);
    /* a mode already at the level stays */
    cam_level = CAMERA_LEVEL_COLI;
    cam_mode = 2;
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(cam_mode, 2);
    CHECK_INT(cam_edited.mode, 2);
}

TEST(a_x_keeps_the_event_level)
{
    open_editor();
    cam_level = CAMERA_LEVEL_EVENT;
    cam_mode = 0;
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(cam_level, CAMERA_LEVEL_EVENT);
    CHECK_INT(cam_mode, 6);
}

TEST(a_y_steps_the_priority_round)
{
    int i;

    open_editor();
    cam_edited.priority = 0;
    for (i = 1; i < PRIORITIES; i++) {
        keys(PDD_DGT_TA, PDD_DGT_TY);
        CHECK_INT(cam_edited.priority, i);
    }
    keys(PDD_DGT_TA, PDD_DGT_TY);
    CHECK_INT(cam_edited.priority, 0);
}

TEST(a_up_and_down_pick_the_element)
{
    open_editor();
    keys(PDD_DGT_TA, PDD_DGT_KU);
    CHECK_INT(cam_element, ELEMENT_DISTANCE);
    CHECK_INT(takes, 1);
    keys(PDD_DGT_TA, PDD_DGT_KD);
    CHECK_INT(cam_element, ELEMENT_COLPOS);
    keys(PDD_DGT_TA, PDD_DGT_KD);
    keys(PDD_DGT_TA, PDD_DGT_KD);
    CHECK_INT(cam_element, ELEMENT_COLANG);
    keys(PDD_DGT_TA, PDD_DGT_KU);
    CHECK_INT(cam_element, ELEMENT_COLSCL);
}

TEST(a_left_and_right_pick_a_mode_at_the_level)
{
    open_editor();
    cam_level = CAMERA_LEVEL_NORMAL;
    cam_mode = 0;
    keys(PDD_DGT_TA, PDD_DGT_KR);
    CHECK_INT(cam_mode, 2);
    CHECK_INT(cam_edited.mode, 2);
    keys(PDD_DGT_TA, PDD_DGT_KR);
    CHECK_INT(cam_mode, 7);
    keys(PDD_DGT_TA, PDD_DGT_KR);
    CHECK_INT(cam_mode, 0);
    keys(PDD_DGT_TA, PDD_DGT_KL);
    CHECK_INT(cam_mode, 7);
    keys(PDD_DGT_TA, PDD_DGT_KL);
    CHECK_INT(cam_mode, 2);
    CHECK_INT(takes, 5);
    /* a level with one mode stays on it */
    cam_level = CAMERA_LEVEL_COMP;
    cam_mode = 3;
    keys(PDD_DGT_TA, PDD_DGT_KL);
    CHECK_INT(cam_mode, 3);
    keys(PDD_DGT_TA, PDD_DGT_KR);
    CHECK_INT(cam_mode, 3);
}

TEST(a_l_and_r_slow_and_speed_the_cursor)
{
    int i;

    open_editor();
    keys(PDD_DGT_TA | PDD_DGT_TR, 0);
    CHECK(near(cam_speed, 1.1F));
    for (i = 0; i < 15; i++) {
        keys(PDD_DGT_TA | PDD_DGT_TL, 0);
    }
    CHECK_FLOAT(cam_speed, 0.0F);
    /* L wins over R */
    keys(PDD_DGT_TA | PDD_DGT_TL | PDD_DGT_TR, 0);
    CHECK_FLOAT(cam_speed, 0.0F);
    /* a press of a key comes first */
    cam_edited.priority = 0;
    keys(PDD_DGT_TA | PDD_DGT_TR, PDD_DGT_TY);
    CHECK_FLOAT(cam_speed, 0.0F);
    CHECK_INT(cam_edited.priority, 1);
}

TEST(each_element_takes_its_camera)
{
    open_editor();
    cam_mode = 0;
    for (cam_element = 0; cam_element < ELEMENTS; cam_element++) {
        taken_step = NULL;
        element_take_camera(&work);
        if (cam_element == ELEMENT_CAMANG) {
            CHECK(taken_step == NULL);
        } else {
            CHECK(taken_step == camera_orbit);
        }
    }
    cam_mode = 2;
    for (cam_element = 0; cam_element < ELEMENTS; cam_element++) {
        taken_step = NULL;
        element_take_camera(&work);
        switch (cam_element) {
        case ELEMENT_CAMPOS:
        case ELEMENT_DIRPOS:
        case ELEMENT_DISTANCE:
            CHECK(taken_step == editor_step);
            break;
        case ELEMENT_CAMANG:
            CHECK(taken_step == NULL);
            break;
        default:
            CHECK(taken_step == camera_orbit);
        }
    }
    CHECK_PTR(taken_work, &work);
}

/* ---- moving the cursor ------------------------------------------------------- */

struct way {
    Uint32 keys;
    Float x, z;
};

TEST(the_cursor_moves_in_eight_directions)
{
    static const struct way ways[] = {
        {PDD_DGT_KU, 0.0F, -2.0F},
        {PDD_DGT_KD, 0.0F, 2.0F},
        {PDD_DGT_KL, -2.0F, 0.0F},
        {PDD_DGT_KR, 2.0F, 0.0F},
        {PDD_DGT_KU | PDD_DGT_KL, -1.41421F, -1.41421F},
        {PDD_DGT_KU | PDD_DGT_KR, 1.41421F, -1.41421F},
        {PDD_DGT_KD | PDD_DGT_KL, -1.41421F, 1.41421F},
        {PDD_DGT_KD | PDD_DGT_KR, 1.41421F, 1.41421F},
        /* up wins over down, and left over right */
        {PDD_DGT_KU | PDD_DGT_KD, 0.0F, -2.0F},
        {PDD_DGT_KL | PDD_DGT_KR, -2.0F, 0.0F},
    };
    size_t i;

    open_editor();
    cam_speed = 2.0F;
    for (i = 0; i < sizeof ways / sizeof ways[0]; i++) {
        cam_edited.col_pos.x = 10.0F;
        cam_edited.col_pos.y = 20.0F;
        cam_edited.col_pos.z = 30.0F;
        keys(ways[i].keys, 0);
        CHECK(near(cam_edited.col_pos.x, 10.0F + ways[i].x));
        CHECK_FLOAT(cam_edited.col_pos.y, 20.0F);
        CHECK(near(cam_edited.col_pos.z, 30.0F + ways[i].z));
        CHECK_FLOAT(work.pos.x, cam_edited.col_pos.x);
        CHECK_FLOAT(work.pos.y, 20.0F);
        CHECK_FLOAT(work.pos.z, cam_edited.col_pos.z);
    }
}

TEST(the_cursor_moves_as_the_camera_faces)
{
    open_editor();
    camera_at.ang.y = 0x4000;
    cam_edited.col_pos.x = 0.0F;
    cam_edited.col_pos.z = 0.0F;
    keys(PDD_DGT_KU, 0);
    CHECK(near(cam_edited.col_pos.x, -1.0F));
    CHECK(near(cam_edited.col_pos.z, 0.0F));
}

TEST(l_and_r_move_the_cursor_up_and_down)
{
    open_editor();
    cam_speed = 3.0F;
    cam_edited.col_pos.y = 20.0F;
    keys(PDD_DGT_TL, 0);
    CHECK_FLOAT(cam_edited.col_pos.y, 23.0F);
    keys(PDD_DGT_TR, 0);
    CHECK_FLOAT(cam_edited.col_pos.y, 20.0F);
    keys(PDD_DGT_TL | PDD_DGT_TR, 0);
    CHECK_FLOAT(cam_edited.col_pos.y, 23.0F);
    CHECK_FLOAT(work.pos.y, 23.0F);
}

TEST(the_cursor_goes_to_the_elements_point)
{
    open_editor();
    cam_edited.col_pos.x = 1.0F;
    cam_edited.cam_pos.x = 2.0F;
    cam_edited.cam_pos.y = 4.0F;
    cam_edited.cam_pos.z = 6.0F;
    cam_edited.dir_pos.x = 3.0F;
    cam_element = ELEMENT_COLSCL;
    keys(0, 0);
    CHECK_FLOAT(work.pos.x, 1.0F);
    cam_element = ELEMENT_COLANG;
    work.pos.x = 0.0F;
    keys(0, 0);
    CHECK_FLOAT(work.pos.x, 1.0F);
    cam_element = ELEMENT_CAMPOS;
    keys(PDD_DGT_KR | PDD_DGT_TL, 0);
    CHECK_FLOAT(work.pos.x, 3.0F);
    CHECK_FLOAT(work.pos.y, 5.0F);
    CHECK_FLOAT(work.pos.z, 6.0F);
    CHECK_FLOAT(cam_edited.cam_pos.x, 3.0F);
    CHECK_FLOAT(cam_edited.cam_pos.y, 5.0F);
    cam_element = ELEMENT_DIRPOS;
    keys(0, 0);
    CHECK_FLOAT(work.pos.x, 3.0F);
    CHECK_FLOAT(cam_edited.dir_pos.x, 3.0F);
}

TEST(the_cursor_stays_for_angles_distance_and_held_buttons)
{
    open_editor();
    work.pos.x = 77.0F;
    cam_element = ELEMENT_CAMANG;
    keys(PDD_DGT_KR | PDD_DGT_TL, 0);
    CHECK_FLOAT(work.pos.x, 77.0F);
    cam_element = ELEMENT_DISTANCE;
    keys(PDD_DGT_KR | PDD_DGT_TL, 0);
    CHECK_FLOAT(work.pos.x, 77.0F);
    cam_element = ELEMENT_CAMPOS;
    cam_edited.cam_pos.x = 0.0F;
    cam_edited.cam_pos.y = 0.0F;
    keys(PDD_DGT_TB | PDD_DGT_KR | PDD_DGT_TL, 0);
    keys(PDD_DGT_TX | PDD_DGT_KR | PDD_DGT_TL, 0);
    keys(PDD_DGT_TY | PDD_DGT_KR | PDD_DGT_TL, 0);
    CHECK_FLOAT(cam_edited.cam_pos.x, 0.0F);
}

/* ---- editing -------------------------------------------------------------------- */

TEST(left_and_right_scale_the_float_delta)
{
    open_editor();
    keys(0, PDD_DGT_KL);
    CHECK(near(cam_float_delta, 10.0F));
    keys(0, PDD_DGT_KL);
    CHECK(near(cam_float_delta, 100.0F));
    keys(0, PDD_DGT_KL);
    CHECK_FLOAT(cam_float_delta, 100.0F);
    cam_float_delta = 1.0F;
    keys(0, PDD_DGT_KR);
    CHECK_FLOAT(cam_float_delta, 0.1F);
    keys(0, PDD_DGT_KR);
    CHECK_FLOAT(cam_float_delta, 0.1F);
    /* left wins */
    keys(0, PDD_DGT_KL | PDD_DGT_KR);
    CHECK(near(cam_float_delta, 1.0F));
    /* the distance's too */
    cam_element = ELEMENT_DISTANCE;
    cam_float_delta = 50.0F;
    keys(0, PDD_DGT_KL);
    CHECK_FLOAT(cam_float_delta, 100.0F);
    cam_float_delta = 0.5F;
    keys(0, PDD_DGT_KR);
    CHECK_FLOAT(cam_float_delta, 0.1F);
    keys(0, PDD_DGT_KL | PDD_DGT_KR);
    CHECK(near(cam_float_delta, 1.0F));
}

TEST(left_and_right_scale_the_hex_delta)
{
    open_editor();
    cam_element = ELEMENT_COLANG;
    keys(0, PDD_DGT_KL);
    CHECK_INT(cam_hex_delta, 0x100);
    keys(0, PDD_DGT_KL);
    CHECK_INT(cam_hex_delta, 0x1000);
    keys(0, PDD_DGT_KL);
    CHECK_INT(cam_hex_delta, 0x1000);
    cam_hex_delta = 0x10;
    keys(0, PDD_DGT_KR);
    CHECK_INT(cam_hex_delta, 1);
    keys(0, PDD_DGT_KR);
    CHECK_INT(cam_hex_delta, 1);
    cam_element = ELEMENT_CAMANG;
    keys(0, PDD_DGT_KL | PDD_DGT_KR);
    CHECK_INT(cam_hex_delta, 0x10);
    CHECK_FLOAT(cam_float_delta, 1.0F);
}

TEST(x_y_and_b_edit_a_points_axes)
{
    static const enum element elements[] = {ELEMENT_COLPOS, ELEMENT_CAMPOS,
                                            ELEMENT_DIRPOS};
    int i;

    open_editor();
    for (i = 0; i < 3; i++) {
        NJS_POINT3 *point = elements[i] == ELEMENT_COLPOS ? &cam_edited.col_pos
                            : elements[i] == ELEMENT_CAMPOS
                                ? &cam_edited.cam_pos
                                : &cam_edited.dir_pos;

        cam_element = elements[i];
        cam_float_delta = 10.0F;
        point->x = point->y = point->z = 0.0F;
        keys(PDD_DGT_TX | PDD_DGT_KU, 0);
        CHECK_FLOAT(point->x, 10.0F);
        keys(PDD_DGT_TX | PDD_DGT_KD, 0);
        keys(PDD_DGT_TX | PDD_DGT_KD, 0);
        CHECK_FLOAT(point->x, -10.0F);
        /* up and down at once cancel */
        keys(PDD_DGT_TX | PDD_DGT_KU | PDD_DGT_KD, 0);
        CHECK_FLOAT(point->x, -10.0F);
        keys(PDD_DGT_TY | PDD_DGT_KU, 0);
        CHECK_FLOAT(point->y, 10.0F);
        keys(PDD_DGT_TY | PDD_DGT_KD, 0);
        keys(PDD_DGT_TY | PDD_DGT_KD, 0);
        CHECK_FLOAT(point->y, -10.0F);
        keys(PDD_DGT_TB | PDD_DGT_KU, 0);
        CHECK_FLOAT(point->z, 10.0F);
        keys(PDD_DGT_TB | PDD_DGT_KD, 0);
        keys(PDD_DGT_TB | PDD_DGT_KD, 0);
        CHECK_FLOAT(point->z, -10.0F);
        /* X before Y before B */
        keys(PDD_DGT_TX | PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_KU, 0);
        CHECK_FLOAT(point->x, 0.0F);
        CHECK_FLOAT(point->y, -10.0F);
        keys(PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_KU, 0);
        CHECK_FLOAT(point->y, 0.0F);
        CHECK_FLOAT(point->z, -10.0F);
        /* the cursor follows */
        CHECK_FLOAT(work.pos.x, 0.0F);
        CHECK_FLOAT(work.pos.y, 0.0F);
        CHECK_FLOAT(work.pos.z, -10.0F);
    }
}

TEST(a_scale_never_goes_below_0_and_the_cursor_stays)
{
    open_editor();
    cam_element = ELEMENT_COLSCL;
    cam_edited.type = CAMCOL_BLOCK;
    cam_edited.col_scl.x = 0.5F;
    cam_edited.col_scl.y = 0.5F;
    cam_edited.col_scl.z = 0.5F;
    work.pos.x = 66.0F;
    keys(PDD_DGT_TX | PDD_DGT_KD, 0);
    CHECK_FLOAT(cam_edited.col_scl.x, 0.0F);
    keys(PDD_DGT_TY | PDD_DGT_KD, 0);
    CHECK_FLOAT(cam_edited.col_scl.y, 0.0F);
    keys(PDD_DGT_TB | PDD_DGT_KD, 0);
    CHECK_FLOAT(cam_edited.col_scl.z, 0.0F);
    CHECK_FLOAT(work.pos.x, 66.0F);
    keys(PDD_DGT_TB | PDD_DGT_KU, 0);
    CHECK_FLOAT(cam_edited.col_scl.z, 1.0F);
    CHECK_FLOAT(cam_edited.col_scl.x, 0.0F);
    /* 0 itself stays */
    cam_edited.col_scl.x = 0.0F;
    keys(PDD_DGT_TX, 0);
    CHECK_FLOAT(cam_edited.col_scl.x, 0.0F);
}

TEST(a_spheres_radius_follows_its_square_a_step_late)
{
    open_editor();
    cam_element = ELEMENT_COLSCL;
    cam_edited.type = CAMCOL_SPHERE;
    cam_edited.col_scl.x = 0.0F;
    cam_edited.col_scl.z = 16.0F;
    cam_float_delta = 9.0F;
    keys(PDD_DGT_TB | PDD_DGT_KU, 0);
    CHECK_FLOAT(cam_edited.col_scl.z, 25.0F);
    CHECK_FLOAT(cam_edited.col_scl.x, 4.0F);
    keys(0, 0);
    CHECK_FLOAT(cam_edited.col_scl.x, 5.0F);
    /* a plane's x is its own */
    cam_edited.type = CAMCOL_PLANE;
    cam_edited.col_scl.x = 2.0F;
    keys(0, 0);
    CHECK_FLOAT(cam_edited.col_scl.x, 2.0F);
}

TEST(x_and_y_edit_the_angles)
{
    open_editor();
    cam_element = ELEMENT_COLANG;
    cam_hex_delta = 0x100;
    cam_edited.col_ang_x = 0;
    cam_edited.col_ang_y = 0xff80;
    keys(PDD_DGT_TX | PDD_DGT_KU, 0);
    CHECK_INT(cam_edited.col_ang_x, 0x100);
    keys(PDD_DGT_TX | PDD_DGT_KD, 0);
    keys(PDD_DGT_TX | PDD_DGT_KD, 0);
    CHECK_INT(cam_edited.col_ang_x, 0xff00);
    keys(PDD_DGT_TY | PDD_DGT_KU, 0);
    CHECK_INT(cam_edited.col_ang_y, 0x0080);
    keys(PDD_DGT_TY | PDD_DGT_KD, 0);
    CHECK_INT(cam_edited.col_ang_y, 0xff80);
    keys(PDD_DGT_TX | PDD_DGT_TY | PDD_DGT_KU, 0);
    CHECK_INT(cam_edited.col_ang_x, 0);
    CHECK_INT(cam_edited.col_ang_y, 0xff80);
    cam_element = ELEMENT_CAMANG;
    cam_edited.cam_ang_x = 0;
    cam_edited.cam_ang_y = 0;
    keys(PDD_DGT_TX | PDD_DGT_KU, 0);
    keys(PDD_DGT_TY | PDD_DGT_KD, 0);
    CHECK_INT(cam_edited.cam_ang_x, 0x100);
    CHECK_INT(cam_edited.cam_ang_y, 0xff00);
    CHECK_INT(cam_edited.col_ang_x, 0);
    keys(PDD_DGT_TX | PDD_DGT_KU | PDD_DGT_KD, 0);
    CHECK_INT(cam_edited.cam_ang_x, 0x100);
}

static Uint32 bits_of(Float *f)
{
    Uint32 b;

    memcpy(&b, f, sizeof b);
    return b;
}

TEST(b_edits_a_position_in_place_of_a_third_angle)
{
    Uint32 before;
    Uint32 after;

    open_editor();
    cam_element = ELEMENT_COLANG;
    cam_hex_delta = 0x10;
    cam_edited.col_pos.x = 1.0F;
    before = bits_of(&cam_edited.col_pos.x);
    keys(PDD_DGT_TB | PDD_DGT_KU, 0);
    after = bits_of(&cam_edited.col_pos.x);
    CHECK_INT(after, (before & 0xffff0000) | ((before + 0x10) & 0xffff));
    CHECK_INT(cam_edited.col_ang_x + cam_edited.col_ang_y, 0);
    keys(PDD_DGT_TB | PDD_DGT_KD, 0);
    CHECK_INT(bits_of(&cam_edited.col_pos.x), before);
    keys(PDD_DGT_TB | PDD_DGT_KD, 0);
    CHECK_INT(bits_of(&cam_edited.col_pos.x),
              (before & 0xffff0000) | ((before - 0x10) & 0xffff));
    cam_element = ELEMENT_CAMANG;
    cam_edited.dir_pos.x = 1.0F;
    before = bits_of(&cam_edited.dir_pos.x);
    keys(PDD_DGT_TB | PDD_DGT_KU, 0);
    CHECK_INT(bits_of(&cam_edited.dir_pos.x),
              (before & 0xffff0000) | ((before + 0x10) & 0xffff));
}

TEST(x_edits_the_distance)
{
    open_editor();
    cam_element = ELEMENT_DISTANCE;
    cam_edited.distance = 5.0F;
    keys(PDD_DGT_TX | PDD_DGT_KU, 0);
    CHECK_FLOAT(cam_edited.distance, 6.0F);
    keys(PDD_DGT_TX | PDD_DGT_KD, 0);
    keys(PDD_DGT_TX | PDD_DGT_KD, 0);
    CHECK_FLOAT(cam_edited.distance, 4.0F);
    keys(PDD_DGT_TX | PDD_DGT_KD | PDD_DGT_KU, 0);
    CHECK_FLOAT(cam_edited.distance, 4.0F);
    /* Y and B don't, and nor does up alone */
    keys(PDD_DGT_TY | PDD_DGT_KU, 0);
    keys(PDD_DGT_TB | PDD_DGT_KU, 0);
    keys(PDD_DGT_KU, 0);
    CHECK_FLOAT(cam_edited.distance, 4.0F);
    /* a negative distance is kept */
    cam_float_delta = 10.0F;
    keys(PDD_DGT_TX | PDD_DGT_KD, 0);
    CHECK_FLOAT(cam_edited.distance, -6.0F);
}

/* ---- the system mode ------------------------------------------------------------ */

static void to_system(void)
{
    open_editor();
    work.submode = CONSOLE_SYSTEM;
}

TEST(system_a_x_closes_and_a_b_turns_back)
{
    to_system();
    keys(PDD_DGT_TA, PDD_DGT_TB);
    CHECK_INT(work.submode, CONSOLE_SET);
    work.submode = CONSOLE_SYSTEM;
    keys(PDD_DGT_TA, PDD_DGT_TX);
    CHECK_INT(work.mode, CAMERA_EDITOR_CLOSING);
    CHECK_INT(work.submode, CONSOLE_SYSTEM);
    step();
    CHECK_INT(work.mode, CAMERA_EDITOR_CLOSED);
    CHECK_INT(releases, 1);
}

TEST(system_y_turns_the_page_and_b_toggles_the_collisions)
{
    to_system();
    keys(0, PDD_DGT_TY);
    CHECK_INT(cam_page, PAGE_SHORT);
    keys(0, PDD_DGT_TY);
    CHECK_INT(cam_page, PAGE_NONE);
    keys(0, PDD_DGT_TY);
    CHECK_INT(cam_page, PAGE_ALL);
    keys(0, PDD_DGT_TB);
    CHECK_INT(cam_shown, FALSE);
    keys(0, PDD_DGT_TB);
    CHECK_INT(cam_shown, TRUE);
    /* any other value shows */
    cam_shown = 2;
    keys(0, PDD_DGT_TB);
    CHECK_INT(cam_shown, TRUE);
}

TEST(system_x_alone_swallows_y_and_b)
{
    to_system();
    keys(0, PDD_DGT_TX | PDD_DGT_TY | PDD_DGT_TB);
    CHECK_INT(cam_page, PAGE_ALL);
    CHECK_INT(cam_shown, TRUE);
    CHECK_INT(work.mode, CAMERA_EDITOR_OPEN);
    /* Y before B */
    keys(0, PDD_DGT_TY | PDD_DGT_TB);
    CHECK_INT(cam_page, PAGE_SHORT);
    CHECK_INT(cam_shown, TRUE);
    /* A held with Y does nothing */
    keys(PDD_DGT_TA, PDD_DGT_TY);
    CHECK_INT(cam_page, PAGE_SHORT);
}

TEST(the_system_mode_moves_and_edits_nothing)
{
    to_system();
    cam_edited.col_pos.x = 1.0F;
    keys(PDD_DGT_KR | PDD_DGT_TX | PDD_DGT_KU, 0);
    CHECK_FLOAT(cam_edited.col_pos.x, 1.0F);
    CHECK_INT(axes_draws, 0);
    CHECK(strstr(trace, "red") == NULL);
}

/* ---- drawing ------------------------------------------------------------------- */

TEST(the_set_mode_draws_the_edited_collisions_markers)
{
    open_editor();
    layout_count = 0;
    cam_edited.type = CAMCOL_SPHERE;
    cam_edited.col_pos.x = 1.0F;
    cam_edited.col_pos.y = 2.0F;
    cam_edited.col_pos.z = 3.0F;
    cam_edited.col_scl.z = 400.0F;
    cam_edited.cam_pos.x = 4.0F;
    cam_edited.cam_pos.y = 5.0F;
    cam_edited.cam_pos.z = 6.0F;
    cam_edited.dir_pos.x = 7.0F;
    cam_edited.dir_pos.y = 8.0F;
    cam_edited.dir_pos.z = 9.0F;
    materials = 0;
    edited_draw_markers(&work);
    CHECK_PTR(axes_at, &work);
    CHECK_INT(materials, 2);
#ifdef SA_US
    CHECK_STR(trace, "push t(1,2,3) s(2,2,2) sphere pop "
                     "push t(7,8,9) red pop");
#else
    CHECK_STR(trace, "push t(1,2,3) s(2,2,2) sphere pop "
                     "push t(4,5,6) yellow pop push t(7,8,9) red pop");
#endif
}

TEST(a_plane_and_a_block_turn_and_take_their_sizes)
{
    struct camera_collision c;

    setup();
    memset(&c, 0, sizeof c);
    c.col_pos.x = 1.0F;
    c.col_scl.x = 20.0F;
    c.col_scl.y = 5.0F;
    c.col_scl.z = 15.0F;
    c.col_ang_x = 0x100;
    c.col_ang_y = 0xff00;
    marker_draw_plane(&c);
    CHECK_STR(trace, "push t(1,0,0) x256 y65280 s(2,0.5,1) square pop");
    trace[0] = '\0';
    marker_draw_block(&c);
    CHECK_STR(trace, "push t(1,0,0) x256 y65280 s(4,1,3) box pop");
    /* angles of 0 are skipped */
    trace[0] = '\0';
    c.col_ang_x = 0;
    c.col_ang_y = 0;
    marker_draw_block(&c);
    CHECK_STR(trace, "push t(1,0,0) s(4,1,3) box pop");
}

TEST(a_camera_elements_shape_blinks)
{
    int i;
    int shown = 0;

    open_editor();
    cam_edited.type = CAMCOL_BLOCK;
    cam_element = ELEMENT_CAMPOS;
    cam_shape_blink = 0;
    for (i = 0; i < 32; i++) {
        trace[0] = '\0';
        edited_draw_markers(&work);
        if (strstr(trace, "box") != NULL) {
            shown++;
            CHECK((i & 8) != 0);
        }
    }
    CHECK_INT(shown, 16);
    CHECK_INT(cam_shape_blink, 32);
    /* the collision's elements show it at every draw, and leave the count */
    cam_element = ELEMENT_COLANG;
    cam_shape_blink = 0;
    trace[0] = '\0';
    edited_draw_markers(&work);
    CHECK(strstr(trace, "box") != NULL);
    CHECK_INT(cam_shape_blink, 0);
    /* an unknown shape draws none */
    cam_edited.type = 3;
    trace[0] = '\0';
    edited_draw_markers(&work);
    CHECK(strstr(trace, "box") == NULL);
    CHECK(strstr(trace, "red") != NULL);
}

static void lay_shapes(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        memset(&layout[i], 0, sizeof layout[i]);
        layout[i].col_pos.x = (Float)(i * 100);
        layout[i].col_scl.x = 10.0F;
        layout[i].col_scl.y = 10.0F;
        layout[i].col_scl.z = 100.0F;
    }
    layout[1].type = CAMCOL_SPHERE;
    layout[2].type = CAMCOL_PLANE;
    layout[3].type = CAMCOL_BLOCK;
    layout[3].col_ang_y = 0x10;
    layout_count = 4;
}

TEST(the_act_collisions_show_axes_and_markers_but_the_first)
{
    open_editor();
    lay_shapes();
    collisions_draw_axes();
    CHECK_STR(trace, "push t(300,0,0) y16 axes pop push t(200,0,0) axes pop "
                     "push t(100,0,0) axes pop");
    trace[0] = '\0';
    materials = 0;
    collisions_draw_markers();
    CHECK_INT(materials, 2);
    CHECK_STR(trace, "push t(300,0,0) y16 s(2,2,20) box pop "
                     "push t(200,0,0) s(1,1,1) square pop "
                     "push t(100,0,0) s(1,1,1) sphere pop");
}

TEST(only_markers_near_the_camera_show)
{
    open_editor();
    lay_shapes();
    /* 300 from the block, and exactly 400 from the plane */
    camera_at.pos.x = 600.0F;
    collisions_draw_markers();
    CHECK_STR(trace, "push t(300,0,0) y16 s(2,2,20) box pop");
    /* at exactly 400 it doesn't */
    trace[0] = '\0';
    camera_at.pos.x = 0.0F;
    camera_at.pos.y = 0.0F;
    layout[1].col_pos.x = 0.0F;
    layout[1].col_pos.y = 400.0F;
    layout[2].type = 3;
    layout[3].col_pos.y = 399.0F;
    layout[3].col_pos.x = 0.0F;
    collisions_draw_markers();
    CHECK_STR(trace, "push t(0,399,0) y16 s(2,2,20) box pop");
}

TEST(hidden_collisions_and_later_frame_steps_draw_none)
{
    open_editor();
    lay_shapes();
    cam_shown = FALSE;
    materials = 0;
    collisions_draw_axes();
    collisions_draw_markers();
    CHECK_STR(trace, "");
    CHECK_INT(materials, 0);
    cam_shown = 2;
    collisions_draw_axes();
    CHECK_STR(trace, "");
    cam_shown = TRUE;
    frame_step = 1;
    collisions_draw_axes();
    collisions_draw_markers();
    CHECK_STR(trace, "");
    frame_step = 0;
    layout_count = 1;
    collisions_draw_axes();
    collisions_draw_markers();
    CHECK_STR(trace, "");
    CHECK_INT(materials, 2);
}

TEST(an_open_step_draws_and_prints)
{
    open_editor();
    lay_shapes();
    axes_draws = 0;
    keys(0, 0);
    CHECK_INT(axes_draws, 1);
    CHECK(strstr(trace, "axes") != NULL);
    CHECK(strstr(trace, "square") != NULL);
    CHECK_INT(prints, 49);
    work.submode = CONSOLE_SYSTEM;
    prints = 0;
    trace[0] = '\0';
    keys(0, 0);
    CHECK_INT(axes_draws, 1);
    CHECK(strstr(trace, "square") != NULL);
    CHECK_INT(prints, 49);
    /* an unknown console mode only draws */
    work.submode = 5;
    cam_page = PAGE_NONE;
    trace[0] = '\0';
    keys(0, 0);
    CHECK(strstr(trace, "square") != NULL);
    CHECK_INT(axes_draws, 1);
}

/* ---- the console -------------------------------------------------------------- */

TEST(the_whole_page)
{
    open_editor();
    cam_mode = 3;
    cam_level = CAMERA_LEVEL_COMP;
    cam_element = ELEMENT_DIRPOS;
    cam_edited.type = CAMCOL_PLANE;
    cam_speed = 2.5F;
    cam_adjust = 4;
    cam_edited.priority = 12;
    cam_edited.col_pos.x = 1.5F;
    cam_edited.col_scl.z = -2.0F;
    cam_edited.col_ang_x = 0xabcd;
    cam_edited.cam_pos.y = 3.25F;
    cam_edited.dir_pos.z = 4.0F;
    cam_edited.cam_ang_y = 0x10;
    cam_edited.distance = 100.0F;
    camera_editor_print(&work);
    CHECK_INT(prints, 49);
    CHECK_STR(printed[0], "SET    MODE:");
    CHECK_INT(printed_at[0], NJM_LOCATION(5, 3));
    CHECK_STR(printed[6], "ADJUST MODE:");
    CHECK_STR(printed[7], "PRIORITY:");
    CHECK_STR(printed[24], "DISTANCE:");
    CHECK_INT(printed_at[24], NJM_LOCATION(5, 27));
    CHECK_STR(printed[25], "SET");
    CHECK_INT(printed_at[25], NJM_LOCATION(18, 3));
    CHECK_STR(printed[26], "COL_FOLLOW");
    CHECK_STR(printed[27], "COMP    CAMERA");
    CHECK_STR(printed[28], "CAMERA DIRECTION");
    CHECK_STR(printed[29], "PLANE");
    CHECK_INT(printed_at[29], NJM_LOCATION(22, 7));
    CHECK_STR(printed[30], "    2.50");
    CHECK_INT(printed_at[30], NJM_LOCATION(20, 8));
    CHECK_STR(printed[31], "SLOW_S");
    CHECK_INT(printed_at[31], NJM_LOCATION(18, 9));
    CHECK_INT(prints_d, 1);
    CHECK_INT(printed_d, 12);
    CHECK_INT(printed_d_digits, 10);
    CHECK_INT(printed_d_at, NJM_LOCATION(18, 10));
    CHECK_STR(printed[32], "    1.5000");
    CHECK_INT(printed_at[32], NJM_LOCATION(18, 11));
    CHECK_STR(printed[37], "   -2.0000");
    CHECK_STR(printed[38], "0000abcd");
    CHECK_INT(printed_at[38], NJM_LOCATION(20, 17));
    CHECK_STR(printed[39], "00000000");
    CHECK_STR(printed[41], "    3.2500");
    CHECK_STR(printed[45], "    4.0000");
    CHECK_STR(printed[47], "00000010");
    CHECK_STR(printed[48], "  100.0000");
    CHECK_INT(printed_at[48], NJM_LOCATION(18, 27));
}

TEST(the_short_page_and_none)
{
    open_editor();
    cam_page = PAGE_SHORT;
    work.submode = CONSOLE_SYSTEM;
    camera_editor_print(&work);
    CHECK_INT(prints, 14);
    CHECK_INT(prints_d, 0);
    CHECK_STR(printed[6], "ADJUST MODE:");
    CHECK_STR(printed[7], "SYSTEM");
    CHECK_STR(printed[13], "NONE");
    prints = 0;
    cam_page = PAGE_NONE;
    camera_editor_print(&work);
    CHECK_INT(prints, 0);
    cam_page = PAGE_ALL;
    frame_step = 2;
    camera_editor_print(&work);
    CHECK_INT(prints, 0);
}

TEST(a_float_blinks_the_digit_its_delta_changes)
{
    static const struct {
        Float delta;
        int at;
    } digits[] = {{0.01F, 7}, {0.1F, 6},    {1.0F, 4},
                  {10.0F, 3}, {100.0F, 2}, {1000.0F, 1}};
    char buf[32];
    size_t i;

    setup();
    cam_element = ELEMENT_CAMPOS;
    pad.on = PDD_DGT_TY;
    for (i = 0; i < 6; i++) {
        cam_float_delta = digits[i].delta;
        cam_float_blink = 8;
        cam_format_float(buf, 1234.5625F, ELEMENT_CAMPOS, 1);
        CHECK_INT(buf[digits[i].at], ' ');
        buf[digits[i].at] = 'x';
        CHECK_INT(strspn(buf, " 1234.5625x"), 10);
        CHECK_INT(cam_float_blink, 9);
    }
    /* another delta blinks nothing */
    cam_float_delta = 5.0F;
    cam_format_float(buf, 1234.5625F, ELEMENT_CAMPOS, 1);
    CHECK_STR(buf, " 1234.5625");
}

TEST(a_float_blinks_only_when_edited_and_on_its_beat)
{
    char buf[32];

    setup();
    cam_element = ELEMENT_COLPOS;
    cam_float_delta = 1.0F;
    /* the blink's off beat */
    pad.on = PDD_DGT_TX;
    cam_float_blink = 0;
    cam_format_float(buf, 1.0F, ELEMENT_COLPOS, 0);
    CHECK_STR(buf, "    1.0000");
    CHECK_INT(cam_float_blink, 1);
    /* another element, axis or button: no blink, and no count */
    cam_float_blink = 8;
    cam_format_float(buf, 1.0F, ELEMENT_CAMPOS, 0);
    cam_format_float(buf, 1.0F, ELEMENT_COLPOS, 1);
    cam_format_float(buf, 1.0F, ELEMENT_COLPOS, 2);
    cam_format_float(buf, 1.0F, ELEMENT_COLPOS, 3);
    CHECK_STR(buf, "    1.0000");
    CHECK_INT(cam_float_blink, 8);
    pad.on = PDD_DGT_TB;
    cam_format_float(buf, 1.0F, ELEMENT_COLPOS, 2);
    CHECK_STR(buf, "     .0000");
}

TEST(a_hex_blinks_the_digit_its_delta_changes)
{
    static const struct {
        int delta;
        int at;
    } digits[] = {{1, 7}, {0x10, 6}, {0x100, 5}, {0x1000, 4}, {0x10000, 3}};
    char buf[32];
    size_t i;

    setup();
    cam_element = ELEMENT_CAMANG;
    pad.on = PDD_DGT_TX;
    for (i = 0; i < 5; i++) {
        cam_hex_delta = digits[i].delta;
        cam_hex_blink = 8;
        cam_format_hex(buf, 0x12345678, ELEMENT_CAMANG, 0);
        CHECK_INT(buf[digits[i].at], ' ');
        buf[digits[i].at] = 'x';
        CHECK_INT(strspn(buf, "12345678x"), 8);
        CHECK_INT(cam_hex_blink, 9);
    }
    cam_hex_delta = 2;
    cam_format_hex(buf, 0x12345678, ELEMENT_CAMANG, 0);
    CHECK_STR(buf, "12345678");
    /* Y for the second axis; B edits no angle's digits */
    pad.on = PDD_DGT_TY;
    cam_hex_delta = 1;
    cam_hex_blink = 8;
    cam_format_hex(buf, 0x12345678, ELEMENT_CAMANG, 1);
    CHECK_STR(buf, "1234567 ");
    pad.on = PDD_DGT_TB;
    cam_hex_blink = 8;
    cam_format_hex(buf, 0x12345678, ELEMENT_CAMANG, 2);
    CHECK_STR(buf, "12345678");
    CHECK_INT(cam_hex_blink, 8);
    pad.on = PDD_DGT_TX;
    cam_format_hex(buf, 0x12345678, ELEMENT_COLANG, 0);
    cam_format_hex(buf, 0x12345678, ELEMENT_CAMANG, 1);
    CHECK_INT(cam_hex_blink, 8);
    cam_hex_blink = 0;
    cam_format_hex(buf, 0x12345678, ELEMENT_CAMANG, 0);
    CHECK_STR(buf, "12345678");
    CHECK_INT(cam_hex_blink, 1);
}

/* ---- placing and the camera step ----------------------------------------------- */

TEST(placing_at_the_cursor)
{
    setup();
    memset(&cam_edited, 0x11, sizeof cam_edited);
    cam_edited.mode = 2;
    cam_edited.adjust = 3;
    cam_edited.priority = 4;
    cam_edited.type = CAMCOL_PLANE;
    cam_edited.distance = 9.0F;
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    work.ang.y = 0x4000;
    edited_place_at_cursor(&work);
    CHECK_FLOAT(cam_edited.col_pos.x, 1.0F);
    CHECK_FLOAT(cam_edited.col_pos.y, 2.0F);
    CHECK_FLOAT(cam_edited.col_pos.z, 3.0F);
    CHECK_FLOAT(cam_edited.col_scl.x, 10.0F);
    CHECK_FLOAT(cam_edited.col_scl.y, 10.0F);
    CHECK_FLOAT(cam_edited.col_scl.z, 10.0F);
    CHECK_INT(cam_edited.col_ang_x, 0);
    CHECK_INT(cam_edited.col_ang_y, 0);
    CHECK_INT(cam_edited.cam_ang_x, 0);
    CHECK_INT(cam_edited.cam_ang_y, 0);
    CHECK_FLOAT(cam_edited.dir_pos.x, 1.0F);
    CHECK_FLOAT(cam_edited.dir_pos.y, 2.0F);
    CHECK_FLOAT(cam_edited.dir_pos.z, 3.0F);
    CHECK(near(cam_edited.cam_pos.x, 51.0F));
    CHECK_FLOAT(cam_edited.cam_pos.y, 17.0F);
    CHECK(near(cam_edited.cam_pos.z, 3.0F));
    CHECK_INT(cam_edited.mode, 2);
    CHECK_INT(cam_edited.adjust, 3);
    CHECK_INT(cam_edited.priority, 4);
    CHECK_INT(cam_edited.type, CAMCOL_PLANE);
    CHECK_FLOAT(cam_edited.distance, 9.0F);
    work.ang.y = 0;
    edited_place_at_cursor(&work);
    CHECK(near(cam_edited.cam_pos.x, 1.0F));
    CHECK(near(cam_edited.cam_pos.z, 53.0F));
}

TEST(the_camera_step_shows_the_edited_camera)
{
    struct camera_view view;

    memset(&view, 0, sizeof view);
    cam_edited.cam_pos.x = 1.0F;
    cam_edited.cam_pos.y = 2.0F;
    cam_edited.cam_pos.z = 3.0F;
    cam_edited.dir_pos.x = 4.0F;
    cam_edited.dir_pos.y = 5.0F;
    cam_edited.dir_pos.z = 6.0F;
    cam_edited.cam_ang_x = 0x8001;
    cam_edited.cam_ang_y = 7;
    cam_edited.distance = 99.0F;
    view.distance = 8.0F;
    view.steps = 3;
    camera_step_editor(&view);
    CHECK_FLOAT(view.pos.x, 1.0F);
    CHECK_FLOAT(view.pos.y, 2.0F);
    CHECK_FLOAT(view.pos.z, 3.0F);
    CHECK_FLOAT(view.target.x, 4.0F);
    CHECK_FLOAT(view.target.y, 5.0F);
    CHECK_FLOAT(view.target.z, 6.0F);
    CHECK_INT(view.ang_x, (Sint16)0x8001);
    CHECK_INT(view.ang_y, 7);
    CHECK_FLOAT(view.distance, 8.0F);
    CHECK_INT(view.steps, 3);
}

TEST(the_name_tables)
{
    CHECK_STR(camera_mode_names[0], "FOLLOW");
    CHECK_STR(camera_mode_names[CAMERA_MODES - 1], "PATHCAM");
#ifdef SA_US
    CHECK_STR(camera_mode_names[69], "AVOID");
#endif
    CHECK_STR(adjust_mode_names[CAMERA_ADJUSTS - 1], "RELATIVE6C");
    CHECK_STR(camera_level_names[CAMERA_LEVEL_DEBUG], "DEBUG   CAMERA");
    CHECK_STR(element_names[ELEMENT_DISTANCE], "CAMERA DISTANCE");
    CHECK_STR(camcol_type_names[CAMCOL_SPHERE], "SHPERE");
    CHECK_STR(console_mode_names[CONSOLE_SYSTEM], "SYSTEM");
    CHECK_STR(camera_editor_saving(), "SAVING.........");
    CHECK_STR(camera_folders[STAGE_CHAOS0], "Boss00_Chaos0\\");
    CHECK_STR(camcol_names[CAMCOL_BLOCK], "CAMCOL_BLOCK");
}
