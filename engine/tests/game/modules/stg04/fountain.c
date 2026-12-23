/* modules/stg04/fountain.c: the jet's pulse, its throw, and the water that
 * sways with it */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg04/fountain.c"
/* the SDK's own again */
#undef Sint32

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define FOUNTAIN CHILD(0)
#define SPRAY(i) CHILD(1 + (i))
#define SPOUT CHILD(3)

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct fountain_extra extra;
static NJS_OBJECT top[2];
static NJS_MODEL models[3];
static Bool editing, leaves;
static int prints, removed, freed, orphaned, throws, water, untimed;
static int draws, trees;
static NJS_POINT3 thrown, drawn_at[4], drawn_side[4], tree_at, tree_corner;
static NJS_MODEL *drawn[4];
static NJS_OBJECT *last_tree;
static NJS_TEXLIST *texlist;
static Angle faced;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 1020100.0F);
    return leaves;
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

        task->work->ang.y += spec->ang.y;
        task->work->flags = spec->flags;
        task->work->vars.l[0] = spec->var;
    }
    return &children[first].task;
}

void task_step_children(struct task *task)
{
    int i;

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

void player_bounce(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    thrown.x = x;
    thrown.y = y;
    thrown.z = z;
    throws++;
}

void player_set_angles(Uint8 player, Angle x, Angle y, Angle z)
{
    CHECK_INT(player, 0);
    CHECK_INT(x, 0);
    CHECK_INT(z, 0);
    faced = y;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 106);
    CHECK_INT(id + priority + volume, 0);
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, 105);
    CHECK_INT(id, (int)(size_t)FOUNTAIN);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_FLOAT(x, FOUNTAIN->pos.x);
    CHECK_FLOAT(y, FOUNTAIN->pos.y);
    CHECK_FLOAT(z, FOUNTAIN->pos.z);
    CHECK_INT(updates, 30);
    water++;
    return 0;
}

void present_untimed(int begin)
{
    CHECK_INT(untimed, !begin);
    untimed = begin;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist = list;
    return 1;
}

void draw_model(NJS_MODEL *model)
{
    CHECK_INT(untimed, TRUE);
    drawn[draws % 4] = model;
    drawn_at[draws % 4] = placed(0.0F, 0.0F, 0.0F);
    drawn_side[draws % 4] = placed(1.0F, 1.0F, 0.0F);
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    tree_at = placed(0.0F, 0.0F, 0.0F);
    tree_corner = placed(1.0F, 1.0F, 0.0F);
    trees++;
}

void njPrintC(Int loc, const char *text)
{
    CHECK_INT(loc, NJM_LOCATION(20, 9 + prints));
    CHECK(text != NULL);
    prints++;
}

/* a fountain at 100, 200, 300, not yet stepped, player 0 far off, and every
 * roll in the middle, which sways nothing */
static void place(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&extra, 0, sizeof extra);
    player_work[0] = &hero;
    fountain_object.model = &models[0];
    fountain_object.child = &top[0];
    top[0].model = &models[1];
    top[0].sibling = &top[1];
    top[1].model = &models[2];
    top[0].pos[1] = 10.0F;
    top[1].pos[0] = 5.0F;
    editing = leaves = FALSE;
    prints = removed = freed = orphaned = throws = water = untimed = 0;
    draws = trees = 0;
    frame_step = 0;
    texlist = NULL;
    task_create(TASK_WORK, 2, fountain_step);
    children[0].task.extra = &extra;
    FOUNTAIN->pos.x = 100.0F;
    FOUNTAIN->pos.y = 200.0F;
    FOUNTAIN->pos.z = 300.0F;
}

/* running: every piece has had its first step */
static void begin(void)
{
    place();
    STEP_CHILD(0);
    STEP_CHILD(0);
}

/* ---- its life ------------------------------------------------------------ */

TEST(it_starts_with_two_sprays_and_a_spout)
{
    place();
    STEP_CHILD(0);
    CHECK_INT(FOUNTAIN->mode, FOUNTAIN_READY);
    CHECK_INT(made, 4);
    CHECK_FLOAT(FOUNTAIN->scl.x, 1.0F);
    CHECK_FLOAT(FOUNTAIN->scl.y, 0.4F);
    CHECK_FLOAT(FOUNTAIN->scl.z, 1.0F);
    CHECK_FLOAT(children[0].collision.radius, 5.0F);
    CHECK(children[0].collision.flags & COLLISION_TARGET);
    CHECK_INT(WATER_FRAME(FOUNTAIN), 1);
    CHECK_INT(registered, 0);
    STEP_CHILD(0);
    CHECK_INT(registered, 1);
    CHECK_INT(water, 1);
    CHECK_INT(SPRAY(0)->mode, SPRAY_RISE);
    CHECK_INT(SPRAY(1)->mode, SPRAY_SINK);
    CHECK_INT(SPRAY(1)->ang.y, 0x8000);
    CHECK_FLOAT(SPRAY(0)->scl.y, 0.75F);
    CHECK_PTR(MODEL(SPRAY(1))->object, &fountain_spray_object);
    CHECK_INT(SPOUT->mode, SPOUT_RUN);
    CHECK_FLOAT(SPOUT->scl.y, 1.0F);
}

TEST(it_and_its_pieces_end)
{
    int i;

    begin();
    children[0].task.destructor(&children[0].task);
    CHECK_INT(orphaned, 1);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    children[1].task.destructor(&children[1].task);
    children[3].task.destructor(&children[3].task);
    CHECK_INT(removed, 3);
    editing = TRUE;
    children[1].task.destructor(&children[1].task);
    CHECK_INT(removed, 3);
    editing = FALSE;
    for (i = 0; i < 4; i++) { /* a mode past their own */
        CHILD(i)->mode = 9;
        STEP_CHILD(i);
        CHECK_INT(removed, 4 + i);
    }
    begin();
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(water, 1);
}

TEST(the_editor_shows_its_models_and_its_speeds_label)
{
    int i;

    place();
    editing = TRUE;
    FOUNTAIN->ang.y = 0x4000;
    for (i = 1; i <= 5; i++) {
        prints = 0;
        STEP_CHILD(0);
        CHECK_INT(prints, 3);
        CHECK_INT(trees, 3 * i);
        CHECK_PTR(texlist, &fountain_texlists[i % 4]);
    }
    CHECK_AT(tree_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(tree_corner, 100.0F, 201.0F, 299.0F);
    CHECK_INT(FOUNTAIN->mode, FOUNTAIN_INIT);
}

/* ---- the throw ----------------------------------------------------------- */

TEST(it_aims_by_its_scale_and_its_turn)
{
    static const struct {
        NJS_POINT3 scl;
        struct angles ang;
        NJS_POINT3 speed;
    } cases[] = {{{0.0F, 0.0F, 0.0F}, {0, 0, 0}, {0.0F, 6.0F, -6.0F}},
                 {{0.0F, 0.0F, 0.0F}, {0, 0x4000, 0}, {-6.0F, 6.0F, 0.0F}},
                 {{2.0F, 0.0F, 0.0F}, {0, 0, 0}, {2.0F, 0.0F, 0.0F}},
                 {{0.0F, 3.0F, 0.0F}, {0x4000, 0, 0}, {0.0F, 0.0F, 3.0F}},
                 {{0.0F, 0.0F, 4.0F}, {0, 0, 0x4000}, {0.0F, 0.0F, 4.0F}},
                 {{1.0F, 2.0F, 3.0F}, {0, 0, 0x4000}, {-2.0F, 1.0F, 3.0F}},
                 /* y first, then x, then z */
                 {{0.0F, 0.0F, 1.0F}, {0, 0x4000, 0x4000}, {0.0F, 1.0F, 0.0F}},
                 {{1.0F, 0.0F, 0.0F}, {0x4000, 0x4000, 0}, {0.0F, 1.0F, 0.0F}}};
    int i;

    for (i = 0; i < 8; i++) {
        place();
        FOUNTAIN->scl = cases[i].scl;
        FOUNTAIN->ang = cases[i].ang;
        STEP_CHILD(0);
        CHECK_AT(*(NJS_POINT3 *)extra.throw_speed, cases[i].speed.x,
                 cases[i].speed.y, cases[i].speed.z);
    }
}

TEST(the_jet_throws_player_0_from_inside_it)
{
    static const struct {
        Float x, y, z;
        Bool in;
    } cases[] = {{0.0F, 1.0F, 0.0F, TRUE},    {15.0F, 1.0F, 0.0F, TRUE},
                 {9.0F, 1.0F, -12.0F, TRUE},  {15.1F, 1.0F, 0.0F, FALSE},
                 {11.0F, 1.0F, 11.0F, FALSE}, {0.0F, 0.0F, 0.0F, FALSE},
                 {0.0F, 39.9F, 0.0F, TRUE},   {0.0F, 40.1F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin();
        FOUNTAIN->ang.y = 0x1000;
        TASK_TIMER(FOUNTAIN) = 50;
        hero.pos.x = 100.0F + cases[i].x;
        hero.pos.y = 200.0F + cases[i].y;
        hero.pos.z = 300.0F + cases[i].z;
        STEP_CHILD(0);
        CHECK_INT(throws, cases[i].in);
        CHECK_INT(FOUNTAIN->mode,
                  cases[i].in ? FOUNTAIN_THROWN : FOUNTAIN_READY);
        CHECK_INT(TASK_TIMER(FOUNTAIN), cases[i].in ? 1 : 51);
        if (cases[i].in) {
            CHECK_AT(thrown, 0.0F, 6.0F, -6.0F);
            CHECK_INT(faced, 0x9000);
            CHECK_AT(hero.pos, 100.0F, cases[i].y < 20.0F ? 220.0F : 239.9F,
                     300.0F);
        }
    }
}

TEST(a_player_still_in_the_jet_is_thrown_again_and_raises_it)
{
    begin();
    hero.pos = FOUNTAIN->pos;
    hero.pos.y += 5.0F;
    STEP_CHILD(0);
    CHECK_INT(FOUNTAIN->submode, PULSE_LOW); /* not at the first throw */
    CHECK_INT(registered, 2);
    STEP_CHILD(0);
    CHECK_INT(throws, 2);
    CHECK_INT(registered, 2); /* a thrown player's jet can't be hit */
    CHECK_INT(water, 3);
    CHECK_INT(FOUNTAIN->submode, PULSE_RISE);
    CHECK_NEAR(FOUNTAIN->scl.y, 0.45F, 1e-6F);
    hero.pos.x += 16.0F;
    STEP_CHILD(0);
    CHECK_INT(throws, 2);
    CHECK_INT(FOUNTAIN->mode, FOUNTAIN_READY);
    STEP_CHILD(0);
    CHECK_INT(registered, 3);
}

/* ---- the water ----------------------------------------------------------- */

TEST(the_jet_pulses_between_its_two_heights)
{
    int i;

    begin(); /* one step into the wait */
    for (i = 1; i < 100; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(FOUNTAIN->submode, PULSE_LOW);
    CHECK_NEAR(FOUNTAIN->scl.y, 0.4F, 1e-5F);
    STEP_CHILD(0);
    CHECK_INT(FOUNTAIN->submode, PULSE_RISE);
    CHECK_INT(FOUNTAIN->timer, 0);
    for (i = 0; FOUNTAIN->submode == PULSE_RISE && i < 50; i++) {
        STEP_CHILD(0);
    }
    CHECK(i == 13 || i == 14); /* 12 rises to 1.0, by the sum's last bit */
    CHECK_INT(FOUNTAIN->submode, PULSE_HIGH);
    CHECK_NEAR(FOUNTAIN->scl.y, 1.0F, 0.0501F);
    STEP_CHILD(0);
    CHECK_NEAR(FOUNTAIN->scl.y, 1.0F, 1e-5F);
    for (i = 1; i < 100; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(FOUNTAIN->submode, PULSE_HIGH);
    STEP_CHILD(0);
    CHECK_INT(FOUNTAIN->submode, PULSE_FALL);
    for (i = 0; FOUNTAIN->submode == PULSE_FALL && i < 90; i++) {
        STEP_CHILD(0);
    }
    CHECK(i == 61 || i == 62);
    CHECK_INT(FOUNTAIN->submode, PULSE_LOW);
}

TEST(a_waver_stays_in_its_band)
{
    static const struct {
        int pulse;
        Float roll, from, to;
    } cases[] = {
        {PULSE_LOW, 0.9F, 0.45F, 0.454F},  {PULSE_LOW, 0.1F, 0.45F, 0.446F},
        {PULSE_LOW, 0.1F, 0.401F, 0.4F},   {PULSE_LOW, 0.9F, 0.499F, 0.5F},
        {PULSE_HIGH, 0.9F, 0.95F, 0.954F}, {PULSE_HIGH, 0.1F, 0.95F, 0.946F},
        {PULSE_HIGH, 0.1F, 0.901F, 0.9F},  {PULSE_HIGH, 0.9F, 0.999F, 1.0F},
        {PULSE_STILL, 0.9F, 0.5F, 1.0F}};
    int i;

    for (i = 0; i < 9; i++) {
        begin();
        roll_all(cases[i].roll);
        FOUNTAIN->submode = (Sint8)cases[i].pulse;
        FOUNTAIN->scl.y = cases[i].from;
        STEP_CHILD(0);
        CHECK_NEAR(FOUNTAIN->scl.y, cases[i].to, 1e-4F);
    }
}

TEST(the_water_sways_within_a_hundredth)
{
    int i;

    begin();
    roll_all(0.75F);
    STEP_CHILD(0);
    for (i = 0; i < 4; i++) {
        CHECK_NEAR(CHILD(i)->scl.x, 1.005F, 1e-4F);
        CHECK_NEAR(CHILD(i)->scl.z, 1.005F, 1e-4F);
    }
    STEP_CHILD(0);
    STEP_CHILD(0);
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(CHILD(i)->scl.x, 1.01F);
        CHECK_FLOAT(CHILD(i)->scl.z, 1.01F);
    }
    roll_all(0.0F);
    for (i = 0; i < 3; i++) {
        STEP_CHILD(0);
    }
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(CHILD(i)->scl.x, 0.99F);
        CHECK_FLOAT(CHILD(i)->scl.z, 0.99F);
    }
}

TEST(a_spray_swings_and_turns)
{
    begin();
    STEP_CHILD(0);
    CHECK_NEAR(SPRAY(0)->scl.y, 0.752F, 1e-5F);
    CHECK_NEAR(SPRAY(1)->scl.y, 0.748F, 1e-5F);
    CHECK_INT(SPRAY(0)->ang.y, 32);
    CHECK_INT(SPRAY(1)->ang.y, 0x8020);
    SPRAY(0)->scl.y = 0.85F;
    SPRAY(1)->scl.y = 0.65F;
    STEP_CHILD(0);
    CHECK_INT(SPRAY(0)->mode, SPRAY_SINK);
    CHECK_INT(SPRAY(1)->mode, SPRAY_RISE);
    CHECK_INT(SPRAY(0)->ang.y, 32); /* it rests a step at each end */
    CHECK_FLOAT(SPRAY(0)->scl.y, 0.85F);
    STEP_CHILD(0);
    CHECK_NEAR(SPRAY(0)->scl.y, 0.848F, 1e-5F);
    CHECK_INT(SPRAY(0)->ang.y, 64);
}

/* ---- its drawing --------------------------------------------------------- */

TEST(the_jet_stretches_and_its_top_keeps_its_height)
{
    begin();
    draws = 0;
    FOUNTAIN->scl.y = 0.5F;
    WATER_FRAME(FOUNTAIN) = 3;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 3);
    CHECK_INT(untimed, FALSE);
    CHECK_PTR(texlist, &fountain_texlists[3]);
    CHECK_PTR(MODEL(FOUNTAIN)->texlist, &fountain_texlists[3]);
    CHECK_PTR(drawn[0], &models[0]);
    CHECK_PTR(drawn[1], &models[1]);
    CHECK_PTR(drawn[2], &models[2]);
    CHECK_AT(drawn_at[0], 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side[0], 101.0F, 200.5F, 300.0F);
    CHECK_AT(drawn_at[1], 100.0F, 205.0F, 300.0F);
    CHECK_AT(drawn_side[1], 100.7F, 206.0F, 300.0F);
    CHECK_AT(drawn_at[2], 105.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side[2], 105.7F, 201.0F, 300.0F);
}

TEST(a_later_step_draws_the_jet_where_the_port_says)
{
    begin();
    draws = 0;
    WATER_FRAME(FOUNTAIN) = 2;
    MODEL(FOUNTAIN)->texlist = NULL;
    frame_step = 1;
    frame_later_draws = FALSE;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 0);
    frame_later_draws = TRUE;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 3);
    CHECK_PTR(texlist, &fountain_texlists[2]);
    CHECK_PTR(MODEL(FOUNTAIN)->texlist, NULL);
    frame_step = 2;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 3);
}

TEST(the_spout_and_sprays_draw_with_the_jets_water)
{
    begin();
    WATER_FRAME(FOUNTAIN) = 1;
    SPOUT->scl.y = 2.0F;
    SPOUT->ang.y = 0x4000; /* it doesn't turn */
    children[3].task.draw(&children[3].task);
    CHECK_PTR(texlist, &fountain_texlists[1]);
    CHECK_PTR(last_tree, &fountain_spout_object);
    CHECK_AT(tree_corner, 101.0F, 202.0F, 300.0F);
    SPRAY(1)->ang.y = 0x4000;
    children[2].task.draw(&children[2].task);
    CHECK_PTR(last_tree, &fountain_spray_object);
    CHECK_AT(tree_corner, 100.0F, 200.75F, 299.0F);
}
