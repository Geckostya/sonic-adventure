/* modules/shooting/gauge.c: the bar of the tornado's lives */
#include "check.h"

#include "shooting/gauge.c"

#include "src/object/objects.h"

static struct {
    int piece;
    Float x, wide;
} pieces[64];
static int count;

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sprite, &gauge_sprite);
    CHECK(count < 64);
    pieces[count].piece = n;
    pieces[count].x = sprite->p.x;
    pieces[count++].wide = n == PIECE_FRAME_END  ? gauge_frame_end.sx
                           : n == PIECE_FILL_END ? gauge_fill_end.sx
                                                 : PIECE_SIZE;
}

void njColorBlendingMode(Int target, Int mode)
{
}

#define GAUGE (&MADE(0)->task)

static void step(int steps)
{
    while (steps--) {
        count = 0;
        gauge_step(GAUGE);
    }
}

/* the width drawn of a bar's pieces, its whole and its end */
static Float width(int whole, int end)
{
    Float sum = 0.0F;
    int i;

    for (i = 0; i < count; i++) {
        if (pieces[i].piece == whole || pieces[i].piece == end) {
            sum += pieces[i].wide;
        }
    }
    return sum;
}

TEST(it_fills_a_life_a_second)
{
    world_begin();
    gauge_create(10, 20, 3);
    CHECK_FLOAT(gauge_health, 3.0F);
    step(60);
    CHECK_NEAR(gauge_filled, 1.0F, 1e-4F);
    CHECK_FLOAT(width(PIECE_FRAME, PIECE_FRAME_END), 3.0F * UNIT_SIZE);
    step(119);
    CHECK_INT(GAUGE->work->mode, GAUGE_FILL);
    step(2);
    CHECK_INT(GAUGE->work->mode, GAUGE_FOLLOW);
    CHECK_FLOAT(gauge_filled, 3.0F);
    CHECK_FLOAT(width(PIECE_FILL, PIECE_FILL_END), 3.0F * UNIT_SIZE);
}

TEST(it_falls_slowly_and_rises_at_once)
{
    world_begin();
    gauge_create(10, 20, 3);
    step(200);
    gauge_health = 2.0F;
    step(30);
    CHECK_NEAR(gauge_filled, 2.5F, 1e-4F);
    step(40);
    CHECK_FLOAT(gauge_filled, 2.0F);
    gauge_health = 3.0F;
    step(1);
    CHECK_FLOAT(gauge_filled, 3.0F);
    CHECK_LOG("%s", "");
}

TEST(the_fill_runs_left_from_the_cap_in_pieces)
{
    int i;
    Float x = 276.0F;

    world_begin();
    gauge_create(10, 20, 2);
    step(90); /* a life and a half, 48 pixels but for the rounding */
    CHECK_INT(pieces[0].piece, PIECE_LABEL);
    CHECK_FLOAT(pieces[0].x, 200.0F);
    CHECK_INT(pieces[1].piece, PIECE_CAP);
    for (i = 0; i < count; i++) {
        if (pieces[i].piece == PIECE_FILL ||
            pieces[i].piece == PIECE_FILL_END) {
            x -= pieces[i].wide;
            CHECK_FLOAT(pieces[i].x, x);
        }
    }
    CHECK_NEAR(x, 276.0F - 48.0F, 1.0F);
}

/* with no lives the frame shrinks as the last life drains, then the gauge
 * goes */
TEST(with_no_lives_it_drains_and_goes)
{
    int steps;

    world_begin();
    gauge_create(10, 20, 5);
    step(400);
    gauge_health = 1.0F;
    step(400);
    CHECK_FLOAT(gauge_filled, 1.0F);
    gauge_health = 0.0F;
    step(30);
    CHECK_NEAR(gauge_length, 2.5F, 1e-3F);
    for (steps = 0; world_log[0] == 0; steps++) {
        CHECK(steps < 100);
        step(1);
    }
    CHECK_NEAR(steps, 30, 1);
    CHECK_LOG("destroy;");
    CHECK_INT(count, 0);
}

/* the frame is the fill times the units, right only once a life or less is
 * left: from more, the frame springs past the bar's own length */
TEST(lives_lost_at_once_stretch_the_frame)
{
    world_begin();
    gauge_create(10, 20, 5);
    step(400);
    gauge_health = 0.0F;
    step(1);
    CHECK_NEAR(gauge_length, 5.0F * (5.0F - FILL_STEP), 1e-3F);
}

TEST(a_hidden_hud_hides_it)
{
    world_begin();
    gauge_create(10, 20, 5);
    hud_hidden = -1;
    step(10);
    CHECK_INT(count, 0);
    CHECK_NEAR(gauge_filled, 10.0F * FILL_STEP, 1e-5F);
}

/* the place it is given is kept, and nothing draws there */
TEST(its_place_moves_nothing)
{
    world_begin();
    gauge_create(0, 20, 5);
    CHECK_VEC(GAUGE->work->pos, 288.0F, 420.0F, 0.0F, 0.0F);
    gauge_create_child(7, 8, 4, SELF);
    CHECK_PTR(SELF->child, &MADE(1)->task);
    CHECK_VEC(MADE(1)->body.work.pos, 7.0F, 8.0F, 30.0F, 0.0F);
    CHECK_INT(gauge_units, 4);
    count = 0;
    gauge_step(&MADE(1)->task);
    CHECK_FLOAT(pieces[1].x, 276.0F);
}
