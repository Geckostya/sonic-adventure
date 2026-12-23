/* modules/b_chaos4/camera.c: the fight's camera, which looks for room near
 * walls, the two before the fight, and the dome */
#include "check.h"

#include <ninja.h>

#include "b_chaos4/camera.c"

#include "modules/b_chaos0/placed.h"

static struct camera_state state;
struct camera_state *const camera_state = &state;
NJS_POINT3 *chaos4_pos;

static NJS_MATRIX stack[16];
static NJS_POINT3 chaos;
static struct task_work hero;
static void (*camera)(struct camera_view *view);
static NJS_OBJECT stones, floater;
static int domes, resets;
/* planes the walls stand in, or far off */
#define FAR 100000.0F
static Float wall_x, wall_z;

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_INT(adjust, 0);
    CHECK_INT(type, CAMERA_LOOK_AT);
    camera = step;
}

void world_list_near(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_FLOAT(radius, 1.0F);
    world_count = 2;
    world_objects[0].object = &floater;
    world_objects[0].flags = WORLD_MOVES;
    world_objects[1].object = &stones;
    world_objects[1].flags = 0;
}

Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    CHECK_PTR(object, &stones);
    CHECK_INT((int)flags, 0);
    memset(query->sides, 0, sizeof query->sides);
    if (wall_x != FAR) {
        int side = wall_x < query->pos.x ? SIDE_MINUS_X : SIDE_PLUS_X;

        query->sides[side].found = TRUE;
        query->sides[side].level = wall_x;
    }
    if (wall_z != FAR) {
        int side = wall_z < query->pos.z ? SIDE_MINUS_Z : SIDE_PLUS_Z;

        query->sides[side].found = TRUE;
        query->sides[side].level = wall_z;
    }
    return wall_x != FAR || wall_z != FAR;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &dome_object);
    CHECK_INT(resets, domes + 1);
    domes++;
}

void chaos4_material_reset(void)
{
    resets++;
}

static void step(int count)
{
    while (count-- > 0) {
        camera(NULL);
    }
}

static void at(NJS_POINT3 *point, Float x, Float y, Float z)
{
    point->x = x;
    point->y = y;
    point->z = z;
}

static void begin(Float x, Float y, Float z)
{
    njInitMatrix(stack, 16, 0);
    memset(&state, 0, sizeof state);
    memset(&hero, 0, sizeof hero);
    at(&hero.pos, x, y, z);
    at(&chaos, 1000.0F, 0.0F, 0.0F);
    chaos4_pos = &chaos;
    player_work[0] = &hero;
    wall_x = wall_z = FAR;
    frame_step = 0;
    domes = resets = 0;
    chaos4_camera_start(NULL);
}

/* ---- the fight ---------------------------------------------------------- */

TEST(it_starts_behind_the_player_looking_past_him)
{
    begin(100.0F, 40.0F, 0.0F);
    step(1);
    CHECK_AT(state.pos, 55.0F, 60.0F, 0.0F);
    CHECK_AT(state.target, 120.0F, 40.0F, 0.0F);
    begin(100.0F, 5.0F, 0.0F);
    step(1);
    CHECK_FLOAT(state.pos.y, 30.0F); /* and no lower */
    CHECK_FLOAT(state.target.y, 5.0F);
    begin(100.0F, 40.0F, 0.0F);
    at(&chaos, 100.0F, 0.0F, -50.0F);
    step(1);
    CHECK_AT(state.pos, 100.0F, 60.0F, 45.0F);
    CHECK_AT(state.target, 100.0F, 40.0F, -20.0F);
}

TEST(it_turns_a_tenth_of_the_way_a_step)
{
    begin(0.0F, 0.0F, 0.0F);
    step(1);
    CHECK_INT(camera_ang & 0xffff, 0xc000);
    at(&chaos, 0.0F, 0.0F, 1000.0F);
    step(1);
    CHECK_NEAR((Float)(camera_ang & 0xffff), 49152.0F - 1638.4F, 1.0F);
    step(1);
    CHECK_NEAR((Float)(camera_ang & 0xffff), 49152.0F - 3112.96F, 2.0F);
    step(100);
    CHECK_NEAR(state.pos.x, 0.0F, 0.2F);
    CHECK_NEAR(state.pos.z, -45.0F, 0.2F);
    at(&chaos, -1000.0F, 0.0F, 1000.0F); /* the short way, over the wrap */
    step(1);
    CHECK((camera_ang & 0xffff) < 0x8000);
    CHECK((camera_ang & 0xffff) > 0x7000);
}

TEST(high_and_moving_it_turns_slowly)
{
    static const struct {
        Float y, speed, turn;
    } cases[] = {
        {40.0F, 0.6F, 163.84F}, {40.0F, 0.4F, 1638.4F}, {20.0F, 0.6F, 1638.4F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(0.0F, cases[i].y, 0.0F);
        at(&chaos, 100000.0F, 0.0F, 0.0F);
        step(1);
        at(&chaos, 0.0F, 0.0F, 100000.0F);
        hero.pos.z += cases[i].speed;
        step(1);
        CHECK_NEAR((Float)(camera_ang & 0xffff), 49152.0F - cases[i].turn,
                   1.5F);
    }
}

TEST(it_can_look_at_another_place_for_a_step)
{
    NJS_POINT3 place = {0.0F, 0.0F, 1000.0F};

    begin(0.0F, 0.0F, 0.0F);
    chaos4_camera_look_at(&place);
    step(1);
    CHECK_INT(camera_ang & 0xffff, 0x8000);
    step(1);
    CHECK_NEAR((Float)(camera_ang & 0xffff), 32768.0F + 1638.4F, 1.0F);
    chaos4_camera_look_at(&place);
    chaos4_camera_start(NULL);
    step(1);
    CHECK_INT(camera_ang & 0xffff, 0xc000);
}

TEST(what_it_follows_trails_him)
{
    begin(0.0F, 40.0F, 0.0F);
    step(1);
    hero.pos.z = 20.0F;
    step(1);
    CHECK_AT(follow, 0.0F, 40.0F, 10.0F);
    step(1);
    CHECK_AT(follow, 0.0F, 40.0F, 15.0F);
    hero.pos.z = 60.0F; /* 45 off, it moves as far as he did */
    step(1);
    CHECK_AT(follow, 0.0F, 40.0F, 55.0F);
}

TEST(it_eases_to_its_place_on_a_frames_first_step)
{
    Float x;

    begin(0.0F, 40.0F, 0.0F);
    step(1);
    state.pos.x = 55.0F; /* its place is at -45 */
    state.pos.y = 160.0F;
    step(1);
    CHECK_NEAR(state.pos.x, 34.0F, 1e-3F);
    CHECK_NEAR(state.pos.y, 139.0F, 1e-3F);
    x = state.pos.x;
    frame_step = 1;
    step(1);
    CHECK_FLOAT(state.pos.x, x);
}

TEST(a_near_wall_on_any_side_makes_it_search)
{
    static const struct {
        Float x, z;
        Bool search;
    } cases[] = {{44.0F, FAR, TRUE},  {-44.0F, FAR, TRUE}, {FAR, 44.0F, TRUE},
                 {FAR, -44.0F, TRUE}, {46.0F, FAR, FALSE}, {-46.0F, FAR, FALSE},
                 {FAR, 46.0F, FALSE}, {FAR, -46.0F, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin(0.0F, 0.0F, 0.0F);
        wall_x = cases[i].x;
        wall_z = cases[i].z;
        step(1);
        CHECK_INT(searching, cases[i].search);
    }
}

/* the player is at (100, 0), and the way out of the swamp is along x. a wall
 * near him at x 129 leaves room only from 105 degrees off that way */
TEST(it_searches_the_side_with_room_nearer_the_way_out)
{
    static const struct {
        Float wall_z;
        Bool up;
        Float turn; /* in fifteens of degrees off the way out */
    } cases[] = {
        {FAR, FALSE, -7.0F}, {60.0F, TRUE, 7.0F}, {-60.0F, FALSE, -7.0F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(100.0F, 0.0F, 0.0F);
        wall_x = 129.0F;
        wall_z = cases[i].wall_z;
        step(1);
        CHECK_INT(searching, TRUE);
        CHECK_INT(search_up, cases[i].up);
        step(150);
        CHECK_NEAR(state.pos.x,
                   100.0F + (45.0F * njCos((Angle)(cases[i].turn * 2730.0F))),
                   0.3F);
        CHECK_NEAR(state.pos.z,
                   -45.0F * njSin((Angle)(cases[i].turn * 2730.0F)), 0.3F);
    }
}

TEST(a_search_keeps_its_side_until_there_is_room)
{
    begin(100.0F, 0.0F, 0.0F);
    wall_x = 129.0F;
    wall_z = 60.0F;
    step(1);
    CHECK_INT(search_up, TRUE);
    wall_z = -60.0F;
    step(5);
    CHECK_INT(search_up, TRUE);
    wall_x = FAR;
    step(1);
    CHECK_INT(searching, FALSE);
    wall_x = 129.0F;
    step(1);
    CHECK_INT(search_up, FALSE);
}

/* ---- before the fight --------------------------------------------------- */

TEST(one_climbs_while_he_is_under)
{
    begin(0.0F, 0.0F, 0.0F);
    chaos4_camera_rise_start();
    at(&chaos, 1.0F, 19.0F, 3.0F);
    step(2);
    CHECK_AT(state.pos, 30.0F, 55.0F, 30.0F);
    CHECK_AT(state.target, 1.0F, 19.0F, 3.0F);
    chaos.y = 20.0F;
    step(2);
    CHECK_FLOAT(state.pos.y, 55.0F);
    chaos.y = 0.0F;
    step(100);
    CHECK_FLOAT(state.pos.y, 250.0F);
    chaos4_camera_rise_start();
    step(1);
    CHECK_FLOAT(state.pos.y, 52.5F);
}

TEST(one_circles_him)
{
    begin(0.0F, 0.0F, 0.0F);
    at(&chaos, 100.0F, 10.0F, 200.0F);
    chaos4_camera_orbit_start();
    step(1);
    CHECK_NEAR(state.pos.x, 100.0F + (50.0F * 0.50754F), 2e-2F);
    CHECK_FLOAT(state.pos.y, 10.0F);
    CHECK_NEAR(state.pos.z, 200.0F + (50.0F * 0.86163F), 2e-2F);
    CHECK_AT(state.target, 100.0F, 10.0F, 200.0F);
    step(359);
    CHECK_NEAR(state.pos.x, 100.0F - 25.0F, 0.1F);
}

TEST(the_dome_draws_once_a_frame)
{
    begin(0.0F, 0.0F, 0.0F);
    chaos4_dome_draw();
    CHECK_INT(domes, 1);
    frame_step = 1;
    chaos4_dome_draw();
    CHECK_INT(domes, 1);
}
