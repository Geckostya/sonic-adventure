/* src/collision/collision.c's checks against boxes: a point in a box's
 * frame and back, whether a point lies in a box grown by a radius, a sphere
 * touching a box, a shape landing on, bumping under or pushed out of the
 * side of a box, the same swept along a player's step from its history, a
 * tilted box's upper and lower faces and its sides, a wall's push, and a
 * bound's pull back inside. each case sets record 0, a player in slot 1,
 * against record 1, an object, each with one shape that pushes every group */
#include "collision/collision.c"

#include "collision_fakes.h"

/* ---- the player's history and the triangles' normals
 * ------------------------- */

static NJS_POINT3 history;

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    add("get:%d,%d", player, steps);
    *pos = history;
    CHECK_PTR(ang, NULL);
    return TRUE;
}

Bool player_set_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    add("set:%d,%d@%g,%g,%g", player, steps, pos->x, pos->y, pos->z);
    CHECK_PTR(ang, NULL);
    return TRUE;
}

/* polygon.c's own: (v1 - v0) x (v2 - v0) */
void polygon_normal(const char *v0, const char *v1, const char *v2,
                    NJS_VECTOR *normal)
{
    const NJS_POINT3 *p0 = (const NJS_POINT3 *)v0;
    const NJS_POINT3 *p1 = (const NJS_POINT3 *)v1;
    const NJS_POINT3 *p2 = (const NJS_POINT3 *)v2;
    NJS_VECTOR u = {p1->x - p0->x, p1->y - p0->y, p1->z - p0->z};
    NJS_VECTOR w = {p2->x - p0->x, p2->y - p0->y, p2->z - p0->z};

    normal->x = (u.y * w.z) - (u.z * w.y);
    normal->y = (u.z * w.x) - (u.x * w.z);
    normal->z = (u.x * w.y) - (u.y * w.x);
}

static struct collision_shape *mine;
static struct collision_shape *theirs;

/* the box 2 wide, 3 high and 5 deep each way of the origin; the shape a
 * sphere of 1 with a size_y of 2 and a size_z of 1 */
static void box_setup(Uint32 kind)
{
    collision_setup();
    record(0, COLLISION_PLAYER, 1);
    record(1, COLLISION_OBJECT, 1);
    PLAYER_VARS(&works[0])->player = 1;
    mine = shape_of(0, 0, SHAPE_SPHERE, 1.0F, 2.0F, 1.0F);
    theirs = shape_of(1, 0, kind, 2.0F, 3.0F, 5.0F);
    mine->push = PUSH_ALL;
    theirs->push = PUSH_ALL;
    set_point(&history, 0.0F, 0.0F, 0.0F);
}

static Bool touched(void)
{
    return records[0].hit == &records[1] && records[1].hit == &records[0];
}

/* ---- a box's frame
 * ----------------------------------------------------------- */

TEST(a_point_in_a_boxs_frame_is_turned_about_y_from_its_center)
{
    NJS_POINT3 pos;
    NJS_POINT3 center;
    NJS_POINT3 local;
    NJS_POINT3 back;

    collision_setup();
    set_point(&pos, 11.0F, 22.0F, 33.0F);
    set_point(&center, 10.0F, 20.0F, 30.0F);
    point_to_local(&pos, &center, 0, &local);
    CHECK_POINT(local, 1.0F, 2.0F, 3.0F);
    point_to_local(&pos, &center, 0x4000, &local);
    CHECK_POINT(local, 3.0F, 2.0F, -1.0F);
    point_to_local(&pos, &center, -0x4000, &local);
    CHECK_POINT(local, -3.0F, 2.0F, 1.0F);
    /* and back, which leaves pos alone */
    back = local;
    point_from_local(&pos, &center, -0x4000, &back);
    CHECK_POINT(back, 11.0F, 22.0F, 33.0F);
    CHECK_POINT(pos, 11.0F, 22.0F, 33.0F);
    point_to_local(&pos, &center, 0x2000, &local);
    back = local;
    point_from_local(NULL, &center, 0x2000, &back);
    CHECK_POINT(back, 11.0F, 22.0F, 33.0F);
}

static Bool contains(Float x, Float z, Float radius)
{
    NJS_POINT3 pos;

    set_point(&pos, x, 99.0F, z);
    return rectangle_contains(&records[0], &pos, &records[1], &works[1].pos,
                              radius);
}

TEST(a_box_grown_by_a_radius_holds_the_points_strictly_inside)
{
    box_setup(SHAPE_RECTANGLE);
    place(1, 10.0F, 0.0F, 20.0F);
    CHECK(contains(10.0F, 20.0F, 1.0F));
    CHECK(contains(12.99F, 25.99F, 1.0F));
    CHECK(contains(7.01F, 14.01F, 1.0F));
    CHECK(!contains(13.0F, 20.0F, 1.0F));
    CHECK(!contains(7.0F, 20.0F, 1.0F));
    CHECK(!contains(10.0F, 26.0F, 1.0F));
    CHECK(!contains(10.0F, 14.0F, 1.0F));
    /* by the radius given */
    CHECK(contains(13.5F, 20.0F, 2.0F));
    CHECK(!contains(12.5F, 20.0F, 0.0F));
}

TEST(a_box_holds_points_as_it_and_its_task_turn)
{
    box_setup(SHAPE_RECTANGLE);
    works[1].ang.y = 0x4000;
    CHECK(contains(5.5F, 0.0F, 1.0F));
    CHECK(!contains(0.0F, 5.5F, 1.0F));
    CHECK(contains(0.0F, 2.5F, 1.0F));
    box_setup(SHAPE_RECTANGLE);
    theirs->ang.y = 0x4000;
    CHECK(contains(5.5F, 0.0F, 1.0F));
    box_setup(SHAPE_RECTANGLE);
    theirs->ang.y = 0x2000;
    works[1].ang.y = 0x2000;
    CHECK(contains(5.5F, 0.0F, 1.0F));
    CHECK(!contains(0.0F, 5.5F, 1.0F));
}

TEST(a_box_in_the_world_still_turns_its_corners_with_its_task)
{
    box_setup(SHAPE_RECTANGLE | SHAPE_IN_WORLD);
    works[1].ang.y = 0x4000;
    CHECK(contains(5.5F, 0.0F, 1.0F));
    CHECK(!contains(0.0F, 5.5F, 1.0F));
}

/* ---- a sphere touching a box ----------------------------------------------
 */

static Float sphere_box(Float x, Float y, Float z)
{
    place(0, x, y, z);
    return collide_sphere_rectangle(&records[0], &records[1]);
}

TEST(a_sphere_touches_a_box_grown_by_its_radius)
{
    box_setup(SHAPE_RECTANGLE);
    CHECK_FLOAT(sphere_box(2.9F, 0.0F, 0.0F), 100.0F);
    CHECK(touched());
    /* nothing moves, and the record keeps the hit */
    CHECK_POINT(works[0].pos, 2.9F, 0.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_KEPT);
    CHECK_INT(records[1].flags, COLLISION_HIT);
}

TEST(a_sphere_misses_a_box_at_its_edges)
{
    static const Float misses[][3] = {{3.0F, 0.0F, 0.0F}, {-3.0F, 0.0F, 0.0F},
                                      {0.0F, 0.0F, 6.0F}, {0.0F, 0.0F, -6.0F},
                                      {0.0F, 4.0F, 0.0F}, {0.0F, -4.0F, 0.0F}};
    static const Float hits[][3] = {{2.99F, 0.0F, 0.0F}, {-2.99F, 0.0F, 0.0F},
                                    {0.0F, 0.0F, 5.99F}, {0.0F, 0.0F, -5.99F},
                                    {0.0F, 3.99F, 0.0F}, {0.0F, -3.99F, 0.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        box_setup(SHAPE_RECTANGLE);
        sphere_box(misses[i][0], misses[i][1], misses[i][2]);
        CHECK(!touched());
        CHECK_INT(records[0].flags, 0);
        box_setup(SHAPE_RECTANGLE);
        sphere_box(hits[i][0], hits[i][1], hits[i][2]);
        CHECK(touched());
    }
}

TEST(a_sphere_meets_a_box_as_it_turns)
{
    box_setup(SHAPE_RECTANGLE);
    works[1].ang.y = 0x4000;
    sphere_box(0.0F, 0.0F, 4.5F);
    CHECK(!touched());
    sphere_box(4.5F, 0.0F, 0.0F);
    CHECK(touched());
    box_setup(SHAPE_RECTANGLE);
    theirs->ang.y = 0x2000;
    works[1].ang.y = 0x2000;
    sphere_box(-4.5F, 0.0F, 0.0F);
    CHECK(touched());
    /* in the world or unturned, by its own angle alone */
    box_setup(SHAPE_RECTANGLE | SHAPE_UNTURNED);
    works[1].ang.y = 0x4000;
    sphere_box(4.5F, 0.0F, 0.0F);
    CHECK(!touched());
    box_setup(SHAPE_RECTANGLE | SHAPE_IN_WORLD);
    works[1].ang.y = 0x4000;
    theirs->ang.y = 0x4000;
    sphere_box(4.5F, 0.0F, 0.0F);
    CHECK(touched());
}

TEST(a_sphere_meets_a_box_by_both_centers)
{
    box_setup(SHAPE_RECTANGLE);
    set_point(&theirs->center, 0.0F, 10.0F, 0.0F);
    sphere_box(0.0F, 0.0F, 0.0F);
    CHECK(!touched());
    set_point(&mine->center, 0.0F, 10.0F, 0.0F);
    sphere_box(0.0F, 0.0F, 0.0F);
    CHECK(touched());
}

TEST(a_sphere_touching_a_box_hurts)
{
    box_setup(SHAPE_RECTANGLE | SHAPE_HURTABLE);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    sphere_box(0.0F, 0.0F, 0.0F);
    CHECK(theirs->levels & SHAPE_HURT);
}

/* ---- landing on a box -------------------------------------------------------
 */

static void land(Float x, Float y, Float z)
{
    place(0, x, y, z);
    works[0].ang.x = 0x100;
    works[0].ang.z = 0x200;
    collide_land_rectangle(&records[0], &records[1]);
}

TEST(a_shape_landing_on_a_box_stands_on_its_top)
{
    box_setup(SHAPE_RECTANGLE);
    land(1.0F, 2.5F, 1.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 1.0F, 2.99F, 1.0F);
    CHECK_INT(works[0].ang.x, 0);
    CHECK_INT(works[0].ang.z, 0);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING | COLLISION_ON_TOP);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_UNDER);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_BOTTOM | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_TOP);
}

TEST(a_shape_lands_within_4_below_a_boxs_top)
{
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, 3.99F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, 4.0F, 0.0F);
    CHECK(!touched());
    CHECK_FLOAT(works[0].pos.y, 4.0F);
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, 0.01F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, 0.0F, 0.0F);
    CHECK(!(records[0].flags & COLLISION_HIT_BOTTOM));
    /* within the grown box */
    box_setup(SHAPE_RECTANGLE);
    land(3.0F, 2.5F, 0.0F);
    CHECK(!touched());
    CHECK_INT(works[0].flags, 0);
    box_setup(SHAPE_RECTANGLE);
    land(2.99F, 2.5F, -5.99F);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
}

TEST(a_shape_landing_with_a_kept_hit_keeps_it)
{
    box_setup(SHAPE_RECTANGLE);
    records[0].flags = COLLISION_HIT_KEPT;
    records[0].hit = &records[2];
    land(0.0F, 2.5F, 0.0F);
    CHECK_PTR(records[0].hit, &records[2]);
    CHECK_PTR(records[1].hit, NULL);
    CHECK_INT(works[0].flags, COLLISION_ON_TOP);
    CHECK_INT(works[1].flags, COLLISION_UNDER);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    CHECK_INT(records[0].flags,
              COLLISION_HIT_KEPT | COLLISION_HIT_BOTTOM | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT_TOP);
}

TEST(a_shape_that_mayn_t_be_pushed_lands_in_place)
{
    box_setup(SHAPE_RECTANGLE);
    theirs->push = 0;
    land(0.0F, 2.5F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 2.5F);
    CHECK_INT(works[0].ang.x, 0x100);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING | COLLISION_ON_TOP);
}

TEST(a_shape_bumping_a_boxs_bottom_is_put_under_it)
{
    box_setup(SHAPE_RECTANGLE);
    land(1.0F, -3.0F, 1.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 1.0F, -4.99F, 1.0F);
    CHECK_INT(works[0].ang.x, 0x100);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING | COLLISION_UNDER);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_ON_TOP);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_TOP | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM);
    box_setup(SHAPE_RECTANGLE);
    theirs->push = 0;
    land(1.0F, -3.0F, 1.0F);
    CHECK_FLOAT(works[0].pos.y, -3.0F);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_TOP);
}

TEST(a_shape_bumps_within_2_under_a_boxs_bottom)
{
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, -4.0F, 0.0F);
    CHECK(!touched());
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, -3.99F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_TOP);
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, -2.01F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_TOP);
    box_setup(SHAPE_RECTANGLE);
    land(0.0F, -2.0F, 0.0F);
    CHECK(!(records[0].flags & COLLISION_HIT_TOP));
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
}

static Float side_x(Float x, Float z)
{
    box_setup(SHAPE_RECTANGLE);
    land(x, -0.5F, z);
    return works[0].pos.x;
}

static Float side_z(Float x, Float z)
{
    box_setup(SHAPE_RECTANGLE);
    land(x, -0.5F, z);
    return works[0].pos.z;
}

TEST(a_shape_beside_a_box_is_pushed_out_of_the_nearer_face)
{
    box_setup(SHAPE_RECTANGLE);
    land(2.5F, -0.5F, 1.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_KEPT |
                                    COLLISION_HIT_SIDE | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_SIDE);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING);
    /* the +x face lies at the width plus 0.999 of the radius */
    CHECK_POINT(works[0].pos, 2.999F, -0.5F, 1.0F);
    CHECK_FLOAT(side_x(-2.5F, 1.0F), -2.997F);
    CHECK_FLOAT(side_z(0.5F, 5.5F), 5.994F);
    CHECK_FLOAT(side_z(0.5F, -5.5F), -5.994F);
    CHECK_FLOAT(side_x(0.5F, -5.5F), 0.5F);
}

TEST(a_boxs_faces_split_along_its_grown_diagonals)
{
    /* the faces part where 3 z equals 6 x: the radius plus the width
     * weighs z, the radius plus the depth weighs x */
    CHECK_FLOAT(side_x(2.0F, 3.9F), 2.999F);
    CHECK_FLOAT(side_z(2.0F, 4.1F), 5.994F);
    CHECK_FLOAT(side_x(-2.0F, 3.9F), -2.997F);
    CHECK_FLOAT(side_z(-2.0F, -4.1F), -5.994F);
    CHECK_FLOAT(side_x(2.0F, -3.9F), 2.999F);
    CHECK_FLOAT(side_x(-2.0F, -3.9F), -2.997F);
}

TEST(a_shape_is_beside_a_box_from_4_below_its_top)
{
    box_setup(SHAPE_RECTANGLE);
    land(2.5F, 0.0F, 0.0F);
    CHECK(!touched());
    CHECK_FLOAT(works[0].pos.x, 2.5F);
    box_setup(SHAPE_RECTANGLE);
    land(2.5F, -0.01F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    /* its top above the bottom */
    box_setup(SHAPE_RECTANGLE);
    theirs->size_y = 30.0F;
    land(2.5F, -10.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    /* not pushed, it stays */
    box_setup(SHAPE_RECTANGLE);
    theirs->push = 0;
    land(2.5F, -0.5F, 0.0F);
    CHECK_FLOAT(works[0].pos.x, 2.5F);
    CHECK(records[0].flags & COLLISION_HIT_KEPT);
}

TEST(a_turned_box_pushes_out_through_its_own_faces)
{
    /* turned a quarter, its +z face faces +x */
    box_setup(SHAPE_RECTANGLE);
    works[1].ang.y = 0x4000;
    land(5.5F, -0.5F, 0.5F);
    CHECK_POINT(works[0].pos, 5.994F, -0.5F, 0.5F);
    box_setup(SHAPE_RECTANGLE | SHAPE_UNTURNED);
    theirs->ang.y = 0x4000;
    land(5.5F, -0.5F, 0.5F);
    CHECK_POINT(works[0].pos, 5.994F, -0.5F, 0.5F);
}

TEST(an_unturned_box_on_a_turned_task_holds_and_pushes_by_different_turns)
{
    /* the test of the grown box turns it with its task, the push doesn't:
     * the shape is held at 5.5 along x, past the unturned box's face at 3,
     * and the push takes it in to that face */
    box_setup(SHAPE_RECTANGLE | SHAPE_UNTURNED);
    works[1].ang.y = 0x4000;
    land(5.5F, -0.5F, 0.5F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    CHECK_POINT(works[0].pos, 2.999F, -0.5F, 0.5F);
    /* and the box turned by both holds by their sum */
    box_setup(SHAPE_RECTANGLE | SHAPE_UNTURNED);
    theirs->ang.y = 0x4000;
    works[1].ang.y = 0x4000;
    land(5.5F, -0.5F, 0.5F);
    CHECK(!touched());
}

TEST(a_box_pushes_the_shapes_center_and_sets_the_task_there)
{
    box_setup(SHAPE_RECTANGLE);
    set_point(&mine->center, 0.0F, 0.0F, 1.0F);
    land(2.5F, -0.5F, 0.0F);
    CHECK_POINT(works[0].pos, 2.999F, -0.5F, 1.0F);
}

TEST(a_shape_on_or_beside_a_box_hurts)
{
    static const Float heights[] = {2.5F, -3.0F, -0.5F};
    int i;

    for (i = 0; i < 3; i++) {
        box_setup(SHAPE_RECTANGLE | SHAPE_HURTABLE);
        mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
        land(0.0F, heights[i], 0.0F);
        CHECK(theirs->levels & SHAPE_HURT);
    }
}

/* ---- a swept box ----------------------------------------------------------
 */

static void sweep(Float from_x, Float from_y, Float from_z, Float x, Float y,
                  Float z)
{
    set_point(&history, from_x, from_y, from_z);
    place(0, x, y, z);
    works[0].ang.x = 0x100;
    works[0].ang.z = 0x200;
    collide_sweep_rectangle(&records[0], &records[1]);
}

TEST(a_step_through_a_box_lands_on_it)
{
    box_setup(SHAPE_RECTANGLE);
    works[0].flags = COLLISION_TOUCHING;
    sweep(0.0F, 10.0F, 0.0F, 0.0F, -10.0F, 0.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 0.0F, 2.99F, 0.0F);
    CHECK_INT(works[0].ang.x, 0);
    CHECK_INT(works[0].flags, COLLISION_ON_TOP);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_UNDER);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_BOTTOM | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_TOP);
    CHECK_STR(trace, "get:1,1 set:1,0@0,2.99,0");
}

TEST(a_swept_landing_with_a_kept_hit_or_unpushed)
{
    box_setup(SHAPE_RECTANGLE);
    records[0].flags = COLLISION_HIT_KEPT;
    sweep(0.0F, 10.0F, 0.0F, 0.0F, -10.0F, 0.0F);
    CHECK_PTR(records[0].hit, NULL);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    box_setup(SHAPE_RECTANGLE);
    theirs->push = 0;
    sweep(0.0F, 10.0F, 0.0F, 0.0F, -10.0F, 0.0F);
    CHECK(touched());
    CHECK_FLOAT(works[0].pos.y, -10.0F);
    CHECK_INT(works[0].ang.x, 0x100);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING);
    CHECK_STR(trace, "get:1,1 set:1,0@0,-10,0");
}

TEST(a_step_up_through_a_boxs_bottom_is_put_under_it)
{
    box_setup(SHAPE_RECTANGLE);
    sweep(0.0F, -21.0F, 0.0F, 0.0F, 10.0F, 0.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 0.0F, -4.99F, 0.0F);
    CHECK_INT(works[0].flags, COLLISION_UNDER);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_ON_TOP);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_TOP | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM);
    CHECK_STR(trace, "get:1,1 set:1,0@0,-4.99,0");
    box_setup(SHAPE_RECTANGLE);
    theirs->push = 0;
    sweep(0.0F, -21.0F, 0.0F, 0.0F, 10.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 10.0F);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING);
}

TEST(a_step_across_a_box_is_pushed_out_of_its_side)
{
    box_setup(SHAPE_RECTANGLE);
    sweep(-10.0F, -1.5F, 0.0F, 10.0F, -1.5F, 0.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_KEPT |
                                    COLLISION_HIT_SIDE | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_SIDE);
    CHECK_POINT(works[0].pos, -2.997F, -1.5F, 0.0F);
    CHECK_STR(trace, "get:1,1 set:1,0@-2.997,-1.5,0");
    box_setup(SHAPE_RECTANGLE);
    theirs->push = 0;
    sweep(-10.0F, -1.5F, 0.0F, 10.0F, -1.5F, 0.0F);
    CHECK_FLOAT(works[0].pos.x, 10.0F);
    CHECK_STR(trace, "get:1,1 set:1,0@10,-1.5,0");
}

TEST(a_step_that_misses_a_box_is_left_alone)
{
    box_setup(SHAPE_RECTANGLE);
    sweep(-10.0F, 20.0F, 0.0F, 10.0F, 20.0F, 0.0F);
    CHECK(!touched());
    CHECK_STR(trace, "get:1,1");
    CHECK_POINT(works[0].pos, 10.0F, 20.0F, 0.0F);
    /* in the box between the steps' points is no touch: the side's band
     * is only its top's 4 */
    box_setup(SHAPE_RECTANGLE);
    sweep(-10.0F, -1.0F, 0.0F, 10.0F, -1.0F, 0.0F);
    CHECK(!touched());
    CHECK_FLOAT(works[0].pos.x, 10.0F);
}

TEST(a_step_is_tested_every_2_and_a_half_to_its_end)
{
    /* 2.6 down from 2.8 lands nowhere between; its end, 0.2, lands */
    box_setup(SHAPE_RECTANGLE);
    sweep(0.0F, 5.8F, 0.0F, 0.0F, 0.2F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    /* a step of 5 into the band at its end */
    box_setup(SHAPE_RECTANGLE);
    sweep(0.0F, 7.5F, 0.0F, 0.0F, 2.5F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    /* a standing step tests where it stands */
    box_setup(SHAPE_RECTANGLE);
    sweep(0.0F, 2.5F, 0.0F, 0.0F, 2.5F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    box_setup(SHAPE_RECTANGLE);
    sweep(0.0F, 7.5F, 0.0F, 0.0F, 7.5F, 0.0F);
    CHECK(!touched());
}

TEST(a_step_stops_at_its_first_touch)
{
    /* the first point in the band lands, though the next is lower in it */
    box_setup(SHAPE_RECTANGLE);
    sweep(0.0F, 5.5F, 0.0F, 0.0F, -0.1F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 2.99F);
    CHECK_INT(count_traced("set:"), 1);
}

TEST(a_swept_box_hurts)
{
    box_setup(SHAPE_RECTANGLE | SHAPE_HURTABLE);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    sweep(0.0F, 10.0F, 0.0F, 0.0F, -10.0F, 0.0F);
    CHECK(theirs->levels & SHAPE_HURT);
    box_setup(SHAPE_RECTANGLE | SHAPE_HURTABLE);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    sweep(0.0F, -21.0F, 0.0F, 0.0F, 10.0F, 0.0F);
    CHECK(theirs->levels & SHAPE_HURT);
    box_setup(SHAPE_RECTANGLE | SHAPE_HURTABLE);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    sweep(-10.0F, -1.5F, 0.0F, 10.0F, -1.5F, 0.0F);
    CHECK(theirs->levels & SHAPE_HURT);
}

/* ---- a tilted box ---------------------------------------------------------
 */

/* the tilted box 4 wide, 6 high and 5 deep each way of the origin; the
 * shape 1 across, 2 high, 1 deep */
static void tilted_setup(Angle tilt)
{
    box_setup(SHAPE_RECTANGLE2);
    theirs->radius = 4.0F;
    theirs->size_y = 6.0F;
    theirs->size_z = 5.0F;
    theirs->ang.z = tilt;
}

static void tilted(Float x, Float y, Float z)
{
    set_point(&history, x, y, z);
    place(0, x, y, z);
    works[0].ang.x = 0x100;
    works[0].ang.z = 0x200;
    collide_sweep_rectangle2(&records[0], &records[1]);
}

TEST(a_shape_on_a_flat_tilted_boxs_top_stands_on_it)
{
    tilted_setup(0);
    works[0].flags = COLLISION_TOUCHING | COLLISION_UNDER;
    tilted(1.0F, 5.0F, 2.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 1.0F, 6.0F, 2.0F);
    CHECK_INT(works[0].ang.x, 0);
    CHECK_INT(works[0].ang.z, 0);
    CHECK_INT(works[0].flags, COLLISION_UNDER | COLLISION_ON_TOP);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_UNDER);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_BOTTOM | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_TOP);
    CHECK_STR(trace, "get:1,1 set:1,0@1,6,2");
}

TEST(a_tilted_boxs_top_takes_feet_within_3_below_it)
{
    tilted_setup(0);
    tilted(0.0F, 6.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_BOTTOM);
    tilted_setup(0);
    tilted(0.0F, 6.01F, 0.0F);
    CHECK(!touched());
    tilted_setup(0);
    tilted(0.0F, 3.01F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 6.0F);
    tilted_setup(0);
    tilted(0.0F, 3.0F, 0.0F);
    CHECK(!touched());
    CHECK_FLOAT(works[0].pos.y, 3.0F);
    /* within the box widened by the shape's depth, and deepened by it */
    tilted_setup(0);
    tilted(4.99F, 5.0F, 5.99F);
    CHECK_FLOAT(works[0].pos.y, 6.0F);
    tilted_setup(0);
    tilted(5.0F, 5.0F, 0.0F);
    CHECK(!(records[0].flags & COLLISION_HIT_BOTTOM));
    tilted_setup(0);
    tilted(0.0F, 5.0F, 6.0F);
    CHECK(!touched());
}

TEST(a_tilted_box_landing_with_a_kept_hit_or_unpushed)
{
    tilted_setup(0);
    records[0].flags = COLLISION_HIT_KEPT;
    tilted(0.0F, 5.0F, 0.0F);
    CHECK_PTR(records[0].hit, NULL);
    CHECK_FLOAT(works[0].pos.y, 6.0F);
    tilted_setup(0);
    theirs->push = 0;
    tilted(0.0F, 5.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 5.0F);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING);
    CHECK_STR(trace, "get:1,1 set:1,0@0,5,0");
}

TEST(a_shape_under_a_tilted_box_is_put_under_it)
{
    tilted_setup(0);
    tilted(1.0F, -9.0F, 2.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 1.0F, -10.0F, 2.0F);
    CHECK_INT(works[0].flags, COLLISION_UNDER);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_ON_TOP);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_TOP | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM);
    CHECK_STR(trace, "get:1,1 set:1,0@1,-10,2");
    /* a player on land stays put */
    tilted_setup(0);
    works[0].flags = PLAYER_ON_LAND;
    tilted(1.0F, -9.0F, 2.0F);
    CHECK_FLOAT(works[0].pos.y, -9.0F);
    CHECK_INT(works[0].flags, PLAYER_ON_LAND | COLLISION_UNDER);
}

TEST(a_tilted_boxs_bottom_takes_heads_within_3_above_it)
{
    tilted_setup(0);
    tilted(0.0F, -7.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_TOP);
    CHECK_FLOAT(works[0].pos.y, -10.0F);
    tilted_setup(0);
    tilted(0.0F, -10.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_TOP);
    CHECK_FLOAT(works[0].pos.y, -10.0F);
    tilted_setup(0);
    tilted(0.0F, -10.01F, 0.0F);
    CHECK(!touched());
    tilted_setup(0);
    tilted(0.0F, -6.99F, 0.0F);
    CHECK(!(records[0].flags & COLLISION_HIT_TOP));
    tilted_setup(0);
    tilted(4.99F, -9.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_TOP);
    tilted_setup(0);
    tilted(-5.0F, -9.0F, 0.0F);
    CHECK(!touched());
    /* the shape unpushed stays */
    tilted_setup(0);
    theirs->push = 0;
    tilted(0.0F, -9.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, -9.0F);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_TOP);
}

TEST(a_shape_beside_a_tilted_box_is_pushed_out_of_the_nearer_face)
{
    tilted_setup(0);
    tilted(4.0F, -2.0F, 0.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_KEPT |
                                    COLLISION_HIT_SIDE | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_SIDE);
    /* 0.3 of the way out to 0.999 of the grown face */
    CHECK_POINT(works[0].pos, 4.0F + 0.2985F, -2.0F, 0.0F);
    CHECK_STR(trace, "get:1,1 set:1,0@4.2985,-2,0");
    tilted_setup(0);
    tilted(-4.0F, -2.0F, 0.0F);
    CHECK_POINT(works[0].pos, -4.0F - 0.2985F, -2.0F, 0.0F);
    tilted_setup(0);
    tilted(0.0F, -2.0F, 4.0F);
    CHECK_POINT(works[0].pos, 0.0F, -2.0F, 4.0F + 0.5982F);
    tilted_setup(0);
    tilted(0.0F, -2.0F, -4.0F);
    CHECK_POINT(works[0].pos, 0.0F, -2.0F, -4.0F - 0.5982F);
}

TEST(a_tilted_boxs_side_band)
{
    /* x within the width and the radius, y from 5 below its middle to 3
     * above it */
    tilted_setup(0);
    tilted(4.99F, -2.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    tilted_setup(0);
    tilted(5.0F, -2.0F, 0.0F);
    CHECK(!touched());
    tilted_setup(0);
    tilted(-5.0F, -2.0F, 0.0F);
    CHECK(!touched());
    tilted_setup(0);
    tilted(0.0F, 0.99F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    tilted_setup(0);
    tilted(0.0F, 1.0F, 0.0F);
    CHECK(!touched());
    tilted_setup(0);
    tilted(0.0F, -6.99F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    tilted_setup(0);
    tilted(0.0F, -7.0F, 0.0F);
    CHECK(!(records[0].flags & COLLISION_HIT_SIDE));
}

TEST(a_tilted_boxs_side_pushes_a_player_on_land_across_only)
{
    /* tilted, the push out has a part along y. pinned from a run */
    tilted_setup(0x1000);
    tilted(3.0F, -2.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    CHECK_POINT(works[0].pos, 3.6162F, -1.7447F, 0.0F);
    tilted_setup(0x1000);
    works[0].flags = PLAYER_ON_LAND;
    tilted(3.0F, -2.0F, 0.0F);
    CHECK_POINT(works[0].pos, 3.6162F, -2.0F, 0.0F);
    /* unpushed, it stays */
    tilted_setup(0);
    theirs->push = 0;
    tilted(4.0F, -2.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.x, 4.0F);
    CHECK(records[0].flags & COLLISION_HIT_KEPT);
    CHECK_STR(trace, "get:1,1 set:1,0@4,-2,0");
}

TEST(a_box_tilted_a_quarter_trades_its_width_and_height)
{
    static const Angle tilts[] = {0x4000, 0xc000, 0x2000, 0x5fff};
    int i;

    for (i = 0; i < 2; i++) {
        tilted_setup(tilts[i]);
        theirs->radius = 6.0F;
        theirs->size_y = 4.0F;
        tilted(1.0F, 5.0F, 2.0F);
        CHECK_POINT(works[0].pos, 1.0F, 6.0F, 2.0F);
    }
    /* a half turn is a flat box too */
    tilted_setup(0x8000);
    tilted(1.0F, 5.0F, 2.0F);
    CHECK_POINT(works[0].pos, 1.0F, 6.0F, 2.0F);
    /* just short of three eighths of a turn it's 45 degrees past a half, a
     * steep slope the shape misses; at three eighths it's 45 short of
     * three quarters, its width and height traded. pinned from a run */
    tilted_setup((Angle)0x9fff);
    tilted(1.0F, 5.0F, 2.0F);
    CHECK(!touched());
    tilted_setup((Angle)0xa000);
    theirs->radius = 6.0F;
    theirs->size_y = 4.0F;
    tilted(1.0F, 5.0F, 2.0F);
    CHECK(records[0].flags & COLLISION_HIT_BOTTOM);
    CHECK_POINT(works[0].pos, 1.0F, 7.4853F, 2.0F);
}

TEST(a_tilted_boxs_top_slopes)
{
    /* tilted 22.5 degrees, the top over x = 1 stands at 6.9086, and takes
     * feet from 3 under it. pinned from a run */
    tilted_setup(0x1000);
    tilted(1.0F, 4.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_BOTTOM);
    CHECK_POINT(works[0].pos, 1.0F, 6.9086F, 0.0F);
    tilted_setup(0x1000);
    tilted(1.0F, 6.5F, 0.0F);
    CHECK_POINT(works[0].pos, 1.0F, 6.9086F, 0.0F);
    tilted_setup(0x1000);
    tilted(1.0F, 3.5F, 0.0F);
    CHECK(!touched());
    tilted_setup(0x1000);
    tilted(1.0F, 7.0F, 0.0F);
    CHECK(!touched());
    /* below, the side band, pushed out along the slope */
    tilted_setup(0x1000);
    tilted(1.0F, -4.0F, 0.0F);
    CHECK_POINT(works[0].pos, 2.3405F, -3.4447F, 0.0F);
    tilted_setup(0x1000);
    tilted(1.0F, -4.5F, 0.0F);
    CHECK_POINT(works[0].pos, -0.3753F, -5.0697F, 0.0F);
}

TEST(a_tilted_box_turns_with_its_task)
{
    tilted_setup(0);
    works[1].ang.y = 0x4000;
    theirs->size_z = 1.0F;
    tilted(0.0F, 5.0F, 4.5F);
    CHECK_FLOAT(works[0].pos.y, 6.0F);
    tilted_setup(0);
    works[1].ang.y = 0x4000;
    theirs->size_z = 1.0F;
    tilted(4.5F, 5.0F, 0.0F);
    CHECK(!touched());
    tilted_setup(0);
    theirs->flags |= SHAPE_IN_WORLD;
    works[1].ang.y = 0x4000;
    theirs->size_z = 1.0F;
    tilted(4.5F, 5.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 6.0F);
    tilted_setup(0);
    theirs->flags |= SHAPE_UNTURNED;
    works[1].ang.y = 0x4000;
    theirs->ang.y = 0x4000;
    theirs->size_z = 1.0F;
    tilted(0.0F, 5.0F, 4.5F);
    CHECK_FLOAT(works[0].pos.y, 6.0F);
}

TEST(a_tilted_box_sweeps_the_step)
{
    tilted_setup(0);
    set_point(&history, 0.0F, 20.0F, 0.0F);
    place(0, 0.0F, -20.0F, 0.0F);
    collide_sweep_rectangle2(&records[0], &records[1]);
    /* the point that lands is 5 up, and the rise to the top, 1, is added
     * to where the step ends: the shape is left at -19, under the box */
    CHECK(records[0].flags & COLLISION_HIT_BOTTOM);
    CHECK_FLOAT(works[0].pos.y, -19.0F);
    CHECK_INT(count_traced("set:"), 1);
    /* through the side across */
    tilted_setup(0);
    set_point(&history, -20.0F, -2.0F, 0.0F);
    place(0, 20.0F, -2.0F, 0.0F);
    collide_sweep_rectangle2(&records[0], &records[1]);
    /* the point at -2.5 is pushed 0.3 of the way out to -4.995, and that
     * push is added to the step's end: the shape goes on through, to
     * 19.25 */
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    CHECK_POINT(works[0].pos, 20.0F - (0.3F * 2.495F), -2.0F, 0.0F);
}

TEST(a_tilted_box_hurts)
{
    static const Float heights[] = {5.0F, -9.0F, -2.0F};
    int i;

    for (i = 0; i < 3; i++) {
        tilted_setup(0);
        theirs->flags |= SHAPE_HURTABLE;
        mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
        tilted(i == 2 ? 4.0F : 0.0F, heights[i], 0.0F);
        CHECK(theirs->levels & SHAPE_HURT);
    }
}

/* ---- a wall
 * ------------------------------------------------------------------ */

static void wall(Float from_x, Float from_z, Float x, Float y, Float z)
{
    set_point(&history, from_x, y, from_z);
    place(0, x, y, z);
    collide_sweep_wall(&records[0], &records[1]);
}

TEST(a_wall_pushes_a_shape_before_it_away)
{
    box_setup(SHAPE_WALL);
    wall(0.0F, 10.0F, 0.0F, 0.0F, 10.0F);
    /* by 0.06 of what's left of 50 past the radius */
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, 10.0F + (41.0F * 0.06F));
    CHECK_STR(trace, "get:1,1");
    /* no hit is noted */
    CHECK(!touched());
    CHECK_INT(records[0].flags, 0);
    box_setup(SHAPE_WALL);
    wall(0.0F, 1.0F, 0.0F, 0.0F, 1.0F);
    CHECK_FLOAT(works[0].pos.z, 4.0F);
    box_setup(SHAPE_WALL);
    wall(0.0F, 50.99F, 0.0F, 0.0F, 50.99F);
    CHECK_FLOAT(works[0].pos.z, 50.99F + (0.01F * 0.06F));
    box_setup(SHAPE_WALL);
    wall(0.0F, 51.0F, 0.0F, 0.0F, 51.0F);
    CHECK_FLOAT(works[0].pos.z, 51.0F);
}

TEST(a_wall_puts_a_shape_behind_it_before_it)
{
    box_setup(SHAPE_WALL);
    wall(0.0F, -10.0F, 0.0F, 0.5F, -10.0F);
    CHECK_POINT(works[0].pos, 0.0F, 0.5F, 1.1F);
    CHECK_STR(trace, "get:1,1 set:1,0@0,0.5,1.1");
    box_setup(SHAPE_WALL);
    wall(0.0F, 0.99F, 0.0F, 0.0F, 0.99F);
    CHECK_FLOAT(works[0].pos.z, 1.1F);
    box_setup(SHAPE_WALL);
    wall(0.0F, -49.99F, 0.0F, 0.0F, -49.99F);
    CHECK_FLOAT(works[0].pos.z, 1.1F);
    box_setup(SHAPE_WALL);
    wall(0.0F, -50.0F, 0.0F, 0.0F, -50.0F);
    CHECK_FLOAT(works[0].pos.z, -50.0F);
    CHECK_STR(trace, "get:1,1");
}

TEST(a_wall_reaches_its_width_and_height_and_the_shapes)
{
    static const Float misses[][2] = {
        {3.0F, 0.0F}, {-3.0F, 0.0F}, {0.0F, 3.0F}, {0.0F, -7.0F}};
    static const Float hits[][2] = {
        {2.99F, 0.0F}, {-2.99F, 0.0F}, {0.0F, 2.99F}, {0.0F, -6.99F}};
    int i;

    for (i = 0; i < 4; i++) {
        box_setup(SHAPE_WALL);
        wall(misses[i][0], 10.0F, misses[i][0], misses[i][1], 10.0F);
        CHECK_FLOAT(works[0].pos.z, 10.0F);
        box_setup(SHAPE_WALL);
        wall(hits[i][0], 10.0F, hits[i][0], hits[i][1], 10.0F);
        CHECK(works[0].pos.z > 10.0F);
    }
}

TEST(a_wall_turns_with_its_task)
{
    box_setup(SHAPE_WALL);
    works[1].ang.y = 0x4000;
    wall(10.0F, 0.0F, 10.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 10.0F + (41.0F * 0.06F), 0.0F, 0.0F);
    box_setup(SHAPE_WALL);
    works[1].ang.y = 0x2000;
    theirs->ang.y = 0x2000;
    wall(10.0F, 0.0F, 10.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 10.0F + (41.0F * 0.06F), 0.0F, 0.0F);
    box_setup(SHAPE_WALL | SHAPE_IN_WORLD);
    works[1].ang.y = 0x4000;
    wall(0.0F, 10.0F, 0.0F, 0.0F, 10.0F);
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, 10.0F + (41.0F * 0.06F));
    box_setup(SHAPE_WALL | SHAPE_UNTURNED);
    works[1].ang.y = 0x4000;
    theirs->ang.y = 0x4000;
    wall(10.0F, 0.0F, 10.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 10.0F + (41.0F * 0.06F), 0.0F, 0.0F);
}

TEST(a_wall_takes_the_first_point_of_a_step_within_its_reach)
{
    box_setup(SHAPE_WALL);
    wall(0.0F, 100.0F, 0.0F, 0.0F, -100.0F);
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, 50.0F + (1.0F * 0.06F));
    /* a step that ends past it, from behind, comes back */
    box_setup(SHAPE_WALL);
    wall(0.0F, -100.0F, 0.0F, 0.0F, -60.0F);
    CHECK_FLOAT(works[0].pos.z, -60.0F);
}

/* ---- a bound
 * ----------------------------------------------------------------- */

static void bound(Float x, Float y, Float z)
{
    place(0, x, y, z);
    collide_bound(&records[0], &records[1]);
}

TEST(a_bound_pulls_a_shape_back_inside)
{
    box_setup(SHAPE_BOUND);
    theirs->radius = 10.0F;
    bound(12.0F, 50.0F, 0.0F);
    /* 3 out, back by 0.7 of 3.1 */
    CHECK_POINT(works[0].pos, 12.0F - 2.17F, 50.0F, 0.0F);
    CHECK(!touched());
    CHECK_INT(records[0].flags, 0);
    box_setup(SHAPE_BOUND);
    theirs->radius = 10.0F;
    bound(0.0F, 0.0F, -12.0F);
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, -12.0F + 2.17F);
    box_setup(SHAPE_BOUND);
    theirs->radius = 10.0F;
    bound(-6.0F, 0.0F, 8.0F);
    /* 1 out, back by 0.7 of 1.1 */
    CHECK_POINT(works[0].pos, -6.0F + (0.6F * 0.77F), 0.0F,
                8.0F - (0.8F * 0.77F));
}

TEST(a_bound_leaves_a_shape_inside)
{
    box_setup(SHAPE_BOUND);
    theirs->radius = 10.0F;
    bound(9.0F, 0.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.x, 9.0F);
    bound(0.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, 0.0F);
    bound(9.01F, 0.0F, 0.0F);
    CHECK(works[0].pos.x < 9.0F);
}

TEST(a_bound_smaller_than_the_shape_pushes_its_center_along_z)
{
    box_setup(SHAPE_BOUND);
    theirs->radius = 0.5F;
    bound(0.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, -0.1F * 0.6F * 0.7F);
}

TEST(a_bound_has_its_center)
{
    box_setup(SHAPE_BOUND | SHAPE_IN_WORLD);
    theirs->radius = 10.0F;
    set_point(&theirs->center, 100.0F, 0.0F, 0.0F);
    bound(100.0F, 0.0F, 9.0F);
    CHECK_FLOAT(works[0].pos.z, 9.0F);
    bound(100.0F, 0.0F, 12.0F);
    CHECK_FLOAT(works[0].pos.z, 12.0F - 2.17F);
}

/* ---- the same anywhere ------------------------------------------------------
 */

extern Sint32 _stack_size_;

enum box_kind {
    BOX_SPHERE,
    BOX_LAND,
    BOX_SWEEP,
    BOX_TILTED,
    BOX_WALL,
    BOX_BOUND
};

struct box_case {
    enum box_kind kind;
    Float x;
    Float y;
    Float z;
    /* the history, for a sweep or a wall; a tilted box takes the place */
    Float fx;
    Float fy;
    Float fz;
    Uint32 flags;
    Angle tilt;
    /* the box's task's turn and its own */
    Angle turn;
    Angle ang;
};

/* each kind's touches: on top, under, across, turned, apart */
static const struct box_case box_cases[] = {
    {BOX_SPHERE, 0.0F, 0.0F, 4.5F, 0, 0, 0, 0, 0, 0x4000, 0},
    {BOX_SPHERE, 2.5F, 1.0F, 3.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_SPHERE, -4.5F, 0.0F, 0.0F, 0, 0, 0, 0, 0, 0x2000, 0x2000},
    {BOX_SPHERE, 9.0F, 0.0F, 0.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_LAND, 1.0F, 2.5F, 1.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_LAND, 1.0F, -3.0F, 1.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_LAND, 2.5F, -0.5F, 1.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_LAND, 1.0F, -0.5F, 5.5F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_LAND, 5.5F, -0.5F, 0.5F, 0, 0, 0, 0, 0, 0x4000, 0},
    {BOX_LAND, 0.5F, -0.5F, 3.5F, 0, 0, 0, 0, 0, 0x2000, 0},
    {BOX_LAND, 2.5F, -10.0F, 0.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_SWEEP, 0.0F, -10.0F, 0.0F, 0.0F, 10.0F, 0.0F, COLLISION_TOUCHING, 0, 0,
     0},
    {BOX_SWEEP, 0.0F, 10.0F, 0.0F, 0.0F, -21.0F, 0.0F, 0, 0, 0, 0},
    {BOX_SWEEP, 10.0F, -1.5F, 0.0F, -10.0F, -1.5F, 0.0F, 0, 0, 0, 0},
    {BOX_SWEEP, 1.0F, -1.5F, 10.0F, 1.0F, -1.5F, -10.0F, 0, 0, 0x4000, 0},
    {BOX_SWEEP, 10.0F, 20.0F, 0.0F, -10.0F, 20.0F, 0.0F, 0, 0, 0, 0},
    {BOX_TILTED, 1.0F, 5.0F, 2.0F, 0, 0, 0,
     COLLISION_TOUCHING | COLLISION_UNDER, 0, 0, 0},
    {BOX_TILTED, 1.0F, -9.0F, 2.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_TILTED, 4.0F, -2.0F, 0.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_TILTED, -4.0F, -2.0F, 0.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_TILTED, 0.0F, -2.0F, 4.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_TILTED, 0.0F, -2.0F, -4.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_TILTED, 1.0F, 4.0F, 0.0F, 0, 0, 0, 0, 0x1000, 0, 0},
    {BOX_TILTED, 3.0F, -2.0F, 0.0F, 0, 0, 0, PLAYER_ON_LAND, 0x1000, 0, 0},
    {BOX_TILTED, 1.0F, -4.0F, 0.0F, 0, 0, 0, 0, 0x1000, 0, 0},
    {BOX_TILTED, 4.5F, 5.0F, 0.0F, 0, 0, 0, 0, 0, 0x4000, 0},
    {BOX_TILTED, 0.0F, 20.0F, 0.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_WALL, 0.0F, 0.0F, 10.0F, 0.0F, 0.0F, 10.0F, 0, 0, 0, 0},
    {BOX_WALL, 0.0F, 0.5F, -10.0F, 0.0F, 0.5F, -10.0F, 0, 0, 0, 0},
    {BOX_WALL, 10.0F, 0.0F, 0.0F, 10.0F, 0.0F, 0.0F, 0, 0, 0x4000, 0},
    {BOX_WALL, 0.0F, 0.0F, 60.0F, 0.0F, 0.0F, 60.0F, 0, 0, 0, 0},
    {BOX_BOUND, 12.0F, 50.0F, 0.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_BOUND, 3.0F, 0.0F, 4.0F, 0, 0, 0, 0, 0, 0, 0},
    {BOX_BOUND, -8.0F, 0.0F, 7.0F, 0, 0, 0, 0, 0, 0, 0},
};

#define BOX_CASES ((int)(sizeof box_cases / sizeof box_cases[0]))

struct box_outcome {
    Float result;
    NJS_POINT3 pos;
    NJS_POINT3 other_pos;
    Uint32 work_flags;
    Uint32 other_work_flags;
    Uint32 flags;
    Uint32 other_flags;
    Angle ang_x;
    Angle ang_z;
    Bool touched;
};

static Sint32 box_debug_hidden = -1;

static struct box_outcome box_run(const struct box_case *c, Float ox, Float oy,
                                  Float oz)
{
    static const Uint32 kinds[] = {SHAPE_RECTANGLE, SHAPE_RECTANGLE,
                                   SHAPE_RECTANGLE, SHAPE_RECTANGLE2,
                                   SHAPE_WALL,      SHAPE_BOUND};
    struct box_outcome out;

    if (c->kind == BOX_TILTED) {
        tilted_setup(c->tilt);
    } else {
        box_setup(kinds[c->kind]);
    }
    if (c->kind == BOX_BOUND) {
        theirs->radius = 10.0F;
    }
    works[0].flags = c->flags;
    works[1].ang.y = c->turn;
    theirs->ang.y = c->ang;
    debug_hidden = box_debug_hidden;
    place(1, ox, oy, oz);
    place(0, c->x + ox, c->y + oy, c->z + oz);
    works[0].ang.x = 0x100;
    works[0].ang.z = 0x200;
    set_point(&history, c->fx + ox, c->fy + oy, c->fz + oz);
    out.result = 0.0F;
    switch (c->kind) {
    case BOX_SPHERE:
        out.result = collide_sphere_rectangle(&records[0], &records[1]);
        break;
    case BOX_LAND:
        collide_land_rectangle(&records[0], &records[1]);
        break;
    case BOX_SWEEP:
        collide_sweep_rectangle(&records[0], &records[1]);
        break;
    case BOX_TILTED:
        set_point(&history, c->x + ox, c->y + oy, c->z + oz);
        collide_sweep_rectangle2(&records[0], &records[1]);
        break;
    case BOX_WALL:
        collide_sweep_wall(&records[0], &records[1]);
        break;
    default:
        collide_bound(&records[0], &records[1]);
        break;
    }
    out.pos.x = works[0].pos.x - ox;
    out.pos.y = works[0].pos.y - oy;
    out.pos.z = works[0].pos.z - oz;
    out.other_pos.x = works[1].pos.x - ox;
    out.other_pos.y = works[1].pos.y - oy;
    out.other_pos.z = works[1].pos.z - oz;
    out.work_flags = works[0].flags;
    out.other_work_flags = works[1].flags;
    out.flags = records[0].flags;
    out.other_flags = records[1].flags;
    out.ang_x = works[0].ang.x;
    out.ang_z = works[0].ang.z;
    out.touched = touched();
    return out;
}

#define CHECK_SAME_POINT(a, b)                                                 \
    do {                                                                       \
        CHECK_NEAR((a).x, (b).x, 0.002F);                                      \
        CHECK_NEAR((a).y, (b).y, 0.002F);                                      \
        CHECK_NEAR((a).z, (b).z, 0.002F);                                      \
    } while (0)

/* moving the shape, the box and the history alike moves every outcome with
 * them */
TEST(every_box_check_is_the_same_wherever_the_two_are)
{
    static const Float offsets[][3] = {
        {7.0F, -3.0F, 5.0F}, {-11.0F, 4.0F, -6.0F}, {0.0F, 9.0F, 0.0F}};
    int i;
    int o;

    for (i = 0; i < BOX_CASES; i++) {
        struct box_outcome here = box_run(&box_cases[i], 0.0F, 0.0F, 0.0F);

        CHECK_INT(_stack_size_, 1);
        for (o = 0; o < 3; o++) {
            struct box_outcome there = box_run(&box_cases[i], offsets[o][0],
                                               offsets[o][1], offsets[o][2]);

            CHECK_NEAR(there.result, here.result,
                       0.002F + fabsf(here.result) * 0.0005F);
            CHECK_SAME_POINT(there.pos, here.pos);
            CHECK_SAME_POINT(there.other_pos, here.other_pos);
            CHECK_INT(there.work_flags, here.work_flags);
            CHECK_INT(there.other_work_flags, here.other_work_flags);
            CHECK_INT(there.flags, here.flags);
            CHECK_INT(there.other_flags, here.other_flags);
            CHECK_INT(there.ang_x, here.ang_x);
            CHECK_INT(there.ang_z, here.ang_z);
            CHECK_INT(there.touched, here.touched);
        }
    }
}

/* ---- the debug ------------------------------------------------------------
 */

void njSimpleDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 origin;

    (void)object;
    njCalcPoint(NULL, &zero, &origin);
    add("draw@%g,%g,%g", roundf(origin.x * 100.0F) / 100.0F + 0.0F,
        roundf(origin.y * 100.0F) / 100.0F + 0.0F,
        roundf(origin.z * 100.0F) / 100.0F + 0.0F);
}

/* the box is drawn where it stands, a wall 10 before its task and turned
 * with it, a bound as lines; and each check says how the shape touched */
TEST(with_the_debug_on_a_box_check_draws_the_box_and_says_how_it_touched)
{
    static const char *const expected[] = {
        "draw@2,1,-1",
        "draw@2,1,-1",
        "draw@2,1,-1",
        "draw@2,1,-1",
        "draw@2,1,-1 print:a000f:UP",
        "draw@2,1,-1 print:a000f:DOWN",
        "draw@2,1,-1 print:a000f:PUSHOUT print:a0010:SIDE",
        "draw@2,1,-1 print:a000f:PUSHOUT print:a0010:SIDE",
        "draw@2,1,-1 print:a000f:PUSHOUT print:a0010:SIDE",
        "draw@2,1,-1 print:a000f:PUSHOUT print:a0010:SIDE",
        "draw@2,1,-1",
        "get:1,1 draw@2,1,-1 print:a000f:UP set:1,0@2,3.99,-1",
        "get:1,1 draw@2,1,-1 print:a000f:DOWN set:1,0@2,-3.99,-1",
        "get:1,1 draw@2,1,-1 print:a000f:PUSHOUT print:a000f:SIDE "
        "set:1,0@-0.997,-0.5,-1",
        "get:1,1 draw@2,1,-1 print:a000f:PUSHOUT print:a000f:SIDE "
        "set:1,0@3,-0.5,-3.999",
        "get:1,1 draw@2,1,-1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 UPPER!! set:1,0@3,7,1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 LOWER!! set:1,0@3,-9,1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 SIDE!! print:140010:FACE "
        "4 set:1,0@6.2985,-1,-1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 SIDE!! print:140010:FACE "
        "2 set:1,0@-2.2985,-1,-1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 SIDE!! print:140010:FACE "
        "1 set:1,0@2,-1,3.5982",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 SIDE!! print:140010:FACE "
        "3 set:1,0@2,-1,-5.5982",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 UPPER!! "
        "set:1,0@3,7.90857,-1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 SIDE!! print:140010:FACE "
        "4 set:1,0@5.61624,-1,-1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 SIDE!! print:140010:FACE "
        "4 set:1,0@4.3405,-2.44475,-1",
        "get:1,1 draw@2,1,-1 print:14000f:RECTANGLE2 UPPER!! set:1,0@6.5,7,-1",
        "get:1,1 draw@2,1,-1",
        "get:1,1 draw@2,1,9 draw@2,3.12,16.88 draw@2,-1.12,16.88 draw@2,1,-1",
        "get:1,1 draw@2,1,9 draw@2,3.12,16.88 draw@2,-1.12,16.88 draw@2,1,-1 "
        "set:1,0@2,1.5,0.1",
        "get:1,1 draw@12,1,-1 draw@19.88,3.12,-1 draw@19.88,-1.12,-1 "
        "draw@2,1,-1",
        "get:1,1 draw@2,1,9 draw@2,3.12,16.88 draw@2,-1.12,16.88 draw@2,1,-1",
        "",
        "",
        "",
    };
    int i;

    CHECK_INT((int)(sizeof expected / sizeof expected[0]), BOX_CASES);
    for (i = 0; i < BOX_CASES; i++) {
        long long lines = stub_calls("draw_line_v");

        box_debug_hidden = -1;
        box_run(&box_cases[i], 2.0F, 1.0F, -1.0F);
        CHECK(strstr(trace, "draw@") == NULL);
        CHECK(strstr(trace, "print:") == NULL);
        CHECK_INT(stub_calls("draw_line_v"), lines);
        box_debug_hidden = 0;
        box_run(&box_cases[i], 2.0F, 1.0F, -1.0F);
        CHECK_STR(trace, expected[i]);
        if (box_cases[i].kind == BOX_BOUND) {
            CHECK(stub_calls("draw_line_v") > lines);
        } else {
            CHECK_INT(stub_calls("draw_line_v"), lines);
        }
        CHECK_INT(_stack_size_, 1);
    }
    box_debug_hidden = -1;
}

/* what each case leaves, as the checks gave it: the result, both places
 * and the four flags. the cases above check the reasons; this keeps every
 * case's outcome from drifting */
TEST(each_box_case_leaves_what_it_did)
{
    static const struct {
        Float result;
        NJS_POINT3 pos;
        NJS_POINT3 other_pos;
        Uint32 work_flags;
        Uint32 other_work_flags;
        Uint32 flags;
        Uint32 other_flags;
    } kept[] = {
        {100.0000F,
         {0.0000F, 0.0000F, 4.5000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {100.0000F,
         {2.5000F, 1.0000F, 3.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x4002,
         0x2},
        {100.0000F,
         {-4.5000F, 0.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x4002,
         0x2},
        {100.0000F,
         {9.0000F, 0.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {1.0000F, 2.9900F, 1.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x28,
         0x18,
         0x92,
         0x6},
        {0.0000F,
         {1.0000F, -4.9900F, 1.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x18,
         0x28,
         0x86,
         0x12},
        {0.0000F,
         {2.9990F, -0.5000F, 1.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {1.0000F, -0.5000F, 5.9940F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {5.9940F, -0.5000F, 0.5000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {-0.1192F, -0.5000F, 4.1192F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {2.5000F, -10.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {0.0000F, 2.9900F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0x92,
         0x6},
        {0.0000F,
         {0.0000F, -4.9900F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x10,
         0x28,
         0x86,
         0x12},
        {0.0000F,
         {-2.9970F, -1.5000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {1.0000F, -1.5000F, -2.9990F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {10.0000F, 20.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {1.0000F, 6.0000F, 2.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x30,
         0x18,
         0x92,
         0x6},
        {0.0000F,
         {1.0000F, -10.0000F, 2.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x10,
         0x28,
         0x86,
         0x12},
        {0.0000F,
         {4.2985F, -2.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {-4.2985F, -2.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {0.0000F, -2.0000F, 4.5982F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {0.0000F, -2.0000F, -4.5982F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {1.0000F, 6.9086F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0x92,
         0x6},
        {0.0000F,
         {3.6162F, -2.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x9,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {2.3405F, -3.4447F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x408a,
         0xa},
        {0.0000F,
         {4.5000F, 6.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0x92,
         0x6},
        {0.0000F,
         {0.0000F, 20.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {0.0000F, 0.0000F, 12.4600F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {0.0000F, 0.5000F, 1.1000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {12.4600F, 0.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {0.0000F, 0.0000F, 60.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {9.8300F, 50.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {3.0000F, 0.0000F, 4.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {0.0000F,
         {-7.0886F, 0.0000F, 6.2025F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
    };
    int i;

    CHECK_INT((int)(sizeof kept / sizeof kept[0]), (int)(BOX_CASES));
    for (i = 0; i < (int)(sizeof kept / sizeof kept[0]); i++) {
        struct box_outcome o = box_run(&box_cases[i], 0.0F, 0.0F, 0.0F);

        CHECK_NEAR(o.result, kept[i].result, 0.001F);
        CHECK_SAME_POINT(o.pos, kept[i].pos);
        CHECK_SAME_POINT(o.other_pos, kept[i].other_pos);
        CHECK_INT(o.work_flags, kept[i].work_flags);
        CHECK_INT(o.other_work_flags, kept[i].other_work_flags);
        CHECK_INT(o.flags, kept[i].flags);
        CHECK_INT(o.other_flags, kept[i].other_flags);
    }
}
