/* modules/stg04/billboard.c: the poster board that Knuckles breaks in three
 * punches, and its lamps */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg04/billboard.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define BOARD CHILD(1)
#define LAMP(i) CHILD(2 + (i))

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct task toucher;
static struct collision_work touch;
static NJS_MODEL board_model, cracked_model, lamp_model;
static Bool editing, leaves;
static struct task *leaver;
static int draws, prints, removed, freed, orphaned, cracks, breaks, lit;
static int stage_sets;
static NJS_MODEL *drawn[8];
static NJS_POINT3 drawn_at[8], drawn_side[8];

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaves && (leaver == NULL || task == leaver);
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 250000.0F);
    return placement_try_leave(task);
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

    task->parent = parent;
    task->work->pos = parent->work->pos;
    task->work->ang = parent->work->ang;
    return task;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    int first = made;

    for (; spec->step != NULL; spec++) {
        struct task *task = task_create_child(spec->create, spec->step, parent);

        njAddVector(&task->work->pos, &spec->pos);
        task->work->vars.l[0] = spec->var;
    }
    return &children[first].task;
}

void task_step_children(struct task *task)
{
    int i;

    draws = 0;
    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task) {
            STEP_CHILD(i);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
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
    stage_sets++;
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    drawn[draws % 8] = model;
    drawn_at[draws % 8] = placed(0.0F, 0.0F, 0.0F);
    drawn_side[draws % 8] = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void draw_highlight_near(struct task_work *work, Sint16 characters)
{
    CHECK(work != NULL);
    CHECK_INT(characters, 1 << CHARACTER_KNUCKLES);
    lit++;
}

void njPrintC(Int loc, const char *text)
{
    (void)loc;
    CHECK(text != NULL);
    prints++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    if (se == 113) {
        cracks++;
    } else {
        CHECK_INT(se, 114);
        breaks++;
    }
    return 0;
}

/* a billboard placed at 100, 200, 300, with player 0 10 before it */
static void raise_board(Float scale)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&toucher, 0, sizeof toucher);
    memset(&touch, 0, sizeof touch);
    toucher.work = &hero;
    touch.owner = &toucher;
    PLAYER_VARS(&hero)->character = CHARACTER_KNUCKLES;
    player_work[0] = &hero;
    billboard_board_object.model = &board_model;
    billboard_cracked_object.model = &cracked_model;
    billboard_lamp_object.model = &lamp_model;
    editing = leaves = FALSE;
    leaver = NULL;
    edit_mode = 0;
    draws = prints = removed = freed = orphaned = cracks = breaks = lit = 0;
    stage_sets = 0;
    task_create(TASK_WORK, 2, billboard_step);
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = 200.0F;
    CHILD(0)->pos.z = 300.0F;
    CHILD(0)->ang.x = CHILD(0)->ang.z = 5;
    CHILD(0)->scl.x = scale;
    hero.pos.x = 100.0F;
    hero.pos.y = 200.0F;
    hero.pos.z = 308.5F; /* 10 from the board's 298.5 */
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* placed and settled: the pieces have had their first step */
static void begin(void)
{
    raise_board(0.0F);
    run(3);
}

/* a step in which something damages it */
static void punch(void)
{
    CHILD(0)->collision->hit = &touch;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    run(1);
    CHILD(0)->flags &= ~COLLISION_DAMAGED;
}

/* ---- its life ------------------------------------------------------------ */

TEST(it_stands_with_a_board_and_three_lamps)
{
    int i;

    raise_board(0.0F);
    run(1);
    CHECK_INT(CHILD(0)->mode, BILLBOARD_STAND);
    CHECK_AT(CHILD(0)->pos, 100.0F, 215.0F, 298.5F);
    CHECK_INT(CHILD(0)->ang.x, 0);
    CHECK_INT(CHILD(0)->ang.z, 0);
    CHECK_INT(children[0].collision.count, 1);
    CHECK_INT(made, 5);
    CHECK_INT(registered, 0);
    run(1);
    CHECK_INT(registered, 1);
    CHECK_INT(draws, 0); /* a piece's first step draws nothing */
    run(1);
    CHECK_INT(draws, 4);
    CHECK_PTR(drawn[0], &board_model);
    CHECK_AT(drawn_at[0], 100.0F, 215.0F, 298.5F);
    for (i = 0; i < 3; i++) {
        CHECK_PTR(drawn[1 + i], &lamp_model);
        CHECK_AT(drawn_at[1 + i], 80.0F + (20.0F * (Float)i), 231.5F, 303.5F);
    }
    CHECK_INT(lit, 4);
    CHECK_INT(stage_sets, 3); /* the lamps', by the stage's texlist */
    children[0].task.destructor(&children[0].task);
    CHECK_INT(orphaned, 1);
    CHECK_INT(removed, 0); /* it has no object */
    children[1].task.destructor(&children[1].task);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    editing = TRUE;
    children[1].task.destructor(&children[1].task);
    CHECK_INT(removed, 1);
}

TEST(its_scale_picks_the_poster)
{
    static const struct {
        Float scale;
        int poster;
    } cases[] = {{-5.0F, 0}, {9.9F, 0},  {10.0F, 1}, {19.9F, 1},
                 {20.0F, 2}, {30.0F, 3}, {40.0F, 4}, {900.0F, 4}};
    int i;

    for (i = 0; i < 8; i++) {
        raise_board(cases[i].scale);
        run(2);
        CHECK_PTR(MODEL(CHILD(0))->texlist,
                  &billboard_texlists[cases[i].poster]);
        CHECK_PTR(MODEL(BOARD)->texlist, &billboard_texlists[cases[i].poster]);
        CHECK_PTR(MODEL(LAMP(0))->texlist, NULL);
    }
}

TEST(the_editor_shows_the_board_and_its_posters)
{
    raise_board(25.0F);
    editing = TRUE;
    CHILD(0)->ang.y = 0x4000;
    run(2);
    CHECK_INT(prints, 10);
    CHECK_INT(draws, 2);
    CHECK_AT(drawn_at[1], 100.0F, 215.0F, 298.5F);
    CHECK_AT(drawn_side[1], 100.0F, 215.0F, 297.5F);
    CHECK_FLOAT(CHILD(0)->pos.y, 200.0F);
    CHECK_INT(made, 1);
}

TEST(it_and_its_pieces_leave)
{
    raise_board(0.0F);
    leaves = TRUE;
    run(1);
    CHECK_INT(CHILD(0)->mode, BILLBOARD_INIT);
    leaves = FALSE;
    run(3);
    leaves = TRUE;
    leaver = &children[1].task;
    run(1);
    CHECK_INT(draws, 3);
    leaver = &children[3].task;
    run(1);
    CHECK_INT(draws, 3);
}

TEST(a_mode_past_its_own_ends_its_pieces)
{
    begin();
    CHILD(0)->mode = BILLBOARD_GONE;
    run(1);
    CHECK_INT(orphaned, 1);
}

/* ---- the punches --------------------------------------------------------- */

TEST(only_knuckles_cracks_it)
{
    int who;

    for (who = 0; who < 8; who++) {
        begin();
        PLAYER_VARS(&hero)->character = (Sint8)who;
        punch();
        CHECK_INT(cracks, who == CHARACTER_KNUCKLES);
        CHECK_INT(CHILD(0)->mode, who == CHARACTER_KNUCKLES ? BILLBOARD_SHAKE
                                                            : BILLBOARD_STAND);
    }
    begin();
    edit_mode = 1;
    punch();
    CHECK_INT(cracks, 0);
    CHECK_INT(registered, 2); /* the steps before the editor's */
    CHECK_INT(draws, 4);
}

TEST(a_punch_shakes_the_pieces_for_eight_steps)
{
    static const Float shakes[9] = {0.1F, 0.2F, 0.2F, 0.25F, 0.25F,
                                    0.2F, 0.2F, 0.1F, 0.0F};
    int i;

    begin();
    hero.pos.x = 90.0F; /* 10 off along x too */
    punch();
    CHECK_INT(BOARD->mode, BOARD_CRACKED);
    CHECK_PTR(drawn[0], &cracked_model);
    for (i = 0; i < 9; i++) {
        run(1);
        CHECK_AT(drawn_at[0], 100.0F + (10.0F * shakes[i]), 215.0F,
                 298.5F - (10.0F * shakes[i]));
        CHECK_AT(drawn_at[1], 80.0F + (10.0F * shakes[i]), 231.5F,
                 303.5F - (10.0F * shakes[i]));
        CHECK_AT(BOARD->pos, 100.0F, 215.0F, 298.5F);
        CHECK_AT(LAMP(0)->pos, 80.0F, 231.5F, 303.5F);
    }
    CHECK_INT(CHILD(0)->mode, BILLBOARD_STAND);
    CHECK_INT(LAMP(0)->mode, LAMP_HANG);
    punch(); /* too soon: this step ends the shake */
    CHECK_INT(cracks, 1);
    CHECK(!(CHILD(0)->flags & BILLBOARD_SHAKEN));
    CHECK_INT(LAMP(0)->mode, LAMP_LOOSE);
    CHECK_INT(draws, 4);
}

/* the offset of a shake is what chose the poster until the shake's first
 * step sets it */
TEST(the_first_punch_throws_the_lamps_off_by_the_scale)
{
    raise_board(25.0F);
    run(3);
    CHILD(0)->scl.z = 3.0F;
    punch();
    CHECK_AT(drawn_at[0], 100.0F, 215.0F, 298.5F);
    CHECK_AT(drawn_at[1], 105.0F, 231.5F, 306.5F);
    run(1);
    CHECK_AT(drawn_at[1], 80.0F, 231.5F, 302.5F);
}

TEST(the_second_punch_drops_the_lamps)
{
    begin();
    punch();
    run(10);
    hero.pos.x = 90.0F;
    punch();
    CHECK_INT(cracks, 2);
    CHECK(CHILD(0)->flags & BILLBOARD_CRACKED_TWICE);
    CHECK_INT(LAMP(1)->mode, LAMP_FALL);
    CHECK_NEAR(VELOCITY(LAMP(1)).x, 1.25F, 1e-4F);
    CHECK_NEAR(VELOCITY(LAMP(1)).y, 0.5F, 1e-4F);
    CHECK_NEAR(VELOCITY(LAMP(1)).z, -0.625F, 1e-4F);
    CHECK_INT(LAMP(1)->ang.x, 0x8000);
    CHECK_INT(LAMP(1)->ang.y, 0x8000);
    CHECK_INT(LAMP(1)->ang.z, 0x8000);
    run(1);
    CHECK_AT(LAMP(1)->pos, 100.0F, 231.9F, 303.5F); /* straight up and down */
    CHECK_INT(LAMP(1)->ang.x, 0x8500);
    CHECK_INT(LAMP(1)->ang.y, 0x8500);
    CHECK_INT(LAMP(1)->ang.z, 0x8280);
    run(1);
    CHECK_AT(LAMP(1)->pos, 100.0F, 232.2F, 303.5F);
    CHECK_INT(BOARD->mode, BOARD_CRACKED);
}

TEST(the_third_punch_throws_the_board)
{
    int stood;

    begin();
    punch();
    run(10);
    punch();
    run(10);
    hero.pos.x = 90.0F;
    stood = registered;
    punch();
    CHECK_INT(cracks, 2);
    CHECK_INT(breaks, 1);
    CHECK_INT(CHILD(0)->mode, BILLBOARD_WRECKED);
    CHECK_INT(BOARD->mode, BOARD_FLY);
    CHECK_NEAR(VELOCITY(BOARD).x, 2.5F, 1e-4F);
    CHECK_NEAR(VELOCITY(BOARD).y, 1.8F, 1e-4F);
    CHECK_NEAR(VELOCITY(BOARD).z, -2.5F, 1e-4F);
    CHECK_INT(BOARD->ang.x, 0x8000);
    CHECK_INT(BOARD->ang.y, 0x8000);
    CHECK_INT(BOARD->ang.z, 0x8000);
    run(1);
    CHECK_AT(BOARD->pos, 102.5F, 216.7F, 296.0F);
    CHECK_INT(BOARD->ang.x, 0x9000);
    CHECK_INT(BOARD->ang.z, 0x8250);
    CHECK_INT(draws, 4);
    punch(); /* there's nothing left to hit */
    CHECK_INT(registered, stood + 1);
    CHECK_INT(breaks, 1);
}

TEST(a_piece_draws_turned_about_z_x_and_y)
{
    begin();
    BOARD->ang.x = 0;
    BOARD->ang.z = 0x4000;
    draws = 0;
    children[1].task.draw(&children[1].task);
    CHECK_AT(drawn_side[0], 100.0F, 216.0F, 298.5F);
    BOARD->ang.y = 0x4000; /* first, within the others */
    draws = 0;
    children[1].task.draw(&children[1].task);
    CHECK_AT(drawn_side[0], 100.0F, 215.0F, 297.5F);
    BOARD->ang.x = 0x4000;
    draws = 0;
    children[1].task.draw(&children[1].task);
    CHECK_AT(drawn_side[0], 99.0F, 215.0F, 298.5F);
}
