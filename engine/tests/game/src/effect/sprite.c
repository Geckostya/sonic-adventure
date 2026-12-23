/* src/effect/sprite.c: a sprite's play through a list of frames, and what it
 * draws. sprite_pool.c moves its body */
#include "check.h"

#include "effect/sprite.c"

#include "fakes/dreamcast_memory.h"
#include "fakes/xmtrx.h"

#define TEXTURES 2

/* ages 0, 2 and 5, and the entry that ends them */
static struct sprite_frame frames[5];
static NJS_TEXNAME names[TEXTURES];
static NJS_TEXLIST texlist = {names, TEXTURES};
static NJS_MATRIX stack[4];
static NJS_TEXTURE_VTX drawn[4];
static int draws, drawn_index;
static int additive;
static int kills, destroys, loads;
static struct task made;
static struct task_work made_work;
static struct sprite made_sprite;
static Bool no_task, no_heap;

/* a screen a view point projects on by its z */
void point_project_centered(NJS_POINT3 *pos, NJS_POINT3 *out)
{
    out->x = pos->x * 100.0F / pos->z;
    out->y = pos->y * 100.0F / pos->z;
    out->z = pos->z;
}

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_DESTINATION_COLOR && mode == NJD_COLOR_BLENDING_ONE) {
        additive++;
    }
}

void njDrawTexture(NJS_TEXTURE_VTX *corners, Int count, Int index, Int flag)
{
    CHECK_INT(count, 4);
    CHECK_INT(flag, TRUE);
    memcpy(drawn, corners, sizeof drawn);
    drawn_index = index;
    draws++;
}

Sint32 njLoadTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &texlist);
    loads++;
    return 1;
}

void sprite_body_init(struct sprite_body *body, NJS_POINT3 *pos,
                      NJS_VECTOR *speed)
{
    memset(body, 0, sizeof *body);
    body->pos = *pos;
    body->speed = *speed;
    body->scale = 1.0F;
}

void sprite_body_move(struct sprite_body *body, struct sprite_motion *motion)
{
    njAddVector(&body->pos, &body->speed);
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 4);
    if (no_task) {
        return NULL;
    }
    memset(&made, 0, sizeof made);
    made.work = &made_work;
    made.step = step;
    return &made;
}

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof made_sprite);
    return no_heap ? NULL : &made_sprite;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &made);
    destroys++;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &made);
    kills++;
}

static void setup(int end)
{
    static NJS_TEXMEMLIST *records;
    int i;

    memset(frames, 0, sizeof frames);
    for (i = 0; i < 3; i++) {
        frames[i].index = 40 + i;
        frames[i].width = 2.0F;
        frames[i].height = 4.0F;
        frames[i].color.a = 1.0F;
    }
    frames[1].age = 2.0F;
    frames[2].age = 5.0F;
    frames[3].texture = (Sint16)end;
    if (records == NULL) {
        records = (NJS_TEXMEMLIST *)dreamcast_map(0x0c100000U, 0x10000);
    }
    records[0].globalIndex = 70;
    records[0].texinfo.texsurface.nWidth = 32;
    records[0].texinfo.texsurface.nHeight = 16;
    names[0].texaddr = (Uint32)(size_t)&records[0];
    names[1].texaddr = 0;
    njInitMatrix(stack, 4, 0);
    _nj_near_clip_ = 1.0F;
    draws = additive = kills = destroys = loads = 0;
    no_task = no_heap = FALSE;
    frame_step = 0;
}

TEST(seek_finds_the_frame_for_an_age)
{
    static const Float at[][2] = {
        {0.0F, 0.0F},
        {1.9F, 0.0F},
        {2.0F, 1.0F},
        {4.9F, 1.0F},
        /* from the last frame's age on, the list starts over */
        {5.0F, 0.0F},
        {7.5F, 1.0F},
        {10.0F, 0.0F},
        {12.0F, 1.0F},
    };
    struct sprite_play play = {0};
    int i, end;

    for (end = SPRITE_LOOP; end <= SPRITE_END; end++) {
        setup(end);
        play.rate = 9.0F;
        play.loops = 3;
        for (i = 0; i < 8; i++) {
            sprite_play_seek(&play, frames, at[i][0]);
            CHECK_FLOAT(play.age, at[i][0]);
            CHECK_INT(play.frame, (int)at[i][1]);
        }
        CHECK_FLOAT(play.rate, 9.0F);
        CHECK_INT(play.loops, 3);
    }
}

TEST(a_play_stops_before_its_last_frame)
{
    struct sprite_play play;
    int i;

    setup(SPRITE_END);
    sprite_play_init(&play);
    CHECK_FLOAT(play.rate, 1.0F);
    CHECK_INT(sprite_play_step(&play, frames), 0);
    CHECK_INT(play.frame, 0);
    CHECK_INT(sprite_play_step(&play, frames), 0);
    CHECK_INT(play.frame, 1);
    CHECK_INT(sprite_play_step(&play, frames), 0);
    CHECK_INT(sprite_play_step(&play, frames), 0);
    for (i = 0; i < 3; i++) {
        CHECK_INT(sprite_play_step(&play, frames), SPRITE_END);
        CHECK_FLOAT(play.age, 5.0F);
        CHECK_INT(play.frame, 1);
    }
}

TEST(a_loop_plays_as_often_as_it_says)
{
    struct sprite_play play;

    setup(SPRITE_LOOP);
    frames[3].index = 2;
    sprite_play_init(&play);
    play.rate = 3.0F;
    CHECK_INT(sprite_play_step(&play, frames), 0);
    CHECK_INT(sprite_play_step(&play, frames), SPRITE_LOOP);
    CHECK_FLOAT(play.age, 1.0F); /* the age past the end stays */
    CHECK_INT(play.frame, 0);
    CHECK_INT(play.loops, 1);
    CHECK_INT(sprite_play_step(&play, frames), 0);
    CHECK_INT(sprite_play_step(&play, frames), SPRITE_END);
    CHECK_INT(play.loops, 2);
    CHECK_FLOAT(play.age, 5.0F);
}

TEST(a_list_of_one_frame_ends_at_once)
{
    struct sprite_play play;

    setup(SPRITE_END);
    frames[1].texture = SPRITE_END;
    sprite_play_init(&play);
    CHECK_INT(sprite_play_step(&play, frames), SPRITE_END);
    CHECK_FLOAT(play.age, 0.0F);
}

TEST(bind_takes_loaded_textures)
{
    setup(SPRITE_END);
    frames[0].flags = SPRITE_TEXTURE_SIZE | SPRITE_CENTERED;
    frames[1].texture = 1; /* not loaded */
    frames[1].flags = SPRITE_CENTERED;
    frames[2].flags = SPRITE_CENTERED;
    sprite_bind(&texlist, frames, 0);
    CHECK_INT(loads, 0);
    CHECK_INT(frames[0].index, 70);
    CHECK_FLOAT(frames[0].width, 32.0F);
    CHECK_FLOAT(frames[0].height, 16.0F);
    CHECK_FLOAT(frames[0].center_x, 16.0F);
    CHECK_FLOAT(frames[0].center_y, 8.0F);
    CHECK_INT(frames[1].index, 41);
    CHECK_FLOAT(frames[1].center_x, 0.0F);
    CHECK_FLOAT(frames[2].width, 2.0F);
    CHECK_FLOAT(frames[2].center_y, 2.0F);
    /* one with neither flag keeps its size and center */
    frames[0].flags = 0;
    frames[0].width = 9.0F;
    frames[0].center_x = 1.0F;
    sprite_bind(&texlist, frames, 0);
    CHECK_FLOAT(frames[0].width, 9.0F);
    CHECK_FLOAT(frames[0].center_x, 1.0F);
    sprite_bind(&texlist, frames, SPRITE_LOAD);
    CHECK_INT(loads, 1);
}

static void check_quad(Float left, Float top, Float right, Float bottom)
{
    CHECK_NEAR(drawn[0].x, left, 0.01F);
    CHECK_NEAR(drawn[0].y, top, 0.01F);
    CHECK_NEAR(drawn[1].x, left, 0.01F);
    CHECK_NEAR(drawn[1].y, bottom, 0.01F);
    CHECK_NEAR(drawn[2].x, right, 0.01F);
    CHECK_NEAR(drawn[2].y, top, 0.01F);
    CHECK_NEAR(drawn[3].x, right, 0.01F);
    CHECK_NEAR(drawn[3].y, bottom, 0.01F);
}

TEST(a_sprite_draws_round_its_center)
{
    struct sprite_play play;
    struct sprite_body body = {0};
    NJS_POINT3 pos = {10.0F, 5.0F, 100.0F};
    int i;

    setup(SPRITE_END);
    sprite_play_init(&play);
    frames[0].center_x = 1.0F;
    frames[0].color.r = 0.5F;
    frames[0].color.g = 0.25F;
    frames[0].color.b = 1.0F;
    body.scale = 2.0F;
    body.depth = -50.0F;
    sprite_render(&pos, &body, &play, frames);
    CHECK_INT(draws, 1);
    CHECK_INT(drawn_index, 40);
    CHECK_INT(additive, 0);
    check_quad(SCREEN_MIDDLE_X + 8.0F, SCREEN_MIDDLE_Y + 5.0F,
               SCREEN_MIDDLE_X + 12.0F, SCREEN_MIDDLE_Y + 13.0F);
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(drawn[i].z, 0.02F); /* the depth moves its z alone */
        CHECK_INT(drawn[i].col, 0xff7f3fff);
        CHECK_FLOAT(drawn[i].u, (Float)(i >> 1));
        CHECK_FLOAT(drawn[i].v, (Float)(i & 1));
    }
    frames[0].center_y = 1.5F;
    sprite_render(&pos, &body, &play, frames);
    check_quad(SCREEN_MIDDLE_X + 8.0F, SCREEN_MIDDLE_Y + 2.0F,
               SCREEN_MIDDLE_X + 12.0F, SCREEN_MIDDLE_Y + 10.0F);
    frames[0].flags = SPRITE_ADDITIVE;
    sprite_render(&pos, &body, &play, frames);
    CHECK_INT(additive, 1);
}

TEST(a_sprite_blends_toward_the_next_frame)
{
    struct sprite_play play;
    struct sprite_body body = {0};
    NJS_POINT3 pos = {0.0F, 0.0F, 100.0F};
    int i;

    setup(SPRITE_END);
    sprite_play_init(&play);
    body.scale = 1.0F;
    frames[2].width = 8.0F;
    frames[2].height = 10.0F;
    frames[2].center_x = 3.0F;
    frames[2].center_y = 6.0F;
    frames[2].color.a = 0.0F;
    frames[2].color.r = frames[2].color.g = frames[2].color.b = 1.0F;
    play.frame = 1;
    play.age = 3.0F; /* a third of the way from 2 to 5 */
    sprite_render(&pos, &body, &play, frames);
    check_quad(SCREEN_MIDDLE_X - 1.0F, SCREEN_MIDDLE_Y - 2.0F,
               SCREEN_MIDDLE_X + 3.0F, SCREEN_MIDDLE_Y + 4.0F);
    CHECK_INT(drawn[0].col >> 24, 169 + ((drawn[0].col >> 24) == 170));
    CHECK_INT(drawn[0].col & 0xff, 85 - ((drawn[0].col & 0xff) == 84));
    /* from values other than 0, and a scale */
    frames[1].center_x = 1.0F;
    frames[1].center_y = 3.0F;
    frames[2].center_x = 4.0F;
    frames[2].center_y = 0.0F;
    frames[1].color.a = 0.25F;
    frames[2].color.a = 1.0F;
    frames[1].color.r = 1.0F;
    frames[2].color.r = 0.25F;
    frames[1].color.g = 0.125F;
    frames[2].color.g = 0.5F;
    frames[1].color.b = 0.5F;
    frames[2].color.b = 0.875F;
    body.scale = 2.0F;
    sprite_render(&pos, &body, &play, frames);
    check_quad(SCREEN_MIDDLE_X - 4.0F, SCREEN_MIDDLE_Y - 4.0F,
               SCREEN_MIDDLE_X + 4.0F, SCREEN_MIDDLE_Y + 8.0F);
    for (i = 0; i < 4; i++) {
        /* a half, three quarters, a quarter and five eighths of 255 */
        CHECK_NEAR((Float)(drawn[i].col >> 24), 127.0F, 1.0F);
        CHECK_NEAR((Float)((drawn[i].col >> 16) & 0xff), 191.0F, 1.0F);
        CHECK_NEAR((Float)((drawn[i].col >> 8) & 0xff), 63.0F, 1.0F);
        CHECK_NEAR((Float)(drawn[i].col & 0xff), 159.0F, 1.0F);
    }
    body.scale = 1.0F;
    frames[1].center_x = frames[1].center_y = 0.0F;
    /* another texture draws unblended */
    frames[2].texture = 1;
    sprite_render(&pos, &body, &play, frames);
    check_quad(SCREEN_MIDDLE_X, SCREEN_MIDDLE_Y, SCREEN_MIDDLE_X + 2.0F,
               SCREEN_MIDDLE_Y + 4.0F);
}

TEST(a_sprite_nearer_than_the_clip_or_in_a_skipped_frame)
{
    struct sprite_play play;
    struct sprite_body body = {0};
    NJS_POINT3 pos = {0.0F, 0.0F, 3.0F};

    setup(SPRITE_END);
    sprite_play_init(&play);
    body.depth = -2.0F;
    sprite_render(&pos, &body, &play, frames);
    CHECK_INT(draws, 1); /* at the clip */
    body.depth = -2.1F;
    sprite_render(&pos, &body, &play, frames);
    CHECK_INT(draws, 1);
    body.depth = 0.0F;
    frame_step = 1;
    sprite_render(&pos, &body, &play, frames);
    CHECK_INT(draws, 1);
}

static int own_result;

static int own_step(struct sprite *sprite)
{
    CHECK_PTR(sprite, &made_sprite);
    return own_result;
}

TEST(a_sprite_task_moves_and_dies)
{
    struct sprite_desc desc = {0};
    NJS_POINT3 pos = {0.0F, 0.0F, 100.0F};
    int i;

    setup(SPRITE_END);
    desc.speed.x = 1.0F;
    desc.scale = 3.0F;
    desc.depth = 4.0F;
    desc.drag = 0.5F;
    desc.gravity = 0.25F;
    desc.frames = frames;
    desc.rate = 2.5F;
    CHECK_PTR(sprite_create(&pos, &desc, SPRITE_MOVES), &made);
    CHECK_PTR(made_sprite.pos, &made_sprite.body.pos);
    CHECK_FLOAT(made_sprite.body.scale, 3.0F);
    CHECK_FLOAT(made_sprite.body.depth, 4.0F);
    CHECK_FLOAT(made_sprite.motion.drag, 0.5F);
    CHECK_FLOAT(made_sprite.motion.gravity, 0.25F);
    CHECK_FLOAT(made_sprite.play.rate, 2.5F);
    made.step(&made);
    CHECK_INT(draws, 1);
    CHECK_INT(kills, 0);
    CHECK_FLOAT(made_sprite.body.pos.x, 1.0F);
    made.step(&made);
    CHECK_INT(kills, 1);
    made.draw(&made);
    CHECK_INT(draws, 3);
    /* a still one draws where its owner's point goes */
    sprite_create(&pos, &desc, 0);
    CHECK_PTR(made_sprite.pos, &pos);
    desc.step = own_step;
    sprite_create(&pos, &desc, 0);
    kills = 0;
    for (i = 0; i < 2; i++) {
        own_result = 0;
        made.step(&made);
        CHECK_INT(sprite_step(&made_sprite), 0);
    }
    CHECK_INT(kills, 0);
    CHECK_FLOAT(made_sprite.body.pos.x, 0.0F);
    own_result = SPRITE_END;
    made.step(&made);
    CHECK_INT(kills, 1);
}

TEST(no_task_or_no_memory_makes_no_sprite)
{
    struct sprite_desc desc = {0};
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    setup(SPRITE_END);
    desc.frames = frames;
    no_heap = TRUE;
    CHECK_PTR(sprite_create(&pos, &desc, 0), NULL);
    CHECK_INT(destroys, 1);
    no_task = TRUE;
    CHECK_PTR(sprite_create(&pos, &desc, 0), NULL);
    CHECK_INT(destroys, 1);
}

TEST(draw_at_another_point)
{
    struct sprite_desc desc = {0};
    NJS_POINT3 pos = {0.0F, 0.0F, 100.0F};
    NJS_POINT3 other = {50.0F, 0.0F, 100.0F};
    struct sprite sprite;

    setup(SPRITE_END);
    desc.frames = frames;
    desc.scale = 1.0F;
    sprite_set(&sprite, &pos, &desc, 0);
    sprite_draw_at(&sprite, &other);
    CHECK_NEAR(drawn[0].x, SCREEN_MIDDLE_X + 50.0F, 0.01F);
}
