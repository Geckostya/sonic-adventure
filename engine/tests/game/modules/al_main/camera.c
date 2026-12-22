/* modules/al_main/camera.c: the camera that follows player 0 in a garden */
#include "check.h"

#include "al_main/camera.c"

#include "src/object/objects.h"

Sint32 alife_garden;
static struct camera_state state;
struct camera_state *const camera_state = &state;
PDS_PERIPHERAL pad_records[8];
static struct collision_work collision, tree;
static struct collision_shape tree_shape;
static struct unit tree_unit;
static Angle perspective;
static struct sides_query found[4]; /* what each world object's test finds */
static Bool finds[4];
static int lists;

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    return fabsf((p->x - pl->px) * pl->vx + (p->y - pl->py) * pl->vy +
                 (p->z - pl->pz) * pl->vz);
}

void njFogDisable(void)
{
}

void camera_set_perspective(Angle ang)
{
    perspective = ang;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return way > step ? from + step : way < -step ? from - step : to;
}

void world_list_near(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(radius, 1.0F);
    lists++;
}

Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    int i;

    for (i = 0; world_objects[i].object != object; i++) {
        ;
    }
    if (finds[i]) {
        memcpy(query->sides, found[i].sides, sizeof query->sides);
    }
    return finds[i];
}

/* the player at the origin, heading along x, eyes 10 up. the camera is at
 * its height and rest, 40 behind, with its aim where the player's stays */
static void begin(void)
{
    int i;

    world_begin();
    memset(&state, 0, sizeof state);
    memset(pad_records, 0, sizeof pad_records);
    memset(&collision, 0, sizeof collision);
    memset(found, 0, sizeof found);
    memset(finds, 0, sizeof finds);
    memset(world_objects, 0, 4 * sizeof *world_objects);
    PLAYER(0)->collision = &collision;
    place(&PLAYER(0)->pos, 0.0F, 0.0F, 0.0F);
    PLAYER(0)->ang.y = 0;
    memset(&their_records[0], 0, sizeof their_records[0]);
    camera_player = &their_records[0];
    camera_eye_height = 10.0F;
    place(&garden_camera_pos, -35.0F, 8.0F, 0.0F);
    place(&garden_camera_aim, 5.0F, 7.0F, 0.0F);
    garden_camera_last_aim = garden_camera_aim;
    place(&garden_camera_speed, 0.0F, 0.0F, 0.0F);
    place(&garden_camera_accel, 0.0F, 0.0F, 0.0F);
    place(&garden_camera_fixed_pos, 100.0F, 200.0F, 300.0F);
    place(&garden_camera_fixed_target, 400.0F, 500.0F, 600.0F);
    garden_camera_fixed = garden_camera_still = FALSE;
    garden_camera_fixed_angle = 0;
    garden_camera_zoom = 0;
    garden_camera_trail = 40.0F;
    state.pos = garden_camera_pos;
    state.target = garden_camera_aim;
    alife_garden = GARDEN_MYSTIC_RUINS;
    world_count = 0;
    for (i = 0; i < 6; i++) {
        camera_sides.sides[i].found = FALSE;
    }
}

/* the player at a tree, with the stick pushed and a button held */
static void at_tree(void)
{
    unit_init(&tree_unit);
    tree_unit.body.work.id = CARRY_KIND_SHAKE;
    tree.owner = &tree_unit.task;
    collision.hit = &tree;
    pad_records[0].x1 = 1;
    pad_records[0].on = PDD_DGT_TB;
}

TEST(it_looks_up_at_a_tree_being_shaken)
{
    begin();
    CHECK(!camera_looks_up());
    at_tree();
    CHECK(camera_looks_up());
    pad_records[0].on = PDD_DGT_TX;
    CHECK(camera_looks_up());
    pad_records[0].on = PDD_DGT_TY;
    pad_records[0].x1 = -1;
    CHECK(camera_looks_up());
    pad_records[0].x1 = 0;
    CHECK(!camera_looks_up());
    pad_records[0].y1 = 1;
    CHECK(camera_looks_up());
    pad_records[0].y1 = -1;
    CHECK(camera_looks_up());
    pad_records[0].on = PDD_DGT_TA;
    CHECK(!camera_looks_up());
    pad_records[0].on = PDD_DGT_TB;
    tree_unit.body.work.id = CARRY_KIND_SMALL;
    CHECK(!camera_looks_up());
}

TEST(it_aims_ahead_farther_at_speed)
{
    begin();
    camera_look();
    CHECK_VEC(garden_camera_aim, 5.015F, 7.0F, 0.0F, 1e-5F);
    place(&their_records[0].speed, 0.0F, 3.0F, 4.0F);
    PLAYER(0)->ang.y = 0x4000;
    camera_look();
    CHECK_VEC(garden_camera_aim, 0.0F, 7.0F, 5.0F + 1.515F, 1e-4F);
    at_tree();
    camera_look();
    CHECK_FLOAT(garden_camera_aim.y, 16.0F);
}

TEST(its_target_eases_toward_the_aim)
{
    begin();
    place(&state.target, 105.015F, -93.0F, -100.0F);
    camera_look();
    CHECK_VEC(state.target, 105.015F - 1.5F, -93.0F + 3.5F, -98.5F, 1e-3F);
    place(&state.target, 5.0F, 107.0F, 0.0F);
    camera_look();
    CHECK_NEAR(state.target.y, 94.0F, 1e-4F);
    garden_camera_still = TRUE;
    camera_look();
    CHECK_NEAR(state.target.y, 94.0F, 1e-4F);
    begin();
    garden_camera_fixed_angle = 0x8000;
    state.target = garden_camera_fixed_target;
    state.target.y -= 100.0F;
    camera_look();
    CHECK_VEC(state.target, 400.0F, 403.5F, 600.0F, 1e-2F);
    garden_camera_fixed_angle = 0x4000; /* half way */
    place(&state.target, 202.5075F, 253.5F, 300.0F);
    camera_look();
    CHECK_VEC(state.target, 202.5075F, 253.5F, 300.0F, 1e-2F);
}

TEST(l_and_r_swing_it_round_the_aim)
{
    begin();
    camera_swing();
    CHECK_VEC(garden_camera_pos, -35.0F, 8.0F, 0.0F, 0.0F);
    garden_camera_trail = 97.5F / 90.0F - 15.0F; /* a quarter turn */
    pad_records[0].on = PDD_DGT_TL;
    camera_swing();
    CHECK_VEC(garden_camera_pos, 5.0F, 8.0F, -40.0F, 0.05F);
    pad_records[0].on = PDD_DGT_TR;
    camera_swing();
    CHECK_VEC(garden_camera_pos, -35.0F, 8.0F, 0.0F, 0.05F);
    camera_swing();
    CHECK_VEC(garden_camera_pos, 5.0F, 8.0F, 40.0F, 0.05F);
    CHECK_POPPED();
}

/* the push from a camera behind the aim by trail, moving at 1, 1, 1 */
static void trail(Float behind)
{
    begin();
    garden_camera_pos.x = 5.0F - behind;
    place(&garden_camera_speed, 1.0F, 1.0F, 1.0F);
    camera_trail_aim();
    CHECK_FLOAT(garden_camera_trail, behind);
}

TEST(it_is_drawn_in_or_backs_off)
{
    trail(40.0F);
    CHECK_VEC(garden_camera_accel, -0.3F, -0.4F, -0.3F, 1e-6F);
    trail(30.0F);
    CHECK_VEC(garden_camera_accel, -0.3F, -0.4F, -0.3F, 1e-6F);
    trail(50.0F);
    CHECK_VEC(garden_camera_accel, 0.12F - 0.145F, -0.2F, -0.145F, 1e-6F);
    trail(55.0F);
    CHECK_VEC(garden_camera_accel, 0.37F - 0.145F, -0.2F, -0.145F, 1e-6F);
    CHECK_FLOAT(garden_camera_pos.x, -50.0F);
    trail(200.0F);
    CHECK_FLOAT(garden_camera_pos.x, -145.0F);
    trail(25.0F);
    CHECK_VEC(garden_camera_accel, -0.01F - 0.2F, -0.15F, -0.2F, 1e-6F);
    CHECK_FLOAT(state.pos.x, -35.0F);
    trail(10.0F);
    CHECK_FLOAT(state.pos.x, -18.0F);
    CHECK_FLOAT(garden_camera_pos.x, -5.0F);
    trail(0.0F); /* right over the aim, it backs off along x */
    CHECK_NEAR(garden_camera_accel.x, -0.21F, 1e-6F);
    CHECK_FLOAT(state.pos.x, -18.0F);
}

TEST(it_rises_to_its_height)
{
    begin();
    state.pos.y = 0.0F;
    garden_camera_zoom = 2;
    camera_trail_aim();
    CHECK_NEAR(garden_camera_accel.y, (7.0F + 2.4F + 1.0F) * 0.03F, 1e-6F);
    begin();
    state.pos.y = 58.0F;
    camera_trail_aim();
    CHECK_NEAR(garden_camera_accel.y, -1.0F, 1e-6F);
    begin();
    at_tree();
    state.pos.y = 5.0F;
    camera_trail_aim();
    CHECK_NEAR(garden_camera_accel.y, -10.0F * 0.02F, 1e-6F);
}

TEST(it_follows_the_aim_s_move)
{
    begin();
    place(&garden_camera_last_aim, 3.0F, 1.0F, -4.0F);
    camera_trail_aim();
    CHECK_VEC(garden_camera_accel, 0.2F, 0.0F, 0.4F, 1e-6F);
    CHECK_VEC(garden_camera_last_aim, 5.0F, 7.0F, 0.0F, 0.0F);
}

static NJS_OBJECT objects[4];

static void add(int i, Uint32 flags)
{
    world_objects[i].object = &objects[i];
    world_objects[i].flags = flags;
    world_objects[i].owner = NULL;
    finds[i] = TRUE;
    world_count = i + 1;
}

static void side(int i, int which, Float level, Float nx, Float ny, Float nz)
{
    found[i].sides[which].found = TRUE;
    found[i].sides[which].level = level;
    place(&found[i].sides[which].normal, nx, ny, nz);
}

TEST(the_nearest_surface_wins_on_each_side)
{
    static const Float near[6] = {1, 2, 3, 4, 5, 6};
    struct sides_query result;
    int i, pass, which;

    for (pass = 0; pass < 2; pass++) {
        begin();
        for (i = 0; i < 2; i++) {
            add(i, 0);
            for (which = 0; which < 6; which++) {
                Bool minus = which == SIDE_MINUS_X || which == SIDE_BELOW ||
                             which == SIDE_MINUS_Z;
                Float way = near[which] + (i == pass ? 0.0F : 10.0F);

                side(i, which, minus ? 50.0F - way : 50.0F + way, 0, 0, 0);
            }
        }
        place(&result.pos, 50.0F, 50.0F, 50.0F);
        camera_find_sides(&result);
        CHECK_FLOAT(result.sides[SIDE_MINUS_X].level, 50 - near[SIDE_MINUS_X]);
        CHECK_FLOAT(result.sides[SIDE_PLUS_X].level, 50 + near[SIDE_PLUS_X]);
        CHECK_FLOAT(result.sides[SIDE_BELOW].level, 50 - near[SIDE_BELOW]);
        CHECK_FLOAT(result.sides[SIDE_ABOVE].level, 50 + near[SIDE_ABOVE]);
        CHECK_FLOAT(result.sides[SIDE_MINUS_Z].level, 50 - near[SIDE_MINUS_Z]);
        CHECK_FLOAT(result.sides[SIDE_PLUS_Z].level, 50 + near[SIDE_PLUS_Z]);
    }
}

TEST(water_and_far_things_do_not_count)
{
    static NJS_MODEL model;
    static struct unit owner;
    struct sides_query result;

    begin();
    add(0, WORLD_WATER);
    side(0, SIDE_BELOW, -1.0F, 0, 1, 0);
    place(&result.pos, 0.0F, 0.0F, 0.0F);
    camera_find_sides(&result);
    CHECK(!result.sides[SIDE_BELOW].found);
    CHECK_FLOAT(result.sides[SIDE_BELOW].level, -1000000.0F);
    CHECK_FLOAT(result.sides[SIDE_ABOVE].level, 1000000.0F);
    world_objects[0].flags = 0;
    world_objects[0].owner = &owner.task;
    objects[0].model = &model;
    model.r = 5.0F;
    objects[0].pos[0] = 12.0F;
    objects[0].scl[0] = objects[0].scl[1] = 1.0F;
    objects[0].scl[2] = 2.0F;
    camera_find_sides(&result);
    CHECK(!result.sides[SIDE_BELOW].found);
    objects[0].scl[1] = 2.5F;
    camera_find_sides(&result);
    CHECK(result.sides[SIDE_BELOW].found);
    finds[0] = FALSE;
    camera_find_sides(&result);
    CHECK(!result.sides[SIDE_BELOW].found);
}

/* where a wall on side, near by way, with this normal along the side's
 * axis, leaves the camera from 0, 0, 0 */
static NJS_POINT3 pushed(int which, Float way, Float facing)
{
    Bool minus = which == SIDE_MINUS_X || which == SIDE_MINUS_Z;
    Bool x = which == SIDE_MINUS_X || which == SIDE_PLUS_X;

    begin();
    add(0, 0);
    side(0, which, minus ? -way : way, x ? facing : 0.0F, 0.0F,
         x ? 0.0F : facing);
    place(&garden_camera_pos, 0.0F, 0.0F, 0.0F);
    camera_keep_clear();
    return garden_camera_pos;
}

TEST(a_wall_within_five_pushes_it_clear)
{
    static const int walls[4] = {SIDE_MINUS_X, SIDE_PLUS_X, SIDE_MINUS_Z,
                                 SIDE_PLUS_Z};
    int i;

    for (i = 0; i < 4; i++) {
        Float out = i & 1 ? -1.0F : 1.0F; /* the way out of the wall */
        Bool x = i < 2;
        NJS_POINT3 pos = pushed(walls[i], 3.0F, out);

        CHECK_VEC(pos, x ? out * 0.7F : 0.0F, 0.0F, x ? 0.0F : out * 0.7F,
                  1e-5F);
        pos = pushed(walls[i], 5.0F, out);
        CHECK_VEC(pos, 0.0F, 0.0F, 0.0F, 0.0F);
        /* seen from behind, it draws the camera through */
        pos = pushed(walls[i], 5.0F, -out);
        CHECK_VEC(pos, x ? -out * 3.5F : 0.0F, 0.0F, x ? 0.0F : -out * 3.5F,
                  1e-5F);
        pos = pushed(walls[i], 3.0F, 0.0F); /* a level one */
        CHECK_VEC(pos, 0.0F, 0.0F, 0.0F, 0.0F);
    }
}

/* the camera's height from 0 between a floor and a ceiling */
static Float between(Float floor, Float ny, Float ceiling)
{
    begin();
    add(0, 0);
    side(0, SIDE_BELOW, floor, 0.0F, ny, 0.0F);
    side(0, SIDE_ABOVE, ceiling, 0.0F, -1.0F, 0.0F);
    place(&garden_camera_pos, 0.0F, 0.0F, 0.0F);
    camera_keep_clear();
    return garden_camera_pos.y;
}

TEST(a_floor_lifts_it_and_a_ceiling_holds_it)
{
    CHECK_FLOAT(between(-3.0F, 1.0F, 100.0F), 0.0F);
    CHECK_NEAR(between(-1.0F, 1.0F, 100.0F), 1.4F, 1e-6F);
    CHECK_NEAR(between(-10.0F, 0.0F, 2.0F), -0.7F, 1e-6F);
}

/* under a low ceiling, over a floor that faces up, it goes for the top of
 * the ceiling */
TEST(a_low_ceiling_counts_as_the_floor)
{
    CHECK_NEAR(between(-10.0F, 1.0F, 7.0F), 7.0F, 1e-5F);
    CHECK_FLOAT(between(-10.0F, 1.0F, 8.0F), 0.0F);
    CHECK_FLOAT(between(-10.0F, 0.0F, 7.0F), 0.0F);
}

TEST(its_rise_has_a_limit)
{
    begin();
    place(&garden_camera_accel, 1.0F, 5.0F, -2.0F);
    camera_move();
    CHECK_VEC(garden_camera_speed, 1.0F, 0.92F, -2.0F, 1e-6F);
    CHECK_VEC(garden_camera_pos, -34.0F, 8.92F, -2.0F, 1e-5F);
    CHECK_VEC(state.pos, -34.9F, 8.092F, -0.2F, 1e-5F);
    CHECK_VEC(garden_camera_accel, 0.0F, 0.0F, 0.0F, 0.0F);
    garden_camera_accel.y = -9.0F;
    garden_camera_still = TRUE;
    camera_move();
    CHECK_FLOAT(garden_camera_speed.y, -0.92F);
    CHECK_NEAR(garden_camera_pos.y, 8.92F, 1e-5F);
}

TEST(up_and_down_zoom)
{
    begin();
    camera_move();
    CHECK_INT(perspective, (Sint32)(30.0F * ANGLE_PER_DEGREE));
    pad_records[0].press = PDD_DGT_KU;
    camera_move();
    CHECK_INT(garden_camera_zoom, 0);
    pad_records[0].press = PDD_DGT_KD;
    camera_move();
    CHECK_INT(perspective, (Sint32)(49.0F * ANGLE_PER_DEGREE));
    camera_move();
    camera_move();
    CHECK_INT(garden_camera_zoom, 2);
    CHECK_INT(perspective, (Sint32)(68.0F * ANGLE_PER_DEGREE));
    pad_records[0].press = PDD_DGT_KU;
    camera_move();
    CHECK_INT(garden_camera_zoom, 1);
}

TEST(a_fixed_view_turns_in_and_back)
{
    int i;

    begin();
    garden_camera_fixed = TRUE;
    pad_records[0].press = PDD_DGT_KD;
    camera_move();
    CHECK_INT(garden_camera_zoom, 0);
    CHECK_INT(abs(garden_camera_fixed_angle), 0x300);
    for (i = 0; i < 50; i++) {
        camera_move();
    }
    CHECK_INT((Uint16)garden_camera_fixed_angle, 0x8000);
    state.pos = garden_camera_pos;
    camera_move();
    CHECK_VEC(state.pos, -35.0F + 135.0F * 0.15F, 8.0F + 192.0F * 0.15F,
              300.0F * 0.15F, 1e-2F);
    garden_camera_fixed = FALSE;
    camera_move();
    CHECK_INT((Uint16)garden_camera_fixed_angle & 0xff, 0);
    CHECK((Uint16)garden_camera_fixed_angle != 0x8000);
}

TEST(station_square_s_garden_has_a_roof)
{
    begin();
    garden_camera_pos.y = 90.0F;
    camera_move();
    CHECK_FLOAT(garden_camera_pos.y, 90.0F);
    alife_garden = GARDEN_STATION_SQUARE;
    camera_move();
    CHECK_FLOAT(garden_camera_pos.y, 75.0F);
}

TEST(it_starts_beside_the_player)
{
    struct camera_view view;

    begin();
    place(&PLAYER(0)->pos, 100.0F, 50.0F, 200.0F);
    their_records[0].consts.eye_height = 10.0F;
    garden_camera_fixed = garden_camera_still = TRUE;
    camera_player = NULL;
    camera_reset();
    CHECK_PTR(camera_player, &their_records[0]);
    CHECK_VEC(state.pos, 100.0F, 60.0F, 180.0F, 1e-4F);
    CHECK_VEC(garden_camera_pos, 80.0F, 60.0F, 200.0F, 1e-4F);
    CHECK_VEC(garden_camera_aim, 100.0F, 57.0F, 205.0F, 1e-4F);
    CHECK_VEC(state.target, 100.0F, 57.0F, 205.0F, 1e-4F);
    CHECK_INT(garden_camera_fixed | garden_camera_still, 0);
    CHECK_INT(garden_camera_zoom, 2);
    /* a first step starts it anew, and the next goes on */
    memset(&view, 0, sizeof view);
    garden_camera_zoom = 0;
    garden_camera_step(&view);
    CHECK_INT(garden_camera_zoom, 2);
    CHECK_NEAR(garden_camera_aim.x, 105.015F, 1e-4F);
    view.steps = 1;
    garden_camera_zoom = 0;
    garden_camera_step(&view);
    CHECK_INT(garden_camera_zoom, 0);
    CHECK_INT(lists, 2);
}
