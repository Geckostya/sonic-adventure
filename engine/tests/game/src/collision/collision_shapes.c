/* src/collision/collision.c's checks of one shape against another: two
 * spheres, a standing shape on, under or beside a cylinder, a sphere in a
 * cylinder, two cylinders, the way a shape's top faces, a sphere against a
 * cylinder2's side and its ends, a sphere against a capsule's side and its
 * two end spheres, and the two checks of capsules that do nothing. each
 * case sets record 0, an enemy, against record 1, an object, each with one
 * shape that pushes every group */
#include "collision/collision.c"

#include "collision_fakes.h"

static struct collision_shape *mine;
static struct collision_shape *theirs;

static void pair_setup(Uint32 kind, Float radius, Float size_y, Float size_z,
                       Uint32 other_kind, Float other_radius,
                       Float other_size_y, Float other_size_z)
{
    collision_setup();
    record(0, COLLISION_ENEMY, 1);
    record(1, COLLISION_OBJECT, 1);
    mine = shape_of(0, 0, kind, radius, size_y, size_z);
    theirs =
        shape_of(1, 0, other_kind, other_radius, other_size_y, other_size_z);
    mine->push = PUSH_ALL;
    theirs->push = PUSH_ALL;
}

/* neither may push the other */
static void no_pushes(void)
{
    mine->push = 0;
    theirs->push = 0;
}

static Bool touched(void)
{
    return records[0].hit == &records[1] && records[1].hit == &records[0];
}

/* ---- two spheres ------------------------------------------------------------
 */

static Float spheres(Float x, Float y, Float z)
{
    place(0, x, y, z);
    return collide_sphere_sphere(&records[0], &records[1]);
}

TEST(spheres_apart_dont_touch)
{
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 2.0F, 0.0F, 0.0F);
    CHECK_FLOAT(spheres(5.0F, 0.0F, 0.0F), 25.0F);
    CHECK(!touched());
    CHECK_INT(records[0].flags, 0);
    CHECK_INT(records[1].flags, 0);
    CHECK_POINT(works[0].pos, 5.0F, 0.0F, 0.0F);
    /* touching at a point is apart */
    CHECK_FLOAT(spheres(0.0F, 0.0F, 4.0F), 16.0F);
    CHECK(!touched());
}

TEST(touching_spheres_push_each_other_out_by_the_overlap)
{
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 1.5F, 0.0F, 0.0F);
    place(1, 10.0F, 0.0F, 0.0F);
    CHECK_FLOAT(spheres(13.0F, 0.0F, 0.0F), 9.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_PUSHED);
    /* each moves the whole overlap of 0.5 */
    CHECK_POINT(works[0].pos, 13.5F, 0.0F, 0.0F);
    CHECK_POINT(works[1].pos, 9.5F, 0.0F, 0.0F);
}

TEST(touching_spheres_push_along_the_line_between_them)
{
    pair_setup(SHAPE_SPHERE, 4.0F, 0.0F, 0.0F, SHAPE_SPHERE, 2.0F, 0.0F, 0.0F);
    spheres(0.0F, 3.0F, 4.0F);
    /* 5 apart, 1 inside */
    CHECK_POINT(works[0].pos, 0.0F, 3.6F, 4.8F);
    CHECK_POINT(works[1].pos, 0.0F, -0.6F, -0.8F);
    /* the shapes' own centers count */
    pair_setup(SHAPE_SPHERE, 4.0F, 0.0F, 0.0F, SHAPE_SPHERE, 2.0F, 0.0F, 0.0F);
    set_point(&mine->center, 0.0F, 3.0F, 0.0F);
    set_point(&theirs->center, 0.0F, 0.0F, -4.0F);
    spheres(0.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 0.6F, 0.8F);
    CHECK_POINT(works[1].pos, 0.0F, -0.6F, -0.8F);
}

TEST(spheres_on_one_center_push_a_tenth_of_the_overlap_along_z)
{
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 3.0F, 0.0F, 0.0F);
    place(1, 1.0F, 1.0F, 1.0F);
    CHECK_FLOAT(spheres(1.0F, 1.0F, 1.0F), 0.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 1.0F, 1.0F, 1.5F);
    CHECK_POINT(works[1].pos, 1.0F, 1.0F, 0.5F);
}

TEST(a_sphere_moves_only_when_it_may_be_pushed)
{
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 2.0F, 0.0F, 0.0F);
    theirs->push = 0;
    spheres(3.0F, 0.0F, 0.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 3.0F, 0.0F, 0.0F);
    CHECK_POINT(works[1].pos, -1.0F, 0.0F, 0.0F);
    CHECK_INT(records[0].flags, COLLISION_HIT);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_PUSHED);
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 2.0F, 0.0F, 0.0F);
    mine->push = 0;
    spheres(3.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 4.0F, 0.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
}

TEST(a_player_against_another_kind_pushes_through_y_too)
{
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 3.0F, 0.0F, 0.0F);
    records[0].kind = COLLISION_PLAYER;
    spheres(0.0F, 3.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 5.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, -2.0F, 0.0F);
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 3.0F, 0.0F, 0.0F);
    records[1].kind = COLLISION_PLAYER;
    spheres(0.0F, 3.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 5.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, -2.0F, 0.0F);
}

TEST(touching_spheres_hurt)
{
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE | SHAPE_HURTABLE,
               2.0F, 0.0F, 0.0F);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    spheres(3.0F, 0.0F, 0.0F);
    CHECK(theirs->levels & SHAPE_HURT);
    CHECK(works[1].flags & COLLISION_DAMAGED);
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE | SHAPE_HURTABLE,
               2.0F, 0.0F, 0.0F);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    spheres(4.0F, 0.0F, 0.0F);
    CHECK_INT(theirs->levels & SHAPE_HURT, 0);
}

/* ---- standing on, under and beside a cylinder -------------------------------
 */

/* record 0 stands 10 tall, 2 across and 1 deep for landing; the cylinder
 * is 3 across and 8 tall about the origin: its top at 4, its bottom at -4 */
static void stand_setup(void)
{
    pair_setup(SHAPE_CYLINDER, 2.0F, 5.0F, 1.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
}

static Float stand(Float x, Float y, Float z)
{
    place(0, x, y, z);
    works[0].ang.x = 0x100;
    works[0].ang.z = 0x200;
    return collide_standing_cylinder(&records[0], &records[1]);
}

TEST(a_shape_landing_on_a_cylinder_stands_on_its_top)
{
    stand_setup();
    CHECK_FLOAT(stand(1.0F, 3.0F, 0.0F), 1.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 1.0F, 3.99F, 0.0F);
    CHECK_INT(works[0].ang.x, 0);
    CHECK_INT(works[0].ang.z, 0);
    CHECK_INT(works[0].flags, COLLISION_ON_TOP);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_UNDER);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_BOTTOM | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_TOP);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
}

TEST(a_shape_lands_within_3_and_a_half_below_the_top)
{
    stand_setup();
    stand(0.0F, 0.51F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 3.99F);
    stand_setup();
    stand(0.0F, 0.5F, 0.0F);
    CHECK(!(records[0].flags & COLLISION_HIT_BOTTOM));
    stand_setup();
    stand(0.0F, 3.99F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 3.99F);
    stand_setup();
    stand(0.0F, 4.0F, 0.0F);
    CHECK(!touched());
    CHECK_INT(records[0].flags, 0);
    CHECK_FLOAT(works[0].pos.y, 4.0F);
}

TEST(a_shape_lands_within_the_cylinder_and_its_depth)
{
    stand_setup();
    stand(0.0F, 3.0F, 3.9F);
    CHECK_FLOAT(works[0].pos.y, 3.99F);
    /* at 4 across it's past the cylinder's 3 and its own 1, but within its
     * 2 of the side: too high for a side */
    stand_setup();
    stand(0.0F, 3.0F, 4.0F);
    CHECK(!touched());
    CHECK_FLOAT(works[0].pos.y, 3.0F);
    /* depth, not radius */
    stand_setup();
    mine->size_z = 2.0F;
    stand(0.0F, 3.0F, 4.9F);
    CHECK_FLOAT(works[0].pos.y, 3.99F);
}

TEST(a_shape_already_hit_lands_without_a_new_hit)
{
    stand_setup();
    records[0].hit = &records[2];
    stand(1.0F, 3.0F, 0.0F);
    CHECK_PTR(records[0].hit, &records[2]);
    CHECK_PTR(records[1].hit, NULL);
    CHECK_INT(records[1].flags, 0);
    CHECK_INT(works[1].flags, 0);
    CHECK_INT(records[0].flags, COLLISION_HIT_BOTTOM | COLLISION_PUSHED);
    CHECK_FLOAT(works[0].pos.y, 3.99F);
    CHECK_INT(works[0].flags, COLLISION_ON_TOP);
}

TEST(a_shape_that_mayn_t_be_pushed_lands_in_place)
{
    stand_setup();
    theirs->push = 0;
    works[0].flags = COLLISION_UNDER;
    stand(1.0F, 3.0F, 0.0F);
    CHECK(touched());
    CHECK_FLOAT(works[0].pos.y, 3.0F);
    CHECK_INT(works[0].ang.x, 0x100);
    CHECK_INT(works[0].flags, COLLISION_UNDER | COLLISION_TOUCHING);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM);
}

TEST(a_shape_bumping_a_cylinders_bottom_is_put_under_it)
{
    stand_setup();
    CHECK_FLOAT(stand(1.0F, -13.5F, 2.0F), 5.0F);
    CHECK(touched());
    /* its top 0.01 under the bottom */
    CHECK_POINT(works[0].pos, 1.0F, -13.99F, 2.0F);
    CHECK_INT(works[0].ang.x, 0x100);
    CHECK_INT(works[0].flags, COLLISION_UNDER);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_ON_TOP);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_TOP | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM);
    /* not pushed, it stays */
    stand_setup();
    theirs->push = 0;
    stand(1.0F, -13.5F, 2.0F);
    CHECK_FLOAT(works[0].pos.y, -13.5F);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING);
}

TEST(a_shape_bumps_within_2_under_the_bottom)
{
    stand_setup();
    stand(0.0F, -14.0F, 0.0F);
    CHECK(!touched());
    stand_setup();
    stand(0.0F, -13.99F, 0.0F);
    CHECK(touched());
    CHECK_FLOAT(works[0].pos.y, -13.99F);
    stand_setup();
    stand(0.0F, -12.01F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_TOP);
    stand_setup();
    stand(0.0F, -12.0F, 0.0F);
    CHECK(!(records[0].flags & COLLISION_HIT_TOP));
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    /* within both radii only */
    stand_setup();
    stand(0.0F, -13.5F, 5.0F);
    CHECK(!touched());
    stand_setup();
    stand(0.0F, -13.5F, 4.99F);
    CHECK(touched());
}

TEST(a_shape_beside_a_cylinder_is_pushed_out_of_its_side)
{
    stand_setup();
    CHECK_FLOAT(stand(3.0F, -10.0F, 0.0F), 9.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_SIDE | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_SIDE);
    /* 2 inside: out by 0.7 of 2 less a tenth */
    CHECK_POINT(works[0].pos, 3.0F + (1.9F * 0.7F), -10.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING);
    stand_setup();
    stand(-1.8F, -10.0F, 2.4F);
    CHECK_POINT(works[0].pos, -1.8F - (0.6F * 1.9F * 0.7F), -10.0F,
                2.4F + (0.8F * 1.9F * 0.7F));
}

TEST(a_shape_on_a_cylinders_axis_is_pushed_along_z)
{
    stand_setup();
    stand(0.0F, -10.0F, 0.0F);
    /* 5 inside: a tenth of 4.9 by 0.7 */
    CHECK_POINT(works[0].pos, 0.0F, -10.0F, 0.1F * 4.9F * 0.7F);
}

TEST(a_shape_is_beside_from_5_below_the_top_to_the_bottom)
{
    stand_setup();
    stand(3.0F, -1.0F, 0.0F);
    CHECK(!touched());
    CHECK_INT(records[0].flags, 0);
    stand_setup();
    stand(3.0F, -1.01F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    /* its top above the bottom, and more than 2 above it */
    stand_setup();
    stand(3.0F, -14.0F, 0.0F);
    CHECK(!touched());
    stand_setup();
    stand(3.0F, -11.99F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_SIDE);
    /* not pushed, it stays */
    stand_setup();
    theirs->push = 0;
    stand(3.0F, -10.0F, 0.0F);
    CHECK(touched());
    CHECK_FLOAT(works[0].pos.x, 3.0F);
}

TEST(a_standing_shape_hurts_and_is_hurt)
{
    static const Float heights[] = {3.0F, -13.5F, -10.0F};
    int i;

    for (i = 0; i < 3; i++) {
        stand_setup();
        theirs->flags |= SHAPE_HURTABLE;
        mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
        stand(1.0F, heights[i], 0.0F);
        CHECK(theirs->levels & SHAPE_HURT);
    }
}

TEST(a_standing_shapes_center_is_its_tasks_feet)
{
    /* its own center counts for nothing, the cylinder's does */
    stand_setup();
    set_point(&mine->center, 50.0F, 50.0F, 50.0F);
    set_point(&theirs->center, 0.0F, 10.0F, 0.0F);
    stand(1.0F, 13.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 13.99F);
}

/* ---- a sphere in a cylinder -----------------------------------------------
 */

static Float sphere_in(Float x, Float y, Float z)
{
    place(0, x, y, z);
    return collide_sphere_cylinder(&records[0], &records[1]);
}

TEST(a_sphere_touches_a_cylinder_within_its_height_and_radius)
{
    pair_setup(SHAPE_SPHERE, 1.0F, 0.0F, 0.0F, SHAPE_CYLINDER, 2.0F, 4.0F,
               0.0F);
    CHECK_FLOAT(sphere_in(2.0F, 4.5F, 0.0F), 4.0F);
    CHECK(touched());
    /* nothing moves, and only the hit is noted */
    CHECK_POINT(works[0].pos, 2.0F, 4.5F, 0.0F);
    CHECK_INT(records[0].flags, COLLISION_HIT);
    CHECK_INT(records[1].flags, COLLISION_HIT);
}

TEST(a_sphere_misses_a_cylinder_past_its_edges)
{
    static const Float misses[][3] = {{0.0F, 5.0F, 0.0F},
                                      {0.0F, -5.0F, 0.0F},
                                      {3.0F, 0.0F, 0.0F},
                                      {0.0F, 0.0F, -3.0F}};
    static const Float hits[][3] = {{0.0F, 4.99F, 0.0F},
                                    {0.0F, -4.99F, 0.0F},
                                    {2.99F, 0.0F, 0.0F},
                                    {0.0F, 0.0F, -2.99F}};
    int i;

    for (i = 0; i < 4; i++) {
        pair_setup(SHAPE_SPHERE, 1.0F, 0.0F, 0.0F, SHAPE_CYLINDER, 2.0F, 4.0F,
                   0.0F);
        sphere_in(misses[i][0], misses[i][1], misses[i][2]);
        CHECK(!touched());
        pair_setup(SHAPE_SPHERE, 1.0F, 0.0F, 0.0F, SHAPE_CYLINDER, 2.0F, 4.0F,
                   0.0F);
        sphere_in(hits[i][0], hits[i][1], hits[i][2]);
        CHECK(touched());
    }
}

TEST(a_sphere_in_a_cylinder_counts_both_centers)
{
    pair_setup(SHAPE_SPHERE, 1.0F, 0.0F, 0.0F, SHAPE_CYLINDER, 2.0F, 4.0F,
               0.0F);
    set_point(&mine->center, 0.0F, 20.0F, 0.0F);
    set_point(&theirs->center, 10.0F, 18.0F, 0.0F);
    sphere_in(10.0F, 0.0F, 0.0F);
    CHECK(touched());
    pair_setup(SHAPE_SPHERE, 1.0F, 0.0F, 0.0F, SHAPE_CYLINDER, 2.0F, 4.0F,
               0.0F);
    set_point(&theirs->center, 10.0F, 18.0F, 0.0F);
    sphere_in(10.0F, 0.0F, 0.0F);
    CHECK(!touched());
}

TEST(a_sphere_in_a_cylinder_hurts)
{
    pair_setup(SHAPE_SPHERE, 1.0F, 0.0F, 0.0F, SHAPE_CYLINDER | SHAPE_HURTABLE,
               2.0F, 4.0F, 0.0F);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    sphere_in(0.0F, 0.0F, 0.0F);
    CHECK(theirs->levels & SHAPE_HURT);
}

/* ---- two cylinders
 * ------------------------------------------------------------ */

static Float cylinders(Float x, Float y, Float z)
{
    place(0, x, y, z);
    return collide_cylinder_cylinder(&records[0], &records[1]);
}

TEST(touching_cylinders_push_each_other_across)
{
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    CHECK_FLOAT(cylinders(3.0F, 5.0F, 4.0F), 25.0F);
    CHECK(!touched());
    CHECK_FLOAT(cylinders(0.0F, 5.0F, 4.0F), 16.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_SIDE | COLLISION_PUSHED);
    CHECK_INT(records[1].flags,
              COLLISION_HIT | COLLISION_HIT_SIDE | COLLISION_PUSHED);
    /* 1 inside less a thousandth, by 0.4 */
    CHECK_POINT(works[0].pos, 0.0F, 5.0F, 4.0F + (0.999F * 0.4F));
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, -(0.999F * 0.4F));
}

TEST(cylinders_touch_only_where_their_heights_overlap)
{
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    cylinders(1.0F, 7.0F, 0.0F);
    CHECK(!touched());
    cylinders(1.0F, -7.0F, 0.0F);
    CHECK(!touched());
    cylinders(1.0F, 6.99F, 0.0F);
    CHECK(touched());
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    cylinders(1.0F, -6.99F, 0.0F);
    CHECK(touched());
    /* across, at the edge */
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    cylinders(0.0F, 0.0F, -5.0F);
    CHECK(!touched());
    cylinders(0.0F, 0.0F, -4.99F);
    CHECK(touched());
}

TEST(cylinders_on_one_axis_push_along_z)
{
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    cylinders(0.0F, 1.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 1.0F, 0.1F * 4.999F * 0.4F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, -0.1F * 4.999F * 0.4F);
}

TEST(a_cylinder_moves_only_when_it_may_be_pushed)
{
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    theirs->push = 0;
    cylinders(4.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, 4.0F, 0.0F, 0.0F);
    CHECK_POINT(works[1].pos, -0.3996F, 0.0F, 0.0F);
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    mine->push = 0;
    cylinders(-4.0F, 0.0F, 0.0F);
    CHECK_POINT(works[0].pos, -4.3996F, 0.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    /* the centers count */
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    set_point(&theirs->center, 0.0F, 20.0F, 0.0F);
    cylinders(1.0F, 0.0F, 0.0F);
    CHECK(!touched());
    set_point(&mine->center, 0.0F, 20.0F, 0.0F);
    cylinders(1.0F, 0.0F, 0.0F);
    CHECK(touched());
}

TEST(touching_cylinders_hurt)
{
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F,
               SHAPE_CYLINDER | SHAPE_HURTABLE, 3.0F, 4.0F, 0.0F);
    mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
    cylinders(1.0F, 0.0F, 0.0F);
    CHECK(theirs->levels & SHAPE_HURT);
}

/* ---- the way up
 * --------------------------------------------------------------- */

static NJS_VECTOR up_of(Uint32 flags, Angle x, Angle y, Angle z, Angle own_x,
                        Angle own_y, Angle own_z)
{
    NJS_VECTOR up;

    collision_setup();
    place(0, 5.0F, 6.0F, 7.0F);
    works[0].ang.x = x;
    works[0].ang.y = y;
    works[0].ang.z = z;
    shape_of(0, 0, flags, 1.0F, 1.0F, 1.0F);
    shapes[0][0].ang.x = own_x;
    shapes[0][0].ang.y = own_y;
    shapes[0][0].ang.z = own_z;
    shape_get_up(&works[0], &shapes[0][0], &up);
    return up;
}

TEST(a_shapes_up_turns_with_its_task_and_itself)
{
    NJS_VECTOR up;

    up = up_of(0, 0, 0, 0, 0, 0, 0);
    CHECK_POINT(up, 0.0F, 1.0F, 0.0F);
    up = up_of(0, 0, 0, 0x4000, 0, 0, 0);
    CHECK_POINT(up, -1.0F, 0.0F, 0.0F);
    up = up_of(0, 0x4000, 0, 0, 0, 0, 0);
    CHECK_POINT(up, 0.0F, 0.0F, 1.0F);
    up = up_of(0, 0, 0, 0, 0, 0, 0x4000);
    CHECK_POINT(up, -1.0F, 0.0F, 0.0F);
    up = up_of(0, 0, 0, 0, 0x4000, 0, 0);
    CHECK_POINT(up, 0.0F, 0.0F, 1.0F);
    /* z, then x, then y, the task's ahead of its own */
    up = up_of(0, 0x4000, 0x4000, 0, 0, 0, 0);
    CHECK_POINT(up, 0.0F, 0.0F, 1.0F);
    up = up_of(0, 0, 0x4000, 0, 0x4000, 0, 0);
    CHECK_POINT(up, 1.0F, 0.0F, 0.0F);
    up = up_of(0, 0x4000, 0, 0, 0, 0, 0x4000);
    CHECK_POINT(up, -1.0F, 0.0F, 0.0F);
}

TEST(a_shapes_up_in_yzx_order)
{
    NJS_VECTOR up;

    up = up_of(SHAPE_TURN_YZX, 0x4000, 0x4000, 0, 0, 0, 0);
    CHECK_POINT(up, 1.0F, 0.0F, 0.0F);
    up = up_of(SHAPE_TURN_YZX, 0, 0, 0x4000, 0, 0, 0);
    CHECK_POINT(up, -1.0F, 0.0F, 0.0F);
    up = up_of(SHAPE_TURN_YZX, 0, 0, 0, 0x4000, 0x4000, 0);
    CHECK_POINT(up, 1.0F, 0.0F, 0.0F);
    up = up_of(SHAPE_TURN_YZX, 0, 0, 0, 0, 0, 0x4000);
    CHECK_POINT(up, -1.0F, 0.0F, 0.0F);
    up = up_of(SHAPE_TURN_YZX, 0, 0x4000, 0, 0x4000, 0, 0);
    CHECK_POINT(up, 1.0F, 0.0F, 0.0F);
}

TEST(a_shape_in_the_world_or_unturned_turns_by_itself_alone)
{
    static const Uint32 flags[] = {SHAPE_IN_WORLD, SHAPE_UNTURNED,
                                   SHAPE_IN_WORLD | SHAPE_TURN_YZX,
                                   SHAPE_UNTURNED | SHAPE_TURN_YZX};
    NJS_VECTOR up;
    int i;

    for (i = 0; i < 4; i++) {
        up = up_of(flags[i], 0x4000, 0x4000, 0x4000, 0, 0, 0);
        CHECK_POINT(up, 0.0F, 1.0F, 0.0F);
        up = up_of(flags[i], 0x4000, 0x4000, 0x4000, 0x4000, 0, 0);
        CHECK_POINT(up, 0.0F, 0.0F, 1.0F);
    }
}

/* ---- a sphere against a cylinder2 -------------------------------------------
 */

/* the cylinder2 2 across with ends 5 and the sphere's 1 from the origin; the
 * sphere 1 across and a half deep */
static void cylinder2_setup(void)
{
    pair_setup(SHAPE_SPHERE, 1.0F, 1.0F, 0.5F, SHAPE_CYLINDER2, 2.0F, 5.0F,
               0.0F);
}

static Float sphere_on_cylinder2(Float x, Float y, Float z)
{
    place(0, x, y, z);
    return collide_sphere_cylinder2(&records[0], &records[1]);
}

TEST(a_sphere_against_a_cylinder2s_side_pushes_both_out)
{
    cylinder2_setup();
    CHECK_FLOAT(sphere_on_cylinder2(2.0F, 1.0F, 0.0F), 2.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_PUSHED);
    CHECK_INT(records[1].flags,
              COLLISION_HIT | COLLISION_HIT_SIDE | COLLISION_PUSHED);
    /* 1 inside, less a tenth */
    CHECK_POINT(works[0].pos, 2.9F, 1.0F, 0.0F);
    CHECK_POINT(works[1].pos, -0.9F, 0.0F, 0.0F);
    cylinder2_setup();
    sphere_on_cylinder2(0.0F, -1.0F, -1.5F);
    CHECK_POINT(works[0].pos, 0.0F, -1.0F, -2.9F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 1.4F);
}

TEST(a_sphere_on_a_cylinder2s_axis_pushes_along_z)
{
    cylinder2_setup();
    sphere_on_cylinder2(0.0F, 2.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 2.0F, 0.1F * 2.9F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, -0.1F * 2.9F);
}

TEST(a_cylinder2s_side_runs_to_3_inside_its_ends)
{
    /* 3 inside an end, the side; the sphere's own height counts */
    cylinder2_setup();
    sphere_on_cylinder2(2.0F, 2.99F, 0.0F);
    CHECK(records[1].flags & COLLISION_HIT_SIDE);
    CHECK_FLOAT(works[0].pos.x, 2.9F);
    cylinder2_setup();
    sphere_on_cylinder2(2.0F, -2.99F, 0.0F);
    CHECK_FLOAT(works[0].pos.x, 2.9F);
    cylinder2_setup();
    mine->size_y = 2.0F;
    sphere_on_cylinder2(2.0F, 3.99F, 0.0F);
    CHECK_FLOAT(works[0].pos.x, 2.9F);
    /* past that, the end's zone, which the sphere's depth doesn't reach */
    cylinder2_setup();
    sphere_on_cylinder2(2.6F, 3.0F, 0.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_SIDE);
    CHECK_POINT(works[0].pos, 2.6F, 3.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    /* within its depth there, the end's push */
    cylinder2_setup();
    sphere_on_cylinder2(2.0F, 3.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_END);
}

TEST(a_sphere_on_a_cylinder2s_top_stands_on_it)
{
    cylinder2_setup();
    works[0].flags = COLLISION_UNDER;
    CHECK_FLOAT(sphere_on_cylinder2(0.4F, 4.0F, 0.0F), 0.4F);
    CHECK(touched());
    /* out by what's left to the end, 6 less 4 */
    CHECK_POINT(works[0].pos, 0.4F, 6.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    CHECK_INT(works[0].flags, COLLISION_UNDER | COLLISION_ON_TOP);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING | COLLISION_UNDER);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM |
                                    COLLISION_HIT_END | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_SIDE |
                                    COLLISION_HIT_TOP | COLLISION_HIT_END);
}

TEST(a_sphere_under_a_cylinder2_is_pushed_down_out_of_it)
{
    cylinder2_setup();
    sphere_on_cylinder2(0.0F, -4.5F, 0.4F);
    CHECK_POINT(works[0].pos, 0.0F, -6.0F, 0.4F);
    CHECK_INT(works[0].flags, 0);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_END | COLLISION_PUSHED);
    CHECK_INT(records[1].flags,
              COLLISION_HIT | COLLISION_HIT_SIDE | COLLISION_HIT_END);
}

TEST(an_end_turned_past_49_degrees_from_up_is_no_top)
{
    /* turned 45 degrees about z, the end faces up enough */
    cylinder2_setup();
    works[1].ang.z = NJM_DEG_ANG(-45);
    sphere_on_cylinder2(4.0F * 0.7071068F, 4.0F * 0.7071068F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_BOTTOM);
    CHECK_POINT(works[0].pos, 6.0F * 0.7071068F, 6.0F * 0.7071068F, 0.0F);
    /* turned 50, it doesn't, and the sphere's pushed out all the same */
    cylinder2_setup();
    works[1].ang.z = NJM_DEG_ANG(-50);
    sphere_on_cylinder2(4.0F * 0.7660444F, 4.0F * 0.6427876F, 0.0F);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_END | COLLISION_PUSHED);
    CHECK_POINT(works[0].pos, 6.0F * 0.7660444F, 6.0F * 0.6427876F, 0.0F);
}

TEST(a_sphere_in_a_cylinder2s_end_zone_reaches_by_its_depth)
{
    cylinder2_setup();
    sphere_on_cylinder2(2.49F, 4.0F, 0.0F);
    CHECK(records[0].flags & COLLISION_HIT_END);
    cylinder2_setup();
    sphere_on_cylinder2(2.5F, 4.0F, 0.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT);
    CHECK_FLOAT(works[0].pos.y, 4.0F);
    /* not pushed, it stays, but the end is noted */
    cylinder2_setup();
    theirs->push = 0;
    sphere_on_cylinder2(0.0F, 4.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, 4.0F);
    CHECK_INT(works[0].flags, COLLISION_TOUCHING | COLLISION_ON_TOP);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_BOTTOM | COLLISION_HIT_END);
}

TEST(a_sphere_misses_a_cylinder2_past_its_ends_or_its_side)
{
    cylinder2_setup();
    sphere_on_cylinder2(0.0F, 6.5F, 0.0F);
    CHECK(!touched());
    CHECK_FLOAT(works[0].pos.y, 6.5F);
    sphere_on_cylinder2(0.0F, -6.5F, 0.0F);
    CHECK(!touched());
    sphere_on_cylinder2(3.0F, 0.0F, 0.0F);
    CHECK(!touched());
    sphere_on_cylinder2(2.99F, 0.0F, 0.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_PUSHED);
}

TEST(a_sphere_misses_at_a_cylinder2s_very_end)
{
    /* at the end the nearest point is the end, where the product is 0 */
    cylinder2_setup();
    sphere_on_cylinder2(0.0F, 6.0F, 0.0F);
    CHECK(!touched());
    cylinder2_setup();
    sphere_on_cylinder2(0.0F, 5.99F, 0.0F);
    CHECK(touched());
}

TEST(a_turned_cylinder2_runs_along_its_up)
{
    /* turned a quarter about x, it runs along z */
    cylinder2_setup();
    works[1].ang.x = 0x4000;
    place(1, 10.0F, 0.0F, 0.0F);
    sphere_on_cylinder2(10.0F, 0.0F, 5.5F);
    CHECK_POINT(works[0].pos, 10.0F, 0.0F, 6.0F);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_HIT_END | COLLISION_PUSHED);
    cylinder2_setup();
    works[1].ang.x = 0x4000;
    place(1, 10.0F, 0.0F, 0.0F);
    sphere_on_cylinder2(10.0F, 2.0F, 0.0F);
    CHECK_POINT(works[0].pos, 10.0F, 2.9F, 0.0F);
    CHECK_POINT(works[1].pos, 10.0F, -0.9F, 0.0F);
}

TEST(a_cylinder2s_center_and_the_spheres_count)
{
    cylinder2_setup();
    set_point(&theirs->center, 0.0F, 20.0F, 0.0F);
    set_point(&mine->center, 2.0F, 20.0F, 0.0F);
    sphere_on_cylinder2(0.0F, 1.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.9F, 1.0F, 0.0F);
    CHECK_POINT(works[1].pos, -0.9F, 0.0F, 0.0F);
}

TEST(a_sphere_against_a_cylinder2_hurts)
{
    static const Float heights[] = {0.0F, 4.0F, 4.9F};
    int i;

    for (i = 0; i < 3; i++) {
        cylinder2_setup();
        theirs->flags |= SHAPE_HURTABLE;
        mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
        sphere_on_cylinder2(i == 2 ? 2.6F : 1.0F, heights[i], 0.0F);
        CHECK(theirs->levels & SHAPE_HURT);
    }
}

/* ---- a sphere against a capsule
 * ---------------------------------------------- */

/* the capsule 2 across with ends 5 from the origin; the sphere 1 across */
static void capsule_setup(void)
{
    pair_setup(SHAPE_SPHERE, 1.0F, 7.0F, 7.0F, SHAPE_CAPSULE, 2.0F, 5.0F, 0.0F);
}

static Float sphere_on_capsule(Float x, Float y, Float z)
{
    place(0, x, y, z);
    return collide_sphere_capsule(&records[0], &records[1]);
}

TEST(a_sphere_against_a_capsules_side_pushes_both_out)
{
    capsule_setup();
    CHECK_FLOAT(sphere_on_capsule(-2.0F, 4.0F, 0.0F), 2.0F);
    CHECK(touched());
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_PUSHED);
    CHECK_INT(records[1].flags,
              COLLISION_HIT | COLLISION_HIT_SIDE | COLLISION_PUSHED);
    CHECK_POINT(works[0].pos, -2.9F, 4.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.9F, 0.0F, 0.0F);
    capsule_setup();
    sphere_on_capsule(0.0F, -4.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, -4.0F, 0.29F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, -0.29F);
    /* not pushed, only the other moves */
    capsule_setup();
    theirs->push = 0;
    sphere_on_capsule(0.0F, 1.0F, 2.0F);
    CHECK_POINT(works[0].pos, 0.0F, 1.0F, 2.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, -0.9F);
    CHECK_INT(records[1].flags,
              COLLISION_HIT | COLLISION_HIT_SIDE | COLLISION_PUSHED);
}

TEST(a_sphere_against_a_capsules_upper_end_is_pushed_out_of_it)
{
    capsule_setup();
    CHECK_FLOAT(sphere_on_capsule(0.0F, 7.0F, 0.0F), 0.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 0.0F, 7.9F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_TOP);
    /* off the axis too */
    capsule_setup();
    sphere_on_capsule(1.2F, 6.6F, 0.0F);
    CHECK_POINT(works[0].pos, 1.2F + (0.6F * 0.9F), 6.6F + (0.8F * 0.9F), 0.0F);
}

TEST(a_sphere_against_a_capsules_lower_end_is_pushed_out_of_it)
{
    capsule_setup();
    sphere_on_capsule(0.0F, -7.0F, 0.0F);
    CHECK(touched());
    CHECK_POINT(works[0].pos, 0.0F, -7.9F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_PUSHED);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_BOTTOM);
    capsule_setup();
    sphere_on_capsule(0.0F, -6.0F, -2.4F);
    /* 2.6 from the end: out by 0.3 */
    CHECK_POINT(works[0].pos, 0.0F, -6.0F - (0.3F / 2.6F),
                -2.4F - (2.4F * 0.3F / 2.6F));
}

TEST(a_capsules_end_reaches_the_sum_of_the_radii)
{
    capsule_setup();
    sphere_on_capsule(0.0F, 8.0F, 0.0F);
    CHECK(!touched());
    sphere_on_capsule(0.0F, -8.0F, 0.0F);
    CHECK(!touched());
    sphere_on_capsule(0.0F, 7.99F, 0.0F);
    CHECK(touched());
    capsule_setup();
    sphere_on_capsule(0.0F, -7.99F, 0.0F);
    CHECK(touched());
    /* by distance from the end itself, not the axis */
    capsule_setup();
    sphere_on_capsule(2.5F, 7.0F, 0.0F);
    CHECK(!touched());
}

TEST(a_sphere_at_a_capsules_end_unpushed_is_only_hit)
{
    capsule_setup();
    theirs->push = 0;
    sphere_on_capsule(0.0F, 7.0F, 0.0F);
    CHECK(touched());
    CHECK_FLOAT(works[0].pos.y, 7.0F);
    CHECK_INT(records[1].flags, COLLISION_HIT);
    capsule_setup();
    theirs->push = 0;
    sphere_on_capsule(0.0F, -7.0F, 0.0F);
    CHECK_FLOAT(works[0].pos.y, -7.0F);
    CHECK_INT(records[1].flags, COLLISION_HIT);
}

TEST(a_turned_capsule_runs_along_its_up)
{
    capsule_setup();
    place(1, 0.0F, 0.0F, 10.0F);
    works[1].ang.z = 0x4000;
    sphere_on_capsule(-7.0F, 0.0F, 10.0F);
    CHECK_POINT(works[0].pos, -7.9F, 0.0F, 10.0F);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_TOP);
    capsule_setup();
    place(1, 0.0F, 0.0F, 10.0F);
    works[1].ang.z = 0x4000;
    sphere_on_capsule(0.0F, 2.0F, 10.0F);
    CHECK_POINT(works[0].pos, 0.0F, 2.9F, 10.0F);
    CHECK_POINT(works[1].pos, 0.0F, -0.9F, 10.0F);
    /* centers */
    capsule_setup();
    set_point(&theirs->center, 0.0F, 30.0F, 0.0F);
    set_point(&mine->center, 0.0F, 30.0F, 0.0F);
    sphere_on_capsule(0.0F, 7.0F, 0.0F);
    CHECK_POINT(works[0].pos, 0.0F, 7.9F, 0.0F);
}

TEST(a_sphere_against_a_capsule_hurts)
{
    static const Float heights[] = {0.0F, 7.0F, -7.0F};
    int i;

    for (i = 0; i < 3; i++) {
        capsule_setup();
        theirs->flags |= SHAPE_HURTABLE;
        mine->levels = ATTACK(1) | SHAPE_HURTS_OBJECTS;
        sphere_on_capsule(i == 0 ? 1.0F : 0.0F, heights[i], 0.0F);
        CHECK(theirs->levels & SHAPE_HURT);
    }
}

/* ---- capsules against cylinders and capsules -------------------------------
 */

TEST(capsules_against_cylinders_and_capsules_do_nothing)
{
    pair_setup(SHAPE_CYLINDER, 3.0F, 3.0F, 3.0F, SHAPE_CAPSULE, 3.0F, 3.0F,
               3.0F);
    CHECK_FLOAT(collide_cylinder_capsule(&records[0], &records[1]), 100000.0F);
    CHECK(!touched());
    CHECK_INT(records[0].flags, 0);
    CHECK_INT(records[1].flags, 0);
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, 0.0F);
    CHECK_POINT(works[1].pos, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(collide_capsule_capsule(&records[0], &records[1]), 100000.0F);
    CHECK(!touched());
    CHECK_INT(records[0].flags, 0);
    CHECK_INT(records[1].flags, 0);
    CHECK_POINT(works[0].pos, 0.0F, 0.0F, 0.0F);
    CHECK_STR(trace, "");
}

extern Sint32 _stack_size_;

/* ---- the same anywhere ------------------------------------------------------
 */

enum pair_kind {
    PAIR_SPHERES,
    PAIR_STAND,
    PAIR_SPHERE_IN,
    PAIR_CYLINDERS,
    PAIR_CYLINDER2,
    PAIR_CAPSULE,
    PAIR_KINDS
};

struct pair_case {
    enum pair_kind kind;
    Float x;
    Float y;
    Float z;
    Uint32 flags;
    /* the other's own turn */
    Angle ang_x;
    Angle ang_z;
};

/* each kind's touches: from the side, on top, under, at an angle, and
 * apart */
static const struct pair_case pair_cases[] = {
    {PAIR_SPHERES, 3.0F, 0.0F, 0.0F, 0},
    {PAIR_SPHERES, 1.5F, 1.0F, -1.0F, 0},
    {PAIR_SPHERES, 1.0F, 6.0F, 0.0F, 0},
    {PAIR_STAND, 1.0F, 3.0F, 0.0F, 0},
    {PAIR_STAND, 1.0F, -13.5F, 2.0F, 0},
    {PAIR_STAND, 3.0F, -10.0F, 0.0F, 0},
    {PAIR_STAND, 2.0F, -9.0F, 2.5F, 0},
    {PAIR_STAND, 20.0F, 0.0F, 0.0F, 0},
    {PAIR_SPHERE_IN, 2.0F, 4.5F, 0.0F, 0},
    {PAIR_SPHERE_IN, 1.0F, 1.0F, 1.0F, 0},
    {PAIR_SPHERE_IN, 1.0F, 6.0F, 1.0F, 0},
    {PAIR_CYLINDERS, 3.0F, 5.0F, 4.0F, 0},
    {PAIR_CYLINDERS, 1.0F, 2.0F, 1.0F, 0},
    {PAIR_CYLINDERS, 2.0F, -3.0F, -2.5F, 0},
    {PAIR_CYLINDER2, 2.0F, 1.0F, 0.0F, 0},
    {PAIR_CYLINDER2, 0.4F, 4.0F, 0.0F, COLLISION_UNDER},
    {PAIR_CYLINDER2, 0.3F, -5.5F, 0.2F, 0},
    {PAIR_CYLINDER2, 1.0F, 3.0F, 1.0F, 0},
    {PAIR_CYLINDER2, -1.5F, -1.0F, 1.5F, 0},
    {PAIR_CAPSULE, -2.0F, 4.0F, 0.0F, 0},
    {PAIR_CAPSULE, 0.0F, -4.0F, 0.5F, 0},
    {PAIR_CAPSULE, 0.5F, 7.0F, 0.0F, 0},
    {PAIR_CAPSULE, 0.3F, -7.0F, 0.2F, 0},
    {PAIR_CAPSULE, 1.0F, 6.5F, 1.0F, 0},
    {PAIR_STAND, 1.0F, -30.0F, 0.0F, 0},
    /* turned toward z */
    {PAIR_CYLINDER2, 2.0F, 1.0F, 1.0F, 0, 0x2000, 0},
    {PAIR_CYLINDER2, 0.3F, 4.1F, 4.0F, 0, 0x2000, 0},
    {PAIR_CYLINDER2, -0.3F, -4.1F, -4.0F, 0, 0x2000, 0},
    {PAIR_CAPSULE, 1.5F, 2.0F, 1.0F, 0, 0x2000, 0},
    {PAIR_CAPSULE, 0.3F, 4.1F, 4.0F, 0, 0x2000, 0},
    {PAIR_CAPSULE, -0.3F, -4.1F, -4.0F, 0, 0x2000, 0},
    {PAIR_CAPSULE, 0.5F, 2.0F, -1.5F, 0, 0x1000, 0x1800},
    /* the ends off their axis */
    {PAIR_CAPSULE, 0.2F, 6.8F, 0.6F, 0},
    {PAIR_CAPSULE, 0.6F, -6.8F, -0.5F, 0},
    {PAIR_CYLINDER2, 0.2F, 5.6F, 0.4F, 0},
    {PAIR_CYLINDER2, 0.4F, -5.6F, -0.3F, 0},
    /* at the edges */
    {PAIR_CAPSULE, -3.0F, 2.0F, 0.0F, 0},
    {PAIR_CAPSULE, 2.5F, 5.0F, 0.0F, 0},
    {PAIR_CYLINDER2, 3.0F, 2.0F, 0.0F, 0},
    {PAIR_CYLINDER2, 2.5F, 6.0F, 0.0F, 0},
    /* past a turned capsule's upper end, well off its axis along z, and
     * turned about both */
    {PAIR_CAPSULE, 0.0F, 4.04F, 6.04F, 0, 0x2000, 0},
    {PAIR_CAPSULE, -2.0F, 4.0F, 3.0F, 0, 0x1000, 0x1800},
    {PAIR_CAPSULE, 2.0F, -4.0F, -3.0F, 0, 0x1000, 0x1800},
    {PAIR_CYLINDER2, -2.0F, 4.5F, 3.0F, 0, 0x1000, 0x1800},
};

/* the debug, set after each case's setup */
static Sint32 pair_debug_hidden = -1;

struct pair_outcome {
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

/* the case with the other at off and the first moved with it, its outcome
 * brought back by off */
static struct pair_outcome pair_run(const struct pair_case *c, Float ox,
                                    Float oy, Float oz)
{
    struct pair_outcome out;

    switch (c->kind) {
    case PAIR_SPHERES:
        pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 1.5F, 0.0F,
                   0.0F);
        break;
    case PAIR_STAND:
        stand_setup();
        break;
    case PAIR_SPHERE_IN:
        pair_setup(SHAPE_SPHERE, 1.0F, 0.0F, 0.0F, SHAPE_CYLINDER, 2.0F, 4.0F,
                   0.0F);
        break;
    case PAIR_CYLINDERS:
        pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
                   0.0F);
        break;
    case PAIR_CYLINDER2:
        cylinder2_setup();
        break;
    default:
        capsule_setup();
        break;
    }
    works[0].flags = c->flags;
    theirs->ang.x = c->ang_x;
    theirs->ang.z = c->ang_z;
    debug_hidden = pair_debug_hidden;
    place(1, ox, oy, oz);
    place(0, c->x + ox, c->y + oy, c->z + oz);
    switch (c->kind) {
    case PAIR_SPHERES:
        out.result = collide_sphere_sphere(&records[0], &records[1]);
        break;
    case PAIR_STAND:
        works[0].ang.x = 0x100;
        works[0].ang.z = 0x200;
        out.result = collide_standing_cylinder(&records[0], &records[1]);
        break;
    case PAIR_SPHERE_IN:
        out.result = collide_sphere_cylinder(&records[0], &records[1]);
        break;
    case PAIR_CYLINDERS:
        out.result = collide_cylinder_cylinder(&records[0], &records[1]);
        break;
    case PAIR_CYLINDER2:
        out.result = collide_sphere_cylinder2(&records[0], &records[1]);
        break;
    default:
        out.result = collide_sphere_capsule(&records[0], &records[1]);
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

/* moving both shapes alike moves every outcome with them: no check reads a
 * place as though the other sat at the origin */
TEST(every_check_is_the_same_wherever_the_two_are)
{
    static const Float offsets[][3] = {{7.0F, -3.0F, 5.0F},
                                       {-11.0F, 4.0F, -6.0F},
                                       {0.0F, 9.0F, 0.0F},
                                       {40.0F, -3.0F, -30.0F}};
    size_t i;
    size_t o;

    for (i = 0; i < sizeof pair_cases / sizeof pair_cases[0]; i++) {
        struct pair_outcome here = pair_run(&pair_cases[i], 0.0F, 0.0F, 0.0F);

        CHECK_INT(_stack_size_, 1);
        for (o = 0; o < 4; o++) {
            struct pair_outcome there = pair_run(&pair_cases[i], offsets[o][0],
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

/* the touches seen at the origin, so the case above compares something */
TEST(the_cases_moved_about_touch_as_they_should)
{
    static const Bool touches[] = {1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 0, 1, 1, 1,
                                   1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1,
                                   1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 1};
    size_t i;

    CHECK_INT(sizeof touches / sizeof touches[0],
              sizeof pair_cases / sizeof pair_cases[0]);
    for (i = 0; i < sizeof pair_cases / sizeof pair_cases[0]; i++) {
        struct pair_outcome here = pair_run(&pair_cases[i], 0.0F, 0.0F, 0.0F);

        if (here.touched != touches[i]) {
            printf("case %d touched %d\n", (int)i, here.touched);
        }
        CHECK_INT(here.touched, touches[i]);
    }
}

void draw_line(Float x1, Float y1, Float z1, Float x2, Float y2, Float z2)
{
    add("line@%g,%g,%g-%g,%g,%g", roundf(x1 * 100.0F) / 100.0F + 0.0F,
        roundf(y1 * 100.0F) / 100.0F + 0.0F,
        roundf(z1 * 100.0F) / 100.0F + 0.0F,
        roundf(x2 * 100.0F) / 100.0F + 0.0F,
        roundf(y2 * 100.0F) / 100.0F + 0.0F,
        roundf(z2 * 100.0F) / 100.0F + 0.0F);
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

TEST(with_the_debug_on_a_check_draws_both_and_says_how_they_touch)
{
    size_t i;

    for (i = 0; i < sizeof pair_cases / sizeof pair_cases[0]; i++) {
        pair_debug_hidden = -1;
        pair_run(&pair_cases[i], 2.0F, 1.0F, -1.0F);
        CHECK_STR(trace, "");
    }
    /* the shape standing on a cylinder is drawn at its own center, not
     * its task's place, and nothing is drawn when it lands on top */
    {
        static const char *const expected[] = {
            "draw@5,1,-1 draw@2,1,-1",
            "draw@3.5,2,-2 draw@2,1,-1",
            "draw@3,7,-1 draw@2,1,-1",
            "print:a000f:UP",
            "print:a000f:DOWN draw@0,0,0 draw@2,1,-1",
            "print:a000f:SIDE draw@0,0,0 draw@2,1,-1",
            "print:a000f:SIDE draw@0,0,0 draw@2,1,-1",
            "draw@0,0,0 draw@2,1,-1",
            "draw@4,5.5,-1 draw@2,1,-1",
            "draw@3,2,0 draw@2,1,-1",
            "draw@3,7,0 draw@2,1,-1",
            "draw@5,6,3 draw@2,1,-1",
            "draw@3,3,0 draw@2,1,-1",
            "draw@4,-2,-3.5 draw@2,1,-1",
            "line@4,2,-1-2,2,-1 print:a0011:HIT CYLINDER2 SIDE draw@4,2,-1 "
            "draw@2,1,-1",
            "line@2.4,5,-1-2,5,-1 print:a0011:HIT CYLINDER2 FLAT draw@2.4,5,-1 "
            "draw@2,1,-1",
            "line@2.3,-4.5,-0.8-2,-4.5,-1 print:a0011:HIT CYLINDER2 FLAT "
            "draw@2.3,-4.5,-0.8 draw@2,1,-1",
            "line@3,4,0-2,4,-1 print:a0011:HIT CYLINDER2 FLAT draw@3,4,0 "
            "draw@2,1,-1",
            "line@0.5,0,0.5-2,0,-1 print:a0011:HIT CYLINDER2 SIDE "
            "draw@0.5,0,0.5 draw@2,1,-1",
            "line@0,5,-1-2,5,-1 print:a0011:HIT_CAPSULE_SIDE draw@0,5,-1 "
            "draw@2,1,-1 draw@2,6,-1 draw@2,-4,-1",
            "line@2,-3,-0.5-2,-3,-1 print:a0011:HIT_CAPSULE_SIDE "
            "draw@2,-3,-0.5 draw@2,1,-1 draw@2,6,-1 draw@2,-4,-1",
            "print:a0011:HIT_CAPSULE_UPPER draw@2.5,8,-1 draw@2,1,-1 "
            "draw@2,6,-1 draw@2,-4,-1",
            "print:a0011:HIT_CAPSULE_LOWER draw@2.3,-6,-0.8 draw@2,1,-1 "
            "draw@2,6,-1 draw@2,-4,-1",
            "print:a0011:HIT_CAPSULE_UPPER draw@3,7.5,0 draw@2,1,-1 "
            "draw@2,6,-1 draw@2,-4,-1",
            "print:a000f:NONE draw@0,0,0 draw@2,1,-1",
            "line@4,2,0-2,2,0 print:a0011:HIT CYLINDER2 SIDE draw@4,2,0 "
            "draw@2,1,-1",
            "line@2.3,5.1,3-2,5.05,3.05 print:a0011:HIT CYLINDER2 FLAT "
            "draw@2.3,5.1,3 draw@2,1,-1",
            "line@1.7,-3.1,-5-2,-3.05,-5.05 print:a0011:HIT CYLINDER2 FLAT "
            "draw@1.7,-3.1,-5 draw@2,1,-1",
            "line@3.5,3,0-2,2.5,0.5 print:a0011:HIT_CAPSULE_SIDE draw@3.5,3,0 "
            "draw@2,1,-1 draw@2,4.54,2.54 draw@2,-2.54,-4.54",
            "print:a0011:HIT_CAPSULE_UPPER draw@2.3,5.1,3 draw@2,1,-1 "
            "draw@2,4.54,2.54 draw@2,-2.54,-4.54",
            "print:a0011:HIT_CAPSULE_LOWER draw@1.7,-3.1,-5 draw@2,1,-1 "
            "draw@2,4.54,2.54 draw@2,-2.54,-4.54",
            "line@2.5,3,-2.5-1.64,1.54,-0.73 print:a0011:HIT_CAPSULE_SIDE "
            "draw@2.5,3,-2.5 draw@2,1,-1 draw@-0.57,4.84,0.91 "
            "draw@4.57,-2.84,-2.91",
            "print:a0011:HIT_CAPSULE_UPPER draw@2.2,7.8,-0.4 draw@2,1,-1 "
            "draw@2,6,-1 draw@2,-4,-1",
            "print:a0011:HIT_CAPSULE_LOWER draw@2.6,-5.8,-1.5 draw@2,1,-1 "
            "draw@2,6,-1 draw@2,-4,-1",
            "line@2.2,6.6,-0.6-2,6.6,-1 print:a0011:HIT CYLINDER2 FLAT "
            "draw@2.2,6.6,-0.6 draw@2,1,-1",
            "line@2.4,-4.6,-1.3-2,-4.6,-1 print:a0011:HIT CYLINDER2 FLAT "
            "draw@2.4,-4.6,-1.3 draw@2,1,-1",
            "draw@-1,3,-1 draw@2,1,-1 draw@2,6,-1 draw@2,-4,-1",
            "print:a0011:HIT_CAPSULE_UPPER draw@4.5,6,-1 draw@2,1,-1 "
            "draw@2,6,-1 draw@2,-4,-1",
            "draw@5,3,-1 draw@2,1,-1",
            "draw@4.5,7,-1 draw@2,1,-1",
            "print:a0011:HIT_CAPSULE_UPPER draw@2,5.04,5.04 draw@2,1,-1 "
            "draw@2,4.54,2.54 draw@2,-2.54,-4.54",
            "print:a0011:HIT_CAPSULE_UPPER draw@0,5,2 draw@2,1,-1 "
            "draw@-0.57,4.84,0.91 draw@4.57,-2.84,-2.91",
            "print:a0011:HIT_CAPSULE_LOWER draw@4,-3,-4 draw@2,1,-1 "
            "draw@-0.57,4.84,0.91 draw@4.57,-2.84,-2.91",
            "line@0,5.5,2--0.89,5.33,1.16 print:a0011:HIT CYLINDER2 FLAT "
            "draw@0,5.5,2 draw@2,1,-1",
        };

        CHECK_INT(sizeof expected / sizeof expected[0],
                  sizeof pair_cases / sizeof pair_cases[0]);
        for (i = 0; i < sizeof pair_cases / sizeof pair_cases[0]; i++) {
            pair_debug_hidden = 0;
            pair_run(&pair_cases[i], 2.0F, 1.0F, -1.0F);
            CHECK_STR(trace, expected[i]);
        }
    }
    pair_debug_hidden = -1;
}

TEST(with_the_debug_on_the_capsule_pairs_draw_both)
{
    pair_setup(SHAPE_CYLINDER, 3.0F, 3.0F, 3.0F, SHAPE_CAPSULE, 3.0F, 3.0F,
               3.0F);
    place(0, 1.0F, 2.0F, 3.0F);
    debug_hidden = 0;
    CHECK_FLOAT(collide_cylinder_capsule(&records[0], &records[1]), 100000.0F);
    CHECK_STR(trace, "draw@1,2,3 draw@0,0,0 draw@0,3,0 draw@0,-3,0");
    pair_setup(SHAPE_CAPSULE, 3.0F, 3.0F, 3.0F, SHAPE_CAPSULE, 2.0F, 2.0F,
               3.0F);
    place(0, 1.0F, 2.0F, 3.0F);
    debug_hidden = 0;
    CHECK_FLOAT(collide_capsule_capsule(&records[0], &records[1]), 100000.0F);
    CHECK_STR(trace, "draw@1,2,3 draw@1,5,3 draw@1,-1,3 draw@0,0,0 "
                     "draw@0,2,0 draw@0,-2,0");
    CHECK_INT(_stack_size_, 1);
}

/* ---- exact pushes and kept flags -------------------------------------------
 */

TEST(a_touch_keeps_the_flags_already_set)
{
    pair_setup(SHAPE_SPHERE, 2.0F, 0.0F, 0.0F, SHAPE_SPHERE, 1.5F, 0.0F, 0.0F);
    records[0].flags = COLLISION_HIT_TOP;
    records[1].flags = COLLISION_HIT_BOTTOM;
    place(1, 10.0F, 0.0F, 0.0F);
    spheres(13.0F, 0.0F, 0.0F);
    CHECK_INT(records[0].flags,
              COLLISION_HIT | COLLISION_PUSHED | COLLISION_HIT_TOP);
    CHECK_INT(records[1].flags,
              COLLISION_HIT | COLLISION_PUSHED | COLLISION_HIT_BOTTOM);
}

TEST(cylinders_push_by_0_4_of_the_overlap_less_a_thousandth)
{
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    theirs->push = 0;
    cylinders(4.0F, 0.0F, 0.0F);
    CHECK_NEAR(works[1].pos.x, -0.3996F, 0.00001F);
    pair_setup(SHAPE_CYLINDER, 2.0F, 3.0F, 0.0F, SHAPE_CYLINDER, 3.0F, 4.0F,
               0.0F);
    cylinders(0.0F, 0.0F, 2.0F);
    /* 3 inside less a thousandth, by 0.4 */
    CHECK_NEAR(works[0].pos.z, 2.0F + (2.999F * 0.4F), 0.00001F);
    CHECK_NEAR(works[1].pos.z, -(2.999F * 0.4F), 0.00001F);
}

/* what each case leaves, as the checks gave it: the result, both places
 * and the four flags. the cases above check the reasons; this keeps every
 * case's outcome from drifting */
TEST(each_pair_case_leaves_what_it_did)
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
        {9.0000F,
         {3.5000F, 0.0000F, 0.0000F},
         {-0.5000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x82},
        {4.2500F,
         {2.5466F, 1.6977F, -1.6977F},
         {-1.0466F, -0.6977F, 0.6977F},
         0x8,
         0x8,
         0x82,
         0x82},
        {37.0000F,
         {1.0000F, 6.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {1.0000F,
         {1.0000F, 3.9900F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0x92,
         0x6},
        {5.0000F,
         {1.0000F, -13.9900F, 2.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x10,
         0x28,
         0x86,
         0x12},
        {9.0000F,
         {4.3300F, -10.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x8a,
         0xa},
        {10.2500F,
         {2.7427F, -9.0000F, 3.4284F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x8a,
         0xa},
        {400.0000F,
         {20.0000F, 0.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {4.0000F,
         {2.0000F, 4.5000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x2,
         0x2},
        {2.0000F,
         {1.0000F, 1.0000F, 1.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x2,
         0x2},
        {2.0000F,
         {1.0000F, 6.0000F, 1.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {25.0000F,
         {3.0000F, 5.0000F, 4.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {2.0000F,
         {2.0139F, 2.0000F, 2.0139F},
         {-1.0139F, 0.0000F, -1.0139F},
         0x8,
         0x8,
         0x8a,
         0x8a},
        {10.2500F,
         {2.4491F, -3.0000F, -3.0614F},
         {-0.4491F, 0.0000F, 0.5614F},
         0x8,
         0x8,
         0x8a,
         0x8a},
        {2.0000F,
         {2.9000F, 1.0000F, 0.0000F},
         {-0.9000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x8a},
        {0.4000F,
         {0.4000F, 6.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x30,
         0x18,
         0xd2,
         0x4e},
        {0.3606F,
         {0.3000F, -6.0000F, 0.2000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x8,
         0xc2,
         0x4a},
        {1.4142F,
         {1.0000F, 6.0000F, 1.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0xd2,
         0x4e},
        {2.1213F,
         {-2.0506F, -1.0000F, 2.0506F},
         {0.5506F, 0.0000F, -0.5506F},
         0x8,
         0x8,
         0x82,
         0x8a},
        {2.0000F,
         {-2.9000F, 4.0000F, 0.0000F},
         {0.9000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x8a},
        {0.5000F,
         {0.0000F, -4.0000F, 2.9000F},
         {0.0000F, 0.0000F, -2.4000F},
         0x8,
         0x8,
         0x82,
         0x8a},
        {0.5000F,
         {0.7034F, 7.8134F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x6},
        {0.3606F,
         {0.4281F, -7.8540F, 0.2854F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x12},
        {1.4142F,
         {1.4067F, 7.1101F, 1.4067F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x6},
        {1.0000F,
         {1.0000F, -30.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {2.0000F,
         {2.9000F, 1.0000F, 1.0000F},
         {-0.9000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x8a},
        {0.3082F,
         {0.3000F, 4.2926F, 4.1926F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0xd2,
         0x4e},
        {0.3082F,
         {-0.3000F, -4.2926F, -4.1926F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x8,
         0xc2,
         0x4a},
        {1.6583F,
         {2.6231F, 2.3744F, 0.6256F},
         {-1.1231F, -0.3744F, 0.3744F},
         0x8,
         0x8,
         0x82,
         0x8a},
        {0.3082F,
         {1.1010F, 5.6072F, 5.2402F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x6},
        {0.3082F,
         {-1.1010F, -5.6072F, -5.2402F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x12},
        {2.4499F,
         {0.6584F, 2.2679F, -1.8252F},
         {-0.1584F, -0.2679F, 0.3252F},
         0x8,
         0x8,
         0x82,
         0x8a},
        {0.6325F,
         {0.3040F, 7.7360F, 0.9120F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x6},
        {0.7810F,
         {0.8868F, -7.6604F, -0.7390F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x12},
        {0.4472F,
         {0.2000F, 6.0000F, 0.4000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0xd2,
         0x4e},
        {0.5000F,
         {0.4000F, -6.0000F, -0.3000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x8,
         0xc2,
         0x4a},
        {3.0000F,
         {-3.0000F, 2.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {2.5000F,
         {2.9000F, 5.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x6},
        {3.0000F,
         {3.0000F, 2.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {2.5000F,
         {2.5000F, 6.0000F, 0.0000F},
         {0.0000F, 0.0000F, 0.0000F},
         0x0,
         0x0,
         0x0,
         0x0},
        {1.4142F,
         {0.0000F, 4.1082F, 6.3784F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x6},
        {1.2106F,
         {-1.2371F, 4.2143F, 4.4636F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x6},
        {1.2106F,
         {1.2371F, -4.2143F, -4.4636F},
         {0.0000F, 0.0000F, 0.0000F},
         0x8,
         0x8,
         0x82,
         0x12},
        {1.2398F,
         {-2.1892F, 4.7831F, 3.1411F},
         {0.0000F, 0.0000F, 0.0000F},
         0x20,
         0x18,
         0xd2,
         0x4e},
    };
    int i;

    CHECK_INT((int)(sizeof kept / sizeof kept[0]),
              (int)(sizeof pair_cases / sizeof pair_cases[0]));
    for (i = 0; i < (int)(sizeof kept / sizeof kept[0]); i++) {
        struct pair_outcome o = pair_run(&pair_cases[i], 0.0F, 0.0F, 0.0F);

        CHECK_NEAR(o.result, kept[i].result, 0.001F);
        CHECK_SAME_POINT(o.pos, kept[i].pos);
        CHECK_SAME_POINT(o.other_pos, kept[i].other_pos);
        CHECK_INT(o.work_flags, kept[i].work_flags);
        CHECK_INT(o.other_work_flags, kept[i].other_work_flags);
        CHECK_INT(o.flags, kept[i].flags);
        CHECK_INT(o.other_flags, kept[i].other_flags);
    }
}
