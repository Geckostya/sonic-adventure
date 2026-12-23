/* the tests both Hedgehog Hammer machines pass: Emerald Coast's, whose round
 * is a stage of its own, and the Egg Carrier's. a file defines OWN_TASK_KILL
 * and OWN_SOUND_AT, includes the game's file, then this. begin() sets a
 * machine up in mode MOLE_WAIT for Amy */
#ifndef TESTS_GAME_STG00_MOLE_CASES_H
#define TESTS_GAME_STG00_MOLE_CASES_H

#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

static NJS_MATRIX stack[16];
static struct child *machine;
static struct task *mole;
static struct task_work *body;
static struct mole_game the_game;
static int freed, character, pauses, machine_draws, quads;
static Bool editing, in_view;
static char drawn[4096]; /* the board's letters */
static NJS_COLOR panel_seen[4];
static Float panel_width;
static NJS_POINT3 letter_at;
static struct {
    NJS_OBJECT *object;
    Float frame;
    NJS_POINT3 at;
} target_draws[MOLE_TARGETS];
static int targets_drawn;
static int scroll_letters;
static struct {
    Float x, sx;
    int u1, u2, texid;
} scrolled[32];
static NJS_MOTION sixty = {NULL, 60, 0, 0};

#define CHECK_DRAWN(expected)                                                  \
    do {                                                                       \
        CHECK_STR(drawn, expected);                                            \
        drawn[0] = 0;                                                          \
    } while (0)

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    (void)x;
    (void)y;
    (void)z;
    say("sound %d;", se);
    return 0;
}

int get_character(void)
{
    return character;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, mole);
    return editing;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, mole);
    say("gone;");
}

/* the heap's memory is never clean */
void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof the_game);
    memset(&the_game, 0xaa, sizeof the_game);
    return &the_game;
}

void heap_free(void *block)
{
    CHECK_PTR(block, &the_game);
    freed++;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 1, step);

    CHECK_PTR(parent, mole);
    task->parent = parent;
    return task;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, body->pos.x);
    CHECK_FLOAT(y, body->pos.y);
    CHECK_FLOAT(z, body->pos.z);
    CHECK_FLOAT(radius, 100.0F);
    return in_view;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &mole_machine_object);
    machine_draws++;
    targets_drawn = 0;
}

void njEasyDrawShapeMotion(NJS_OBJECT *object, NJS_MOTION *motion,
                           NJS_MOTION *shape, Float frame)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK(targets_drawn < MOLE_TARGETS);
    CHECK_PTR(motion, &sixty);
    CHECK(shape != NULL);
    target_draws[targets_drawn].object = object;
    target_draws[targets_drawn].frame = frame;
    njCalcPoint(NULL, &origin, &target_draws[targets_drawn].at);
    targets_drawn++;
}

/* a line's letter as "line place:letter;". the text tables' stubs hold one
 * letter each, their number, and begin() puts line i at x 1000 i, a place 10
 * wide. a scrolled letter goes to scrolled */
void njDrawSprite3D(NJS_SPRITE *sprite, Int glyph, Uint32 attr)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    size_t length = strlen(drawn);

    CHECK_INT(attr, NJD_SPRITE_ALPHA);
    CHECK_PTR(sprite->tlist, &mole_texlist);
    njCalcPoint(NULL, &origin, &letter_at);
    if (sprite->tanim == mole_font) {
        int line = (int)sprite->p.x / 1000;

        CHECK_FLOAT(sprite->sx, 1.0F + line);
        CHECK_FLOAT(sprite->sy, 2.0F + line);
        CHECK_FLOAT(sprite->p.y, ((int)sprite->p.x % 1000) / 10 * 3.0F);
        snprintf(drawn + length, sizeof drawn - length,
                 glyph < 0 ? "%d %d:t%d;" : "%d %d:%d;", line,
                 ((int)sprite->p.x % 1000) / 10,
                 glyph < 0 ? glyph + 'A' - 10 : glyph);
        return;
    }
    CHECK_INT(glyph, 0);
    CHECK(scroll_letters < 32);
    CHECK_FLOAT(sprite->sy, 2.0F);
    scrolled[scroll_letters].x = sprite->p.x;
    scrolled[scroll_letters].sx = sprite->sx;
    scrolled[scroll_letters].u1 = mole_scroll_texanim.u1;
    scrolled[scroll_letters].u2 = mole_scroll_texanim.u2;
    scrolled[scroll_letters].texid = mole_scroll_texanim.texid;
    scroll_letters++;
}

void njDrawPolygon3D(NJS_POINT3COL *panel, Int count, Uint32 attr)
{
    CHECK_PTR(panel, &mole_panel);
    CHECK_INT(count, 4);
    CHECK_INT(attr, NJD_FILL | NJD_TRANSPARENT);
    memcpy(panel_seen, mole_panel_colors, sizeof panel_seen);
    panel_width = mole_panel_points[0].x;
    CHECK_FLOAT(mole_panel_points[1].x, panel_width);
    CHECK_FLOAT(mole_panel_points[2].x, -panel_width);
    CHECK_FLOAT(mole_panel_points[3].x, -panel_width);
    quads++;
}

/* the way along the stops, there and back. the last stop holds */
Float path_axis_position(const Float *stops, Float distance)
{
    while (stops[1] >= 0.0F) {
        Float length = njAbs(stops[1] - stops[0]);

        if (distance < length) {
            return stops[0] + (stops[1] > stops[0] ? distance : -distance);
        }
        distance -= length;
        stops++;
    }
    return stops[0];
}

Bool spheres_overlap(NJS_POINT3 *a, NJS_POINT3 *b, Float a_radius,
                     Float b_radius)
{
    Float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    Float reach = a_radius + b_radius;

    return (x * x) + (y * y) + (z * z) < reach * reach;
}

void enemy_break(struct task_work *work, NJS_MODEL **models,
                 NJS_TEXLIST *texlist)
{
    int count = 0;

    CHECK_PTR(work, body);
    CHECK_PTR(texlist, &mole_texlist);
    while (models[count] != NULL) {
        count++;
    }
    say("break %d %g %g %g;", count, work->pos.x, work->pos.y, work->pos.z);
}

void explosion_create(struct task_work *work, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    say("blast %g %g %g;", work->pos.x, work->pos.y, work->pos.z);
}

void flame_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->y, 1.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    say("flame %g;", pos->y);
}

/* ---- the setting --------------------------------------------------------- */

/* a machine at the middle, not yet stepped */
static void begin_new(void)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    character = CHARACTER_AMY;
    editing = FALSE;
    in_view = TRUE;
    freed = pauses = machine_draws = quads = targets_drawn = 0;
    scroll_letters = 0;
    drawn[0] = 0;
    pad_records[0].press = 0;
    mole_best = MOLE_EGGMAN_BEST;
    mole_shown = SCREEN_BEST;
    memset(mole_panel_colors, 0, sizeof mole_panel_colors);
    mole_panel_points[0].x = 24.0F;
    memset(&saves[save_slot].mole_scores, 0,
           sizeof saves[save_slot].mole_scores);
    memset(mole_hits, 0, MOLE_KINDS * sizeof mole_hits[0]);
    mole_eggman_motion = mole_100_motion = mole_500_motion = sixty;
    for (i = 0; i < MOLE_LINES; i++) {
        mole_texts[i].x = 1000.0F * i;
        mole_texts[i].y = 0.0F;
        mole_texts[i].sx = 1.0F + i;
        mole_texts[i].sy = 2.0F + i;
        mole_texts[i].dx = 10.0F;
        mole_texts[i].dy = 3.0F;
    }
    for (i = 0; i < FONT_LETTERS; i++) {
        mole_font[i].texid = (Sint16)(100 + i);
    }
    for (i = 0; i < MOLE_KINDS; i++) {
        mole_looks[i].motion = &sixty;
    }
    mole = task_create(TASK_WORK, 1, mole_step);
    machine = (struct child *)mole;
    body = mole->work;
    mole->extra = &machine->record; /* the pointer to its game */
}

static void begin(void)
{
    begin_new();
    mole->step(mole);
    game->text_wait = 0;
    fight_log[0] = 0;
}

/* one in a round, every target out of play in its hole */
static void begin_round(void)
{
    int i;

    begin();
    body->mode = MOLE_PLAY;
    game->time_left = 1000;
    mole_reset_hits();
    for (i = 0; i < MOLE_TARGETS; i++) {
        game->targets[i].mode = -1;
        game->targets[i].height = TARGET_HIDDEN;
    }
}

/* ---- setting up ------------------------------------------------------------ */

TEST(the_first_step_makes_amys_eight_targets)
{
    int i;

    begin_new();
    body->pos.x = 5.0F;
    body->pos.y = 6.0F;
    body->pos.z = 7.0F;
    body->ang.x = 1;
    body->ang.y = 2;
    body->ang.z = 3;
    saves[save_slot].mole_scores.score[0] = 2500;
    mole->step(mole);
    CHECK_INT(body->mode, MOLE_WAIT);
    CHECK_INT(made, 1 + (2 * MOLE_TARGETS));
    CHECK_FLOAT(game->pos.x, 5.0F);
    CHECK_FLOAT(game->pos.y, 46.0F);
    CHECK_FLOAT(game->pos.z, 7.0F);
    CHECK_INT(game->ang.x, 1);
    CHECK_INT(game->ang.y, 2);
    CHECK_INT(game->ang.z, 3);
    CHECK_INT(game->score, 0);
    CHECK_INT(game->message, MESSAGE_NONE);
    CHECK_INT(mole_best, 2500);
    CHECK_FLOAT(body->collision->shapes[0].radius, MOLE_RADIUS);
    for (i = 0; i < MOLE_TARGETS; i++) {
        struct task *solid = game->targets[i].solid;
        struct task *sensor = game->targets[i].sensor;

        CHECK_FLOAT(game->targets[i].height, TARGET_HIDDEN);
        CHECK_INT(solid->work->collision->kind, COLLISION_OBJECT);
        CHECK_INT(sensor->work->collision->kind, COLLISION_ITEM);
        CHECK(sensor->work->collision->shapes[0].flags & SHAPE_HURTABLE);
        solid->step(solid);
    }
}

TEST(for_anyone_else_it_makes_none_and_waits_for_ever)
{
    begin_new();
    character = CHARACTER_SONIC;
    saves[save_slot].mole_scores.score[0] = 1999;
    mole->step(mole);
    CHECK_INT(made, 1);
    CHECK_INT(mole_best, MOLE_EGGMAN_BEST);
    pad_records[0].press = PDD_DGT_TA;
    hero.pos.x = 0.0F;
    mole->step(mole);
    CHECK_INT(body->mode, MOLE_WAIT);
    CHECK_INT(registered, 1);
}

TEST(the_machine_frees_its_game_once)
{
    begin();
    CHECK_PTR(mole->destructor, mole_destroy);
    mole->destructor(mole);
    CHECK_INT(freed, 1);
    CHECK_PTR(EXTRA(mole)->game, NULL);
    mole->destructor(mole);
    CHECK_INT(freed, 1);
}

TEST(in_the_set_editor_it_only_draws)
{
    begin_new();
    editing = TRUE;
    mole->step(mole);
    CHECK_INT(made, 1);
    CHECK_INT(machine_draws, 1);
    CHECK_INT(game->message, MESSAGE_NONE);
    CHECK_FLOAT(game->pos.y, 40.0F);
    body->pos.y = 9.0F;
    mole->step(mole);
    CHECK_INT(machine_draws, 2);
    CHECK_FLOAT(game->pos.y, 40.0F);
}

TEST(a_still_machine_draws_and_one_done_goes)
{
    begin();
    body->mode = MOLE_STILL;
    mole->step(mole);
    CHECK_INT(machine_draws, 1);
    CHECK_INT(registered, 0);
    CHECK_LOG("");
    body->mode = MOLE_GONE;
    mole->step(mole);
    CHECK_LOG("gone;");
    CHECK_INT(machine_draws, 1);
}

/* ---- a round ---------------------------------------------------------------- */

TEST(amy_starts_a_round_with_a_at_the_machine)
{
    int i;

    begin();
    mole->step(mole);
    CHECK_INT(body->mode, MOLE_WAIT);
    hero.pos.x = 45.5F; /* the sum of the radii: they only touch */
    pad_records[0].press = PDD_DGT_TA;
    mole->step(mole);
    CHECK_INT(body->mode, MOLE_WAIT);
    hero.pos.x = 45.4F;
    pad_records[0].press = PDD_DGT_TB;
    mole->step(mole);
    CHECK_INT(body->mode, MOLE_WAIT);
    pad_records[0].press = PDD_DGT_TA;
    game->score = 77;
    game->targets[3].mode = TARGET_UP;
    mole->step(mole);
    CHECK_INT(body->mode, MOLE_READY);
    CHECK_INT(game->score, 0);
    CHECK_INT(game->time_left, 2000);
    CHECK_INT(game->targets[3].mode, TARGET_NEW);
    fight_log[0] = 0;
    mole_hits[KIND_100].count = 5;
    for (i = 0; i < MOLE_READY_STEPS; i++) {
        mole->step(mole);
        CHECK_INT(body->mode, MOLE_READY);
    }
    mole->step(mole);
    CHECK_INT(body->mode, MOLE_PLAY);
    CHECK_LOG("sound 23f;");
    CHECK_INT(mole_hits[KIND_100].count, 0);
    CHECK_INT(mole_hits[KIND_500].points, 500);
    CHECK_INT(mole_hits[KIND_100].points, 100);
    CHECK_INT(mole_hits[KIND_EGGMAN].points, -200);
}

TEST(a_new_target_picks_its_kind_and_wait_and_costs_a_step)
{
    static const struct {
        Float wait_roll, kind_roll;
        int wait, kind, points;
    } cases[] = {{0.0F, 0.0F, 60, KIND_500, 500},
                 {0.5F, 0.34F, 360, KIND_100, 100},
                 {0.99F, 0.99F, 653, KIND_EGGMAN, -200}};
    int i;

    for (i = 0; i < 3; i++) {
        struct mole_target *target;

        begin_round();
        target = &game->targets[2];
        target->mode = TARGET_NEW;
        target->height = 3.0F;
        target->frame = target->distance = 9.0F;
        rolls[0] = cases[i].wait_roll;
        rolls[1] = cases[i].kind_roll;
        roll = 0;
        mole_play(mole, body);
        CHECK_INT(game->time_left, 998);
        CHECK_INT(target->mode, TARGET_WAIT);
        CHECK_INT(target->wait, cases[i].wait);
        CHECK_INT(target->kind, cases[i].kind);
        CHECK_INT(target->points, cases[i].points);
        CHECK_FLOAT(target->height, TARGET_HIDDEN);
        CHECK_FLOAT(target->frame, 0.0F);
        CHECK_FLOAT(target->distance, 0.0F);
    }
}

TEST(a_waiting_target_rises_with_its_kinds_sound_while_time_is_left)
{
    int kind;

    for (kind = 0; kind < MOLE_KINDS; kind++) {
        struct mole_target *target;

        begin_round();
        target = &game->targets[0];
        target->mode = TARGET_WAIT;
        target->kind = (Sint8)kind;
        target->wait = 2;
        mole_play(mole, body);
        CHECK_INT(target->mode, TARGET_WAIT);
        mole_play(mole, body);
        CHECK_INT(target->mode, TARGET_RISE);
        CHECK_NEAR(target->speed, 1.25F, 1e-3F);
        CHECK_LOG(kind == KIND_500 ? "sound 23d;" : "sound 23c;");
        target->mode = TARGET_WAIT;
        target->wait = 1;
        game->time_left = 1; /* no time after this step */
        mole_play(mole, body);
        CHECK_INT(target->mode, TARGET_WAIT);
        CHECK_INT(target->wait, 1);
    }
}

TEST(a_target_rises_to_the_top_bobs_and_sinks_away)
{
    struct mole_target *target;
    int i;

    begin_round();
    target = &game->targets[7];
    target->mode = TARGET_RISE;
    target->speed = 2.0F;
    mole_play(mole, body);
    CHECK_FLOAT(target->height, -2.0F);
    CHECK_FLOAT(target->frame, 1.0F);
    CHECK_FLOAT(target->distance, 3.0F);
    mole_play(mole, body);
    CHECK_FLOAT(target->frame, 4.0F);
    for (i = 0; i < 4; i++) {
        mole_play(mole, body);
        CHECK_INT(target->mode, TARGET_RISE);
    }
    mole_play(mole, body);
    CHECK_INT(target->mode, TARGET_UP);
    CHECK_FLOAT(target->height, 10.0F);
    CHECK_INT(target->wait, 30);
    target->bob = 0;
    target->wait = 2;
    target->distance = 28.0F;
    mole_play(mole, body);
    CHECK_INT(target->mode, TARGET_UP);
    CHECK_NEAR(target->height, 10.0F + (1.8F * 0.9397F), 2e-3F);
    CHECK_FLOAT(target->frame, 29.0F);
    CHECK_FLOAT(target->distance, 31.0F);
    mole_play(mole, body);
    CHECK_NEAR(target->height, 10.0F + (1.62F * 0.766F), 2e-3F);
    CHECK_FLOAT(target->frame, 28.0F); /* it bounces back */
    CHECK_INT(target->mode, TARGET_SINK);
    CHECK_FLOAT(target->distance, 0.0F);
    CHECK_NEAR(target->speed, 1.25F, 1e-3F);
    target->height = -2.0F;
    mole_play(mole, body);
    CHECK_FLOAT(target->frame, 30.0F);
    CHECK_FLOAT(target->distance, 9.0F);
    CHECK_INT(target->mode, TARGET_SINK);
    mole_play(mole, body);
    CHECK_FLOAT(target->frame, 21.0F);
    CHECK_INT(target->mode, TARGET_NEW);
    target->mode = TARGET_DROP;
    target->speed = 1.0F;
    target->height = -2.5F;
    mole_play(mole, body);
    CHECK_INT(target->mode, TARGET_DROP);
    mole_play(mole, body);
    CHECK_INT(target->mode, TARGET_NEW);
}

TEST(the_round_ends_a_hundred_steps_after_its_time)
{
    begin_round();
    game->time_left = -100;
    game->end_step = 3;
    game->timer = 9;
    mole_play(mole, body);
    CHECK_INT(game->time_left, -101);
    CHECK_INT(body->mode, MOLE_PLAY);
    mole_play(mole, body);
    CHECK_INT(body->mode, MOLE_END);
    CHECK_INT(game->timer, 0);
    CHECK_INT(game->end_step, 0);
    CHECK_INT(game->time_left, -101);
}

TEST(the_targets_stand_round_the_machine_where_they_draw)
{
    int i;

    begin_round();
    body->pos.x = 100.0F;
    body->pos.y = 50.0F;
    for (i = 0; i < MOLE_TARGETS; i++) {
        game->targets[i].height = 1.0F + i;
    }
    mole_place_targets(mole, body);
    CHECK_INT(registered, 1 + (2 * MOLE_TARGETS));
    for (i = 0; i < MOLE_TARGETS; i++) {
        NJS_POINT3 *solid = &game->targets[i].solid->work->pos;
        NJS_POINT3 *sensor = &game->targets[i].sensor->work->pos;

        /* mole_holes rounds 20 * cos 45 to 14 */
        CHECK_NEAR(solid->x, 100.0F + mole_holes[i].x, 0.2F);
        CHECK_FLOAT(solid->y, 51.0F + i);
        CHECK_NEAR(solid->z, mole_holes[i].z, 0.2F);
        CHECK_FLOAT(sensor->x, solid->x);
        CHECK_FLOAT(sensor->y, solid->y);
        CHECK_FLOAT(sensor->z, solid->z);
    }
    body->ang.y = 0x4000; /* turned, target 2's hole at x lies at -z */
    mole_place_targets(mole, body);
    CHECK_NEAR(game->targets[2].solid->work->pos.x, 100.0F, 0.01F);
    CHECK_NEAR(game->targets[2].solid->work->pos.z, -20.0F, 0.01F);
}

/* ---- hits ------------------------------------------------------------------- */

TEST(a_hit_scores_once_and_blows_up_a_target_out_of_its_hole)
{
    int mode;

    for (mode = TARGET_NEW; mode <= TARGET_DROP; mode++) {
        Bool out = mode >= TARGET_RISE && mode <= TARGET_SINK;
        struct mole_target *target;

        begin_round();
        target = &game->targets[4];
        target->mode = mode;
        target->kind = KIND_100;
        target->points = 100;
        target->solid->work->pos.x = 8.0F;
        target->sensor->work->flags = COLLISION_DAMAGED;
        mole_score_hits(mole, body);
        CHECK_INT(target->mode, out ? TARGET_HIT : mode);
        CHECK_LOG(out ? "blast 8 0 0;sound 23b;" : "");
        CHECK_FLOAT(body->pos.x, 0.0F);
        CHECK_INT(game->score, 100);
        CHECK_INT(mole_hits[KIND_100].count, 1);
        CHECK_INT(game->flash, 0);
        mole_score_hits(mole, body);
        CHECK_INT(game->score, 100);
        CHECK_INT(mole_hits[KIND_100].count, 1);
    }
}

TEST(eggman_costs_points_down_to_none_and_flashes_the_board)
{
    static const int before[] = {500, 200, 100, 0};
    int i;

    for (i = 0; i < 4; i++) {
        begin_round();
        game->score = before[i];
        game->targets[1].mode = TARGET_UP;
        game->targets[1].kind = KIND_EGGMAN;
        game->targets[1].points = -200;
        game->targets[1].sensor->work->flags = COLLISION_DAMAGED;
        mole_score_hits(mole, body);
        CHECK_INT(game->score, before[i] > 200 ? before[i] - 200 : 0);
        CHECK_INT(game->flash, FLASH_RED);
        CHECK_LOG("blast 0 0 0;sound 23b;sound 23e;");
        CHECK_INT(mole_hits[KIND_EGGMAN].count, 1);
    }
}

TEST(a_hit_target_burns_then_breaks)
{
    static const int pieces[MOLE_KINDS] = {9, 9, 8};
    int kind;

    for (kind = 0; kind < MOLE_KINDS; kind++) {
        struct mole_target *target;
        char expected[64];
        int i;

        begin_round();
        target = &game->targets[6];
        target->mode = TARGET_HIT;
        target->kind = (Sint8)kind;
        target->frame = 30.0F;
        target->solid->work->pos.z = 4.0F;
        target->sensor->work->pos.y = 3.0F;
        for (i = 0; i < 15; i++) { /* to frame 60, the motion's last */
            mole_play(mole, body);
            CHECK_LOG(i % 10 == 0 ? "flame 3;" : "");
        }
        CHECK_INT(target->mode, TARGET_HIT);
        mole_play(mole, body);
        CHECK_INT(target->mode, TARGET_NEW);
        CHECK_NEAR(target->frame, 59.9F, 1e-4F);
        snprintf(expected, sizeof expected, "break %d 0 0 4;", pieces[kind]);
        CHECK_LOG(expected);
        CHECK_FLOAT(body->pos.z, 0.0F);
    }
}

TEST(a_played_round_scores_what_it_hits)
{
    int steps;

    begin();
    hero.pos.x = 0.0F;
    pad_records[0].press = PDD_DGT_TA;
    mole->step(mole);
    for (steps = 0; body->mode != MOLE_END; steps++) {
        int i;

        CHECK(steps < 3000);
        roll = 0;
        mole->step(mole);
        for (i = 0; i < MOLE_TARGETS; i++) {
            Uint32 hit = game->targets[i].mode == TARGET_UP;

            game->targets[i].sensor->work->flags = hit ? COLLISION_DAMAGED : 0;
        }
    }
    CHECK(mole_hits[KIND_100].count >= 2 * MOLE_TARGETS);
    CHECK_INT(game->score, 100 * mole_hits[KIND_100].count);
}

/* ---- the board -------------------------------------------------------------- */

TEST(out_of_view_it_draws_nothing)
{
    begin();
    in_view = FALSE;
    mole->step(mole);
    CHECK_INT(machine_draws, 0);
    CHECK_INT(quads, 0);
    CHECK_DRAWN("");
}

TEST(targets_out_of_their_holes_draw_at_their_height)
{
    begin_round();
    body->pos.x = 100.0F;
    game->targets[1].height = -3.9F;
    game->targets[1].frame = 7.0F;
    game->targets[5].height = 10.0F;
    game->targets[5].kind = KIND_EGGMAN;
    mole_draw_game(mole);
    CHECK_INT(machine_draws, 1);
    CHECK_INT(targets_drawn, 2);
    CHECK_PTR(target_draws[0].object, &mole_500_object);
    CHECK_FLOAT(target_draws[0].frame, 7.0F);
    CHECK_NEAR(target_draws[0].at.x, 114.0F, 1e-3F);
    CHECK_NEAR(target_draws[0].at.y, -3.9F, 1e-3F);
    CHECK_NEAR(target_draws[0].at.z, -14.0F, 1e-3F);
    CHECK_PTR(target_draws[1].object, &mole_eggman_object);
    CHECK_NEAR(target_draws[1].at.x, 86.0F, 1e-3F);
}

TEST(waiting_the_board_shows_the_best_and_whose_it_is)
{
    begin();
    mole_draw_board(mole, body);
    CHECK_DRAWN("0 0:t1;1 0:2;1 1:0;1 2:0;1 3:0;2 0:t2;3 0:t3;");
    CHECK_NEAR(letter_at.y, 40.0F, 1e-4F);
    mole_best = 2345;
    mole_draw_board(mole, body);
    CHECK_DRAWN("0 0:t1;1 0:2;1 1:3;1 2:4;1 3:5;2 0:t2;7 0:t4;");
}

TEST(a_new_screens_text_comes_thirty_steps_late)
{
    int i;

    begin();
    mole->draw(mole);
    CHECK_INT(game->text_wait, 0);
    drawn[0] = 0;
    body->mode = MOLE_READY;
    mole_draw_board(mole, body);
    CHECK_INT(game->text_wait, 30);
    CHECK_DRAWN("");
    mole_draw_board(mole, body);
    CHECK_DRAWN("");
    game->timer = 1000;
    game->text_wait = 30;
    for (i = 0; i < 30; i++) {
        mole->step(mole);
        CHECK_DRAWN("");
    }
    mole->step(mole);
    CHECK_DRAWN("8 0:t5;");
}

TEST(in_play_the_board_shows_the_time_and_the_score)
{
    begin_round();
    game->time_left = 1050;
    game->score = 700;
    mole_draw_board(mole, body);
    CHECK_DRAWN("");
    game->text_wait = 0;
    mole_draw_board(mole, body);
    CHECK_DRAWN("4 0:t6;5 0:t7;6 0:1;6 1:0;6 2:5;6 3:0;"
                "1 1:7;1 2:0;1 3:0;2 0:t2;");
}

TEST(a_number_fills_its_places_from_the_right)
{
    static const struct {
        int value, digits;
        const char *drawn;
    } cases[] = {
        {0, 4, "0 3:0;"},
        {-5, 4, "0 3:0;"},
        {7, 1, "0 0:7;"},
        {10, 2, "0 0:1;0 1:0;"},
        {99, 3, "0 1:9;0 2:9;"},
        {100, 3, "0 0:1;0 1:0;0 2:0;"},
        {999, 5, "0 2:9;0 3:9;0 4:9;"},
        {1000, 5, "0 1:1;0 2:0;0 3:0;0 4:0;"},
        {12345, 5, "0 0:1;0 1:2;0 2:3;0 3:4;0 4:5;"},
        {100000, 5, "0 0:9;0 1:9;0 2:9;0 3:9;0 4:9;"},
        /* a defect of the game's: past its places it shows the low digits,
         * not nines */
        {12345, 4, "0 0:2;0 1:3;0 2:4;0 3:5;"},
        {5, 0, ""},
    };
    int i;

    begin();
    for (i = 0; i < (int)(sizeof cases / sizeof cases[0]); i++) {
        mole_draw_number(&mole_texts[0], cases[i].value, cases[i].digits);
        CHECK_DRAWN(cases[i].drawn);
    }
}

TEST(a_text_leaves_its_spaces_blank)
{
    char string[] = "AB Z";

    begin();
    mole_draw_text(&mole_texts[2], string);
    CHECK_DRAWN("2 0:10;2 1:11;2 3:35;");
}

/* its letters go from the eighth place to past the first. a letter across an
 * edge is cut there */
TEST(a_message_scrolls_across_eight_places)
{
    static const struct {
        Float progress, x, sx;
        int letters, u1, u2;
    } cases[] = {
        {0.0F, 0.0F, 0.0F, 0, 0, 0},         {5.0F, 224.0F, 1.0F, 1, 0, 128},
        {10.0F, 192.0F, 2.0F, 1, 0, 256},    {79.99F, -256.0F, 2.0F, 1, 0, 256},
        {85.0F, -257.0F, 1.0F, 1, 128, 256}, {90.0F, 0.0F, 0.0F, 0, 0, 0},
    };
    char one[] = "C ";
    int i;

    begin();
    for (i = 0; i < 6; i++) {
        scroll_letters = 0;
        mole_draw_scroll(one, cases[i].progress + (i ? 0.001F : 0.0F));
        CHECK_INT(scroll_letters, cases[i].letters);
        if (cases[i].letters) {
            CHECK_NEAR(scrolled[0].x, cases[i].x, 0.1F);
            CHECK_NEAR(scrolled[0].sx, cases[i].sx, 0.01F);
            CHECK_NEAR((Float)scrolled[0].u1, (Float)cases[i].u1, 1.0F);
            CHECK_NEAR((Float)scrolled[0].u2, (Float)cases[i].u2, 1.0F);
            CHECK_INT(scrolled[0].texid, 112);
        }
    }
}

TEST(a_long_message_shows_eight_letters_at_a_time)
{
    char many[] = "ABCDEFGHIJKL";

    begin();
    mole_draw_scroll(many, 50.0F); /* 10 of 20 places on */
    CHECK_INT(scroll_letters, 9);
    CHECK_INT(scrolled[0].texid, 111 + 0);
    CHECK_NEAR(scrolled[1].x, -256.0F, 0.05F);
    CHECK_INT(scrolled[8].texid, 119);
}

TEST(each_screen_moves_the_panel_toward_its_color_and_width)
{
    static const struct {
        int mode, message, b, g, r, a, width, screen;
    } cases[] = {
        {MOLE_WAIT, -1, 255, 32, 64, 128, 24, SCREEN_BEST},
        {MOLE_READY, -1, 0, 16, 32, 32, 24, SCREEN_START},
        {MOLE_PLAY, -1, 255, 0, 16, 16, 24, SCREEN_COUNT},
        {MOLE_END, MESSAGE_GAME_OVER, 0, 0, 32, 32, 60, SCREEN_GAME_OVER},
        {MOLE_END, MESSAGE_CONGRATULATIONS, 0, 32, 0, 32, 60,
         SCREEN_CONGRATULATIONS},
        {MOLE_END, MESSAGE_ITEM, 32, 0, 0, 32, 60, SCREEN_ITEM},
        {MOLE_END, MESSAGE_HISCORE, 16, 0, 16, 32, 60, SCREEN_HISCORE},
        {MOLE_END, MESSAGE_NONE, 0, 0, 0, 0, 24, SCREEN_BLANK},
    };
    int i, k, from;

    for (i = 0; i < 8; i++) {
        for (from = 0; from <= 200; from += 200) {
            begin();
            body->mode = (Sint8)cases[i].mode;
            game->message = (Sint8)cases[i].message;
            mole_panel_colors[0].argb.b = mole_panel_colors[0].argb.g =
                mole_panel_colors[0].argb.r = mole_panel_colors[0].argb.a =
                    (Uint8)from;
            mole_panel_points[0].x = 41.0F;
            for (k = 0; k < 64; k++) {
                game->scroll = 0.0F; /* no letter shows yet */
                mole_draw_board(mole, body);
                if (k == 0) {
                    CHECK_FLOAT(panel_width,
                                cases[i].width > 41 ? 43.0F : 39.0F);
                }
            }
            CHECK_INT(panel_seen[3].argb.b, cases[i].b);
            CHECK_INT(panel_seen[3].argb.g, cases[i].g);
            CHECK_INT(panel_seen[3].argb.r, cases[i].r);
            CHECK_INT(panel_seen[3].argb.a, cases[i].a);
            CHECK_FLOAT(panel_width, (Float)cases[i].width);
            CHECK_INT(mole_shown, cases[i].screen);
            CHECK_INT(game->last_screen, cases[i].screen);
        }
    }
}

TEST(the_panels_flash_is_red_for_a_draw_then_as_before)
{
    begin();
    mole_panel_colors[0].color = 0x80402080;
    game->flash = FLASH_RED;
    mole_draw_board(mole, body);
    CHECK_INT(panel_seen[2].argb.r, 255);
    CHECK_INT(panel_seen[2].argb.g, 0);
    CHECK_INT(panel_seen[2].argb.b, 0);
    CHECK_INT(panel_seen[2].argb.a, 192);
    mole_draw_board(mole, body);
    CHECK_INT(panel_seen[1].color, 0x80402080);
    CHECK_INT(game->flash, FLASH_NONE);
    mole_draw_board(mole, body);
    CHECK_INT(panel_seen[1].argb.b, 0x84);
}

TEST(the_scroll_starts_over_at_a_hundred)
{
    begin();
    game->scroll = 99.0F;
    mole_draw_board(mole, body);
    CHECK_FLOAT(game->scroll, 99.5F);
    mole_draw_board(mole, body);
    CHECK_FLOAT(game->scroll, 0.0F);
}

/* ---- the save --------------------------------------------------------------- */

TEST(a_score_takes_its_place_among_the_saves_three)
{
    static const struct {
        int score, after[3];
    } cases[] = {{900, {900, 800, 500}}, {800, {800, 800, 500}},
                 {600, {800, 600, 500}}, {500, {800, 500, 500}},
                 {400, {800, 500, 400}}, {300, {800, 500, 300}},
                 {0, {800, 500, 300}}};
    int i, k;

    for (i = 0; i < 7; i++) {
        Sint32 *scores = saves[save_slot].mole_scores.score;

        begin();
        scores[0] = 800;
        scores[1] = 500;
        scores[2] = 300;
        game->score = cases[i].score;
        mole_save_score();
        for (k = 0; k < 3; k++) {
            CHECK_INT(scores[k], cases[i].after[k]);
        }
    }
}

#endif
