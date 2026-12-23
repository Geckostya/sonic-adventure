/* the title a release draws its own way. the reference's menus lay the
 * title's picture out as eight flat pieces (modules/advertise/card_screen.c).
 * the US disc's draw those pieces on a sea that swells, as two models of the
 * menus' own image, and put the logo, PRESS START and the legal lines over it
 * as textures the reference's title lacks. the code is the reference's, so the
 * build holds no such draw: this is the US menus' own, from their image at
 * 0x8c908d48, which marks.py has card_screen_draw call ahead of the
 * reference's.
 *
 * the sea's models are no part of the reference's layout, so the build's data
 * holds none of them. the game decodes the release's own image to its address
 * as it loads the menus, and the draw reads them there, by the addresses the
 * US disc's ADVERTISE.PRS gives them */
#include <ninja.h>
#include <string.h>

#include "draw/draw.h"
#include "draw/model.h"
#include "draw/screen.h"
#include "draw/tree.h"
#include "native.h"
#include "system/util.h"

/* ADVERTISE.PRS's list of the title's textures, and its screens' modes */
extern NJS_TEXLIST ava_gtitle0_texlist;
enum { HIDDEN, OPENING, SHOWN, CLOSING };

/* the US disc's AVA_GTITLE0: the picture's eight pieces, then these */
enum {
    TITLE_PRESS_START = 8,
    TITLE_LOGO_LEFT,
    TITLE_LOGO_RIGHT,
    TITLE_LEGAL_0,
    TITLE_LEGAL_1,
    TITLE_LEGAL_2,
    TITLE_TEAM,
    TITLE_TEXTURES
};

/* the sea in the US disc's image: the object that holds its two halves, and
 * each half's points and normals, SEA_POINTS of each */
#define SEA_OBJECT 0x8c95eb54U
#define SEA_POINTS 1071
static const struct {
    uint32_t points, normals;
} sea_halves[2] = {
    {0x8c94c30cU, 0x8c94f540U},
    {0x8c958690U, 0x8c95b8c4U},
};

static NJS_TEXNAME title_textures[TITLE_TEXTURES];
/* whether the build's release draws this title, the frames it has drawn,
 * those since it opened, up to LEGAL_SHOWN, and PRESS START's phase */
static int ours;
static Uint32 title_frames, title_shown, title_blink;
/* the frames the title shows before PRESS START does, and those after which
 * the legal lines are whole */
#define START_WAIT 180
#define LEGAL_WAIT 30
#define LEGAL_SHOWN 70
/* the US menus draw the logo's glow at a z of 0.5, nearer than the PC
 * backend's near plane, at 1. each of the title's quads lies NEAR times its
 * z away, which keeps their order */
#define NEAR 2.0F

/* the menus' data is as the program starts once more: give the title's list
 * room for the release's textures, which the menus then load and release as
 * they do the reference's eight */
void sa1_title_loaded(void)
{
    ours = !strcmp(native_version, "us");
    if (ours) {
        memset(title_textures, 0, sizeof title_textures);
        ava_gtitle0_texlist.textures = title_textures;
        ava_gtitle0_texlist.nbTexture = TITLE_TEXTURES;
        title_frames = title_shown = title_blink = 0;
    }
}

/* raise each point of a half by the swell: a ring of waves that runs out
 * from the sea's middle and falls off with the distance. a point's normal
 * takes the wave too, less toward the near edge, so the light shows it */
static void sea_swell(int half, Float turn, Float swell)
{
    NJS_POINT3 *point = native_widen(sea_halves[half].points);
    NJS_VECTOR *normal = native_widen(sea_halves[half].normals);

    for (int i = 0; i < SEA_POINTS; i++, point++, normal++) {
        Float reach = njSqrt((point->x * point->x) + (point->z * point->z));
        Float wave = njSin((Angle)((turn - (reach / 0.033F)) * 1024.0F)) /
                     (1.0F + (reach * 0.25F));
        Float far = 1.0F - ((point->z + 21.0F) * (1.0F / 42.0F));

        point->y = 4.3F * wave * swell;
        normal->y = 0.5F * (1.0F + (swell * far * wave));
    }
}

/* PRESS START's alpha at a phase: up to 255 and back down, over 512 */
static Uint32 blink_alpha(Uint32 phase)
{
    return (phase & 0x1ff) >= 0x100 ? 0xffffffffU - phase : phase;
}

/* the US title takes Start only once PRESS START shows: its card screen
 * counts the title's frames and reads no press through the first
 * START_WAIT, where the reference's takes one as soon as its textures are
 * ready */
int native_title_takes_start(void)
{
    return !ours || title_frames > START_WAIT;
}

int native_title_draw(int mode, unsigned int tint)
{
    Float alpha = (Float)(tint >> 24);
    /* 0.2 as the title opens, to 1.2 once it shows */
    Float fade = 0.2F + (alpha * (1.0F / 255.5F));
    Uint32 turn;
    Float swell;
    Float scale;
    Uint32 color;
    NJS_VIEW view;

    if (!ours) {
        return 0;
    }
    /* the view the menus draw their models in, as their preview of a
     * character sets it: 70 degrees across, from the origin, by palettes of
     * grays */
    njSetPerspective(NJM_DEG_ANG(70));
    draw_model_init();
    screen_palettes_grays();
    draw_set_palette(0);
    draw_set_light(1.0F, 1.0F, 1.3F);
    njSetTexture(&ava_gtitle0_texlist);
    screen_quad_color(0xfeffffff);
    njInitView(&view);
    njSetView(&view);
    njPushMatrix(NULL);
    njTranslate(NULL, 0.0F, -1.25F, -40.0F);
    njScale(NULL, 1.13F, 1.13F, 1.0F);
    njRotateX(NULL, 0x4000);
    turn = title_frames++ * 3;
    swell = 0.7F + (0.15F * (njSin((Angle)((Float)(turn * 50) + 7.0F)) + 1.0F));
    if (mode == OPENING) {
        title_shown = 0;
    } else if (title_shown < LEGAL_SHOWN) {
        title_shown++;
    }
    sea_swell(0, (Float)turn, swell);
    sea_swell(1, (Float)turn, swell);
    draw_control_save();
    draw_attr_save();
    njControl3D(NJD_CONTROL_3D_CONSTANT_ATTR |
                NJD_CONTROL_3D_CONSTANT_MATERIAL);
    draw_set_material(alpha * (1.0F / 256.0F), 1.0F, 1.0F, 1.0F);
    draw_attr_clear(0, NJD_FLAG_IGNORE_SPECULAR);
    draw_tree(native_widen(SEA_OBJECT));
    draw_set_material(0.0F, 0.0F, 0.0F, 0.0F);
    draw_attr_restore();
    draw_control_restore();
    njPopMatrix(1);

    color = (blink_alpha(title_blink) & 0xff) << 24;
    screen_quad_color(color + 0x00ffffff);
    screen_quad_draw(TITLE_PRESS_START, 193.0F, 364.0F, 1.0F * NEAR);
    /* the logo's glow, at half alpha: it closes on the logo as the title
     * opens, and spreads again as it closes */
    screen_quad_color(0x80ffffff);
    if (mode == CLOSING) {
        scale = 1.0F + (0.5F * (1.0F - fade));
    } else if (fade > 0.8F) {
        scale = fade > 1.0F ? 1.0F : 1.0F + (0.5F * (fade - 0.8F));
    } else {
        scale = 1.0F + (3.0F * (1.0F - (fade * 1.25F)));
    }
    screen_quad_draw_scaled(TITLE_LOGO_LEFT, 320.0F - (256.0F * scale),
                            195.0F - (85.0F * scale), 0.5F * NEAR, scale,
                            scale);
    screen_quad_draw_scaled(TITLE_LOGO_RIGHT, 320.0F, 195.0F - (85.0F * scale),
                            0.5F * NEAR, scale, scale);
    screen_quad_color(0xffffffff);
    screen_quad_draw(TITLE_LOGO_LEFT, 64.0F, 110.0F, 0.6F * NEAR);
    screen_quad_draw(TITLE_LOGO_RIGHT, 320.0F, 110.0F, 0.6F * NEAR);
    /* the legal lines and the team's logo fade in once the title has shown
     * for LEGAL_WAIT frames */
    color = 0;
    if (title_shown > LEGAL_WAIT) {
        color = (Uint32)((Float)(title_shown - LEGAL_WAIT) * 6.375F);
        color = (color > 0xff ? 0xff : color) << 24;
    }
    screen_quad_color(color + 0x00ffffff);
    screen_quad_draw(TITLE_LEGAL_0, 128.0F, 300.0F, 2.0F * NEAR);
    screen_quad_draw(TITLE_LEGAL_1, 256.0F, 300.0F, 2.0F * NEAR);
    screen_quad_draw(TITLE_LEGAL_2, 384.0F, 300.0F, 2.0F * NEAR);
    screen_quad_draw(TITLE_TEAM, 288.0F, 33.0F, 2.0F * NEAR);
    screen_quad_color(0xfeffffff);
    /* PRESS START comes up once the title has shown START_WAIT frames, and
     * goes as the title closes */
    if (mode == SHOWN && title_frames > START_WAIT) {
        title_blink += 8;
    } else {
        title_blink = 0;
    }
    return 1;
}
