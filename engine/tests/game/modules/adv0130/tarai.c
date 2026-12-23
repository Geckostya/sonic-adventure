/* modules/adv0130/tarai.c: the washbasin puzzle's board, its six tiles, the
 * three kinds of basin it drops for a wrong one, the tiles' glow, and the
 * ripple */
#include "check.h"

#include "adv0130/tarai.c"

#include <ninja.h>
#include <string.h>

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define BOARD_TASK 0
#define TILE_AT(i) CHILD(1 + (i))
#define BASIN_TASK 7 /* the first task after the tiles, but for glows */
#define TREES 32
#define HEAD 13.2F /* the head a basin lands on: the feet at 5, 8 tall */

static NJS_MATRIX stack[16];
static struct task_force force;
static struct player hero;
static NJS_OBJECT world, face;
static NJS_MODEL solid_model, tile_model, face_model, ripple_model;
static NJS_MATERIAL tile_material, face_material;
static NJS_MESHSET face_meshes;
static NJS_COLOR face_uv[4];
static NJS_POINT3 ripple_points[22];
static Bool editing, leaving, in_event, near, nobody;
static int character, worlds, removed, returned, orphans, solved;
static int sounds[1024], stopped, still, reset, trees;
static struct drawn {
    NJS_OBJECT *object;
    NJS_POINT3 at, side, up;
    Uint32 face, body;
    Float alpha;
} drawn[TREES];
static Float alpha_now;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 3, step);
    struct task **last = &parent->child;

    if (flags & TASK_MOTION) {
        void *record = &children[made - 1].record;

        task->motion = record;
    }
    task->parent = parent;
    while (*last != NULL) {
        last = &(*last)->next;
    }
    *last = task;
    return task;
}

void task_step_children(struct task *task)
{
    struct task *child, *next;

    for (child = task->child; child != NULL; child = next) {
        next = child->next;
        if (child->step != task_destroy) {
            child->step(child);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &children[BOARD_TASK].task);
    orphans++;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return nobody ? NULL : &hero;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    if (nobody) {
        return FALSE;
    }
    pos->x = 100.0F;
    pos->y = 5.0F;
    pos->z = 50.0F;
    return TRUE;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    if (mode == PLAYER_MODE_STILL) {
        still++;
    } else {
        CHECK_INT(mode, PLAYER_MODE_RESET);
        reset++;
    }
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &CHILD(BOARD_TASK)->pos);
    CHECK_FLOAT(radius, 50.0F);
    return near;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[BOARD_TASK].task);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, &children[BOARD_TASK].task);
    return leaving;
}

Bool event_in_control(void)
{
    return in_event;
}

void event_flag_set(int flag)
{
    CHECK_INT(flag, FLAG_TARAI_SOLVED);
    solved++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id | priority | volume, 0);
    CHECK(se >= 0 && se < 1024);
    sounds[se]++;
    return 0;
}

void sound_stop(int se)
{
    CHECK_INT(se, SE_BASIN_FALL);
    stopped++;
}

NJS_OBJECT *world_object_alloc(void)
{
    return &world;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world);
    returned++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_LARGE | WORLD_SOLID);
    CHECK_PTR(task, &children[BOARD_TASK].task);
    CHECK_PTR(object, &world);
    worlds++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, &children[BOARD_TASK].task);
    CHECK_PTR(object, &world);
    removed++;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red, 0.0F);
    CHECK_FLOAT(green, 0.0F);
    CHECK_FLOAT(blue, 0.0F);
    alpha_now = alpha;
}

void draw_tree(NJS_OBJECT *object)
{
    struct drawn *d = &drawn[trees++];

    CHECK(trees <= TREES);
    d->object = object;
    d->at = placed(0.0F, 0.0F, 0.0F);
    d->side = placed(1.0F, 0.0F, 0.0F);
    d->up = placed(0.0F, 1.0F, 0.0F);
    d->face = face_material.attr_texId;
    d->body = tile_material.attr_texId;
    d->alpha = alpha_now;
}

static void step(int i)
{
    trees = 0;
    if (children[i].task.step != task_destroy) {
        STEP_CHILD(i);
    }
}

static void run(int count)
{
    while (count-- > 0) {
        step(BOARD_TASK);
    }
}

/* the board and its tiles, the faces dealt in order */
static void begin(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(sounds, 0, sizeof sounds);
    hero.consts.height = 8.0F;
    character = CHARACTER_SONIC;
    leaving = in_event = nobody = FALSE;
    near = TRUE;
    worlds = removed = returned = orphans = solved = 0;
    stopped = still = reset = trees = 0;
    tarai_board_solid_object.model = &solid_model;
    solid_model.r = 30.0F;
    tarai_tile_object.child = &face;
    tarai_tile_object.model = &tile_model;
    tile_model.mats = &tile_material;
    face.model = &face_model;
    face_model.mats = &face_material;
    face_model.meshsets = &face_meshes;
    face_meshes.vertuv = face_uv;
    for (i = 0; i < TILES; i++) {
        tile_points[i].x = (Float)(i * 20);
        tile_points[i].y = 2.0F;
        tile_points[i].z = 0.0F;
    }
    task_create(TASK_WORK, 3, egg_carrier_tarai_step);
    children[BOARD_TASK].task.force = &force;
    CHILD(BOARD_TASK)->pos.y = 1.0F;
    CHILD(BOARD_TASK)->pos.z = 7.0F;
    step(BOARD_TASK);
}

/* stand on a tile until it is down, and step off */
static void press(int tile)
{
    int i;

    for (i = 0; TILE_AT(tile)->mode != TILE_DOWN; i++) {
        CHECK(i < 40);
        TILE_AT(tile)->flags |= COLLISION_UNDER;
        run(1);
    }
    run(1);
}

/* a basin of a kind dropped for a wrong tile, as it starts to fall */
static struct task_work *drop(Float share)
{
    BOARD(CHILD(BOARD_TASK))->wrong = -1;
    run(1);
    roll_all(share);
    run(1);
    CHECK_INT(made, BASIN_TASK + 1);
    roll_all(0.25F);
    run(20);
    CHECK_INT(sounds[SE_BASIN_FALL], 0);
    run(1);
    CHECK_INT(sounds[SE_BASIN_FALL], 1);
    return CHILD(BASIN_TASK);
}

static int run_until_landed(int limit)
{
    int i;

    for (i = 0; !killed; i++) {
        CHECK(i < limit);
        run(1);
    }
    return i;
}

#define MOTION(i) ((struct basin_motion *)children[i].task.motion)
#define THE_BASIN MOTION(BASIN_TASK)

/* ---- the board ----------------------------------------------------------- */

TEST(the_board_sets_out_its_tiles)
{
    int i;

    begin();
    CHECK_INT(worlds, 1);
    CHECK_PTR(world.model, &solid_model);
    CHECK_FLOAT(world.pos[2], 7.0F);
    CHECK_INT(made, 7);
    for (i = 0; i < TILES; i++) {
        CHECK_AT(TILE_AT(i)->pos, (Float)(i * 20), 3.0F, 7.0F);
        CHECK_FLOAT(TILE_TOP(TILE_AT(i)), 3.0F);
        CHECK_FLOAT(TILE_BOTTOM(TILE_AT(i)), 0.0F);
        CHECK_INT(TILE(TILE_AT(i)), i);
        CHECK_INT(tile_faces[i], face_order[i]);
    }
    CHECK_INT(face_uv[0].tex.u, 255);
    CHECK_INT(face_uv[0].tex.v, 254);
    CHECK_INT(face_uv[1].tex.v, 0);
    CHECK_INT(face_uv[2].tex.v, 254);
    CHECK_INT(face_uv[3].tex.u, 0);
}

TEST(the_tiles_turn_with_the_board)
{
    begin();
    CHILD(BOARD_TASK)->ang.y = 0x4000;
    children[BOARD_TASK].task.step = egg_carrier_tarai_step;
    step(BOARD_TASK);
    CHECK_INT(world.ang[1], 0x4000);
    CHECK_AT(CHILD(7 + 1)->pos, 0.0F, 3.0F, -13.0F);
    CHECK_INT(CHILD(7 + 1)->ang.y, 0x4000);
}

TEST(the_deal_follows_the_rolls)
{
    static const Uint8 back[TILES] = {4, 3, 2, 1, 1, 0};
    static const Uint8 mixed[TILES] = {2, 0, 4, 1, 3, 1};
    int i;

    begin();
    for (i = 0; i < TILES; i++) {
        rolls[i] = 0.1F * (Float)(i + 1);
    }
    roll = 0;
    tarai_shuffle(&children[BOARD_TASK].task);
    CHECK_MEM(tile_faces, back, TILES);
    rolls[0] = 0.8F;
    rolls[1] = 0.1F;
    rolls[2] = 0.5F;
    rolls[3] = 0.9F;
    rolls[4] = 0.3F;
    rolls[5] = 0.6F;
    roll = 0;
    tarai_shuffle(&children[BOARD_TASK].task);
    CHECK_MEM(tile_faces, mixed, TILES);
}

TEST(the_editor_has_no_tiles)
{
    editing = TRUE;
    begin();
    CHECK_INT(made, 1);
    CHECK_INT(worlds, 0);
    CHECK_INT(tile_faces[0], 4);
    CHECK_INT(tile_faces[5], 0);
    run(1); /* it draws them alone */
    CHECK_INT(trees, 1 + TILES);
    CHECK_PTR(drawn[0].object, &tarai_board_object);
    CHECK_PTR(drawn[6].object, &tarai_tile_object);
    CHECK_AT(drawn[6].at, 100.0F, 3.0F, 7.0F);
}

TEST(it_is_solid_near_the_player)
{
    begin();
    run(2); /* the tiles' first step draws nothing */
    CHECK_INT(CHILD(BOARD_TASK)->flags & WORLD_TESTED, WORLD_TESTED);
    CHECK_PTR(drawn[TILES].object, &tarai_board_object);
    near = FALSE;
    run(1);
    CHECK_INT(CHILD(BOARD_TASK)->flags & WORLD_TESTED, 0);
    registered = 0;
    in_event = TRUE;
    run(1);
    CHECK_INT(trees, 0);
    in_event = FALSE;
    leaving = TRUE;
    run(1);
    CHECK_INT(registered, 0);
    CHECK_INT(trees, 0);
}

TEST(it_gives_its_world_object_back)
{
    begin();
    children[BOARD_TASK].task.destructor(&children[BOARD_TASK].task);
    CHECK_INT(removed, 1);
    CHECK_INT(returned, 1);
    CHECK_INT(orphans, 1);
    BOARD(CHILD(BOARD_TASK))->solid = NULL;
    children[BOARD_TASK].task.destructor(&children[BOARD_TASK].task);
    CHECK_INT(removed, 1);
    CHECK_INT(orphans, 2);
}

/* ---- the tiles ----------------------------------------------------------- */

TEST(a_tile_goes_down_under_a_foot)
{
    begin();
    run(1);
    CHECK_INT(TILE_AT(0)->mode, TILE_UP);
    TILE_AT(0)->flags |= COLLISION_UNDER;
    run(1);
    run(3); /* steps off, and its count stays */
    CHECK_INT(TASK_TIMER(TILE_AT(0)), 1);
    while (TILE_AT(0)->mode == TILE_UP) {
        CHECK(TASK_TIMER(TILE_AT(0)) < 6);
        TILE_AT(0)->flags |= COLLISION_UNDER;
        run(1);
    }
    CHECK_INT(TILE_AT(0)->submode, TILE_PRESSED);
    CHECK_FLOAT(TILE_AT(0)->pos.y, 3.0F);
    TILE_AT(0)->flags |= COLLISION_UNDER;
    run(1);
    CHECK_NEAR(TILE_AT(0)->pos.y, 2.8F, 1e-5F);
    CHECK_INT(TILE_AT(0)->flags & COLLISION_UNDER, 0);
    run(1); /* left on the way, it comes back */
    CHECK_INT(TILE_AT(0)->mode, TILE_RISING);
    CHECK_INT(TILE_AT(0)->submode, TILE_UNPRESSED);
    run(1);
    CHECK_FLOAT(TILE_AT(0)->pos.y, 3.0F);
    CHECK_INT(TILE_AT(0)->mode, TILE_RAISED);
    run(1);
    CHECK_INT(TILE_AT(0)->mode, TILE_UP);
}

TEST(a_right_tile_counts_and_stays_down)
{
    begin();
    press(0);
    CHECK_INT(BOARD(CHILD(BOARD_TASK))->count, 1);
    CHECK_INT(BOARD(CHILD(BOARD_TASK))->wrong, 0);
    CHECK_INT(sounds[SE_TILE_RIGHT], 1);
    CHECK_FLOAT(TILE_AT(0)->pos.y, 0.0F);
    CHECK_INT(TILE_AT(0)->mode, TILE_DOWN_AWAY);
    registered = 0;
    TILE_AT(0)->flags |= COLLISION_UNDER;
    run(1);
    CHECK_INT(TILE_AT(0)->mode, TILE_DOWN_AWAY);
    CHECK_INT(registered, TILES - 1); /* solid no more */
}

TEST(a_tile_held_down_stays_solid)
{
    int i;

    begin();
    for (i = 0; TILE_AT(0)->mode != TILE_DOWN; i++) {
        CHECK(i < 40);
        TILE_AT(0)->flags |= COLLISION_UNDER;
        run(1);
    }
    registered = 0;
    TILE_AT(0)->flags |= COLLISION_UNDER;
    run(1);
    CHECK_INT(TILE_AT(0)->mode, TILE_DOWN);
    CHECK_INT(registered, TILES);
}

TEST(a_tile_is_drawn_with_its_face_and_lit_when_down)
{
    begin();
    press(0);
    run(1);
    CHECK_INT(drawn[0].face, 14);
    CHECK_INT(drawn[0].body, 13);
    CHECK_INT(drawn[1].face, 15);
    CHECK_INT(drawn[1].body, 2);
    CHECK_INT(drawn[5].face, 17);
    CHECK_AT(drawn[5].at, 100.0F, 3.0F, 7.0F);
    TILE_AT(1)->mode = TILE_DOWN;
    TILE_AT(1)->flags |= COLLISION_UNDER;
    run(1);
    CHECK_INT(drawn[1].body, 13);
}

TEST(six_in_order_solve_it)
{
    int i;

    begin();
    for (i = 0; i < TILES; i++) {
        CHECK_INT(solved, 0);
        press(i);
    }
    CHECK_INT(solved, 1);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_SOLVED);
    run(39);
    CHECK_INT(sounds[SE_NOTICE], 0);
    run(1);
    CHECK_INT(sounds[SE_NOTICE], 1);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_DONE);
    run(50);
    CHECK_INT(solved, 1);
    CHECK_INT(sounds[SE_NOTICE], 1);
    CHECK_INT(still, 0);
}

TEST(the_two_like_faces_go_in_either_order)
{
    begin();
    press(0);
    press(2);
    press(1);
    CHECK_INT(BOARD(CHILD(BOARD_TASK))->count, 3);
    CHECK_INT(sounds[SE_TILE_WRONG], 0);
}

TEST(a_wrong_tile_drops_a_basin)
{
    int i;

    begin();
    press(0);
    press(3);
    CHECK_INT(sounds[SE_TILE_WRONG], 1);
    CHECK_INT(BOARD(CHILD(BOARD_TASK))->count, 0);
    CHECK_INT(BOARD(CHILD(BOARD_TASK))->wrong, 0);
    CHECK_INT(still, 1);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_DROP);
    run(1);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_FALLING);
    run_until_landed(200);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_LANDED);
    CHECK_INT(reset, 0);
    for (i = 0; i < TILES; i++) {
        rolls[i] = 0.1F * (Float)(i + 1);
    }
    roll = 0;
    run(1);
    CHECK_INT(reset, 1);
    run(1);
    CHECK_INT(tile_faces[0], 4);
    CHECK_INT(tile_faces[5], 0);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_SETTLE);
    for (i = 0; i < TILES; i++) {
        CHECK(TILE_AT(i)->mode == TILE_RISING ||
              TILE_AT(i)->mode == TILE_RAISED);
    }
    run(1);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_WAIT);
    CHECK_INT(BOARD(CHILD(BOARD_TASK))->count, 0);
    run(20);
    for (i = 0; i < TILES; i++) {
        CHECK_FLOAT(TILE_AT(i)->pos.y, 3.0F);
        CHECK_INT(TILE_AT(i)->mode, TILE_UP);
    }
}

TEST(standing_on_a_risen_tile_holds_the_count_at_0)
{
    begin();
    run(1);
    TILE_AT(2)->mode = TILE_RAISED;
    BOARD(CHILD(BOARD_TASK))->count = 3;
    TILE_AT(2)->flags |= COLLISION_UNDER;
    run(1);
    CHECK_INT(BOARD(CHILD(BOARD_TASK))->count, 0);
    CHECK_INT(TILE_AT(2)->mode, TILE_RAISED);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_WAIT);
    CHILD(BOARD_TASK)->mode = TARAI_SETTLE; /* it waits for the tile */
    TILE_AT(2)->flags |= COLLISION_UNDER;
    run(1);
    TILE_AT(2)->flags |= COLLISION_UNDER;
    run(1);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_SETTLE);
    run(2);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_WAIT);
}

/* ---- the basins ---------------------------------------------------------- */

TEST(the_roll_picks_the_basin)
{
    static const struct {
        Float share;
        void (*step)(struct task *task);
    } cases[] = {
        {0.0F, basin_flip_step},    {0.69F, basin_flip_step},
        {0.71F, basin_swing_step},  {0.94F, basin_swing_step},
        {0.96F, basin_squash_step}, {0.999F, basin_squash_step},
    };
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        drop(cases[i].share);
        CHECK(children[BASIN_TASK].task.step == cases[i].step);
    }
}

TEST(a_basin_lands_by_the_players_height)
{
    static const Float above[CHARACTER_COUNT] = {8.2F, 0.0F, 8.2F,  8.2F,
                                                 0.0F, 8.2F, 10.0F, 10.0F};
    int i;

    begin();
    for (i = 0; i < CHARACTER_COUNT; i++) {
        character = i;
        CHECK_NEAR(tarai_head_height(), above[i], 1e-5F);
    }
    nobody = TRUE;
    character = CHARACTER_SONIC;
    CHECK_FLOAT(tarai_head_height(), 0.0F);
}

TEST(a_flip_bounces_off_his_head)
{
    struct task_work *basin;
    int i;

    begin();
    basin = drop(0.0F);
    /* a quarter roll: 1 from his middle, a quarter turn about */
    CHECK_NEAR(basin->pos.x, 99.0F, 2e-3F);
    CHECK_NEAR(basin->pos.z, 50.0F, 2e-3F);
    CHECK_NEAR(basin->pos.y, HEAD + 195.0F, 1e-3F);
    run(1);
    CHECK_NEAR(basin->pos.y, HEAD + 195.0F - 1.1F, 1e-3F);
    run(51);
    CHECK_INT(basin->mode, FLIP_FALL);
    run(1);
    CHECK_INT(basin->mode, FLIP_BOUNCE);
    CHECK_NEAR(basin->pos.y, HEAD, 1e-4F);
    CHECK_NEAR(THE_BASIN->speed.x, -0.6F, 1e-3F);
    CHECK_NEAR(THE_BASIN->speed.z, 0.0F, 1e-3F);
    CHECK_NEAR(THE_BASIN->speed.y, 0.8F, 1e-5F);
    run(1);
    CHECK_NEAR(basin->pos.y, HEAD, 1e-4F);
    run(2);
    CHECK_NEAR(basin->pos.y, HEAD + 0.7F + 0.6F, 1e-3F);
    CHECK_NEAR(basin->pos.x, 97.8F, 1e-2F);
    CHECK_INT(THE_BASIN->spin.y, 20000);
    CHECK_INT(THE_BASIN->spin.z, 2000);
    CHECK_NEAR(THE_BASIN->spin.x, -625.0F, 2.0F); /* atan 0.06 */
    CHECK_NEAR(BASIN(basin)->fade, 0.84F, 1e-4F);
    i = run_until_landed(60);
    CHECK_INT(i, 24);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_LANDED);
}

TEST(a_flip_draws_its_spin_and_fade)
{
    struct task_work *basin;

    begin();
    basin = drop(0.0F);
    CHECK_PTR(drawn[TILES].object, &tarai_basin_object);
    CHECK_FLOAT(drawn[TILES].alpha, 1.0F);
    CHECK_FLOAT(alpha_now, 0.0F);
    BASIN(basin)->fade = 0.3F;
    THE_BASIN->ang.y = 0;
    THE_BASIN->spin.x = 0;
    THE_BASIN->spin.y = 0;
    THE_BASIN->spin.z = 0x4000;
    trees = 0;
    children[BASIN_TASK].task.draw(&children[BASIN_TASK].task);
    CHECK_FLOAT(drawn[0].alpha, 0.3F);
    CHECK_AT(drawn[0].at, basin->pos.x, basin->pos.y, basin->pos.z);
    CHECK_AT(drawn[0].side, basin->pos.x, basin->pos.y + 1.0F, basin->pos.z);
    THE_BASIN->ang.y = 0x4000; /* turned after its own spin */
    THE_BASIN->spin.x = 0x4000;
    THE_BASIN->spin.z = 0;
    trees = 0;
    children[BASIN_TASK].task.draw(&children[BASIN_TASK].task);
    CHECK_AT(drawn[0].up, basin->pos.x + 1.0F, basin->pos.y, basin->pos.z);
}

TEST(with_no_player_a_basin_falls_where_it_is)
{
    struct task_work *basin;

    begin();
    nobody = TRUE;
    basin = drop(0.8F);
    CHECK_FLOAT(basin->pos.x, 0.0F);
    CHECK_FLOAT(BASIN(basin)->head, 195.0F); /* where it waited */
    CHECK_FLOAT(basin->pos.y, 390.0F);
}

TEST(a_swing_tips_over_and_falls_off)
{
    struct task_work *basin;
    Angle last;
    int i;

    begin();
    basin = drop(0.8F);
    CHECK_FLOAT(basin->pos.x, 100.0F);
    CHECK_FLOAT(basin->pos.z, 50.0F);
    CHECK_INT(THE_BASIN->ang.z, 0xc000);
    run(52);
    CHECK_INT(basin->mode, SWING_FALL);
    run(1);
    CHECK_INT(basin->mode, SWING_SWING);
    CHECK_NEAR(basin->pos.y, HEAD, 1e-4F);
    run(3);
    CHECK_INT(basin->ang.z, 30);
    run(6);
    CHECK_INT(stopped, 0);
    run(1);
    CHECK_INT(stopped, 1);
    for (i = 0; basin->mode == SWING_SWING; i++) {
        last = basin->ang.z;
        CHECK(i < 100);
        run(1);
        CHECK(basin->ang.z > last);
    }
    CHECK(basin->ang.z >= 0x6000);
    CHECK_INT(stopped, 1);
    CHECK_FLOAT(THE_BASIN->speed.x, -0.8F);
    CHECK_NEAR(THE_BASIN->speed.y,
               ((THE_BASIN->spin.x * njSin(basin->ang.z)) + 10.0F) * 5.0F *
                   3.141592F / 32768.0F,
               1e-4F);
    last = basin->ang.z;
    run(2);
    CHECK_INT(basin->ang.z, last + 0x800);
    CHECK_NEAR(basin->pos.x, 98.4F, 1e-3F);
    CHECK_NEAR(BASIN(basin)->fade, 0.84F, 1e-4F);
    run_until_landed(60);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_LANDED);
}

TEST(a_swing_turns_about_a_point_below)
{
    struct task_work *basin;

    begin();
    basin = drop(0.8F);
    CHECK_AT(drawn[TILES].at, 98.5F, basin->pos.y + 5.0F, 50.0F);
    CHECK_AT(drawn[TILES].side, 98.5F, basin->pos.y + 4.0F, 50.0F);
    basin->ang.z = 0x4000;
    trees = 0;
    children[BASIN_TASK].task.draw(&children[BASIN_TASK].task);
    CHECK_AT(drawn[0].at, 93.5F, basin->pos.y, 50.0F);
}

TEST(a_squash_lands_tips_and_fades)
{
    struct task_work *basin;
    int i;

    begin();
    basin = drop(0.97F);
    CHECK_FLOAT(basin->scl.x, 4.0F);
    CHECK_FLOAT(basin->scl.y, 1.8F);
    CHECK_AT(drawn[TILES].side, 104.0F, basin->pos.y, 50.0F);
    CHECK_AT(drawn[TILES].up, 100.0F, basin->pos.y + 1.8F, 50.0F);
    run(52);
    CHECK_INT(basin->mode, SQUASH_FALL);
    CHECK_INT(sounds[SE_BASIN_SQUASH], 0);
    run(1);
    CHECK_INT(basin->mode, SQUASH_PAUSE);
    CHECK_INT(sounds[SE_BASIN_SQUASH], 1);
    CHECK_INT(stopped, 1);
    CHECK_NEAR(basin->ang.y, 0x4000, 2.0F);
    CHECK(basin->pos.y < HEAD); /* it isn't set on the head */
    run(8);
    CHECK_INT(basin->mode, SQUASH_PAUSE);
    run(1);
    CHECK_INT(basin->mode, SQUASH_TIP);
    run(59);
    CHECK_INT(basin->ang.z, 3540);
    CHECK_INT(basin->mode, SQUASH_TIP);
    run(1);
    CHECK_INT(basin->mode, SQUASH_FADE);
    CHECK_FLOAT(BASIN(basin)->fade, 1.0F);
    run(1);
    CHECK_NEAR(BASIN(basin)->fade, 0.92F, 1e-5F);
    i = run_until_landed(40);
    CHECK(i == 25 || i == 26);
    CHECK_INT(CHILD(BOARD_TASK)->mode, TARAI_LANDED);
}

TEST(a_squash_tips_no_faster_than_300)
{
    struct task_work *basin;

    begin();
    basin = drop(0.97F);
    basin->mode = SQUASH_TIP;
    basin->ang.z = -30000;
    THE_BASIN->spin.x = 2;
    THE_BASIN->spin.z = 298;
    run(1);
    CHECK_INT(THE_BASIN->spin.z, 300);
    run(3);
    CHECK_INT(THE_BASIN->spin.z, 300);
    CHECK_INT(basin->ang.z, -28800);
}

/* ---- the glow and the ripple --------------------------------------------- */

TEST(a_glow_brightens_and_fades)
{
    int i;

    begin();
    tile_glow(1.0F, 2.0F, 3.0F);
    for (i = 1; !killed; i++) {
        CHECK(i < 60);
        step(7);
        CHECK_PTR(drawn[0].object, &tarai_glow_object);
        CHECK_AT(drawn[0].at, 1.0F, 2.0F, 3.0F);
        if (i <= 40) {
            CHECK_NEAR(drawn[0].alpha,
                       i <= 20 ? -1.0F + (0.05F * (Float)i)
                               : -0.05F * (Float)(i - 20),
                       0.051F);
        }
    }
    CHECK(i >= 41 && i <= 43);
    CHECK_FLOAT(alpha_now, 0.0F);
    CHECK_FLOAT(GLOW(CHILD(7))->alpha, -1.0F);
}

TEST(a_paused_glow_draws_the_glow)
{
    begin();
    tile_glow(1.0F, 2.0F, 3.0F);
    trees = 0;
    children[7].task.draw(&children[7].task);
    CHECK_INT(trees, 1);
    CHECK_PTR(drawn[0].object, &tarai_glow_object);
}

static struct task_work *begin_ripple(Float sway)
{
    begin();
    tarai_ripple_object.model = &ripple_model;
    ripple_model.points = ripple_points;
    memset(ripple_points, 0, sizeof ripple_points);
    task_create(TASK_WORK, 3, tarai_ripple_step);
    GLOW(CHILD(7))->alpha = sway;
    return CHILD(7);
}

TEST(a_ripple_grows_for_one_step)
{
    struct task_work *ripple = begin_ripple(3.0F);

    ripple->scl.x = 0.5F;
    ripple->pos.x = 10.0F;
    step(7);
    CHECK_FLOAT(ripple->scl.x, 0.55F);
    CHECK_INT(ripple->mode, RIPPLE_SWAY);
    CHECK_INT(trees, 2);
    CHECK_PTR(drawn[0].object, &tarai_ripple_base_object);
    CHECK_AT(drawn[0].side, 10.55F, 0.0F, 0.0F);
    CHECK_AT(drawn[0].up, 10.0F, 1.0F, 0.0F);
    CHECK_PTR(drawn[1].object, &tarai_ripple_object);
    CHECK_AT(drawn[1].at, 10.0F, 10.0F, 0.0F);
    CHECK_AT(drawn[1].side, 11.0F, 10.0F, 0.0F);
    step(7);
    CHECK_FLOAT(ripple->scl.x, 0.55F);
}

TEST(a_whole_ripple_grows_no_more)
{
    struct task_work *ripple = begin_ripple(3.0F);

    ripple->scl.x = 0.98F;
    step(7);
    CHECK_FLOAT(ripple->scl.x, 1.0F);
}

TEST(a_ripple_sways_until_it_dies_down)
{
    struct task_work *ripple = begin_ripple(3.0F);
    int i;

    ripple->mode = RIPPLE_SWAY;
    step(7);
    CHECK_NEAR(GLOW(ripple)->alpha, 2.95F, 1e-5F);
    for (i = 0; i < 11; i++) {
        Float sway = 2.95F * njSin(1000 + (i * 5000));

        CHECK_NEAR(ripple_points[i * 2].x, 36.189972F + sway, 1e-4F);
        CHECK_NEAR(ripple_points[(i * 2) + 1].x, -36.189972F + sway, 1e-4F);
    }
    for (i = 0; GLOW(ripple)->alpha > 1.0F; i++) {
        CHECK(i < 50);
        step(7);
    }
    CHECK_FLOAT(GLOW(ripple)->alpha, 1.0F);
    ripple_points[0].x = 99.0F;
    step(7);
    CHECK_FLOAT(ripple_points[0].x, 99.0F);
}

TEST(a_ripple_falling_fast_slows)
{
    struct task_work *ripple = begin_ripple(3.0F);

    ripple->mode = RIPPLE_SWAY;
    GLOW(ripple)->speed = -0.3F;
    step(7);
    CHECK_NEAR(GLOW(ripple)->speed, -0.2F, 1e-5F);
    CHECK_NEAR(GLOW(ripple)->alpha, 2.8F, 1e-5F);
}
