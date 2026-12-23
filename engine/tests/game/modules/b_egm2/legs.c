/* modules/b_egm2/legs.c: the glows on the Egg Walker's legs, their pulse
 * and their fade, and what a stomp sends out */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

/* the walls' panels come here */
void draw_panel(NJS_POINT3COL *p, Int n, Uint32 attr);
#define njDrawPolygon3D draw_panel
#include "b_egm2/legs.c"
#undef njDrawPolygon3D

#include "modules/b_egm2/walker.h"

#include "system/port.h"

#define DEPTH 100.0F

static int quads, bolts, panels, ripples, leaves, sprites_made, untimed;
static NJS_TEXTURE_VTX quad[LEGS][4];
static int quad_texture;
static NJS_POINT3 bolt, panel_at, panel_side, ripple_at, ripple_top;

/* ---- the fakes ---------------------------------------------------------- */

/* a point's place on the screen, 10 times its share of its depth */
void point_project_centered(NJS_POINT3 *pos, NJS_POINT3 *out)
{
    NJS_POINT3 from = *pos;

    out->x = from.x * 10.0F / from.z;
    out->y = from.y * 10.0F / from.z;
    out->z = from.z;
}

void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag)
{
    CHECK_INT(count, 4);
    CHECK_INT(flag, TRUE);
    CHECK(quads < LEGS);
    memcpy(quad[quads++], polygon, sizeof quad[0]);
    quad_texture = tex;
}

void njColorBlendingMode(Int target, Int mode)
{
    (void)target;
    (void)mode;
}

void lightning_create(NJS_POINT3 *pos, Float size)
{
    CHECK_FLOAT(size, 1.0F);
    bolt = *pos;
    bolts++;
}

void sprite_init(NJS_SPRITE *sprite, NJS_TEXLIST *list, NJS_TEXANIM *anims)
{
    CHECK_PTR(sprite, &leg_glow_sprite);
    CHECK_PTR(list, &egm2_effect_texlist);
    CHECK_PTR(anims, leg_glow_texanims);
    sprites_made++;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    leaves++;
    return FALSE;
}

void draw_panel(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, side = {1.0F, 1.0F, 0.0F};

    CHECK_PTR(p, wall_polygon);
    CHECK_INT(n, 4);
    CHECK_INT((int)attr, NJD_FILL | NJD_TRANSPARENT);
    CHECK_INT(untimed, 1);
    if (panels++ % 12 == 3) { /* the one a quarter round */
        njCalcPoint(NULL, &origin, &panel_at);
        njCalcPoint(NULL, &side, &panel_side);
    }
}

void njDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, one = {1.0F, 1.0F, 0.0F};

    CHECK_PTR(object, &amy_shock_object);
    CHECK_INT(untimed, 1);
    njCalcPoint(NULL, &origin, &ripple_at);
    njCalcPoint(NULL, &one, &ripple_top);
    ripples++;
}

/* ---- the setting -------------------------------------------------------- */

static void begin(void)
{
    int i;

    walker_begin(EGG_WALKER_WALK);
    quads = bolts = panels = ripples = leaves = sprites_made = untimed = 0;
    frame_step = 0;
    frame_later_draws = FALSE;
    _nj_near_clip_ = 1.0F;
    pulse_frames = 0;
    for (i = 0; i < LEGS; i++) {
        part_at[PART_LEGS + i].x = 10.0F * (Float)i;
        part_at[PART_LEGS + i].y = 50.0F;
        part_at[PART_LEGS + i].z = DEPTH;
        wall_base_colors[i].color = 0xffffffff;
        leg_glow_sizes[i] = 0.0F;
    }
    egg_walker_glows_init();
}

static void glow(int count)
{
    while (count-- > 0) {
        quads = 0;
        egg_walker_glows_step(&boss);
    }
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

/* the middle of a glow's square, back in the world */
static Float glow_x(int i)
{
    return ((quad[i][0].x + quad[i][2].x) / 2.0F - SCREEN_MIDDLE_X) * DEPTH /
           10.0F;
}

/* ---- the glows ---------------------------------------------------------- */

TEST(only_a_struck_leg_glows)
{
    static const struct {
        int state;
        Bool glows;
    } cases[] = {{LEG_NONE, FALSE},
                 {LEG_GLOW, TRUE},
                 {LEG_SELECTED, FALSE},
                 {LEG_FADE, TRUE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        CHECK_INT(sprites_made, 1);
        walker.legs[2] = (Uint8)cases[i].state;
        glow(1);
        CHECK_INT(quads, cases[i].glows);
        quads = 0;
        egg_walker_glows_redraw(&boss);
        CHECK_INT(quads, cases[i].glows);
        CHECK_INT(bolts, cases[i].state == LEG_FADE);
    }
}

TEST(a_glow_is_a_square_beside_its_leg)
{
    int turn, i;

    for (turn = 0; turn < 2; turn++) {
        begin();
        boss_body.ang.y = turn * 0x8000;
        memset(walker.legs, LEG_GLOW, LEGS);
        glow(1);
        CHECK_INT(quads, LEGS);
        for (i = 0; i < LEGS; i++) {
            Float side = (i % 2 == 0) == (turn == 0) ? 5.7F : -5.7F;

            CHECK_NEAR(glow_x(i), (10.0F * (Float)i) + side, 0.01F);
            CHECK_NEAR(quad[i][2].x - quad[i][0].x, 4.0F, 1e-3F);
            CHECK_NEAR(quad[i][1].y - quad[i][0].y, 4.0F, 1e-3F);
            CHECK_NEAR(quad[i][0].y, 5.0F - 2.0F + SCREEN_MIDDLE_Y, 1e-3F);
            CHECK_FLOAT(quad[i][0].x, quad[i][1].x);
            CHECK_FLOAT(quad[i][2].x, quad[i][3].x);
            CHECK_FLOAT(quad[i][1].y, quad[i][3].y);
            CHECK_NEAR(quad[i][3].z, 1.0F / 90.0F, 1e-6F);
            CHECK_FLOAT(quad[i][1].u, 0.0F);
            CHECK_FLOAT(quad[i][1].v, 1.0F);
            CHECK_FLOAT(quad[i][2].u, 1.0F);
            CHECK_FLOAT(quad[i][2].v, 0.0F);
        }
        quads = 0;
        egg_walker_glows_redraw(&boss); /* the same again */
        CHECK_INT(quads, LEGS);
        for (i = 0; i < LEGS; i++) {
            Float side = (i % 2 == 0) == (turn == 0) ? 5.7F : -5.7F;

            CHECK_NEAR(glow_x(i), (10.0F * (Float)i) + side, 0.01F);
        }
    }
    begin();
    boss_body.ang.y = 0x4000; /* now along z, nearer or farther */
    memset(walker.legs, LEG_GLOW, LEGS);
    glow(1);
    CHECK_NEAR(quad[0][0].z, 1.0F / (90.0F + 5.7F), 1e-6F);
    CHECK_NEAR(quad[1][0].z, 1.0F / (90.0F - 5.7F), 1e-6F);
    quads = 0;
    egg_walker_glows_redraw(&boss);
    CHECK_NEAR(quad[2][0].z, 1.0F / (90.0F + 5.7F), 1e-6F);
    CHECK_NEAR(quad[3][0].z, 1.0F / (90.0F - 5.7F), 1e-6F);
}

TEST(the_glows_pulse)
{
    static const struct {
        int frames;
        Uint32 color;
    } cases[] = {{17, 0x8fffffff}, {53, 0x0fffffff}, {71, 0x3fffffff}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        walker.legs[0] = LEG_GLOW;
        pulse_frames = (Uint16)cases[i].frames;
        glow(1);
        CHECK_INT((int)(quad[0][0].col >> 24), (int)(cases[i].color >> 24));
        CHECK_INT((int)(quad[0][3].col & 0xffffff), 0xffffff);
        quads = 0;
        egg_walker_glows_redraw(&boss);
        CHECK_INT((int)(quad[0][1].col >> 24), (int)(cases[i].color >> 24));
        CHECK_INT(pulse_frames, cases[i].frames + 1);
    }
}

TEST(the_glows_play_three_textures_of_four_frames)
{
    int i;

    begin();
    walker.legs[0] = LEG_GLOW;
    for (i = 1; i < 30; i++) {
        glow(1);
        CHECK_INT(quad_texture, 0x631fd + ((i / 4) % 3));
    }
    frame_step = 1;
    glow(1);
    CHECK_INT(quads, 0);
    CHECK_FLOAT(glow_frames, 29.0F);
}

TEST(a_struck_glow_shrinks_and_gives_off_lightning)
{
    begin();
    walker.legs[0] = LEG_GLOW;
    glow(1);
    walker.legs[0] = LEG_FADE;
    glow(50);
    CHECK_NEAR(leg_glow_sizes[0], 0.5F, 1e-4F);
    CHECK_NEAR(quad[0][2].x - quad[0][0].x, 2.0F, 1e-3F);
    CHECK_INT(bolts, 50);
    CHECK_NEAR(bolt.x, 5.7F, 1e-2F);
    roll_all(0.0F);
    glow(60);
    CHECK_FLOAT(leg_glow_sizes[0], 0.0F);
    CHECK_INT(bolts, 110); /* the lightning goes on */
    CHECK_NEAR(bolt.x, 5.7F - 10.0F, 1e-2F);
    CHECK_NEAR(bolt.y, 40.0F, 1e-2F);
    CHECK_NEAR(bolt.z, 90.0F, 1e-2F);
}

TEST(a_glow_too_near_the_eye_is_not_drawn)
{
    static const struct {
        Float z;
        int drawn;
    } cases[] = {{10.9F, 0}, {11.1F, 1}, {-50.0F, 0}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        part_at[PART_LEGS].z = cases[i].z;
        walker.legs[0] = LEG_GLOW;
        glow(1);
        CHECK_INT(quads, cases[i].drawn);
        CHECK_FLOAT(leg_glow_sizes[0], 1.0F);
    }
}

/* ---- the stomps --------------------------------------------------------- */

TEST(a_stomp_starts_at_a_foot_or_at_player_0)
{
    int foot;

    for (foot = 0; foot < 6; foot++) {
        begin();
        hero.pos.x = 99.0F;
        hero.pos.y = 44.0F;
        part_at[PART_FEET].x = 1.0F;
        part_at[PART_FEET + 1].x = 2.0F;
        part_at[PART_FEET + 2].x = 3.0F;
        part_at[PART_FEET + 3].x = 4.0F;
        egg_walker_stomp_create(foot);
        CHECK_INT(made, 1);
        CHECK_FLOAT(CHILD(0)->pos.x, foot < 4 ? (Float)foot + 1.0F : 99.0F);
        CHECK_FLOAT(CHILD(0)->pos.y, STAND_Y);
        CHECK_INT(children[0].collision.kind, COLLISION_ITEM);
        CHECK_FLOAT(children[0].collision.radius, 100.0F);
    }
    no_tasks = TRUE;
    egg_walker_stomp_create(0);
    CHECK_INT(made, 1);
}

TEST(a_stomp_widens_for_31_steps)
{
    begin();
    hero.pos.x = 5.0F;
    egg_walker_stomp_create(LEGS);
    step(0, 1);
    CHECK_NEAR(children[0].shapes[0].radius, 74.0F / 30.0F, 1e-4F);
    CHECK_INT(made, 3); /* a ripple and a wall */
    CHECK_FLOAT(CHILD(1)->pos.x, 5.0F);
    CHECK_FLOAT(CHILD(1)->pos.y, 0.0F);
    CHECK_FLOAT(CHILD(2)->pos.x, 5.0F);
    CHECK_FLOAT(CHILD(2)->pos.y, 0.0F);
    CHECK_PTR(children[1].task.step, stomp_ripple_step);
    CHECK_PTR(children[2].task.step, stomp_wall_step);
    step(0, 29);
    CHECK_NEAR(children[0].shapes[0].radius, 74.0F, 1e-3F);
    CHECK_INT(killed, 0);
    no_tasks = TRUE;
    step(0, 1);
    CHECK_INT(killed, 1);
    CHECK_INT(made, 61);
    CHECK_NEAR(children[0].shapes[0].radius, 74.0F * 31.0F / 30.0F, 1e-3F);
    CHECK_INT(registered, 31);
}

/* a stomp's first step at 5, whose ripple is child 1 and wall child 2 */
static void stomp(void)
{
    begin();
    hero.pos.x = 5.0F;
    hero.pos.z = 7.0F;
    egg_walker_stomp_create(LEGS);
    step(0, 1);
}

TEST(a_wall_widens_rises_and_fades)
{
    stomp();
    step(2, 1);
    CHECK_FLOAT(CHILD(2)->scl.x, 4.5F);
    CHECK_FLOAT(CHILD(2)->scl.z, 4.5F);
    CHECK_NEAR(CHILD(2)->scl.y, 0.3136F, 1e-3F);
    CHECK_INT(panels, 12);
    CHECK_INT(leaves, 1);
    CHECK_INT(wall_colors[0].argb.r, 7);
    CHECK_INT(untimed, 0);
    step(2, 14);
    CHECK_NEAR(CHILD(2)->scl.x, 25.5F, 1e-3F);
    CHECK_NEAR(CHILD(2)->scl.y, 3.0F, 1e-3F);
    CHECK_INT(wall_colors[1].argb.r, 3);
    CHECK_INT(wall_colors[2].argb.g, 3);
    CHECK_INT(wall_colors[3].argb.b, 3);
    CHECK_NEAR(panel_at.x, 5.0F, 1e-3F);
    CHECK_NEAR(panel_at.z, 7.0F, 1e-3F);
    CHECK_NEAR(panel_side.y, 3.0F, 1e-3F);
    CHECK_NEAR(fabsf(panel_side.z - 7.0F), 25.5F, 0.05F);
    step(2, 14);
    CHECK_INT(killed, 0);
    step(2, 1);
    if (killed == 0) { /* 30 thirtieths may leave a trace */
        step(2, 1);
    }
    CHECK_INT(killed, 1);
}

TEST(a_ripple_widens_rises_and_fades)
{
    stomp();
    step(1, 1);
    CHECK_NEAR(CHILD(1)->scl.x, 22.32F, 1e-3F);
    CHECK_INT(ripples, 1);
    step(1, 14);
    CHECK_NEAR(CHILD(1)->scl.x, 54.8F, 1e-2F);
    CHECK_NEAR(CHILD(1)->scl.z, 54.8F, 1e-2F);
    CHECK_NEAR(ripple_at.x, 5.0F, 1e-3F);
    CHECK_NEAR(ripple_at.y, 0.0F, 1e-3F);
    CHECK_NEAR(ripple_at.z, 7.0F, 1e-3F);
    CHECK_NEAR(ripple_top.x, 59.8F, 1e-2F);
    CHECK_NEAR(ripple_top.y, 3.0F, 1e-3F);
    step(1, 14);
    CHECK_INT(killed, 0);
    step(1, 1);
    if (killed == 0) {
        step(1, 1);
    }
    CHECK_INT(killed, 1);
    CHECK_INT(leaves, 0);
}

TEST(waves_draw_for_a_split_frames_second_picture)
{
    static const struct {
        int step, later;
        Bool drawn;
    } cases[] = {
        {0, FALSE, TRUE}, {1, FALSE, FALSE}, {1, TRUE, TRUE}, {2, TRUE, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        stomp();
        frame_step = cases[i].step;
        frame_later_draws = cases[i].later;
        step(1, 1);
        step(2, 1);
        CHECK_INT(ripples, cases[i].drawn);
        CHECK_INT(panels, cases[i].drawn * 12);
        CHECK_INT(leaves, cases[i].step == 0);
        CHECK_INT(untimed, 0);
        CHECK_FLOAT(CHILD(2)->scl.x, 4.5F); /* it widens on every step */
    }
}
