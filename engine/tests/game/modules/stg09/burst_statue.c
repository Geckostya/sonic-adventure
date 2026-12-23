/* modules/stg09/burst_statue.c: the statue's burst, its pieces' flight and
 * bounces, and the shards and the sphere that follow it */
#include "check.h"

#include "stg09/burst_statue.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define IT_SHAPE(i) (&children[0].shapes[i])
#define BURST (VARS(IT)->burst)
#define PIECE(i) (&BURST->pieces[i])

static NJS_MATRIX stack[16];
static struct task_work hero, other_work;
static struct task other;
static struct collision_work other_record;
static struct player record;
static NJS_MODEL models[PIECES], world_model, glow_model, shard_model;
static NJS_MATERIAL glow_mat;
static char rooms[2][16384];
static int allocs, frees;
static Bool leaving, editing, near, testing, event, comp, seen;
static int character, sonics, world_adds, world_removes, world_sets;
static int slams, bursts, shakes, strong_shakes, overrides, restores;
static int trees, draws, dusts, moves, prints, spheres, materials, radii;
static NJS_OBJECT *last_tree;
static NJS_MODEL *first_model, *last_model;
static NJS_POINT3 dust_pos, drawn_at, drawn_side, moved_to, pushed;
static NJS_VECTOR dust_speed;
static Float dust_scale, asked_range, alphas[2], view_radius;
static Uint32 glow_flags;

void *heap_alloc(int size)
{
    CHECK(allocs < 2);
    CHECK(size <= (int)sizeof rooms[0]);
    memset(rooms[allocs], 0x55, sizeof rooms[0]);
    return rooms[allocs++];
}

void heap_free(void *mem)
{
    /* the pieces go first */
    CHECK_PTR(mem, rooms[1 - frees]);
    frees++;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, TASK);
    asked_range = range;
    return leaving;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_FLOAT(pos->x, 100.0F);
    CHECK_FLOAT(pos->z, 300.0F);
    if (radius == 110.0F) {
        CHECK_FLOAT(pos->y, 81.0F);
        return testing;
    }
    CHECK_FLOAT(pos->y, 200.0F);
    CHECK_FLOAT(radius, 360000.0F);
    return near;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &record;
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    moved_to.x = x;
    moved_to.y = y;
    moved_to.z = z;
    moves++;
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    pushed.x = x;
    pushed.y = y;
    pushed.z = z;
}

void sonic_statue_step(struct task *task)
{
    CHECK_PTR(task, TASK);
    sonics++;
}

Bool camera_at_event_level(void)
{
    return event;
}

Bool camera_at_comp_level(void)
{
    return comp;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK(step == camera_step_pose);
    CHECK_INT(adjust, 0);
    CHECK_INT(type, 0);
    overrides++;
}

void camera_restore(void)
{
    restores++;
}

void casino_world_add(struct task *task, NJS_OBJECT *object, Float radius,
                      Sint32 flags)
{
    CHECK_PTR(task, TASK);
    CHECK_PTR(object, &burst_statue_world_object);
    CHECK_FLOAT(radius, 200.0F);
    CHECK_INT(flags, WORLD_MOVES);
    world_adds++;
}

void casino_world_remove(struct task *task)
{
    CHECK_PTR(task, TASK);
    world_removes++;
}

void casino_world_set_model(struct task *task, NJS_MODEL *model, Float radius)
{
    CHECK_PTR(task, TASK);
    CHECK_PTR(model, &world_model);
    CHECK_FLOAT(radius, 200.0F);
    world_sets++;
}

void casino_dust_toward_camera(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale,
                               Float inset)
{
    CHECK_FLOAT(inset, 20.0F);
    dust_pos = *pos;
    dust_speed = *speed;
    dust_scale = scale;
    dusts++;
}

void casino_set_texture(int acts)
{
    CHECK_INT(acts, CASINO_TEXTURES_ACTS_12);
}

void casino_draw_sphere(NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &IT->pos);
    CHECK_FLOAT(radius, 5.0F);
    spheres++;
}

void collision_set_radius(struct collision_work *collision)
{
    CHECK_PTR(collision, &children[0].collision);
    radii++;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(y, 200.0F);
    CHECK_FLOAT(z, 300.0F);
    view_radius = radius;
    return seen;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red, 0.0F);
    CHECK_FLOAT(green, 0.0F);
    CHECK_FLOAT(blue, 0.0F);
    alphas[materials++ % 2] = alpha;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    if (object->model != NULL && object->model->mats != NULL) {
        glow_flags = object->model->mats[0].attrflags;
    }
    trees++;
}

void draw_model(NJS_MODEL *model)
{
    if (!draws++) {
        first_model = model;
        drawn_at = placed(0.0F, 0.0F, 0.0F);
        drawn_side = placed(1.0F, 0.0F, 0.0F);
    }
    last_model = model;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    CHECK(se == SE_SLAM || se == 240);
    if (se == SE_SLAM) {
        slams++;
    } else {
        bursts++;
    }
    return 0;
}

void vibration_start(int port, int power, int freq, int time)
{
    CHECK_INT(port, 0);
    if (power == 5) {
        CHECK_INT(freq, 55);
        CHECK_INT(time, 2);
        strong_shakes++;
    } else {
        CHECK_INT(power, 3);
        CHECK_INT(freq, 20);
        CHECK_INT(time, 0);
        shakes++;
    }
}

void njPrintC(Int location, const char *string)
{
    CHECK_INT(location, NJM_LOCATION(18, 19));
    CHECK_STR(string, "-> Scale");
    prints++;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* a task at 100, 200, 300, not yet stepped */
static void place(void (*step)(struct task *task))
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&other_work, 0, sizeof other_work);
    memset(&record, 0, sizeof record);
    allocs = frees = 0;
    leaving = editing = event = comp = FALSE;
    near = testing = seen = TRUE;
    character = CHARACTER_KNUCKLES;
    sonics = world_adds = world_removes = world_sets = 0;
    slams = bursts = shakes = strong_shakes = overrides = restores = 0;
    trees = draws = dusts = moves = prints = spheres = materials = radii = 0;
    burst_statue_leader = NULL;
    camera_pose_taken = TRUE;
    player_work[0] = &hero;
    for (i = 0; i < PIECES; i++) {
        burst_statue_pieces[i]->model = &models[i];
        burst_statue_pieces[i]->pos[0] = (Float)i;
        burst_statue_pieces[i]->pos[1] = 31.0F;
        burst_statue_pieces[i]->pos[2] = -15.5F;
    }
    burst_statue_world_object.model = &world_model;
    burst_statue_glow_object.model = &glow_model;
    glow_model.mats = &glow_mat;
    glow_mat.attrflags = 1;
    task_create(TASK_WORK, 2, step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
}

/* a standing statue that player 0 stands on, with an attack on it */
static void begin(void)
{
    place(sonic_statue_knuckles_step);
    run(1);
    hero.flags = PLAYER_ON_LAND;
    other_work.flags = PLAYER_ON_LAND;
    other.work = &other_work;
    other_record.owner = &other;
    IT->collision->hit = &other_record;
    IT->collision->flags = COLLISION_HIT;
    IT->flags = COLLISION_DAMAGED;
    record.shadow.below = 50.0F;
}

/* a statue that has just burst */
static void burst(void)
{
    begin();
    run(1);
    CHECK_INT(IT->mode, STATUE_BURSTING);
}

/* ---- the statue ---------------------------------------------------------- */

TEST(sonic_finds_another_statue)
{
    place(sonic_statue_knuckles_step);
    leaving = TRUE;
    run(1);
    CHECK_FLOAT(asked_range, 360010.0F);
    CHECK_INT(allocs, 0);
    leaving = FALSE;
    character = CHARACTER_SONIC;
    run(1);
    CHECK_INT(sonics, 1);
    CHECK_INT(allocs, 0);
    character = CHARACTER_BIG;
    run(1);
    CHECK_INT(sonics, 1);
    CHECK_INT(allocs, 2);
}

TEST(the_statue_starts_standing)
{
    int i;

    place(sonic_statue_knuckles_step);
    IT->mode = 3;
    IT->timer = 9;
    run(1);
    CHECK_INT(IT->mode, STATUE_STANDING);
    CHECK_INT(IT->timer, 0);
    CHECK_PTR(burst_statue_leader, IT);
    CHECK_INT(world_adds, 1);
    CHECK_INT(children[0].collision.count, 7);
    for (i = 0; i < 7; i++) {
        CHECK_INT(!!(IT_SHAPE(i)->flags & SHAPE_OFF), i == 1);
    }
    CHECK_INT(BURST->count, 168);
    CHECK_INT(trees, 0);
    TASK->destructor(TASK);
    CHECK_INT(world_removes, 1);
    CHECK_INT(frees, 2);
    CHECK_PTR(burst_statue_leader, NULL);
}

TEST(only_the_first_statue_leads)
{
    static struct task_work first;

    place(sonic_statue_knuckles_step);
    burst_statue_leader = &first;
    run(1);
    CHECK_PTR(burst_statue_leader, &first);
    TASK->destructor(TASK);
    CHECK_PTR(burst_statue_leader, &first);
}

TEST(the_editor_only_shows_the_statue)
{
    place(sonic_statue_knuckles_step);
    editing = TRUE;
    run(1);
    CHECK_PTR(burst_statue_leader, NULL);
    CHECK_INT(world_adds, 0);
    CHECK_PTR(IT->collision, NULL);
    run(1);
    CHECK_INT(trees, 2);
    CHECK_INT(world_sets, 0);
    CHECK_INT(IT->timer, 0);
}

TEST(a_standing_statue_draws_with_its_glow)
{
    begin();
    IT->flags = 0;
    IT->ang.y = 0x4000;
    IT->timer = 18; /* a quarter of the pulse, at 5 degrees a step */
    run(1);
    CHECK_INT(trees, 2);
    CHECK_PTR(first_model, NULL);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 299.0F);
    CHECK_INT(glow_flags, GLOW_FLAGS);
    CHECK_INT((int)glow_mat.attrflags, 1); /* its own stay */
    CHECK_INT(materials, 2);
    CHECK_NEAR(alphas[0], 1.0F, 1e-3F);
    CHECK_FLOAT(alphas[1], 0.0F);
    CHECK_INT(world_sets, 1);
    CHECK_INT(registered, 1);
    CHECK_INT(IT->timer, 19);
    TASK->draw(TASK);
    CHECK_INT(trees, 4);
    near = FALSE;
    run(1);
    TASK->draw(TASK);
    CHECK_INT(trees, 4);
    CHECK_INT(world_sets, 1);
    CHECK_INT(IT->timer, 19);
}

TEST(its_timer_holds_at_its_end)
{
    begin();
    IT->flags = 0;
    TASK_TIMER(IT) = 65534;
    run(1);
    CHECK_INT(TASK_TIMER(IT), 65535);
    run(2);
    CHECK_INT(TASK_TIMER(IT), 65535);
}

TEST(the_world_tests_it_only_with_a_player_by_its_foot)
{
    begin();
    IT->flags = WORLD_TESTED;
    run(1);
    CHECK_INT(IT->flags, WORLD_TESTED);
    testing = FALSE;
    run(1);
    CHECK_INT(IT->flags, 0);
}

TEST(it_bursts_only_by_an_attack_on_land)
{
    int lack;

    for (lack = 0; lack <= 6; lack++) {
        begin();
        switch (lack) {
        case 1:
            IT->collision->flags = 0;
            break;
        case 2:
            IT->flags = 0;
            break;
        case 3:
            hero.flags = 0;
            break;
        case 4:
            other_work.flags = 0;
            break;
        case 5:
            event = TRUE;
            break;
        case 6:
            comp = TRUE;
            break;
        }
        run(1);
        CHECK_INT(IT->mode, lack ? STATUE_STANDING : STATUE_BURSTING);
        CHECK_INT(bursts, !lack);
        CHECK_INT(strong_shakes, !lack);
        CHECK_INT(overrides, !lack);
    }
}

TEST(a_burst_poses_the_camera_and_pushes_player_0)
{
    int turned;

    for (turned = 0; turned < 2; turned++) {
        begin();
        IT->ang.y = turned ? 0x4000 : 0;
        IT->tick = 7;
        IT->timer = 40;
        run(1);
        CHECK_INT(IT->timer, 1);
        CHECK_INT(IT->tick, 0);
        CHECK_FLOAT(BURST->floor, -150.0F);
        CHECK_INT(camera_pose_taken, FALSE);
        if (turned) {
            CHECK_AT(camera_pose_pos, 197.0F, 27.0F, 79.0F);
            CHECK_AT(pushed, 1.0F, 2.0F, 0.0F);
        } else {
            CHECK_AT(camera_pose_pos, 321.0F, 27.0F, 397.0F);
            CHECK_AT(pushed, 0.0F, 2.0F, 1.0F);
        }
        /* from the target, 246 and 111.5 off across the ground and 113 up */
        CHECK_NEAR((Float)(Uint16)camera_pose_ang.y,
                   (atan2f(246.0F, 111.5F) * 10430.378F) +
                       (turned ? 16384.0F : 0.0F),
                   4.0F);
        CHECK_NEAR((Float)camera_pose_ang.x,
                   atan2f(113.0F, 270.0875F) * 10430.378F, 4.0F);
        CHECK_INT(camera_pose_ang.z, 0);
    }
}

TEST(its_pieces_start_outward)
{
    burst();
    CHECK_FLOAT(PIECE(155)->pos.point.x, 155.0F);
    CHECK_FLOAT(PIECE(155)->pos.point.y, 31.0F);
    CHECK_FLOAT(PIECE(155)->pos.point.z, -15.5F);
    CHECK_NEAR(PIECE(155)->speed.vector.x, 1.3F, 1e-4F);
    CHECK_NEAR(PIECE(155)->speed.vector.y, 0.26F, 1e-4F);
    CHECK_NEAR(PIECE(155)->speed.vector.z, -0.13F, 1e-4F);
    CHECK_INT(PIECE(155)->spin_y.whole, 0);
    CHECK_INT(PIECE(155)->ang_y, 0);
    CHECK_INT(PIECE(155)->ang_z, 0);
    begin();
    rolls[0] = 0.0F; /* piece 0's, each its own way off */
    rolls[1] = 0.25F;
    rolls[2] = 0.75F;
    rolls[3] = 0.75F;
    rolls[4] = 0.25F;
    run(1);
    CHECK_NEAR(PIECE(0)->speed.vector.x, -0.6F, 1e-4F);
    CHECK_NEAR(PIECE(0)->speed.vector.y, 0.26F - 0.3F, 1e-4F);
    CHECK_NEAR(PIECE(0)->speed.vector.z, -0.13F + 0.3F, 1e-4F);
    CHECK_INT(PIECE(0)->spin_y.whole, 1001);
    CHECK_INT(PIECE(0)->spin_z.whole, -1001);
    CHECK_NEAR(PIECE(1)->speed.vector.x, 1.3F / 155.0F, 1e-4F);
}

/* ---- the pieces ---------------------------------------------------------- */

TEST(a_burst_lets_its_pieces_go_in_order)
{
    int i;

    burst();
    BURST->floor = -1000.0F;
    IT->ang.y = 0x4000;
    run(1); /* 5 of them, at a thirtieth */
    CHECK_FLOAT(PIECE(5)->pos.point.y, 31.0F);
    CHECK(PIECE(4)->pos.point.y > 31.0F);
    for (i = 0; i < 7; i++) {
        CHECK_INT(!!(IT_SHAPE(i)->flags & SHAPE_OFF), i != 1);
    }
    CHECK_NEAR(IT_SHAPE(1)->radius, 61.0F / 30.0F, 1e-3F);
    CHECK_INT(dusts, 1);
    CHECK_FLOAT(dust_scale, 40.0F);
    CHECK_AT(dust_pos, 100.0F - 15.5F, 231.0F, 300.0F - 5.0F);
    CHECK_AT(dust_speed, 0.0F, 0.2F, 0.0F);
    run(14);
    CHECK_NEAR(IT_SHAPE(1)->radius, 30.5F, 1e-3F);
    CHECK_FLOAT(PIECE(84)->pos.point.y, 31.0F);
    CHECK(PIECE(83)->pos.point.y > 31.0F);
    run(14);
    CHECK_INT(dusts, 29);
    CHECK_FLOAT(PIECE(167)->pos.point.y, 31.0F);
    run(1);
    CHECK_INT(dusts, 29);
    CHECK(PIECE(167)->pos.point.y > 31.0F);
    CHECK_FLOAT(IT_SHAPE(1)->radius, 61.0F);
    CHECK_INT(world_removes, 30);
}

/* one piece, moving, all let go */
static void one_piece(Float vx, Float vy, Float vz)
{
    burst();
    IT->timer = 30;
    BURST->count = 1;
    BURST->floor = -10.0F;
    PIECE(0)->pos.point.x = 1.0F;
    PIECE(0)->pos.point.y = -8.0F;
    PIECE(0)->pos.point.z = 3.0F;
    PIECE(0)->speed.vector.x = vx;
    PIECE(0)->speed.vector.y = vy;
    PIECE(0)->speed.vector.z = vz;
    PIECE(0)->spin_y.whole = 1000;
    PIECE(0)->spin_z.whole = -1000;
}

TEST(a_piece_flies_and_slows)
{
    one_piece(1.0F, 2.0F, -3.0F);
    run(1);
    CHECK_FLOAT(PIECE(0)->pos.point.x, 2.0F);
    CHECK_FLOAT(PIECE(0)->pos.point.y, -6.0F);
    CHECK_FLOAT(PIECE(0)->pos.point.z, 0.0F);
    CHECK_NEAR(PIECE(0)->speed.vector.x, 0.98F, 1e-5F);
    CHECK_NEAR(PIECE(0)->speed.vector.y, 1.8326F, 1e-5F);
    CHECK_NEAR(PIECE(0)->speed.vector.z, -2.94F, 1e-5F);
    CHECK_INT(PIECE(0)->ang_y, 1000);
    CHECK_INT(PIECE(0)->ang_z, -1000);
    CHECK_INT(PIECE(0)->spin_y.half[0], 980);
    CHECK_INT(PIECE(0)->spin_z.half[0], -980);
    CHECK_INT(shakes, 0);
    CHECK_INT(slams, 0);
}

TEST(a_fast_piece_bounces)
{
    one_piece(3.0F, -4.0F, 0.0F);
    roll = 0;
    rolls[0] = 0.75F;
    rolls[1] = 0.25F;
    run(1);
    CHECK_FLOAT(PIECE(0)->pos.point.x, 4.0F);
    CHECK_FLOAT(PIECE(0)->pos.point.y, -10.0F);
    CHECK_NEAR(PIECE(0)->speed.vector.x, (0.45F + 0.65F) * 0.98F, 1e-3F);
    CHECK_NEAR(PIECE(0)->speed.vector.y, (0.6F - 0.13F) * 0.98F, 1e-4F);
    CHECK_NEAR(PIECE(0)->speed.vector.z, -0.65F * 0.98F, 1e-3F);
    CHECK_INT(PIECE(0)->ang_y, 150);
    CHECK_INT(PIECE(0)->ang_z, -150);
    CHECK_INT(PIECE(0)->spin_y.half[0], 147);
    CHECK_INT(shakes, 1);
    CHECK_INT(slams, 1);
    CHECK_INT(dusts, 1);
    CHECK_NEAR(dust_scale, 10.0F, 1e-4F);
    CHECK_AT(dust_pos, 104.0F, 190.0F, 303.0F);
}

TEST(a_slow_piece_stops_where_it_lands)
{
    one_piece(0.0F, -2.0F, 0.0F);
    BURST->floor = -9.5F;
    run(1);
    CHECK_FLOAT(PIECE(0)->pos.point.y, -9.5F);
    CHECK_FLOAT(PIECE(0)->speed.vector.x, 0.0F);
    CHECK_NEAR(PIECE(0)->speed.vector.y, -0.1274F, 1e-5F);
    CHECK_INT(PIECE(0)->spin_y.half[0], 147);
    CHECK_INT(shakes, 0);
    CHECK_INT(dusts, 0);
    one_piece(0.0F, -2.0F, 0.0F); /* right at the floor, it hasn't landed */
    run(1);
    CHECK_NEAR(PIECE(0)->speed.vector.y, -2.0874F, 1e-4F);
}

TEST(every_21st_hard_bounce_slams)
{
    int count;

    for (count = 20; count <= 22; count++) {
        int i;

        one_piece(0.0F, -4.0F, 0.0F);
        BURST->count = count;
        for (i = 1; i < count; i++) {
            *PIECE(i) = *PIECE(0);
        }
        run(1);
        CHECK_INT(shakes, count);
        CHECK_INT(slams, count == 22 ? 2 : 1);
        CHECK_INT(IT->tick, count == 22 ? 1 : count % 21);
    }
}

TEST(a_burst_draws_each_piece)
{
    one_piece(0.0F, 0.0F, 0.0F);
    PIECE(0)->ang_y = 0x4000;
    IT->ang.y = 0x4000;
    draws = trees = 0;
    TASK->draw(TASK);
    CHECK_INT(draws, 1);
    CHECK_INT(trees, 0);
    CHECK_AT(drawn_at, 103.0F, 192.0F, 299.0F);
    CHECK_AT(drawn_side, 102.0F, 192.0F, 299.0F);
    PIECE(0)->ang_y = 0;
    PIECE(0)->ang_z = 0x4000;
    draws = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_side, 103.0F, 193.0F, 299.0F);
    burst();
    draws = 0;
    TASK->draw(TASK);
    CHECK_INT(draws, 168);
    CHECK_PTR(first_model, &models[0]);
    CHECK_PTR(last_model, &models[167]);
}

/* ---- the burst's end ----------------------------------------------------- */

TEST(a_burst_ends_after_150_steps)
{
    static const NJS_POINT3 to[4] = {{0.0F, 0.0F, 0.0F},
                                     {1.0F, 0.0F, 0.0F},
                                     {0.0F, 2.0F, 0.0F},
                                     {0.0F, 0.0F, 3.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        burst();
        IT->scl.x = to[i].x;
        IT->scl.y = to[i].y;
        IT->scl.z = to[i].z;
        camera_pose_taken = TRUE;
        run(150);
        CHECK_INT(IT->mode, STATUE_BURSTING);
        CHECK_INT(restores, 0);
        run(1);
        CHECK_INT(IT->mode, STATUE_BURST);
        CHECK_INT(IT->timer, 1);
        CHECK_INT(restores, 1);
        CHECK_INT(camera_pose_taken, FALSE);
        CHECK(IT_SHAPE(1)->flags & SHAPE_OFF);
        CHECK_INT(moves, i > 0);
        if (i > 0) {
            CHECK_AT(moved_to, to[i].x, to[i].y, to[i].z);
        }
        draws = trees = 0;
        world_removes = 0;
        run(1);
        CHECK_INT(IT->mode, 3);
        CHECK_INT(world_removes, 1);
        run(5);
        CHECK_INT(IT->mode, 3);
        CHECK_INT(world_removes, 1);
        CHECK_INT(draws + trees, 0);
    }
}

/* ---- the shards ---------------------------------------------------------- */

static void (*const shard_steps[6])(struct task *task) = {
    statue_shard_1_step, statue_shard_2_step, statue_shard_3_step,
    statue_shard_4_step, statue_shard_5_step, statue_shard_6_step,
};

static void place_shard(int i)
{
    place(shard_steps[i]);
    shard_model.r = 10.0F;
    shard_model.center.x = 3.0F;
    shard_model.center.y = 0.0F;
    shard_model.center.z = -4.0F;
    statue_shard_objects[i]->model = &shard_model;
    IT->scl.x = 1.0F;
}

TEST(a_shard_shows_as_a_burst_ends)
{
    static struct task_work leader;
    int i, mode;

    for (i = 0; i < 6; i++) {
        place_shard(i);
        run(1);
        CHECK_FLOAT(asked_range, 360010.0F);
        CHECK_INT(trees, 0);
        run(1); /* with no statue */
        CHECK_INT(trees, 0);
        burst_statue_leader = &leader;
        for (mode = 0; mode < 4; mode++) {
            leader.mode = (Sint8)mode;
            trees = 0;
            run(1);
            CHECK_INT(trees, mode == 2);
        }
        CHECK_PTR(last_tree, statue_shard_objects[i]);
        CHECK_FLOAT(view_radius, 31.0F);
        CHECK_INT(prints, 0);
    }
}

TEST(a_shard_draws_scaled_and_turned)
{
    place_shard(0);
    editing = TRUE;
    IT->ang.y = 0x4000;
    IT->ang.x = 0x4000;
    run(2);
    CHECK_INT(trees, 1);
    CHECK_INT(prints, 1);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 100.0F, 202.0F, 300.0F); /* y first, then x */
    IT->ang.x = IT->ang.y = 0;
    IT->ang.z = 0x4000;
    TASK->draw(TASK);
    CHECK_AT(drawn_side, 100.0F, 202.0F, 300.0F);
    seen = FALSE;
    TASK->draw(TASK);
    CHECK_INT(trees, 2);
    seen = TRUE;
    leaving = TRUE;
    TASK->draw(TASK);
    run(1);
    CHECK_INT(trees, 2);
    CHECK_INT(prints, 1);
    place_shard(0);
    leaving = TRUE;
    run(1);
    CHECK(TASK->draw == NULL);
}

/* ---- the sphere ---------------------------------------------------------- */

TEST(the_sphere_is_solid_as_a_burst_ends)
{
    static struct task_work leader;
    int mode;

    place(statue_collision_step);
    IT->scl.x = 5.0F;
    IT->scl.y = 6.0F;
    IT->scl.z = 7.0F;
    leaving = TRUE;
    run(1);
    CHECK_FLOAT(asked_range, 62510.0F);
    CHECK_PTR(IT->collision, NULL);
    leaving = FALSE;
    run(1);
    CHECK_FLOAT(IT_SHAPE(0)->radius, 5.0F);
    CHECK_FLOAT(IT_SHAPE(0)->size_y, 6.0F);
    CHECK_FLOAT(IT_SHAPE(0)->size_z, 7.0F);
    CHECK_INT(radii, 1);
    run(1);
    CHECK_INT(registered, 0);
    burst_statue_leader = &leader;
    for (mode = 0; mode < 4; mode++) {
        leader.mode = (Sint8)mode;
        registered = 0;
        run(1);
        CHECK_INT(registered, mode == 2);
    }
    leader.mode = 2;
    registered = 0;
    leaving = TRUE;
    run(1);
    CHECK_INT(registered, 0);
}

TEST(the_editor_draws_the_sphere)
{
    place(statue_collision_step);
    editing = TRUE;
    IT->scl.x = 5.0F;
    run(1);
    CHECK_PTR(IT->collision, NULL);
    CHECK_INT(spheres, 0);
    run(1);
    CHECK_INT(spheres, 1);
    CHECK_INT(prints, 1);
    CHECK_INT(registered, 0);
}
