/* src/enemy/zero.c: Zero, its beam, its hand and chain, and its marks */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "enemy/enemy.c"
#undef VARS
#undef SPEED
#include "enemy/zero.c"
#undef rand

#define SOUND_RULES                                                            \
    {SE_HIT, 0, 0, 50}, {SE_THUD, 0, 0, 50}, {SE_TURN, 0, 0, 50},              \
        {SE_LEAP, 0, 0, 50}, {SE_AIM, 0, 0, 50}, {SE_LATCH, 0, 0, 50},         \
        {SE_KNOCK_LAND, 0, 0, 50}, {SE_SLIDE, 0, 0, 50}, {SE_STOMP, 0, 0, 50}, \
        {SE_MARK, 0, 0, 0}, {SE_DASH_END, 0, 0, 0}, {SE_LOCK, 0, 0, 0},        \
        {SE_BEAM, 1, 1, 0}, {SE_REEL, 1, 1, 0}
#define TASK_RULES                                                             \
    {zero_setup, 3}, {zero_hatena_step, 6}, {zero_hirame_step, 6},             \
        {zero_shock_step, 6}, {zero_sight_step, 6}, {zero_scorch_step, 6},     \
        {zero_sweep_step, 6}, {zero_marker_step, 6},                           \
        {zero_hand_shadow_step, 6}
#define SHAKE_POWERS 6, 4, 1
#include "src/enemy/enemies.h"

#define AMY (&players[0])
#define FLOOR (-12.0F) /* where a floor holds Zero at 0 */

/* the game around it */
static int act, character, amy_doing;
static Bool in_event, drum;

Uint16 stage_get_stage_act(void)
{
    return act;
}

int get_character(void)
{
    return character;
}

Bool event_in_control(void)
{
    return in_event;
}

Bool amy_carries_drum(int player)
{
    CHECK_INT(player, 0);
    return drum;
}

int amy_get_action(int player)
{
    CHECK_INT(player, 0);
    return amy_doing;
}

static int zero_kills, reflections, loads;
static Bool zero_there;
static NJS_POINT3 there;

Bool zero_kill(void)
{
    zero_kills++;
    return TRUE;
}

Bool zero_get_pos(NJS_POINT3 *pos)
{
    if (zero_there) {
        *pos = there;
    }
    return zero_there;
}

struct task *twinkle_reflect(struct task *task)
{
    CHECK_PTR(task, &self);
    reflections++;
    return 0;
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK_STR(name, "EGGROB");
    CHECK_PTR(texlist, &zero_texlist);
    loads++;
}

static struct event_work event;
static int inits, player_frees, path_steps;

void event_alloc(struct task_work *of)
{
    of->event = &event;
}

void player_init(int player, struct task *task)
{
    CHECK_INT(player, 3);
    inits++;
}

void player_free(int player)
{
    CHECK_INT(player, 3);
    player_frees++;
}

void event_paths_step(struct task_work *of)
{
    CHECK_PTR(of, &work);
    path_steps++;
}

void event_motions_draw(struct task_work *of)
{
    draw_note(of->event, 0.0F);
}

/* sounds that hold, by their task */
static int held_last, holds, sound_ends;

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, (int)(size_t)&work);
    sound_check(se, id, priority, volume);
    held_last = se;
    holds++;
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(updates, 4);
    return sound_play_held(se, id, priority, volume);
}

void sound_stop_id(int id)
{
    CHECK_INT(id, (int)(size_t)&work);
    sound_ends++;
}

static int snows;
static NJS_POINT3 snow_at;
static NJS_VECTOR snow_speed;

void snow_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 0.005F);
    snow_at = *pos;
    snow_speed = *speed;
    snows++;
}

/* the world: up to four objects, each with its own sides */
static struct surface meshes[4][SIDES];
static NJS_OBJECT mesh_objects[4];
static NJS_POINT3 listed;
static Float listed_radius;

void world_list_near(Float x, Float y, Float z, Float radius)
{
    place(&listed, x, y, z);
    listed_radius = radius;
}

Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    Bool found = FALSE;
    int i;

    CHECK(object >= mesh_objects && object < mesh_objects + 4);
    memcpy(query->sides, meshes[object - mesh_objects], sizeof query->sides);
    for (i = 0; i < SIDES; i++) {
        found |= query->sides[i].found;
    }
    return found;
}

static void wall(int mesh, int side, Float level)
{
    meshes[mesh][side].found = TRUE;
    meshes[mesh][side].level = level;
}

static Bool ray_meets;
static struct ray_query ray;
static NJS_POINT3 ray_hit;
static int rays;

Bool polygon_cast_ray(struct ray_query *query)
{
    ray = *query;
    query->hit = ray_hit;
    rays++;
    return ray_meets;
}

/* drawing */

static int blend_from, blend_to, saves, restores, simples, untimed, begins;
static Uint32 attr_and, attr_or, draw_attr;
static struct task *drawing;

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_SOURCE_COLOR) {
        blend_from = mode;
    } else {
        CHECK_INT(target, NJD_DESTINATION_COLOR);
        blend_to = mode;
    }
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_INT(n, 1);
    CHECK_INT(attr, NJD_TRANSPARENT);
    draw_note(p, 0.0F);
}

void njDrawPolygon3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_INT(n, 4);
    CHECK_INT(attr, NJD_FILL | NJD_TRANSPARENT);
    draw_note(p, 0.0F);
}

void njDrawTriangle3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_INT(n, 3);
    CHECK_INT(attr, NJD_TRANSPARENT | NJD_DRAW_CONNECTED);
    draw_note(p, 0.0F);
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_INT(attr, NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    draw_note(sprite, (Float)n);
}

void njSimpleAction(NJS_ACTION *action, Float frame)
{
    simples++;
    draw_note(action, frame);
}

void draw_attr_save(void)
{
    saves++;
    attr_or = 0;
}

void draw_attr_restore(void)
{
    restores++;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    attr_and = and_attr;
    attr_or = or_attr;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
    begins += begin ? 1 : 0;
    CHECK(untimed >= 0);
}

int present_drawing(const struct task *task)
{
    return task == drawing;
}

static int anim_steps;

void player_anim_step(struct player_anim *anim)
{
    CHECK_PTR(anim, &zero_anim);
    anim_steps++;
}

/* where the nodes of its model stand from it */
static NJS_POINT3 eye_at, arm_at;
static NJS_ACTION *posed;
static Float posed_frame;

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK(base == NULL);
    CHECK(node == EYE_NODE || node == ARM_END_NODE);
    posed = action;
    posed_frame = frame;
    njPushMatrix(NULL);
    njTranslateV(NULL, node == EYE_NODE ? &eye_at : &arm_at);
    njGetMatrix(out);
    njPopMatrix(1);
    return TRUE;
}

static NJS_MOTION motion_of;
static NJS_MODEL shock_model;
static NJS_MATERIAL shock_material;
static struct collision_work amy_collision;
static struct collision_shape amy_shape;
static NJS_ACTION blended;

static void rolls(int first, int second, int third)
{
    random_next = 0;
    random_count = 3;
    randoms[0] = first;
    randoms[1] = second;
    randoms[2] = third;
}

/* a floor that holds Zero at the origin, facing Amy 100 off along -x, and a
 * camera far to the side */
static void setup(void)
{
    int i;

    world_setup();
    act = STAGE_ACT(STAGE_TWINKLE, 0);
    character = CHARACTER_AMY;
    in_event = drum = zero_there = ray_meets = FALSE;
    amy_doing = 0;
    zero_kills = reflections = loads = inits = player_frees = path_steps = 0;
    holds = sound_ends = snows = rays = saves = restores = simples = 0;
    untimed = begins = anim_steps = 0;
    held_last = -1;
    drawing = NULL;
    frame_redrawing = FALSE;
    memset(&event, 0, sizeof event);
    memset(meshes, 0, sizeof meshes);
    for (i = 0; i < 4; i++) {
        world_objects[i].flags = 0;
        world_objects[i].object = &mesh_objects[i];
        world_objects[i].owner = NULL;
    }
    world_count = 1;
    wall(0, SIDE_BELOW, FLOOR);
    motion_of.nbFrame = 40;
    for (i = 0; i < 21; i++) {
        zero_actions[i].action->motion = &motion_of;
    }
    shock_model.mats = &shock_material;
    zero_shock_object.model = &shock_model;
    place(&eye_at, 0.0F, 0.0F, 0.0F);
    place(&arm_at, 0.0F, 0.0F, 0.0F);
    place(&AMY->pos, -100.0F, 0.0F, 0.0F);
    AMY->collision = &amy_collision;
    amy_collision.shapes = &amy_shape;
    place(&amy_shape.center, -100.0F, 5.0F, 0.0F);
    place(&camera.pos, 0.0F, 0.0F, 1000.0F);
    _nj_screen_.dist = 500.0F;
    zero_event_grab_state = ZERO_GRAB_NONE;
    zero_drawn_late = FALSE;
    zero_hand_state = ZERO_HAND_HOME;
    memset(&zero_anim, 0, sizeof zero_anim);
    zero_setup(&self);
    zero_anim.state = PLAYER_ANIM_LOOP;
    ALPHA(&work) = 1.0F;
    screen_shows_xy = TRUE;
}

/* Zero in one mode, its action started */
static void enter(int mode, int action)
{
    setup();
    work.mode = (Sint8)mode;
    zero_anim.action = zero_anim.current = action;
}

static void step(void)
{
    draws = registers = anim_steps = shadows = dusts = 0;
    self.step(&self);
}

/* the angle off by whole turns or not */
static void check_angle(Angle angle, int to)
{
    CHECK_NEAR((Sint16)(angle - to), 0, 1);
}

TEST(who_meets_zero)
{
    struct zero_start start = {ZERO_STAND};

    setup();
    made = 0;
    shakes = 0;
    character = CHARACTER_AMY + 1;
    CHECK(zero_create(&start) == NULL);
    character = CHARACTER_AMY;
    player_work[0] = NULL;
    CHECK(zero_create(&start) == NULL);
    player_work[0] = AMY;
    CHECK_INT(made, 0);
    room = 0;
    CHECK(zero_create(&start) == NULL);
    CHECK_INT(shakes, 0);
    room = 1;
    CHECK_PTR(zero_create(&start), &tasks[0]);
    CHECK_PTR(tasks[0].step, zero_setup);
    CHECK_INT(shakes, 1);
}

TEST(how_zero_comes_in)
{
    struct zero_start start = {
        ZERO_DASH, {1.0F, 2.0F, 3.0F}, {1.0F, 50.0F, -58.0F}};

    setup();
    made = 0;
    zero_create(&start);
    CHECK_INT(works[0].mode, ZERO_DASH_IN);
    check_point(&works[0].pos, 1.0F, 7.0F, 3.0F);
    check_angle(works[0].ang.y, 0xc000);
    CHECK_INT(VARS(&works[0])->timer, 20); /* 61 at 3 a step */
    check_point(&SPEED(&works[0]), 0.0F, 0.0F, 0.0F);
    start.how = ZERO_LEAP;
    start.target.x = 62.0F;
    start.target.z = 3.0F;
    zero_create(&start);
    CHECK_INT(works[1].mode, ZERO_FALL);
    check_point(&works[1].pos, 1.0F, 7.0F, 3.0F);
    check_angle(works[1].ang.y, 0x8000);
    CHECK_INT(VARS(&works[1])->timer, 20);
    check_point(&SPEED(&works[1]), 1.0F, 4.0F, 0.0F);
    start.how = ZERO_STAND;
    place(&AMY->pos, 1.0F, 0.0F, 50.0F);
    zero_create(&start);
    CHECK_INT(works[2].mode, ZERO_APPEAR);
    check_point(&works[2].pos, 1.0F, 2.0F, 3.0F);
    check_angle(works[2].ang.y, 0x4000);
}

TEST(where_the_beam_passes_walls)
{
    static const int acts[5] = {
        STAGE_ACT(STAGE_TWINKLE, 0), STAGE_ACT(STAGE_TWINKLE, 1),
        STAGE_ACT(STAGE_TWINKLE, 2), STAGE_ACT(STAGE_TWINKLE, 3),
        STAGE_ACT(STAGE_FINAL, 1)};
    struct zero_start start = {ZERO_STAND};
    int i;

    for (i = 0; i < 5; i++) {
        setup();
        act = acts[i];
        zero_beam_unblocked = i != 1;
        zero_create(&start);
        CHECK_INT(zero_beam_unblocked, i == 1 || i == 2);
    }
}

TEST(zero_sets_up)
{
    setup();
    zero_damage = zero_restless = 1.0F;
    zero_locked = zero_sight_out = zero_sight_saw = TRUE;
    zero_beam_hit = TRUE;
    zero_beam_length = 9.0F;
    zero_neck_object[0].ang[1] = 5;
    zero_head_object[0].ang[2] = 5;
    work.tick = 5;
    work.ang.x = work.ang.z = 5;
    zero_blind();
    zero_push(&(NJS_VECTOR){1.0F, 2.0F, 3.0F});
    CHECK_INT(zero_request.blind, TRUE);
    check_point(&zero_request.push, 1.0F, 2.0F, 3.0F);
    memset(&zero_anim, 5, sizeof zero_anim);
    rolls(UNIT / 4, UNIT * 3 / 4, 0);
    zero_setup(&self);
    CHECK_INT(collision.kind, COLLISION_ENEMY);
    CHECK_INT(collision.count, 2);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_PTR(self.step, zero_step);
    CHECK_PTR(self.draw, zero_draw);
    CHECK_PTR(self.destructor, zero_destroy);
    CHECK_INT(reflections, 0);
    CHECK_FLOAT(zero_damage, 0.0F);
    CHECK_FLOAT(zero_restless, 0.0F);
    CHECK_INT(zero_locked | zero_sight_out | zero_sight_saw | zero_beam_hit, 0);
    CHECK_INT(zero_anim.state, PLAYER_ANIM_NEW);
    CHECK_PTR(zero_anim.actions, zero_actions);
    CHECK_INT(zero_anim.action, ZERO_ACT_STAND);
    CHECK_INT(zero_anim.current, ZERO_ACT_STAND);
    CHECK_PTR(zero_anim.pace, &zero_hit_pace);
    CHECK_INT(work.tick, 0);
    CHECK_INT(work.ang.x | work.ang.z, 0);
    CHECK_INT(zero_neck_object[0].ang[1], 0);
    CHECK_INT(zero_head_object[0].ang[2], 0x8000);
    CHECK_INT(zero_request.blind, FALSE);
    check_point(&zero_request.push, 0.0F, 0.0F, 0.0F);
    CHECK_INT(zero_beam_turn_timer, 17);
    CHECK_FLOAT(zero_beam_length, 0.0F);
    check_point(&zero_beam_aim, -102.5F, 0.0F, 2.5F);
    check_point(&zero_beam_drift, 0.0F, 0.0F, 0.0F);
    act = STAGE_TWINKLE_MIRRORS;
    zero_setup(&self);
    CHECK_INT(reflections, 1);
}

/* the four parts of the arm that a thrown hand hides */
static int hidden(void)
{
    return !!(zero_hand_object[0].evalflags & NJD_EVAL_HIDE) +
           !!(zero_claw0_object[0].evalflags & NJD_EVAL_HIDE) +
           !!(zero_claw1_object[0].evalflags & NJD_EVAL_HIDE) +
           !!(zero_claw1_tip_object[0].evalflags & NJD_EVAL_HIDE);
}

static void hide_hand(void)
{
    zero_hand_object[0].evalflags |= NJD_EVAL_HIDE;
    zero_claw0_object[0].evalflags |= NJD_EVAL_HIDE;
    zero_claw1_object[0].evalflags |= NJD_EVAL_HIDE;
    zero_claw1_tip_object[0].evalflags |= NJD_EVAL_HIDE;
}

TEST(what_zeros_end_restores)
{
    setup();
    hide_hand();
    CHECK_INT(hidden(), 4);
    work.tick = 5;
    ALPHA(&work) = 0.5F;
    own_shapes[1].flags &= ~SHAPE_OFF;
    zero_locked = TRUE;
    zero_neck_object[0].ang[1] = 5;
    zero_head_object[0].ang[2] = 5;
    self.destructor(&self);
    CHECK_INT(hidden(), 0);
    CHECK_INT(work.tick, 0);
    CHECK_FLOAT(ALPHA(&work), 1.0F);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(zero_neck_object[0].ang[1], 0);
    CHECK_INT(zero_head_object[0].ang[2], 0x8000);
}

TEST(playing_frames_by_hand)
{
    setup();
    zero_set_action(ZERO_ACT_WALK, 36.0F);
    CHECK_INT(zero_anim.action, ZERO_ACT_WALK);
    CHECK_FLOAT(zero_anim.start_frame, 36.0F);
    CHECK_INT(zero_play_frames(2.0F), FALSE); /* 38 of 40, by 2 */
    CHECK_FLOAT(zero_anim.frame, 38.0F);
    CHECK_INT(zero_play_frames(0.5F), FALSE);
    CHECK_INT(zero_play_frames(1.6F), TRUE);
    zero_set_action(ZERO_ACT_WALK, 3.0F);
    CHECK_INT(zero_play_frames(-1.5F), FALSE); /* one more is just 0 */
    CHECK_FLOAT(zero_anim.frame, 1.5F);
    CHECK_INT(zero_play_frames(-1.0F), TRUE);
    CHECK_INT(zero_play_frames(0.0F), FALSE);
}

TEST(zero_falls_and_moves)
{
    setup();
    SPEED(&work).y = 1.0F;
    zero_fall(&self);
    CHECK_NEAR(SPEED(&work).y, 0.9F, 0.0001F);
    SPEED(&work).y = -2.95F;
    zero_fall(&self);
    CHECK_FLOAT(SPEED(&work).y, -3.0F);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&SPEED(&work), 2.0F, 0.5F, 9.0F);
    zero_push(&(NJS_VECTOR){10.0F, 20.0F, 30.0F});
    zero_move(&self);
    check_point(&work.pos, 9.0F, 22.5F, 33.0F);
    zero_clear_request();
    work.ang.y = 0x4000;
    zero_move(&self);
    check_point(&work.pos, 9.0F, 23.0F, 35.0F);
    place(&SPEED(&work), 0.009F, -0.009F, 0.009F);
    zero_move(&self);
    CHECK_FLOAT(SPEED(&work).x, 0.0F);
    CHECK_FLOAT(SPEED(&work).y, 0.0F);
    CHECK_FLOAT(SPEED(&work).z, 0.0F);
    place(&SPEED(&work), -0.011F, 0.011F, -0.011F);
    zero_move(&self);
    CHECK_FLOAT(SPEED(&work).x, -0.011F);
    CHECK_FLOAT(SPEED(&work).y, 0.011F);
    CHECK_FLOAT(SPEED(&work).z, -0.011F);
}

TEST(the_nearest_surface_on_each_side)
{
    NJS_POINT3 pos = {100.0F, 200.0F, 300.0F};
    struct sides_query found;
    int i;

    setup();
    memset(meshes, 0, sizeof meshes);
    world_count = 0;
    memset(&found, 5, sizeof found);
    CHECK_INT(zero_find_sides(&found, &pos, 10.0F), FALSE);
    for (i = 0; i < SIDES; i++) {
        CHECK_INT(found.sides[i].found, FALSE);
    }
    check_point(&listed, 100.0F, 200.0F, 300.0F);
    CHECK_FLOAT(listed_radius, 10.0F);
    world_count = 4;
    for (i = 0; i < SIDES; i++) {
        Float at = ((Float *)&pos)[i >> 1];
        Float away = i & 1 ? 1.0F : -1.0F;

        wall(0, i, at + (away * 8.0F));
        wall(1, i, at + (away * (i < 3 ? 9.0F : 7.0F)));
        wall(2, i, at + (away * 1.0F));
        wall(3, i, at + (away * 10.1F));
    }
    world_objects[2].flags = WORLD_LIQUID;
    CHECK_INT(zero_find_sides(&found, &pos, 10.0F), TRUE);
    for (i = 0; i < SIDES; i++) {
        CHECK_INT(found.sides[i].found, TRUE);
        CHECK_NEAR(njAbs(found.sides[i].level - ((Float *)&pos)[i >> 1]),
                   i < 3 ? 8.0F : 7.0F, 0.001F);
    }
    world_count = 0;
    CHECK_INT(zero_find_sides(&found, &pos, 10.0F), FALSE);
    /* none within the radius */
    world_count = 1;
    CHECK_INT(zero_find_sides(&found, &pos, 7.9F), FALSE);
    CHECK_INT(zero_find_sides(&found, &pos, 8.0F), TRUE);
}

/* the walls, and what each does to Zero at (100, 200, 300) */
TEST(what_pushes_zero_out)
{
    static const int at_wall[SIDES] = {1, 1, 0, 0, 1, 1};
    int i;

    for (i = 0; i < SIDES; i++) {
        Float to[3] = {100.0F, 200.0F, 300.0F};
        Float away = i & 1 ? 1.0F : -1.0F;

        setup();
        memset(meshes, 0, sizeof meshes);
        place(&work.pos, to[0], to[1], to[2]);
        SPEED(&work).y = -1.0F;
        wall(0, i, to[i >> 1] + (away * 12.0F));
        work.flags = ZERO_AT_WALL | ZERO_ON_GROUND;
        zero_collide(&self);
        check_point(&work.pos, 100.0F, 200.0F, 300.0F);
        CHECK_INT(work.flags, 0);
        CHECK_FLOAT(SPEED(&work).y, -1.0F);
        wall(0, i, to[i >> 1] + (away * 9.0F));
        to[i >> 1] -= away * 3.0F;
        zero_collide(&self);
        check_point(&work.pos, to[0], to[1], to[2]);
        CHECK_INT(work.flags, at_wall[i]        ? ZERO_AT_WALL
                              : i == SIDE_BELOW ? ZERO_ON_GROUND
                                                : 0);
        CHECK_FLOAT(SPEED(&work).y, i == SIDE_BELOW   ? 0.5F
                                    : i == SIDE_ABOVE ? 0.0F
                                                      : -1.0F);
    }
    setup();
    work.pos.y = -3.5F;
    SPEED(&work).y = -3.0F;
    zero_collide(&self);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK_FLOAT(SPEED(&work).y, 1.0F);
}

/* a sight on its way from (0, 0, 0) at 5 a step along x */
static struct task *sight(void)
{
    struct task *task;

    setup();
    memset(meshes, 0, sizeof meshes);
    made = 0;
    task = task_create(TASK_WORK, 6, zero_sight_step);
    task->work->scl.x = 5.0F;
    zero_sight_out = TRUE;
    zero_sight_saw = 5;
    task->step(task);
    return task;
}

TEST(a_sight_flies)
{
    struct task *task = sight();
    int i;

    CHECK_INT(task->work->mode, SIGHT_FLY);
    CHECK_INT(task->work->collision->kind, COLLISION_OBJECT);
    CHECK_INT(registers, 0);
    for (i = 1; i < 30; i++) {
        task->step(task);
        CHECK_FLOAT(task->work->pos.x, i * 5.0F);
        CHECK_INT(registers, i);
    }
    CHECK_INT(kills, 0);
    CHECK_INT(zero_sight_out, TRUE);
    task->step(task);
    CHECK_INT(kills, 1);
    CHECK_INT(zero_sight_out, FALSE);
    CHECK_INT(zero_sight_saw, FALSE);
    CHECK_INT(registers, 29);
}

TEST(what_a_sight_meets)
{
    int i;

    for (i = 0; i < 10; i++) {
        struct task *task = sight();
        Bool ends = i == 0 || (i >= COLLISION_OBJECT && i <= COLLISION_RING);

        hit_task_by(task->work, i);
        task->step(task);
        CHECK_INT(kills, ends);
        CHECK_INT(zero_sight_out, !ends);
        CHECK_INT(zero_sight_saw, i == 0 ? TRUE : ends ? FALSE : 5);
    }
    for (i = 0; i < SIDES; i++) {
        struct task *task = sight();
        Float at = 100.0F * ((i >> 1) + 1);

        place(&task->work->pos, 100.0F, 200.0F, 300.0F);
        task->work->scl.x = 0.0F;
        world_count = 2;
        wall(1, i, at - 5.0F);
        task->step(task);
        CHECK_INT(kills, 0);
        check_point(&listed, 100.0F, 200.0F, 300.0F);
        CHECK_FLOAT(listed_radius, 5.0F);
        wall(1, i, at + 4.9F);
        task->step(task);
        CHECK_INT(kills, 1);
        CHECK_INT(zero_sight_out, FALSE);
        CHECK_INT(zero_sight_saw, FALSE);
    }
}

TEST(when_zero_spots_amy)
{
    setup();
    made = 0;
    zero_sight_saw = TRUE;
    drum = TRUE;
    CHECK_INT(zero_look_for_amy(&self), FALSE);
    drum = FALSE;
    zero_blind();
    CHECK_INT(zero_look_for_amy(&self), FALSE);
    CHECK_INT(made, 0);
    zero_clear_request();
    place(&AMY->pos, -30.0F, 35.0F, 0.0F);
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    CHECK_INT(made, 1);
    CHECK_INT(zero_sight_out, TRUE);
    CHECK_PTR(tasks[0].step, zero_sight_step);
    check_point(&works[0].pos, 0.0F, 0.0F, 0.0F);
    check_point(&works[0].scl, -3.0F, 4.0F, 0.0F);
    /* one at a time */
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    CHECK_INT(made, 1);
    zero_sight_saw = FALSE;
    CHECK_INT(zero_look_for_amy(&self), FALSE);
    amy_doing = AMY_RECOILING;
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    place(&AMY->pos, -149.0F, -5.0F, 0.0F);
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    AMY->pos.x = -151.0F;
    CHECK_INT(zero_look_for_amy(&self), FALSE);
    AMY->pos.x = -149.0F;
    zero_sight_saw = TRUE;
    amy_doing = AMY_BALANCING;
    CHECK_INT(zero_look_for_amy(&self), FALSE);
    amy_doing = 0;
    /* 100 degrees to a side */
    place(&AMY->pos, 0.0F, -5.0F, 50.0F);
    work.ang.y = 0x4000 - (99 * 0x10000 / 360);
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    work.ang.y = 0x4000 - (101 * 0x10000 / 360);
    CHECK_INT(zero_look_for_amy(&self), FALSE);
    /* with no way to look, and no task to look by */
    place(&AMY->pos, 0.0F, -5.0F, 0.0F);
    work.ang.y = 0x8000;
    zero_sight_out = FALSE;
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    check_point(&works[1].scl, 5.0F, 0.0F, 0.0F);
    zero_sight_out = FALSE;
    room = 0;
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    CHECK_INT(zero_sight_out, FALSE);
}

/* Zero at (1, 2, 3), turned a quarter turn */
static void pose(int mode, int action)
{
    enter(mode, action);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.y = 0x4000;
    zero_anim.frame = 5.0F;
    zero_bob_object.evalflags = 0;
    zero_bob_object.pos[1] = 9.0F;
    draws = 0;
}

static void check_drawn(int at, const void *what, Float frame)
{
    CHECK_PTR(drawn[at].what, what);
    CHECK_FLOAT(drawn[at].frame, frame);
    CHECK_PTR(drawn[at].texlist, &zero_texlist);
    check_point(&drawn[at].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[at].x, 0.0F, 0.0F, -1.0F);
    CHECK_INT(untimed, 0);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(how_zero_draws)
{
    pose(ZERO_WALK, ZERO_ACT_WALK);
    zero_draw(&self);
    CHECK_INT(draws, 1);
    check_drawn(0, &zero_walk_action, 5.0F);
    CHECK_INT(simples, 0);
    CHECK_INT(saves, 1);
    CHECK_INT(restores, 1);
    CHECK_INT(attr_or, 0);
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    CHECK_FLOAT(drawn[0].material[2], 0.0F);
    /* the walk bobs */
    CHECK_INT(zero_bob_object.evalflags & NJD_EVAL_UNIT_POS, 0);
    CHECK_FLOAT(zero_bob_object.pos[1], 1.0F);
    zero_anim.frame = 13.0F;
    zero_draw(&self);
    CHECK_FLOAT(zero_bob_object.pos[1], -1.0F);
    /* seen through, and hurt */
    ALPHA(&work) = 0.75F;
    zero_damage = 1.0F;
    zero_draw(&self);
    check_drawn(2, &zero_walk_action, 13.0F);
    CHECK_INT(simples, 1);
    CHECK_INT(attr_or, NJD_FLAG_USE_ALPHA);
    CHECK_INT(attr_and, 0);
    CHECK_FLOAT(drawn[2].material[0], -0.25F);
    CHECK_FLOAT(drawn[2].material[1], 0.0F);
    CHECK_FLOAT(drawn[2].material[2], -0.4F);
    CHECK_FLOAT(drawn[2].material[3], -0.4F);
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[2], 0.0F);
    /* as it blends */
    zero_anim.state = PLAYER_ANIM_BLENDING;
    zero_anim.blend = &blended;
    zero_draw(&self);
    check_drawn(3, &blended, 13.0F);
    CHECK_INT(simples, 2);
    zero_damage = 0.0F;
    zero_draw(&self);
    check_drawn(4, &blended, 13.0F);
    CHECK_INT(simples, 2);
}

TEST(when_zero_bobs)
{
    static const int modes[4][3] = {{ZERO_WALK, ZERO_ACT_WALK, TRUE},
                                    {ZERO_STILL, ZERO_ACT_STAND, TRUE},
                                    {ZERO_FALL, ZERO_ACT_STAND, FALSE},
                                    {ZERO_AIM, ZERO_ACT_AIM, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        pose(modes[i][0], modes[i][1]);
        zero_draw(&self);
        CHECK_INT(!(zero_bob_object.evalflags & NJD_EVAL_UNIT_POS),
                  modes[i][2]);
        CHECK_FLOAT(zero_bob_object.pos[1], modes[i][2] ? 1.0F : 9.0F);
    }
}

TEST(an_events_motions_draw_zero)
{
    struct event_motion motion;

    pose(ZERO_STILL, ZERO_ACT_STAND);
    work.event = &event;
    zero_draw(&self);
    check_drawn(0, &zero_stand_action, 5.0F);
    event.motions = &motion;
    zero_draw(&self);
    CHECK_INT(draws, 2);
    CHECK_INT(saves, 1);
    check_drawn(1, &event, 0.0F);
}

TEST(the_second_picture_of_zero)
{
    /* step 1 draws only a throw, and only where a frame's later steps do */
    pose(ZERO_THROW, ZERO_ACT_STAND);
    frame_step = 1;
    zero_draw(&self);
    CHECK_INT(draws, 0);
    CHECK_INT(begins, 0);
    frame_later_draws = TRUE;
    zero_draw(&self);
    CHECK_INT(draws, 1);
    check_drawn(0, &zero_stand_action, 5.0F);
    CHECK_INT(begins, 1);
    CHECK_FLOAT(zero_bob_object.pos[1], 9.0F);
    CHECK_INT(zero_bob_object.evalflags, 0);
    /* and then the pass draws none */
    frame_step = 0;
    frame_redrawing = TRUE;
    zero_draw(&self);
    CHECK_INT(draws, 1);
    frame_redrawing = FALSE;
    zero_draw(&self);
    CHECK_INT(draws, 2);
    CHECK_FLOAT(zero_bob_object.pos[1], 1.0F);
    frame_step = 1;
    work.mode = ZERO_REEL;
    zero_draw(&self);
    CHECK_INT(draws, 3);
    work.mode = ZERO_WALK;
    zero_draw(&self);
    CHECK_INT(draws, 3);
    /* the pass draws a reflection opaque, and puts all back */
    pose(ZERO_WALK, ZERO_ACT_WALK);
    frame_redrawing = TRUE;
    ALPHA(&work) = 0.5F;
    zero_draw(&self);
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    CHECK_FLOAT(ALPHA(&work), 0.5F);
    CHECK_FLOAT(zero_bob_object.pos[1], 9.0F);
    drawing = &self;
    zero_draw(&self);
    CHECK_FLOAT(drawn[1].material[0], -0.5F);
    CHECK_INT(draws, 2);
}

TEST(the_second_picture_of_the_beam)
{
    int i;

    for (i = 0; i < 6; i++) {
        pose(i == 1 ? ZERO_AIM : ZERO_BEAM,
             i == 2 ? ZERO_ACT_BEAM_END : ZERO_ACT_BEAM);
        zero_anim.frame = i == 3 ? 18.9F : 19.0F;
        zero_beam_length = i == 4 ? 0.0F : 1.0F;
        drawing = i == 5 ? NULL : &self;
        frame_redrawing = TRUE;
        zero_draw(&self);
        CHECK_INT(draws, i == 0 ? 2 : 1);
        if (i == 0) {
            CHECK_PTR(drawn[0].what, &zero_beam_line);
            CHECK_INT(blend_from, NJD_COLOR_BLENDING_SRCALPHA);
            CHECK_INT(blend_to, NJD_COLOR_BLENDING_ONE);
        }
    }
}

/* the beam from (0, 10, 0), past its start's offset */
static void beam_setup(void)
{
    enter(ZERO_BEAM, ZERO_ACT_BEAM);
    place(&eye_at, -4.5F, 15.0F, 0.0F);
    zero_anim.frame = 20.0F;
    place(&zero_beam_aim, -100.0F, 0.0F, 0.0F);
    zero_beam_unblocked = FALSE;
    memset(&zero_beam_last_start, 0, sizeof zero_beam_last_start);
    memset(&zero_beam_last_end, 0, sizeof zero_beam_last_end);
    made = draws = 0;
}

TEST(where_the_beam_starts)
{
    beam_setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.y = 0x4000;
    place(&eye_at, 5.5F, 15.0F, 0.0F); /* 10 along x, and 10 up */
    zero_beam(&self);
    check_point(&zero_beam_points[0], 1.0F, 12.0F, -7.0F);
    CHECK_PTR(posed, &zero_beam_action);
    CHECK_FLOAT(posed_frame, 20.0F);
    check_point(&zero_beam_last_start, 1.0F, 12.0F, -7.0F);
    CHECK_INT(_stack_size_, DEPTH);
    zero_anim.state = PLAYER_ANIM_BLENDING;
    zero_anim.blend = &blended;
    zero_beam(&self);
    CHECK_PTR(posed, &blended);
}

TEST(how_the_beams_aim_drifts)
{
    beam_setup();
    place(&AMY->pos, -100.0F, 0.0F, 0.0F);
    place(&zero_beam_aim, -110.0F, -10.0F, -10.0F);
    zero_beam(&self);
    check_point(&zero_beam_drift, 0.01F, 0.01F, 0.01F);
    CHECK_NEAR(zero_beam_drift.x, 0.01F, 0.0001F);
    CHECK_NEAR(zero_beam_aim.y, -9.99F, 0.0001F);
    CHECK_INT(zero_beam_turn_timer, 16);
    place(&zero_beam_drift, 0.995F, 0.995F, 0.995F);
    zero_beam(&self);
    CHECK_FLOAT(zero_beam_drift.x, 1.0F);
    CHECK_FLOAT(zero_beam_drift.y, 1.0F);
    CHECK_FLOAT(zero_beam_drift.z, 1.0F);
    place(&zero_beam_aim, -90.0F, 10.0F, 10.0F);
    place(&zero_beam_drift, 0.0F, 0.0F, 0.0F);
    zero_beam(&self);
    CHECK_NEAR(zero_beam_drift.x, -0.01F, 0.0001F);
    CHECK_NEAR(zero_beam_drift.y, -0.01F, 0.0001F);
    CHECK_NEAR(zero_beam_drift.z, -0.01F, 0.0001F);
    CHECK_NEAR(zero_beam_aim.x, -90.01F, 0.001F);
    CHECK_NEAR(zero_beam_aim.z, 9.99F, 0.001F);
    place(&zero_beam_drift, -0.995F, -0.995F, -0.995F);
    zero_beam(&self);
    CHECK_FLOAT(zero_beam_drift.x, -1.0F);
    CHECK_FLOAT(zero_beam_drift.y, -1.0F);
    CHECK_FLOAT(zero_beam_drift.z, -1.0F);
    /* now and then it turns to her middle */
    zero_beam_turn_timer = 2;
    zero_beam(&self);
    CHECK_INT(zero_beam_turn_timer, 1);
    place(&zero_beam_aim, -106.0F, 5.0F, -8.0F);
    rolls(UNIT / 2, UNIT / 2, UNIT / 2);
    zero_beam(&self);
    CHECK_INT(zero_beam_turn_timer, 25);
    CHECK_NEAR(zero_beam_drift.x, 0.6F, 0.0001F);
    CHECK_NEAR(zero_beam_drift.y, 0.0F, 0.0001F);
    CHECK_NEAR(zero_beam_drift.z, 0.8F, 0.0001F);
    place(&zero_beam_aim, -100.0F, 5.0F, 0.0F);
    zero_beam_turn_timer = 1;
    zero_beam(&self);
    CHECK_FLOAT(zero_beam_drift.x, 0.0F);
    CHECK_FLOAT(zero_beam_drift.z, 0.0F);
}

/* a beam along -x at a height of 10, from (0, 10, 0), its aim held */
static void beam_level(Float length)
{
    beam_setup();
    place(&AMY->pos, 1000.0F, 5.0F, 0.0F);
    place(&zero_beam_aim, -500.0F, 10.0F, 0.0F);
    zero_beam_length = length;
    memset(meshes, 0, sizeof meshes);
}

TEST(the_beam_grows)
{
    beam_level(0.0F);
    zero_beam(&self);
    CHECK_FLOAT(zero_beam_length, 1.0F);
    check_point(&zero_beam_points[1], -1.0F, 10.0F, 0.0F);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &zero_beam_line);
    CHECK_INT(blend_from, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blend_to, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(zero_beam_colors[1].argb.a, 253);
    CHECK_INT(made, 0); /* no sweep yet */
    CHECK_INT(rays, 1);
    CHECK_FLOAT(ray.length, 1.0F);
    check_point(&ray.origin, 0.0F, 10.0F, 0.0F);
    check_point(&ray.dir, -1.0F, 0.0F, 0.0F);
    zero_beam(&self);
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_sweep_step);
    check_point(&works[0].pos, 0.0F, 10.0F, 0.0F);
    check_point(&works[0].scl, -2.0F, 10.0F, 0.0F);
    check_point(&SWEEP_VARS(&works[0])->last_end, -1.0F, 10.0F, 0.0F);
    CHECK_INT(works[0].ang.x | works[0].ang.y | works[0].ang.z, 0);
    /* the start's own move goes along, in 65536ths */
    place(&zero_beam_last_start, 1.0F, 12.0F, 3.0F);
    zero_beam(&self);
    CHECK_NEAR(works[1].ang.x, 0x10000, 8);
    CHECK_NEAR(works[1].ang.y, 0x20000, 8);
    CHECK_NEAR(works[1].ang.z, 0x30000, 8);
    zero_beam_length = 74.0F;
    zero_beam(&self);
    CHECK_NEAR(zero_beam_colors[1].argb.a, 127, 1);
    zero_beam_length = 149.5F;
    draws = 0;
    frame_step = 1;
    zero_beam(&self);
    CHECK_FLOAT(zero_beam_length, 150.0F);
    CHECK_INT(draws, 0);
    CHECK_INT(zero_beam_colors[1].argb.a, 0);
    /* its aim at its own start */
    place(&zero_beam_drift, 0.0F, 0.0F, 0.0F);
    zero_beam_turn_timer = 1;
    place(&zero_beam_aim, 0.0F, 10.0F, 0.0F);
    place(&AMY->pos, 0.0F, 5.0F, 0.0F);
    zero_beam(&self);
    check_point(&zero_beam_dir, 1.0F, 0.0F, 0.0F);
}

TEST(the_beam_scorches_the_world)
{
    beam_level(50.0F);
    ray_meets = TRUE;
    place(&ray_hit, -30.0F, 10.0F, 0.0F);
    place(&zero_beam_last_end, -30.0F, 10.0F, 1.0F);
    room = 0;
    zero_beam(&self); /* its first hit */
    CHECK_INT(zero_beam_hit, TRUE);
    check_point(&zero_beam_points[1], -30.0F, 10.0F, 0.0F);
    CHECK_INT(zero_beam_colors[1].argb.a, 204);
    room = TASKS;
    ray_hit.z = 4.9F;
    zero_beam(&self);
    CHECK_INT(made, 2);
    CHECK_PTR(tasks[0].step, zero_scorch_step);
    check_point(&works[0].pos, -30.0F, 10.0F, 4.9F);
    check_point(&works[0].scl, -30.0F, 10.0F, 0.0F);
    CHECK_PTR(tasks[1].step, zero_sweep_step);
    ray_hit.z = 10.0F;
    made = 0;
    zero_beam(&self);
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_sweep_step);
    ray_meets = FALSE;
    zero_beam(&self);
    CHECK_INT(zero_beam_hit, FALSE);
    /* in some acts it passes through */
    zero_beam_unblocked = ray_meets = zero_beam_hit = TRUE;
    rays = 0;
    place(&zero_beam_aim, -500.0F, 10.0F, 0.0F);
    zero_beam(&self);
    CHECK_INT(rays, 0);
    CHECK_INT(zero_beam_hit, FALSE);
    check_point(&zero_beam_points[1], -55.0F, 10.0F, 0.0F);
}

TEST(when_the_beam_locks_on)
{
    /* her middle at (x, 10, z), by a beam of 41 */
    static const Float at[6][3] = {{-20.0F, 3.9F, TRUE}, {-20.0F, 4.1F, FALSE},
                                   {-43.9F, 0.0F, TRUE}, {-44.1F, 0.0F, FALSE},
                                   {3.9F, 0.0F, TRUE},   {4.1F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        beam_level(40.0F);
        place(&AMY->pos, at[i][0], 5.0F, at[i][1]);
        zero_beam(&self);
        CHECK_INT(zero_locked, (int)at[i][2]);
        CHECK_INT(made, at[i][2] ? 2 : 1);
        CHECK_INT(sounds, at[i][2] ? 1 : 0);
        if (at[i][2]) {
            CHECK_PTR(tasks[1].step, zero_marker_step);
            CHECK_INT(sound_last, SE_LOCK);
            zero_beam(&self);
            CHECK_INT(made, 3);
        }
    }
}

TEST(a_sweep_fades)
{
    struct task *task;
    struct task_work *of;
    int i;

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_sweep_step);
    of = task->work;
    place(&of->pos, 1.0F, 2.0F, 3.0F);
    place(&of->scl, 1.0F, 2.0F, 78.0F);
    place(&SWEEP_VARS(of)->last_end, 31.0F, 2.0F, 3.0F);
    of->ang.x = 0x10000;
    of->ang.y = 0x20000;
    of->ang.z = 0x30000;
    task->step(task);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &zero_sweep_quad);
    CHECK_INT(blend_from, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blend_to, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(zero_sweep_colors[0].argb.a, 168);
    CHECK_NEAR(zero_sweep_colors[1].argb.a, 84, 1);
    CHECK_NEAR(zero_sweep_colors[2].argb.a, 115, 1);
    CHECK_INT(zero_sweep_colors[3].argb.a, 144);
    check_point(&zero_sweep_points[0], 1.0F, 2.0F, 3.0F);
    check_point(&zero_sweep_points[1], 1.0F, 2.0F, 78.0F);
    check_point(&zero_sweep_points[2], 31.0F, 2.0F, 3.0F);
    check_point(&zero_sweep_points[3], 2.0F, 4.0F, 6.0F);
    CHECK_INT(leaves, 1);
    frame_step = 1;
    task->step(task);
    CHECK_INT(draws, 1);
    CHECK_INT(leaves, 1);
    frame_later_draws = TRUE;
    task->step(task);
    CHECK_INT(draws, 2);
    CHECK_INT(zero_sweep_colors[0].argb.a, 120);
    CHECK_INT(leaves, 1);
    CHECK_INT(untimed, 0);
    CHECK_INT(begins, 2);
    for (i = 3; i < 7; i++) {
        task->step(task);
    }
    CHECK_INT(kills, 0);
    CHECK_INT(draws, 6);
    task->step(task);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 6);
}

TEST(a_scorch_fades)
{
    struct task *task;
    int i;

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_scorch_step);
    place(&task->work->pos, 1.0F, 2.0F, 3.0F);
    place(&task->work->scl, 4.0F, 5.0F, 6.0F);
    task->step(task);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &zero_scorch_line);
    CHECK_INT(zero_scorch_colors[0].argb.a, 249);
    CHECK_INT(zero_scorch_colors[1].argb.a, 243);
    check_point(&zero_scorch_points[0], 1.0F, 2.0F, 3.0F);
    check_point(&zero_scorch_points[1], 4.0F, 5.0F, 6.0F);
    CHECK_INT(leaves, 1);
    frame_step = 1;
    task->step(task);
    CHECK_INT(draws, 1);
    frame_later_draws = TRUE;
    task->step(task);
    CHECK_INT(draws, 2);
    CHECK_INT(leaves, 1);
    CHECK_INT(untimed, 0);
    for (i = 3; i < 44; i++) {
        task->step(task);
    }
    CHECK_INT(kills, 0);
    CHECK_INT(zero_scorch_colors[1].argb.a, 0);
    task->step(task);
    CHECK_INT(kills, 1);
}

static void check_marker(int alpha, int red, int green, int blue, Float size)
{
    int i;

    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &zero_marker_faces);
    CHECK_INT(blend_from, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    check_point(&drawn[0].at, zero_lock_pos.x, zero_lock_pos.y,
                zero_lock_pos.z);
    CHECK_NEAR(njScalor(&drawn[0].x), size, 0.001F);
    CHECK_NEAR(njScalor(&drawn[0].y), size, 0.001F);
    CHECK_NEAR(njScalor(&drawn[0].z), size, 0.001F);
    for (i = 0; i < 5; i++) {
        CHECK_INT(zero_marker_colors[i].argb.a, alpha);
        CHECK_INT(zero_marker_colors[i].argb.r, red);
        CHECK_INT(zero_marker_colors[i].argb.g, green);
        CHECK_INT(zero_marker_colors[i].argb.b, blue);
    }
    CHECK_INT(_stack_size_, DEPTH);
    CHECK_INT(untimed, 0);
    draws = 0;
}

TEST(the_locks_marker)
{
    struct task *task;
    struct task_work *of;
    Float size;
    Float grow = 1.0F;
    int i;

    setup();
    made = 0;
    zero_locked = TRUE;
    place(&zero_lock_pos, 1.0F, 2.0F, 3.0F);
    task = task_create(TASK_WORK, 6, zero_marker_step);
    of = task->work;
    task->step(task);
    CHECK_INT(of->ang.x, 0);
    CHECK_INT(of->ang.y, 0x5555);
    check_marker(255, 255, 255, 0, 100.0F);
    in_event = TRUE;
    task->step(task);
    check_point(&zero_lock_pos, 1.0F, 2.0F, 3.0F);
    check_marker(160, 255, 8, 0, 80.0F);
    CHECK_INT(of->ang.x, 0x200);
    CHECK_INT(of->ang.y, 0x5755);
    in_event = FALSE;
    of->scl.x = 9.0F;
    task->step(task);
    check_point(&zero_lock_pos, -100.0F, 5.0F, 0.0F);
    check_marker(160, 255, 16, 0, 8.0F);
    CHECK_INT(of->mode, MARKER_LOCK);
    of->ang.x = 0x4000 - 0x200;
    of->ang.y = 0x4000 - 0x200;
    zero_hand_state = ZERO_HAND_READY;
    task->step(task);
    CHECK_INT(of->mode, MARKER_WIND_UP);
    /* turned about x, then its own y */
    CHECK_NEAR(drawn[0].x.y, 10.0F, 0.001F);
    CHECK_NEAR(drawn[0].y.z, 10.0F, 0.001F);
    check_marker(160, 255, 0, 0, 10.0F);
    AMY->pos.x = -50.0F;
    task->step(task);
    CHECK_INT(of->ang.x, 0x4600);
    CHECK_INT(of->ang.y, 0x4600);
    check_marker(160, 255, 0, 0, 10.0F);
    CHECK_FLOAT(zero_lock_pos.x, -100.0F); /* it follows her no more */
    zero_locked = FALSE;
    task->step(task);
    CHECK_INT(of->mode, MARKER_LOST);
    draws = 0;
    for (i = 0; i < 30; i++) {
        CHECK_INT(of->mode, MARKER_LOST);
        task->step(task);
        check_marker(160, 64, 64, 255, 10.0F);
    }
    CHECK_INT(of->mode, MARKER_SWELL);
    size = 10.0F;
    for (i = 0;; i++) {
        grow -= 0.1F;
        size += grow;
        task->step(task);
        if (size < 0.01F) {
            break;
        }
        CHECK_INT(kills, 0);
        check_marker(160, 64, 64, 255, size);
    }
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
    /* lost as it locks */
    zero_locked = FALSE;
    of->mode = MARKER_LOCK;
    zero_hand_state = ZERO_HAND_HOME;
    task->step(task);
    CHECK_INT(of->mode, MARKER_LOST);
    CHECK_INT(TASK_TIMER(of), 30);
    draws = 0;
    frame_step = 1;
    task->step(task);
    CHECK_INT(draws, 0);
    CHECK_INT(TASK_TIMER(of), 29);
    frame_later_draws = TRUE;
    task->step(task);
    check_marker(160, 64, 64, 255, 8.0F);
}

TEST(the_end_of_the_arm)
{
    enter(ZERO_WIND_UP, ZERO_ACT_THROW);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.y = 0x4000;
    place(&arm_at, 10.0F, 20.0F, 0.0F);
    zero_anim.frame = 7.0F;
    zero_find_arm_end(&self);
    check_point(&zero_arm_end, 1.0F, 22.0F, -7.0F);
    CHECK_PTR(posed, &zero_throw_action);
    CHECK_FLOAT(posed_frame, 7.0F);
    zero_anim.state = PLAYER_ANIM_BLENDING;
    zero_anim.blend = &blended;
    zero_find_arm_end(&self);
    CHECK_PTR(posed, &blended);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(zero_throws_its_hand)
{
    int i;

    enter(ZERO_WIND_UP, ZERO_ACT_THROW);
    made = 0;
    zero_locked = TRUE;
    place(&arm_at, 1.0F, 2.0F, 3.0F);
    place(&zero_lock_pos, 1.0F, 2.0F, 3.0F);
    CHECK_INT(zero_hand_launch(&self), ZERO_HAND_UNTHROWN);
    CHECK_INT(zero_hand_state, ZERO_HAND_UNTHROWN);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(made, 0);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    place(&zero_lock_pos, 1.0F, 7.0F, 13.0F);
    zero_hand_pitch = 5;
    CHECK_INT(zero_hand_launch(&self), ZERO_HAND_OUT);
    CHECK_INT(zero_hand_state, ZERO_HAND_OUT);
    check_point(&zero_hand_pos, 1.0F, 2.0F, 3.0F);
    check_point(&zero_hand_speed, 0.0F, 20.0F, 40.0F);
    check_angle(zero_hand_ang_y, 0xc000);
    CHECK_INT(zero_hand_pitch, 0);
    for (i = 0; i < CHAIN_POINTS; i++) {
        check_point(&zero_chain[i], 1.0F, 2.0F, 3.0F);
    }
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_hand_shadow_step);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, 0);
    check_point(&own_shapes[1].center, 1.0F, 2.0F, 3.0F);
}

/* a link's model runs 10 along -x */
TEST(a_link_spans_its_ends)
{
    static const NJS_POINT3 spans[8] = {
        {-20.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 5.0F},  {3.0F, 4.0F, 0.0F},
        {3.0F, -4.0F, 0.0F},  {0.0F, 10.0F, 0.0F}, {0.0F, -10.0F, 0.0F},
        {5.0F, 6.0F, -7.0F},  {-5.0F, -6.0F, 7.0F}};
    NJS_POINT3 from = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 to;
    int i;

    for (i = 0; i < 8; i++) {
        setup();
        place(&to, 1.0F + spans[i].x, 2.0F + spans[i].y, 3.0F + spans[i].z);
        zero_draw_link(&from, &to);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].what, &zero_link_object);
        CHECK_PTR(drawn[0].texlist, &zero_texlist);
        check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
        check_point(&(NJS_POINT3){drawn[0].x.x * -10.0F, drawn[0].x.y * -10.0F,
                                  drawn[0].x.z * -10.0F},
                    spans[i].x, spans[i].y, spans[i].z);
        CHECK_NEAR(njScalor(&drawn[0].y), 1.0F, 0.001F);
        CHECK_NEAR(njScalor(&drawn[0].z), 1.0F, 0.001F);
        CHECK_INT(_stack_size_, DEPTH);
    }
}

TEST(the_chain_and_the_hand)
{
    int i;

    setup();
    for (i = 0; i < CHAIN_POINTS; i++) {
        place(&zero_chain[i], i * 10.0F, 0.0F, 0.0F);
    }
    place(&zero_arm_end, 180.0F, 0.0F, 0.0F);
    zero_draw_chain();
    CHECK_INT(draws, CHAIN_POINTS);
    for (i = 0; i < CHAIN_POINTS; i++) {
        check_point(&drawn[i].at, i * 10.0F, 0.0F, 0.0F);
        CHECK_NEAR(drawn[i].x.x, i == 15 ? -3.0F : -1.0F, 0.001F);
    }
    draws = 0;
    place(&zero_hand_pos, 1.0F, 2.0F, 3.0F);
    place(&zero_hand_speed, 0.0F, 0.0F, 7.0F);
    zero_hand_ang_y = 0x4000;
    zero_hand_pitch = 0x4000;
    zero_draw_hand();
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, zero_claw0_object);
    CHECK_PTR(drawn[0].texlist, &zero_texlist);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].x, 0.0F, -1.0F, 0.0F);
    check_point(&drawn[0].y, 0.0F, 0.0F, 1.0F);
    check_point(&drawn[0].z, -1.0F, 0.0F, 0.0F);
    CHECK_INT(hidden(), 4);
    /* dust each 3 back along its way */
    CHECK_INT(dusts, 3);
    for (i = 0; i < 3; i++) {
        check_point(&dust[i].pos, 1.0F, 2.0F, 3.0F - (i * 3.0F));
        check_point(&dust[i].speed, 0.0F, 0.0F, -3.0F);
        CHECK_FLOAT(dust[i].scale, 1.0F);
    }
    dusts = 0;
    place(&zero_hand_speed, 0.0F, 0.0F, 0.0F);
    zero_draw_hand();
    CHECK_INT(dusts, 0);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(what_keeps_the_hand_clear)
{
    int i;

    setup();
    memset(meshes, 0, sizeof meshes);
    for (i = 0; i < SIDES; i++) {
        Float to[3] = {100.0F, 200.0F, 300.0F};
        Float away = i & 1 ? 1.0F : -1.0F;
        NJS_POINT3 pos = {100.0F, 200.0F, 300.0F};

        memset(meshes, 0, sizeof meshes);
        zero_keep_clear(&pos, 8.0F);
        check_point(&pos, 100.0F, 200.0F, 300.0F);
        wall(0, i, to[i >> 1] + (away * 5.0F));
        to[i >> 1] -= away * 3.0F;
        zero_keep_clear(&pos, 8.0F);
        check_point(&pos, to[0], to[1], to[2]);
        zero_keep_clear(&pos, 8.0F);
        check_point(&pos, to[0], to[1], to[2]);
    }
}

/* the hand 50 along x from the arm's end at (0, 50, 0), at 4 a step */
static void fly_setup(void)
{
    int i;

    enter(ZERO_THROW, ZERO_ACT_THROW);
    memset(meshes, 0, sizeof meshes);
    place(&arm_at, 0.0F, 50.0F, 0.0F);
    place(&zero_hand_pos, 50.0F, 50.0F, 0.0F);
    place(&zero_hand_speed, 4.0F, 0.0F, 0.0F);
    place(&zero_lock_pos, 150.0F, 50.0F, 0.0F);
    for (i = 0; i < CHAIN_POINTS; i++) {
        place(&zero_chain[i], 10.0F + i, 40.0F, 5.0F);
    }
    VARS(&work)->timer = 9;
}

static void check_chain(void)
{
    int i;

    check_point(&zero_chain[0], zero_hand_pos.x, zero_hand_pos.y,
                zero_hand_pos.z);
    for (i = 1; i < CHAIN_POINTS; i++) {
        check_point(&zero_chain[i], (9.0F + i) * 0.85F, 41.5F, 4.25F);
    }
    /* the chain and the hand */
    CHECK_INT(draws, CHAIN_POINTS + 1);
}

TEST(the_hand_flies)
{
    fly_setup();
    zero_hand_pitch = zero_hand_ang_y = 5;
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    CHECK_INT(zero_hand_state, ZERO_HAND_FLYING);
    check_point(&zero_hand_pos, 54.0F, 50.0F, 0.0F);
    check_point(&own_shapes[1].center, 54.0F, 50.0F, 0.0F);
    check_angle(zero_hand_ang_y, 0);
    check_angle(zero_hand_pitch, 0);
    check_chain();
    /* it turns to the lock */
    fly_setup();
    place(&zero_lock_pos, 50.0F, 150.0F, 0.0F);
    zero_hand_fly(&self);
    CHECK_NEAR(zero_hand_speed.x, 3.9130F, 0.001F);
    CHECK_NEAR(zero_hand_speed.y, 0.8300F, 0.001F);
    check_angle(zero_hand_pitch, -2180);
    fly_setup();
    place(&zero_lock_pos, 50.0F, 50.0F, 100.0F);
    zero_hand_fly(&self);
    CHECK_NEAR(zero_hand_speed.x, 3.9130F, 0.001F);
    CHECK_NEAR(zero_hand_speed.z, 0.8300F, 0.001F);
    check_angle(zero_hand_ang_y, -2180);
    check_angle(zero_hand_pitch, 0);
    /* with no speed, and at the lock */
    fly_setup();
    place(&zero_hand_speed, 0.0F, 0.0F, 0.0F);
    place(&zero_hand_pos, 10.0F, 50.0F, 0.0F);
    zero_lock_pos = zero_hand_pos;
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    check_point(&zero_hand_speed, 4.0F, 0.0F, 0.0F);
    check_point(&zero_hand_pos, 14.0F, 50.0F, 0.0F);
    /* a wall stops it */
    fly_setup();
    wall(0, SIDE_PLUS_X, 57.0F);
    zero_hand_fly(&self);
    check_point(&zero_hand_pos, 49.0F, 50.0F, 0.0F);
}

TEST(how_the_hands_flight_ends)
{
    fly_setup();
    place(&zero_lock_pos, 500.0F, 50.0F, 0.0F);
    place(&zero_hand_pos, 195.9F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    draws = 0;
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_BACK);
    CHECK_INT(zero_hand_state, ZERO_HAND_BACK);
    CHECK_INT(draws, 0);
    /* past the lock, once 20 out */
    fly_setup();
    place(&zero_lock_pos, 15.0F, 50.0F, 0.0F);
    place(&zero_hand_pos, 15.0F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_MISSED);
    CHECK_INT(zero_hand_state, ZERO_HAND_MISSED);
    fly_setup();
    place(&zero_lock_pos, 55.0F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    /* at Amy's middle */
    fly_setup();
    place(&AMY->pos, 59.1F, 45.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    fly_setup();
    place(&AMY->pos, 58.9F, 45.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_CAUGHT);
    CHECK_INT(zero_hand_state, ZERO_HAND_CAUGHT);
}

TEST(the_hand_comes_back)
{
    fly_setup();
    hide_hand();
    place(&zero_hand_speed, -4.0F, 0.0F, 0.0F);
    zero_hand_ang_y = 0x1000;
    zero_hand_pitch = 0x1000;
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_BACK);
    CHECK_INT(zero_hand_state, ZERO_HAND_BACK);
    check_point(&zero_hand_pos, 46.0F, 50.0F, 0.0F);
    check_point(&own_shapes[1].center, 46.0F, 50.0F, 0.0F);
    CHECK_INT(VARS(&work)->timer, 8);
    CHECK_INT(zero_hand_ang_y, 0x1000);
    check_chain();
    /* it turns round */
    fly_setup();
    place(&zero_hand_pos, 0.0F, 50.0F, 50.0F);
    zero_hand_return(&self);
    CHECK_NEAR(zero_hand_speed.x, 3.9130F, 0.001F);
    CHECK_NEAR(zero_hand_speed.z, -0.8300F, 0.001F);
    /* slow and level near home */
    fly_setup();
    place(&zero_hand_speed, -4.0F, 0.0F, 0.0F);
    place(&zero_hand_pos, 29.9F, 50.0F, 0.0F);
    zero_hand_ang_y = 0x7000;
    zero_hand_pitch = 0x1000;
    zero_hand_return(&self);
    check_point(&zero_hand_pos, 28.9F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_ang_y, 0x7400);
    CHECK_INT(zero_hand_pitch, 0xc00);
    place(&zero_hand_pos, 1.6F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_BACK);
    CHECK_INT(hidden(), 4);
    own_shapes[1].flags &= ~SHAPE_OFF;
    place(&zero_hand_pos, 1.4F, 50.0F, 0.0F);
    draws = 0;
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_HOME);
    CHECK_INT(zero_hand_state, ZERO_HAND_HOME);
    CHECK_INT(hidden(), 0);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(draws, 0);
    CHECK_INT(sound_ends, 1);
    /* or out of time */
    fly_setup();
    VARS(&work)->timer = 2;
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_BACK);
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_HOME);
    /* from the arm's end, with no speed */
    fly_setup();
    place(&zero_hand_speed, 0.0F, 0.0F, 0.0F);
    place(&zero_hand_pos, 0.0F, 50.0F, 0.0F);
    zero_hand_return(&self);
    check_point(&zero_hand_speed, 1.0F, 0.0F, 0.0F);
}

TEST(the_hands_shadow)
{
    struct task *task;

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_hand_shadow_step);
    zero_hand_state = ZERO_HAND_FLYING;
    place(&zero_hand_pos, 1.0F, 20.0F, 3.0F);
    zero_hand_ang_y = 0x4000;
    zero_hand_speed.y = -2.0F;
    floor_y = 15.0F; /* 5 under the hand */
    shadows = 0;
    task->step(task);
    check_point(&task->work->pos, 1.0F, 20.0F, -7.0F);
    CHECK_INT(shadows, 1);
    CHECK_FLOAT(shadow_scale, 1.0F);
    CHECK_FLOAT(zero_hand_pos.y, 20.0F);
    CHECK_FLOAT(zero_hand_speed.y, -2.0F);
    zero_hand_ang_y = 0;
    floor_y = 20.0F;
    task->step(task);
    check_point(&task->work->pos, 11.0F, 20.0F, 3.0F);
    CHECK_FLOAT(zero_hand_pos.y, 20.0F);
    floor_y = 16.0F;
    task->step(task);
    CHECK_FLOAT(zero_hand_pos.y, 21.0F);
    CHECK_FLOAT(zero_hand_speed.y, 0.0F);
    CHECK_INT(kills, 0);
    zero_hand_state = ZERO_HAND_HOME;
    shadows = 0;
    task->step(task);
    CHECK_INT(kills, 1);
    CHECK_INT(shadows, 0);
}

static void check_mark(NJS_SPRITE *sprite, int frame, Float x, Float y, Float z)
{
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, sprite);
    CHECK_FLOAT(drawn[0].frame, (Float)frame);
    CHECK_PTR(drawn[0].texlist, &zero_texlist);
    check_point(&drawn[0].at, x, y, z);
    CHECK_INT(blend_from, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blend_to, NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_INT(_stack_size_, DEPTH);
    CHECK_INT(untimed, 0);
    draws = 0;
}

TEST(the_marks_show)
{
    static NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    int kind;

    for (kind = 0; kind < 2; kind++) {
        NJS_SPRITE *sprite = kind ? &zero_hirame_sprite : &zero_hatena_sprite;
        int i;

        setup();
        made = 0;
        room = 0;
        kind ? zero_show_hirame(&pos) : zero_show_hatena(&pos);
        CHECK_INT(made, 0);
        room = 1;
        kind ? zero_show_hirame(&pos) : zero_show_hatena(&pos);
        CHECK_INT(made, 1);
        zero_there = TRUE; /* it follows none */
        for (i = 1; i < 60; i++) {
            tasks[0].step(&tasks[0]);
            check_mark(sprite, i % 3, 1.0F, 2.0F, 3.0F);
        }
#ifdef SA_US
        tasks[0].draw(&tasks[0]);
        check_mark(sprite, 2, 1.0F, 2.0F, 3.0F);
        frame_step = 1;
        tasks[0].draw(&tasks[0]);
        CHECK_INT(draws, 0);
        frame_step = 0;
#endif
        CHECK_INT(kills, 0);
        tasks[0].step(&tasks[0]);
        CHECK_INT(kills, 1);
        CHECK_INT(draws, 0);
        /* a frame's later steps */
        TASK_TIMER(&works[0]) = 0;
        frame_step = 1;
        tasks[0].step(&tasks[0]);
        CHECK_INT(draws, 0);
        CHECK_INT(TASK_TIMER(&works[0]), 1);
        CHECK_INT(MARK_VARS(&works[0])->frame, 2);
        frame_later_draws = TRUE;
        tasks[0].step(&tasks[0]);
        CHECK_INT(MARK_VARS(&works[0])->frame, 2);
#ifdef SA_US
        CHECK_INT(draws, 0); /* the US draw is for step 0 alone */
#else
        CHECK_INT(draws, kind);
#endif
    }
}

TEST(a_flash_follows_zero)
{
    struct task *task;

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_hirame_step);
    MARK_VARS(task->work)->follow = &work;
    zero_there = TRUE;
    place(&there, 1.0F, 2.0F, 3.0F);
    task->step(task);
    check_mark(&zero_hirame_sprite, 1, 1.0F, 17.0F, 3.0F);
    zero_there = FALSE; /* and stays where it left */
    task->step(task);
    check_mark(&zero_hirame_sprite, 2, 1.0F, 17.0F, 3.0F);
}

TEST(a_shock_wave_spreads)
{
    struct task *task;
    struct task_work *of;
    Float size;
    int i;

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_shock_step);
    of = task->work;
    place(&of->pos, 1.0F, 2.0F, 3.0F);
    place(&AMY->pos, 1.0F, 50.0F, 90.0F);
    shakes = 0;
    for (i = 1; i < 35; i++) {
        size = 1.0F + (i * 99.0F / 35.0F);
        draws = registers = 0;
        task->step(task);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].what, &zero_shock_object);
        CHECK_PTR(drawn[0].texlist, &zero_texlist);
        check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
        CHECK_INT(of->ang.y, i * 0x1000);
        CHECK_NEAR(drawn[0].x.x, size * 0.2F * njCos(i * 0x1000), 0.001F);
        CHECK_NEAR(drawn[0].x.z, size * -0.2F * njSin(i * 0x1000), 0.001F);
        CHECK_NEAR(njScalor(&drawn[0].z), size * 0.2F, 0.001F);
        CHECK_FLOAT(drawn[0].y.y, 1.0F);
        CHECK_INT(shock_material.attr_texId, i & 1 ? 21 : 22);
        CHECK_INT(registers, 1);
        CHECK_INT(shakes, i);
        check_point(&of->collision->shapes[0].center, 1.0F, 2.0F, 3.0F + size);
    }
    CHECK_FLOAT(of->collision->radius, 105.0F);
    CHECK_INT(of->collision->kind, COLLISION_OBJECT);
    CHECK_INT(_stack_size_, DEPTH);
    draws = 0;
#ifdef SA_US
    task->draw(task);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &zero_shock_object);
    draws = 0;
#endif
    CHECK_INT(kills, 0);
    task->step(task);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
}

TEST(a_shock_wave_between_steps)
{
    struct task *task;

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_shock_step);
    AMY->pos = task->work->pos; /* no way to her: its edge goes to x */
    task->step(task);
    check_point(&task->work->collision->shapes[0].center,
                1.0F + (99.0F / 35.0F), 0.0F, 0.0F);
    draws = 0;
    frame_step = 1;
    task->step(task);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 2);
    CHECK_INT(task->work->ang.y, 0x1000);
    frame_later_draws = TRUE;
    task->step(task);
    CHECK_INT(draws, 1);
    CHECK_INT(untimed, 0);
    CHECK_INT(task->work->ang.y, 0x1000);
    CHECK_INT(task->work->tick, 1);
#ifdef SA_US
    CHECK_NEAR(drawn[0].x.z / drawn[0].x.x, -0.41421F, 0.001F);
#else
    CHECK_NEAR(drawn[0].x.z / drawn[0].x.x, -0.66818F, 0.001F); /* half on */
#endif
}

TEST(zero_in_the_editor)
{
    enter(ZERO_WALK, ZERO_ACT_WALK);
    edit_mode = 1;
    zero_locked = TRUE;
    step();
    CHECK_FLOAT(ALPHA(&work), 0.5F);
    CHECK_INT(draws, 1);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(anim_steps, 0);
    CHECK_FLOAT(shadow_scale, 1.8F);
}

TEST(when_zero_ends)
{
    enter(ZERO_STILL, ZERO_ACT_STAND);
    place(&AMY->pos, -399.0F, -5.0F, 0.0F);
    step();
    CHECK_INT(zero_kills, 0);
    AMY->pos.x = -401.0F;
    step();
    CHECK_INT(zero_kills, 1);
    CHECK_INT(sound_ends, 1);
    CHECK_INT(draws, 0);
    player_work[0] = NULL;
    step();
    CHECK_INT(zero_kills, 2);
    CHECK_INT(sound_ends, 2);
}

TEST(zero_rests_through_an_event)
{
    enter(ZERO_WALK, ZERO_ACT_WALK);
    in_event = TRUE;
    VARS(&work)->timer = 9;
    step();
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
    CHECK_INT(VARS(&work)->timer, 9);
}

TEST(what_each_step_ends_with)
{
    enter(ZERO_STILL, ZERO_ACT_STAND);
    zero_blind();
    zero_push(&(NJS_VECTOR){1.0F, 1.0F, 1.0F});
    ALPHA(&work) = 0.5F;
    step();
    CHECK_INT(registers, 1);
    CHECK_PTR(registered, &work);
    CHECK_INT(anim_steps, 1);
    CHECK_NEAR(ALPHA(&work), 0.55F, 0.0001F);
    CHECK_INT(zero_request.blind, FALSE);
    CHECK_FLOAT(zero_request.push.x, 0.0F);
    CHECK_FLOAT(shadow_scale, 1.8F);
    /* past 1 */
    ALPHA(&work) = 0.97F;
    step();
    CHECK_FLOAT(ALPHA(&work), 1.0F);
}

/* a mirror's child: notes how opaque Zero is as it draws */
static Float child_alpha;

static void child_step(struct task *task)
{
    child_alpha = ALPHA(&work);
}

TEST(zeros_reflections_are_opaque)
{
    enter(ZERO_STILL, ZERO_ACT_STAND);
    task_create_child(TASK_WORK, child_step, &self);
    ALPHA(&work) = 0.5F;
    step();
    CHECK_FLOAT(child_alpha, 1.0F);
    CHECK_NEAR(ALPHA(&work), 0.55F, 0.0001F);
}

/* one step of a still Zero, seen by the camera from z: does it fade? */
static Bool fades(Float zero_x, Float zero_z)
{
    place(&work.pos, zero_x, -2.0F, zero_z);
    ALPHA(&work) = 0.5F;
    step();
    CHECK(ALPHA(&work) != 0.5F);
    return ALPHA(&work) < 0.5F;
}

TEST(when_zero_hides_amy)
{
    enter(ZERO_STILL, ZERO_ACT_STAND);
    place(&camera.pos, 0.0F, 0.0F, 0.0F);
    place(&AMY->pos, 0.0F, 0.0F, 200.0F);
    place(&amy_shape.center, 0.0F, 0.0F, 200.0F);
    CHECK_INT(fades(0.0F, 100.0F), TRUE);
    CHECK_INT(fades(0.0F, 199.0F), TRUE);
    CHECK_INT(fades(0.0F, 201.0F), FALSE); /* she's nearer */
    /* on the screen, she is 500 * 5 / 200 wide, and it is 500 * 10 / 100 */
    CHECK_INT(fades(61.0F, sqrtf(10000.0F - (61.0F * 61.0F))), TRUE);
    CHECK_INT(fades(64.0F, sqrtf(10000.0F - (64.0F * 64.0F))), FALSE);
    /* right by the camera, even past her */
    place(&amy_shape.center, 0.0F, 0.0F, 1.0F);
    CHECK_INT(fades(0.0F, 9.9F), TRUE);
    CHECK_INT(fades(0.0F, 10.1F), FALSE);
    /* down to 0.15 */
    place(&work.pos, 0.0F, -2.0F, 5.0F);
    ALPHA(&work) = 0.18F;
    step();
    CHECK_NEAR(ALPHA(&work), 0.13F, 0.0001F);
    step();
    CHECK_NEAR(ALPHA(&work), 0.18F, 0.0001F);
    ALPHA(&work) = 0.15F;
    step();
    CHECK_FLOAT(ALPHA(&work), 0.15F);
}

TEST(a_beaten_zero_smokes)
{
    enter(ZERO_STILL, ZERO_ACT_STAND);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    rolls(UNIT / 25, UNIT / 25, UNIT / 25);
    step();
    CHECK_INT(snows, 0);
    zero_damage = 1.0F;
    rolls(UNIT / 25, 0, UNIT / 2);
    step();
    CHECK_INT(snows, 1);
    check_point(&snow_at, 6.0F, 17.0F, 3.0F);
    check_point(&snow_speed, 0.46F, 0.5F, 0.5F);
    rolls(UNIT / 19, 0, 0);
    step();
    CHECK_INT(snows, 1);
}

TEST(zero_leaves)
{
    int i;

    enter(ZERO_WALK, ZERO_ACT_WALK);
    zero_locked = TRUE;
    place(&SPEED(&work), 1.0F, 1.0F, 1.0F);
    work.tick |= ZERO_LEAVING;
    rolls(UNIT / 4, UNIT / 2, UNIT / 2);
    step();
    CHECK_INT(work.mode, ZERO_LEAVE);
    CHECK_INT(zero_anim.action, ZERO_ACT_LEAVE);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(VARS(&work)->timer, 59);
    check_point(&SPEED(&work), 0.0F, 0.2F, 0.0F);
    check_point(&work.pos, 0.0F, 0.2F, 0.0F);
    CHECK_INT(dusts, 1);
    check_point(&dust[0].pos, 0.0F, 0.2F, 0.0F);
    check_point(&dust[0].speed, 0.25F, -0.25F, 0.0F);
    for (i = 1; i < 59; i++) {
        step();
        CHECK_INT(zero_kills, 0);
        CHECK_INT(draws, 1);
    }
    CHECK_FLOAT(SPEED(&work).y, 4.0F);
    step();
    CHECK_INT(zero_kills, 1);
    CHECK_INT(sound_ends, 1);
    CHECK_INT(draws, 0);
}

/* Zero, hurt this much, hit as Amy stands at x */
static void hit(int mode, Float damage, Float x)
{
    enter(mode, ZERO_ACT_THROW);
    zero_damage = damage;
    place(&AMY->pos, x, 0.0F, 0.0F);
    work.ang.y = 0x100;
    work.tick = 4;
    work.flags |= COLLISION_DAMAGED;
    VARS(&work)->timer = 9;
    step();
}

TEST(a_hit_knocks_zero_back)
{
    hit(ZERO_WALK, 0.0F, -50.0F);
    CHECK_INT(work.mode, ZERO_HIT_FRONT);
    CHECK_INT(zero_anim.action, ZERO_ACT_HIT_FRONT);
    check_angle(work.ang.y, 0);
    CHECK_FLOAT(zero_hit_pace, 0.5F);
    check_point(&SPEED(&work), -1.0F, 0.9F, 0.0F);
    check_point(&work.pos, 1.0F, 0.9F, 0.0F);
    CHECK_NEAR(zero_damage, 0.2F, 0.0001F);
    CHECK_INT(work.tick, 0); /* restored */
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_HIT);
    CHECK_INT(sound_ends, 1);
    hit(ZERO_AIM, 0.5F, 50.0F);
    CHECK_INT(work.mode, ZERO_HIT_BEHIND);
    CHECK_INT(zero_anim.action, ZERO_ACT_HIT_BEHIND);
    check_angle(work.ang.y, 0);
    CHECK_NEAR(zero_hit_pace, 1.25F, 0.0001F);
    check_point(&SPEED(&work), 0.75F, 0.65F, 0.0F);
    CHECK_NEAR(zero_damage, 0.7F, 0.0001F);
    hit(ZERO_STILL, 0.9F, -50.0F);
    CHECK_FLOAT(zero_damage, 1.0F);
    hit(ZERO_STILL, 1.0F, -50.0F);
    CHECK_INT(work.mode, ZERO_STILL);
    CHECK_INT(sounds, 0);
    CHECK_INT(sound_ends, 1);
}

TEST(when_a_hit_does_nothing)
{
    static const int modes[5] = {ZERO_WIND_UP, ZERO_THROW, ZERO_HIT_BEHIND,
                                 ZERO_HIT_FRONT, ZERO_LEAVE};
    int i;

    for (i = 0; i < 5; i++) {
        hit(modes[i], 0.0F, -50.0F);
        CHECK_FLOAT(zero_damage, 0.0F);
        CHECK(sound_last != SE_HIT);
        CHECK(work.mode == modes[i] || i == 1);
    }
}

TEST(zero_slides_from_a_hit)
{
    enter(ZERO_HIT_FRONT, ZERO_ACT_HIT_FRONT);
    place(&SPEED(&work), -1.0F, 1.0F, 1.0F);
    step(); /* off the ground */
    CHECK_INT(dusts, 0);
    CHECK_FLOAT(SPEED(&work).x, -1.0F);
    CHECK_INT(sounds, 0);
    work.pos.x = work.pos.y = 0.0F;
    SPEED(&work).y = 0.0F;
    rolls(UNIT / 4, UNIT / 2, UNIT / 2);
    shakes = 0;
    step();
    CHECK_NEAR(SPEED(&work).x, -0.9F, 0.0001F);
    CHECK_NEAR(SPEED(&work).z, 0.9F, 0.0001F);
    CHECK_INT(dusts, 1);
    check_point(&dust[0].pos, 5.0F, -8.0F, 0.0F);
    check_point(&dust[0].speed, 0.0F, 0.0F, 0.0F);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_SLIDE);
    CHECK_INT(shakes, 1);
    /* slower, and landed */
    place(&SPEED(&work), 0.3F, 0.0F, 0.3F);
    sounds = 0;
    zero_anim.action = ZERO_ACT_HIT_FRONT_LAND;
    zero_anim.frame = 1.0F;
    step();
    CHECK_INT(dusts, 0);
    CHECK_INT(sounds, 0);
    zero_anim.frame = 0.9F;
    step();
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_KNOCK_LAND);
    work.mode = ZERO_HIT_BEHIND;
    zero_anim.action = ZERO_ACT_HIT_BEHIND_LAND;
    step();
    CHECK_INT(sounds, 2);
    zero_anim.action = ZERO_ACT_HIT_BEHIND;
    step();
    CHECK_INT(dusts, 1);
    zero_anim.action = ZERO_ACT_STAND;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
}

TEST(zero_appears_and_lands)
{
    enter(ZERO_APPEAR, ZERO_ACT_STAND);
    VARS(&work)->timer = 2;
    place(&SPEED(&work), 5.0F, 5.0F, 5.0F);
    step();
    CHECK_INT(work.mode, ZERO_APPEAR);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    check_point(&SPEED(&work), 0.0F, -1.0F, 0.0F);
    work.pos.y = 1.0F;
    shakes = 0;
    step(); /* down to -0.1 */
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_THUD);
    CHECK_INT(shakes, 1);
    CHECK_NEAR(SPEED(&work).y, 0.55F, 0.0001F);
    step();
    CHECK_INT(work.flags & ZERO_ON_GROUND, 0);
    CHECK_INT(sounds, 1);
    /* at rest, by where Amy is */
    enter(ZERO_FALL, ZERO_ACT_STAND);
    step();
    CHECK_INT(work.mode, ZERO_WALK);
    CHECK_INT(VARS(&work)->timer, 120);
    CHECK_INT(zero_anim.action, ZERO_ACT_WALK);
    CHECK_INT(sounds, 0);
    enter(ZERO_FALL, ZERO_ACT_STAND);
    AMY->pos.x = 100.0F;
    step();
    CHECK_INT(work.mode, ZERO_WONDER);
    CHECK_INT(VARS(&work)->timer, 30);
    CHECK_INT(zero_anim.action, ZERO_ACT_WONDER_START);
}

TEST(zero_wonders)
{
    int i;

    enter(ZERO_WONDER, ZERO_ACT_WONDER_START);
    VARS(&work)->timer = 30;
    step();
    CHECK_INT(VARS(&work)->timer, 30);
    zero_anim.action = ZERO_ACT_WONDER;
    zero_sight_saw = TRUE;
    made = 0;
    work.pos.y = 1.0F;
    step();
    CHECK_INT(zero_sight_saw, FALSE);
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_hatena_step);
    check_point(&works[0].pos, 0.0F, 16.0F, 0.0F);
#ifdef SA_US
    CHECK_PTR(tasks[0].draw, zero_hatena_draw);
#endif
    CHECK_INT(sound_last, SE_MARK);
    CHECK_INT(VARS(&work)->timer, 29);
    for (i = 0; i < 28; i++) {
        step();
    }
    CHECK_INT(zero_anim.action, ZERO_ACT_WONDER);
    CHECK_INT(sounds, 1);
    HEAD_TURN(&work) = 5;
    AMY->pos.x = 0.0F;
    AMY->pos.z = -100.0F;
    rolls(UNIT * 3 / 4, 0, 0);
    work.ang.y = 0x1000;
    step();
    CHECK_INT(zero_anim.action, ZERO_ACT_WONDER_END);
    CHECK_FLOAT(zero_anim.start_frame, 39.0F);
    CHECK_INT(HEAD_TURN(&work), 0);
    check_angle(HEAD_AIM(&work), 0xc000 - 0x1000 + 0x1000);
    zero_frame = 3.0F;
    step();
    CHECK_FLOAT(zero_anim.frame, 2.0F);
    step();
    CHECK_INT(work.mode, ZERO_WONDER);
    step();
    CHECK_INT(work.mode, ZERO_TURN_HEAD);
    CHECK_INT(sound_last, SE_TURN);
}

TEST(a_restless_zero_looks_anywhere)
{
    static const int rolled[3] = {UNIT / 2 - 1, UNIT / 2, 0};
    int i;

    for (i = 0; i < 3; i++) {
        enter(ZERO_WONDER, ZERO_ACT_WONDER);
        zero_restless = i == 2 ? 0.9F : 0.91F;
        VARS(&work)->timer = 1;
        rolls(rolled[i], i == 0 ? 0x1000 : UNIT / 2, 0);
        step();
        check_angle(HEAD_AIM(&work), i == 0 ? 0x2000 : i == 1 ? 0 : -0x2000);
    }
}

TEST(zero_turns)
{
    enter(ZERO_TURN_HEAD, ZERO_ACT_STAND);
    HEAD_AIM(&work) = 0x1000;
    step();
    CHECK_INT(HEAD_TURN(&work), 0x800);
    CHECK_INT(zero_neck_object[0].ang[1], 0x800);
    CHECK_INT(work.mode, ZERO_TURN_HEAD);
    step();
    CHECK_INT(HEAD_TURN(&work), 0x1000);
    CHECK_INT(work.mode, ZERO_TURN_BODY);
    CHECK_INT(sound_last, SE_TURN);
    work.ang.y = 0x100;
    step();
    CHECK_INT(HEAD_TURN(&work), 0x800);
    CHECK_INT(zero_neck_object[0].ang[1], 0x800);
    check_angle(work.ang.y, 0x900);
    CHECK_INT(work.mode, ZERO_TURN_BODY);
    rolls(UNIT / 2, UNIT / 2, UNIT / 2);
    step();
    CHECK_INT(HEAD_TURN(&work), 0);
    check_angle(work.ang.y, 0x1100);
    CHECK_INT(work.mode, ZERO_WALK);
    CHECK_INT(zero_anim.action, ZERO_ACT_WALK);
    CHECK_INT(VARS(&work)->timer, 150);
}

/* a walk with this long to go, blind */
static void walk(int timer, Float speed)
{
    enter(ZERO_WALK, ZERO_ACT_WALK);
    VARS(&work)->timer = timer;
    SPEED(&work).x = speed;
    zero_sight_out = TRUE;
    rolls(UNIT - 1, UNIT - 1, UNIT - 1);
}

TEST(zero_walks)
{
    walk(9, 0.0F);
    place(&AMY->pos, 0.0F, -5.0F, 99.9F);
    step();
    CHECK_INT(VARS(&work)->timer, 8);
    CHECK_NEAR(SPEED(&work).x, 0.04F, 0.0001F);
    CHECK_NEAR(work.pos.x, -0.04F, 0.0001F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK_INT(work.ang.y, 0);
    CHECK_INT(work.mode, ZERO_WALK);
    SPEED(&work).x = 1.23F;
    AMY->pos.z = 100.1F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 1.25F);
    CHECK_INT(work.ang.y, 0x400);
    /* what cuts it short */
    walk(9, 1.0F);
    AMY->pos.y = 20.0F;
    step();
    CHECK_INT(VARS(&work)->timer, 8);
    AMY->pos.y = 20.1F;
    step();
    CHECK_INT(VARS(&work)->timer, 0);
    CHECK_NEAR(SPEED(&work).x, 0.94F, 0.0001F);
    walk(9, 1.0F);
    work.flags |= ZERO_AT_WALL;
    place(&AMY->pos, -100.1F, -5.0F, 0.0F);
    step();
    CHECK_INT(VARS(&work)->timer, 8);
    work.flags |= ZERO_AT_WALL;
    AMY->pos.x = -99.0F;
    step();
    CHECK_INT(VARS(&work)->timer, 0);
}

TEST(a_drum_stops_zero)
{
    int i;

    for (i = 0; i < 4; i++) {
        walk(9, 1.0F);
        drum = i != 3;
        place(&AMY->pos,
              i == 1   ? -20.1F
              : i == 2 ? 19.0F
                       : -19.9F,
              -5.0F, 0.0F);
        step();
        CHECK_INT(VARS(&work)->timer, i == 0 ? 0 : 8);
    }
}

TEST(how_a_walk_ends)
{
    walk(0, 0.1F);
    step();
    CHECK_INT(work.mode, ZERO_WALK);
    CHECK_FLOAT(zero_restless, 0.0F);
    SPEED(&work).x = 0.09F;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_FLOAT(SPEED(&work).x, 0.0F);
    CHECK_FLOAT(zero_restless, 0.125F);
    /* it leaps after one out of reach */
    walk(0, 0.0F);
    zero_restless = 0.95F;
    AMY->pos.y = 21.0F;
    rolls(UNIT - 1, UNIT / 2, UNIT / 4);
    AMY->pos.x = -200.0F;
    step();
    CHECK_FLOAT(zero_restless, 1.0F);
    CHECK_INT(work.mode, ZERO_FALL);
    check_point(&SPEED(&work), 1.0F, 3.9F, 0.0F);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_LEAP);
    CHECK_INT(dusts, 5);
    check_point(&dust[0].speed, -0.5F, -0.25F, 0.25F);
    check_point(&dust[0].pos, 0.0F, 0.0F, 0.0F);
    /* or stomps */
    walk(0, 0.0F);
    place(&AMY->pos, -149.0F, -5.0F, 0.0F);
    zero_restless = 0.375F;
    rolls(UNIT / 2 - 1, UNIT / 2, UNIT / 2);
    step();
    CHECK_INT(work.mode, ZERO_STOMP);
    CHECK_INT(zero_anim.action, ZERO_ACT_STOMP_LIFT);
    CHECK_FLOAT(zero_restless, 0.25F);
    walk(0, 0.0F);
    zero_restless = 0.375F;
    rolls(UNIT / 2, UNIT / 2, UNIT / 2);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    walk(0, 0.0F);
    place(&AMY->pos, -151.0F, -5.0F, 0.0F);
    rolls(0, 0, 0);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
}

TEST(a_walk_spots_amy)
{
    walk(9, 0.0F);
    zero_sight_saw = TRUE;
    zero_restless = 0.5F;
    made = 0;
    step();
    CHECK_INT(work.mode, ZERO_AIM);
    CHECK_INT(zero_anim.action, ZERO_ACT_AIM);
    CHECK_FLOAT(zero_restless, 0.0F);
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_hirame_step);
    CHECK_PTR(MARK_VARS(&works[0])->follow, &work);
#ifdef SA_US
    CHECK_PTR(tasks[0].draw, zero_hirame_draw);
#endif
    CHECK_INT(sound_last, SE_MARK);
}

TEST(zero_dashes_in)
{
    enter(ZERO_DASH_IN, ZERO_ACT_STAND);
    VARS(&work)->timer = 2;
    step();
    CHECK_FLOAT(work.pos.x, -3.0F);
    step();
    CHECK_FLOAT(work.pos.x, -5.5F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    SPEED(&work).x = 0.5F;
    step();
    CHECK_INT(work.mode, ZERO_DASH_IN);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_FLOAT(SPEED(&work).x, 0.0F);
    CHECK_INT(sound_last, SE_DASH_END);
}

/* it heads for Amy past 40 off, and slows down within that. as its speed
 * passes 0.625, it jumps to 1.25 */
static void check_pace(void)
{
    AMY->pos.x = work.pos.x - 41.0F;
    SPEED(&work).x = 0.5F;
    step();
    CHECK_NEAR(SPEED(&work).x, 0.54F, 0.0001F);
    AMY->pos.x = work.pos.x - 41.0F;
    SPEED(&work).x = 0.6F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 1.25F);
    AMY->pos.x = work.pos.x - 39.0F;
    SPEED(&work).x = 0.5F;
    step();
    CHECK_NEAR(SPEED(&work).x, 0.4F, 0.0001F);
    AMY->pos.x = work.pos.x - 39.0F;
    SPEED(&work).x = 0.05F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 0.0F);
}

TEST(zero_aims)
{
    enter(ZERO_AIM, ZERO_ACT_AIM);
    zero_anim.frame = 31.0F;
    check_pace();
    CHECK_INT(sounds, 0);
    CHECK_FLOAT(work.pos.y, 0.0F);
    zero_anim.frame = 8.5F;
    step();
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_AIM);
    zero_anim.frame = 9.0F;
    step();
    CHECK_INT(sounds, 1);
    zero_anim.frame = 32.0F;
    step();
    CHECK_INT(sounds, 1);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    place(&AMY->pos, 0.0F, 0.0F, 50.0F);
    step();
    CHECK_INT(work.ang.y, 0x400);
    SPEED(&work).x = 1.0F;
    zero_anim.action = ZERO_ACT_STAND;
    step();
    CHECK_INT(work.mode, ZERO_BEAM);
    CHECK_INT(zero_anim.action, ZERO_ACT_BEAM);
    CHECK_INT(VARS(&work)->timer, 120);
    CHECK_FLOAT(SPEED(&work).x, 0.0F);
}

TEST(zero_sweeps_its_beam)
{
    enter(ZERO_BEAM, ZERO_ACT_BEAM);
    VARS(&work)->timer = 120;
    zero_beam_length = 5.0F;
    zero_anim.frame = 1.0F;
    step();
    CHECK_FLOAT(zero_beam_length, 0.0F);
    zero_beam_length = 5.0F;
    zero_anim.frame = 18.9F;
    step();
    CHECK_FLOAT(zero_beam_length, 5.0F);
    CHECK_INT(holds, 0);
    CHECK_INT(VARS(&work)->timer, 120);
    zero_anim.frame = 19.0F;
    zero_locked = FALSE;
    step();
    CHECK_FLOAT(zero_beam_length, 6.0F);
    CHECK_INT(holds, 1);
    CHECK_INT(held_last, SE_BEAM);
    CHECK_INT(VARS(&work)->timer, 119);
    CHECK_INT(draws, 2);
    zero_locked = TRUE; /* it soon ends once locked */
    step();
    CHECK_INT(VARS(&work)->timer, 60);
    step();
    CHECK_INT(VARS(&work)->timer, 59);
    VARS(&work)->timer = 1;
    step();
    CHECK_INT(VARS(&work)->timer, 14);
    CHECK_FLOAT(zero_anim.frame, 14.0F);
    CHECK_INT(zero_anim.action, ZERO_ACT_BEAM_END);
    CHECK_INT(zero_anim.current, ZERO_ACT_BEAM_END);
    CHECK_INT(zero_anim.previous, ZERO_ACT_BEAM_END);
    CHECK_INT(zero_anim.next, ZERO_ACT_BEAM_END);
    CHECK_FLOAT(zero_beam_length, 8.0F);
    step();
    CHECK_FLOAT(zero_anim.frame, 13.0F);
    VARS(&work)->timer = 3;
    step();
    CHECK_INT(zero_anim.action, ZERO_ACT_BEAM_END);
    step();
    CHECK_INT(zero_anim.action, ZERO_ACT_STAND);
    zero_locked = TRUE;
    AMY->pos.x = work.pos.x - 60.0F;
    step();
    CHECK_INT(work.mode, ZERO_WIND_UP);
    CHECK_INT(VARS(&work)->timer, 180);
    CHECK_INT(zero_anim.action, ZERO_ACT_WIND_UP);
    CHECK_INT(zero_hand_state, ZERO_HAND_READY);
    enter(ZERO_BEAM, ZERO_ACT_STAND);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    enter(ZERO_BEAM, ZERO_ACT_BEAM);
    zero_anim.frame = 10.0F;
    check_pace();
}

TEST(what_breaks_the_beam_off)
{
    int i;

    for (i = 0; i < 5; i++) {
        enter(ZERO_BEAM, ZERO_ACT_BEAM);
        zero_anim.frame = 10.0F;
        zero_locked = TRUE;
        place(&AMY->pos, i == 1 ? -151.0F : -149.0F, i == 3 ? 20.5F : -5.0F,
              0.0F);
        if (i == 4) {
            AMY->pos.x = -100.0F;
            AMY->pos.y = 19.9F;
        }
        drum = i == 2;
        step();
        CHECK_INT(work.mode, i == 0 || i == 4 ? ZERO_BEAM : ZERO_FALL);
        CHECK_INT(zero_locked, i == 0 || i == 4);
    }
}

TEST(zero_winds_up)
{
    enter(ZERO_WIND_UP, ZERO_ACT_THROW);
    zero_locked = TRUE;
    zero_anim.frame = 15.9F;
    place(&zero_lock_pos, 0.0F, 5.0F, 100.0F);
    place(&AMY->pos, -199.0F, -5.0F, 0.0F);
    step();
    CHECK_INT(work.mode, ZERO_WIND_UP);
    CHECK_INT(work.ang.y, 0x400); /* to the lock, not to her */
    CHECK_INT(zero_locked, TRUE);
    AMY->pos.x = -201.0F;
    step();
    CHECK_INT(zero_locked, FALSE);
    zero_anim.frame = 16.0F;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    work.mode = ZERO_WIND_UP;
    zero_locked = TRUE;
    step();
    CHECK_INT(work.mode, ZERO_THROW);
    CHECK_INT(VARS(&work)->timer, 60);
    CHECK_INT(sound_last, SE_LATCH);
    /* the lock at the arm's end */
    work.mode = ZERO_WIND_UP;
    zero_locked = TRUE;
    zero_lock_pos = work.pos;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    work.mode = ZERO_WIND_UP;
    zero_anim.action = ZERO_ACT_WIND_UP;
    step();
    CHECK_INT(work.mode, ZERO_WIND_UP);
}

TEST(zero_throws)
{
    fly_setup();
    place(&AMY->pos, -100.0F, -5.0F, 0.0F);
    zero_locked = TRUE;
    step();
    CHECK_INT(work.mode, ZERO_THROW);
    CHECK_INT(zero_hand_state, ZERO_HAND_FLYING);
    CHECK_INT(VARS(&work)->timer, 8);
    AMY->pos.x = -201.0F;
    step();
    CHECK_INT(work.mode, ZERO_THROW);
    CHECK_INT(zero_locked, FALSE);
    check_point(&zero_hand_pos, 54.0F, 50.0F, 0.0F); /* it didn't fly */
    AMY->pos.x = -100.0F;
    zero_locked = TRUE;
    place(&zero_hand_pos, 300.0F, 50.0F, 0.0F);
    step();
    CHECK_INT(work.mode, ZERO_REEL);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(VARS(&work)->timer, 180);
    CHECK_INT(held_last, SE_REEL);
    CHECK_INT(sound_ends, 1);
    fly_setup();
    zero_locked = TRUE;
    VARS(&work)->timer = 1;
    step();
    CHECK_INT(work.mode, ZERO_REEL);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(VARS(&work)->timer, 180);
    CHECK_INT(holds, 0);
    step();
    CHECK_INT(work.mode, ZERO_REEL);
    CHECK_INT(VARS(&work)->timer, 179);
    place(&zero_hand_pos, 1.0F, 50.0F, 0.0F);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_INT(sound_ends, 2);
}

TEST(zero_stomps)
{
    enter(ZERO_STOMP, ZERO_ACT_STOMP);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.y = 0x4000;
    made = 0;
    zero_anim.frame = 7.9F;
    step();
    zero_anim.frame = 9.0F;
    step();
    CHECK_INT(made, 0);
    zero_anim.frame = 8.0F;
    step();
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_shock_step);
    check_point(&works[0].pos, 1.0F, -10.0F, 18.0F);
    CHECK_INT(sounds, 2);
    CHECK_INT(sound_last, SE_STOMP);
    zero_anim.action = ZERO_ACT_STOMP_LIFT;
    step();
    CHECK_INT(made, 1);
    CHECK_INT(work.mode, ZERO_STOMP);
    zero_anim.action = ZERO_ACT_STAND;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
}

/* the Zero an event makes, at rest, facing -x */
static void actor(void)
{
    setup();
    memset(&zero_anim, 0, sizeof zero_anim);
    VARS(&work)->player = 3;
    zero_event_init(&self);
    zero_anim.state = PLAYER_ANIM_LOOP;
}

TEST(an_events_zero)
{
    setup();
    zero_damage = zero_restless = 1.0F;
    zero_sight_out = zero_sight_saw = zero_locked = TRUE;
    zero_neck_object[0].ang[1] = zero_head_object[0].ang[2] = 5;
    zero_event_grab_state = ZERO_GRAB_STARTED;
    zero_beam_length = 9.0F;
    place(&SPEED(&work), 1.0F, 1.0F, 1.0F);
    actor();
    CHECK_INT(collision.kind, COLLISION_ITEM);
    CHECK_INT(collision.count, 2);
    CHECK_PTR(work.event, &event);
    CHECK_INT(inits, 1);
    CHECK_INT(loads, 1);
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_INT(VARS(&work)->timer, 180);
    CHECK_FLOAT(zero_damage, 0.0F);
    CHECK_FLOAT(zero_restless, 0.0F);
    CHECK_FLOAT(zero_beam_length, 0.0F);
    CHECK_INT(zero_sight_out | zero_sight_saw | zero_locked, 0);
    CHECK_INT(zero_event_grab_state, ZERO_GRAB_NONE);
    CHECK_PTR(zero_anim.actions, zero_actions);
    CHECK_INT(zero_anim.action, ZERO_ACT_STAND);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    check_point(&SPEED(&work), 0.0F, 0.0F, 0.0F);
    CHECK_PTR(self.step, zero_event_step);
    hide_hand();
    zero_neck_object[0].ang[1] = zero_head_object[0].ang[2] = 5;
    self.destructor(&self);
    CHECK_INT(player_frees, 1);
    CHECK_INT(hidden(), 0);
    CHECK_INT(zero_neck_object[0].ang[1], 0);
    CHECK_INT(zero_head_object[0].ang[2], 0x8000);
}

TEST(an_events_zero_rests)
{
    actor();
    ALPHA(&work) = 0.5F;
    step();
    CHECK_INT(work.mode, ZERO_STILL);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK_FLOAT(ALPHA(&work), 1.0F);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(anim_steps, 1);
    work.pos.y = 9.0F;
    SPEED(&work).y = 0.0F;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    event.action = EVENT_ACTION_DONE;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_NEAR(SPEED(&work).y, -0.2F, 0.0001F);
    work.event = NULL;
    step();
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
}

TEST(an_events_path)
{
    struct event_path_entry path;

    actor();
    event.paths = &path;
    event.look = EVENT_LOOK_ANGLES;
    event.look_ang.y = 0x4000;
    step();
    CHECK_INT(work.mode, ZERO_EVENT);
    CHECK_INT(path_steps, 1);
    CHECK_INT(work.ang.y, 0);
}

TEST(where_an_events_zero_looks)
{
    struct task target = {0};
    struct task_work target_work = {0};

    actor();
    event.look = EVENT_LOOK_ANGLES;
    event.look_ang.y = 0x4000;
    event.action = EVENT_ACTION_MOVE; /* a look comes first */
    event.move.pos.x = 5.0F;
    step();
    CHECK_INT(work.mode, ZERO_EVENT);
    CHECK_INT(work.ang.y, 0x400);
    CHECK_FLOAT(work.pos.x, 0.0F);
    event.look = EVENT_LOOK_POINT;
    place(&work.pos, 5.0F, 0.0F, 5.0F);
    place(&event.look_pos, 5.0F, 9.0F, -50.0F);
    step();
    CHECK_INT(work.ang.y, 0);
    event.look = EVENT_LOOK_TASK;
    step();
    CHECK_INT(work.ang.y, 0);
    event.look_task = &target;
    step();
    CHECK_INT(work.ang.y, 0);
    target.work = &target_work;
    place(&target_work.pos, 5.0F, 9.0F, 50.0F);
    step();
    CHECK_INT(work.ang.y, 0x400);
    event.look = 9;
    step();
    CHECK_INT(work.mode, ZERO_STILL);
}

TEST(an_event_runs_zero)
{
    actor();
    event.action = EVENT_ACTION_RUN;
    place(&event.move.pos, 0.0F, 50.0F, 0.9F);
    step();
    CHECK_INT(work.mode, ZERO_EVENT);
    CHECK_INT(work.ang.y, 0); /* there already */
    CHECK_FLOAT(SPEED(&work).x, 0.0F);
    event.move.pos.z = 50.0F;
    step();
    CHECK_INT(work.ang.y, 0x400);
    CHECK_NEAR(SPEED(&work).x, 0.04F, 0.0001F);
    CHECK(work.pos.z > 0.0F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    SPEED(&work).x = 1.23F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 1.25F);
    /* it stops half its speed short */
    place(&work.pos, 0.0F, 0.0F, 48.5F);
    step();
    CHECK_FLOAT(work.pos.z, 48.5F);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    event.speed = 3.0F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 3.0F);
    event.accel = 0.5F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 3.5F);
    event.speed = 0.0F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 4.0F);
}

TEST(an_event_moves_zero)
{
    actor();
    event.action = EVENT_ACTION_MOVE;
    place(&event.move.pos, 0.0F, 50.0F, 0.009F);
    step();
    CHECK_INT(work.ang.y, 0);
    event.move.pos.z = 2.0F;
    step();
    CHECK_INT(work.ang.y, 0x400);
    CHECK_NEAR(SPEED(&work).x, 0.04F, 0.0001F);
    SPEED(&work).x = 1.97F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 2.0F);
    SPEED(&work).x = 2.5F;
    step();
    CHECK_NEAR(SPEED(&work).x, 2.4F, 0.0001F);
    SPEED(&work).x = 2.05F;
    step();
    CHECK_FLOAT(SPEED(&work).x, 2.0F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    event.action = EVENT_ACTION_PUSH;
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    step();
    CHECK_INT(work.mode, ZERO_EVENT);
    check_point(&work.pos, 0.0F, 0.0F, 0.0F);
}

/* the turn's phase lies in the alpha's second byte, which each step's end
 * sets back to 0: a bug the source knows. the phases work when kept */
TEST(an_event_turns_zero)
{
    actor();
    event.action = EVENT_ACTION_TURN_BY;
    event.move.ang.y = 0x900;
    step();
    CHECK_INT(work.mode, ZERO_EVENT);
    CHECK_INT(HEAD_AIM(&work), 0x900);
    CHECK_INT(TURN_PHASE(&work), PHASE_AIM);
    step();
    CHECK_INT(HEAD_TURN(&work), 0);
    CHECK_INT(work.ang.y, 0);
    TURN_PHASE(&work) = PHASE_HEAD;
    step();
    CHECK_INT(HEAD_TURN(&work), 0x800);
    CHECK_INT(zero_neck_object[0].ang[1], 0x800);
    TURN_PHASE(&work) = PHASE_BODY;
    HEAD_TURN(&work) = 0x900;
    step();
    CHECK_INT(HEAD_TURN(&work), 0x100);
    CHECK_INT(zero_neck_object[0].ang[1], 0x100);
    check_angle(work.ang.y, 0x800);
    TURN_PHASE(&work) = PHASE_BODY;
    step();
    CHECK_INT(HEAD_TURN(&work), 0);
    check_angle(work.ang.y, 0x900);
    TURN_PHASE(&work) = PHASE_DONE;
    step();
    check_angle(work.ang.y, 0x900);
    event.action = EVENT_ACTION_TURN_TO;
    step();
    check_angle(HEAD_AIM(&work), 0);
    event.move.ang.y = 0x4000;
    step();
    check_angle(HEAD_AIM(&work), 0x3700);
}

TEST(an_event_has_zero_grab)
{
    NJS_POINT3 pos = {0.0F, 50.0F, 100.0F};
    NJS_POINT3 other = {9.0F, 9.0F, 9.0F};

    actor();
    memset(meshes, 0, sizeof meshes);
    place(&arm_at, 0.0F, 50.0F, 0.0F);
    CHECK_INT(zero_event_grab(&pos), TRUE);
    CHECK_INT(zero_event_grab(&other), FALSE);
    made = 0;
    step(); /* the step only sets the start */
    CHECK_INT(draws, 0);
    CHECK_PTR(self.step, zero_event_grab_start);
    CHECK_INT(zero_event_grab(&other), FALSE);
    ALPHA(&work) = 0.5F;
    step();
    CHECK_INT(zero_locked, TRUE);
    check_point(&zero_lock_pos, 0.0F, 50.0F, 100.0F);
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_marker_step);
    CHECK_INT(VARS(&work)->timer, 180);
    CHECK_INT(work.mode, ZERO_WIND_UP);
    CHECK_INT(zero_anim.action, ZERO_ACT_WIND_UP);
    CHECK_INT(anim_steps, 1);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(ALPHA(&work), 1.0F);
    CHECK_PTR(self.step, zero_event_grab_step);
    zero_anim.frame = 16.0F;
    step();
    CHECK_INT(work.mode, ZERO_WIND_UP);
    zero_anim.action = ZERO_ACT_THROW;
    zero_anim.frame = 15.9F;
    step();
    CHECK_INT(work.mode, ZERO_WIND_UP);
    zero_anim.frame = 16.0F;
    zero_locked = FALSE;
    step();
    CHECK_INT(work.mode, ZERO_WIND_UP);
    zero_locked = TRUE;
    step();
    CHECK_INT(work.mode, ZERO_THROW);
    CHECK_INT(VARS(&work)->timer, 60);
    CHECK_INT(anim_steps, 1);
    CHECK_FLOAT(shadow_scale, 1.8F);
    step();
    CHECK_INT(work.mode, ZERO_THROW);
    CHECK_INT(zero_hand_state, ZERO_HAND_FLYING);
    CHECK_INT(VARS(&work)->timer, 59);
    place(&zero_hand_pos, 0.0F, 50.0F, 300.0F);
    step();
    CHECK_INT(work.mode, ZERO_REEL);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(VARS(&work)->timer, 180);
    work.mode = ZERO_THROW;
    zero_locked = TRUE;
    VARS(&work)->timer = 1;
    step();
    CHECK_INT(work.mode, ZERO_REEL);
    CHECK_INT(zero_locked, FALSE);
    CHECK_INT(VARS(&work)->timer, 180);
    step();
    CHECK_INT(work.mode, ZERO_REEL);
    place(&zero_hand_pos, 0.0F, 50.0F, 1.0F);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_INT(zero_anim.action, ZERO_ACT_STAND);
    CHECK_PTR(self.step, zero_event_step);
    CHECK_INT(sounds, 0);
    CHECK_INT(zero_event_grab(&pos), FALSE); /* once only */
}

/* the heading, in 65536ths of a turn, that apart's Amy lies on */
#define HEADING 9672

/* Zero at (100, y, 200), and Amy 6 along -x and 8 along z for each of far:
 * no axis is alike, and neither stands at 0 */
static void apart(Float y, Float far)
{
    place(&work.pos, 100.0F, y, 200.0F);
    place(&AMY->pos, 100.0F - (6.0F * far), y - 5.0F, 200.0F + (8.0F * far));
    memset(meshes, 0, sizeof meshes);
    wall(0, SIDE_BELOW, y - 12.0F);
}

TEST(a_heading_comes_from_both_places)
{
    struct zero_start start = {ZERO_STAND, {1.0F, 2.0F, 3.0F}};

    setup();
    made = 0;
    place(&AMY->pos, -5.0F, 0.0F, 11.0F);
    zero_create(&start);
    CHECK_NEAR(works[0].ang.y, HEADING, 1);
    start.how = ZERO_LEAP;
    place(&start.target, -35.0F, 9.0F, 51.0F);
    zero_create(&start);
    CHECK_NEAR(works[1].ang.y, HEADING, 1);
    CHECK_INT(VARS(&works[1])->timer, 20); /* 60 at 3 a step */

    enter(ZERO_AIM, ZERO_ACT_AIM);
    apart(0.0F, 5.0F);
    work.ang.y = HEADING;
    step();
    CHECK_NEAR(work.ang.y, HEADING, 1);
    enter(ZERO_WIND_UP, ZERO_ACT_WIND_UP);
    apart(0.0F, 5.0F);
    place(&zero_lock_pos, 94.0F, 3.0F, 208.0F);
    work.ang.y = HEADING;
    step();
    CHECK_NEAR(work.ang.y, HEADING, 1);
    /* a walk turns to her from past 100 */
    walk(9, 0.0F);
    apart(0.0F, 15.0F);
    work.ang.y = HEADING;
    step();
    CHECK_NEAR(work.ang.y, HEADING, 1);
    enter(ZERO_WONDER, ZERO_ACT_WONDER);
    apart(0.0F, 5.0F);
    VARS(&work)->timer = 1;
    rolls(UNIT / 2, 0, 0);
    step();
    CHECK_NEAR(HEAD_AIM(&work), HEADING, 1);
}

/* which side of a quarter turn off Zero's heading counts as before it */
TEST(a_quarter_turn_off_is_behind)
{
    int i;

    for (i = 0; i < 4; i++) {
        /* on her heading, then away from it, then a quarter turn off */
        Angle ang = i == 0   ? HEADING
                    : i == 1 ? HEADING + 0x8000
                    : i == 2 ? 0x4000
                             : 0x3fff;
        Bool before = i == 0 || i == 3;

        enter(ZERO_FALL, ZERO_ACT_STAND);
        apart(0.0F, 5.0F);
        if (i >= 2) {
            place(&AMY->pos, 50.0F, -5.0F, 200.0F);
        }
        work.ang.y = ang;
        step();
        CHECK_INT(work.mode, before ? ZERO_WALK : ZERO_WONDER);

        walk(9, 0.0F);
        apart(0.0F, 1.0F);
        if (i >= 2) {
            place(&AMY->pos, 90.0F, -5.0F, 200.0F);
        }
        drum = TRUE;
        work.ang.y = ang;
        step();
        CHECK_INT(VARS(&work)->timer, before ? 0 : 8);

        enter(ZERO_WALK, ZERO_ACT_WALK);
        apart(0.0F, 5.0F);
        if (i >= 2) {
            place(&AMY->pos, 50.0F, -5.0F, 200.0F);
        }
        work.ang.y = ang;
        work.flags |= COLLISION_DAMAGED;
        step();
        CHECK_INT(work.mode, before ? ZERO_HIT_FRONT : ZERO_HIT_BEHIND);
        CHECK_NEAR(work.ang.y, (i < 2 ? HEADING : 0) + (before ? 0 : 0x8000),
                   1);
    }
    hit(ZERO_WALK, 0.0F, 50.0F);
    CHECK_NEAR(work.ang.y, 0x10000, 1); /* it isn't cut to a turn */
}

TEST(the_resets_turn_the_hands_shape_off_alone)
{
    setup();
    own_shapes[1].flags = zero_shapes[1].flags & ~SHAPE_OFF;
    zero_reset(&self);
    CHECK_INT(own_shapes[1].flags, zero_shapes[1].flags);
    CHECK_INT(own_shapes[2].flags, 0);
    CHECK(zero_shapes[1].flags != SHAPE_OFF);
    zero_shapes[1].flags &= ~SHAPE_OFF;
    zero_neck_object[0].ang[1] = zero_head_object[0].ang[2] = 5;
    VARS(&work)->player = 3;
    zero_event_init(&self);
    zero_shapes[1].flags |= SHAPE_OFF;
    CHECK_INT(own_shapes[1].flags, zero_shapes[1].flags);
    CHECK_INT(zero_neck_object[0].ang[1], 0);
    CHECK_INT(zero_head_object[0].ang[2], 0x8000);
}

TEST(no_frames_end_no_action)
{
    setup();
    zero_set_action(ZERO_ACT_WALK, 41.0F);
    CHECK_INT(zero_play_frames(0.0F), FALSE);
    zero_set_action(ZERO_ACT_WALK, -1.0F);
    CHECK_INT(zero_play_frames(0.0F), FALSE);
}

TEST(just_at_a_range)
{
    /* CHASE_RANGE */
    enter(ZERO_STILL, ZERO_ACT_STAND);
    place(&AMY->pos, -400.0F, -5.0F, 0.0F);
    step();
    CHECK_INT(zero_kills, 0);
    /* a wall, a drum and a turn in a walk */
    walk(9, 0.0F);
    work.flags |= ZERO_AT_WALL;
    place(&AMY->pos, -100.0F, -5.0F, 0.0F);
    step();
    CHECK_INT(VARS(&work)->timer, 8);
    walk(9, 0.0F);
    drum = TRUE;
    place(&AMY->pos, -20.0F, -5.0F, 0.0F);
    step();
    CHECK_INT(VARS(&work)->timer, 8);
    walk(9, 0.0F);
    place(&AMY->pos, 0.0F, -5.0F, 100.0F);
    step();
    CHECK_INT(work.ang.y, 0);
    walk(2, 0.0F);
    step();
    CHECK_NEAR(SPEED(&work).x, 0.04F, 0.0001F); /* a step still to go */
    /* a stomp */
    walk(0, 0.0F);
    place(&AMY->pos, -150.0F, -5.0F, 0.0F);
    rolls(0, 0, 0);
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    /* the sight, and the beam's end */
    setup();
    zero_sight_saw = TRUE;
    place(&AMY->pos, -150.0F, -5.0F, 0.0F);
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    enter(ZERO_BEAM, ZERO_ACT_BEAM);
    zero_anim.frame = 10.0F;
    place(&AMY->pos, -150.0F, -5.0F, 0.0F);
    step();
    CHECK_INT(work.mode, ZERO_BEAM);
    /* the lock */
    enter(ZERO_WIND_UP, ZERO_ACT_WIND_UP);
    zero_locked = TRUE;
    place(&AMY->pos, -200.0F, -5.0F, 0.0F);
    step();
    CHECK_INT(zero_locked, TRUE);
    fly_setup();
    zero_locked = TRUE;
    place(&AMY->pos, -200.0F, -5.0F, 0.0F);
    VARS(&work)->timer = 2; /* and a step still to go */
    step();
    CHECK_INT(work.mode, ZERO_THROW);
    CHECK_INT(zero_locked, TRUE);
}

TEST(reach_goes_by_the_height_between)
{
    int i;

    for (i = 0; i < 2; i++) {
        Float y = i * 50.0F, up = i ? 60.0F : 20.0F;

        walk(9, 0.0F);
        apart(y, 5.0F);
        AMY->pos.y = up;
        step();
        CHECK_INT(VARS(&work)->timer, 8);
        walk(0, 0.0F);
        apart(y, 5.0F);
        AMY->pos.y = up;
        step();
        CHECK_INT(work.mode, ZERO_FALL);
        CHECK_FLOAT(SPEED(&work).x, 0.0F);
        CHECK_INT(sounds, 0);
        enter(ZERO_BEAM, ZERO_ACT_BEAM);
        zero_anim.frame = 10.0F;
        apart(y, 5.0F);
        AMY->pos.y = up;
        step();
        CHECK_INT(work.mode, ZERO_BEAM);
    }
}

/* the speed that a step of plus takes to just sum */
static Float speed_before(Float sum, Float plus)
{
    volatile Float speed = sum - plus, after;
    int i;

    speed = nextafterf(nextafterf(speed, 0.0F), 0.0F);
    for (i = 0; i < 5; i++) {
        after = speed + plus;
        if (after == sum) {
            return speed;
        }
        speed = nextafterf(speed, 9.0F);
    }
    CHECK(FALSE);
    return 0.0F;
}

TEST(just_at_a_pace)
{
    int i;

    for (i = 0; i < 2; i++) {
        enter(i ? ZERO_BEAM : ZERO_AIM, i ? ZERO_ACT_BEAM : ZERO_ACT_AIM);
        zero_anim.frame = 10.0F;
        place(&AMY->pos, -40.0F, 0.0F, 0.0F);
        SPEED(&work).x = 0.5F;
        step();
        CHECK_NEAR(SPEED(&work).x, 0.4F, 0.0001F);
        place(&AMY->pos, -90.0F, 0.0F, 0.0F);
        SPEED(&work).x = speed_before(0.625F, 0.04F);
        step();
        CHECK_FLOAT(SPEED(&work).x, 0.625F);
    }
    /* a bounce at just 0.1 still thuds */
    enter(ZERO_FALL, ZERO_ACT_STAND);
    SPEED(&work).y = -0.1F;
    step();
    CHECK_INT(work.mode, ZERO_FALL);
    CHECK_INT(sounds, 1);
    setup();
    place(&SPEED(&work), 0.01F, 0.01F, 0.01F);
    zero_move(&self);
    CHECK_FLOAT(SPEED(&work).x, 0.01F);
    CHECK_FLOAT(SPEED(&work).y, 0.01F);
    CHECK_FLOAT(SPEED(&work).z, 0.01F);
}

TEST(the_beams_last_steps)
{
    enter(ZERO_BEAM, ZERO_ACT_BEAM);
    zero_anim.frame = 19.0F;
    VARS(&work)->timer = 2;
    step();
    CHECK_INT(VARS(&work)->timer, 1);
    CHECK_INT(zero_anim.action, ZERO_ACT_BEAM);
    zero_locked = TRUE;
    VARS(&work)->timer = 62;
    step();
    CHECK_INT(VARS(&work)->timer, 60);
}

TEST(a_slides_dust_and_its_slowest)
{
    enter(ZERO_HIT_FRONT, ZERO_ACT_HIT_FRONT);
    work.pos.y = -0.01F;
    SPEED(&work).x = 1.0F;
    rolls(UNIT / 2, UNIT * 3 / 4, 0);
    step();
    check_point(&dust[0].pos, work.pos.x, -8.0F, -4.0F);
    enter(ZERO_HIT_FRONT, ZERO_ACT_HIT_FRONT);
    work.pos.y = -0.01F;
    SPEED(&work).y = 0.1F;
    SPEED(&work).x = 0.5F / 0.9F;
    while ((volatile Float)(SPEED(&work).x * 0.9F) > 0.5F) {
        SPEED(&work).x = nextafterf(SPEED(&work).x, 0.0F);
    }
    step();
    CHECK_NEAR(SPEED(&work).x, 0.5F, 0.0001F);
    CHECK_INT(sounds, 0);
}

TEST(a_stomps_wave_starts_ahead)
{
    enter(ZERO_STOMP, ZERO_ACT_STOMP);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    made = 0;
    zero_anim.frame = 8.0F;
    step();
    check_point(&works[0].pos, -14.0F, -10.0F, 3.0F);
}

TEST(where_on_the_screen_zero_hides_amy)
{
    enter(ZERO_STILL, ZERO_ACT_STAND);
    place(&camera.pos, 0.0F, 0.0F, 0.0F);
    place(&AMY->pos, 0.0F, 0.0F, 200.0F);
    /* as far off as she is, and just 10 off */
    place(&amy_shape.center, 0.0F, 0.0F, 200.0F);
    CHECK_INT(fades(0.0F, 200.0F), FALSE);
    place(&amy_shape.center, 0.0F, 0.0F, 1.0F);
    CHECK_INT(fades(0.0F, 10.0F), FALSE);
    /* at the same place on it, off its middle */
    place(&amy_shape.center, 30.0F, 20.0F, 200.0F);
    place(&work.pos, 15.0F, 8.0F, 100.0F);
    ALPHA(&work) = 0.5F;
    step();
    CHECK_NEAR(ALPHA(&work), 0.45F, 0.0001F);
    /* and 30 lower */
    place(&work.pos, 15.0F, 2.0F, 100.0F);
    step();
    CHECK_NEAR(ALPHA(&work), 0.4F, 0.0001F);
}

TEST(where_the_smoke_goes)
{
    enter(ZERO_STILL, ZERO_ACT_STAND);
    zero_damage = 1.0F;
    rolls(UNIT / 25, UNIT / 4, 0);
    step();
    check_point(&snow_at, 2.5F, 15.0F, 5.0F);
    check_point(&snow_speed, 0.46F, 0.5F, 0.25F);
}

TEST(of_two_surfaces_alike_the_first_counts)
{
    NJS_POINT3 pos = {100.0F, 200.0F, 300.0F};
    struct sides_query found;
    int i;

    setup();
    world_count = 2;
    for (i = 0; i < SIDES; i++) {
        Float at = ((Float *)&pos)[i >> 1] + (i & 1 ? 8.0F : -8.0F);

        wall(0, i, at);
        wall(1, i, at);
        meshes[0][i].flags = 1;
        meshes[1][i].flags = 2;
    }
    zero_find_sides(&found, &pos, 10.0F);
    for (i = 0; i < SIDES; i++) {
        CHECK_INT(found.sides[i].flags, 1);
    }
}

TEST(a_sight_sees_what_there_is)
{
    struct task *task = sight();

    wall(1, SIDE_BELOW, 0.0F); /* past the list's end */
    task->step(task);
    CHECK_INT(kills, 0);
    /* its way goes by both places */
    setup();
    made = 0;
    place(&work.pos, 10.0F, 20.0F, 30.0F);
    place(&AMY->pos, -20.0F, 55.0F, 30.0F);
    zero_look_for_amy(&self);
    check_point(&works[0].scl, -3.0F, 4.0F, 0.0F);
    zero_sight_out = FALSE;
    place(&AMY->pos, 10.0F, 55.0F, 60.0F);
    zero_look_for_amy(&self);
    check_point(&works[1].scl, 0.0F, 4.0F, 3.0F);
    /* just 100 degrees to a side */
    setup();
    zero_sight_saw = TRUE;
    place(&AMY->pos, 0.0F, -5.0F, 50.0F);
    work.ang.y =
        (Angle)(atan2f(1.0F, -0.0F) * ANGLE_PER_RADIAN) - NJM_DEG_ANG(100);
    CHECK_INT(zero_look_for_amy(&self), TRUE);
    /* how far her middle is */
    place(&AMY->pos, 1.0F, -3.0F, 3.0F);
    CHECK_FLOAT(zero_amy_distance2(&(NJS_POINT3){0.0F, 0.0F, 0.0F}), 14.0F);
}

/* a beam from (10, 30, 30) along (2, 3, 6) / 7, its drift about to stop */
static void beam_across(Float length)
{
    beam_setup();
    memset(meshes, 0, sizeof meshes);
    place(&work.pos, 10.0F, 20.0F, 30.0F);
    place(&AMY->pos, -500.0F, -500.0F, -500.0F);
    place(&zero_beam_aim, 30.0F, 60.0F, 90.0F);
    place(&zero_beam_drift, 0.01F, 0.01F, 0.01F);
    place(&zero_beam_points[1], 7.0F, 7.0F, 7.0F);
    zero_beam_length = length;
}

TEST(a_beam_off_every_axis)
{
    beam_across(34.0F);
    place(&zero_beam_last_start, 11.0F, 32.0F, 33.0F);
    zero_beam(&self);
    check_point(&zero_beam_dir, 2.0F / 7.0F, 3.0F / 7.0F, 6.0F / 7.0F);
    check_point(&zero_beam_points[0], 10.0F, 30.0F, 30.0F);
    check_point(&zero_beam_points[1], 20.0F, 45.0F, 60.0F);
    CHECK_INT(made, 1);
    CHECK_NEAR(works[0].ang.x, 0x10000, 8);
    CHECK_NEAR(works[0].ang.y, 0x20000, 8);
    CHECK_NEAR(works[0].ang.z, 0x30000, 8);
    CHECK_INT(zero_locked, FALSE);
    /* it locks on to her 28 along it */
    beam_across(34.0F);
    place(&zero_beam_drift, 0.0F, 0.0F, 0.0F);
    place(&AMY->pos, 18.0F, 37.0F, 54.0F);
    zero_beam(&self);
    CHECK_INT(zero_locked, TRUE);
    /* where its aim is hers, it drifts back */
    beam_setup();
    zero_beam_aim = AMY->pos;
    zero_beam(&self);
    CHECK_FLOAT(zero_beam_drift.x, -0.01F);
    CHECK_FLOAT(zero_beam_drift.y, -0.01F);
    CHECK_FLOAT(zero_beam_drift.z, -0.01F);
}

TEST(just_where_the_beam_locks_and_scorches)
{
    /* it looks each 4 along, short of its end at 40 */
    beam_level(39.0F);
    place(&AMY->pos, -43.9F, 5.0F, 0.0F);
    place(&zero_beam_drift, -0.01F, 0.01F, 0.01F);
    zero_beam(&self);
    CHECK_FLOAT(zero_beam_points[1].x, -40.0F);
    CHECK_INT(zero_locked, FALSE);
    /* she is just 4 off */
    beam_level(40.0F);
    place(&AMY->pos, -20.0F, 5.0F, 4.0F);
    place(&zero_beam_drift, -0.01F, 0.01F, -0.01F);
    zero_beam(&self);
    CHECK_INT(zero_locked, FALSE);
    /* it is stopped where it starts */
    beam_level(40.0F);
    ray_meets = TRUE;
    place(&ray_hit, 0.0F, 10.0F, 0.0F);
    place(&AMY->pos, 0.0F, 5.0F, 0.0F);
    zero_beam(&self);
    CHECK_INT(zero_locked, FALSE);
    /* its hits are just 5 apart */
    beam_level(40.0F);
    ray_meets = zero_beam_hit = TRUE;
    place(&ray_hit, -30.0F, 10.0F, 5.0F);
    place(&zero_beam_last_end, -30.0F, 10.0F, 0.0F);
    zero_beam(&self);
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, zero_sweep_step);
}

TEST(a_marker_of_a_hundredth_stays)
{
    struct task *task;

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_marker_step);
    task->work->mode = MARKER_SWELL;
    task->work->scl.x = 0.01F;
    MARKER_VARS(task->work)->grow = 0.1F;
    task->step(task);
    CHECK_INT(kills, 0);
}

TEST(a_short_link_stands_up)
{
    NJS_POINT3 from = {0.0F, 0.0F, 0.0F};
    int i;

    for (i = 0; i < 3; i++) {
        /* level, then up and down, at just 0.01 across */
        NJS_POINT3 to = {i ? 0.01F : 0.005F,
                         i == 0   ? 0.0F
                         : i == 1 ? 0.1F
                                  : -0.1F,
                         0.0F};

        setup();
        zero_draw_link(&from, &to);
        CHECK_NEAR(drawn[0].x.x * -10.0F, i ? 0.01F : 0.0F, 0.001F);
        CHECK_NEAR(drawn[0].x.y * -10.0F, i ? to.y : 0.005F, 0.001F);
    }
}

static int hidden_drawn;

static void see_hand(void)
{
    if (drawn[draws - 1].what == zero_claw0_object) {
        hidden_drawn = hidden();
    }
}

TEST(the_flying_hand_shows_as_it_draws)
{
    NJS_OBJECT *parts[4] = {zero_hand_object, zero_claw1_object,
                            zero_claw1_tip_object, zero_claw0_object};
    Uint32 flags[4];
    int i;

    setup();
    for (i = 0; i < 4; i++) {
        flags[i] = parts[i]->evalflags;
    }
    hide_hand();
    hidden_drawn = 9;
    draw_hook = see_hand;
    zero_draw_hand();
    draw_hook = NULL;
    CHECK_INT(hidden_drawn, 0);
    for (i = 0; i < 4; i++) {
        CHECK_INT(parts[i]->evalflags, flags[i] | NJD_EVAL_HIDE);
    }
}

/* the hand's step from (10, 20, 30), moving along (2, 3, 6) / 7 toward the
 * place (60, -20, 30) on, which is along (6, -2, 3) / 7 */
static void check_turned(Float at_x, Float at_y, Float at_z, Float ang)
{
    double to[3], length = 0.0;
    int i;

    for (i = 0; i < 3; i++) {
        static const double from[3] = {2.0, 3.0, 6.0}, on[3] = {6.0, -2.0, 3.0};

        to[i] = ((from[i] * 0.825) + (on[i] * 0.175)) / 7.0;
        length += to[i] * to[i];
    }
    for (i = 0; i < 3; i++) {
        to[i] *= 4.0 / sqrt(length);
        CHECK_NEAR(((Float *)&zero_hand_speed)[i], (Float)to[i], 0.0001F);
    }
    check_point(&zero_hand_pos, 10.0F + (Float)to[0], 20.0F + (Float)to[1],
                30.0F + (Float)to[2]);
    for (i = 1; i < CHAIN_POINTS; i++) {
        check_point(&zero_chain[i], ((9.0F + i) * 0.85F) + (at_x * 0.15F),
                    34.0F + (at_y * 0.15F), 4.25F + (at_z * 0.15F));
    }
    if (ang != 0.0F) {
        CHECK_NEAR(zero_hand_pitch,
                   atan2(-to[1], sqrt((to[0] * to[0]) + (to[2] * to[2]))) *
                       32768.0 / 3.14159265,
                   2);
        CHECK_NEAR(zero_hand_ang_y, -atan2(to[2], to[0]) * 32768.0 / 3.14159265,
                   2);
    }
}

TEST(the_hand_turns_on_every_axis)
{
    fly_setup();
    place(&arm_at, 40.0F, 60.0F, 60.0F);
    place(&zero_hand_pos, 10.0F, 20.0F, 30.0F);
    place(&zero_hand_speed, 2.0F, 3.0F, 6.0F);
    place(&zero_lock_pos, 130.0F, -20.0F, 90.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    check_turned(40.0F, 60.0F, 60.0F, 1.0F);
    fly_setup();
    place(&arm_at, 70.0F, 0.0F, 60.0F);
    place(&zero_hand_pos, 10.0F, 20.0F, 30.0F);
    place(&zero_hand_speed, 2.0F, 3.0F, 6.0F);
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_BACK);
    check_turned(70.0F, 0.0F, 60.0F, 0.0F);
}

TEST(just_where_the_hand_turns_back)
{
    fly_setup();
    place(&zero_lock_pos, 500.0F, 50.0F, 0.0F);
    place(&zero_hand_pos, 196.0F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    CHECK_FLOAT(zero_hand_pos.x, 200.0F);
    /* 20 out, or as far as the lock, it hasn't missed */
    fly_setup();
    place(&zero_hand_pos, 14.0F, 50.0F, 0.0F);
    place(&zero_lock_pos, 15.0F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    fly_setup();
    place(&zero_hand_pos, 16.0F, 50.0F, 0.0F);
    place(&zero_lock_pos, 17.0F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    CHECK_FLOAT(zero_hand_pos.x, 20.0F);
    fly_setup();
    place(&zero_hand_pos, 51.0F, 50.0F, 0.0F);
    place(&zero_lock_pos, 55.0F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    CHECK_FLOAT(zero_hand_pos.x, 55.0F);
    /* nor caught her, just 5 off */
    fly_setup();
    place(&AMY->pos, 59.0F, 45.0F, 0.0F);
    CHECK_INT(zero_hand_fly(&self), ZERO_HAND_FLYING);
    /* on its way back, 30 off it slows but doesn't level */
    fly_setup();
    place(&zero_hand_speed, -4.0F, 0.0F, 0.0F);
    place(&zero_hand_pos, 30.0F, 50.0F, 0.0F);
    zero_hand_pitch = 0x100;
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_BACK);
    CHECK_FLOAT(zero_hand_pos.x, 29.0F);
    CHECK_INT(zero_hand_pitch, 0x100);
    zero_hand_ang_y = 0x7f00;
    zero_hand_return(&self);
    CHECK_INT(zero_hand_pitch, 0);
    CHECK_INT(zero_hand_ang_y, 0x8000);
    place(&zero_hand_pos, 1.5F, 50.0F, 0.0F);
    CHECK_INT(zero_hand_return(&self), ZERO_HAND_BACK);
}

TEST(a_shock_waves_edge_goes_to_amy)
{
    struct task *task;
    Float size = 1.0F + (99.0F / 35.0F);

    setup();
    made = 0;
    task = task_create(TASK_WORK, 6, zero_shock_step);
    place(&task->work->pos, 100.0F, 2.0F, 200.0F);
    place(&AMY->pos, 94.0F, 50.0F, 208.0F);
    task->step(task);
    check_point(&task->work->collision->shapes[0].center,
                100.0F - (size * 0.6F), 2.0F, 200.0F + (size * 0.8F));
    CHECK_FLOAT(task->work->scl.y, 198.0F / 35.0F);
}

TEST(an_events_throw_runs_out)
{
    int i;

    for (i = 1; i < 3; i++) {
        fly_setup();
        self.step = zero_event_grab_step;
        zero_locked = TRUE;
        VARS(&work)->timer = i;
        step();
        CHECK_INT(work.mode, i == 1 ? ZERO_REEL : ZERO_THROW);
        CHECK_FLOAT(zero_hand_pos.x, i == 1 ? 50.0F : 54.0F);
    }
}

TEST(when_an_events_zero_is_at_rest)
{
    actor();
    work.pos.y = 9.0F;
    SPEED(&work).y = 0.1F;
    step(); /* slow in the air */
    CHECK_INT(work.mode, ZERO_FALL);
    actor();
    SPEED(&work).y = -1.0F;
    step(); /* fast on the ground */
    CHECK_INT(work.mode, ZERO_FALL);
    actor();
    SPEED(&work).y = -0.1F;
    step(); /* just at 0.1 */
    CHECK_INT(work.mode, ZERO_FALL);
    /* its look at a point goes on */
    actor();
    event.look = EVENT_LOOK_POINT;
    place(&event.look_pos, 0.0F, 9.0F, 50.0F);
    step();
    CHECK_INT(work.ang.y, 0x400);
    /* a turn to an angle keeps its phase */
    actor();
    event.action = EVENT_ACTION_TURN_TO;
    HEAD_AIM(&work) = 0x900;
    TURN_PHASE(&work) = PHASE_HEAD;
    step();
    CHECK_INT(HEAD_TURN(&work), 0x800);
    /* a run goes on from just 1 and half its speed off */
    actor();
    event.action = EVENT_ACTION_RUN;
    SPEED(&work).x = 1.0F;
    place(&event.move.pos, 0.0F, 0.0F, 1.5F);
    step();
    CHECK_INT(work.ang.y, 0x400);
    actor();
    event.action = EVENT_ACTION_MOVE;
    place(&event.move.pos, 0.0F, 0.0F, 0.01F);
    step();
    CHECK_INT(work.ang.y, 0x400);
}
