/* modules/stg09/helpers.c: what Casinopolis's objects share, and its props */
#include "check.h"

#include <stdlib.h>

/* objects.h has one of its own */
#define out_of_view helpers_out_of_view
#include "draw/tree.h"

static void look_at_tree(NJS_OBJECT *object);

#define draw_tree(object) look_at_tree(object)
#include "stg09/helpers.c"
#undef draw_tree
#undef out_of_view

#include "fakes/dreamcast_memory.h"
#include "src/object/objects.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
static NJS_OBJECT lent; /* the collision world's copy */
static Sint32 world_flags;
static int worlds; /* the copies it holds */
static int near; /* player_in_range's answer, and what it was asked */
static NJS_POINT3 near_at;
static Float near_radius, range_asked;
static int climbing;
static int blocks; /* on the heap */
static NJS_POINT3 dust_at;
static Float shown; /* the frame of the last action drawn */

Bool placement_try_leave_by(struct task *task, Float range)
{
    range_asked = range;
    return leaves;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&lent, 0xa5, sizeof lent);
    return &lent;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &lent);
    say("give back;");
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(object, &lent);
    world_flags = flags;
    worlds++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(object, &lent);
    worlds--;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    near_at = *pos;
    near_radius = radius;
    return near;
}

int knuckles_get_activity(int player)
{
    return climbing ? KNUCKLES_CLIMBING : 0;
}

void *heap_alloc(int size)
{
    blocks++;
    return malloc(size);
}

void heap_free(void *mem)
{
    blocks--;
    free(mem);
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    dust_at = *pos;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    shown = frame;
    note_draw(action);
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_FLOAT(x, 10.0F);
    CHECK_INT(updates, 10);
    say("loop %d;", se);
    return 0;
}

/* the object's model, of radius 5 about 0,3,4: its reach is 30 */
static NJS_MATERIAL materials[3];
static NJS_MESHSET meshset;
static NJS_MODEL model = {
    .center = {0.0F, 3.0F, 4.0F}, .r = 5.0F, .mats = materials, .nbMat = 3};
static NJS_OBJECT child;
static NJS_OBJECT object = {.model = &model, .child = &child};
static NJS_MOTION motion = {.nbFrame = 5};
static NJS_ACTION action = {&object, &motion};
static Uint32 seen[3]; /* the materials' flags as last drawn */

static void look_at_tree(NJS_OBJECT *tree)
{
    int i;

    for (i = 0; i < 3; i++) {
        seen[i] = materials[i].attrflags & ~NJD_FLAG_IGNORE_LIGHT;
        seen[i] |= materials[i].attrflags & NJD_FLAG_IGNORE_LIGHT ? 8 : 0;
    }
    draw_tree(tree);
}

static struct collision_shape shapes[2] = {{.center = {1.0F, 2.0F, 3.0F},
                                            .radius = 4.0F,
                                            .size_y = 5.0F,
                                            .size_z = 6.0F},
                                           {.radius = 7.0F}};

static void begin(void)
{
    world_begin();
    draws = registers = worlds = 0;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    memset(&WORK->scl, 0, sizeof WORK->scl);
    WORK->ang.x = 0x111;
    WORK->ang.z = 0x222;
    WORK->flags = 0;
    WORK->collision = NULL;
    SELF->step = SELF->draw = SELF->destructor = NULL;
    world_log[0] = 0;
}

static void step(int count)
{
    while (count--) {
        SELF->step(SELF);
    }
}

TEST(who_is_above_and_below)
{
    begin();
    PLAYER(0)->pos.y = 10.0F;
    PLAYER(1)->pos.y = 20.0F;
    camera.pos.y = 30.0F;
    CHECK_INT(casino_any_below(9.9F), FALSE);
    CHECK_INT(casino_any_below(10.0F), TRUE);
    CHECK_INT(casino_any_above(30.1F), FALSE);
    CHECK_INT(casino_any_above(30.0F), TRUE);
    PLAYER(0)->pos.y = 40.0F;
    CHECK_INT(casino_any_below(20.0F), TRUE);
    CHECK_INT(casino_any_above(40.0F), TRUE);
    PLAYER(1)->pos.y = 50.0F;
    CHECK_INT(casino_any_above(50.0F), TRUE);
    CHECK_INT(casino_any_below(29.0F), FALSE);
    CHECK_INT(casino_any_below(30.0F), TRUE);
    player_work[0] = player_work[1] = NULL;
    CHECK_INT(casino_any_above(31.0F), FALSE);
    CHECK_INT(casino_any_below(29.0F), FALSE);
}

TEST(who_is_in_a_cylinder)
{
    NJS_POINT3 center = {0.0F, 100.0F, 0.0F};
    struct task_work *who[3];
    int i;

    begin();
    who[0] = PLAYER(0);
    who[1] = PLAYER(1);
    who[2] = &camera;
    place(&camera.pos, 5000.0F, 0.0F, 0.0F);
    for (i = 0; i < 3; i++) {
        place(&who[i]->pos, 3.0F, 110.0F, 4.0F);
        CHECK_INT(casino_any_in_cylinder(&center, 25.0F, 10.0F), TRUE);
        CHECK_INT(casino_any_in_cylinder(&center, 24.9F, 10.0F), FALSE);
        CHECK_INT(casino_any_in_cylinder(&center, 25.0F, 9.9F), FALSE);
        who[i]->pos.y = 90.0F;
        CHECK_INT(casino_any_in_cylinder(&center, 25.0F, 10.0F), TRUE);
        who[i]->pos.y = 89.9F;
        CHECK_INT(casino_any_in_cylinder(&center, 25.0F, 10.0F), FALSE);
        who[i]->pos.x = 5000.0F;
    }
    player_work[0] = player_work[1] = NULL;
    CHECK_INT(casino_any_in_cylinder(&center, 25.0F, 10.0F), FALSE);
}

TEST(a_copy_joins_the_world_by_its_size)
{
    static const struct {
        Float radius;
        Uint32 size;
    } sizes[6] = {{14.0F, WORLD_SMALL},  {14.1F, WORLD_MEDIUM},
                  {84.0F, WORLD_MEDIUM}, {84.1F, WORLD_LARGE},
                  {184.0F, WORLD_LARGE}, {184.1F, WORLD_HUGE}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        WORK->ang.y = 0x1234;
        WORK->flags = WORLD_TESTED | 0x40;
        casino_world_add(SELF, &object, sizes[i].radius, WORLD_MOVES);
        CHECK_INT(world_flags,
                  (Sint32)(WORLD_MOVES | WORLD_SOLID | sizes[i].size));
        CHECK_INT(WORK->flags, 0x40);
    }
    CHECK_PTR(lent.model, &model);
    CHECK_PTR(lent.child, &child);
    CHECK_PTR(lent.sibling, NULL);
    CHECK_FLOAT(lent.pos[1], 20.0F);
    CHECK_FLOAT(lent.scl[2], 1.0F);
    CHECK_INT(lent.ang[0] | lent.ang[2] | lent.evalflags, 0);
    CHECK_INT(lent.ang[1], 0x1234);
    casino_world_remove(SELF);
    CHECK_INT(worlds, 0);
    CHECK_LOG("give back;");
    WORLD(WORK)->copy = NULL;
    casino_world_remove(SELF);
    CHECK_LOG("%s", "");
}

TEST(a_copy_is_tested_while_a_player_is_near)
{
    begin();
    casino_world_add(SELF, &object, 10.0F, 0);
    WORK->ang.y = 0x4000;
    WORK->pos.x = 50.0F;
    near = 1;
    casino_world_test_near(SELF, 10.0F);
    CHECK_INT(WORK->flags, WORLD_TESTED);
    CHECK_FLOAT(near_radius, 26.0F);
    CHECK_VEC(near_at, 54.0F, 23.0F, 30.0F, 1e-4F);
    CHECK_FLOAT(lent.pos[0], 50.0F);
    CHECK_INT(lent.ang[1], 0); /* as it was */
    near = 0;
    casino_world_test_near(SELF, 10.0F);
    CHECK_INT(WORK->flags, 0);
    /* a new model turns the copy too */
    near = 1;
    WORK->pos.x = 60.0F;
    casino_world_set_model(SELF, &model, 20.0F);
    CHECK_INT(WORK->flags, WORLD_TESTED);
    CHECK_FLOAT(near_radius, 36.0F);
    CHECK_VEC(near_at, 64.0F, 23.0F, 30.0F, 1e-4F);
    CHECK_FLOAT(lent.pos[0], 60.0F);
    CHECK_INT(lent.ang[1], 0x4000);
    casino_world_set_model(SELF, NULL, 20.0F);
    CHECK_PTR(lent.model, NULL);
    CHECK_INT(WORK->flags, 0);
    near = 0;
    WORK->flags = WORLD_TESTED;
    casino_world_set_model(SELF, &model, 20.0F);
    CHECK_INT(WORK->flags, 0);
    /* and without a copy */
    near = 1;
    WORLD(WORK)->copy = NULL;
    WORK->flags = WORLD_TESTED;
    casino_world_test_near(SELF, 10.0F);
    CHECK_INT(WORK->flags, 0);
    WORK->flags = WORLD_TESTED;
    casino_world_set_model(SELF, &model, 10.0F);
    CHECK_INT(WORK->flags, 0);
    casino_world_set_model(SELF, NULL, 10.0F);
}

#define FORCE ((struct task_force *)SELF->force)

TEST(a_turn_carries_the_player_round)
{
    NJS_VECTOR move = {1.0F, 2.0F, 3.0F};

    begin();
    WORK->ang.y = 0x1000;
    place(&PLAYER(0)->pos, 14.0F, 25.0F, 30.0F);
    casino_turn_to(SELF, NULL, 0x5000);
    CHECK_INT(WORK->ang.y, 0x5000);
    CHECK_INT(FORCE->turn.y, -0x4000);
    /* from 4 along x to 4 along -z */
    CHECK_VEC(FORCE->speed, -4.0F, 0.0F, -4.0F, 1e-4F);
    casino_turn_to(SELF, &move, 0x5000);
    CHECK_VEC(FORCE->speed, 1.0F, 2.0F, 3.0F, 1e-5F);
    CHECK_INT(FORCE->turn.y, 0);
    player_work[0] = NULL;
    casino_turn_to(SELF, &move, 0);
    CHECK_VEC(FORCE->speed, 1.0F, 2.0F, 3.0F, 0.0F);
    casino_turn_to(SELF, NULL, 0);
    CHECK_VEC(FORCE->speed, 0.0F, 0.0F, 0.0F, 0.0F);
}

TEST(only_a_player_on_land_is_carried)
{
    NJS_VECTOR move = {1.0F, 2.0F, 3.0F};

    begin();
    WORK->ang.y = 0x1000;
    place(&PLAYER(0)->pos, 14.0F, 25.0F, 30.0F);
    PLAYER(0)->flags = PLAYER_ON_TASK;
    casino_carry_turn(SELF, &move, 0x4000, 0.0F);
    CHECK_VEC(FORCE->speed, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(FORCE->turn.y, 0);
    PLAYER(0)->flags = PLAYER_ON_LAND;
    casino_carry_turn(SELF, &move, 0x4000, 0.0F);
    CHECK_VEC(FORCE->speed, -3.0F, 2.0F, -1.0F, 1e-4F);
    CHECK_INT(FORCE->turn.y, -0x4000);
    CHECK_INT(WORK->ang.y, 0x1000);
    casino_carry_turn(SELF, NULL, 0x4000, 0.0F);
    CHECK_VEC(FORCE->speed, -4.0F, 0.0F, -4.0F, 1e-4F);
    player_work[0] = NULL;
    casino_carry_turn(SELF, NULL, 0x4000, 0.0F);
    CHECK_VEC(FORCE->speed, 0.0F, 0.0F, 0.0F, 0.0F);
}

TEST(a_climbing_knuckles_is_moved_himself)
{
    NJS_VECTOR move = {1.0F, 2.0F, 3.0F};

    begin();
    casino_world_add(SELF, &object, 10.0F, 0);
    climbing = TRUE;
    their_records[0].ground_object = &lent;
    PLAYER(0)->flags = PLAYER_ON_LAND;
    FORCE->turn.y = 77;
    place(&PLAYER(0)->pos, 14.0F, 25.0F, 30.0F);
    casino_carry_turn(SELF, NULL, 0x4000, 8.0F);
    CHECK_VEC(PLAYER(0)->pos, 10.0F, 25.0F, 22.0F, 1e-3F);
    CHECK_INT(FORCE->turn.y, 77);
    casino_carry_turn(SELF, &move, 0, 8.0F);
    CHECK_VEC(PLAYER(0)->pos, 11.0F, 27.0F, 25.0F, 1e-3F);
    /* not when ten or more from radius, nor on the axis */
    casino_carry_turn(SELF, NULL, 0x4000, 20.0F);
    CHECK_INT(FORCE->turn.y, -0x4000);
    CHECK_VEC(PLAYER(0)->pos, 11.0F, 27.0F, 25.0F, 1e-3F);
    FORCE->turn.y = 77;
    place(&PLAYER(0)->pos, 10.05F, 25.0F, 30.0F);
    casino_carry_turn(SELF, NULL, 0x4000, 5.0F);
    CHECK_INT(FORCE->turn.y, -0x4000);
    /* nor on another's wall */
    FORCE->turn.y = 77;
    place(&PLAYER(0)->pos, 14.0F, 25.0F, 30.0F);
    their_records[0].ground_object = &object;
    casino_carry_turn(SELF, NULL, 0x2000, 8.0F);
    CHECK_INT(FORCE->turn.y, -0x2000);
    present[0] = FALSE;
    casino_carry_turn(SELF, NULL, 0x1000, 8.0F);
    CHECK_INT(FORCE->turn.y, -0x1000);
}

TEST(markers_span_their_size)
{
    begin();
    casino_draw_sphere(&WORK->pos, 20.0F);
    CHECK_PTR(drawn[0].what, &marker_object);
    CHECK_FLOAT(drawn[0].at.y, 20.0F);
    CHECK_NEAR(njScalor(&drawn[0].y), 2.0F, 1e-5F);
    casino_draw_cylinder(&WORK->pos, 20.0F, 50.0F);
    CHECK_PTR(drawn[1].what, &marker_cylinder_object);
    CHECK_NEAR(njScalor(&drawn[1].x), 2.0F, 1e-5F);
    CHECK_NEAR(njScalor(&drawn[1].y), 5.0F, 1e-5F);
    CHECK_NEAR(njScalor(&drawn[1].z), 2.0F, 1e-5F);
    CHECK_POPPED();
}

static NJS_TEX uvs[2] = {{100, 200}, {-5, 7}};

TEST(shifted_uvs_are_shared)
{
    struct uv_shift rows[2] = {{&meshset, 2, 10, 4096 + 3},
                               {&meshset, 2, -1, 0}};

    meshset.vertuv = (NJS_COLOR *)uvs;
    uv_shift_make(rows, 2);
    uv_shift_make(rows, 2);
    CHECK_INT(blocks, 2);
    CHECK_INT(rows[0].users, 2);
    CHECK_INT(rows[0].shifted[0].u, 110);
    CHECK_INT(rows[0].shifted[0].v, 203);
    CHECK_INT(rows[0].shifted[1].u, 5);
    CHECK_INT(rows[0].shifted[1].v, 10);
    /* a step back is one on, round 4096 */
    CHECK_INT(rows[1].shifted[0].u, 4195);
    uv_shift_use(rows, 1);
    CHECK_PTR(meshset.vertuv, rows[0].shifted);
    uv_shift_use(rows, 2);
    CHECK_PTR(meshset.vertuv, rows[1].shifted);
    uv_shift_restore(rows, 2);
    CHECK_PTR(meshset.vertuv, uvs);
    uv_shift_free(rows, 2);
    CHECK_INT(blocks, 2);
    uv_shift_free(rows, 2);
    CHECK_INT(blocks, 0);
    CHECK_PTR(rows[0].shifted, NULL);
}

TEST(scrolled_uvs_go_to_the_room_given)
{
    struct uv_scroll rows[2] = {{&meshset, 2, 3, -2}, {&meshset, 1, 0, 5}};
    NJS_TEX room[4] = {{0}};

    meshset.vertuv = (NJS_COLOR *)uvs;
    uv_scroll_save(rows, 2);
    frame_step = 1;
    uv_scroll_move(rows, 2, room, 10);
    CHECK_PTR(meshset.vertuv, uvs);
    frame_step = 0;
    uv_scroll_move(rows, 1, room, 1024 + 10);
    CHECK_PTR(meshset.vertuv, room);
    CHECK_INT(room[0].u, 130);
    CHECK_INT(room[0].v, 200 + 4076);
    CHECK_INT(room[1].u, 25);
    CHECK_INT(room[2].v, 0);
    uv_scroll_move(rows, 2, room, 10);
    CHECK_PTR(meshset.vertuv, room + 2);
    CHECK_INT(room[2].u, 100);
    CHECK_INT(room[2].v, 250);
    CHECK_INT(room[3].v, 0);
    uv_scroll_restore(rows, 2);
    CHECK_PTR(meshset.vertuv, uvs);
    uv_scroll_release(rows, 2);
}

TEST(swapped_textures_go_back)
{
    struct texture_swap rows[2] = {{&materials[0], 7}, {&materials[1], 8}};

    materials[0].attr_texId = 1;
    materials[1].attr_texId = 2;
    texture_swap_save(rows, 2);
    texture_swap_use(rows, 2);
    CHECK_INT(materials[0].attr_texId, 7);
    CHECK_INT(materials[1].attr_texId, 8);
    texture_swap_restore(rows, 2);
    CHECK_INT(materials[0].attr_texId, 1);
    CHECK_INT(materials[1].attr_texId, 2);
    texture_swap_release(rows, 2);
}

TEST(a_palette_blends_each_byte)
{
    static Uint32 from[512], to[512], out[513];

    from[0] = 0xff804000;
    to[0] = 0x000040ff;
    from[511] = 0x01010101;
    to[511] = 0x05050505;
    out[512] = 99;
    casino_blend_palette(from, to, out, 0.0F);
    CHECK_INT((Sint32)out[0], (Sint32)0xff804000);
    casino_blend_palette(from, to, out, 1.0F);
    CHECK_INT((Sint32)out[0], 0x000040ff);
    casino_blend_palette(from, to, out, 0.25F);
    CHECK_INT((Sint32)out[0], (Sint32)0xbf60403f);
    CHECK_INT((Sint32)out[511], 0x02020202);
    CHECK_INT(out[512], 99);
    dreamcast_map(0x0cb70000, 0x20000);
    *(Uint32 *)SET_AREA_4 = 0x10101010;
    *(Uint32 *)SET_AREA_5 = 0x20202020;
    casino_blend_set_areas(0.5F);
    CHECK_INT((Sint32)draw_palettes[DRAW_PLAYER_PALETTE][0], 0x18181818);
}

TEST(dust_comes_toward_the_camera)
{
    NJS_POINT3 pos = {110.0F, 0.0F, 0.0F};
    NJS_VECTOR speed = {0.0F, 1.0F, 0.0F};

    place(&camera.pos, 10.0F, 0.0F, 0.0F);
    casino_dust_toward_camera(&pos, &speed, 1.0F, 20.0F);
    CHECK_VEC(dust_at, 90.0F, 0.0F, 0.0F, 1e-4F);
    casino_dust_toward_camera(&pos, &speed, 1.0F, 100.0F);
    CHECK_VEC(dust_at, 110.0F, 0.0F, 0.0F, 1e-4F);
    casino_dust_toward_camera(&pos, &speed, 1.0F, 150.0F);
    CHECK_VEC(dust_at, 110.0F, 0.0F, 0.0F, 1e-4F);
}

/* the starts, each with its own arguments */
static struct uv_scroll scrolls[1];
static struct uv_shift shifts[2];
static struct texture_swap swaps[2];

enum prop {
    MODEL,
    SOLID,
    SCALED_SOLID,
    RANGED_SCALED,
    UNLIT,
    RANGED,
    MOTION_PROP,
    PUSHED_PROP,
    SWAP_SOLID,
    SHIFT_SOLID, /* the last with shapes */
    SCALED,
    SCALED_ZXY,
    SPIN_PROP,
    SCROLL_PROP,
    SCROLL_SOUND,
    SHIFT_PROP,
    WORLD_PROP,
    SHIFT_WORLD,
    SHIFT_MOVES,
    SWAP_TURN,
    SWAP_WORLD,
    PROPS
};

static void start(enum prop kind)
{
    begin();
    meshset.vertuv = (NJS_COLOR *)uvs;
    scrolls[0].meshset = &meshset;
    scrolls[0].count = 2;
    scrolls[0].step_u = 1;
    shifts[0].meshset = shifts[1].meshset = &meshset;
    shifts[0].count = shifts[1].count = 2;
    swaps[0].material = swaps[1].material = materials;
    swaps[0].texture = 11;
    swaps[1].texture = 12;
    materials[0].attr_texId = 1;
    switch (kind) {
    case MODEL:
        model_prop_start(SELF, &model, shapes, 2);
        break;
    case SOLID:
        solid_prop_start(SELF, &object, shapes, 2);
        break;
    case SCALED_SOLID:
        scaled_solid_prop_start(SELF, &object, shapes, 2);
        break;
    case RANGED_SCALED:
        ranged_scaled_solid_prop_start(SELF, 500.0F, &object, shapes, 2);
        break;
    case UNLIT:
        unlit_prop_start(SELF, 499.0F, &object, shapes, 2);
        break;
    case RANGED:
        ranged_prop_start(499.0F, SELF, &object, shapes, 2);
        break;
    case MOTION_PROP:
        motion_prop_start(SELF, &action, shapes, 2);
        break;
    case PUSHED_PROP:
        pushed_prop_start(SELF, &object, shapes, &action);
        break;
    case SWAP_SOLID:
        swap_solid_prop_start(SELF, &object, shapes, 2, swaps, 2, 1);
        break;
    case SHIFT_SOLID:
        shift_solid_prop_start(SELF, &object, shapes, 2, shifts, 1, 2);
        break;
    case SCALED:
        scaled_prop_start(SELF, &object);
        break;
    case SCALED_ZXY:
        scaled_zxy_prop_start(SELF, &object);
        break;
    case SPIN_PROP:
        spin_prop_start(SELF, &object, 0x100);
        break;
    case SCROLL_PROP:
        scroll_prop_start(SELF, &object, scrolls, 1);
        break;
    case SCROLL_SOUND:
        scroll_sound_prop_start(SELF, &object, scrolls, 1, 55);
        break;
    case SHIFT_PROP:
        shift_prop_start(SELF, &object, shifts, 1, 2);
        break;
    case WORLD_PROP:
        world_prop_start(SELF, &object);
        break;
    case SHIFT_WORLD:
        shift_world_prop_start(SELF, &object, shifts, 1, 2);
        break;
    case SHIFT_MOVES:
        shift_motion_prop_start(SELF, &action, shifts, 1, 2);
        break;
    case SWAP_TURN:
        swap_turn_prop_start(SELF, &object, swaps, 2, 1);
        break;
    default:
        swap_world_prop_start(SELF, &object, swaps, 2, 1);
        break;
    }
}

TEST(every_prop_starts_steps_and_ends)
{
    int i;
    Bool world, solid, ranged;

    for (i = 0; i < PROPS; i++) {
        world = i >= WORLD_PROP;
        solid = i <= SHIFT_SOLID;
        ranged = i >= RANGED_SCALED && i <= RANGED;
        /* out of range it does nothing */
        leaves = TRUE;
        start(i);
        CHECK_PTR(SELF->step, NULL);
        CHECK_PTR(WORK->collision, NULL);
        CHECK_INT(worlds + blocks, 0);
        leaves = FALSE;
        start(i);
        CHECK_FLOAT(range_asked, ranged ? 500.0F : RANGE);
        CHECK_INT(worlds, world);
        CHECK_INT(WORK->collision != NULL, solid);
        if (solid) {
            CHECK_INT(WORK->collision->kind, COLLISION_OBJECT);
            CHECK_INT(WORK->collision->count, i == PUSHED_PROP ? 1 : 2);
        }
        CHECK_INT(blocks, i == SHIFT_SOLID || i == SHIFT_PROP ||
                                  i == SHIFT_WORLD || i == SHIFT_MOVES
                              ? 2
                              : 0);
        step(1);
        CHECK_FLOAT(range_asked, ranged ? 500.0F : RANGE);
        CHECK_INT(draws, 1);
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
        CHECK_PTR(drawn[0].what, i == MODEL ? (void *)&model
                                 : i == MOTION_PROP || i == SHIFT_MOVES
                                     ? (void *)&action
                                     : (void *)&object);
        CHECK_INT(registers, solid);
        SELF->draw(SELF);
        CHECK_INT(draws, 2);
        CHECK_POPPED();
        /* a frame's later steps draw nothing, but for two that do */
        frame_step = 1;
        step(1);
        CHECK_INT(draws, i == MODEL || i == PUSHED_PROP ? 3 : 2);
        frame_step = 0;
        /* and so with one that goes */
        leaves = TRUE;
        draws = registers = 0;
        step(1);
        SELF->draw(SELF);
        CHECK_INT(draws + registers, 0);
        if (SELF->destructor) {
            SELF->destructor(SELF);
        }
        CHECK_INT(worlds + blocks, 0);
        CHECK_PTR(meshset.vertuv, uvs);
        CHECK_INT(materials[0].attr_texId, 1);
    }
}

TEST(every_prop_in_the_editor)
{
    static const struct {
        enum prop kind;
        const char *said;
    } labels[] = {
        {UNLIT, "print 19 -> Light Ignore;"},
        {MOTION_PROP, "print 20 Mot Pitch;"},
        {PUSHED_PROP, "print 19 AnimSpd;"},
        {SWAP_SOLID, "print 21 Pitch;"},
        {SHIFT_SOLID, "print 21 Pitch;"},
        {SPIN_PROP, "print 19 RotSpd;"},
        {SCROLL_PROP, "print 21 Speed;"},
        {SHIFT_PROP, "print 21 Pitch;"},
        {SHIFT_WORLD, "print 21 Pitch;"},
        {SHIFT_MOVES, "print 20 Mot Pitch;print 21 UV Pitch;"},
        {SWAP_TURN, "print 20 RotSpd;print 21 Pitch;"},
        {SWAP_WORLD, "print 21 Pitch;"},
    };
    int i;

    editing = TRUE;
    for (i = 0; i < (int)(sizeof labels / sizeof labels[0]); i++) {
        start(labels[i].kind);
        CHECK_PTR(WORK->collision, NULL);
        if (labels[i].kind == SWAP_SOLID || labels[i].kind == SHIFT_SOLID) {
            continue; /* whose steps register a record all the same */
        }
        step(1);
        CHECK_LOG("%s", labels[i].said);
        CHECK_INT(registers, 0);
    }
    start(WORLD_PROP);
    CHECK_INT(worlds, 0);
    start(SHIFT_WORLD);
    CHECK_INT(worlds, 1);
    start(SOLID);
    CHECK_INT(WORK->ang.x, 0x111);
    step(1);
    CHECK_INT(registers, 0);
}

TEST(which_props_stand_upright)
{
    int i;

    for (i = 0; i <= SHIFT_SOLID; i++) {
        start(i);
        CHECK_INT(WORK->ang.z, i == MOTION_PROP || i >= SWAP_SOLID ? 0x222 : 0);
    }
}

TEST(a_scaled_prop_s_shapes_grow_with_it)
{
    begin();
    place(&WORK->scl, 1.0F, 2.0F, -3.0F);
    scaled_solid_prop_start(SELF, &object, shapes, 2);
    CHECK_VEC(WORK->scl, 1.0F, 2.0F, -1.0F, 0.0F);
    CHECK_FLOAT(WORK->collision->shapes[0].radius, 8.0F);
    CHECK_FLOAT(WORK->collision->shapes[0].size_y, 15.0F);
    CHECK_FLOAT(WORK->collision->shapes[0].size_z, 0.0F);
    CHECK_VEC(WORK->collision->shapes[0].center, 2.0F, 6.0F, 0.0F, 0.0F);
    CHECK_FLOAT(WORK->collision->shapes[1].radius, 14.0F);
    CHECK_INT(stub_calls("collision_set_radius"), 1);
    step(1);
    CHECK_NEAR(njScalor(&drawn[0].x), 2.0F, 1e-5F);
    CHECK_NEAR(njScalor(&drawn[0].y), 3.0F, 1e-5F);
    CHECK_NEAR(njScalor(&drawn[0].z), 0.0F, 1e-5F);
}

TEST(a_turned_prop_turns_y_then_x_then_z)
{
    static const enum prop kinds[2] = {SCALED_ZXY, MOTION_PROP};
    int i;

    for (i = 0; i < 2; i++) {
        start(kinds[i]);
        WORK->ang.x = WORK->ang.y = WORK->ang.z = 0x4000;
        step(1);
        CHECK_VEC(drawn[0].x, -1.0F, 0.0F, 0.0F, 1e-5F);
    }
}

TEST(an_unlit_prop_gives_its_flags_back)
{
    materials[0].attrflags = 1;
    materials[1].attrflags = 2 | NJD_FLAG_IGNORE_LIGHT;
    materials[2].attrflags = 4;
    start(UNLIT);
    step(1);
    CHECK_INT(WORK->submode, 0);
    CHECK_INT(seen[0], 1 | 8);
    CHECK_INT(seen[1], 2 | 8);
    CHECK_INT(seen[2], 4 | 8);
    CHECK_INT(materials[0].attrflags, 1);
    CHECK_INT((Sint32)materials[1].attrflags,
              (Sint32)(2 | NJD_FLAG_IGNORE_LIGHT));
    CHECK_INT(materials[2].attrflags, 4);
    begin();
    WORK->scl.x = 3.9F;
    unlit_prop_start(SELF, 499.0F, &object, shapes, 2);
    CHECK_INT(WORK->submode, 1);
    WORK->scl.x = 2.0F;
    step(1);
    CHECK_INT(WORK->submode, 1); /* read again in the editor alone */
    CHECK_INT(seen[0], 1);
    CHECK_INT(seen[1], 2); /* lit, whatever its own flags say */
    editing = TRUE;
    step(1);
    CHECK_INT(WORK->submode, 0);
}

TEST(a_moving_prop_goes_round)
{
    int i;

    start(MOTION_PROP);
    WORK->scl.y = 1.5F;
    for (i = 0; i < 6; i++) {
        step(1);
        CHECK_FLOAT(shown, (i % 3) * 1.5F);
    }
    start(SHIFT_MOVES);
    WORK->scl.y = 2.0F;
    for (i = 0; i < 6; i++) {
        step(1);
        CHECK_FLOAT(shown, (i % 2) * 2.0F);
    }
}

TEST(a_spinning_prop_spins)
{
    start(SPIN_PROP);
    WORK->scl.x = -45.0F;
    step(1);
    CHECK_VEC(drawn[0].x, 1.0F, 0.0F, 0.0F, 1e-6F);
    CHECK_INT(SPIN(WORK)->turn[0], 0xe101);
    WORK->ang.y = -0xe101;
    step(1);
    CHECK_VEC(drawn[1].x, 1.0F, 0.0F, 0.0F, 1e-5F);
}

/* push the prop from before to now */
static void push(Float before, Float now)
{
    place(&player_before, before, 20.0F, 30.0F);
    place(&PLAYER(0)->pos, now, 20.0F, 30.0F);
    touch(WORK->collision, &players[0].task);
}

TEST(a_pushed_prop_plays_once)
{
    int i;

    start(PUSHED_PROP);
    WORK->scl.x = -1.5F;
    step(3);
    CHECK_FLOAT(PUSHED(WORK)->frame, 0.0F);
    push(15.0F, 14.9F); /* too slowly */
    step(1);
    CHECK_FLOAT(PUSHED(WORK)->frame, 0.0F);
    push(15.0F, 14.0F);
    PLAYER(0)->flags = PLAYER_ON_TASK;
    step(1);
    CHECK_FLOAT(PUSHED(WORK)->frame, 0.0F);
    PLAYER(0)->flags = PLAYER_ON_TASK | PLAYER_ON_LAND;
    toucher.owner = &players[1].task;
    step(1);
    CHECK_FLOAT(PUSHED(WORK)->frame, 0.0F);
    toucher.owner = &players[0].task;
    CHECK_PTR(drawn[draws - 1].what, &object);
    step(1);
    CHECK_FLOAT(PUSHED(WORK)->frame, 1.5F);
    push(14.0F, 15.0F);
    step(1);
    CHECK_PTR(drawn[draws - 1].what, &action);
    CHECK_FLOAT(PUSHED(WORK)->frame, 3.0F);
    step(1);
    CHECK_FLOAT(PUSHED(WORK)->frame, 0.0F);
    PLAYER(0)->flags = 0;
    push(15.0F, 14.0F);
    step(1);
    CHECK_FLOAT(PUSHED(WORK)->frame, 1.5F);
    SELF->draw(SELF);
    CHECK_FLOAT(shown, 1.5F);
    /* round and round in the editor */
    editing = TRUE;
    PUSHED(WORK)->frame = 0.0F;
    for (i = 1; i < 7; i++) {
        step(1);
        CHECK_FLOAT(PUSHED(WORK)->frame, (i % 3) * 1.5F);
    }
}

TEST(a_scrolling_prop_scrolls_and_sounds)
{
    start(SCROLL_PROP);
    WORK->scl.z = -2.5F;
    step(3);
    CHECK_INT((Sint16)WORK->timer, -6);
    CHECK_LOG("%s", "");
    out_of_view = TRUE;
    step(1);
    CHECK_INT(draws, 3);
    out_of_view = FALSE;
    start(SCROLL_SOUND);
    step(2);
    CHECK_LOG("loop 55;loop 55;");
    frame_step = 1;
    step(1);
    CHECK_LOG("%s", "");
    editing = TRUE;
    frame_step = 0;
    step(1);
    CHECK_LOG("print 21 Speed;loop 55;");
}

TEST(phases_change_by_the_pitch)
{
    static const enum prop kinds[8] = {SHIFT_PROP,  SHIFT_WORLD, SHIFT_MOVES,
                                       SHIFT_SOLID, SWAP_SOLID,  SWAP_TURN,
                                       SWAP_WORLD,  PROPS};
    int i, steps, phases;

    for (i = 0; kinds[i] != PROPS; i++) {
        phases = i < 4 ? 3 : 2;
        start(kinds[i]);
        WORK->scl.z = 3.0F;
        for (steps = 1; steps <= 40; steps++) {
            step(1);
            CHECK_INT(WORK->mode, steps / 5 % phases);
        }
        /* a negative pitch changes them each step */
        start(kinds[i]);
        WORK->scl.z = -5.0F;
        for (steps = 1; steps <= 9; steps++) {
            step(1);
            CHECK_INT(WORK->mode, steps % phases);
        }
        out_of_view = TRUE;
        draws = 0;
        step(1);
        CHECK_INT(draws, kinds[i] == SHIFT_MOVES);
        out_of_view = FALSE;
        SELF->destructor(SELF);
    }
}

TEST(a_copy_s_reach_is_its_model_s)
{
    static const enum prop kinds[5] = {WORLD_PROP, SHIFT_WORLD, SHIFT_MOVES,
                                       SWAP_TURN, SWAP_WORLD};
    int i;

    near = 1;
    model.r = 5.75F;
    for (i = 0; i < 5; i++) {
        start(kinds[i]);
        step(1);
        /* three keep it whole, in a count */
        CHECK_FLOAT(near_radius, i < 3 ? 46.0F : 46.75F);
        CHECK_INT(WORK->flags & WORLD_TESTED, WORLD_TESTED);
        CHECK_PTR(lent.child, i == 1 || i == 2 ? NULL : &child);
        SELF->destructor(SELF);
    }
}

TEST(a_turning_prop_carries_the_player)
{
    start(SWAP_TURN);
    WORK->scl.y = 90.0F;
    place(&PLAYER(0)->pos, 14.0F, 25.0F, 30.0F);
    step(1);
    CHECK_NEAR(WORK->ang.y, 0x4000, 1.0F);
    CHECK_VEC(FORCE->speed, -4.0F, 0.0F, -4.0F, 1e-3F);
    CHECK_INT(lent.ang[1], 0);
}
