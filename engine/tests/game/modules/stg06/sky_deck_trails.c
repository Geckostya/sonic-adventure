/* modules/stg06/sky_deck.c: the trails of wind and the volumes that turn
 * them aside, the scrolling signs, the third act's floor, the wall that
 * stops the draft and the homing target */
#include "check.h"

#include "stg06/sky_deck.c"

#include "modules/stg06/deck.h"

static NJS_COLOR sign_uvs[4];
static NJS_MESHSET sign_meshsets[1] = {{.vertuv = sign_uvs}};
NJS_MODEL scroll_05_model = {.meshsets = sign_meshsets};
static NJS_COLOR drawn_uvs[4];
static int signs, lines;
static NJS_POINT3 line_end;

void njSimpleDrawModel(NJS_MODEL *model)
{
    CHECK_PTR(model, &scroll_05_model);
    CHECK(model->meshsets->vertuv != sign_uvs);
    memcpy(drawn_uvs, model->meshsets->vertuv, sizeof drawn_uvs);
    signs++;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &trail_line);
    CHECK_INT(p->num, TRAIL_POINTS);
    CHECK_INT(n, TRAIL_POINTS);
    CHECK_INT(attr, NJD_DRAW_CONNECTED);
    CHECK_INT(p->col[4].color, 0xffffffff);
    line_end = p->p[4];
    lines++;
}

int meshset_count_points(NJS_MESHSET *meshset)
{
    CHECK_PTR(meshset, sign_meshsets);
    return 4;
}

static struct task_work owners[TRAIL_VOLUMES + 1];

static void begin(void)
{
    deck_begin();
    memset(trail_points, 0, sizeof trail_points);
    memset(trail_volumes, 0, sizeof trail_volumes);
    trails_reset();
    signs = lines = 0;
    edit_mode = 0;
}

/* trail 0 with its first point at x, y, z and the others far away, moved
 * once */
static struct trail_point *move_from(Float x, Float y, Float z, Float speed)
{
    struct trail_point *point = &trail_points[0][0];
    int i;

    trail_life[0] = 10;
    for (i = 0; i < TRAIL_POINTS; i++) {
        trail_points[0][i].wait = i ? 100 : 0;
    }
    point->pos.x = x;
    point->pos.y = y;
    point->pos.z = z;
    point->speed.x = speed;
    point->speed.y = point->speed.z = 0.0F;
    trails_move();
    return point;
}

/* ---- the trails ---------------------------------------------------------- */

TEST(a_trail_starts_after_a_wait_and_again)
{
    struct task *task;
    int steps, i;

    begin();
    task = place(trail_start, 1.0F, 2.0F, 3.0F);
    task->step(task);
    for (steps = 0; trail_life[0] < 0; steps++) {
        task->step(task);
        CHECK(steps < 100);
    }
    CHECK_INT(steps, 46); /* 30 and half of 30 */
    CHECK_INT(trail_life[0], TRAIL_LIFE);
    for (i = 0; i < TRAIL_POINTS; i++) {
        CHECK_FLOAT(trail_points[0][i].pos.x, 1.0F);
        CHECK_FLOAT(trail_points[0][i].pos.z, 3.0F);
        CHECK_FLOAT(trail_points[0][i].speed.x, TRAIL_SPEED);
        CHECK_INT(trail_points[0][i].wait, i * TRAIL_POINT_WAIT);
    }
    for (steps = 0; trail_life[1] < 0; steps++) {
        task->step(task);
        CHECK(steps < 1000);
    }
    CHECK_INT(steps, 256);
}

TEST(no_room_no_trail)
{
    struct task *task;
    int i;

    begin();
    for (i = 0; i < TRAILS; i++) {
        trail_life[i] = 5;
    }
    task = place(trail_start, 0.0F, 0.0F, 0.0F);
    task->step(task);
    TRAIL_VARS(task->work)->wait = 0;
    task->step(task);
    CHECK_INT(TRAIL_VARS(task->work)->wait, 255);
    for (i = 0; i < TRAILS; i++) {
        CHECK_INT(trail_life[i], 5);
    }
    trail_life[31] = -1;
    TRAIL_VARS(task->work)->wait = 0;
    leaves = TRUE; /* nor from one that leaves */
    task->step(task);
    CHECK_INT(trail_life[31], -1);
    leaves = FALSE;
    task->step(task);
    CHECK_INT(trail_life[31], TRAIL_LIFE);
}

TEST(trails_start_upwind_of_the_camera)
{
    struct task *task;
    int steps;

    begin();
    camera.pos.x = 1000.0F;
    camera.pos.y = 500.0F;
    task = place(trail_camera_step, 0.0F, 0.0F, 0.0F);
    for (steps = 0; trail_life[0] < 0; steps++) {
        task->step(task);
        CHECK(steps < 100);
    }
    CHECK_INT(steps, 47);
    CHECK_FLOAT(trail_points[0][4].pos.x, 800.0F);
    CHECK_NEAR(trail_points[0][4].pos.y, 500.0F, 0.1F);
    CHECK_INT(trail_points[0][4].wait, 4 * TRAIL_POINT_WAIT);
    CHECK_INT(TRAIL_VARS(task->work)->wait, 10);
    rolls[0] = 0.0F; /* the wait, then y and z */
    rolls[1] = 0.0F;
    rolls[2] = 1.0F;
    roll = 0;
    TRAIL_VARS(task->work)->wait = 0;
    task->step(task);
    CHECK_NEAR(trail_points[1][0].pos.y, 400.0F, 0.1F);
    CHECK_NEAR(trail_points[1][0].pos.z, 100.0F, 0.1F);
}

TEST(a_point_waits_then_blows_ever_faster)
{
    struct trail_point *point = &trail_points[0][0];
    int i;

    begin();
    trail_life[0] = 60;
    point->wait = 2;
    point->speed.x = 5.5F;
    point->speed.y = point->speed.z = 1.0F;
    trails_move();
    trails_move();
    CHECK_FLOAT(point->pos.x, 0.0F);
    trails_move();
    CHECK_FLOAT(point->pos.x, 5.7F);
    CHECK_FLOAT(point->pos.y, 0.9F);
    CHECK_FLOAT(point->pos.z, 0.9F);
    for (i = 0; i < 10; i++) {
        trails_move();
    }
    CHECK_FLOAT(point->speed.x, BLOW_MOST);
    CHECK_INT(trail_life[0], 47);
    trail_life[0] = -1;
    point->pos.x = 0.0F;
    trails_move();
    CHECK_FLOAT(point->pos.x, 0.0F);
}

TEST(each_living_trail_is_a_line)
{
    begin();
    trail_life[3] = 0;
    trail_life[7] = 5;
    trail_points[7][4].pos.x = 9.0F;
    trails_draw();
    CHECK_INT(lines, 2);
    CHECK_FLOAT(line_end.x, 9.0F);
}

/* ---- the volumes --------------------------------------------------------- */

TEST(an_upright_volume_turns_a_trail_aside)
{
    struct trail_point *point;

    begin();
    trail_volume_set(&owners[0], TRAIL_UPRIGHT, FALSE, 10.0F, 50.0F, 0.0F, 0.0F,
                     0.0F);
    /* its radius is 20 with the margin. 10 upwind and 4 off its middle */
    point = move_from(-10.0F, 0.0F, 4.0F, 1.8F);
    CHECK_NEAR(point->speed.z, (1.2F - 0.2F) * 20.0F * 0.02F, 1e-4F);
    CHECK_NEAR(point->speed.x, 2.0F * (1.0F - (6.0F / 20.0F)), 1e-4F);
    CHECK_FLOAT(point->speed.y, 0.0F);
    point = move_from(-10.0F, 0.0F, -4.0F, 1.8F);
    CHECK_NEAR(point->speed.z, -0.4F, 1e-4F);
    point = move_from(10.0F, 0.0F, 4.0F, 1.8F); /* not once past it */
    CHECK_FLOAT(point->speed.z, 0.0F);
    point = move_from(-10.0F, 49.0F, 4.0F, 1.8F);
    CHECK(point->speed.z > 0.0F);
    point = move_from(-10.0F, 51.0F, 4.0F, 1.8F); /* nor over it */
    CHECK_FLOAT(point->speed.z, 0.0F);
    point = move_from(-19.9F, 0.0F, 4.0F, 1.8F); /* nor beside it */
    CHECK_FLOAT(point->speed.z, 0.0F);
}

TEST(a_lying_volume_turns_a_trail_up_or_down)
{
    struct trail_point *point;

    begin();
    trail_volume_set(&owners[0], TRAIL_LYING, FALSE, 10.0F, 50.0F, 0.0F, 0.0F,
                     0.0F);
    point = move_from(-10.0F, 4.0F, 0.0F, 1.8F);
    CHECK_NEAR(point->speed.y, 0.4F, 1e-4F);
    CHECK_NEAR(point->speed.x, 1.4F, 1e-4F);
    CHECK_FLOAT(point->speed.z, 0.0F);
    point = move_from(-10.0F, -4.0F, 49.0F, 1.8F);
    CHECK_NEAR(point->speed.y, -0.4F, 1e-4F);
    point = move_from(-10.0F, 4.0F, 51.0F, 1.8F);
    CHECK_FLOAT(point->speed.y, 0.0F);
}

TEST(a_ball_turns_a_trail_both_ways)
{
    struct trail_point *point;

    begin();
    trail_volume_set(&owners[0], TRAIL_BALL, FALSE, 10.0F, 0.0F, 0.0F, 0.0F,
                     0.0F);
    point = move_from(-10.0F, 4.0F, -4.0F, 1.8F);
    CHECK_NEAR(point->speed.y, 0.4F, 1e-4F);
    CHECK_NEAR(point->speed.z, -0.4F, 1e-4F);
    CHECK_NEAR(point->speed.x, 1.4F, 1e-4F);
    point = move_from(10.0F, -4.0F, 4.0F, 1.8F); /* past it, and faster */
    CHECK_NEAR(point->speed.y, -0.4F, 1e-4F);
    CHECK_NEAR(point->speed.x, 2.6F, 1e-4F);
    point = move_from(-20.1F, 0.0F, 0.0F, 1.8F);
    CHECK_FLOAT(point->speed.x, 2.0F);
}

TEST(volumes_fill_up_and_free)
{
    struct task *task;
    int i;

    begin();
    for (i = 0; i <= TRAIL_VOLUMES; i++) {
        trail_volume_set(&owners[i], TRAIL_BALL, FALSE, (Float)i, 0.0F, 0.0F,
                         0.0F, 0.0F);
    }
    for (i = 0; i < TRAIL_VOLUMES; i++) {
        CHECK_PTR(trail_volumes[i].owner, &owners[i]);
        CHECK_FLOAT(trail_volumes[i].radius, i + VOLUME_MARGIN);
        CHECK_FLOAT(trail_volumes[i].reach, (i + 10.0F) * (i + 10.0F));
    }
    task = place(t_colli_start, 0.0F, 0.0F, 0.0F);
    trail_volumes[4].owner = trail_volumes[9].owner = task->work;
    t_colli_destroy(task);
    CHECK_INT(trail_volumes[4].kind, -1);
    CHECK_INT(trail_volumes[9].kind, -1);
    CHECK_INT(trail_volumes[5].kind, TRAIL_BALL);
}

TEST(only_an_upright_volume_moves_unforced)
{
    begin();
    trail_volume_set(&owners[0], TRAIL_UPRIGHT, FALSE, 1.0F, 3.0F, 0.0F, 0.0F,
                     0.0F);
    CHECK_FLOAT(trail_volumes[0].reach, 121.0F + 9.0F);
    trail_volume_set(&owners[0], TRAIL_LYING, FALSE, 1.0F, 3.0F, 5.0F, 0.0F,
                     0.0F);
    CHECK_FLOAT(trail_volumes[0].center.x, 5.0F);
    trail_volume_set(&owners[0], TRAIL_LYING, FALSE, 1.0F, 3.0F, 6.0F, 0.0F,
                     0.0F);
    CHECK_FLOAT(trail_volumes[0].center.x, 5.0F);
    trail_volume_set(&owners[0], TRAIL_LYING, TRUE, 1.0F, 3.0F, 6.0F, 0.0F,
                     0.0F);
    CHECK_FLOAT(trail_volumes[0].center.x, 6.0F);
    CHECK_INT(trail_volumes[1].kind, -1);
}

TEST(a_placed_volume_shows_in_the_editor)
{
    struct task *task;
    int kind;

    for (kind = TRAIL_UPRIGHT; kind <= TRAIL_BALL; kind++) {
        begin();
        task = place(t_colli_start, 1.0F, 2.0F, 3.0F);
        task->work->scl.x = (Float)kind;
        task->work->scl.y = 5.0F;
        task->work->scl.z = 7.0F;
        task->step(task);
        CHECK_INT(trail_volumes[0].kind, -1);
        task->step(task);
        CHECK_INT(trail_volumes[0].kind, kind);
        CHECK_FLOAT(trail_volumes[0].radius, 15.0F);
        CHECK_FLOAT(trail_volumes[0].height, 7.0F);
        CHECK_FLOAT(trail_volumes[0].center.y, 2.0F);
        CHECK_INT(trees, 0);
        edit_mode = 1;
        task->step(task);
        CHECK_INT(trees, 1);
        CHECK_PTR(last_tree, kind == TRAIL_BALL ? &marker_object
                                                : &marker_cylinder_object);
        t_colli_destroy(task);
        trail_volumes[0].owner = NULL;
        t_colli_draw(task);
        CHECK_INT(trees, 1);
    }
}

/* ---- the rest ------------------------------------------------------------ */

TEST(a_sign_scrolls_and_pulses)
{
    struct task *task;
    int i;

    begin();
    for (i = 0; i < 4; i++) {
        sign_uvs[i].color = ((Uint32)(i * 100) << 16) | (Uint32)(i * 80);
    }
    task = place(scroll_draw, 0.0F, 0.0F, 0.0F);
    task->work->submode = 5;
    scroll_draw(task);
    CHECK_INT(signs, 1);
    CHECK_INT(task->work->ang.z, 364);
    CHECK_INT(drawn_uvs[0].color, 0xfffc);
    CHECK_INT(drawn_uvs[3].color, (300 << 16) | (30 - 4));
    scroll_draw(task);
    CHECK_INT(drawn_uvs[3].color, (300 << 16) | (30 - 8));
    CHECK_PTR(sign_meshsets[0].vertuv, sign_uvs);
}

TEST(the_third_acts_floors)
{
    static const struct {
        Float x, z, floor;
    } places[] = {
        {-600.0F, 0.0F, -198.0F},     {-551.0F, 0.0F, -198.0F},
        {-549.0F, 0.0F, -9999.0F},    {-849.0F, 0.0F, -198.0F},
        {-851.0F, 0.0F, -9999.0F},    {-600.0F, 361.0F, -198.0F},
        {-600.0F, 363.0F, -9999.0F},  {-600.0F, -453.0F, -198.0F},
        {-600.0F, -455.0F, -9999.0F}, {1.0F, 9000.0F, -100.0F},
        {-1.0F, 0.0F, -9999.0F},      {849.0F, 0.0F, -100.0F},
        {851.0F, 0.0F, -9999.0F},
    };
    NJS_POINT3 pos;
    NJS_VECTOR speed = {0.5F, -4.0F, 0.25F};
    struct angles ang = {0, 0, 0};
    size_t i;

    begin();
    for (i = 0; i < sizeof places / sizeof places[0]; i++) {
        pos.x = places[i].x;
        pos.y = -193.0F;
        pos.z = places[i].z;
        CHECK_INT(sky_deck_floor_move(&pos, &speed, &ang, 2.0F),
                  places[i].floor != -9999.0F);
        CHECK_FLOAT(pos.x, places[i].x + 0.5F);
        CHECK_FLOAT(pos.y, places[i].floor == -9999.0F
                               ? -197.0F
                               : places[i].floor + 2.0F);
        CHECK_FLOAT(pos.z, places[i].z + 0.25F);
    }
    pos.x = -600.0F;
    pos.y = -191.0F; /* just over it */
    pos.z = 0.0F;
    CHECK(!sky_deck_floor_move(&pos, &speed, &ang, 2.0F));
    CHECK_FLOAT(pos.y, -195.0F);
}

TEST(a_touched_wall_stops_the_draft)
{
    struct task *task;

    begin();
    w_wall_hit = FALSE;
    task = place(w_wall_step, 0.0F, 0.0F, 0.0F);
    task->work->mode = 5; /* the set can place it so */
    task->step(task);
    CHECK_INT(task->work->mode, W_WALL_INIT);
    task->step(task);
    CHECK_INT(children[0].collision.count, 1);
    task->step(task);
    CHECK(!w_wall_hit);
    task->work->collision->flags |= COLLISION_HIT;
    task->step(task);
    CHECK(w_wall_hit);
    CHECK_INT(registered, 2);
}

TEST(a_homing_target_shows_within_50)
{
    struct task *task;

    begin();
    task = place(homing_start, 0.0F, 0.0F, 0.0F);
    task->step(task);
    hero.pos.x = 49.0F;
    task->step(task);
    CHECK_INT(children[0].collision.flags & COLLISION_TARGET, COLLISION_TARGET);
    hero.pos.x = 51.0F;
    task->step(task);
    CHECK_INT(children[0].collision.flags & COLLISION_TARGET, 0);
    CHECK_INT(registered, 2);
    leaves = TRUE;
    task->step(task);
    CHECK_INT(registered, 2);
}
