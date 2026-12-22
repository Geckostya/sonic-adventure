/* modules/al_main/chao_name.c: a Chao's name over its head */
#include "check.h"

#include "al_main/chao_name.c"

#include "pet.h"

static struct {
    int texture, u, v, alpha, red;
    Float x, y, scale;
} letters[64];
static int shown, texture;

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &alife_window_texlist);
    return 1;
}

Sint32 njSetTextureNum(Uint32 number)
{
    texture = number;
    return 1;
}

void njDrawPolygon3D(NJS_POINT3COL *polygon, Int count, Uint32 attr)
{
    NJS_MATRIX m;

    CHECK_INT(count, 4);
    CHECK_INT(attr, NAME_ATTR);
    CHECK(shown < 64);
    njGetMatrix(&m);
    letters[shown].texture = texture;
    letters[shown].u = polygon->tex[1].tex.u;
    letters[shown].v = polygon->tex[1].tex.v;
    CHECK_INT(polygon->tex[3].tex.u - polygon->tex[1].tex.u,
              texture ? 255 : 15);
    CHECK_INT(polygon->tex[3].tex.v - polygon->tex[1].tex.v,
              texture ? 255 : 15);
    letters[shown].alpha = polygon->col[2].argb.a;
    letters[shown].red = polygon->col[2].argb.r;
    letters[shown].x = m[12];
    letters[shown].y = m[13];
    letters[shown].scale = m[0];
    shown++;
}

static void begin(const char *name)
{
    pet_begin();
    memset(&pet_record, 0, sizeof pet_record);
    memcpy(pet_record.name, name, strlen(name));
    pet.scale = 1.0F;
    pet.icon.red = 0x40;
    shown = 0;
}

TEST(it_is_centered_and_backed_by_a_window)
{
    NJS_POINT3 at = {10.0F, 20.0F, 30.0F};
    NJS_COLOR color;

    begin("A z");
    color.color = 0x80402010;
    chao_name_draw_at(&pet_record, &at, 2.0F, &color);
    CHECK_INT(shown, 4);
    CHECK_NEAR(letters[0].x, 8.0F, 1e-5F);
    CHECK_NEAR(letters[1].x, 10.0F, 1e-5F);
    CHECK_NEAR(letters[2].x, 12.0F, 1e-5F);
    CHECK_INT(letters[0].u, 16);
    CHECK_INT(letters[0].v, 32);
    CHECK_INT(letters[1].u, 0);
    CHECK_INT(letters[1].v, 0);
    CHECK_INT(letters[2].u, 160);
    CHECK_INT(letters[2].v, 80);
    CHECK_INT(letters[0].red, 0x40);
    CHECK_INT(letters[0].alpha, 0x80);
    CHECK_FLOAT(letters[0].scale, 2.0F);
    CHECK_INT(letters[3].texture, 1);
    CHECK_INT(letters[3].red, 0xff); /* the window is white */
    CHECK_INT(letters[3].alpha, 0x80);
    CHECK_POPPED();
}

TEST(a_letter_outside_the_font_is_a_space)
{
    static const Uint8 odd[] = {31, 32, 191, 192, 255};
    static const int places[][2] = {{0, 0}, {0, 0}, {240, 144}, {0, 0}, {0, 0}};
    int i;

    begin("");
    for (i = 0; i < 5; i++) {
        letter_draw(odd[i], NULL);
        CHECK_INT(letters[i].u, places[i][0]);
        CHECK_INT(letters[i].v, places[i][1]);
        CHECK_INT(letters[i].alpha, 0xff);
    }
}

TEST(no_name_draws_nothing)
{
    NJS_POINT3 at = {0};
    NJS_COLOR color = {0};

    begin("");
    chao_name_draw_at(&pet_record, &at, 1.0F, &color);
    CHECK_INT(shown, 0);
}

/* as on the scoreboard, a name with no null loses its last letter, in the
 * record itself */
TEST(a_full_name_is_cut_in_its_record)
{
    NJS_POINT3 at = {0};
    NJS_COLOR color = {0};
    int i;

    begin("");
    for (i = 0; i < CHAO_NAME_SIZE; i++) {
        pet_record.name[i] = 'A' + i;
    }
    chao_name_draw_at(&pet_record, &at, 1.0F, &color);
    CHECK_INT(shown, CHAO_NAME_SIZE);
    CHECK_INT(pet_record.name[CHAO_NAME_SIZE - 1], 0);
}

TEST(it_fades_in_and_goes_after_a_while)
{
    int i;

    begin("Q");
    pet.flags = CHAO_SHOW_NAME;
    for (i = 1; i <= FADE_FRAMES; i++) {
        shown = 0;
        chao_name_step(PET, &pet);
        CHECK_INT(pet.name_alpha, i * 40 > 255 ? 255 : i * 40);
    }
    for (i = 1; i <= 9; i++) {
        shown = 0;
        chao_name_step(PET, &pet);
        CHECK_INT(pet.name_alpha, i * 30 > 255 ? 0 : 255 - i * 30);
    }
    shown = 0;
    chao_name_step(PET, &pet);
    chao_name_draw(PET, &pet);
    CHECK_INT(shown, 0);
    /* let go of and asked for anew, it comes back */
    pet.flags = 0;
    chao_name_step(PET, &pet);
    pet.flags = CHAO_SHOW_NAME;
    chao_name_step(PET, &pet);
    CHECK_INT(shown, 2);
}

TEST(it_grows_as_it_fades_in)
{
    begin("Q");
    pet.scale = 2.0F;
    pet.name_alpha = NAME_SHOWN;
    chao_name_draw(PET, &pet);
    CHECK_INT(shown, 0);
    pet.name_alpha = 51;
    chao_name_draw(PET, &pet);
    CHECK_INT(shown, 2);
    CHECK_NEAR(letters[0].scale, 0.4F, 1e-5F);
    CHECK_NEAR(letters[0].x, 1.0F, 1e-5F);
    CHECK_NEAR(letters[0].y, 2.0F + 1.2F + 5.0F, 1e-5F);
    CHECK_INT(letters[0].alpha, 51);
    CHECK_POPPED();
}
