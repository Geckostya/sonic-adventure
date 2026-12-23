/* modules/b_e101_r/beam.c: E-101 mkII's beam: its charge, its flight, where
 * it strikes, and its fade */
#include "check.h"

#include <ninja.h>
#include <sg_xpt.h>

#include "b_e101_r/files.h"
#include "effect/sprite.h"
#include "system/pad.h"

/* a texture's record fits its name's pointer, and not a console's word */
#define texaddr filename
#include "b_e101_r/beam.c"
#undef texaddr

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#define OWN_SOUND_AT_FOR
#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"
#include "modules/b_chaos0/reckon.h"

#define RECORD ((struct beam *)children[0].task.extra)
#define FLOOR 752.09F

static PDS_PERIPHERAL pad;
static NJS_POINT3 origin;
static struct blast_params blast;
static NJS_POINT3 blast_at, rings_at, balls_at[4], line_from, line_to;
static Float balls[4], line_width;
static int blasts, scattered, ball_draws, lines, plays, rings, destroyed;

/* ---- the fakes ---------------------------------------------------------- */

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    return NULL;
}

int ring_count(void)
{
    return rings;
}

void ring_scatter(Float x, Float y, Float z, int count)
{
    rings_at.x = x;
    rings_at.y = y;
    rings_at.z = z;
    CHECK_INT(count, 40);
    scattered++;
}

void e101_mk2_blast_create(struct blast_params *params)
{
    blast = *params;
    blast_at = *params->pos;
    blasts++;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int steps)
{
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_FLOAT(x, origin.x);
    CHECK_FLOAT(y, origin.y);
    CHECK_FLOAT(z, origin.z);
    say("hold %d %d;", se, steps);
    return 0;
}

void sprite_set(struct sprite *sprite, NJS_POINT3 *pos,
                struct sprite_desc *desc, int flags)
{
    CHECK_PTR(pos, &origin);
    CHECK_INT(flags, 0);
    CHECK_PTR(desc->frames, ball_frames);
    CHECK_FLOAT(desc->depth, -15.0F);
    CHECK_FLOAT(desc->rate, 1.0F);
    sprite->frames = desc->frames;
}

int sprite_play_step(struct sprite_play *play,
                     const struct sprite_frame *frames)
{
    CHECK_PTR(play, &RECORD->ball.play);
    CHECK_PTR(frames, ball_frames);
    plays++;
    return 0;
}

void sprite_draw_at(struct sprite *sprite, NJS_POINT3 *pos)
{
    CHECK_PTR(sprite, &RECORD->ball);
    CHECK(ball_draws < 4);
    balls_at[ball_draws] = *pos;
    balls[ball_draws++] = sprite->body.scale;
}

void beam_draw_line_textured(NJS_POINT3 *from, NJS_POINT3 *to, Float *width,
                             struct beam_texture *texture)
{
    CHECK_PTR(texture, &beam_texture);
    CHECK_FLOAT(width[0], width[1]);
    line_from = *from;
    line_to = *to;
    line_width = width[0];
    lines++;
}

static struct task *beam(void)
{
    return &children[0].task;
}

static void begin(void)
{
    fight_begin();
    children_begin();
    roll_all(0.5F);
    memset(&pad, 0, sizeof pad);
    per_info[0] = &pad;
    origin.x = 0.0F;
    origin.y = FLOOR + 50.0F;
    origin.z = -385.89F;
    rings = 0;
    blasts = scattered = plays = destroyed = 0;
    ball_draws = lines = 0;
    CHECK_PTR(e101_mk2_beam_create(&origin), beam());
}

static void step(int count)
{
    while (count-- > 0) {
        ball_draws = lines = 0;
        STEP_CHILD(0);
    }
}

/* it flies from the cannon along dir */
static void fire(Float x, Float y, Float z)
{
    NJS_VECTOR dir;

    dir.x = x;
    dir.y = y;
    dir.z = z;
    e101_mk2_beam_aim(beam(), &dir, 70.0F);
    e101_mk2_beam_set_state(beam(), BEAM_FIRE);
    step(1);
}

/* ---- its start ---------------------------------------------------------- */

TEST(it_idles_unseen)
{
    begin();
    CHECK_FLOAT(children[0].collision.radius, 80.0F);
    CHECK_INT(children[0].collision.kind, COLLISION_ENEMY);
    step(10);
    CHECK_INT(ball_draws, 0);
    CHECK_INT(lines, 0);
    CHECK_INT(RECORD->state, BEAM_IDLE);
    CHECK_INT(plays, 10);
    CHECK_INT(killed, 0);
}

TEST(without_room_there_is_none)
{
    begin();
    no_memory = TRUE;
    CHECK_PTR(e101_mk2_beam_create(&origin), NULL);
    CHECK_INT(destroyed, 1);
    no_tasks = TRUE;
    CHECK_PTR(e101_mk2_beam_create(&origin), NULL);
    CHECK_INT(destroyed, 1);
}

TEST(its_texture_is_found_by_its_place)
{
    static NJS_TEXMEMLIST memory[36];
    static NJS_TEXNAME names[36];
    static NJS_TEXLIST list = {names, 36};

    names[35].filename = &memory[35];
    memory[35].globalIndex = 1234;
    e101_r_texlist = &list;
    e101_mk2_beam_init();
    CHECK_INT((int)beam_texture.texture, 1234);
    e101_mk2_beam_clear();
    CHECK_INT((int)beam_texture.texture, 1234);
}

/* ---- its charge --------------------------------------------------------- */

TEST(the_ball_grows_and_throbs_at_the_cannon)
{
    begin();
    e101_mk2_beam_set_state(beam(), BEAM_CHARGE);
    step(1);
    CHECK_INT(ball_draws, 1);
    CHECK_INT(lines, 0);
    CHECK_NEAR(balls[0], 0.108F + (0.05F * 0.866F), 1e-3F);
    step(1);
    CHECK_NEAR(balls[0], 0.11664F - (0.05F * 0.866F), 1e-3F);
    step(1);
    CHECK_NEAR(balls[0], 0.12597F, 1e-3F);
    origin.x = 30.0F; /* it follows */
    step(26);
    CHECK_AT(balls_at[0], 30.0F, FLOOR + 50.0F, -385.89F);
    CHECK_NEAR(RECORD->ball_size, 0.9317F, 1e-3F);
    step(1);
    CHECK_FLOAT(RECORD->ball_size, 1.0F);
    step(50);
    CHECK_FLOAT(RECORD->ball_size, 1.0F);
}

/* ---- its flight --------------------------------------------------------- */

TEST(it_fires_from_the_cannon)
{
    begin();
    fire(0.0F, -0.5F, 0.0F);
    CHECK_LOG("hold 517 45;");
    CHECK_INT(RECORD->state, BEAM_FLY);
    CHECK_INT(ball_draws, 2);
    CHECK_FLOAT(balls[0], 1.0F); /* at the tip */
    CHECK_FLOAT(balls[1], 0.5F); /* at the foot */
    CHECK_FLOAT(line_width, 4.0F);
    origin.x = 99.0F; /* no more does it follow */
    step(3);
    CHECK_AT(line_from, 0.0F, FLOOR + 50.0F, -385.89F);
    CHECK_AT(line_to, 0.0F, FLOOR + 35.0F, -385.89F);
    CHECK_AT(balls_at[0], 0.0F, FLOOR + 35.0F, -385.89F);
    CHECK_AT(balls_at[1], 0.0F, FLOOR + 50.0F, -385.89F);
    CHECK_LOG("");
}

TEST(its_tip_strikes_the_floor)
{
    begin();
    fire(1.0F, -1.0F, 0.0F);
    step(4);
    CHECK_INT(blasts, 0);
    step(1);
    CHECK_INT(blasts, 1);
    CHECK_LOG("hold 517 45;sound 205;");
    CHECK_AT(blast_at, 50.0F, FLOOR, -385.89F); /* at its height already */
    CHECK_INT(blast.flags, BLAST_COPY_POS | BLAST_HURTS);
    CHECK_FLOAT(blast.size, 70.0F);
    CHECK_FLOAT(blast.beam_length, 130.0F);
    CHECK_INT(blast.beam_start, 0);
    CHECK_INT(blast.beam_end, 180);
    CHECK_INT(blast.beam_speed, 91);
    CHECK_INT(blast.grow_start, 0);
    CHECK_INT(blast.grow_end, 80);
    CHECK_INT(blast.fade_start, 180);
    CHECK_INT(blast.end, 220);
    CHECK_INT(RECORD->state, BEAM_FADE);
    CHECK_NEAR(line_width, 3.2F, 1e-4F);
    CHECK_INT(ball_draws, 1);
}

TEST(past_the_floors_edge_it_flies_on)
{
    begin();
    origin.x = 231.0F;
    fire(0.0F, -6.0F, 0.0F);
    step(1);
    CHECK_INT(blasts, 1);
    begin();
    origin.x = 232.0F;
    fire(0.0F, -6.0F, 0.0F);
    step(119);
    CHECK_INT(RECORD->state, BEAM_FLY);
    CHECK_FLOAT(RECORD->fade, 1.0F);
    step(1);
    CHECK_INT(RECORD->state, BEAM_FADE);
    CHECK_NEAR(RECORD->fade, 0.8F, 1e-5F);
    CHECK_INT(blasts, 0);
}

TEST(a_strike_may_give_rings_instead)
{
    static const struct {
        int rings;
        Float roll;
        Uint32 held;
        Bool gives;
    } cases[] = {{0, 0.05F, PDD_DGT_TX, TRUE},  {0, 0.05F, PDD_DGT_TB, TRUE},
                 {0, 0.05F, PDD_DGT_TA, FALSE}, {0, 0.05F, 0, FALSE},
                 {0, 0.11F, PDD_DGT_TX, FALSE}, {1, 0.05F, PDD_DGT_TX, FALSE},
                 {-1, 0.05F, PDD_DGT_TX, TRUE}};
    int i;

    for (i = 0; i < 7; i++) {
        begin();
        rings = cases[i].rings;
        roll_all(cases[i].roll);
        pad.on = cases[i].held;
        fire(0.0F, -6.0F, 0.0F);
        fight_log[0] = 0;
        step(1);
        CHECK_INT(scattered, cases[i].gives);
        CHECK_INT(blasts, !cases[i].gives);
        CHECK_INT(RECORD->state, BEAM_FADE);
        if (cases[i].gives) {
            CHECK_AT(rings_at, 0.0F, FLOOR - 10.0F, -385.89F);
        }
        CHECK(fight_log[0] != 0);
    }
}

/* ---- its fade ----------------------------------------------------------- */

TEST(it_thins_until_it_ends)
{
    int i;

    begin();
    fire(0.0F, -6.0F, 0.0F);
    step(1);
    for (i = 2; i <= 20; i++) {
        step(1);
        CHECK_INT(lines, 1);
        CHECK_NEAR(line_width, 4.0F * powf(0.8F, (Float)i), 1e-4F);
    }
    step(1);
    CHECK_INT(lines, 0); /* too thin to see */
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
    CHECK_INT(blasts, 1);
}

TEST(a_cannon_under_the_floor_ends_it_at_once)
{
    begin();
    origin.y = FLOOR - 1.0F;
    fire(0.0F, -1.0F, 0.0F);
    step(1);
    CHECK_INT(blasts, 1);
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
    CHECK_INT(lines, 0);
}
