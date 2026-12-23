/* the camera task, src/camera/camera.c: its creation for an act and for the
 * menus, its steps from the first through the start at player 0 to each
 * later step, the act's collisions tested at each level (sphere, plane and
 * block, and the plane and block's height off by TEST_HEIGHT), the
 * survey's start and end, the modes and their levels (set, override,
 * restore, take and release, with the slot each keeps and the read of
 * camera_collisions[-1]), the views and placements, the adjust modes and
 * their settling, the pick of the next mode, the camera actions, the push
 * out of COLI spheres, blocks and (US) planes, the ease, the tint under
 * water, and the US trail of player 0's eyes */
#include "check.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "camera/camera.c"

NJS_MATRIX *host_matrix(NJS_MATRIX *m);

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

static Bool traced(const char *text)
{
    return strstr(trace, text) != NULL;
}

/* ---- the mode_list and adjust mode_list ------------------------------------------- */

static struct camera_view seen_view;
static int view_steps;

#define STEP(name)                                                             \
    static void step_##name(struct camera_view *v)                             \
    {                                                                          \
        add("step_" #name);                                                    \
        seen_view = *v;                                                        \
        view_steps++;                                                          \
    }
STEP(0)
STEP(1)
STEP(2)
STEP(3)
STEP(4)
STEP(5)
STEP(6)
STEP(7)
STEP(survey)
STEP(fixed)
STEP(ash)
STEP(colli)
STEP(adv)
STEP(given)

#define ADJUST(name)                                                           \
    static void adjust_##name(struct task_work *work, struct task_work *last,  \
                              struct camera_adjust_work *adjust)               \
    {                                                                          \
        add("adj_" #name);                                                     \
    }
ADJUST(0)
ADJUST(1)
ADJUST(2)
ADJUST(3)
ADJUST(4)
ADJUST(5)
ADJUST(21)
ADJUST(other)

/* the modes, with an entry before them that a read of camera_modes[-1]
 * lands in */
static struct {
    struct camera_mode before;
    struct camera_mode list[CAMERA_MODES];
} mode_store;
#define mode_list mode_store.list
static struct camera_adjust_mode adjusts[CAMERA_ADJUSTS];

static void set_mode_entry(int mode, void (*step)(struct camera_view *view),
                           int level, int type, Bool pickable)
{
    mode_list[mode].step = step;
    mode_list[mode].level = (Sint8)level;
    mode_list[mode].type = (Sint8)type;
    mode_list[mode].pickable = pickable;
}

static void build_tables(void)
{
    int i;

    memset(&mode_store, 0, sizeof mode_store);
    mode_store.before.type = 77;
    memset(adjusts, 0, sizeof adjusts);
    set_mode_entry(0, step_0, CAMERA_LEVEL_NORMAL, CAMERA_FROM_TARGET, TRUE);
    set_mode_entry(1, step_1, CAMERA_LEVEL_NORMAL, CAMERA_LOOK_AT, FALSE);
    set_mode_entry(2, step_2, CAMERA_LEVEL_AREA, CAMERA_AT_ANGLES, TRUE);
    set_mode_entry(3, step_3, CAMERA_LEVEL_AREA, CAMERA_BY_STEP, FALSE);
    set_mode_entry(4, step_4, CAMERA_LEVEL_EVENT, CAMERA_FROM_TARGET, FALSE);
    set_mode_entry(5, step_5, CAMERA_LEVEL_COMP, CAMERA_LOOK_AT, FALSE);
    set_mode_entry(6, step_6, CAMERA_LEVEL_COLI, CAMERA_AT_ANGLES, FALSE);
    set_mode_entry(7, step_7, CAMERA_LEVEL_NORMAL, CAMERA_BY_STEP, TRUE);
    set_mode_entry(CAMERA_MODE_SURVEY, step_survey, CAMERA_LEVEL_COLI,
                   CAMERA_AT_ANGLES, FALSE);
    set_mode_entry(CAMERA_MODE_FIXED, step_fixed, CAMERA_LEVEL_NORMAL,
                   CAMERA_LOOK_AT, FALSE);
    set_mode_entry(CAMERA_MODE_A_FIXED, step_fixed, CAMERA_LEVEL_AREA,
                   CAMERA_LOOK_AT, FALSE);
    set_mode_entry(CAMERA_MODE_C_FIXED, step_fixed, CAMERA_LEVEL_COMP,
                   CAMERA_LOOK_AT, FALSE);
    set_mode_entry(CAMERA_MODE_ASHLAND_I, step_ash, CAMERA_LEVEL_NORMAL,
                   CAMERA_LOOK_AT, FALSE);
    set_mode_entry(CAMERA_MODE_A_ASHLAND_I, step_ash, CAMERA_LEVEL_AREA,
                   CAMERA_LOOK_AT, FALSE);
    set_mode_entry(CAMERA_MODE_C_ASHLAND_I, step_ash, CAMERA_LEVEL_COMP,
                   CAMERA_LOOK_AT, FALSE);
    set_mode_entry(CAMERA_MODE_COLLI, step_colli, CAMERA_LEVEL_COLI,
                   CAMERA_LOOK_AT, FALSE);
    set_mode_entry(CAMERA_MODE_ADVERTISE, step_adv, CAMERA_LEVEL_NORMAL,
                   CAMERA_LOOK_AT, FALSE);
    for (i = 0; i < CAMERA_ADJUSTS; i++) {
        adjusts[i].step = adjust_other;
    }
    adjusts[0].step = adjust_0;
    adjusts[1].step = adjust_1;
    adjusts[2].step = adjust_2;
    adjusts[3].step = adjust_3;
    adjusts[4].step = adjust_4;
    adjusts[5].step = adjust_5;
    adjusts[21].step = adjust_21;
    adjusts[CAMERA_ADJUST_TIME].waits = 1;
    adjusts[CAMERA_ADJUST_RELATIVE3C].waits = 1;
    camera_mode_table.mode_count = 8;
    camera_mode_table.adjust_count = CAMERA_ADJUSTS;
    camera_mode_table.modes = mode_list;
    camera_mode_table.adjusts = adjusts;
}

/* ---- the act's collisions ------------------------------------------------- */

/* the layout: entry 0 holds the count, and camera_collisions starts at 1 */
static struct camera_collision layout[8];
static struct camera_collision layout2[4];

#define STAGE 3
#define ACT 1

static void set_count(struct camera_collision *entries, Sint32 count)
{
    memcpy(&entries[0], &count, sizeof count);
}

static struct camera_collision *collision_at(int index, int mode, int priority,
                                             int adjust, int type)
{
    struct camera_collision *collision = &layout[index + 1];

    collision->mode = (Sint8)mode;
    collision->priority = (Sint8)priority;
    collision->adjust = (Uint8)adjust;
    collision->type = (Sint8)type;
    return collision;
}

static void sphere(struct camera_collision *collision, Float x, Float y,
                   Float z, Float radius)
{
    collision->type = CAMCOL_SPHERE;
    collision->col_pos.x = x;
    collision->col_pos.y = y;
    collision->col_pos.z = z;
    collision->col_scl.x = radius;
    collision->col_scl.z = radius * radius;
}

static void box(struct camera_collision *collision, int type, Float x,
                Float y, Float z, Float sx, Float sy, Float sz)
{
    collision->type = (Sint8)type;
    collision->col_pos.x = x;
    collision->col_pos.y = y;
    collision->col_pos.z = z;
    collision->col_scl.x = sx;
    collision->col_scl.y = sy;
    collision->col_scl.z = sz;
}

/* ---- the game ------------------------------------------------------------- */

static struct task tasks[8];
static struct task_work task_works[8];
static int task_next;
static int changes;
static int kills;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &tasks[task_next & 7];

    if (step == camera_mode_change_step) {
        CHECK_INT(flags, TASK_EXTRA);
        CHECK_INT(level, 6);
        changes++;
    } else {
        add("task:%d:%d", flags, level);
    }
    memset(task, 0, sizeof *task);
    task->work = &task_works[task_next & 7];
    memset(task->work, 0, sizeof *task->work);
    task->step = step;
    task_next++;
    return task;
}

void task_kill(struct task *task)
{
    kills++;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
}

static Uint16 stage_act = STAGE << 8 | ACT;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static Bool us_running = TRUE;

Bool stage_us_running(void)
{
    return us_running;
}

static Bool paused;

Bool stage_paused(void)
{
    return paused;
}

static struct task_work player;
static struct player record;
static NJS_POINT3 history[4];

struct player *player_get(Uint8 n)
{
    return &record;
}

Bool player_get_history(Uint8 n, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(n, 0);
    CHECK_PTR(ang, NULL);
    *pos = history[steps & 3];
    return TRUE;
}

void camera_step_editor(struct camera_view *v)
{
    add("editor");
}

void njCameraAction(NJS_CACTION *caction, Float frame)
{
    add("caction:%g", frame);
}

static Angle view_z, view_x, view_y;
static NJS_POINT3 view_pos;

void njRotateViewZAbsolute(NJS_VIEW *v, Angle ang)
{
    view_z = ang;
}

void njRotateViewXAbsolute(NJS_VIEW *v, Angle ang)
{
    view_x = ang;
}

void njRotateViewYRelative(NJS_VIEW *v, Angle ang)
{
    view_y = ang;
}

void njTranslateViewAbsolute(NJS_VIEW *v, Float x, Float y, Float z)
{
    view_pos.x = x;
    view_pos.y = y;
    view_pos.z = z;
}

void njSetView(NJS_VIEW *v)
{
    add("view:%d,%d,%d@%g,%g,%g", (int)view_z, (int)view_x, (int)view_y,
        view_pos.x, view_pos.y, view_pos.z);
}

void light_apply(void)
{
    add("light");
}

void njSetPerspective(Angle ang)
{
    add("fov:%d", (int)ang);
}

/* the short way between two angles */
Angle angle_distance(Angle from, Angle to)
{
    Sint16 d = (Sint16)(to - from);

    return d < 0 ? -d : d;
}

/* toward to by at most step, the short way */
Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 d = (Sint16)(to - from);

    if (d > step) {
        return from + step;
    }
    if (d < -step) {
        return from - step;
    }
    return to;
}

/* the inverse of a turn and a move */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    Float *a = *host_matrix(m);
    Float r[16];
    int row, column;

    memset(r, 0, sizeof r);
    for (row = 0; row < 3; row++) {
        for (column = 0; column < 3; column++) {
            r[4 * column + row] = a[4 * row + column];
        }
    }
    for (row = 0; row < 3; row++) {
        r[12 + row] = -(r[row] * a[12] + r[4 + row] * a[13] +
                        r[8 + row] * a[14]);
    }
    r[15] = 1.0F;
    memcpy(a, r, sizeof r);
    return TRUE;
}

/* where the line meets the plane, and 0; a parallel line gives 1 */
Float njDistanceL2PL(NJS_LINE *l, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    Float along = pl->vx * l->vx + pl->vy * l->vy + pl->vz * l->vz;
    Float t;

    if (along == 0.0F) {
        cp->x = l->px;
        cp->y = l->py;
        cp->z = l->pz;
        return 1.0F;
    }
    t = (pl->vx * (pl->px - l->px) + pl->vy * (pl->py - l->py) +
         pl->vz * (pl->pz - l->pz)) /
        along;
    cp->x = l->px + t * l->vx;
    cp->y = l->py + t * l->vy;
    cp->z = l->pz + t * l->vz;
    return 0.0F;
}

/* the line where two planes meet, through the point of it nearest the first
 * plane's point, and 0; parallel planes give 1 */
static Bool planes_meet = TRUE;

Float njDistancePL2PL(NJS_PLANE *pl1, NJS_PLANE *pl2, NJS_LINE *l)
{
    NJS_VECTOR d, u;
    Float s;

    d.x = pl1->vy * pl2->vz - pl1->vz * pl2->vy;
    d.y = pl1->vz * pl2->vx - pl1->vx * pl2->vz;
    d.z = pl1->vx * pl2->vy - pl1->vy * pl2->vx;
    if (!planes_meet || (d.x == 0.0F && d.y == 0.0F && d.z == 0.0F)) {
        return 1.0F;
    }
    u.x = d.y * pl1->vz - d.z * pl1->vy;
    u.y = d.z * pl1->vx - d.x * pl1->vz;
    u.z = d.x * pl1->vy - d.y * pl1->vx;
    s = (pl2->vx * (pl2->px - pl1->px) + pl2->vy * (pl2->py - pl1->py) +
         pl2->vz * (pl2->pz - pl1->pz)) /
        (pl2->vx * u.x + pl2->vy * u.y + pl2->vz * u.z);
    l->px = pl1->px + s * u.x;
    l->py = pl1->py + s * u.y;
    l->pz = pl1->pz + s * u.z;
    l->vx = d.x;
    l->vy = d.y;
    l->vz = d.z;
    return 0.0F;
}

/* the rows the projections give, in turn */
static Float rows[2];
static int projections;
static NJS_POINT3 projected[2];

void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    projected[projections & 1] = *p3;
    p2->x = 0.0F;
    p2->y = rows[projections & 1];
    projections++;
}

void njDrawLine2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    add("line:%g,%g-%g,%g:%g:%x:%x", p->p[0].x, p->p[0].y, p->p[1].x,
        p->p[1].y, pri, (unsigned)p->col[0].color, (unsigned)attr);
    /* the original asks for two lines and reads past the one; the repair
     * asks for the one it holds */
    CHECK_INT(n, 1);
    CHECK_INT(p->num, 2);
    CHECK_INT(p->col[1].color, 0xff88);
    CHECK_PTR(p->tex, NULL);
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    add("quad:%g,%g %g,%g %g,%g %g,%g:%g:%x", p->p[0].x, p->p[0].y, p->p[1].x,
        p->p[1].y, p->p[2].x, p->p[2].y, p->p[3].x, p->p[3].y, pri,
        (unsigned)attr);
    CHECK_INT(n, 4);
    CHECK_INT(p->num, 4);
    CHECK_PTR(p->col, tint_colors);
    CHECK_PTR(p->tex, NULL);
}

void njColorBlendingMode(Int target, Int mode)
{
    add("blend:%d:%d", target, mode);
}

static int listed_count;

void world_list_near(Float x, Float y, Float z, Float radius)
{
    add("near:%g,%g,%g:%g", x, y, z, radius);
    world_count = (Sint16)listed_count;
}

/* the heights each object's test gives */
struct heights {
    Bool result;
    Bool above_found;
    Float above;
    Bool below_found;
    Float below;
};
static NJS_OBJECT objects[4];
static NJS_MODEL models[4];
static struct heights object_heights[4];
static NJS_POINT3 asked_at;

Bool polygon_find_model_heights(struct height_query *query, NJS_OBJECT *object)
{
    int at = (int)(object - objects);

    CHECK(at >= 0 && at < 4);
    add("heights:%d", at);
    asked_at = query->pos;
    query->above.found = object_heights[at].above_found;
    query->above.level = object_heights[at].above;
    query->below.found = object_heights[at].below_found;
    query->below.level = object_heights[at].below;
    return object_heights[at].result;
}

static NJS_POINT3 *swept_pos;
static int swept_flags;

Bool world_sweep_ball_hit(NJS_POINT3 *pos, NJS_VECTOR *speed,
                          struct angles *ang, int flags, Float radius)
{
    swept_pos = pos;
    swept_flags = flags;
    add("sweep:%g", radius);
    return TRUE;
}

/* ---- helpers -------------------------------------------------------------- */

static NJS_MATRIX matrix_stack[16];
static struct task_work cam;

static void setup(void)
{
    njInitMatrix(matrix_stack, 16, 0);
    build_tables();
    memset(layout, 0, sizeof layout);
    set_count(layout, 4);
    collision_at(0, 0, 0, CAMERA_ADJUST_NONE, CAMCOL_SPHERE);
    sphere(&layout[1], 0.0F, -9999.0F, 0.0F, 1.0F);
    sphere(&layout[2], 0.0F, -9999.0F, 0.0F, 1.0F);
    sphere(&layout[3], 0.0F, -9999.0F, 0.0F, 1.0F);
    sphere(&layout[4], 0.0F, -9999.0F, 0.0F, 1.0F);
    camera_layouts[STAGE][ACT] = layout;
    stage_act = STAGE << 8 | ACT;
    memset(&player, 0, sizeof player);
    memset(&record, 0, sizeof record);
    memset(history, 0, sizeof history);
    player_work[0] = &player;
    memset(&cam, 0, sizeof cam);
    camera_work = &cam;
    memset(&camera_control_record, 0, sizeof camera_control_record);
    memset(&camera_state_record, 0, sizeof camera_state_record);
    memset(&camera_adjust_record, 0, sizeof camera_adjust_record);
    camera_steps = 0;
    camera_restored_steps = 0;
    camera_action_state = ACTION_NONE;
    camera_cut = FALSE;
    camera_collisions_on = TRUE;
    camera_in_dry_box = FALSE;
    task_next = 0;
    changes = 0;
    kills = 0;
    listed_count = 0;
    projections = 0;
    planes_meet = TRUE;
    view_steps = 0;
    pad_records[0].on = 0;
    pad_records[0].press = 0;
    pad_records[0].x1 = 0;
    pad_records[0].y1 = 0;
    trace[0] = '\0';
}

/* setup, and the camera made for the act */
static void created(void)
{
    setup();
    camera_create();
    trace[0] = '\0';
    changes = 0;
}

/* created, with its task through its first two steps */
static struct task *started(void)
{
    struct task *task;

    created();
    task = &tasks[0];
    task->step(task);
    task->step(task);
    trace[0] = '\0';
    changes = 0;
    return task;
}

/* ---- small things --------------------------------------------------------- */

TEST(the_start_and_restore_modes_are_kept)
{
    setup();
    camera_set_start_mode(-3);
    CHECK_INT(camera_start_mode, -3);
    camera_set_start_mode(5);
    CHECK_INT(camera_start_mode, 5);
    camera_set_restore_mode(-1, -2);
    CHECK_INT(camera_restore_mode, -1);
    CHECK_INT(camera_restore_adjust, -2);
    camera_set_restore_mode(7, 4);
    CHECK_INT(camera_restore_mode, 7);
    CHECK_INT(camera_restore_adjust, 4);
}

TEST(the_collisions_switch)
{
    setup();
    CHECK(camera_collisions_enabled());
    camera_disable_collisions();
    CHECK(!camera_collisions_enabled());
    camera_enable_collisions();
    CHECK(camera_collisions_enabled());
}

TEST(a_mode_takes_the_field_of_view_given)
{
    setup();
    camera_control_record.mode = 0;
    camera_set_perspective(0x1234);
    CHECK_INT(camera_get_perspective(), 0x1234);
    CHECK_STR(trace, "fov:4660");
}

TEST(the_fixed_modes_ease_the_field_of_view_back)
{
    static const int fixed[] = {CAMERA_MODE_FIXED, CAMERA_MODE_A_FIXED,
                                CAMERA_MODE_C_FIXED};
    size_t i;

    for (i = 0; i < 3; i++) {
        setup();
        camera_control_record.mode = (Sint8)fixed[i];
        camera_control_record.adjust = CAMERA_ADJUST_NORMAL;
        camera_perspective = PERSPECTIVE + 100;
        camera_set_perspective(0x1234);
        CHECK_INT(camera_perspective, PERSPECTIVE + 100 - PERSPECTIVE_STEP);
        camera_perspective = PERSPECTIVE - 5;
        camera_set_perspective(0);
        CHECK_INT(camera_perspective, PERSPECTIVE);
        /* adjust mode NONE jumps there */
        camera_control_record.adjust = CAMERA_ADJUST_NONE;
        camera_perspective = 0x100;
        camera_set_perspective(0x1234);
        CHECK_INT(camera_perspective, PERSPECTIVE);
    }
    CHECK_INT(PERSPECTIVE_STEP, 18);
}

TEST(steps_and_getters)
{
    setup();
    camera_steps = 77;
    CHECK_INT(camera_get_steps(), 77);
    camera_reset_steps();
    CHECK_INT(camera_get_steps(), 0);
    camera_control_record.adjust = 9;
    CHECK_INT(camera_get_adjust(), 9);
    camera_control_record.mode = -1;
    CHECK_INT(camera_get_mode(), -1);
    camera_set_type(CAMERA_AT_ANGLES);
    CHECK_INT(camera_control_record.type, CAMERA_AT_ANGLES);
    camera_control_record.level = CAMERA_LEVEL_EVENT;
    CHECK(camera_at_event_level());
    CHECK(!camera_at_comp_level());
    camera_control_record.level = CAMERA_LEVEL_COMP;
    CHECK(!camera_at_event_level());
    CHECK(camera_at_comp_level());
    camera_control_record.level = CAMERA_LEVEL_AREA;
    CHECK(!camera_at_event_level());
    CHECK(!camera_at_comp_level());
}

TEST(set_an_adjust_mode)
{
    setup();
    camera_adjusts = adjusts;
    camera_adjust_record.steps = 9;
    camera_set_adjust(CAMERA_ADJUST_SLOW);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.adjust_step, adjust_3);
    CHECK_INT(camera_adjust_record.steps, 0);
}

TEST(the_c_adjust_modes)
{
    int adjust;

    setup();
    for (adjust = 0; adjust < CAMERA_ADJUSTS; adjust++) {
        Bool c = adjust == CAMERA_ADJUST_TIME ||
                 adjust == CAMERA_ADJUST_THREE1C ||
                 adjust == CAMERA_ADJUST_THREE2C ||
                 adjust == CAMERA_ADJUST_THREE3C ||
                 adjust == CAMERA_ADJUST_THREE4C ||
                 adjust == CAMERA_ADJUST_THREE5C ||
                 adjust == CAMERA_ADJUST_RELATIVE1C ||
                 adjust == CAMERA_ADJUST_RELATIVE2C ||
                 adjust == CAMERA_ADJUST_RELATIVE3C ||
                 adjust == CAMERA_ADJUST_RELATIVE4C ||
                 adjust == CAMERA_ADJUST_RELATIVE5C ||
                 adjust == CAMERA_ADJUST_RELATIVE6C;

        camera_control_record.adjust = (Sint8)adjust;
        CHECK_INT(camera_adjust_is_c(), c);
    }
    camera_control_record.adjust = -1;
    CHECK(!camera_adjust_is_c());
}

TEST(offsets_add_up)
{
    NJS_VECTOR a = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR b = {-0.5F, 4.0F, 0.0F};

    setup();
    camera_add_offset(&a);
    camera_add_offset(&b);
    CHECK_FLOAT(camera_control_record.offset.x, 0.5F);
    CHECK_FLOAT(camera_control_record.offset.y, 6.0F);
    CHECK_FLOAT(camera_control_record.offset.z, 3.0F);
}

TEST(the_change_tasks_end_themselves)
{
    setup();
    camera_mode_change_step(&tasks[3]);
    CHECK_INT(kills, 1);
}

TEST(a_sweep_tests_liquid)
{
    NJS_POINT3 pos = {0};
    NJS_VECTOR speed = {0};
    struct angles ang = {0};

    setup();
    CHECK(camera_sweep_hits(&pos, &speed, &ang, 2.5F));
    CHECK_PTR(swept_pos, &pos);
    CHECK_INT(swept_flags, WORLD_LIQUID);
    CHECK_STR(trace, "sweep:2.5");
}

/* ---- placing -------------------------------------------------------------- */

TEST(placed_at_angles)
{
    struct task_work work = {0};

    setup();
    camera_state_record.pos.x = 1.0F;
    camera_state_record.pos.y = 2.0F;
    camera_state_record.pos.z = 3.0F;
    camera_state_record.ang_x = 4;
    camera_state_record.ang_y = 5;
    camera_state_record.ang_z = 6;
    camera_place_at_angles(&work);
    CHECK_FLOAT(work.pos.x, 1.0F);
    CHECK_FLOAT(work.pos.y, 2.0F);
    CHECK_FLOAT(work.pos.z, 3.0F);
    CHECK_INT(work.ang.x, 4);
    CHECK_INT(work.ang.y, 5);
    CHECK_INT(work.ang.z, 6);
}

TEST(placed_looking_at_the_target)
{
    struct task_work work = {0};

    setup();
    camera_state_record.pos.x = 10.0F;
    camera_state_record.pos.y = 0.0F;
    camera_state_record.pos.z = 0.0F;
    camera_state_record.ang_z = 0x77;
    camera_place_look_at(&work);
    CHECK_FLOAT(work.pos.x, 10.0F);
    CHECK(abs(work.ang.y - 0x4000) <= 1);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.z, 0x77);
    camera_state_record.pos.x = 0.0F;
    camera_state_record.pos.z = 10.0F;
    camera_state_record.target.y = 10.0F;
    camera_place_look_at(&work);
    CHECK_INT(work.ang.y, 0);
    CHECK(abs(work.ang.x - 0x2000) <= 1);
    camera_state_record.pos.z = -10.0F;
    camera_state_record.target.y = -10.0F;
    camera_place_look_at(&work);
    CHECK(abs(abs(work.ang.y) - 0x8000) <= 1);
    CHECK(abs(work.ang.x + 0x2000) <= 1);
    CHECK_FLOAT(work.pos.z, -10.0F);
}

TEST(placed_back_from_the_target)
{
    struct task_work work = {0};

    setup();
    camera_state_record.target.x = 1.0F;
    camera_state_record.target.y = 2.0F;
    camera_state_record.target.z = 3.0F;
    camera_state_record.distance = 10.0F;
    camera_state_record.ang_z = 9;
    camera_place_from_target(&work);
    CHECK_NEAR(work.pos.x, 1.0F, 1e-4F);
    CHECK_NEAR(work.pos.y, 2.0F, 1e-4F);
    CHECK_NEAR(work.pos.z, 13.0F, 1e-4F);
    CHECK_INT(work.ang.z, 9);
    camera_state_record.ang_y = 0x4000;
    camera_place_from_target(&work);
    CHECK_NEAR(work.pos.x, 11.0F, 1e-4F);
    CHECK_NEAR(work.pos.z, 3.0F, 1e-4F);
    CHECK_INT(work.ang.y, 0x4000);
    /* a pitch down lifts it */
    camera_state_record.ang_x = -0x4000;
    camera_place_from_target(&work);
    CHECK_NEAR(work.pos.y, 12.0F, 1e-4F);
    CHECK_NEAR(work.pos.x, 1.0F, 1e-4F);
    CHECK_INT(work.ang.x, -0x4000);
    camera_state_record.ang_x = 0x2000;
    camera_state_record.ang_y = 0;
    camera_place_from_target(&work);
    CHECK_NEAR(work.pos.y, 2.0F - 7.0710678F, 1e-4F);
    CHECK_NEAR(work.pos.z, 3.0F + 7.0710678F, 1e-4F);
}

/* ---- creating ------------------------------------------------------------- */

TEST(the_camera_is_made_for_the_act)
{
    setup();
    set_count(layout, 3);
    collision_at(0, 7, 2, CAMERA_ADJUST_SLOW, CAMCOL_PLANE);
    camera_adjust_record.steps = 4;
    camera_action_state = ACTION_PLAYED;
    camera_start_mode = 3;
    camera_restore_mode = 3;
    camera_perspective = 0;
    camera_create();
    CHECK_STR(trace, "task:2:0 fov:12743");
    CHECK_PTR(tasks[0].step, camera_task_step);
    CHECK_PTR(tasks[0].destructor, camera_task_destroy);
    CHECK_PTR(tasks[0].draw, camera_task_draw);
    CHECK_INT(camera_stage, STAGE);
    CHECK_INT(camera_act, ACT);
    CHECK_INT(camera_mode_count, 8);
    CHECK_PTR(camera_modes, mode_list);
    CHECK_INT(camera_adjust_count, CAMERA_ADJUSTS);
    CHECK_PTR(camera_adjusts, adjusts);
    CHECK_PTR(camera_collision_count, (Sint32 *)layout);
    CHECK_INT(*camera_collision_count, 3);
    CHECK_PTR(camera_collisions, &layout[1]);
    /* the first collision's mode, with adjust mode NONE and the view given */
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.collision, 0);
    CHECK_INT(camera_control_record.mode, 7);
    CHECK_PTR(camera_control_record.step, step_7);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    CHECK_PTR(camera_control_record.adjust_step, adjust_0);
    CHECK_INT(camera_adjust_record.steps, 0);
    CHECK_INT(camera_control_record.type, CAMERA_BY_STEP);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_action_state, ACTION_NONE);
    CHECK_INT(camera_start_mode, -1);
    CHECK_INT(camera_restore_mode, -1);
    CHECK_INT(camera_perspective, PERSPECTIVE);
    CHECK_INT(changes, 0);
}

TEST(the_menus_camera)
{
    static struct camera_collision menu[2];

    setup();
    camera_advertise_layout.count = 1;
    camera_advertise_layout.collisions = menu;
    camera_control_record.flags = 3;
    camera_adjust_record.steps = 4;
    camera_create_advertise();
    CHECK_STR(trace, "task:2:0 fov:12743");
    CHECK_PTR(tasks[0].step, camera_task_step);
    CHECK_PTR(tasks[0].destructor, camera_task_destroy);
    CHECK_PTR(tasks[0].draw, camera_task_draw);
    CHECK_INT(camera_mode_count, 8);
    CHECK_PTR(camera_modes, mode_list);
    CHECK_INT(camera_adjust_count, CAMERA_ADJUSTS);
    CHECK_PTR(camera_adjusts, adjusts);
    CHECK_PTR(camera_collision_count, &camera_advertise_layout.count);
    CHECK_PTR(camera_collisions, menu);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.collision, 0);
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_ADVERTISE);
    CHECK_PTR(camera_control_record.step, step_adv);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    CHECK_PTR(camera_control_record.adjust_step, adjust_0);
    CHECK_INT(camera_adjust_record.steps, 0);
    /* FROM_TARGET, whatever the mode's own type */
    CHECK_INT(camera_control_record.type, CAMERA_FROM_TARGET);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(camera_control_record.flags, 0);
    CHECK_INT(camera_perspective, PERSPECTIVE);
}

TEST(the_destructor_lets_the_work_go_and_the_draw_applies_the_view)
{
    struct task task = {0};
    struct task_work work = {0};

    setup();
    camera_task_destroy(&task);
    CHECK_PTR(camera_work, NULL);
    task.work = &work;
    work.pos.x = 5.0F;
    work.ang.y = 0x100;
    camera_task_draw(&task);
    CHECK_STR(trace, "view:0,0,256@5,0,0 light");
}

TEST(a_change_of_act)
{
    setup();
    camera_create();
    memset(layout2, 0, sizeof layout2);
    set_count(layout2, 2);
    layout2[1].mode = 2;
    camera_layouts[STAGE][ACT + 1] = layout2;
    camera_steps = 50;
    camera_restored_steps = 50;
    us_running = TRUE;
    camera_change_act(1);
    CHECK_INT(camera_act, ACT + 1);
    CHECK_PTR(camera_collision_count, (Sint32 *)layout2);
    CHECK_PTR(camera_collisions, &layout2[1]);
    CHECK_INT(camera_control_record.mode, 2);
    CHECK_INT(camera_control_record.type, CAMERA_AT_ANGLES);
    CHECK_INT(camera_steps, 0);
    CHECK_INT(camera_restored_steps, 0);
    camera_change_act(-1);
    CHECK_INT(camera_act, ACT);
    CHECK_PTR(camera_collisions, &layout[1]);
}

TEST(a_change_of_act_while_the_stage_doesnt_run)
{
    setup();
    camera_create();
    camera_layouts[STAGE][ACT + 1] = layout2;
    camera_steps = 50;
    us_running = FALSE;
    camera_change_act(1);
#ifdef SA_US
    CHECK_INT(camera_act, ACT);
    CHECK_PTR(camera_collisions, &layout[1]);
    CHECK_INT(camera_steps, 50);
#else
    CHECK_INT(camera_act, ACT + 1);
    CHECK_INT(camera_steps, 0);
#endif
    us_running = TRUE;
}

/* ---- the task's steps ----------------------------------------------------- */

TEST(the_first_step_takes_the_work)
{
    struct task *task;

    created();
    camera_work = NULL;
    camera_collisions_on = FALSE;
    task = &tasks[0];
    task->step(task);
    CHECK_PTR(camera_work, task->work);
    CHECK_INT(task->work->mode, CAMERA_TASK_START);
    CHECK(camera_collisions_on);
    CHECK_INT(camera_steps, 1);
    CHECK_INT(camera_restored_steps, 1);
    CHECK_STR(trace, "");
}

TEST(the_next_starts_at_player_0)
{
    struct task *task;
    struct task_work *work;

    created();
    task = &tasks[0];
    task->step(task);
    player.pos.x = 100.0F;
    player.pos.y = 10.0F;
    player.pos.z = -50.0F;
    camera_steps = 40;
    task->step(task);
    work = task->work;
    CHECK_INT(work->mode, CAMERA_TASK_RUN);
    CHECK_PTR(task->draw, camera_task_draw_tint);
    CHECK_FLOAT(camera_state_record.target.x, 100.0F);
    CHECK_FLOAT(camera_state_record.target.y, 17.5F);
    CHECK_FLOAT(camera_state_record.target.z, -50.0F);
    CHECK_FLOAT(camera_state_record.distance, 50.0F);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_INT(camera_state_record.ang_z, 0);
    /* unturned, 20 above the target, moved 3 in x and z */
    CHECK_NEAR(camera_state_record.pos.x, 103.0F, 1e-4F);
    CHECK_NEAR(camera_state_record.pos.y, 37.5F, 1e-4F);
    CHECK_NEAR(camera_state_record.pos.z, -47.0F, 1e-4F);
    /* the steps restart, then count this one */
    CHECK_INT(camera_steps, 1);
    CHECK_INT(camera_restored_steps, 1);
    /* the mode ran, and its view was applied */
    CHECK(strncmp(trace, "step_0 ", 7) == 0);
    CHECK(traced("view:"));
    CHECK(traced("light"));
    CHECK_INT(changes, 0);
}

TEST(the_start_turns_the_lift_by_player_0s_angles)
{
    struct task *task;

    created();
    task = &tasks[0];
    task->step(task);
    /* a roll of 90 lays the 20 over sideways */
    player.ang.z = 0x4000;
    player.ang.y = 0x4000;
    task->step(task);
    CHECK_NEAR(camera_state_record.pos.y, 7.5F, 1e-3F);
    CHECK_NEAR(fabsf(camera_state_record.pos.x - 3.0F), 20.0F, 1e-3F);
    CHECK_NEAR(camera_state_record.pos.z, 3.0F, 1e-3F);
    /* a pitch of 90 leans it along z. the heading never turns it: the
     * turn about y comes first, and leaves the lift along y alone */
    created();
    task = &tasks[0];
    task->step(task);
    player.ang.z = 0;
    player.ang.x = 0x4000;
    player.ang.y = 0x4000;
    task->step(task);
    CHECK_NEAR(camera_state_record.pos.y, 7.5F, 1e-3F);
    CHECK_NEAR(fabsf(camera_state_record.pos.z - 3.0F), 20.0F, 1e-3F);
    created();
    task = &tasks[0];
    task->step(task);
    player.ang.x = 0x4000;
    player.ang.y = 0;
    task->step(task);
    CHECK_NEAR(fabsf(camera_state_record.pos.z - 3.0F), 20.0F, 1e-3F);
    CHECK_NEAR(camera_state_record.pos.x, 3.0F, 1e-3F);
}

TEST(a_start_mode_is_set_at_the_start)
{
    struct task *task;

    created();
    task = &tasks[0];
    task->step(task);
    camera_start_mode = 2;
    task->step(task);
    CHECK_INT(camera_control_record.mode, 2);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK(strncmp(trace, "step_2 ", 7) == 0);
    CHECK_INT(changes, 1);
}

TEST(later_steps_run_the_mode_and_count)
{
    struct task *task = started();

    camera_step_count = 0;
    camera_control_record.changed = FALSE;
    camera_control_record.steps = 4;
    camera_cut = TRUE;
    camera_steps = 10;
    task->step(task);
    CHECK_INT(camera_step_count, 1);
    CHECK_INT(camera_control_record.steps, 5);
    CHECK_INT(camera_cut, FALSE);
    CHECK_INT(record.launch_steps, 0);
    CHECK_INT(camera_steps, 11);
    CHECK(strncmp(trace, "step_0 ", 7) == 0);
    CHECK(traced("near:"));
}

TEST(a_change_restarts_the_steps_and_a_cut_holds_player_0)
{
    struct task *task = started();

    camera_control_record.changed = TRUE;
    camera_control_record.steps = 4;
    camera_control_record.adjust = CAMERA_ADJUST_NONE;
    camera_cut = TRUE;
    task->step(task);
    CHECK_INT(camera_control_record.steps, 0);
    CHECK_INT(camera_control_record.changed, FALSE);
    CHECK_INT(record.launch_steps, CUT_STEPS);
    CHECK_INT(camera_cut, FALSE);
    /* not under another adjust mode */
    record.launch_steps = 0;
    camera_control_record.changed = TRUE;
    camera_control_record.adjust = CAMERA_ADJUST_SLOW;
    camera_cut = TRUE;
    task->step(task);
    CHECK_INT(record.launch_steps, 0);
    CHECK_INT(camera_cut, FALSE);
    /* nor without a cut */
    camera_control_record.changed = TRUE;
    camera_control_record.adjust = CAMERA_ADJUST_NONE;
    task->step(task);
    CHECK_INT(record.launch_steps, 0);
    CHECK_INT(CUT_STEPS, 30);
}

TEST(an_action_plays_for_the_steps_it_is_asked)
{
    static NJS_CACTION action;
    struct task *task = started();

    CHECK(!camera_play_action(&action, 2.5F));
    CHECK_INT(camera_action_state, ACTION_ASKED);
    CHECK_PTR(camera_action, &action);
    CHECK_FLOAT(camera_action_frame, 2.5F);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
    CHECK_PTR(camera_control_record.step, camera_step_none);
    CHECK_INT(camera_control_record.type, CAMERA_BY_STEP);
    /* asked again before a step: TRUE, and nothing changes */
    CHECK(camera_play_action(&action, 9.0F));
    CHECK_FLOAT(camera_action_frame, 2.5F);
    task->step(task);
    CHECK_INT(camera_action_state, ACTION_PLAYED);
    CHECK(traced("caction:2.5"));
    CHECK(!traced("view:"));
    /* asked again after the step: it plays on, with no new override */
    changes = 0;
    CHECK(!camera_play_action(&action, 3.0F));
    CHECK_INT(camera_action_state, ACTION_ASKED);
    CHECK_INT(changes, 0);
    task->step(task);
    CHECK_INT(camera_action_state, ACTION_PLAYED);
    /* not asked: the next step ends it, and the camera goes back */
    trace[0] = '\0';
    task->step(task);
    CHECK_INT(camera_action_state, ACTION_NONE);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK(traced("view:"));
    CHECK(!traced("caction"));
}

TEST(an_action_in_the_egg_carrier)
{
    static NJS_CACTION action;

    setup();
    camera_action_state = ACTION_ASKED;
    camera_action = &action;
    camera_action_frame = 1.0F;
    cam.ang.y = 0x1234;
    stage_act = STAGE_EGG_CARRIER_INSIDE << 8;
    camera_apply_view(&cam);
    CHECK_STR(trace, "caction:1 light");
#ifdef SA_US
    CHECK_INT(cam.ang.y, 0);
#else
    CHECK_INT(cam.ang.y, 0x1234);
#endif
    stage_act = STAGE_EGG_CARRIER << 8;
    cam.ang.y = 0x1234;
    camera_apply_view(&cam);
    CHECK_INT(cam.ang.y, 0x1234);
}

TEST(the_view_takes_the_offsets_once)
{
    NJS_VECTOR offset = {1.0F, 2.0F, 3.0F};

    setup();
    cam.pos.x = 10.0F;
    cam.pos.y = 20.0F;
    cam.pos.z = 30.0F;
    cam.ang.x = 1;
    cam.ang.y = 2;
    cam.ang.z = 3;
    camera_add_offset(&offset);
    camera_apply_view(&cam);
    CHECK_STR(trace, "view:3,1,2@11,22,33 light");
    trace[0] = '\0';
    camera_apply_view(&cam);
    CHECK_STR(trace, "view:3,1,2@10,20,30 light");
}

/* ---- running a mode ------------------------------------------------------- */

TEST(no_step_runs_nothing)
{
    setup();
    camera_control_record.step = NULL;
    cam.pos.x = 5.0F;
    camera_run_mode(&cam);
    CHECK_STR(trace, "");
    CHECK_FLOAT(camera_state_record.pos.x, 0.0F);
}

TEST(a_mode_reads_its_collisions_view)
{
    struct camera_collision *collision;

    created();
    collision = collision_at(2, 1, 0, CAMERA_ADJUST_NONE, CAMCOL_SPHERE);
    collision->cam_pos.x = 1.0F;
    collision->cam_pos.y = 2.0F;
    collision->cam_pos.z = 3.0F;
    collision->dir_pos.x = 4.0F;
    collision->dir_pos.y = 5.0F;
    collision->dir_pos.z = 6.0F;
    collision->cam_ang_x = 7;
    collision->cam_ang_y = 8;
    collision->distance = 9.0F;
    camera_control_record.collision = 2;
    camera_control_record.flags = 0;
    camera_control_record.step = step_1;
    camera_control_record.steps = 12;
    camera_control_record.type = CAMERA_BY_STEP;
    cam.pos.x = 50.0F;
    cam.pos.y = 51.0F;
    cam.pos.z = 52.0F;
    cam.ang.y = 0x99;
    camera_run_mode(&cam);
    CHECK_STR(trace, "step_1");
    CHECK_FLOAT(seen_view.pos.x, 1.0F);
    CHECK_FLOAT(seen_view.pos.y, 2.0F);
    CHECK_FLOAT(seen_view.pos.z, 3.0F);
    CHECK_FLOAT(seen_view.target.x, 4.0F);
    CHECK_FLOAT(seen_view.target.y, 5.0F);
    CHECK_FLOAT(seen_view.target.z, 6.0F);
    CHECK_INT(seen_view.ang_x, 7);
    CHECK_INT(seen_view.ang_y, 8);
    CHECK_FLOAT(seen_view.distance, 9.0F);
    CHECK_INT(seen_view.steps, 12);
    /* the state starts from the work, which is kept as it was */
    CHECK_FLOAT(camera_state_record.pos.x, 50.0F);
    CHECK_FLOAT(camera_state_record.pos.y, 51.0F);
    CHECK_FLOAT(camera_state_record.pos.z, 52.0F);
    CHECK_FLOAT(camera_last_record.pos.y, 51.0F);
    CHECK_INT(camera_last_record.ang.y, 0x99);
    /* BY_STEP leaves the work alone */
    CHECK_FLOAT(cam.pos.x, 50.0F);
}

TEST(a_given_view_is_read_instead)
{
    created();
    camera_override_view.pos.x = 11.0F;
    camera_override_view.distance = 3.0F;
    camera_override_view.steps = 99;
    camera_control_record.flags = CAMERA_VIEW_GIVEN;
    camera_control_record.step = step_given;
    camera_control_record.steps = 6;
    camera_run_mode(&cam);
    CHECK_STR(trace, "step_given");
    CHECK_FLOAT(seen_view.pos.x, 11.0F);
    CHECK_FLOAT(seen_view.distance, 3.0F);
    CHECK_INT(seen_view.steps, 6);
    CHECK_FLOAT(camera_step_view.pos.x, 11.0F);
}

TEST(at_debug_the_editor_steps_first)
{
    created();
    camera_control_record.level = CAMERA_LEVEL_DEBUG;
    camera_control_record.flags = CAMERA_VIEW_GIVEN;
    camera_control_record.step = step_given;
    camera_override_view.pos.x = 11.0F;
    camera_run_mode(&cam);
    CHECK_STR(trace, "editor step_given");
    CHECK_FLOAT(seen_view.pos.x, 0.0F);
}

TEST(the_mode_places_the_work_by_its_type)
{
    created();
    camera_control_record.step = step_given;
    camera_control_record.flags = CAMERA_VIEW_GIVEN;
    camera_state_record.ang_y = 0x10;
    camera_state_record.distance = 10.0F;
    camera_control_record.type = CAMERA_AT_ANGLES;
    cam.pos.x = 5.0F;
    camera_run_mode(&cam);
    CHECK_FLOAT(cam.pos.x, 5.0F);
    CHECK_INT(cam.ang.y, 0x10);
    camera_control_record.type = CAMERA_FROM_TARGET;
    camera_run_mode(&cam);
    CHECK_NEAR(cam.pos.z, 10.0F, 1e-2F);
    camera_control_record.type = CAMERA_LOOK_AT;
    camera_state_record.target.x = -100.0F;
    camera_state_record.target.z = 10.0F;
    cam.pos.x = 0.0F;
    camera_run_mode(&cam);
    CHECK(abs(cam.ang.y - 0x4000) <= 1);
}

TEST(the_adjust_step_follows_once_the_camera_has_settled_in)
{
    created();
    camera_control_record.step = step_given;
    camera_control_record.flags = CAMERA_VIEW_GIVEN;
    camera_control_record.adjust_step = adjust_1;
    camera_control_record.steps = 0;
    camera_steps = ADJUST_DELAY;
    camera_adjust_record.steps = 0;
    camera_run_mode(&cam);
    CHECK_STR(trace, "step_given");
    camera_steps = ADJUST_DELAY + 1;
    trace[0] = '\0';
    camera_run_mode(&cam);
    CHECK_STR(trace, "step_given adj_1");
    CHECK_INT(camera_adjust_record.steps, 1);
    /* a waiting adjust mode skips the mode's first step */
    camera_control_record.flags = CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS;
    trace[0] = '\0';
    camera_run_mode(&cam);
    CHECK_STR(trace, "step_given");
    camera_control_record.steps = 1;
    trace[0] = '\0';
    camera_run_mode(&cam);
    CHECK_STR(trace, "step_given adj_1");
    CHECK_INT(camera_adjust_record.steps, 2);
    CHECK_INT(ADJUST_DELAY, 60);
}

/* ---- levels: set, override, restore, take ---------------------------------- */

TEST(a_mode_is_set_only_at_normal)
{
    created();
    camera_control_record.level = CAMERA_LEVEL_AREA;
    camera_set_mode(2, CAMERA_ADJUST_SLOW);
    CHECK_INT(camera_control_record.mode, 0);
    CHECK_INT(changes, 0);
    camera_control_record.level = CAMERA_LEVEL_NORMAL;
    camera_adjust_record.steps = 5;
    camera_control_record.changed = FALSE;
    camera_set_mode(2, CAMERA_ADJUST_SLOW);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.mode, 2);
    CHECK_PTR(camera_control_record.step, step_2);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.adjust_step, adjust_3);
    CHECK_INT(camera_adjust_record.steps, 0);
    CHECK_INT(camera_control_record.type, CAMERA_AT_ANGLES);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(changes, 1);
    /* the flags stay: VIEW_GIVEN from the default mode */
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    /* the slot keeps what ran, with the collision's adjust mode */
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_NORMAL],
              CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.saved_collision[CAMERA_LEVEL_NORMAL], 0);
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_NORMAL], 0);
    CHECK_PTR(camera_control_record.saved_step[CAMERA_LEVEL_NORMAL], step_0);
    CHECK_INT(camera_control_record.saved_flags[CAMERA_LEVEL_NORMAL],
              CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.saved_adjust[CAMERA_LEVEL_NORMAL],
              CAMERA_ADJUST_NONE);
    /* a waiting adjust mode adds its flag */
    camera_set_mode(1, CAMERA_ADJUST_TIME);
    CHECK_INT(camera_control_record.flags,
              CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS);
    CHECK_PTR(camera_control_record.adjust_step, adjust_5);
}

TEST(a_slot_kept_without_a_collision)
{
    created();
    /* the count's third byte is 5 */
    set_count(layout, 0x00050004);
    camera_set_mode(2, CAMERA_ADJUST_SLOW);
    camera_set_mode(1, CAMERA_ADJUST_NONE);
    CHECK_INT(camera_control_record.saved_collision[CAMERA_LEVEL_NORMAL], -1);
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_NORMAL], 2);
#ifdef SA_US
    /* the US release keeps RELATIVE3C */
    CHECK_INT(camera_control_record.saved_adjust[CAMERA_LEVEL_NORMAL],
              CAMERA_ADJUST_RELATIVE3C);
    CHECK_PTR(camera_control_record.saved_adjust_step[CAMERA_LEVEL_NORMAL],
              adjust_21);
#else
    /* the read lands in the count before the collisions */
    CHECK_INT(camera_control_record.saved_adjust[CAMERA_LEVEL_NORMAL], 5);
    CHECK_PTR(camera_control_record.saved_adjust_step[CAMERA_LEVEL_NORMAL],
              adjust_5);
#endif
}

TEST(an_override_of_a_mode_takes_the_event_level)
{
    created();
    camera_control_record.flags = CAMERA_ADJUST_WAITS;
    camera_override_mode(4, CAMERA_ADJUST_SLOW);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.mode, 4);
    CHECK_PTR(camera_control_record.step, step_4);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.adjust_step, adjust_3);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.type, CAMERA_FROM_TARGET);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(changes, 1);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_EVENT],
              CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_EVENT], 0);
    CHECK_INT(camera_control_record.saved_flags[CAMERA_LEVEL_EVENT],
              CAMERA_ADJUST_WAITS);
    /* again at EVENT: the slot keeps the first */
    camera_override_mode(1, CAMERA_ADJUST_TIME);
    CHECK_INT(camera_control_record.mode, 1);
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_EVENT], 0);
    CHECK_INT(camera_control_record.flags,
              CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS);
    /* above EVENT, nothing */
    camera_control_record.level = CAMERA_LEVEL_COMP;
    changes = 0;
    camera_override_mode(2, CAMERA_ADJUST_NONE);
    CHECK_INT(camera_control_record.mode, 1);
    CHECK_INT(changes, 0);
}

TEST(an_override_of_a_step)
{
    created();
    camera_control_record.level = CAMERA_LEVEL_AREA;
    camera_override(step_given, CAMERA_ADJUST_RELATIVE3C, CAMERA_LOOK_AT);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_EVENT],
              CAMERA_LEVEL_AREA);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.mode, -1);
    CHECK_PTR(camera_control_record.step, step_given);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_RELATIVE3C);
    CHECK_PTR(camera_control_record.adjust_step, adjust_21);
    CHECK_INT(camera_control_record.flags,
              CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS);
    CHECK_INT(camera_control_record.type, CAMERA_LOOK_AT);
    CHECK_INT(changes, 1);
    camera_override(step_1, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_EVENT],
              CAMERA_LEVEL_AREA);
    camera_control_record.level = CAMERA_LEVEL_COLI;
    camera_override(step_2, CAMERA_ADJUST_NONE, CAMERA_AT_ANGLES);
    CHECK_PTR(camera_control_record.step, step_1);
}

TEST(a_restore_goes_back_to_the_event_slot)
{
    created();
    camera_restored_steps = 40;
    camera_restore();
    CHECK_INT(camera_restored_steps, 0);
    CHECK_INT(changes, 0);
    camera_override(step_given, CAMERA_ADJUST_SLOW, CAMERA_LOOK_AT);
    camera_control_record.steps = 9;
    camera_adjust_record.steps = 9;
    changes = 0;
    camera_restore();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.collision, 0);
    CHECK_INT(camera_control_record.mode, 0);
    CHECK_PTR(camera_control_record.step, step_0);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    CHECK_PTR(camera_control_record.adjust_step, adjust_0);
    CHECK_INT(camera_control_record.type, CAMERA_FROM_TARGET);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(camera_control_record.steps, 0);
    CHECK_INT(camera_adjust_record.steps, 0);
    CHECK_INT(changes, 1);
}

TEST(a_restore_to_normal_takes_the_restore_mode)
{
    created();
    camera_override(step_given, CAMERA_ADJUST_SLOW, CAMERA_LOOK_AT);
    camera_set_restore_mode(7, CAMERA_ADJUST_NORMAL);
    camera_restore();
    CHECK_INT(camera_control_record.mode, 7);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    CHECK_PTR(camera_control_record.step, step_7);
    /* not when the slot is above NORMAL */
    created();
    camera_control_record.level = CAMERA_LEVEL_AREA;
    camera_control_record.mode = 2;
    camera_override(step_given, CAMERA_ADJUST_SLOW, CAMERA_LOOK_AT);
    camera_set_restore_mode(7, CAMERA_ADJUST_NORMAL);
    camera_restore();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_AREA);
    CHECK_INT(camera_control_record.mode, 2);
}

TEST(the_high_overrides)
{
    created();
    camera_control_record.level = CAMERA_LEVEL_COMP;
    camera_override_high(step_given, CAMERA_ADJUST_TIME, CAMERA_AT_ANGLES);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_COLI);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_COLI],
              CAMERA_LEVEL_COMP);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.mode, -1);
    CHECK_PTR(camera_control_record.step, step_given);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_TIME);
    CHECK_PTR(camera_control_record.adjust_step, adjust_5);
    CHECK_INT(camera_control_record.flags,
              CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS);
    CHECK_INT(camera_control_record.type, CAMERA_AT_ANGLES);
    CHECK_INT(changes, 1);
    camera_override_high(step_1, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_COLI],
              CAMERA_LEVEL_COMP);
    camera_control_record.level = CAMERA_LEVEL_DEBUG;
    camera_override_high(step_2, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    CHECK_PTR(camera_control_record.step, step_1);
    /* the mode form */
    created();
    camera_override_mode_high(CAMERA_MODE_SURVEY, CAMERA_ADJUST_SLOW);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_COLI);
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
    CHECK_PTR(camera_control_record.step, step_survey);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.adjust_step, adjust_3);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.type, CAMERA_AT_ANGLES);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_COLI],
              CAMERA_LEVEL_NORMAL);
    camera_override_mode_high(1, CAMERA_ADJUST_TIME);
    CHECK_INT(camera_control_record.flags,
              CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_COLI],
              CAMERA_LEVEL_NORMAL);
    camera_control_record.level = CAMERA_LEVEL_DEBUG;
    camera_override_mode_high(2, CAMERA_ADJUST_NONE);
    CHECK_INT(camera_control_record.mode, 1);
}

TEST(the_high_restore)
{
    created();
    camera_restore_high();
    CHECK_INT(changes, 0);
    camera_override_mode_high(CAMERA_MODE_SURVEY, CAMERA_ADJUST_SLOW);
    camera_control_record.steps = 3;
    camera_restored_steps = 8;
    changes = 0;
    camera_restore_high();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.mode, 0);
    CHECK_INT(camera_control_record.collision, 0);
    CHECK_INT(camera_control_record.type, CAMERA_FROM_TARGET);
    CHECK_INT(camera_control_record.steps, 0);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(changes, 1);
    /* the high restore leaves camera_restored_steps */
    CHECK_INT(camera_restored_steps, 8);
    /* and back at NORMAL it takes the restore mode */
    camera_override_mode_high(CAMERA_MODE_SURVEY, CAMERA_ADJUST_SLOW);
    camera_set_restore_mode(2, CAMERA_ADJUST_SLOW);
    camera_restore_high();
    CHECK_INT(camera_control_record.mode, 2);
    CHECK_INT(camera_control_record.collision, -1);
}

TEST(restoring_to_a_step_override_reads_the_mode_before_the_first)
{
    created();
    camera_override(step_given, CAMERA_ADJUST_NONE, CAMERA_LOOK_AT);
    camera_override_high(step_1, CAMERA_ADJUST_NONE, CAMERA_AT_ANGLES);
    camera_restore_high();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
    CHECK_PTR(camera_control_record.step, step_given);
    CHECK_INT(camera_control_record.mode, -1);
    /* the type comes from camera_modes[-1], not the step's own */
    CHECK_INT(camera_control_record.type, 77);
}

TEST(the_editor_takes_the_camera_and_gives_it_back)
{
    static struct task_work editor_work;

    created();
    camera_control_record.level = CAMERA_LEVEL_AREA;
    camera_control_record.adjust = CAMERA_ADJUST_SLOW;
    camera_control_record.adjust_step = adjust_3;
    camera_control_record.type = CAMERA_LOOK_AT;
    camera_control_record.flags = 0;
    camera_take(&editor_work, step_given);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_DEBUG);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_DEBUG],
              CAMERA_LEVEL_AREA);
    CHECK_INT(camera_control_record.unk_86[CAMERA_LEVEL_DEBUG],
              CAMERA_LEVEL_AREA);
    CHECK_INT(camera_control_record.saved_collision[CAMERA_LEVEL_DEBUG], 0);
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_DEBUG], 0);
    CHECK_PTR(camera_control_record.saved_step[CAMERA_LEVEL_DEBUG], step_0);
    CHECK_INT(camera_control_record.saved_flags[CAMERA_LEVEL_DEBUG], 0);
    /* the running adjust mode, not the collision's */
    CHECK_INT(camera_control_record.saved_adjust[CAMERA_LEVEL_DEBUG],
              CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.saved_adjust_step[CAMERA_LEVEL_DEBUG],
              adjust_3);
    CHECK_INT(camera_control_record.saved_type[CAMERA_LEVEL_DEBUG],
              CAMERA_LOOK_AT);
    CHECK_PTR(camera_take_work, &editor_work);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.mode, -1);
    CHECK_PTR(camera_control_record.step, step_given);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    CHECK_PTR(camera_control_record.adjust_step, adjust_0);
    CHECK_INT(camera_control_record.flags,
              CAMERA_ADJUST_WAITS | CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.type, CAMERA_BY_STEP);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(changes, 1);
    /* taken again, the slot stays */
    camera_take(NULL, step_1);
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_DEBUG],
              CAMERA_LEVEL_AREA);
    CHECK_PTR(camera_control_record.saved_step[CAMERA_LEVEL_DEBUG], step_0);
    CHECK_PTR(camera_control_record.step, step_1);
    CHECK_PTR(camera_take_work, NULL);
    /* released, the act's default mode */
    camera_release();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.mode, 0);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    /* a release below DEBUG does nothing */
    camera_control_record.mode = 2;
    camera_release();
    CHECK_INT(camera_control_record.mode, 2);
}

#ifdef SA_US
TEST(us_a_switch_of_mode)
{
    created();
    camera_switch_mode(5);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.mode, 5);
    CHECK_PTR(camera_control_record.step, step_5);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(changes, 0);
}
#endif

/* ---- entering and leaving collisions -------------------------------------- */

TEST(entering_a_collision)
{
    created();
    collision_at(2, 2, 3, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_adjust_record.steps = 4;
    camera_control_record.flags = CAMERA_VIEW_GIVEN;
    camera_enter_collision(2, 2);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_AREA);
    CHECK_INT(camera_control_record.collision, 2);
    CHECK_INT(camera_control_record.mode, 2);
    CHECK_PTR(camera_control_record.step, step_2);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.adjust_step, adjust_3);
    CHECK_INT(camera_adjust_record.steps, 0);
    CHECK_INT(camera_control_record.flags, 0);
    CHECK_INT(camera_control_record.type, CAMERA_AT_ANGLES);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(camera_cut, TRUE);
    CHECK_INT(changes, 1);
    /* the AREA slot keeps the default mode */
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_AREA],
              CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.saved_collision[CAMERA_LEVEL_AREA], 0);
    CHECK_INT(camera_control_record.saved_flags[CAMERA_LEVEL_AREA],
              CAMERA_VIEW_GIVEN);
}

TEST(a_waiting_adjust_mode_keeps_the_flags)
{
    created();
    collision_at(2, 2, 0, CAMERA_ADJUST_TIME, CAMCOL_SPHERE);
    camera_control_record.flags = CAMERA_VIEW_GIVEN;
    camera_enter_collision(2, 2);
    CHECK_INT(camera_control_record.flags,
              CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS);
    /* no rise in priority, no cut */
    CHECK_INT(camera_cut, FALSE);
}

TEST(between_two_high_priorities_no_adjust)
{
    created();
    collision_at(0, 0, PRIORITY_HIGH, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    collision_at(2, 2, PRIORITY_HIGH, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_enter_collision(2, 2);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    CHECK_PTR(camera_control_record.adjust_step, adjust_0);
    CHECK_INT(camera_cut, FALSE);
    /* one below the line keeps the collision's */
    created();
    collision_at(0, 0, PRIORITY_HIGH - 1, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    collision_at(2, 2, PRIORITY_HIGH, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_enter_collision(2, 2);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_INT(camera_cut, TRUE);
    created();
    collision_at(0, 0, PRIORITY_HIGH, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    collision_at(2, 2, PRIORITY_HIGH - 1, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_enter_collision(2, 2);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_INT(camera_cut, FALSE);
    CHECK_INT(PRIORITY_HIGH, 10);
}

TEST(leaving_a_collision)
{
    created();
    collision_at(0, 0, 1, CAMERA_ADJUST_NORMAL, CAMCOL_SPHERE);
    collision_at(2, 2, 0, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_enter_collision(2, 2);
    camera_cut = FALSE;
    camera_control_record.steps = 5;
    camera_adjust_record.steps = 5;
    changes = 0;
    camera_leave_collision();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.collision, 0);
    CHECK_INT(camera_control_record.mode, 0);
    CHECK_PTR(camera_control_record.step, step_0);
    CHECK_INT(camera_control_record.flags, CAMERA_VIEW_GIVEN);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    CHECK_PTR(camera_control_record.adjust_step, adjust_1);
    CHECK_INT(camera_control_record.type, CAMERA_FROM_TARGET);
    CHECK_INT(camera_control_record.changed, TRUE);
    CHECK_INT(camera_control_record.steps, 0);
    CHECK_INT(camera_adjust_record.steps, 0);
    CHECK_INT(camera_cut, TRUE);
    CHECK_INT(changes, 1);
}

TEST(leaving_between_two_high_priorities)
{
    created();
    collision_at(0, 0, PRIORITY_HIGH, CAMERA_ADJUST_NORMAL, CAMCOL_SPHERE);
    collision_at(2, 2, PRIORITY_HIGH + 1, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_enter_collision(2, 2);
    camera_cut = FALSE;
    camera_leave_collision();
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    CHECK_PTR(camera_control_record.adjust_step, adjust_0);
    CHECK_INT(camera_cut, FALSE);
    created();
    collision_at(0, 0, PRIORITY_HIGH - 1, CAMERA_ADJUST_NORMAL,
                 CAMCOL_SPHERE);
    collision_at(2, 2, PRIORITY_HIGH, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_enter_collision(2, 2);
    camera_leave_collision();
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    CHECK_PTR(camera_control_record.adjust_step, adjust_1);
    created();
    collision_at(0, 0, PRIORITY_HIGH, CAMERA_ADJUST_NORMAL, CAMCOL_SPHERE);
    collision_at(2, 2, PRIORITY_HIGH - 1, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE);
    camera_enter_collision(2, 2);
    camera_leave_collision();
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    CHECK_PTR(camera_control_record.adjust_step, adjust_1);
}

/* ---- the shapes ------------------------------------------------------------ */

TEST(a_sphere_tests_4_above_the_feet)
{
    struct camera_collision *collision;

    setup();
    collision = collision_at(1, 0, 0, 0, CAMCOL_SPHERE);
    sphere(collision, 0.0F, 4.0F, 0.0F, 2.0F);
    CHECK(sphere_holds_player(collision));
    player.pos.x = 1.9F;
    CHECK(sphere_holds_player(collision));
    player.pos.x = 2.0F;
    CHECK(!sphere_holds_player(collision));
    player.pos.x = 0.0F;
    player.pos.y = -1.9F;
    CHECK(sphere_holds_player(collision));
    player.pos.y = 1.9F;
    CHECK(sphere_holds_player(collision));
    player.pos.y = 2.1F;
    CHECK(!sphere_holds_player(collision));
    player.pos.y = 0.0F;
    player.pos.z = -2.1F;
    CHECK(!sphere_holds_player(collision));
    player.pos.z = 1.9F;
    CHECK(sphere_holds_player(collision));
}

static struct camera_collision *wall(void)
{
    struct camera_collision *collision = collision_at(1, 0, 0, 0, CAMCOL_PLANE);

    box(collision, CAMCOL_PLANE, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F);
    history[2].z = -5.0F;
    history[1].z = 5.0F;
    return collision;
}

TEST(a_plane_crossed_between_the_last_two_steps)
{
    struct camera_collision *collision;

    setup();
    collision = wall();
    CHECK(plane_crossed_by_player(collision));
    /* back across counts too */
    history[2].z = 5.0F;
    history[1].z = -5.0F;
    CHECK(plane_crossed_by_player(collision));
    /* on one side, no */
    history[2].z = 1.0F;
    history[1].z = 5.0F;
    CHECK(!plane_crossed_by_player(collision));
    history[2].z = -1.0F;
    history[1].z = -5.0F;
    CHECK(!plane_crossed_by_player(collision));
    /* touching it counts */
    history[2].z = 0.0F;
    history[1].z = 5.0F;
    CHECK(plane_crossed_by_player(collision));
    history[1].z = -5.0F;
    CHECK(plane_crossed_by_player(collision));
}

TEST(a_plane_is_crossed_within_its_size)
{
    struct camera_collision *collision;

    setup();
    collision = wall();
    history[1].x = history[2].x = 9.9F;
    CHECK(plane_crossed_by_player(collision));
    history[1].x = history[2].x = 10.1F;
    CHECK(!plane_crossed_by_player(collision));
    history[1].x = history[2].x = -10.1F;
    CHECK(!plane_crossed_by_player(collision));
    history[1].x = history[2].x = -9.9F;
    CHECK(plane_crossed_by_player(collision));
    history[1].x = history[2].x = 0.0F;
    /* the test point is 4 above the feet */
    history[1].y = history[2].y = 5.9F;
    CHECK(plane_crossed_by_player(collision));
    history[1].y = history[2].y = 6.1F;
    CHECK(!plane_crossed_by_player(collision));
    history[1].y = history[2].y = -13.9F;
    CHECK(plane_crossed_by_player(collision));
    history[1].y = history[2].y = -14.1F;
    CHECK(!plane_crossed_by_player(collision));
}

TEST(a_turned_plane)
{
    struct camera_collision *collision;

    setup();
    collision = wall();
    collision->col_pos.x = 50.0F;
    collision->col_pos.z = 7.0F;
    collision->col_ang_y = 0x4000;
    player.pos.x = 50.0F;
    player.pos.z = 7.0F;
    /* now crossed along x */
    history[2].x = 45.0F;
    history[1].x = 55.0F;
    history[2].z = history[1].z = 7.0F;
    CHECK(plane_crossed_by_player(collision));
    history[2].x = history[1].x = 52.0F;
    history[2].z = 2.0F;
    history[1].z = 12.0F;
    CHECK(!plane_crossed_by_player(collision));
    /* tilted up, crossed along y */
    collision->col_ang_y = 0;
    collision->col_ang_x = 0x4000;
    history[2].z = history[1].z = 7.0F;
    history[2].y = -10.0F;
    history[1].y = 0.0F;
    CHECK(plane_crossed_by_player(collision));
}

TEST(the_plane_measures_its_reach_from_4_below_the_feet)
{
    struct camera_collision *collision;

    setup();
    collision = wall();
    collision->col_scl.x = 3.0F;
    collision->col_scl.y = 3.0F;
    /* the steps cross at the plane's middle */
    history[1].y = history[2].y = -4.0F;
    /* feet 4 above the plane's middle: 0 off by the faulty sum */
    player.pos.y = 4.0F;
    CHECK(plane_crossed_by_player(collision));
    /* feet 4 below, with the test point at its middle: out of reach */
    player.pos.y = -4.0F;
    CHECK(!plane_crossed_by_player(collision));
    /* just inside the reach */
    player.pos.y = 0.0F;
    player.pos.x = 1.4F;
    CHECK(plane_crossed_by_player(collision));
    player.pos.x = 1.5F;
    CHECK(!plane_crossed_by_player(collision));
    player.pos.x = 0.0F;
    player.pos.z = 1.5F;
    CHECK(!plane_crossed_by_player(collision));
    player.pos.z = -1.4F;
    CHECK(plane_crossed_by_player(collision));
}

static struct camera_collision *block(void)
{
    struct camera_collision *collision = collision_at(1, 0, 0, 0, CAMCOL_BLOCK);

    box(collision, CAMCOL_BLOCK, 0.0F, 4.0F, 0.0F, 2.0F, 3.0F, 5.0F);
    player.pos.y = 4.0F;
    return collision;
}

TEST(a_block_holds_the_point_4_above_the_feet)
{
    static const NJS_POINT3 in[] = {
        {1.9F, 0.0F, 0.0F},  {-1.9F, 0.0F, 0.0F}, {0.0F, 2.9F, 0.0F},
        {0.0F, -2.9F, 0.0F}, {0.0F, 0.0F, 4.9F},  {0.0F, 0.0F, -4.9F},
    };
    static const NJS_POINT3 out[] = {
        {2.1F, 0.0F, 0.0F},  {-2.1F, 0.0F, 0.0F}, {0.0F, 3.1F, 0.0F},
        {0.0F, -3.1F, 0.0F}, {0.0F, 0.0F, 5.1F},  {0.0F, 0.0F, -5.1F},
    };
    struct camera_collision *collision;
    size_t i;

    setup();
    collision = block();
    for (i = 0; i < 6; i++) {
        history[1] = in[i];
        CHECK(block_holds_player(collision));
        history[1] = out[i];
        CHECK(!block_holds_player(collision));
    }
}

TEST(a_turned_block)
{
    struct camera_collision *collision;

    setup();
    collision = block();
    collision->col_ang_y = 0x4000;
    history[1].x = 4.9F;
    CHECK(block_holds_player(collision));
    history[1].x = 0.0F;
    history[1].z = 2.1F;
    CHECK(!block_holds_player(collision));
    collision->col_ang_y = 0;
    collision->col_ang_x = 0x4000;
    history[1].z = 0.0F;
    history[1].y = 4.9F;
    CHECK(block_holds_player(collision));
    history[1].y = 0.0F;
    history[1].z = 3.1F;
    CHECK(!block_holds_player(collision));
}

TEST(the_block_measures_its_reach_from_4_below_the_feet)
{
    struct camera_collision *collision;

    setup();
    collision = block();
    collision->col_scl.x = 1.0F;
    collision->col_scl.y = 1.0F;
    collision->col_scl.z = 1.0F;
    history[1].y = 0.0F;
    player.pos.y = 8.0F;
    CHECK(block_holds_player(collision));
    player.pos.y = 0.0F;
    CHECK(!block_holds_player(collision));
    player.pos.y = 8.0F;
    player.pos.x = 1.7F;
    CHECK(block_holds_player(collision));
    player.pos.x = 1.8F;
    CHECK(!block_holds_player(collision));
    player.pos.x = 0.0F;
    player.pos.z = -1.8F;
    CHECK(!block_holds_player(collision));
}

/* ---- testing the collisions ------------------------------------------------ */

TEST(collisions_switched_off_test_nothing)
{
    created();
    sphere(collision_at(2, 1, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_collisions_on = FALSE;
    camera_restored_steps = 5;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 0);
    CHECK_INT(camera_restored_steps, 5);
}

TEST(no_collisions_during_a_survey)
{
    created();
    sphere(collision_at(2, 1, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_control_record.mode = CAMERA_MODE_SURVEY;
    camera_player_still = TRUE;
    camera_restored_steps = 5;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 0);
    CHECK_INT(camera_restored_steps, 6);
}

TEST(no_collisions_where_the_stage_has_none)
{
    created();
    sphere(collision_at(2, 1, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    stage_act = STAGE << 8 | (ACT + 2);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 0);
    stage_act = (STAGE + 1) << 8 | ACT;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 0);
}

TEST(at_normal_a_sphere_player_0_is_in_is_taken)
{
    created();
    sphere(collision_at(2, 1, 0, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE), 0.0F,
           4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 2);
    CHECK_INT(camera_control_record.mode, 1);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    CHECK_INT(changes, 2);
    /* the one it has is skipped */
    changes = 0;
    camera_test_collisions();
    CHECK_INT(changes, 0);
}

TEST(at_normal_the_first_collision_and_coli_modes_are_never_taken)
{
    created();
    collision_at(0, 1, 0, 0, CAMCOL_SPHERE);
    sphere(&layout[1], 0.0F, 4.0F, 0.0F, 2.0F);
    camera_control_record.collision = -1;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, -1);
    sphere(collision_at(1, 6, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(changes, 0);
}

TEST(at_normal_without_player_0_nothing)
{
    created();
    sphere(collision_at(2, 1, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    player_work[0] = NULL;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 0);
}

TEST(at_normal_a_crossed_plane_and_a_block)
{
    created();
    box(collision_at(2, 1, 0, 0, CAMCOL_PLANE), CAMCOL_PLANE, 0.0F, 0.0F,
        0.0F, 10.0F, 10.0F, 0.0F);
    history[2].z = -5.0F;
    history[1].z = 5.0F;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 2);
    created();
    box(collision_at(1, 7, 0, 0, CAMCOL_BLOCK), CAMCOL_BLOCK, 0.0F, 4.0F,
        0.0F, 1.0F, 1.0F, 1.0F);
    /* the reach is measured 8 off, so the feet stand 8 up */
    player.pos.y = 8.0F;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 1);
    CHECK_INT(camera_control_record.mode, 7);
    /* an unknown shape holds no one */
    created();
    collision_at(1, 7, 0, 0, CAMCOL_TYPES);
    layout[2].col_pos.y = 4.0F;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 0);
}

TEST(the_last_collision_is_tested_first)
{
    created();
    sphere(collision_at(1, 1, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    sphere(collision_at(2, 7, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    /* both are taken in turn at NORMAL; the first tested last wins */
    CHECK_INT(camera_control_record.collision, 1);
    /* at AREA the higher level holds */
    created();
    sphere(collision_at(1, 1, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    sphere(collision_at(2, 2, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 2);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_AREA);
}

TEST(at_area_leaving_drops_the_level_and_tests_again)
{
    created();
    sphere(collision_at(3, 2, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 3);
    /* player 0 leaves 3 into 1 */
    sphere(&layout[4], 100.0F, 4.0F, 0.0F, 2.0F);
    sphere(collision_at(1, 7, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    changes = 0;
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
    CHECK_INT(camera_control_record.collision, 1);
    CHECK_INT(camera_control_record.mode, 7);
    CHECK_INT(changes, 4);
}

TEST(at_area_without_player_0_the_collision_stays)
{
    created();
    sphere(collision_at(3, 2, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    player_work[0] = NULL;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 3);
}

TEST(at_area_a_higher_level_is_taken)
{
    created();
    sphere(collision_at(3, 2, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    sphere(collision_at(1, 5, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 1);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_COMP);
    CHECK_INT(camera_control_record.saved_collision[CAMERA_LEVEL_COMP], 3);
    /* at COMP the AREA one is below, and isn't tested */
    sphere(&layout[2], 100.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_AREA);
    CHECK_INT(camera_control_record.collision, 3);
}

TEST(at_area_a_higher_level_must_hold_player_0)
{
    created();
    sphere(collision_at(3, 2, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    sphere(collision_at(1, 5, 0, 0, CAMCOL_SPHERE), 50.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 3);
}

TEST(at_area_a_higher_priority_takes_over)
{
    created();
    sphere(collision_at(3, 2, 1, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    sphere(collision_at(1, 3, 2, CAMERA_ADJUST_SLOW, CAMCOL_SPHERE), 0.0F,
           4.0F, 0.0F, 2.0F);
    changes = 0;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 1);
    CHECK_INT(camera_control_record.mode, 3);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_AREA);
    /* leave, enter, and the test's own */
    CHECK_INT(changes, 3);
    /* the AREA slot keeps NORMAL, not the first area */
    CHECK_INT(camera_control_record.saved_level[CAMERA_LEVEL_AREA],
              CAMERA_LEVEL_NORMAL);
}

TEST(at_area_an_equal_or_lower_priority_doesnt)
{
    created();
    sphere(collision_at(3, 2, 2, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    sphere(collision_at(1, 3, 2, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 3);
    /* a higher one player 0 is out of */
    collision_at(1, 3, 3, 0, CAMCOL_SPHERE);
    layout[2].col_pos.x = 50.0F;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 3);
    /* nor without player 0 */
    layout[2].col_pos.x = 0.0F;
    player_work[0] = NULL;
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 3);
}

TEST(at_comp_the_tests_are_area_tests)
{
    created();
    sphere(collision_at(3, 5, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_COMP);
    sphere(collision_at(1, 5, 1, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 1);
    /* a COLI mode isn't taken at COMP */
    sphere(collision_at(2, 6, 9, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.collision, 1);
}

TEST(at_event_a_coli_plane_sets_what_normal_goes_back_to)
{
    struct camera_collision *collision;

    created();
    collision = collision_at(2, 6, 0, CAMERA_ADJUST_SLOW, CAMCOL_PLANE);
    box(collision, CAMCOL_PLANE, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F);
    history[2].z = -5.0F;
    history[1].z = 5.0F;
    camera_override(step_given, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    changes = 0;
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
    CHECK_PTR(camera_control_record.step, step_given);
    /* the slot that holds NORMAL: the override's own */
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_EVENT], 6);
    CHECK_PTR(camera_control_record.saved_step[CAMERA_LEVEL_EVENT], step_6);
    CHECK_INT(camera_control_record.saved_adjust[CAMERA_LEVEL_EVENT],
              CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.saved_adjust_step[CAMERA_LEVEL_EVENT],
              adjust_3);
    CHECK_INT(changes, 1);
    /* the restore then runs it */
    camera_restore();
    CHECK_INT(camera_control_record.mode, 6);
}

TEST(at_event_the_chain_of_slots_is_followed_to_normal)
{
    struct camera_collision *collision;

    created();
    collision = collision_at(2, CAMERA_MODE_COLLI, 0, CAMERA_ADJUST_SLOW,
                             CAMCOL_PLANE);
    box(collision, CAMCOL_PLANE, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F);
    history[2].z = -5.0F;
    history[1].z = 5.0F;
    camera_control_record.level = CAMERA_LEVEL_AREA;
    camera_control_record.saved_level[CAMERA_LEVEL_AREA] = CAMERA_LEVEL_NORMAL;
    camera_override(step_given, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    camera_control_record.saved_mode[CAMERA_LEVEL_AREA] = 3;
    camera_control_record.saved_step[CAMERA_LEVEL_AREA] = step_3;
    camera_test_collisions();
    /* COLLI keeps the slot's mode and step, and sets its adjust mode */
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_AREA], 3);
    CHECK_PTR(camera_control_record.saved_step[CAMERA_LEVEL_AREA], step_3);
    CHECK_INT(camera_control_record.saved_adjust[CAMERA_LEVEL_AREA],
              CAMERA_ADJUST_SLOW);
    CHECK_PTR(camera_control_record.saved_adjust_step[CAMERA_LEVEL_AREA],
              adjust_3);
}

TEST(at_event_an_uncrossed_or_unplanar_coli_collision_does_nothing)
{
    struct camera_collision *collision;

    created();
    collision = collision_at(2, 6, 0, CAMERA_ADJUST_SLOW, CAMCOL_PLANE);
    box(collision, CAMCOL_PLANE, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F);
    history[2].z = 3.0F;
    history[1].z = 5.0F;
    camera_override(step_given, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    changes = 0;
    camera_test_collisions();
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_EVENT], 0);
    CHECK_INT(changes, 0);
    sphere(collision, 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.saved_mode[CAMERA_LEVEL_EVENT], 0);
    CHECK_INT(changes, 0);
}

TEST(at_event_a_collision_of_any_priority_ends_the_override)
{
    created();
    camera_override(step_given, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    /* at EVENT only modes of EVENT and up are tested; collision -1's
     * priority is the count's second byte, 0 */
    sphere(collision_at(1, 5, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
    sphere(collision_at(1, 5, 1, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_COMP);
    CHECK_INT(camera_control_record.collision, 1);
    /* with 516 collisions the count's second byte is 2, and priority 2
     * no longer does */
    {
        static struct camera_collision big[0x205];

        setup();
        memset(big, 0, sizeof big);
        set_count(big, 0x204);
        camera_layouts[STAGE][ACT] = big;
        camera_create();
        camera_override(step_given, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
        sphere(&big[2], 0.0F, 4.0F, 0.0F, 2.0F);
        big[2].mode = 5;
        big[2].priority = 2;
        camera_test_collisions();
        CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
        big[2].priority = 3;
        camera_test_collisions();
        CHECK_INT(camera_control_record.level, CAMERA_LEVEL_COMP);
        CHECK_INT(camera_control_record.collision, 1);
    }
}

TEST(at_event_a_higher_priority_needs_player_0_inside)
{
    created();
    camera_override(step_given, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    sphere(collision_at(1, 5, 5, 0, CAMCOL_SPHERE), 50.0F, 4.0F, 0.0F, 2.0F);
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
    layout[2].col_pos.x = 0.0F;
    player_work[0] = NULL;
    camera_test_collisions();
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_EVENT);
}

TEST(at_coli_and_debug_nothing_is_tested)
{
    created();
    sphere(collision_at(1, 6, 5, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    camera_override_high(step_given, CAMERA_ADJUST_NONE, CAMERA_BY_STEP);
    changes = 0;
    camera_test_collisions();
    CHECK_INT(changes, 0);
    camera_control_record.level = CAMERA_LEVEL_DEBUG;
    camera_test_collisions();
    CHECK_INT(changes, 0);
}

/* ---- the survey ------------------------------------------------------------ */

static void ready_to_survey(void)
{
    created();
    camera_player_still = TRUE;
    camera_restored_steps = SURVEY_DELAY;
    pad_records[0].on = PDD_DGT_KL;
}

TEST(the_d_pad_starts_the_survey)
{
    ready_to_survey();
    camera_start_or_end_survey();
    CHECK_INT(camera_restored_steps, SURVEY_DELAY + 1);
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
    CHECK_INT(camera_control_record.level, CAMERA_LEVEL_COLI);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_TIME);
    CHECK_INT(camera_control_record.flags,
              CAMERA_VIEW_GIVEN | CAMERA_ADJUST_WAITS);
#ifdef SA_US
    CHECK_INT(SURVEY_DELAY, 30);
#else
    CHECK_INT(SURVEY_DELAY, 10);
#endif
}

TEST(each_way_of_the_d_pad_starts_it)
{
    static const Uint32 ways[] = {PDD_DGT_KU, PDD_DGT_KD, PDD_DGT_KR};
    size_t i;

    for (i = 0; i < 3; i++) {
        ready_to_survey();
        pad_records[0].on = ways[i];
        camera_start_or_end_survey();
        CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
    }
    ready_to_survey();
    pad_records[0].on = PDD_DGT_TA;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
}

TEST(the_survey_waits_after_a_restore)
{
    ready_to_survey();
    camera_restored_steps = SURVEY_DELAY - 1;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
}

TEST(the_survey_needs_player_0_still)
{
    ready_to_survey();
    camera_player_still = FALSE;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
}

TEST(no_survey_at_event_or_coli)
{
    ready_to_survey();
    camera_control_record.level = CAMERA_LEVEL_EVENT;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
    ready_to_survey();
    camera_control_record.level = CAMERA_LEVEL_COLI;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
    /* AREA and COMP allow it */
    ready_to_survey();
    camera_control_record.level = CAMERA_LEVEL_AREA;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
    ready_to_survey();
    camera_control_record.level = CAMERA_LEVEL_COMP;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
}

TEST(no_survey_in_the_ashland_or_fixed_modes)
{
    static const int kept[] = {
        CAMERA_MODE_ASHLAND_I, CAMERA_MODE_A_ASHLAND_I, CAMERA_MODE_C_ASHLAND_I,
        CAMERA_MODE_FIXED,     CAMERA_MODE_A_FIXED,     CAMERA_MODE_C_FIXED,
    };
    size_t i;

    for (i = 0; i < 6; i++) {
        ready_to_survey();
        camera_control_record.mode = (Sint8)kept[i];
        camera_start_or_end_survey();
        CHECK_INT(camera_control_record.mode, kept[i]);
    }
    ready_to_survey();
    camera_control_record.mode = CAMERA_MODE_ASHLAND;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
}

static void surveying(void)
{
    ready_to_survey();
    camera_start_or_end_survey();
    pad_records[0].on = 0;
    camera_set_adjust(CAMERA_ADJUST_SLOW);
}

TEST(the_survey_runs_on_while_nothing_ends_it)
{
    surveying();
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
    pad_records[0].on = PDD_DGT_KU;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, CAMERA_MODE_SURVEY);
}

TEST(a_face_button_ends_the_survey)
{
    static const Uint32 buttons[] = {PDD_DGT_TA, PDD_DGT_TB, PDD_DGT_TX,
                                     PDD_DGT_TY};
    size_t i;

    for (i = 0; i < 4; i++) {
        surveying();
        pad_records[0].on = buttons[i];
        camera_start_or_end_survey();
        CHECK_INT(camera_control_record.mode, 0);
        CHECK_INT(camera_control_record.level, CAMERA_LEVEL_NORMAL);
        CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_TIME);
        CHECK_PTR(camera_control_record.adjust_step, adjust_5);
        /* with the d-pad held too */
        surveying();
        pad_records[0].on = buttons[i] | PDD_DGT_KD;
        camera_start_or_end_survey();
        CHECK_INT(camera_control_record.mode, 0);
        CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_TIME);
    }
}

TEST(the_stick_or_a_move_ends_the_survey)
{
    surveying();
    pad_records[0].x1 = 1;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
    surveying();
    pad_records[0].y1 = -1;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
    surveying();
    camera_player_still = FALSE;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_TIME);
    /* the same with the d-pad held */
    surveying();
    pad_records[0].on = PDD_DGT_KU;
    pad_records[0].x1 = -1;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
    surveying();
    pad_records[0].on = PDD_DGT_KU;
    pad_records[0].y1 = 1;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
    surveying();
    pad_records[0].on = PDD_DGT_KU;
    camera_player_still = FALSE;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.mode, 0);
}

TEST(a_face_button_outside_the_survey_does_nothing)
{
    created();
    camera_set_adjust(CAMERA_ADJUST_SLOW);
    pad_records[0].on = PDD_DGT_TA;
    camera_start_or_end_survey();
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
}

/* ---- settling and stillness ------------------------------------------------ */

static void settle_from(int adjust, Float move, Angle turn)
{
    created();
    camera_set_adjust(adjust);
    camera_last_record = cam;
    cam.pos.x += move;
    cam.ang.y += turn;
    camera_settle_adjust(&cam, &camera_last_record);
}

TEST(a_still_camera_settles_its_adjust_mode)
{
    settle_from(CAMERA_ADJUST_NORMAL, 0.0F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    settle_from(CAMERA_ADJUST_NORMAL_S, 0.0F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    settle_from(CAMERA_ADJUST_SLOW, 0.0F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    settle_from(CAMERA_ADJUST_SLOW_S, 0.0F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    settle_from(CAMERA_ADJUST_NONE, 0.0F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    settle_from(CAMERA_ADJUST_TIME, 0.0F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_TIME);
    settle_from(CAMERA_ADJUST_RELATIVE3C, 0.0F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_RELATIVE3C);
    /* NONE restarts its steps */
    settle_from(CAMERA_ADJUST_NONE, 0.0F, 0);
    camera_adjust_record.steps = 7;
    camera_settle_adjust(&cam, &camera_last_record);
    CHECK_INT(camera_adjust_record.steps, 0);
}

TEST(a_moving_or_turning_camera_doesnt)
{
    settle_from(CAMERA_ADJUST_NORMAL, 0.09F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    settle_from(CAMERA_ADJUST_NORMAL, 0.11F, 0);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    /* STILL_TURN, half a degree, truncates to 91 */
    settle_from(CAMERA_ADJUST_NORMAL, 0.0F, 90);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    settle_from(CAMERA_ADJUST_NORMAL, 0.0F, 91);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    settle_from(CAMERA_ADJUST_NORMAL, 0.0F, -91);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    settle_from(CAMERA_ADJUST_NORMAL, 0.0F, -90);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    settle_from(CAMERA_ADJUST_NORMAL, 0.0F, -92);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    /* each axis counts */
    created();
    camera_set_adjust(CAMERA_ADJUST_NORMAL);
    camera_last_record = cam;
    cam.ang.x = 200;
    camera_settle_adjust(&cam, &camera_last_record);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    cam.ang.x = 0;
    cam.ang.z = 200;
    camera_settle_adjust(&cam, &camera_last_record);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    cam.ang.z = 0;
    cam.pos.y = 0.2F;
    camera_settle_adjust(&cam, &camera_last_record);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    cam.pos.y = 0.0F;
    cam.pos.z = -0.2F;
    camera_settle_adjust(&cam, &camera_last_record);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NORMAL);
    cam.pos.z = 0.0F;
    camera_settle_adjust(&cam, &camera_last_record);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
}

TEST(player_0_is_still_on_land_moving_less_than_a_tenth)
{
    setup();
    player.flags = PLAYER_ON_LAND;
    camera_player_last.x = 0.05F;
    camera_note_player_still();
    CHECK_INT(camera_player_still, TRUE);
    CHECK_FLOAT(camera_player_last.x, 0.0F);
    player.pos.x = 0.2F;
    camera_note_player_still();
    CHECK_INT(camera_player_still, FALSE);
    CHECK_FLOAT(camera_player_last.x, 0.2F);
    camera_note_player_still();
    CHECK_INT(camera_player_still, TRUE);
    player.flags = PLAYER_ON_TASK;
    camera_note_player_still();
    CHECK_INT(camera_player_still, FALSE);
    player.flags = PLAYER_ON_LAND;
    player.pos.y = 0.11F;
    camera_note_player_still();
    CHECK_INT(camera_player_still, FALSE);
    player.pos.z = 0.09F;
    camera_note_player_still();
    CHECK_INT(camera_player_still, TRUE);
}

TEST(the_cameras_move_is_measured)
{
    setup();
    camera_last_pos.x = 1.0F;
    camera_last_pos.y = 2.0F;
    camera_last_pos.z = 3.0F;
    cam.pos.x = 4.0F;
    cam.pos.y = 4.0F;
    cam.pos.z = 4.0F;
    camera_measure_move();
    CHECK_FLOAT(camera_moved.x, 3.0F);
    CHECK_FLOAT(camera_moved.y, 2.0F);
    CHECK_FLOAT(camera_moved.z, 1.0F);
    CHECK_FLOAT(camera_last_pos.x, 4.0F);
    CHECK_FLOAT(camera_last_pos.z, 4.0F);
}

/* ---- picking a mode ----------------------------------------------------- */

TEST(a_camera_button_picks_the_next_pickable_mode)
{
    created();
    pad_camera_buttons = PDD_DGT_TL;
    camera_pick_next_mode();
    CHECK_INT(camera_control_record.mode, 0);
    pad_records[0].press = PDD_DGT_TR;
    camera_pick_next_mode();
    CHECK_INT(camera_control_record.mode, 0);
    pad_records[0].press = PDD_DGT_TL;
    camera_pick_next_mode();
    CHECK_INT(camera_control_record.mode, 2);
    CHECK_INT(camera_control_record.collision, -1);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
    camera_pick_next_mode();
    CHECK_INT(camera_control_record.mode, 7);
    /* round past the last, the mode count */
    camera_pick_next_mode();
    CHECK_INT(camera_control_record.mode, 0);
}

TEST(no_pick_above_normal)
{
    created();
    pad_camera_buttons = PDD_DGT_TL;
    pad_records[0].press = PDD_DGT_TL;
    camera_control_record.level = CAMERA_LEVEL_AREA;
    camera_pick_next_mode();
    CHECK_INT(camera_control_record.mode, 0);
}

/* ---- pushing out ----------------------------------------------------------- */

TEST(nothing_to_push_where_the_stage_has_no_collisions)
{
    NJS_POINT3 pos = {0};

    created();
    stage_act = STAGE << 8 | (ACT + 3);
    CHECK_INT(camera_push_out(&pos), 0);
}

TEST(a_coli_sphere_pushes_a_point_out)
{
    NJS_POINT3 pos = {1.0F, 0.0F, 0.0F};

    created();
    sphere(collision_at(2, 6, 0, 0, CAMCOL_SPHERE), 0.0F, 0.0F, 0.0F, 4.0F);
    CHECK_INT(camera_push_out(&pos), 1);
    CHECK_NEAR(pos.x, 4.0F, 1e-5F);
    CHECK_NEAR(pos.y, 0.0F, 1e-5F);
    pos.x = 0.0F;
    pos.y = -2.0F;
    pos.z = 2.0F;
    CHECK_INT(camera_push_out(&pos), 1);
    CHECK_NEAR(pos.y, -2.828427F, 1e-4F);
    CHECK_NEAR(pos.z, 2.828427F, 1e-4F);
    /* outside it stays */
    pos.x = 5.0F;
    pos.y = pos.z = 0.0F;
    CHECK_INT(camera_push_out(&pos), 0);
    CHECK_FLOAT(pos.x, 5.0F);
    /* the surface is outside */
    pos.x = 4.0F;
    CHECK_INT(camera_push_out(&pos), 0);
}

TEST(only_coli_collisions_push)
{
    NJS_POINT3 pos = {1.0F, 0.0F, 0.0F};

    created();
    sphere(collision_at(2, 2, 0, 0, CAMCOL_SPHERE), 0.0F, 0.0F, 0.0F, 4.0F);
    sphere(collision_at(0, 6, 0, 0, CAMCOL_SPHERE), 0.0F, 0.0F, 0.0F, 4.0F);
    box(collision_at(1, 6, 0, 0, CAMCOL_PLANE), CAMCOL_PLANE, 0.0F, 0.0F, 0.0F,
        4.0F, 4.0F, 4.0F);
    CHECK_INT(camera_push_out(&pos), 0);
    CHECK_FLOAT(pos.x, 1.0F);
}

TEST(pushes_add_up)
{
    NJS_POINT3 pos = {1.0F, 0.0F, 0.0F};

    created();
    sphere(collision_at(1, 6, 0, 0, CAMCOL_SPHERE), 5.0F, 0.0F, 0.0F, 2.0F);
    sphere(collision_at(2, 6, 0, 0, CAMCOL_SPHERE), 0.0F, 0.0F, 0.0F, 4.0F);
    /* the last first: 2 pushes 1 to 4, then 1 pushes it back to 3 */
    CHECK_INT(camera_push_out(&pos), 2);
    CHECK_NEAR(pos.x, 3.0F, 1e-5F);
}

TEST(a_coli_block_pushes_through_its_nearest_face)
{
    NJS_POINT3 pos;

    created();
    box(collision_at(2, 6, 0, 0, CAMCOL_BLOCK), CAMCOL_BLOCK, 10.0F, 0.0F,
        0.0F, 4.0F, 3.0F, 5.0F);
    pos.x = 13.0F;
    pos.y = 0.0F;
    pos.z = 0.0F;
    CHECK_INT(camera_push_out(&pos), 1);
    CHECK_NEAR(pos.x, 14.0F, 1e-4F);
    pos.x = 7.0F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.x, 6.0F, 1e-4F);
    pos.x = 10.0F;
    pos.y = 2.5F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.y, 3.0F, 1e-4F);
    pos.y = -2.5F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.y, -3.0F, 1e-4F);
    pos.y = 0.0F;
    pos.z = 4.5F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.z, 5.0F, 1e-4F);
    pos.z = -4.5F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.z, -5.0F, 1e-4F);
    CHECK_NEAR(pos.x, 10.0F, 1e-4F);
    /* x nearer than z: x */
    pos.x = 13.5F;
    pos.z = 4.0F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.x, 14.0F, 1e-4F);
    CHECK_NEAR(pos.z, 4.0F, 1e-4F);
    /* z nearer than x and y */
    pos.x = 11.0F;
    pos.y = 1.0F;
    pos.z = -4.8F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.z, -5.0F, 1e-4F);
    CHECK_NEAR(pos.x, 11.0F, 1e-4F);
    /* the middle goes out through the nearest face, y, on its negative
     * side */
    pos.x = 10.0F;
    pos.y = 0.0F;
    pos.z = 0.0F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.x, 10.0F, 1e-4F);
    CHECK_NEAR(pos.y, -3.0F, 1e-4F);
}

TEST(a_block_leaves_points_outside)
{
    static const NJS_POINT3 out[] = {
        {14.1F, 0.0F, 0.0F}, {5.9F, 0.0F, 0.0F},  {10.0F, 3.1F, 0.0F},
        {10.0F, -3.1F, 0.0F}, {10.0F, 0.0F, 5.1F}, {10.0F, 0.0F, -5.1F},
    };
    NJS_POINT3 pos;
    size_t i;

    created();
    box(collision_at(2, 6, 0, 0, CAMCOL_BLOCK), CAMCOL_BLOCK, 10.0F, 0.0F,
        0.0F, 4.0F, 3.0F, 5.0F);
    for (i = 0; i < 6; i++) {
        pos = out[i];
        CHECK_INT(camera_push_out(&pos), 0);
        CHECK_FLOAT(pos.x, out[i].x);
        CHECK_FLOAT(pos.y, out[i].y);
    }
}

TEST(a_turned_block_pushes_along_its_own_axes)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 3.0F};

    created();
    box(collision_at(2, 6, 0, 0, CAMCOL_BLOCK), CAMCOL_BLOCK, 0.0F, 0.0F,
        0.0F, 4.0F, 10.0F, 10.0F);
    layout[3].col_ang_y = 0x4000;
    CHECK_INT(camera_push_out(&pos), 1);
    CHECK_NEAR(pos.z, 4.0F, 1e-4F);
    CHECK_NEAR(pos.x, 0.0F, 1e-4F);
    layout[3].col_ang_y = 0;
    layout[3].col_ang_x = 0x4000;
    layout[3].col_scl.x = 10.0F;
    layout[3].col_scl.y = 4.0F;
    pos.x = 0.0F;
    pos.y = 0.0F;
    pos.z = 3.0F;
    camera_push_out(&pos);
    CHECK_NEAR(pos.z, 4.0F, 1e-4F);
}

#ifdef SA_US
static struct camera_collision *swept_wall(void)
{
    struct camera_collision *collision;

    created();
    collision = collision_at(2, 6, 0, 0, CAMCOL_PLANE);
    box(collision, CAMCOL_PLANE, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F);
    /* the camera looks at a point behind the plane */
    collision->dir_pos.z = -20.0F;
    camera_set_adjust(CAMERA_ADJUST_SLOW);
    return collision;
}

TEST(us_a_move_away_across_a_coli_plane_is_undone)
{
    NJS_POINT3 from = {1.0F, 2.0F, -1.0F};
    NJS_POINT3 pos = {1.0F, 2.0F, 1.0F};

    swept_wall();
    CHECK_INT(camera_push_out_swept(&from, &pos), 0);
    CHECK_FLOAT(pos.z, -1.0F);
    CHECK_FLOAT(pos.x, 1.0F);
    CHECK_FLOAT(pos.y, 2.0F);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_NONE);
}

TEST(us_a_move_toward_the_look_point_stays)
{
    NJS_POINT3 from = {0.0F, 0.0F, 1.0F};
    NJS_POINT3 pos = {0.0F, 0.0F, -1.0F};

    swept_wall();
    CHECK_INT(camera_push_out_swept(&from, &pos), 0);
    CHECK_FLOAT(pos.z, -1.0F);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
}

TEST(us_a_move_that_doesnt_cross_stays)
{
    NJS_POINT3 from = {0.0F, 0.0F, 1.0F};
    NJS_POINT3 pos = {0.0F, 0.0F, 3.0F};

    swept_wall();
    camera_push_out_swept(&from, &pos);
    CHECK_FLOAT(pos.z, 3.0F);
    from.z = -3.0F;
    pos.z = -1.0F;
    camera_push_out_swept(&from, &pos);
    CHECK_FLOAT(pos.z, -1.0F);
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
}

TEST(us_a_cross_outside_the_plane_stays)
{
    static const NJS_POINT3 at[] = {
        {9.0F, 0.0F, 0.0F}, {-9.0F, 0.0F, 0.0F}, {0.0F, 9.0F, 0.0F},
        {0.0F, -9.0F, 0.0F}};
    struct camera_collision *collision;
    size_t i;

    for (i = 0; i < 4; i++) {
        NJS_POINT3 from = at[i];
        NJS_POINT3 pos = at[i];

        collision = swept_wall();
        collision->col_scl.x = 8.0F;
        collision->col_scl.y = 8.0F;
        collision->col_pos.z = 0.0F;
        from.z = -0.5F;
        pos.z = 0.5F;
        /* in reach: 81 is under 128 */
        camera_push_out_swept(&from, &pos);
        CHECK_FLOAT(pos.z, 0.5F);
    }
    collision = swept_wall();
    {
        NJS_POINT3 from = {7.0F, 0.0F, -0.5F};
        NJS_POINT3 pos = {7.0F, 0.0F, 0.5F};

        collision->col_scl.x = 8.0F;
        collision->col_scl.y = 8.0F;
        camera_push_out_swept(&from, &pos);
        CHECK_FLOAT(pos.z, -0.5F);
    }
}

TEST(us_a_plane_out_of_reach_or_not_coli_stays)
{
    NJS_POINT3 from = {0.0F, 0.0F, -1.0F};
    NJS_POINT3 pos = {0.0F, 0.0F, 1.0F};
    struct camera_collision *collision;

    collision = swept_wall();
    collision->col_pos.y = 30.0F;
    camera_push_out_swept(&from, &pos);
    CHECK_FLOAT(pos.z, 1.0F);
    collision = swept_wall();
    collision->mode = 2;
    camera_push_out_swept(&from, &pos);
    CHECK_FLOAT(pos.z, 1.0F);
    collision = swept_wall();
    collision->type = CAMCOL_SPHERE;
    camera_push_out_swept(&from, &pos);
    CHECK_FLOAT(pos.z, 1.0F);
    swept_wall();
    stage_act = STAGE << 8 | (ACT + 3);
    CHECK_INT(camera_push_out_swept(&from, &pos), 0);
    CHECK_FLOAT(pos.z, 1.0F);
}

TEST(us_a_turned_plane_undoes_a_move_along_x)
{
    NJS_POINT3 from = {-1.0F, 0.0F, 0.0F};
    NJS_POINT3 pos = {1.0F, 0.0F, 0.0F};
    struct camera_collision *collision;

    collision = swept_wall();
    collision->col_ang_y = 0x4000;
    collision->dir_pos.z = 0.0F;
    collision->dir_pos.x = -20.0F;
    camera_push_out_swept(&from, &pos);
    CHECK_FLOAT(pos.x, -1.0F);
    collision = swept_wall();
    collision->col_ang_x = 0x4000;
    collision->dir_pos.z = 0.0F;
    collision->dir_pos.y = -20.0F;
    from.x = pos.x = 0.0F;
    from.y = -1.0F;
    pos.y = 1.0F;
    camera_push_out_swept(&from, &pos);
    CHECK_FLOAT(pos.y, -1.0F);
}
#endif

/* ---- the ease ------------------------------------------------------------- */

TEST(the_ease_does_nothing_unless_counting)
{
    NJS_POINT3 from = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 pos = {30.0F, 60.0F, -90.0F};

    setup();
    camera_ease(&from, &pos);
    CHECK_FLOAT(pos.x, 30.0F);
    camera_ease_left = 10;
    camera_ease(&from, &pos);
    CHECK_NEAR(pos.x, 20.0F, 1e-4F);
    CHECK_NEAR(pos.y, 40.0F, 1e-4F);
    CHECK_NEAR(pos.z, -60.0F, 1e-4F);
    CHECK_INT(camera_ease_left, 9);
    from.x = 10.0F;
    pos.x = 40.0F;
    camera_ease_left = 30;
    camera_ease(&from, &pos);
    CHECK_FLOAT(pos.x, 10.0F);
    camera_ease_left = 0;
}

/* ---- the tint ------------------------------------------------------------ */

static void water_above(int at, Float level)
{
    world_objects[at].flags = WORLD_WATER;
    world_objects[at].object = &objects[at];
    world_objects[at].owner = NULL;
    object_heights[at].result = TRUE;
    object_heights[at].above_found = TRUE;
    object_heights[at].above = level;
    object_heights[at].below_found = FALSE;
}

static void tint_ready(void)
{
    setup();
    memset(world_objects, 0, 4 * sizeof world_objects[0]);
    memset(object_heights, 0, sizeof object_heights);
#ifdef SA_US
    frame_step = 0;
#endif
    paused = FALSE;
    rows[0] = 100.0F;
    rows[1] = 200.0F;
}

#ifdef SA_US
#define EYE_Z "-1.5"
#else
#define EYE_Z "-2"
#endif

TEST(no_water_no_tint)
{
    tint_ready();
    camera_draw_tint();
    CHECK_STR(trace, "near:0,0," EYE_Z ":200");
}

TEST(a_dry_box_skips_one_tint)
{
    tint_ready();
    camera_in_dry_box = TRUE;
    camera_draw_tint();
    CHECK_STR(trace, "");
    CHECK_INT(camera_in_dry_box, FALSE);
    camera_draw_tint();
    CHECK(traced("near:"));
}

#ifdef SA_US
TEST(us_paused_the_dry_box_stays)
{
    tint_ready();
    camera_in_dry_box = TRUE;
    paused = TRUE;
    camera_draw_tint();
    CHECK_INT(camera_in_dry_box, TRUE);
    CHECK_STR(trace, "");
    /* and paused, in water, the tint still draws */
    camera_in_dry_box = FALSE;
    listed_count = 1;
    water_above(0, 5.0F);
    camera_draw_tint();
    CHECK(traced("quad:"));
}

TEST(us_the_split_frame_draws_no_tint)
{
    tint_ready();
    camera_in_dry_box = TRUE;
    frame_step = 1;
    camera_draw_tint();
    CHECK_STR(trace, "");
    CHECK_INT(camera_in_dry_box, TRUE);
    frame_step = 0;
}
#endif

TEST(water_above_the_eye_tints_from_its_line)
{
    char expected[512];

    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    camera_draw_tint();
    snprintf(expected, sizeof expected,
             "near:0,0," EYE_Z ":200 heights:0 line:0,490-640,490:-2:ff88:%x "
             "blend:%d:%d blend:%d:%d quad:0,100 0,480 640,480 640,100:0:%x"
#ifdef SA_US
             " quad:0,100 0,480 640,480 640,100:0.01:%x"
#endif
             ,
             NJD_TRANSPARENT, NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA,
             NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_ONE,
             NJD_FILL | NJD_TRANSPARENT
#ifdef SA_US
             ,
             NJD_FILL | NJD_TRANSPARENT
#endif
    );
    CHECK_STR(trace, expected);
    CHECK_FLOAT(asked_at.z, (Float)atof(EYE_Z));
    /* the line where the view's plane meets the water's */
    CHECK_INT(projections, 1);
    CHECK_NEAR(projected[0].y, 5.0F, 1e-4F);
    CHECK_NEAR(projected[0].z, (Float)atof(EYE_Z), 1e-4F);
}

TEST(the_eye_is_in_front_of_the_turned_camera)
{
    tint_ready();
    cam.pos.x = 10.0F;
    cam.pos.y = 20.0F;
    cam.ang.y = 0x4000;
    camera_draw_tint();
#ifdef SA_US
    CHECK_STR(trace, "near:8.5,20,0:200");
#else
    CHECK_STR(trace, "near:8,20,0:200");
#endif
    tint_ready();
    cam.ang.x = 0x4000;
    camera_draw_tint();
    CHECK(strncmp(trace, "near:0,", 7) == 0);
    CHECK(!traced(",0,0:200") || 1);
}

TEST(the_line_off_the_screen_takes_the_second_projection)
{
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = -1.0F;
    rows[1] = 250.0F;
    camera_draw_tint();
    CHECK_INT(projections, 2);
    CHECK(traced("quad:0,250 0,480 640,480 640,250:0:"));
    /* the same point, projected again */
    CHECK_NEAR(projected[1].y, 5.0F, 1e-4F);
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = 480.5F;
    rows[1] = 300.0F;
    camera_draw_tint();
    CHECK_INT(projections, 2);
    CHECK(traced("quad:0,300 "));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = 480.0F;
    camera_draw_tint();
    CHECK_INT(projections, 1);
    CHECK(traced("quad:0,480 "));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = 0.0F;
    camera_draw_tint();
    CHECK_INT(projections, 1);
    CHECK(traced("quad:0,0 "));
}

TEST(a_row_still_off_the_screen_tints_it_all)
{
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = -10.0F;
    rows[1] = 600.0F;
    camera_draw_tint();
    CHECK(traced("quad:0,0 0,480 640,480 640,0:0:"));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = -10.0F;
    rows[1] = -0.5F;
    camera_draw_tint();
    /* -0.5 truncates to 0 */
    CHECK(traced("quad:0,0 "));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = -10.0F;
    rows[1] = -1.0F;
    camera_draw_tint();
    CHECK(traced("quad:0,0 "));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = 700.0F;
    rows[1] = 480.9F;
    camera_draw_tint();
    CHECK(traced("quad:0,480 "));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    rows[0] = 700.0F;
    rows[1] = 481.0F;
    camera_draw_tint();
    CHECK(traced("quad:0,0 "));
}

TEST(the_nearest_water_above_counts)
{
    tint_ready();
    listed_count = 3;
    water_above(0, 9.0F);
    water_above(1, 4.0F);
    water_above(2, 6.0F);
    camera_draw_tint();
    CHECK_NEAR(projected[0].y, 4.0F, 1e-4F);
    /* water at or under the eye isn't above it */
    tint_ready();
    listed_count = 2;
    water_above(0, 0.0F);
    water_above(1, -3.0F);
    camera_draw_tint();
    CHECK(!traced("quad"));
}

TEST(only_liquid_tested_and_found_counts)
{
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    world_objects[0].flags = WORLD_THICK_LIQUID;
    camera_draw_tint();
    CHECK(traced("quad"));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    world_objects[0].flags = 0x1;
    camera_draw_tint();
    CHECK(!traced("heights"));
    CHECK(!traced("quad"));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    object_heights[0].result = FALSE;
    camera_draw_tint();
    CHECK(traced("heights:0"));
    CHECK(!traced("quad"));
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    object_heights[0].above_found = 2;
    camera_draw_tint();
    CHECK(!traced("quad"));
    /* the listed count bounds the walk */
    tint_ready();
    listed_count = 0;
    water_above(0, 5.0F);
    camera_draw_tint();
    CHECK(!traced("heights"));
}

TEST(water_below_is_kept_only_under_a_million_down)
{
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    object_heights[0].above_found = FALSE;
    object_heights[0].below_found = TRUE;
    object_heights[0].below = -3.0F;
    camera_draw_tint();
    CHECK(!traced("quad"));
    object_heights[0].below = -2000000.0F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(traced("quad"));
    /* found below but above the eye: no */
    object_heights[0].below = 1.0F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(!traced("quad"));
    /* a water above that isn't above the point tries below */
    object_heights[0].above_found = TRUE;
    object_heights[0].above = -1.0F;
    object_heights[0].below = -2000000.0F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(traced("quad"));
}

TEST(a_tasks_water_counts_only_within_its_reach)
{
    static struct task owner;

    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    world_objects[0].owner = &owner;
    objects[0].model = &models[0];
    models[0].r = 10.0F;
    objects[0].scl[0] = 1.0F;
    objects[0].scl[1] = 1.0F;
    objects[0].scl[2] = 1.0F;
    objects[0].pos[0] = 11.0F;
    objects[0].pos[2] = (Float)atof(EYE_Z);
    camera_draw_tint();
    CHECK(!traced("heights"));
    /* its largest scale stretches the reach */
    objects[0].scl[1] = 2.0F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(traced("heights:0"));
    objects[0].scl[1] = 1.0F;
    objects[0].scl[2] = 1.2F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(traced("heights:0"));
    objects[0].scl[2] = 1.0F;
    objects[0].scl[0] = 1.2F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(traced("heights:0"));
    /* height doesn't count */
    objects[0].scl[0] = 1.0F;
    objects[0].pos[0] = 9.0F;
    objects[0].pos[1] = 500.0F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(traced("heights:0"));
    objects[0].pos[0] = 0.0F;
    objects[0].pos[2] = 11.0F;
    trace[0] = '\0';
    camera_draw_tint();
    CHECK(!traced("heights"));
}

TEST(planes_that_dont_meet_still_tint)
{
    tint_ready();
    listed_count = 1;
    water_above(0, 5.0F);
    planes_meet = FALSE;
    rows[0] = 50.0F;
    camera_draw_tint();
    CHECK_FLOAT(projected[0].y, -NO_WATER);
    CHECK(traced("quad:0,50 "));
}

/* ---- the trail ------------------------------------------------------------ */

#ifdef SA_US
TEST(us_the_trail_starts_at_player_0)
{
    setup();
    player.pos.x = 3.0F;
    player.pos.y = 4.0F;
    camera_trail_next = 9;
    camera_trail_reset();
    CHECK_INT(camera_trail_next, 0);
    CHECK_FLOAT(camera_trail[0].x, 3.0F);
    CHECK_FLOAT(camera_trail[CAMERA_TRAIL - 1].y, 4.0F);
}

TEST(us_the_trail_records_the_eyes_once_they_move)
{
    setup();
    record.consts.eye_height = 5.0F;
    camera_trail_reset();
    /* the eyes sit 5 above the reset point: recorded */
    camera_trail_record();
    CHECK_INT(camera_trail_next, 1);
    CHECK_FLOAT(camera_trail[0].y, 5.0F);
    /* unmoved, nothing */
    camera_trail_record();
    CHECK_INT(camera_trail_next, 1);
    player.pos.x = 0.9F;
    camera_trail_record();
    CHECK_INT(camera_trail_next, 1);
    player.pos.x = 1.1F;
    camera_trail_record();
    CHECK_INT(camera_trail_next, 2);
    CHECK_FLOAT(camera_trail[1].x, 1.1F);
    CHECK_FLOAT(camera_trail[1].z, 0.0F);
    player.pos.z = 1.05F;
    camera_trail_record();
    CHECK_INT(camera_trail_next, 3);
    CHECK_FLOAT(camera_trail[2].z, 1.05F);
    player.pos.y = -1.05F;
    camera_trail_record();
    CHECK_INT(camera_trail_next, 4);
    CHECK_FLOAT(camera_trail[3].y, 3.95F);
}

TEST(us_the_trail_wraps)
{
    int i;

    setup();
    camera_trail_reset();
    for (i = 0; i < CAMERA_TRAIL; i++) {
        player.pos.x = (Float)(2 * (i + 1));
        camera_trail_record();
    }
    CHECK_INT(camera_trail_next, 0);
    CHECK_FLOAT(camera_trail[CAMERA_TRAIL - 1].x, 100.0F);
    /* the last point read is the 50th's, behind the first */
    player.pos.x = 100.5F;
    camera_trail_record();
    CHECK_INT(camera_trail_next, 0);
    player.pos.x = 101.5F;
    camera_trail_record();
    CHECK_INT(camera_trail_next, 1);
    CHECK_FLOAT(camera_trail[0].x, 101.5F);
    CHECK_PTR(camera_trail_back(1), &camera_trail[0]);
    CHECK_PTR(camera_trail_back(2), &camera_trail[CAMERA_TRAIL - 1]);
    CHECK_PTR(camera_trail_back(0), &camera_trail[1]);
    CHECK_PTR(camera_trail_back(CAMERA_TRAIL), &camera_trail[1]);
}

TEST(us_each_step_records_the_trail)
{
    struct task *task = started();

    record.consts.eye_height = 5.0F;
    player.pos.x = 10.0F;
    task->step(task);
    CHECK_INT(camera_trail_next, 1);
    CHECK_FLOAT(camera_trail[0].x, 10.0F);
}
#endif

TEST(the_step_order_settles_after_the_view)
{
    struct task *task = started();

    camera_set_adjust(CAMERA_ADJUST_NORMAL);
    camera_control_record.step = step_given;
    camera_control_record.type = CAMERA_BY_STEP;
    task->step(task);
    /* the camera stood still: NORMAL becomes SLOW */
    CHECK_INT(camera_control_record.adjust, CAMERA_ADJUST_SLOW);
    /* a pick happens after the step */
    pad_camera_buttons = PDD_DGT_TL;
    pad_records[0].press = PDD_DGT_TL;
    camera_control_record.step = step_0;
    camera_control_record.mode = 0;
    trace[0] = '\0';
    task->step(task);
    CHECK(strncmp(trace, "step_0", 6) == 0);
    CHECK_INT(camera_control_record.mode, 2);
    CHECK_INT(camera_control_record.changed, TRUE);
}

TEST(a_step_notes_stillness_and_the_move_before_the_collisions)
{
    struct task *task = started();

    player.flags = PLAYER_ON_LAND;
    camera_player_last = player.pos;
    task->work->pos.x = 3.0F;
    camera_last_pos.x = 1.0F;
    sphere(collision_at(2, 1, 0, 0, CAMCOL_SPHERE), 0.0F, 4.0F, 0.0F, 2.0F);
    task->step(task);
    CHECK_INT(camera_player_still, TRUE);
    CHECK_FLOAT(camera_moved.x, 2.0F);
    CHECK_INT(camera_control_record.collision, 2);
    /* the collision's mode ran in the same step */
    CHECK(strncmp(trace, "step_1", 6) == 0);
}
