/* modules/stg04/tank.c: the tank's parts, the three hits that burst it, and
 * how its parts fly off */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg04/tank.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct task toucher;
static struct collision_work touch;
static Bool editing;
static int leave_in; /* the count of asks to the one that says to leave */
static int draws, trees, prints, removed, freed, orphaned, punches, flashes;
static int blasts, found, taken, lit;
static NJS_POINT3 at, side_at;

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leave_in > 0 && --leave_in == 0;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    if (task != NULL) {
        task->parent = parent;
        parent->child = task;
        task->work->pos = parent->work->pos;
    }
    return task;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    int first = made;

    for (; spec->step != NULL; spec++) {
        struct task *task = task_create(spec->create, 7, spec->step);

        task->parent = parent;
        task->work->pos = parent->work->pos;
        njAddVector(&task->work->pos, &spec->pos);
        task->work->ang.y = parent->work->ang.y + spec->ang.y;
        task->work->vars.l[0] = spec->var;
    }
    return &children[first].task;
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task &&
            children[i].task.step != task_destroy) {
            STEP_CHILD(i);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK(task != NULL);
    orphaned++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(object, MODEL(task->work)->object);
    removed++;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    freed++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    (void)model;
    at = placed(0.0F, 0.0F, 0.0F);
    side_at = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    at = placed(0.0F, 0.0F, 0.0F);
    trees++;
}

void draw_highlight_near(struct task_work *work, Sint16 characters)
{
    CHECK(work != NULL);
    CHECK_INT(characters, 1 << CHARACTER_KNUCKLES);
    lit++;
}

void njPrintC(Int loc, const char *text)
{
    if (text[0] == '*') {
        CHECK(loc == NJM_LOCATION(10, 5) || loc == NJM_LOCATION(10, 6) ||
              loc == NJM_LOCATION(10, 7));
    }
    prints++;
}

void hit_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_AT(*pos, (CHILD(0)->pos.x + hero.pos.x) * 0.5F,
             ((CHILD(0)->pos.y + hero.pos.y) * 0.5F) + 5.0F,
             (CHILD(0)->pos.z + hero.pos.z) * 0.5F);
    CHECK_FLOAT(scale, 1.0F);
    flashes++;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y + 5.0F);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    CHECK_FLOAT(scale, 1.0F);
    blasts++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_PUNCH);
    CHECK_INT(id + priority + volume, 0);
    punches++;
    return 0;
}

Bool knuckles_find_piece(int id, NJS_POINT3 *pos)
{
    CHECK_INT(id, 2);
    CHECK_PTR(pos, &CHILD(0)->pos);
    found++;
    return TRUE;
}

Bool knuckles_take_piece(int id, NJS_POINT3 *pos)
{
    CHECK_INT(id, 2);
    CHECK_PTR(pos, &CHILD(0)->pos);
    taken++;
    return TRUE;
}

static void begin(Float scale)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&touch, 0, sizeof touch);
    player_work[0] = &hero;
    PLAYER_VARS(&hero)->character = CHARACTER_KNUCKLES;
    toucher.work = &hero;
    touch.owner = &toucher;
    editing = FALSE;
    leave_in = 0;
    draws = trees = prints = removed = freed = orphaned = punches = 0;
    flashes = blasts = found = taken = lit = 0;
    task_create(TASK_WORK, 2, tank_step);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.z = 20.0F;
    CHILD(0)->ang.x = 0x55;
    CHILD(0)->ang.z = 2;
    CHILD(0)->scl.x = scale;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the last task made with step */
static int part(void (*step)(struct task *task))
{
    int i;

    for (i = made; i-- > 0;) {
        if (children[i].task.step == step) {
            return i;
        }
    }
    return -1;
}

static void hit(void)
{
    children[0].collision.hit = &touch;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    run(1);
    CHILD(0)->flags &= ~COLLISION_DAMAGED;
}

/* count hits, and the shake of each */
static void hit_times(int count)
{
    while (count-- > 0) {
        hit();
        run(9);
        if (CHILD(0)->mode == TANK_CRACK) {
            run(1);
        }
    }
}

/* ---- the three sizes ----------------------------------------------------- */

static const struct {
    Float scale;
    int state, shapes, parts;
    NJS_OBJECT *body, *top, *side;
    Float side_x;
    struct collision_shape *shape;
    struct task_spec *pieces;
} tanks[] = {{9.9F, TANK_A, 2, 3, &tank_a_body_object, &tank_a_top_object,
              &tank_a_side_object, 6.0F, &tank_shapes[0], tank_a_pieces},
             {10.0F, TANK_B, 2, 3, &tank_b_body_object, &tank_b_top_object,
              &tank_b_side_object, 9.0F, &tank_shapes[3], tank_b_pieces},
             {19.9F, TANK_B, 2, 3, &tank_b_body_object, &tank_b_top_object,
              &tank_b_side_object, 9.0F, &tank_shapes[3], tank_b_pieces},
             {20.0F, TANK_C, 3, 4, &tank_c_body_object, &tank_c_top_object,
              &tank_c_side_object, -7.0F, &tank_shapes[6], tank_c_pieces}};

TEST(its_scale_chooses_the_tank)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin(tanks[i].scale);
        run(1);
        CHECK_INT(CHILD(0)->tick, tanks[i].state);
        CHECK_INT(children[0].collision.count, tanks[i].shapes);
        CHECK_FLOAT(children[0].shapes[0].radius, tanks[i].shape->radius);
        CHECK_INT(made, 1 + tanks[i].parts);
        CHECK_INT(CHILD(0)->ang.x, 0);
        CHECK_INT(found, 1);
        CHECK_NEAR(CHILD(part(tank_side_step))->pos.x, 10.0F + tanks[i].side_x,
                   0.01F);
        CHECK_NEAR(CHILD(part(tank_side_step))->pos.y, 8.0F, 0.01F);
        run(1);
        CHECK_PTR(MODEL(CHILD(part(tank_body_step)))->object, tanks[i].body);
        CHECK_PTR(MODEL(CHILD(part(tank_top_step)))->object, tanks[i].top);
        CHECK_PTR(MODEL(CHILD(part(tank_side_step)))->object, tanks[i].side);
        CHECK_INT(part(tank_pipe_step) >= 0, i == 3);
        CHECK_INT(draws, 0);
        run(1);
        CHECK_INT(draws, tanks[i].parts);
        CHECK_INT(lit, tanks[i].parts);
        CHECK_INT(registered, 2);
    }
    CHECK_PTR(MODEL(CHILD(part(tank_pipe_step)))->object, &tank_c_pipe_object);
    CHECK_FLOAT(CHILD(part(tank_pipe_step))->scl.y, 0.8F);
}

TEST(its_side_turns_with_it)
{
    begin(5.0F);
    CHILD(0)->ang.y = 0x4000;
    run(1);
    CHECK_AT(CHILD(part(tank_side_step))->pos, 10.0F, 8.0F, 14.0F);
    CHECK_INT(CHILD(part(tank_side_step))->ang.y, 0x4000);
    run(2);
    STEP_CHILD(part(tank_side_step));
    CHECK_AT(at, 10.0F, 8.0F, 14.0F);
    CHECK_AT(side_at, 10.0F, 8.0F, 13.0F);
}

TEST(without_tasks_it_has_no_side)
{
    begin(5.0F);
    no_tasks = TRUE;
    run(1);
    CHECK_INT(made, 1);
    CHECK_INT(CHILD(0)->mode, TANK_STAND);
}

/* ---- the hits ------------------------------------------------------------ */

TEST(only_knuckles_shakes_it)
{
    begin(5.0F);
    run(2);
    PLAYER_VARS(&hero)->character = CHARACTER_SONIC;
    hit();
    CHECK_INT(CHILD(0)->mode, TANK_STAND);
    CHECK_INT(punches, 0);
    PLAYER_VARS(&hero)->character = CHARACTER_KNUCKLES;
    hit();
    CHECK_INT(CHILD(0)->mode, TANK_SHAKE);
    CHECK((CHILD(0)->tick & TANK_SHAKEN) != 0);
    CHECK_INT(punches, 1);
}

TEST(a_hit_shakes_it_for_eight_steps)
{
    static const Float shakes[] = {0.1F, 0.2F, 0.2F, 0.25F, 0.25F,
                                   0.2F, 0.2F, 0.1F, 0.0F};
    int i, body;

    begin(5.0F);
    run(2);
    hit();
    body = part(tank_body_step);
    for (i = 0; i < 9; i++) {
        CHECK_INT(CHILD(0)->mode, TANK_SHAKE);
        run(1);
        CHECK_NEAR(CHILD(0)->scl.x, 10.0F * shakes[i], 1e-4F);
        CHECK_NEAR(CHILD(0)->scl.z, 20.0F * shakes[i], 1e-4F);
        CHECK_INT(flashes, i + 1);
        if (i < 8) {
            CHECK_INT(CHILD(body)->mode, PART_SHAKE);
            STEP_CHILD(body);
            CHECK_AT(at, 10.0F * (1.0F + shakes[i]), 0.0F,
                     20.0F * (1.0F + shakes[i]));
            CHECK_NEAR(CHILD(body)->pos.x, 10.0F, 1e-4F);
        }
    }
    CHECK_INT(CHILD(0)->mode, TANK_CRACK);
    CHECK_INT(CHILD(0)->tick, TANK_A | TANK_CRACKED);
    CHECK_INT(CHILD(body)->mode, PART_STAND);
}

TEST(the_first_hit_cracks_its_lid)
{
    int i, j, top;

    for (i = 0; i < 4; i++) {
        begin(tanks[i].scale);
        run(2);
        top = part(tank_top_step);
        hit();
        CHECK_INT(killed, 0);
        run(9);
        CHECK_INT(killed, 1);
        CHECK(children[top].task.step == task_destroy);
        CHECK_INT(removed, 1);
        CHECK_INT(made, 1 + tanks[i].parts);
        run(1);
        CHECK_INT(CHILD(0)->mode, TANK_STAND);
        CHECK_INT(made, 5 + tanks[i].parts);
        for (j = 0; j < 4; j++) {
            struct task_work *piece = CHILD(1 + tanks[i].parts + j);

            CHECK(piece->vars.l[0] == tanks[i].pieces[j].var);
            CHECK_NEAR(piece->pos.y, tanks[i].pieces[j].pos.y, 1e-4F);
            CHECK_INT(piece->mode, PART_STAND);
        }
        draws = 0;
        run(1);
        CHECK_INT(draws, tanks[i].parts - 1 + 4);
    }
}

TEST(the_pieces_face_him_to_a_sixth)
{
    static const struct {
        int bearing, turn;
    } turns[] = {{0x0, 0},         {0x1500, 0},      {0x1600, 0x2aaa},
                 {0x3f00, 0x2aaa}, {0x4100, 0x5555}, {0x6a00, 0x5555},
                 {0x6b00, 0x8000}, {0x9500, 0x8000}, {0x9600, 0xaaaa},
                 {0xbf00, 0xaaaa}, {0xc100, 0xd555}, {0xea00, 0xd555},
                 {0xeb00, 0},      {0xff00, 0}};
    int i;

    for (i = 0; i < 28; i++) {
        int own = i < 14 ? 0 : 0x1000; /* the tank's own turn */
        int bearing = turns[i % 14].bearing + own;

        begin(5.0F);
        CHILD(0)->ang.y = own;
        run(1);
        CHILD(0)->mode = TANK_CRACK;
        hero.pos.x = 10.0F + (50.0F * njSin(bearing));
        hero.pos.z = 20.0F + (50.0F * njCos(bearing));
        run(1);
        CHECK_INT(CHILD(made - 1)->ang.y, own + turns[i % 14].turn);
        CHECK_INT(CHILD(0)->ang.y, own);
    }
}

TEST(the_third_hit_bursts_it)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin(tanks[i].scale);
        run(2);
        hit_times(2);
        CHECK_INT(CHILD(0)->mode, TANK_STAND);
        CHECK_INT(CHILD(0)->tick,
                  tanks[i].state | TANK_CRACKED | TANK_HIT_TWICE);
        CHECK_INT(blasts, 0);
        hit_times(1);
        CHECK_INT(CHILD(0)->mode, TANK_LEFT);
        CHECK((CHILD(0)->tick & TANK_BURST) != 0);
        CHECK_INT(blasts, 1);
        CHECK_INT(taken, 1);
        CHECK_INT(children[0].collision.count, 1);
        CHECK_FLOAT(children[0].shapes[0].center.y,
                    tanks[i].shape[tanks[i].shapes].center.y);
        found = 0;
        hit(); /* nothing more */
        CHECK_INT(found, 0);
        CHECK_INT(CHILD(0)->mode, TANK_LEFT);
        CHECK_INT(CHILD(part(tank_body_step))->mode, PART_LEFT);
    }
}

/* ---- the burst ----------------------------------------------------------- */

TEST(its_parts_fly_off)
{
    static void (*const kinds[])(struct task *task) = {
        tank_piece_step, tank_side_step, tank_pipe_step};
    int i;

    for (i = 0; i < 3; i++) {
        struct task_work *flying;
        int index;

        begin(20.0F);
        run(2);
        hit_times(2);
        index = part(kinds[i]);
        flying = CHILD(index);
        CHILD(0)->tick |= TANK_BURST;
        rolls[0] = 0.0F;
        rolls[1] = 0.5F;
        rolls[2] = 0.75F;
        roll = 0;
        flying->pos.x = flying->pos.y = flying->pos.z = 0.0F;
        flying->ang.y = 0;
        STEP_CHILD(index);
        CHECK_AT(flying->scl, -0.5F, 0.9F, 0.25F);
        CHECK_AT(flying->pos, 0.0F, 0.0F, 0.0F);
        STEP_CHILD(index);
        CHECK_AT(flying->pos, -0.5F, 0.84F, 0.25F);
        STEP_CHILD(index);
        CHECK_AT(flying->pos, -1.0F, 1.62F, 0.5F);
        CHECK_INT(flying->ang.x, 0xa00);
        CHECK_INT(flying->ang.y, 0xa00);
        CHECK_INT(flying->ang.z, 0xa00);
        leave_in = 2; /* its own ask, then the flight's */
        STEP_CHILD(index);
        CHECK_INT(flying->submode, 2);
        STEP_CHILD(index);
        draws = 0;
        STEP_CHILD(index);
        CHECK_INT(draws, 0);
    }
}

TEST(its_parts_end_without_a_draw_as_they_leave)
{
    static void (*const kinds[])(struct task *task) = {
        tank_piece_step, tank_side_step, tank_pipe_step};
    int i;

    begin(20.0F);
    run(2);
    hit_times(1);
    for (i = 0; i < 3; i++) {
        draws = 0;
        leave_in = 1;
        STEP_CHILD(part(kinds[i]));
        CHECK_INT(draws, 0);
        STEP_CHILD(part(kinds[i]));
        CHECK_INT(draws, 1);
    }
    leave_in = 1;
    draws = 0;
    run(1);
    CHECK_INT(draws, 0);
}

TEST(its_end_takes_its_parts)
{
    begin(5.0F);
    run(2);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(orphaned, 1);
    CHECK_INT(removed, 0); /* the tank has no object of its own */
    children[1].task.destructor(&children[1].task);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    editing = TRUE;
    children[1].task.destructor(&children[1].task);
    CHECK_INT(removed, 1);
    editing = FALSE;
    CHILD(1)->mode = PART_GONE;
    STEP_CHILD(1);
    CHECK_INT(orphaned, 2);
    CHECK_INT(removed, 2);
    CHILD(0)->mode = TANK_GONE;
    registered = draws = 0;
    run(1);
    CHECK_INT(registered + draws, 0);
}

/* ---- the editor ---------------------------------------------------------- */

TEST(the_editor_shows_the_size_it_would_be)
{
    static const int shown[] = {3, 3, 3, 4};
    int i;

    for (i = 0; i < 4; i++) {
        begin(tanks[i].scale);
        editing = TRUE;
        run(1);
        CHECK_INT(trees, shown[i]);
        CHECK_INT(prints, 4);
        CHECK_AT(at, 10.0F, 0.0F, 20.0F);
        CHECK_INT(made, 1);
        CHECK_INT(CHILD(0)->mode, TANK_INIT);
    }
}
