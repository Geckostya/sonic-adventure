/* modules/al_main/physics.c: the surfaces around a Chao, its speed and its
 * way to its target. each object of the world gives the surfaces its test
 * sets */
#include "check.h"

#include <math.h>

#include "al_main/physics.c"

#include "pet.h"

#define OBJECTS 5

Sint16 world_count;
struct world_object world_objects[WORLD_OBJECTS];
struct task_work *camera_work;
static struct sides_query given[OBJECTS];
static NJS_OBJECT things[OBJECTS];
static NJS_MODEL thing_model;
static int asked; /* a bit for each object asked for its sides */
static int stage;
static int shadows;
static Float shadow_y, shadow_size, shadow_alpha, material;

void world_list_near(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(radius, 1.0F);
}

Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    int i = object - things, side;
    Bool any = FALSE;

    asked |= 1 << i;
    for (side = 0; side < SIDES; side++) {
        query->sides[side] = given[i].sides[side];
        any |= query->sides[side].found;
    }
    return any;
}

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    return fabsf(((p->x - pl->px) * pl->vx) + ((p->y - pl->py) * pl->vy) +
                 ((p->z - pl->pz) * pl->vz));
}

Angle angle_distance(Angle from, Angle to)
{
    int way = (Sint16)(to - from);

    return way < 0 ? -way : way;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return way > step ? from + step : way < -step ? from - step : to;
}

Uint16 stage_get_stage_act(void)
{
    return stage << 8 | 1;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material = alpha;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    NJS_MATRIX m;

    CHECK_PTR(object, shadow_object);
    njGetMatrix(&m);
    shadows++;
    shadow_y = m[13];
    shadow_size = m[0];
    shadow_alpha = material;
}

static void put(int i, int side, Float level, Float x, Float y, Float z)
{
    struct surface *surface = &given[i].sides[side];

    surface->found = TRUE;
    surface->level = level;
    place(&surface->normal, x, y, z);
}

static void begin(void)
{
    int i;

    pet_begin();
    memset(given, 0, sizeof given);
    memset(things, 0, sizeof things);
    memset(&pet.terrain, 0, sizeof pet.terrain);
    memset(&pet.speed, 0, sizeof pet.speed);
    memset(&pet.accel, 0, sizeof pet.accel);
    thing_model.r = 10.0F;
    for (i = 0; i < OBJECTS; i++) {
        things[i].model = &thing_model;
        world_objects[i].object = &things[i];
        world_objects[i].flags = 0x100 << i;
        world_objects[i].owner = NULL;
    }
    world_count = OBJECTS;
    asked = shadows = 0;
    frame_step = 1;
    PET->flags = 0;
    pet.flags = 0x80;
    alife_terrain_init(PET, &pet);
    pet.terrain.wall_turn = 0x100;
}

#define QUERY (pet.terrain.query)

static int find(Float x, Float y, Float z)
{
    place(&QUERY.pos, x, y, z);
    return alife_find_sides(&pet.terrain);
}

TEST(with_nothing_around_each_side_is_far)
{
    begin();
    pet.terrain.flags = 0xffff;
    CHECK_INT(find(0.0F, 0.0F, 0.0F), 0);
    CHECK_FLOAT(QUERY.sides[SIDE_BELOW].level, -GROUND_FAR);
    CHECK_FLOAT(QUERY.sides[SIDE_MINUS_X].level, -GROUND_FAR);
    CHECK_FLOAT(QUERY.sides[SIDE_PLUS_Z].level, GROUND_FAR);
    CHECK_FLOAT(QUERY.sides[SIDE_ABOVE].level, GROUND_FAR);
    CHECK_INT(pet.terrain.flags &
                  (TERRAIN_DEEP | TERRAIN_WALL | TERRAIN_FACING_WALL |
                   TERRAIN_FLOOR | TERRAIN_CEILING | TERRAIN_WATER_ABOVE |
                   TERRAIN_WATER_BELOW | 0x2300),
              0);
}

TEST(each_side_takes_the_nearest)
{
    int side, round;

    /* the nearest listed last, and first */
    for (round = 0; round < 2; round++) {
        for (side = 0; side < SIDES; side++) {
            Bool minus = side == SIDE_MINUS_X || side == SIDE_MINUS_Z ||
                         side == SIDE_BELOW;
            Float sign = minus ? -1.0F : 1.0F;

            begin();
            put(0, side, 5.0F + sign * (round ? 2.0F : 9.0F), 0, 1.0F, 0);
            put(2, side, 5.0F + sign * (round ? 9.0F : 2.0F), 0, 1.0F, 0);
            /* the last that has any surface gives the flags */
            CHECK_INT(find(5.0F, 5.0F, 5.0F), 0x400);
            CHECK_INT(QUERY.sides[side].found, TRUE);
            CHECK_FLOAT(QUERY.sides[side].level, 5.0F + sign * 2.0F);
        }
    }
}

TEST(an_owned_thing_counts_within_its_reach)
{
    begin();
    world_objects[1].owner = SELF;
    things[1].scl[0] = 0.5F;
    things[1].scl[1] = 2.0F;
    things[1].scl[2] = 1.0F;
    things[1].pos[0] = 20.0F;
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(asked, 0x1f);
    asked = 0;
    things[1].pos[0] = 20.1F;
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(asked, 0x1d);
    asked = 0;
    things[1].scl[2] = 3.0F;
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(asked, 0x1f);
}

TEST(water_is_deep_even_under_a_nearer_floor)
{
    begin();
    world_objects[0].flags |= WORLD_WATER;
    put(0, SIDE_BELOW, -4.0F, 0, 1.0F, 0);
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(pet.terrain.flags, TERRAIN_WATER_BELOW | TERRAIN_DEEP);
    put(1, SIDE_BELOW, -3.0F, 0, 1.0F, 0);
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(pet.terrain.flags, TERRAIN_DEEP);
    CHECK_FLOAT(QUERY.sides[SIDE_BELOW].level, -3.0F);
}

TEST(water_above_counts_within_five)
{
    begin();
    world_objects[0].flags |= WORLD_WATER;
    put(0, SIDE_ABOVE, 5.0F, 0, 1.0F, 0);
    put(0, SIDE_PLUS_X, 1.0F, -1.0F, 0, 0); /* its walls don't */
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(pet.terrain.flags, 0);
    CHECK_FLOAT(QUERY.sides[SIDE_ABOVE].level, 5.0F);
    CHECK_INT(QUERY.sides[SIDE_PLUS_X].found, FALSE);
    given[0].sides[SIDE_ABOVE].level = 4.9F;
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(pet.terrain.flags, TERRAIN_WATER_ABOVE | TERRAIN_DEEP);
    put(1, SIDE_ABOVE, 3.0F, 0, -1.0F, 0);
    find(0.0F, 0.0F, 0.0F);
    CHECK_INT(pet.terrain.flags, TERRAIN_DEEP);
}

static void collide(void)
{
    alife_collide_terrain(PET, &pet);
}

/* the Chao starts at 1, 2, 3 and looks from 7 */
TEST(the_floor_lifts_it_and_bounces_a_fall)
{
    begin();
    put(0, SIDE_BELOW, 4.0F, 0, 1.0F, 0);
    pet.speed.y = -1.0F;
    collide();
    CHECK_NEAR(PET->pos.y, 3.2F, 1e-5F);
    CHECK_NEAR(pet.speed.y, 0.4F, 1e-6F);
    CHECK_INT(PET->flags & CHAO_ON_GROUND, CHAO_ON_GROUND);
    CHECK_INT(pet.terrain.flags, TERRAIN_FLOOR);
    CHECK_INT(pet.flags & 0x80, 0);
    CHECK_FLOAT(pet.speed.x, 0.0F);
    pet.speed.y = 0.009F;
    collide();
    CHECK_FLOAT(pet.speed.y, 0.0F);
    pet.speed.y = 0.02F;
    collide();
    CHECK_FLOAT(pet.speed.y, 0.02F);
    PET->pos.y = 4.0F; /* on it, it isn't held */
    collide();
    CHECK_INT(PET->flags & CHAO_ON_GROUND, 0);
}

TEST(a_slope_pulls_it_down_once_a_walk)
{
    Float y = 0.8F, x = 0.6F;

    begin();
    put(0, SIDE_BELOW, 4.0F, x, y, 0);
    collide();
    /* down the slope, which faces +x: 0.05 * 0.6 * 20 along it */
    CHECK_NEAR(pet.speed.x, 0.6F * 0.8F, 1e-5F);
    CHECK_NEAR(pet.speed.y, -0.6F * 0.6F, 1e-5F);
    CHECK_NEAR(pet.speed.z, 0.0F, 1e-6F);
    pet.speed.x = 0.0F;
    PET->pos.y = 2.0F;
    collide(); /* until it walks again */
    CHECK_FLOAT(pet.speed.x, 0.0F);
    begin();
    put(0, SIDE_BELOW, 4.0F, 0.19F, 0.982F, 0);
    collide();
    CHECK_FLOAT(pet.speed.x, 0.0F);
}

TEST(a_slope_under_water_doesn_t_pull)
{
    begin();
    world_objects[1].flags |= WORLD_WATER;
    PET->pos.y = -10.0F;
    put(0, SIDE_BELOW, -8.0F, 0.6F, 0.8F, 0);
    put(1, SIDE_ABOVE, -1.0F, 0, 1.0F, 0);
    collide();
    CHECK_FLOAT(pet.terrain.water_level, -1.0F);
    CHECK_FLOAT(pet.speed.x, 0.0F);
    CHECK_INT(pet.terrain.flags, TERRAIN_FLOOR | TERRAIN_DEEP);
}

TEST(water_lies_no_higher_than_the_sea)
{
    begin();
    world_objects[1].flags |= WORLD_WATER;
    put(1, SIDE_ABOVE, 9.0F, 0, 1.0F, 0);
    collide();
    CHECK_FLOAT(pet.terrain.water_level, 0.0F);
    CHECK_INT(QUERY.sides[SIDE_ABOVE].found, FALSE);
    given[1].sides[SIDE_ABOVE].level = -3.0F;
    put(1, SIDE_BELOW, -4.0F, 0, 1.0F, 0);
    collide();
    CHECK_FLOAT(pet.terrain.water_level, -3.0F);
    world_count = 0;
    collide();
    CHECK_FLOAT(pet.terrain.water_level, -GROUND_FAR);
}

TEST(a_ceiling_stops_it)
{
    begin();
    put(0, SIDE_ABOVE, 20.0F, 0, -1.0F, 0); /* its head is at 22 */
    pet.speed.y = 1.0F;
    collide();
    CHECK_FLOAT(pet.speed.y, 0.0F);
    CHECK_NEAR(PET->pos.y, 1.8F, 1e-5F);
    CHECK_INT(pet.terrain.flags, TERRAIN_CEILING);
}

/* a surface over the point it looks from, but less than 8 over it once its
 * head has pushed it down, becomes the floor */
TEST(a_step_just_over_it_is_its_floor)
{
    begin();
    put(0, SIDE_BELOW, 1.0F, 0, 1.0F, 0);
    put(1, SIDE_ABOVE, 8.5F, 0, 1.0F, 0);
    collide();
    CHECK_INT(pet.terrain.flags & TERRAIN_FLOOR, TERRAIN_FLOOR);
    CHECK_NEAR(PET->pos.y, 0.65F + (8.5F - 0.65F) * 0.6F, 1e-4F);
    begin();
    put(0, SIDE_BELOW, 1.0F, 0, 1.0F, 0);
    put(1, SIDE_ABOVE, 9.0F, 0, 1.0F, 0);
    collide();
    CHECK_NEAR(PET->pos.y, 0.7F + (1.0F - 0.7F) * 0.6F, 1e-4F);
    begin();
    put(1, SIDE_ABOVE, 8.5F, 0, 1.0F, 0);
    collide(); /* with no floor below, there is none */
    CHECK_INT(pet.terrain.flags & TERRAIN_FLOOR, 0);
}

TEST(nothing_falls_past_fifty_below)
{
    begin();
    PET->pos.y = -50.5F;
    collide();
    CHECK_FLOAT(PET->pos.y, -50.0F);
}

TEST(a_wall_pushes_and_slows_it)
{
    static const Float ways[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    static const int sides[4] = {SIDE_MINUS_X, SIDE_PLUS_X, SIDE_MINUS_Z,
                                 SIDE_PLUS_Z};
    static const Angle toward[4] = {0x8000, 0, 0x4000, 0xc000};
    int i;

    for (i = 0; i < 4; i++) {
        Float x = ways[i][0], z = ways[i][1];

        begin();
        put(0, sides[i], (x != 0 ? 1.0F + x : 3.0F + z), -x, 0, -z);
        pet.speed.x = x;
        pet.speed.z = z;
        PET->ang.y = toward[i];
        collide();
        CHECK_VEC(PET->pos, 1.0F - x * 0.525F, 2.0F, 3.0F - z * 0.525F, 1e-5F);
        CHECK_VEC(pet.speed, x * 0.54F, 0.0F, z * 0.54F, 1e-5F);
        CHECK_INT(pet.terrain.flags, TERRAIN_WALL | TERRAIN_FACING_WALL);
        CHECK_INT((Uint16)PET->ang.y, (Uint16)(toward[i] + 0x100));
        /* away from the wall, it keeps its speed and yaw */
        begin();
        put(0, sides[i], (x != 0 ? 1.0F + x : 3.0F + z), -x, 0, -z);
        pet.speed.x = -x;
        pet.speed.z = -z;
        PET->ang.y = toward[i] + 0x8000;
        collide();
        CHECK_VEC(pet.speed, -x, 0.0F, -z, 1e-5F);
        CHECK_INT(pet.terrain.flags, TERRAIN_WALL);
        CHECK_INT((Uint16)PET->ang.y, (Uint16)(toward[i] + 0x8000));
    }
}

TEST(a_wall_out_of_reach_leaves_it)
{
    begin();
    put(0, SIDE_PLUS_X, 3.5F, -1.0F, 0, 0);
    collide();
    CHECK_INT(pet.terrain.flags, 0);
    CHECK_FLOAT(PET->pos.x, 1.0F);
    /* nor does one that faces neither way */
    begin();
    put(0, SIDE_PLUS_X, 1.5F, -0.5F, 0.866F, 0);
    collide();
    CHECK_INT(pet.terrain.flags, 0);
}

/* a wall seen from behind pulls it through, however far it is, the harder
 * the farther */
TEST(the_back_of_a_wall_pulls_it_from_afar)
{
    begin();
    put(0, SIDE_PLUS_X, 101.0F, 1.0F, 0, 0);
    collide();
    CHECK_NEAR(PET->pos.x, 1.0F + 102.5F * 0.35F, 1e-3F);
}

TEST(a_glancing_wall_turns_it_along)
{
    begin();
    put(0, SIDE_PLUS_X, 2.0F, -1.0F, 0, 0);
    pet.speed.x = pet.speed.z = 1.0F;
    collide();
    CHECK_INT(PET->ang.y, -0x100);
    begin();
    put(0, SIDE_PLUS_X, 2.0F, -1.0F, 0, 0);
    pet.speed.x = 1.0F;
    pet.speed.z = -1.0F;
    collide();
    CHECK_INT(PET->ang.y, 0x100);
}

TEST(its_shadow_falls_on_each_floor)
{
    begin();
    frame_step = 0;
    put(0, SIDE_BELOW, 1.0F, 0, 1.0F, 0); /* 6 under where it looks from */
    put(1, SIDE_BELOW, -3.0F, 0, 1.0F, 0);
    collide();
    CHECK_INT(shadows, 2);
    CHECK_NEAR(shadow_y, -2.99F, 1e-5F);
    CHECK_NEAR(shadow_size, 0.3F / 1.18F, 1e-5F); /* by the nearest */
    CHECK_NEAR(shadow_alpha, -0.4F, 1e-5F); /* by its own height */
    CHECK_FLOAT(material, 0.0F);
    CHECK_POPPED();
    frame_step = 1;
    collide();
    CHECK_INT(shadows, 2);
}

TEST(it_turns_to_its_target)
{
    NJS_POINT3 at = {1.0F, 50.0F, -10.0F};

    begin();
    alife_set_target(PET, &pet, &at);
    PET->ang.y = 0;
    pet.turn_speed = 0x3000;
    CHECK_INT(alife_turn_to_target(PET, &pet), 0x4000); /* yaw 0x4000: -z */
    CHECK_INT(PET->ang.y, 0x3000);
    CHECK_INT(alife_turn_to_target(PET, &pet), 0x1000);
    CHECK_INT((Uint16)PET->ang.y, 0x4000);
    CHECK_INT(alife_turn_to_target(PET, &pet), 0);
    CHECK_NEAR(alife_target_distance2(PET, &pet), 48 * 48 + 13 * 13, 1e-2F);
    CHECK_NEAR(alife_target_distance(PET, &pet), 49.729F, 1e-3F);
}

TEST(it_moves_by_its_speed_and_weight)
{
    begin();
    place(&pet.speed, 1.0F, 2.0F, 3.0F);
    place(&pet.accel, 0.5F, 0.25F, -1.0F);
    alife_apply_speed(PET, &pet);
    CHECK_VEC(pet.speed, 1.5F, 2.2F, 2.0F, 1e-6F);
    CHECK_VEC(PET->pos, 2.5F, 4.2F, 5.0F, 1e-6F);
    CHECK_VEC(pet.accel, 0.0F, 0.0F, 0.0F, 0.0F);
    pet_collision.flags = COLLISION_HIT_BOTTOM;
    pet.accel.y = 5.0F;
    alife_apply_speed(PET, &pet);
    CHECK_NEAR(pet.speed.y, 2.2F, 1e-6F);
    alife_drag(PET, &pet, 0.5F);
    CHECK_VEC(pet.accel, -0.75F, 0.0F, -1.0F, 1e-6F);
}

TEST(small_things)
{
    static struct task_work camera;
    Float point[3] = {1.0F, 2.0F, 3.0F};

    begin();
    camera_work = &camera;
    place(&camera.pos, 3.0F, 5.0F, -3.0F);
    CHECK_FLOAT(alife_camera_distance_squared(point), 4.0F + 9.0F + 36.0F);
    alife_save_pos(PET, &pet);
    alife_set_home(PET, &pet);
    PET->pos.x = 99.0F;
    alife_restore_pos(PET, &pet);
    CHECK_FLOAT(PET->pos.x, 1.0F);
    CHECK_FLOAT(pet.home.z, 3.0F);
    stage = STAGE_ALIFE_SS;
    CHECK_INT(alife_get_garden(), GARDEN_STATION_SQUARE);
    stage = STAGE_ALIFE_EG;
    CHECK_INT(alife_get_garden(), GARDEN_EGG_CARRIER);
    stage = STAGE_ALIFE_MR;
    CHECK_INT(alife_get_garden(), GARDEN_MYSTIC_RUINS);
    stage = STAGE_ALIFE_SS - 1;
    CHECK_INT(alife_get_garden(), -1);
}
