/* src/draw/helpers.c: a tree with its own draws, the hud's digits, and
 * measures of points and angles */
#include <string.h>

#include "check.h"

#include "draw/helpers.c"

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[16];

static struct drawn {
    const void *what;
    NJS_POINT3 at;
    NJS_VECTOR x;
} drawn[8];
static int draws;

static void note(const void *what)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};

    drawn[draws].what = what;
    njCalcPoint(NULL, &zero, &drawn[draws].at);
    njCalcVector(NULL, &x, &drawn[draws].x);
    draws++;
}

void draw_model(NJS_MODEL *model)
{
    note(model);
}

static void own_draw(NJS_OBJECT *object)
{
    note(object);
}

static struct sprite_drawn {
    int digit;
    Float x, y, sx, sy, depth;
} sprites[16];
static int sprites_drawn;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    struct sprite_drawn *sprite = &sprites[sprites_drawn++];

    CHECK_PTR(sp->tlist, &hud_digit_texlist);
    CHECK_PTR(sp->tanim, time_digit_texanims);
    CHECK_INT(sp->ang, 0);
    CHECK_INT(attr, NJD_SPRITE_ALPHA);
    sprite->digit = n;
    sprite->x = sp->p.x;
    sprite->y = sp->p.y;
    sprite->sx = sp->sx;
    sprite->sy = sp->sy;
    sprite->depth = pri;
}

static NJS_SPHERE spheres[2];

Int njCollisionCheckSS(NJS_SPHERE *sphere1, NJS_SPHERE *sphere2)
{
    spheres[0] = *sphere1;
    spheres[1] = *sphere2;
    return 1;
}

static NJS_POINT3 line[2];

void draw_line(Float x1, Float y1, Float z1, Float x2, Float y2, Float z2)
{
    line[0].x = x1;
    line[0].y = y1;
    line[0].z = z1;
    line[1].x = x2;
    line[1].y = y2;
    line[1].z = z2;
}

#define CHECK_VEC(v, vx, vy, vz)                                               \
    do {                                                                       \
        CHECK_NEAR((v).x, vx, 1e-3F);                                          \
        CHECK_NEAR((v).y, vy, 1e-3F);                                          \
        CHECK_NEAR((v).z, vz, 1e-3F);                                          \
    } while (0)

static NJS_OBJECT nodes[4];
static NJS_MODEL models[4];

/* 0's child is 1 and its sibling 2, and 1's sibling is 3. each lies 1, 10,
 * 100 and 1000 along x */
static void tree(void)
{
    static const Float along[4] = {1.0F, 10.0F, 100.0F, 1000.0F};
    int i;

    njInitMatrix(stack, 16, 0);
    for (i = 0; i < 4; i++) {
        nodes[i].model = &models[i];
        nodes[i].pos[0] = along[i];
        nodes[i].scl[0] = nodes[i].scl[1] = nodes[i].scl[2] = 1.0F;
    }
    nodes[0].child = &nodes[1];
    nodes[0].sibling = &nodes[2];
    nodes[1].sibling = &nodes[3];
}

static const struct draw_override none[] = {{NULL, NULL}};

TEST(a_tree_draws_children_in_place_and_siblings_beside)
{
    tree();
    draw_object(&nodes[0], none);
    CHECK_INT(draws, 4);
    CHECK_PTR(drawn[0].what, &models[0]);
    CHECK_VEC(drawn[0].at, 1.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &models[1]);
    CHECK_VEC(drawn[1].at, 11.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[2].what, &models[3]);
    CHECK_VEC(drawn[2].at, 1001.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[3].what, &models[2]);
    CHECK_VEC(drawn[3].at, 100.0F, 0.0F, 0.0F);
}

TEST(a_tree_leaves_the_matrix_stack_as_it_was)
{
    int i;

    tree();
    for (i = 0; i < 6; i++) {
        njPushMatrix(NULL);
    }
    draw_object(&nodes[0], none);
    CHECK_INT(_stack_size_, 7);
}

TEST(a_node_turns_and_scales_with_or_without_a_model)
{
    int bare;

    for (bare = 0; bare < 2; bare++) {
        tree();
        nodes[0].sibling = nodes[1].sibling = NULL;
        nodes[0].model = bare ? NULL : &models[0];
        nodes[0].ang[2] = 0x4000;
        nodes[0].scl[0] = 2.0F;
        draws = 0;
        draw_object(&nodes[0], none);
        CHECK_INT(draws, bare ? 1 : 2);
        CHECK_PTR(drawn[draws - 1].what, &models[1]);
        CHECK_VEC(drawn[draws - 1].at, 1.0F, 20.0F, 0.0F);
        CHECK_VEC(drawn[draws - 1].x, 0.0F, 2.0F, 0.0F);
        nodes[0].ang[2] = 0;
        nodes[0].ang[1] = 0x4000;
        draws = 0;
        draw_object(&nodes[0], none);
        CHECK_VEC(drawn[draws - 1].at, 1.0F, 0.0F, -20.0F);
        nodes[0].ang[1] = 0;
        nodes[0].ang[0] = 0x4000;
        nodes[1].pos[0] = 0.0F;
        nodes[1].pos[1] = 5.0F;
        draws = 0;
        draw_object(&nodes[0], none);
        CHECK_VEC(drawn[draws - 1].at, 1.0F, 0.0F, 5.0F);
        nodes[0].ang[0] = 0;
        nodes[1].pos[1] = 0.0F;
    }
}

TEST(an_override_draws_its_node_unmoved)
{
    const struct draw_override overrides[] = {
        {&nodes[3], NULL}, {&nodes[1], own_draw}, {NULL, NULL}};

    tree();
    draw_object(&nodes[0], overrides);
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &models[0]);
    /* its parent's place, as the override moves it itself */
    CHECK_PTR(drawn[1].what, &nodes[1]);
    CHECK_VEC(drawn[1].at, 1.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[2].what, &models[2]);
}

TEST(an_override_of_a_node_with_no_model_is_not_asked)
{
    const struct draw_override overrides[] = {{&nodes[0], own_draw},
                                              {NULL, NULL}};

    tree();
    nodes[0].model = NULL;
    nodes[0].child = nodes[0].sibling = NULL;
    draw_object(&nodes[0], overrides);
    CHECK_INT(draws, 0);
}

TEST(a_point_goes_its_distance_toward_another)
{
    NJS_POINT3 start = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 target = {1.0F, 5.0F, 7.0F};
    NJS_POINT3 out;

    point_toward(&start, &target, 10.0F, &out);
    CHECK_VEC(out, 1.0F, 8.0F, 11.0F);
    /* the image's test lets NaN out here, which the port repairs */
    point_toward(&start, &start, 10.0F, &out);
    CHECK_VEC(out, 1.0F, 2.0F, 3.0F);
}

TEST(spheres_go_to_ninjas_test)
{
    NJS_POINT3 one = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 two = {4.0F, 5.0F, 6.0F};

    CHECK_INT(spheres_overlap(&one, &two, 7.0F, 8.0F), 1);
    CHECK_VEC(spheres[0].c, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(spheres[0].r, 7.0F);
    CHECK_VEC(spheres[1].c, 4.0F, 5.0F, 6.0F);
    CHECK_FLOAT(spheres[1].r, 8.0F);
}

TEST(angles_measure_forward_and_shortest)
{
    CHECK_INT(angle_forward_distance(0x1000, 0x3000), 0x2000);
    CHECK_INT(angle_forward_distance(0x3000, 0x1000), 0xe000);
    CHECK_INT(angle_forward_distance(0x1000, 0x1000), 0);
    CHECK_INT(angle_forward_distance(-0x1000, 0x21000), 0x2000);
    CHECK_INT(angle_shortest_distance(0x1000, 0x3000), 0x2000);
    CHECK_INT(angle_shortest_distance(0x3000, 0x1000), 0x2000);
    CHECK_INT(angle_shortest_distance(0, 0x8000), 0x8000);
    CHECK_INT(angle_shortest_distance(0, 0x8001), 0x7fff);
}

TEST(an_angle_turns_the_short_way_and_stops_there)
{
    CHECK_INT(angle_turn_toward(0x1000, 0x3000, 0x100), 0x1100);
    CHECK_INT(angle_turn_toward(0x3000, 0x1000, 0x100), 0x2f00);
    CHECK_INT(angle_turn_toward(0x2f80, 0x3000, 0x100), 0x3000);
    CHECK_INT(angle_turn_toward(0x3080, 0x3000, 0x100), 0x3000);
    CHECK_INT(angle_turn_toward(0x3000, 0x3000, 0x100), 0x3000);
    CHECK_INT(angle_turn_toward(0x0010, 0xff00, 0x100), 0xff10);
    CHECK_INT(angle_turn_toward(0xfff0, 0x0800, 0x100), 0x00f0);
    CHECK_INT(angle_turn_toward(0, 0x8000, 0x100), 0x100);
    CHECK_INT(angle_turn_toward(0x2f00, 0x3000, 0x100), 0x3000);
    CHECK_INT(angle_turn_toward(0x3100, 0x3000, 0x100), 0x3000);
    CHECK_INT(angle_turn_toward(-0x1000, 0x2f000, 0x100), 0xf000);
    /* just past half round, and a turn that ends half round */
    CHECK_INT(angle_turn_toward(0, 0x8001, 0x100), 0xff00);
    CHECK_INT(angle_turn_toward(0, 0x8001, 0xffff), 1);
    CHECK_INT(angle_turn_toward(0, 0x8000, 0), 0);
    CHECK_INT(angle_turn_toward(0, 0x100, 0x80ff), 0x100);
}

static struct hud_layout layout = {
    {100.0F, 50.0F}, {2.0F, 3.0F}, {16.0F, 1.0F}};

static void check_digits(int value, int digits, const char *expected)
{
    int i;

    sprites_drawn = 0;
    hud_draw_digits(&layout, value, digits);
    CHECK_INT(sprites_drawn, strlen(expected));
    for (i = 0; i < sprites_drawn; i++) {
        CHECK_INT(sprites[i].digit, expected[i] - '0');
        CHECK_FLOAT(sprites[i].x, 100.0F + (i * 16.0F));
        CHECK_FLOAT(sprites[i].y, 50.0F + i);
        CHECK_FLOAT(sprites[i].sx, 2.0F);
        CHECK_FLOAT(sprites[i].sy, 3.0F);
        CHECK_NEAR(sprites[i].depth, -10.0F - ((5 - digits + i) * 0.001F),
                   1e-5F);
    }
}

TEST(digits_draw_the_last_of_a_number)
{
    check_digits(12345, 5, "12345");
    check_digits(10000, 5, "10000");
    check_digits(1000, 5, "01000");
    check_digits(100, 5, "00100");
    check_digits(1, 5, "00001");
    check_digits(100000, 5, "99999");
    check_digits(-5, 5, "00000");
    check_digits(7, 3, "007");
    check_digits(1234, 4, "1234");
    check_digits(9, 1, "9");
    check_digits(0, 0, "");
    /* held to one digit more than it draws */
    check_digits(150, 2, "50");
    check_digits(999, 2, "99");
    check_digits(1500, 2, "99");
    check_digits(12, 1, "2");
    check_digits(100, 1, "9");
}

TEST(a_time_draws_a_colon_between_its_pairs)
{
    static const int digits[5] = {1, 2, COLON, 3, 4};
    int i;

    layout.spacing.y = 0.0F;
    hud_draw_time(&layout, 12, 34);
    CHECK_INT(sprites_drawn, 5);
    for (i = 0; i < 5; i++) {
        CHECK_INT(sprites[i].digit, digits[i]);
        CHECK_FLOAT(sprites[i].x, 100.0F + (i * 16.0F));
        CHECK_FLOAT(sprites[i].y, 50.0F);
        CHECK_FLOAT(sprites[i].sx, 2.0F);
        CHECK_FLOAT(sprites[i].sy, 3.0F);
    }
    CHECK_FLOAT(layout.pos.x, 100.0F);
}

TEST(a_line_faces_its_angles)
{
    struct angles ang = {0, 0x4000, 0};
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    njInitMatrix(stack, 16, 0);
    njTranslate(NULL, 50.0F, 0.0F, 0.0F);
    njPushMatrix(NULL);
    draw_line_facing(&ang, &pos, 10.0F);
    CHECK_INT(_stack_size_, 2);
    CHECK_VEC(line[0], 1.0F, 2.0F, 3.0F);
    CHECK_VEC(line[1], 11.0F, 2.0F, 3.0F);
    ang.y = 0;
    ang.x = 0x4000;
    draw_line_facing(&ang, &pos, 10.0F);
    CHECK_VEC(line[1], 1.0F, -8.0F, 3.0F);
}
