/* modules/b_egm1/barrier.c: the Egg Hornet's barrier: its fades, its
 * textures, and where it is drawn */
#include "check.h"

#include <ninja.h>
#include <string.h>

void draw_shell(NJS_OBJECT *object);
#define njSimpleDrawObject draw_shell
#include "b_egm1/barrier.c"
#undef njSimpleDrawObject

#include "system/port.h"

#include "modules/b_egm1/hornet.h"

static struct barrier *const barrier = &hornet.barrier;
static NJS_MODEL shell_model;
static NJS_MATERIAL shell_paint;
static int shells, untimed;
static Bool diving;
static NJS_POINT3 shell_at[2], shell_top[2], shell_nose[2];
static Float alpha, white;

void draw_shell(NJS_OBJECT *object)
{
    CHECK_PTR(object, &egg_hornet_barrier_object);
    CHECK_INT(untimed, 1);
    CHECK(shells < 2);
    shell_at[shells] = placed(0.0F, 0.0F, 0.0F);
    shell_top[shells] = placed(0.0F, 0.0F, 1.0F);
    shell_nose[shells++] = placed(1.0F, 0.0F, 0.0F);
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

Bool egg_hornet_diving(struct task *task)
{
    CHECK_PTR(task, &boss);
    return diving;
}

void draw_set_material(Float a, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red, green);
    CHECK_FLOAT(red, blue);
    if (red == 0.0F) {
        alpha = a;
    } else {
        white = a + red;
    }
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &egm1barrier_texlist);
    return 0;
}

static void begin(void)
{
    hornet_begin(FLIGHT_DIVE);
    memset(&shell_paint, 0, sizeof shell_paint);
    shell_model.mats = &shell_paint;
    egg_hornet_barrier_object.model = &shell_model;
    shells = untimed = 0;
    diving = FALSE;
    frame_step = 0;
    frame_later_draws = FALSE;
    alpha = white = -5.0F;
    memset(barrier, 0xcd, sizeof *barrier);
    egg_hornet_barrier_init(barrier);
    egg_hornet_barrier_set_owner(barrier, &boss);
}

static void step(int count)
{
    while (count-- > 0) {
        egg_hornet_barrier_step(barrier);
    }
}

TEST(it_starts_hidden_and_blends_by_adding)
{
    begin();
    shell_paint.attrflags = 0xffffffff;
    egg_hornet_barrier_init(barrier);
    CHECK_INT((int)(shell_paint.attrflags & (NJD_SA_MASK | NJD_DA_MASK)),
              (int)(NJD_SA_SRC | NJD_DA_ONE));
    CHECK_INT((int)(shell_paint.attrflags | NJD_SA_MASK | NJD_DA_MASK), -1);
    CHECK_INT(barrier->state, BARRIER_OFF);
    egg_hornet_barrier_draw(barrier);
    CHECK_INT(shells, 0);
    step(100);
    CHECK_INT(barrier->state, BARRIER_OFF);
}

TEST(it_fades_in_and_out_as_asked)
{
    begin();
    CHECK_INT(egg_hornet_barrier_request(barrier, BARRIER_SHOW), TRUE);
    step(1);
    CHECK_INT(barrier->state, BARRIER_FADING_IN);
    CHECK_NEAR(barrier->alpha_offset, -0.975F, 1e-5F);
    step(19);
    CHECK_NEAR(barrier->alpha_offset, -0.5F, 1e-4F);
    CHECK_INT(barrier->request, BARRIER_SHOW);
    step(21);
    CHECK_INT(barrier->state, BARRIER_ON);
    CHECK_INT(barrier->request, BARRIER_KEEP);
    CHECK_NEAR(barrier->alpha_offset, 0.0F, 0.03F);
    step(10);
    CHECK_INT(barrier->state, BARRIER_ON);
    egg_hornet_barrier_request(barrier, BARRIER_HIDE);
    step(1);
    CHECK_INT(barrier->state, BARRIER_FADING_OUT);
    CHECK_NEAR(barrier->alpha_offset, -0.025F, 1e-5F);
    step(37);
    CHECK_INT(barrier->state, BARRIER_FADING_OUT);
    step(3);
    CHECK_INT(barrier->state, BARRIER_OFF);
    CHECK_INT(barrier->request, BARRIER_KEEP);
}

TEST(a_new_ask_starts_its_fade_over)
{
    begin();
    egg_hornet_barrier_request(barrier, BARRIER_SHOW);
    step(10);
    egg_hornet_barrier_request(barrier, BARRIER_HIDE);
    step(1);
    CHECK_NEAR(barrier->fade, 0.975F, 1e-5F); /* from fully shown */
    egg_hornet_barrier_request(barrier, BARRIER_SHOW);
    step(1);
    CHECK_NEAR(barrier->fade, 0.025F, 1e-5F); /* and from hidden */
}

TEST(it_turns_through_eight_textures)
{
    int i;

    begin();
    shell_paint.attr_texId = 0xa0000123;
    for (i = 1; i <= 40; i++) {
        step(1);
        CHECK_INT((int)(shell_paint.attr_texId & 0x1fffffff), (i / 2) % 8);
        CHECK_INT((int)(shell_paint.attr_texId >> 29), 5);
    }
}

TEST(it_is_drawn_twice_below_him)
{
    begin();
    barrier->state = BARRIER_ON;
    barrier->alpha_offset = -0.25F;
    egg_hornet_barrier_draw(barrier);
    CHECK_INT(shells, 2);
    CHECK_FLOAT(alpha, -0.25F);
    CHECK_FLOAT(white, 2.0F);
    CHECK_AT(shell_at[0], 832.0F, 175.0F, 1000.0F);
    CHECK_AT(shell_top[0], 832.0F, 177.0F, 1000.0F); /* its z points up */
    CHECK_AT(shell_at[1], 832.0F, 175.0F, 1000.0F);
    CHECK_AT(shell_top[1], 832.0F, 177.4F, 1000.0F);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
}

TEST(it_turns_as_he_does_in_his_dive_or_not)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        diving = i;
        barrier->state = BARRIER_ON;
        boss_body.ang.x = 0x2000;
        boss_body.ang.y = 0x4000;
        egg_hornet_barrier_draw(barrier);
        /* flying, his heading turns first; diving, his pitch does */
        CHECK_NEAR(shell_nose[0].z - 1000.0F, i ? -2.0F : -1.4142F, 0.02F);
    }
}

TEST(it_draws_for_a_split_frames_second_picture)
{
    static const struct {
        int step, later, drawn;
    } cases[] = {{0, FALSE, 2}, {1, FALSE, 0}, {1, TRUE, 2}, {2, TRUE, 0}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        barrier->state = BARRIER_FADING_OUT;
        frame_step = cases[i].step;
        frame_later_draws = cases[i].later;
        egg_hornet_barrier_draw(barrier);
        CHECK_INT(shells, cases[i].drawn);
        CHECK_INT(untimed, 0);
    }
}
