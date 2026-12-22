/* src/effect/blast_dome.c: the ball of bands of a blast */
#include "check.h"

#include "effect/blast_dome.c"

static NJS_MODEL *drawn;

void draw_model(NJS_MODEL *model)
{
    drawn = model;
}

static void check_point(int band, int side, int bottom, Float x, Float y,
                        Float z)
{
    NJS_POINT3 *point =
        &dome_points.point[(((band * SIDES) + side) * 2) + bottom];

    CHECK_NEAR(point->x, x, 0.00002F);
    CHECK_NEAR(point->y, y, 0.00002F);
    CHECK_NEAR(point->z, z, 0.00002F);
}

/* each band's rings lie on the unit ball, the lower one on the next band's
 * upper */
static void check_rings(Float blend)
{
    int band, side;

    for (band = 0; band < BANDS; band++) {
        Float top_y = njCos(band * 0x1000), top_r = njSin(band * 0x1000);
        Float low_y = njCos((band + 1) * 0x1000);
        Float low_r = njSin((band + 1) * 0x1000);

        top_y = low_y + (blend * (top_y - low_y));
        top_r = low_r + (blend * (top_r - low_r));
        for (side = 0; side < SIDES; side++) {
            Float x = njCos(side * 0x2000), z = njSin(side * 0x2000);

            check_point(band, side, 0, top_r * x, top_y, top_r * z);
            check_point(band, side, 1, low_r * x, low_y, low_r * z);
        }
    }
}

TEST(the_domes_points)
{
    blast_dome_init();
    check_point(0, 0, 0, 0.0F, 1.0F, 0.0F);
    check_point(3, 2, 1, 0.0F, 0.0F, 1.0F);
    check_point(4, 4, 0, -1.0F, 0.0F, 0.0F);
    check_point(7, 5, 1, 0.0F, -1.0F, 0.0F);
    check_rings(1.0F);
}

TEST(the_domes_strips)
{
    int band, i;

    blast_dome_init();
    for (band = 0; band < BANDS; band++) {
        Sint16 *strip = &dome_strips[band * 19];

        CHECK_INT(strip[0], 18);
        for (i = 0; i < 16; i++) {
            CHECK_INT(strip[1 + i], (band * 16) + i);
        }
        CHECK_INT(strip[17], band * 16);
        CHECK_INT(strip[18], (band * 16) + 1);
    }
}

TEST(the_dome_is_made_once)
{
    blast_dome_init();
    dome_points.coord[1] = 5.0F;
    blast_dome_init();
    CHECK_FLOAT(dome_points.coord[1], 5.0F);
}

static void check_uvs(int scroll)
{
    int band, i;

    for (band = 0; band < BANDS; band++) {
        for (i = 0; i <= SIDES; i++) {
            NJS_COLOR *uv = &dome_uvs.uv[((band * 9) + i) * 2];
            int top = scroll + (((band * 9) + i) * 64);

            CHECK_INT(uv[0].tex.u, i * 64);
            CHECK_INT(uv[0].tex.v, top);
            CHECK_INT(uv[1].tex.u, i * 64);
            CHECK_INT(uv[1].tex.v, top + 63);
        }
    }
}

TEST(the_domes_texture_scrolls)
{
    blast_dome_init();
    check_uvs(0);
    blast_dome_scroll(100);
    check_uvs(100);
    blast_dome_scroll(-7);
    check_uvs(-7);
}

TEST(the_bands_thin)
{
    blast_dome_init();
    blast_dome_blend(0.25F);
    check_rings(0.25F);
    blast_dome_blend(0.0F);
    check_rings(0.0F);
    blast_dome_blend(1.0F);
    check_rings(1.0F);
}

TEST(the_domes_alpha)
{
    dome_model.mats = &dome_material;
    blast_dome_set_alpha(0.5F);
    CHECK_INT(dome_material.diffuse.argb.a, 127);
    blast_dome_set_alpha(-0.5F);
    CHECK_INT(dome_material.diffuse.argb.a, 0);
    blast_dome_set_alpha(1.5F);
    CHECK_INT(dome_material.diffuse.argb.a, 255);
    blast_dome_set_alpha(0.0F);
    CHECK_INT(dome_material.diffuse.argb.a, 0);
    blast_dome_set_alpha(1.0F);
    CHECK_INT(dome_material.diffuse.argb.a, 255);
}

TEST(the_dome_draws)
{
    blast_dome_draw();
    CHECK_PTR(drawn, &dome_model);
}
