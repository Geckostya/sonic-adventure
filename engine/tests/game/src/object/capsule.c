/* src/object/capsule.c: the capsule that ends a stage */
#include <stdlib.h>

static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#include "src/object/same_place.h"

#define rand test_rand
#include "object/capsule.c"
#undef rand

#include "src/object/objects.h"

static Bool event;
static int blocks;
static Bool no_memory;
static NJS_POINT3 animals[8];
static int freed_animals;

Bool event_in_control(void)
{
    return event;
}

void stage_clear(void)
{
    say("clear;");
}

void time_stop(void)
{
    say("time stop;");
}

void pad_disable_player(Uint8 player)
{
    say("pad off %d;", player);
}

void pad_enable_player(Uint8 player)
{
    say("pad on %d;", player);
}

Float point_distance_squared_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float dx = to->x - from->x;
    Float dz = to->z - from->z;

    return (dx * dx) + (dz * dz);
}

void animal_create_random(int unused, Float x, Float y, Float z)
{
    CHECK_INT(unused, 0);
    place(&animals[freed_animals++], x, y, z);
}

void *heap_alloc(int size)
{
    if (no_memory) {
        return NULL;
    }
    blocks++;
    return calloc(1, (size_t)size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

static struct flown {
    int texture;
    const NJS_COLOR *uv;
    NJS_POINT3 corner; /* the first, as drawn */
    int alpha;
} flown[8];
static int triangles;
static int texture_set;

Sint32 njSetTextureNum(Uint32 n)
{
    texture_set = (int)n;
    return 1;
}

void njDrawTriangle3D(NJS_POINT3COL *points, Int n, Uint32 attr)
{
    struct flown *piece = &flown[triangles++ % 8];
    int i;

    CHECK_INT(n, 1);
    CHECK_INT(attr, NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL);
    CHECK_INT(points->num, 3);
    piece->texture = texture_set;
    piece->uv = points->tex;
    piece->alpha = points->col[2].argb.a;
    for (i = 0; i < 3; i++) {
        CHECK_INT(points->col[i].color,
                  ((Uint32)piece->alpha << 24) | 0xffffff);
    }
    njCalcPoint(NULL, points->p, &piece->corner);
}

/* the body: a strip of two triangles and one of one, then a second
 * meshset's one */
static NJS_POINT3 points[] = {
    {0.0F, 3.0F, 0.0F}, {3.0F, 3.0F, 0.0F}, {0.0F, 6.0F, 0.0F},
    {3.0F, 6.0F, 0.0F}, {9.0F, 0.0F, 9.0F},
};
static Sint16 first_strips[] = {4, 0, 1, 2, 3, (Sint16)0x8003, 2, 3, 4};
static Sint16 second_strip[] = {3, 0, 1, 4};
static NJS_COLOR first_uvs[7], second_uvs[3];
static NJS_MESHSET meshsets[2];
static NJS_MATERIAL materials[2];

#define CAPSULE ((struct capsule_work *)WORK)
#define BUTTON ((struct button_work *)CAPSULE->button->work)

static void begin(void)
{
    world_begin();
    collision_place = offsetof(struct capsule_work, collision);
    memset(&units[0].body, 0, sizeof units[0].body);
    place(&CAPSULE->pos, 10.0F, 20.0F, 30.0F);
    capsule_body_model.points = points;
    capsule_body_model.meshsets = meshsets;
    capsule_body_model.nbMeshset = 2;
    capsule_body_model.mats = materials;
    meshsets[0].type_matId = (Uint16)(NJD_MESHSET_TRIMESH | 1);
    meshsets[0].nbMesh = 2;
    meshsets[0].meshes = first_strips;
    meshsets[0].vertuv = first_uvs;
    meshsets[1].nbMesh = 1;
    meshsets[1].meshes = second_strip;
    meshsets[1].vertuv = second_uvs;
    materials[0].attr_texId = 7;
    materials[1].attr_texId = 0xe0000009;
}

static void start(void)
{
    begin();
    capsule_start(SELF);
    /* the child took its place from the host's own task_work */
    place(&BUTTON->pos, 10.0F, 20.0F, 30.0F);
}

/* a player stands on the button */
static void stand(int player)
{
    place(&PLAYER(player)->pos, 10.0F, 49.0F, 30.0F);
}

static void press_step(void)
{
    capsule_button_step(CAPSULE->button);
}

TEST(wont_start_with_its_fields_elsewhere)
{
    same_place = 0;
    begin();
    capsule_task = SELF;
    capsule_start(SELF);
    CHECK_PTR(capsule_get(), NULL);
    CHECK_INT(made, 1);
}

TEST(becomes_the_stages_capsule)
{
    CHECK_INT(capsule_get_player(), -2);
    start();
    CHECK_PTR(capsule_get(), SELF);
    CHECK_INT(capsule_get_player(), -1);
    CHECK_INT(capsule_active, TRUE);
    CHECK_VEC(capsule_pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(CAPSULE->collision->count, 5);
    CHECK_PTR(CAPSULE->button, &MADE(0)->task);
    CHECK_PTR(MADE(0)->task.step, capsule_button_step);
    capsule_test_active();
    capsule_reset();
    CHECK_PTR(capsule_get(), NULL);
    CHECK_INT(capsule_active, FALSE);
}

TEST(the_editors_capsule_isnt_the_stages)
{
    editing = TRUE;
    start();
    CHECK_PTR(capsule_get(), NULL);
    capsule_step(SELF);
    CHECK_LOG("%s", ""); /* its button doesn't step */
    CHECK_INT(draws, 2);
}

TEST(waits_whole)
{
    start();
    CAPSULE->ang.y = 0x4000;
    capsule_step(SELF);
    CHECK_LOG("step children;");
    CHECK_INT(leave_asks, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &capsule_body_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1.0e-4F);
    CHECK_PTR(drawn[1].what, &capsule_base_model);
    frame_step = 1;
    capsule_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_POPPED();
}

TEST(a_player_on_the_button_sinks_it)
{
    int i;

    start();
    present[1] = TRUE;
    stand(0);
    press_step();
    CHECK_LOG("pad off %d;stop 0;stop 1;sound %d;", PAD_BOTH_PLAYERS,
              SE_SWITCH);
    CHECK_INT(capsule_get_player(), 0);
    CHECK_FLOAT(BUTTON->pos.y, 19.75F);
    PLAYER(0)->pos.x = 5000.0F; /* it sinks on without the player */
    for (i = 1; i < 12; i++) {
        press_step();
        CHECK_INT(BUTTON->mode, BUTTON_PUSHED);
    }
    CHECK_FLOAT(BUTTON->depth, BUTTON_DEPTH);
    CHECK_INT(CAPSULE->mode, CAPSULE_WAIT);
    press_step();
    CHECK_INT(BUTTON->mode, BUTTON_DOWN);
    CHECK_INT(CAPSULE->mode, CAPSULE_BREAK);
    CHECK_LOG("vibrate 0 6 30 0;");
    CAPSULE->mode = CAPSULE_DONE;
    press_step();
    CHECK_FLOAT(BUTTON->pos.y, 17.0F);
    CHECK_INT(CAPSULE->mode, CAPSULE_DONE);
    CHECK_INT(capsule_get_player(), 0);
    CHECK_LOG("%s", "");
}

TEST(standing_on_the_button)
{
    static const struct {
        Float across;
        Float up;
        int found;
    } cases[] = {{0.0F, 27.0F, -1},  {0.0F, 27.1F, 0},   {0.0F, 29.5F, 0},
                 {0.0F, 29.6F, -1},  {11.99F, 28.0F, 0}, {12.0F, 28.0F, -1},
                 {-11.9F, 28.0F, 0}, {0.0F, 0.0F, -1}};
    int i;

    start();
    BUTTON->pos.x = BUTTON->pos.y = 0.0F;
    for (i = 0; i < 8; i++) {
        place(&PLAYER(0)->pos, cases[i].across, cases[i].up, 30.0F);
        CHECK_INT(capsule_button_find_player(CAPSULE->button), cases[i].found);
    }
}

TEST(player_1_counts_only_beside_tails)
{
    start();
    present[1] = TRUE;
    stand(1);
    CHECK_INT(capsule_button_find_player(CAPSULE->button), -1);
    character = CHARACTER_TAILS;
    CHECK_INT(capsule_button_find_player(CAPSULE->button), 1);
    present[1] = FALSE;
    CHECK_INT(capsule_button_find_player(CAPSULE->button), -1);
}

/* above the button, falling onto it, a player's pad is off */
TEST(the_pad_is_off_over_the_button)
{
    start();
    place(&PLAYER(0)->pos, 10.0F, 77.0F, 30.0F);
    press_step();
    CHECK_LOG("pad off 0;");
    PLAYER(0)->pos.y = 77.1F;
    press_step();
    CHECK_LOG("pad on 0;");
    PLAYER(0)->pos.y = 46.9F;
    press_step();
    CHECK_LOG("pad on 0;");
    PLAYER(0)->pos.y = 47.0F; /* just its top, or its reach, is over it */
    press_step();
    CHECK_LOG("pad off 0;");
    place(&PLAYER(0)->pos, 22.0F, 60.0F, 30.0F);
    press_step();
    CHECK_LOG("pad off 0;");
    place(&PLAYER(0)->pos, 22.1F, 60.0F, 30.0F);
    press_step();
    CHECK_LOG("pad on 0;");
    place(&PLAYER(0)->pos, 13.0F, 60.0F, 41.9F);
    press_step();
    CHECK_LOG("pad on 0;");
    CHECK_INT(BUTTON->mode, BUTTON_UP);
    CHECK_INT(capsule_get_player(), -1);
}

TEST(the_editors_button_only_draws)
{
    editing = TRUE;
    start();
    stand(0);
    press_step();
    CHECK_LOG("%s", "");
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &capsule_button_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(registers, 1);
    CHECK_POPPED();
}

TEST(breaks_and_lets_three_animals_go)
{
    int i;

    start();
    CAPSULE->mode = CAPSULE_BREAK;
    capsule_step(SELF);
    CHECK_LOG("step children;time stop;pad off %d;", PAD_BOTH_PLAYERS);
    CHECK_INT(CAPSULE->mode, CAPSULE_CLEAR);
    CHECK_INT(CAPSULE->wait, CLEAR_DELAY);
    CHECK_INT(blocks, 1);
    CHECK_INT(triangles, 4);
    CHECK_INT(freed_animals, 3);
    CHECK_VEC(animals[0], 10.0F, 21.5F, 38.5F, 1.0e-5F);
    CHECK_VEC(animals[1], 17.361F, 21.5F, 25.75F, 0.01F);
    for (i = 0; i < 3; i++) {
        CHECK_NEAR(point_distance_squared_across(&animals[i], &CAPSULE->pos),
                   72.25F, 0.01F);
        CHECK_NEAR(
            point_distance_squared_across(&animals[i], &animals[(i + 1) % 3]),
            216.75F, 0.1F);
    }
}

TEST(clears_the_stage_60_steps_later)
{
    int i;

    start();
    CAPSULE->mode = CAPSULE_BREAK;
    capsule_step(SELF);
    for (i = 1; i < CLEAR_DELAY; i++) {
        capsule_step(SELF);
    }
    CHECK_INT(CAPSULE->mode, CAPSULE_CLEAR);
    world_log[0] = 0;
    capsule_step(SELF);
    CHECK_LOG("step children;clear;sound %d;", SE_CLEAR);
    CHECK_INT(CAPSULE->mode, CAPSULE_DONE);
    for (; i < PIECES_TIME - 1; i++) {
        capsule_step(SELF);
        CHECK_INT(blocks, 1);
    }
    capsule_step(SELF); /* the pieces are gone */
    CHECK_INT(blocks, 0);
    CHECK_INT(CAPSULE->pieces_mode, PIECES_GONE);
    draws = 0;
    capsule_step(SELF);
    CHECK_INT(draws, 1); /* the base stays */
    CHECK(strstr(world_log, "clear;") == NULL ||
          strstr(strstr(world_log, "clear;") + 1, "clear;") == NULL);
}

/* the US leaves the stage to an event */
TEST(an_events_capsule)
{
    start();
    event = TRUE;
    capsule_clear_stage(SELF);
#ifdef SA_US
    CHECK_LOG("sound %d;", SE_CLEAR);
#else
    CHECK_LOG("clear;sound %d;", SE_CLEAR);
#endif
}

TEST(cuts_a_piece_for_each_triangle)
{
    struct capsule_piece *piece;
    int i;

    start();
    capsule_shatter(SELF);
    piece = CAPSULE->pieces;
    for (i = 0; i < 4; i++) {
        CHECK_INT(piece[i].count, 4 - i);
        CHECK_INT(piece[i].texture, i < 3 ? 9 : 7);
        CHECK_INT(piece[i].spin, 182);
        CHECK_VEC(piece[i].points[0],
                  -(piece[i].points[1].x + piece[i].points[2].x),
                  -(piece[i].points[1].y + piece[i].points[2].y),
                  -(piece[i].points[1].z + piece[i].points[2].z), 1.0e-4F);
    }
    CHECK_VEC(piece[0].pos, 1.0F, 4.0F, 0.0F, 1.0e-5F);
    CHECK_VEC(piece[0].points[0], -1.0F, -1.0F, 0.0F, 1.0e-5F);
    CHECK_VEC(piece[0].speed, 0.015F, 0.06F, 0.0F, 1.0e-5F);
    CHECK_VEC(piece[2].speed, 0.06F, 0.06F, 0.045F, 1.0e-5F);
    CHECK_VEC(piece[1].pos, 2.0F, 5.0F, 0.0F, 1.0e-5F);
    CHECK_VEC(piece[2].pos, 4.0F, 4.0F, 3.0F, 1.0e-5F);
    CHECK_VEC(piece[3].pos, 4.0F, 2.0F, 3.0F, 1.0e-5F);
}

/* each strip has two more uvs than triangles, but the cut steps past only
 * the triangles'. so a meshset's second strip takes its uvs two early */
TEST(a_later_strips_uvs_lag)
{
    start();
    capsule_shatter(SELF);
    CHECK_PTR(CAPSULE->pieces[0].uv, &first_uvs[0]);
    CHECK_PTR(CAPSULE->pieces[1].uv, &first_uvs[1]);
    CHECK_PTR(CAPSULE->pieces[2].uv, &first_uvs[2]); /* its own start at 4 */
    CHECK_PTR(CAPSULE->pieces[3].uv, &second_uvs[0]);
}

TEST(the_random_part_doubles_the_speed_and_spin)
{
    next_random = RAND_MAX;
    start();
    capsule_shatter(SELF);
    CHECK_NEAR(CAPSULE->pieces[0].speed.y, 0.12F, 1.0e-3F);
    CHECK_NEAR((Float)CAPSULE->pieces[0].spin,
               182.0F + (RAND_MAX * (182.0F / 16384.0F)), 1.0F);
}

TEST(the_pieces_fly_and_fade)
{
    start();
    capsule_shatter(SELF);
    CAPSULE->mode = CAPSULE_DONE;
    capsule_step(SELF);
    CHECK_VEC(CAPSULE->pieces[0].pos, 1.015F, 4.06F, 0.0F, 1.0e-4F);
    CHECK_NEAR(CAPSULE->pieces[0].speed.y, 0.06F - PIECE_FALL, 1.0e-6F);
    CHECK_INT(CAPSULE->pieces[3].ang.x, 182);
    CHECK_FLOAT(CAPSULE->alpha, 255.0F - PIECE_FADE);
    CHECK_INT(triangles, 4);
    CHECK_INT(flown[0].alpha, 253);
    CHECK_INT(flown[2].texture, 9);
    CHECK_INT(flown[3].texture, 7);
    CHECK_PTR(flown[1].uv, &first_uvs[1]);
    CHECK_NEAR(flown[0].corner.x, 10.015F, 1.0e-4F);
    CHECK_POPPED();
}

TEST(breaks_without_pieces_when_the_heap_is_full)
{
    start();
    no_memory = TRUE;
    CAPSULE->mode = CAPSULE_BREAK;
    capsule_step(SELF);
    capsule_step(SELF);
    CHECK_PTR(CAPSULE->pieces, NULL);
    CHECK_INT(triangles, 0);
    CHECK_INT(freed_animals, 3);
}

TEST(destroying_it_frees_the_pieces)
{
    start();
    capsule_shatter(SELF);
    CAPSULE->button->destructor(CAPSULE->button);
    CHECK_PTR(CAPSULE->button, NULL);
    SELF->destructor(SELF);
    CHECK_INT(blocks, 0);
    CHECK_PTR(capsule_get(), NULL);
    SELF->destructor(SELF);
    CHECK_INT(blocks, 0);
}
