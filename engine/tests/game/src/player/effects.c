/* src/player/effects.c: bubbles, spin balls, dashes, trails, lights, ice */
#include <math.h>
#include <stdlib.h>

static int randoms[8], randoms_count = 1;
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % randoms_count];
}

#include "check.h"
#include "fakes/xmtrx.h"

#define rand test_rand
#include "player/effects.c"
#undef rand

#define UNIT (RAND_MAX + 1)

static NJS_MATRIX stack[8];
static struct task tasks[24], *killed;
static struct task_work works[24], player, camera;
static struct task_motion motion;
static struct player record;
static struct collision_work collision;
static struct collision_shape shape;
static int made, room, kills, blocks, blocks_room, character, leaving,
    play_time;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    if (made >= room) {
        return NULL;
    }
    tasks[made].work = &works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    killed = of;
    kills++;
}

void *heap_alloc(int size)
{
    if (blocks >= blocks_room) {
        return NULL;
    }
    blocks++;
    return malloc(size);
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    blocks--;
    free(mem);
}

struct player *player_get(Uint8 number)
{
    return player_records[number];
}

int player_get_character(Uint8 number)
{
    CHECK_INT(number, 0);
    return character;
}

int play_time_get(void)
{
    return play_time;
}

Bool placement_try_leave(struct task *of)
{
    return leaving;
}

static Bool editing;

Bool placement_editing(struct task *of)
{
    return editing;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = (Sint16)(to - from);

    return way > step ? from + step : way < -step ? from - step : to;
}

static const struct collision_shape *shape_given;

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    shape_given = shapes;
    CHECK_INT(kind, COLLISION_ATTACK);
    CHECK_INT(count, 1);
}

/* the inverse of any matrix that turns, scales and moves */
Bool njInvertMatrix(NJS_MATRIX *matrix)
{
    static NJS_MATRIX from;
    Float *f = (Float *)&from, *m, det;
    int i, j;

    njGetMatrix(&from);
    det = (f[0] * ((f[5] * f[10]) - (f[6] * f[9]))) -
          (f[1] * ((f[4] * f[10]) - (f[6] * f[8]))) +
          (f[2] * ((f[4] * f[9]) - (f[5] * f[8])));
    CHECK(matrix == NULL && det != 0.0F);
    static NJS_MATRIX to;
    m = (Float *)&to;
    memcpy(m, f, sizeof to);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            int a = (j + 1) % 3, b = (j + 2) % 3;
            int c = (i + 1) % 3, d = (i + 2) % 3;

            m[(i * 4) + j] = ((f[(a * 4) + c] * f[(b * 4) + d]) -
                              (f[(a * 4) + d] * f[(b * 4) + c])) /
                             det;
        }
    }
    CHECK_FLOAT(f[12], 0.0F);
    njSetMatrix(NULL, &to);
    return TRUE;
}

/* the drawing: what each draw saw */
static struct seen {
    void *what;
    NJS_TEXLIST *texlist;
    int n;
    Uint32 attr;
    NJS_MATRIX m;
    NJS_ARGB color;
    NJS_SPRITE sprite;
    Float frame;
    int source, destination;
} draws[8], *seen;
static int draw_count, fogs;
static NJS_TEXLIST *texlist;
static NJS_ARGB color;
static int source, destination;

static void see(void *what, int n, Uint32 attr)
{
    seen = &draws[draw_count % 8];
    draw_count++;
    seen->what = what;
    seen->texlist = texlist;
    seen->n = n;
    seen->attr = attr;
    seen->color = color;
    seen->source = source;
    seen->destination = destination;
    njGetMatrix(&seen->m);
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist = list;
    return 0;
}

Sint32 njSetTextureNum(Uint32 n)
{
    CHECK_INT(n, 0);
    return 0;
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    color = *mat;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njControl3D(Uint32 flag)
{
}

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_SOURCE_COLOR) {
        source = mode;
    } else {
        destination = mode;
    }
}

void sprite_draw_3d(NJS_SPRITE *sprite, Int entry, Uint32 attr)
{
    see(sprite->tanim, entry, attr);
    seen->sprite = *sprite;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_INT(fogs, -1);
    see(sp, n, attr);
}

void njDrawTriangle3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    see(p, n, attr);
}

void draw_tree(NJS_OBJECT *object)
{
    see(object, 0, 0);
}

void njSimpleAction(NJS_ACTION *action, Float frame)
{
    see(action->motion, 0, 0);
    CHECK_PTR(action->object, &sonic_aura_object);
    seen->frame = frame;
}

/* the drawn matrix moves the origin to x, y, z */
static void saw_at(Float x, Float y, Float z)
{
    CHECK_NEAR(seen->m[12], x, 0.002F);
    CHECK_NEAR(seen->m[13], y, 0.002F);
    CHECK_NEAR(seen->m[14], z, 0.002F);
    CHECK_INT(_stack_size_, 1);
}

static void setup(void)
{
    njInitMatrix(stack, 8, 0);
    room = 24;
    blocks_room = 1000;
    player_work[0] = &player;
    player_motion[0] = &motion;
    player_records[0] = &record;
    motion.record = &record;
    player.collision = &collision;
    collision.shapes = &shape;
    camera_work = &camera;
    character = CHARACTER_SONIC;
    randoms[0] = UNIT / 2;
}

/* a task of step's own */
static struct task_work *effect(void (*step)(struct task *of))
{
    setup();
    task_create(TASK_WORK, 0, step);
    return &works[0];
}

static void run(int steps)
{
    while (steps-- > 0) {
        tasks[0].step(&tasks[0]);
    }
}

/* bubbles */

/* the player under 100 of water, his mouth 3 out along x of his own frame */
static struct task_work *bubbling(void)
{
    struct task_work *work = effect(bubbles_start);

    record.shadow.last_above_flags = WORLD_WATER;
    record.shadow.above = 100.0F;
    record.weld_point4.x = 3.0F;
    record.weld_axis4.x = 1.0F;
    record.weld_point5.y = 4.0F;
    record.weld_axis5.y = 1.0F;
    record.anim.frame = 5.0F;
    run(1);
    return work;
}

static int bubble_count(struct task_work *work)
{
    struct bubble *bubble, *prev = NULL;
    int count = 0;

    for (bubble = BUBBLES(work)->list; bubble != NULL; bubble = bubble->next) {
        CHECK_PTR(bubble->prev, prev);
        prev = bubble;
        count++;
    }
    CHECK_INT(blocks, count);
    return count;
}

TEST(bubbles_take_player_0s_characters_sources)
{
    static const struct {
        int character, row;
    } rows[] = {{CHARACTER_TAILS, 0},
                {CHARACTER_BIG, 3},
                {CHARACTER_SONIC, 6},
                {CHARACTER_KNUCKLES, 9},
                {CHARACTER_AMY, 12}};
    struct task_work *work;
    int i;

    work = bubbling();
    CHECK(tasks[0].step == bubbles_step);
    CHECK(tasks[0].draw == bubbles_draw);
    CHECK(tasks[0].destructor == bubbles_destroy);
    for (i = 0; i < 5; i++) {
        character = rows[i].character;
        bubbles_start(&tasks[0]);
        CHECK_PTR(BUBBLES(work)->sources, &bubble_sources[rows[i].row]);
    }
    character = CHARACTER_E102;
    bubbles_start(&tasks[0]);
    CHECK_PTR(BUBBLES(work)->sources, NULL);
    run(1);
    CHECK_INT(kills, 1);
    character = CHARACTER_SONIC;
    bubbles_start(&tasks[0]);
    player_work[0] = NULL;
    run(1);
    CHECK_INT(kills, 2);
}

TEST(the_editor_labels_bubbles_and_runs_nothing)
{
    struct task_work *work = effect(bubbles_start);

    editing = TRUE;
    BUBBLES(work)->sources = &bubble_sources[1];
    run(1);
    CHECK_PTR(BUBBLES(work)->sources, &bubble_sources[1]);
    run(1);
    CHECK_INT(kills, 0);
    CHECK_INT(draw_count, 0);
}

TEST(a_bubble_starts_at_his_mouth)
{
    struct task_work *work = bubbling();
    struct bubble *bubble;

    shape.center.x = 10.0F;
    shape.center.y = 20.0F;
    bubble = bubble_create(work);
    CHECK(bubble != NULL);
    /* Sonic's: 0.4 back along the axis and 2 down, turned half round */
    CHECK_NEAR(bubble->pos.x, 10.0F - 2.6F, 0.001F);
    CHECK_NEAR(bubble->pos.y, 18.0F, 0.001F);
    CHECK_NEAR(bubble->pos.z, 0.0F, 0.001F);
    CHECK_NEAR(bubble->speed.x, 0.18F, 0.001F);
    CHECK_NEAR(bubble->speed.y, 0.0F, 0.001F);
    CHECK_FLOAT(bubble->surface, 100.0F);
    CHECK_NEAR(bubble->max_size, 0.3F, 0.001F);
    CHECK_NEAR(bubble->size, 0.03F, 0.0001F);
    CHECK_NEAR(bubble->aspect, 0.85F, 0.001F);
    CHECK_INT(bubble->spin, 0);
    CHECK_INT(_stack_size_, 1);
    /* Big's come from weld 5 */
    BUBBLES(work)->sources = &bubble_sources[3];
    bubble = bubble_create(work);
    CHECK_NEAR(bubble->pos.x, 10.0F, 0.001F);
    CHECK_NEAR(bubble->pos.y, 26.5F, 0.001F);
    CHECK_NEAR(bubble->speed.y, 0.3F, 0.001F);
    CHECK_INT(bubble_count(work), 2);
    /* one of neither kind is at his eyes */
    record.consts.eye_height = 7.0F;
    bubble_sources[3].start.kind = 2;
    bubble = bubble_create(work);
    CHECK_NEAR(bubble->pos.x, 7.5F, 0.001F);
    CHECK_NEAR(bubble->pos.y, 27.0F, 0.001F);
    CHECK_NEAR(bubble->speed.x, -0.3F, 0.001F);
}

TEST(a_bubbles_chances_spread_it)
{
    struct task_work *work = bubbling();
    struct bubble *bubble;

    randoms[0] = 0;
    bubble = bubble_create(work);
    CHECK_NEAR(bubble->max_size, 0.2F, 0.001F);
    /* the spread is the world's, half a turn from his own frame */
    CHECK_NEAR(bubble->speed.x, 0.12F, 0.001F);
    CHECK_NEAR(bubble->speed.y, -0.06F, 0.001F);
    CHECK_NEAR(bubble->speed.z, -0.06F, 0.001F);
    CHECK_FLOAT(bubble->aspect, 1.0F);
    CHECK_NEAR(bubble->spin, -728, 1);
    CHECK_INT(bubble->ang, 0);
    randoms[0] = RAND_MAX;
    bubble = bubble_create(work);
    CHECK_NEAR(bubble->max_size, 0.4F, 0.001F);
    CHECK_NEAR(bubble->speed.x, 0.24F, 0.001F);
    CHECK_NEAR(bubble->aspect, 0.7F, 0.001F);
    CHECK_NEAR(bubble->spin, 728, 1);
}

TEST(a_bubble_needs_water_less_than_500_above)
{
    struct task_work *work = bubbling();

    record.shadow.last_above_flags = ~WORLD_WATER;
    CHECK_PTR(bubble_create(work), NULL);
    record.shadow.last_above_flags = WORLD_WATER;
    record.shadow.above = -2.0F;
    CHECK_PTR(bubble_create(work), NULL);
    record.shadow.above = -1.9F;
    CHECK(bubble_create(work) != NULL);
    record.shadow.above = 498.0F;
    CHECK_PTR(bubble_create(work), NULL);
    record.shadow.above = 497.9F;
    CHECK(bubble_create(work) != NULL);
    blocks_room = 2;
    CHECK_PTR(bubble_create(work), NULL);
    CHECK_INT(bubble_count(work), 2);
}

TEST(bubbles_leave_the_list_from_either_end)
{
    struct task_work *work = bubbling();
    struct bubble *a = bubble_create(work), *b = bubble_create(work),
                  *c = bubble_create(work), *d = bubble_create(work);

    CHECK_INT(bubble_count(work), 4);
    CHECK_PTR(BUBBLES(work)->list, d);
    bubble_free(work, b);
    CHECK_INT(bubble_count(work), 3);
    CHECK_PTR(c->next, a);
    bubble_free(work, d);
    CHECK_PTR(BUBBLES(work)->list, c);
    CHECK_INT(bubble_count(work), 2);
    bubble_free(work, a);
    CHECK_INT(bubble_count(work), 1);
    CHECK_PTR(c->next, NULL);
    bubble_create(work);
    bubbles_destroy(&tasks[0]);
    CHECK_INT(bubble_count(work), 0);
}

TEST(under_water_he_bubbles_in_bursts_by_chance)
{
    struct task_work *work = bubbling();

    randoms[0] = 0;
    run(1);
    CHECK_INT(work->submode, BUBBLES_STEADY);
    CHECK_INT(bubble_count(work), 0);
    record.anim.frame = 1.0F;
    run(1);
    CHECK_INT(work->submode, BUBBLES_BURSTING);
    CHECK_INT(TASK_TIMER(work), BURST_TIME + 1);
    CHECK_INT(work->tick, BUBBLES_UNDER_WATER);
    run(1);
    CHECK_INT(bubble_count(work), 1);
    CHECK_INT(TASK_TIMER(work), BURST_TIME + 1);
    /* Sonic's chance under water is a tenth */
    randoms[0] = UNIT / 10 + 1;
    run(1);
    CHECK_INT(bubble_count(work), 1);
    randoms[0] = UNIT / 10 - 1;
    run(1);
    CHECK_INT(bubble_count(work), 2);
    /* later steps make bubbles too, and take the burst's time */
    frame_step = 1;
    run(1);
    CHECK_INT(bubble_count(work), 3);
    CHECK_INT(TASK_TIMER(work), BURST_TIME);
    record.anim.frame = 2.0F;
    randoms[0] = RAND_MAX;
    run(BURST_TIME);
    CHECK_INT(work->submode, BUBBLES_BURSTING);
    run(1);
    CHECK_INT(work->submode, BUBBLES_STEADY);
}

TEST(drowning_he_bubbles_between_bursts_too)
{
    struct task_work *work = bubbling();

    player.submode = PLAYER_MODE_DROWN;
    frame_step = 1;
    /* 0.4 between bursts */
    randoms[0] = (int)(UNIT * 0.39F);
    run(1);
    CHECK_INT(work->tick, BUBBLES_DROWN_STEADY);
    CHECK_INT(bubble_count(work), 1);
    randoms[0] = (int)(UNIT * 0.41F);
    run(1);
    CHECK_INT(bubble_count(work), 1);
    /* and always in them */
    record.anim.frame = 0.0F;
    run(1);
    randoms[0] = RAND_MAX;
    run(1);
    CHECK_INT(work->tick, BUBBLES_DROWN_BURST);
    CHECK_INT(bubble_count(work), 2);
}

TEST(a_bubble_rises_drags_grows_and_spins)
{
    struct task_work *work = bubbling();
    struct bubble *bubble = bubble_create(work);

    bubble->pos.x = 50.0F;
    bubble->pos.y = 60.0F;
    bubble->pos.z = 70.0F;
    bubble->speed.x = 1.0F;
    bubble->speed.y = 2.0F;
    bubble->speed.z = 3.0F;
    bubble->spin = 0x100;
    bubble->ang = 0x20;
    run(1);
    CHECK_NEAR(bubble->pos.x, 51.0F, 0.001F);
    CHECK_NEAR(bubble->pos.y, 62.0F, 0.001F);
    CHECK_NEAR(bubble->pos.z, 73.0F, 0.001F);
    CHECK_NEAR(bubble->speed.x, 0.961F, 0.0001F);
    CHECK_NEAR(bubble->speed.y, 2.03F * 0.961F, 0.0001F);
    CHECK_NEAR(bubble->speed.z, 3.0F * 0.961F, 0.0001F);
    CHECK_NEAR(bubble->size, 0.13F, 0.0001F);
    CHECK_INT(bubble->ang, 0x120);
    run(3);
    /* no larger than its size */
    CHECK_NEAR(bubble->size, 0.3F, 0.0001F);
    /* only on a frame's first step */
    frame_step = 1;
    run(1);
    CHECK_INT(bubble->ang, 0x420);
}

TEST(a_bubble_wobbles_by_chance)
{
    struct task_work *work = bubbling();
    struct bubble *bubble = bubble_create(work);

    bubble->pos.x = 50.0F;
    bubble->speed.x = bubble->speed.y = bubble->speed.z = 0.0F;
    randoms_count = 3;
    random_next = 0;
    randoms[0] = (int)(UNIT * 0.29F);
    randoms[1] = 0;
    randoms[2] = RAND_MAX;
    run(1);
    CHECK_NEAR(bubble->speed.x, -0.06F, 0.0001F);
    CHECK_NEAR(bubble->speed.z, 0.06F, 0.0001F);
    CHECK_NEAR(bubble->speed.y, 0.0288F, 0.0001F);
    random_next = 0;
    randoms[0] = (int)(UNIT * 0.31F);
    run(1);
    CHECK_NEAR(bubble->speed.x, -0.0577F, 0.0001F);
}

TEST(a_bubble_bursts_at_the_surface)
{
    struct task_work *work = bubbling();
    struct bubble *a = bubble_create(work), *b = bubble_create(work);

    b->pos.y = 100.0F;
    b->speed.y = 0.0F;
    b->pos.x = 50.0F;
    a->pos.x = 50.0F;
    a->pos.y = 99.9F;
    a->speed.y = 0.0F;
    run(1);
    /* near it, a bubble grows no farther than it */
    CHECK_INT(bubble_count(work), 1);
    CHECK_PTR(BUBBLES(work)->list, a);
    CHECK_NEAR(a->size, 0.1F, 0.0001F);
}

TEST(his_face_pushes_bubbles_out_but_never_down)
{
    struct task_work *work = bubbling();
    struct bubble *bubble = bubble_create(work);

    /* his source is 0.4 in and 2 down from the weld at -3: the ball is
     * about -3.4, 2, with the source on its surface: radius 4.0792 */
    bubble->size = 0.0F;
    bubble->pos.x = -3.4F + 1.0F;
    bubble->pos.y = 2.0F;
    bubble->pos.z = 0.0F;
    bubble->speed.x = bubble->speed.y = bubble->speed.z = 0.0F;
    run(1);
    CHECK_NEAR(bubble->pos.x, -3.4F + 4.1792F, 0.001F);
    CHECK_NEAR(bubble->pos.y, 2.0F, 0.001F);
    bubble->size = 0.0F;
    bubble->speed.y = 0.0F;
    bubble->pos.x = -3.4F;
    bubble->pos.y = 1.0F;
    bubble->pos.z = 1.0F;
    run(1);
    CHECK_NEAR(bubble->pos.y, 1.0F, 0.001F);
    CHECK_NEAR(bubble->pos.z, 4.1792F * 0.70711F, 0.001F);
    /* at its very center it stays */
    bubble->size = 0.0F;
    bubble->speed.x = bubble->speed.y = bubble->speed.z = 0.0F;
    bubble->pos.x = -3.4F;
    bubble->pos.y = 2.0F;
    bubble->pos.z = 0.05F;
    run(1);
    CHECK_NEAR(bubble->pos.z, 0.05F, 0.001F);
}

TEST(bubbles_draw_squashed_and_halfway_back)
{
    struct task_work *work = bubbling();
    struct bubble *bubble = bubble_create(work);

    bubble->ang = 0x1000;
    bubble->spin = 0x100;
    bubble->speed.x = 2.0F;
    bubble->pos.x = 9.0F;
    bubbles_draw(&tasks[0]);
    CHECK_INT(draw_count, 1);
    CHECK_PTR(seen->what, &bubble_texanim);
    CHECK_PTR(seen->sprite.tlist, &eff_regular_texlist);
    CHECK_INT(seen->attr,
              NJD_SPRITE_ANGLE | NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    CHECK_INT(seen->sprite.ang, 0x1000);
    CHECK_FLOAT(seen->sprite.p.x, 9.0F);
    CHECK_NEAR(seen->sprite.sx, 0.03F, 0.0001F);
    CHECK_NEAR(seen->sprite.sy, 0.0255F, 0.0001F);
    CHECK_INT(seen->destination, NJD_COLOR_BLENDING_ONE);
    /* a new one has yet to move */
    frame_redrawing = TRUE;
    bubble->size = 0.03F;
    bubbles_draw(&tasks[0]);
    CHECK_FLOAT(seen->sprite.p.x, 9.0F);
    bubble->size = 0.2F;
    bubbles_draw(&tasks[0]);
    CHECK_FLOAT(seen->sprite.p.x, 8.0F);
    CHECK_INT(seen->sprite.ang, 0xf80);
    CHECK_NEAR(seen->sprite.sx, 0.15F, 0.0001F);
    bubble->size = bubble->max_size;
    bubbles_draw(&tasks[0]);
    CHECK_NEAR(seen->sprite.sx, 0.3F, 0.0001F);
    frame_step = 1;
    bubbles_draw(&tasks[0]);
    CHECK_INT(draw_count, 4);
}

/* the spin balls */

TEST(a_jitter_ball_moves_with_him_and_fades)
{
    struct task_work *work = effect(ball_jitter_start);

    randoms_count = 8;
    randoms[0] = UNIT / 10 * 3; /* 0.5 further */
    /* no turns, and the second look */
    run(1);
    CHECK_NEAR(work->pos.y, 5.5F, 0.001F);
    CHECK_PTR(BALL(work)->texlist, &ball_textures[1]);
    CHECK_INT(draw_count, 1);
    CHECK_NEAR(seen->color.a, 0.0F, 0.0F);
    player.pos.x = 10.0F;
    run(1);
    CHECK_PTR(seen->what, &sonic_ball_object);
    CHECK_PTR(seen->texlist, &ball_textures[1]);
    CHECK_NEAR(seen->color.a, -0.2F, 0.001F);
    CHECK_FLOAT(color.a, 0.0F);
    saw_at(10.0F, 4.5F, 0.0F);
    CHECK_NEAR(seen->m[0], 0.7F * 0.70711F, 0.001F);
    CHECK_NEAR(seen->m[1], -0.7F * 0.70711F, 0.001F);
    CHECK_NEAR(seen->m[5], 1.1F * 0.70711F, 0.001F);
    CHECK_NEAR(seen->m[10], 0.8F, 0.001F);
    run(4);
    CHECK_INT(kills, 0);
    CHECK_INT(draw_count, 6);
    CHECK_NEAR(seen->color.a, -1.0F, 0.001F);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draw_count, 6);
    CHECK_INT(stub_calls("draw_attr_save"), 6);
    CHECK_INT(stub_calls("draw_attr_restore"), 6);
#ifdef SA_US
    CHECK(tasks[0].draw == NULL);
#endif
}

TEST(a_ball_starts_up_from_him_as_he_leans)
{
    struct task_work *work = effect(ball_jitter_start);

    randoms[0] = 0;
    player.ang.z = 0x4000;
    ball_jitter_place(work);
    CHECK_NEAR(work->pos.x, -5.0F, 0.001F);
    CHECK_NEAR(work->pos.y, 0.2F, 0.001F);
    ball_follow_place(work);
    CHECK_NEAR(work->pos.x, -5.0F, 0.001F);
    CHECK_NEAR(work->pos.y, 1.0F, 0.001F);
    ball_shrink_place(work);
    CHECK_NEAR(work->pos.x, -5.0F, 0.001F);
    CHECK_FLOAT(work->scl.x, 3.0F);
    player.ang.z = 0;
    player.ang.x = 0x4000;
    player.pos.z = 100.0F;
    ball_shrink_place(work);
    CHECK_NEAR(work->pos.z, 105.0F, 0.001F);
    CHECK_PTR(BALL(work)->texlist, &ball_textures[1]);
    randoms[0] = UNIT / 2 + 1;
    ball_shrink_place(work);
    CHECK_PTR(BALL(work)->texlist, &ball_textures[0]);
    /* the chance turns the last of the way */
    randoms[0] = UNIT / 4; /* a quarter turn of each */
    player.ang.x = 0;
    ball_jitter_place(work);
    CHECK_NEAR(work->pos.z, 0.45F, 0.01F);
    CHECK_NEAR(work->pos.y, 5.0F, 0.01F);
    ball_follow_place(work);
    CHECK_NEAR(work->pos.z, 1.5F, 0.01F);
    CHECK_FLOAT(work->scl.z, 100.0F);
    CHECK_INT(_stack_size_, 1);
    /* without him, only the look is chosen */
    player_work[0] = NULL;
    work->pos.x = 7.0F;
    ball_jitter_place(work);
    ball_follow_place(work);
    ball_shrink_place(work);
    CHECK_FLOAT(work->pos.x, 7.0F);
    CHECK_PTR(BALL(work)->texlist, &ball_textures[1]);
    CHECK_FLOAT(work->scl.x, 3.0F);
}

TEST(a_follow_ball_stays_a_step_behind)
{
    effect(ball_follow_start);
    randoms[0] = 0;
    run(1);
    CHECK(tasks[0].draw == ball_follow_draw);
    saw_at(0.0F, 6.0F, 0.0F);
    player.pos.x = 10.0F;
    player.ang.y = 0x4000;
    run(1);
    saw_at(0.0F, 6.0F, 0.0F);
    CHECK_NEAR(seen->m[0], 1.0F, 0.001F);
    CHECK_NEAR(seen->color.a, -0.2F, 0.001F);
    player.pos.x = 20.0F;
    run(1);
    saw_at(10.0F, 6.0F, 0.0F);
    CHECK_NEAR(seen->m[2], 1.0F, 0.001F);
    run(3);
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draw_count, 6);
}

TEST(a_shrink_ball_is_left_shrinking)
{
    effect(ball_shrink_start);
    player.pos.x = 10.0F;
    run(1);
    player.pos.x = 90.0F;
    saw_at(10.0F, 5.0F, 0.0F);
    CHECK_NEAR(seen->m[0], 3.0F, 0.001F);
    CHECK_NEAR(seen->color.a, 0.0F, 0.0F);
    run(2);
    saw_at(10.0F, 5.0F, 0.0F);
    CHECK_NEAR(seen->m[0], 2.6F, 0.001F);
    CHECK_NEAR(seen->m[5], 2.6F, 0.001F);
    CHECK_NEAR(seen->m[10], 2.6F, 0.001F);
    CHECK_NEAR(seen->color.a, -0.2F, 0.001F);
    run(8);
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draw_count, 11);
#ifdef SA_US
    CHECK(tasks[0].draw == NULL);
#endif
}

static const struct task *drawing;

int present_drawing(const struct task *task)
{
    return task == drawing;
}

TEST(a_second_picture_draws_a_ball_as_its_last_step_found_it)
{
    struct task_work *work = effect(ball_shrink_start), left;

    run(1);
    play_time = 5;
    frame_split = TRUE;
    run(1);
    CHECK_INT(balls_count, 0);
    frame_step = 1;
    run(1);
    CHECK_INT(balls_count, 1);
    CHECK_NEAR(work->scl.x, 2.2F, 0.001F);
    left = *work;
    frame_redrawing = TRUE;
    drawing = &tasks[0];
    ball_shrink_draw(&tasks[0]);
    CHECK_NEAR(seen->m[0], 2.6F, 0.001F);
    /* only in the pass's call of the ball's own draw, and that frame's */
    *work = left;
    drawing = NULL;
    ball_shrink_draw(&tasks[0]);
    CHECK_NEAR(seen->m[0], 2.2F, 0.001F);
    drawing = &tasks[0];
    play_time = 6;
    ball_shrink_draw(&tasks[0]);
    CHECK_NEAR(seen->m[0], 2.2F, 0.001F);
    ball_give(&tasks[1], &works[1]);
    CHECK_FLOAT(works[1].scl.x, 0.0F);
}

TEST(the_balls_store_keeps_eight_a_frame)
{
    int i;

    setup();
    frame_step = 1;
    ball_keep(&tasks[0], &works[0]);
    CHECK_INT(balls_count, 0);
    frame_split = frame_later_draws = TRUE;
    ball_keep(&tasks[0], &works[0]);
    CHECK_INT(balls_count, 0);
    frame_later_draws = FALSE;
    play_time = 1;
    for (i = 0; i < 9; i++) {
        works[i].scl.x = i;
        works[i].ang.y = i * 2;
        ball_keep(&tasks[i], &works[i]);
    }
    CHECK_INT(balls_count, 8);
    /* a ball kept again keeps its place */
    works[3].scl.x = 33.0F;
    ball_keep(&tasks[3], &works[3]);
    CHECK_INT(balls_count, 8);
    CHECK_FLOAT(ball_kept_find(&tasks[3])->scl.x, 33.0F);
    CHECK_INT(ball_kept_find(&tasks[7])->ang.y, 14);
    CHECK_PTR(ball_kept_find(&tasks[8]), NULL);
    play_time = 2;
    ball_keep(&tasks[8], &works[8]);
    CHECK_INT(balls_count, 1);
    CHECK_PTR(ball_kept_find(&tasks[3]), NULL);
}

/* the dash */

static NJS_MODEL streak;
static NJS_POINT3 streak_points[4];

/* a dash from 0, 0, 0, whose streak runs from x 8 to its odd points at 0 */
static struct task_work *dash(void)
{
    struct task_work *work = effect(dash_start);

    streak_points[0].x = streak_points[2].x = 8.0F;
    streak_points[1].y = 1.0F;
    streak_points[3].y = -1.0F;
    streak.nbPoint = 4;
    streak.points = streak_points;
    sonic_dash_object.model = &streak;
    record.consts.center_y = 5.0F;
    shape.center.y = 5.0F;
    run(1);
    return work;
}

TEST(a_dash_copies_the_streak_or_ends)
{
    struct task_work *work = effect(dash_start);
    NJS_OBJECT *copy;
    int i;

    streak.nbPoint = 4;
    streak.points = streak_points;
    streak_points[3].z = 9.0F;
    sonic_dash_object.model = &streak;
    for (i = 0; i < 3; i++) {
        blocks_room = i;
        run(1);
        CHECK_INT(kills, i + 1);
        CHECK_INT(blocks, 0);
    }
    blocks_room = 3;
    shape.center.x = 4.0F;
    run(1);
    CHECK_INT(blocks, 3);
    copy = DASH(work)->object;
    CHECK(copy != &sonic_dash_object && copy->model != &streak &&
          copy->model->points != streak_points);
    CHECK_FLOAT(copy->model->points[3].z, 9.0F);
    CHECK_FLOAT(work->pos.x, 4.0F);
    CHECK(tasks[0].step == dash_step);
    tasks[0].destructor(&tasks[0]);
    CHECK_INT(blocks, 0);
}

TEST(a_dash_stretches_back_to_where_it_started)
{
    struct task_work *work = dash();

    dash_draw(&tasks[0]);
    CHECK_INT(draw_count, 0);
    record.own.sonic.dashes[0] = 4 | 2;
    player.pos.x = 16.0F;
    run(1);
    CHECK_PTR(seen->what, &sonic_dash_object);
    CHECK_PTR(seen->texlist, &dash_textures[0]);
    saw_at(16.0F, 5.0F, 0.0F);
    CHECK_NEAR(work->scl.x, 2.0F, 0.001F);
    /* the streak's far end is the start */
    CHECK_NEAR(seen->m[0] * 8.0F, -16.0F, 0.01F);
    CHECK_NEAR(seen->m[5], 1.0F, 0.001F);
    player.pos.x = 16.0F;
    run(1);
    CHECK_PTR(seen->what, DASH(work)->object);
    CHECK_PTR(seen->texlist, &dash_textures[1]);
    run(18);
    CHECK_INT(kills, 0);
    CHECK_PTR(seen->texlist, &dash_textures[19]);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draw_count, 20);
}

TEST(a_dashs_near_end_turns_to_the_next_step)
{
    struct task_work *work = dash();
    NJS_POINT3 point, end;
    int i;

    record.own.sonic.dashes[0] = 4 | 2;
    player.pos.x = 8.0F;
    run(1);
    player.pos.x = 8.0F;
    player.pos.z = 8.0F;
    run(1);
    /* the odd points, drawn, lie where the second step's own turn puts
     * them: about y here, so their height is as it was, and the rest stay */
    for (i = 0; i < 4; i++) {
        njPushMatrix(&seen->m);
        point = DASH(work)->object->model->points[i];
        njCalcPoint(NULL, &point, &end);
        njPopMatrix(1);
        CHECK_NEAR(end.x, i & 1 ? 8.0F : 0.0F, 0.01F);
        CHECK_NEAR(end.y, 5.0F + streak_points[i].y, 0.01F);
        CHECK_NEAR(end.z, 0.0F, 0.01F);
    }
    /* now one that climbs */
    kills = 0;
    memset(&works[0], 0, sizeof works[0]);
    player.pos.x = player.pos.y = player.pos.z = 0.0F;
    tasks[0].step = dash_start;
    run(1);
    player.pos.x = 8.0F;
    run(1);
    player.pos.y = 8.0F;
    run(1);
    njPushMatrix(&seen->m);
    point = DASH(work)->object->model->points[1];
    njCalcPoint(NULL, &point, &end);
    njPopMatrix(1);
    /* its way back is straight down: the streak's y turns to x */
    CHECK_NEAR(fabsf(end.x - 8.0F), 1.0F, 0.01F);
    CHECK_NEAR(end.y, 5.0F, 0.01F);
}

TEST(a_dash_that_went_nowhere_turns_nothing)
{
    struct task_work *work = dash();

    record.own.sonic.dashes[0] = 4 | 2;
    run(1);
    CHECK_FLOAT(work->scl.x, 0.0F);
    player.pos.x = 5.0F;
    run(1);
    CHECK_FLOAT(DASH(work)->object->model->points[1].y, 1.0F);
    CHECK_FLOAT(DASH(work)->object->model->points[1].x, 0.0F);
    /* and none without him */
    kills = 0;
    work->timer = 0;
    player_work[0] = NULL;
    run(2);
    CHECK_INT(kills, 0);
    CHECK_INT(draw_count, 4);
}

TEST(a_new_run_of_dashes_takes_the_second_set)
{
    struct task_work *work = dash();
    int i;

    for (i = 0; i < 8; i += 2) {
        work->timer = 0;
        work->flags = 0;
        record.own.sonic.dashes[0] = i;
        run(1);
#ifdef SA_US
        CHECK_INT(work->flags, i != (4 | 2) ? DASH_SECOND_SET : 0);
#else
        CHECK_INT(work->flags, i == 4 ? DASH_SECOND_SET : 0);
#endif
    }
    work->flags = DASH_SECOND_SET;
    draw_count = 0;
    run(17);
    CHECK_PTR(seen->texlist, &dash_textures_b[17]);
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draw_count, 17);
}

TEST(a_streak_of_five_lengths)
{
    dash();
    record.own.sonic.dashes[0] = 4 | 2;
    player.pos.x = 39.9F;
    run(1);
    CHECK_INT(kills, 0);
    made = 0;
    memset(&works[0], 0, sizeof works[0]);
    dash();
    player.pos.x = 40.1F;
    kills = 0;
    run(1);
#ifdef SA_US
    CHECK_INT(kills, 1);
#else
    CHECK_INT(kills, 0);
#endif
}

/* the aura */

static NJS_MOTION moved, blended;
static NJS_ACTION act = {NULL, &moved}, blend = {NULL, &blended};
static struct player_action actions[4];

static Float aura_green(int time)
{
#ifdef SA_US
    time_steps = time;
#endif
    play_time = time;
    draw_count = 0;
    aura_draw(&player, &motion, &record);
    CHECK_INT(draw_count, 3);
    return draws[0].color.g;
}

TEST(his_aura_pulses_blue_in_three_shells)
{
    setup();
    actions[2].action = &act;
    record.anim.actions = actions;
    record.anim.action = 2;
    record.anim.state = PLAYER_ANIM_LOOP;
    record.anim.frame = 4.5F;
    record.anim.blend = &blend;
    CHECK_NEAR(aura_green(0), 0.28F, 0.0001F);
    CHECK_PTR(draws[0].what, &moved);
    CHECK_FLOAT(draws[2].frame, 4.5F);
    CHECK_FLOAT(draws[0].color.r, 0.0F);
    CHECK_FLOAT(draws[0].color.b, 1.0F);
    CHECK_FLOAT(draws[0].m[0], 1.0F);
    CHECK_FLOAT(draws[1].color.r, 0.05F);
    CHECK_NEAR(draws[1].color.g, 0.13F, 0.0001F);
    CHECK_NEAR(draws[1].m[0], 1.05F, 0.0001F);
    CHECK_NEAR(draws[1].m[5], 1.05F, 0.0001F);
    CHECK_NEAR(draws[2].color.g, 0.08F, 0.0001F);
    CHECK_FLOAT(draws[2].color.b, 0.3F);
    CHECK_NEAR(draws[2].m[10], 1.1025F, 0.0001F);
    CHECK_FLOAT(color.b, 0.0F);
    CHECK_INT(_stack_size_, 1);
    CHECK_NEAR(aura_green(32), 0.19F, 0.0001F);
    CHECK_NEAR(aura_green(64), 0.1F, 0.0001F);
    CHECK_NEAR(aura_green(96), 0.19F, 0.0001F);
    CHECK_NEAR(aura_green(128), 0.28F, 0.0001F);
    record.anim.state = PLAYER_ANIM_BLENDING;
    aura_green(0);
    CHECK_PTR(draws[1].what, &blended);
    frame_step = 1;
    aura_draw(&player, &motion, &record);
    CHECK_INT(draw_count, 3);
}

/* the trails */

static NJS_POINT3 follow;

/* a trail of count points toward follow, 8 ahead along z */
static struct task_work *trailing(int count)
{
    setup();
    follow.x = follow.y = follow.z = 0.0F;
    trail_create(&follow, count);
    follow.z = 8.0F;
    run(1);
    return &works[0];
}

TEST(a_trail_starts_with_three_points)
{
    NJS_POINT3COL *strip;

    trailing(8);
    CHECK_INT(kills, 0);
    CHECK(tasks[0].step == trail_step);
    CHECK(tasks[0].draw == trail_draw);
    strip = STRIP(&tasks[0]);
    CHECK_INT(strip->num, 3);
    CHECK_FLOAT(strip->p[0].z, 0.0F);
    CHECK_NEAR(strip->p[1].x, 0.4F, 0.001F);
    CHECK_NEAR(strip->p[1].z, 8.0F, 0.001F);
    CHECK_NEAR(strip->p[2].x, -0.4F, 0.002F);
    CHECK_NEAR(strip->p[2].z, 12.0F, 0.001F);
    CHECK_INT(works[0].ang.z, 0x300);
    CHECK_INT(strip->col[2].color, 0xffffffff);
    CHECK_INT(draw_count, 1);
    CHECK_PTR(seen->what, strip);
    CHECK_INT(seen->n, 1);
    CHECK_PTR(seen->texlist, &trail_textures[0]);
    CHECK_INT(seen->attr, NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL |
                              NJD_DRAW_CONNECTED);
    CHECK_INT(destination, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(_stack_size_, 1);
    tasks[0].destructor(&tasks[0]);
    CHECK_INT(blocks, 1);
}

TEST(a_trail_climbs_along_its_way)
{
    NJS_POINT3COL *strip;

    setup();
    trail_create(&follow, 8);
    follow.y = 8.0F;
    run(1);
    strip = STRIP(&tasks[0]);
    CHECK_INT(strip->num, 3);
    CHECK_NEAR(strip->p[1].y, 8.0F, 0.01F);
    CHECK_NEAR(strip->p[1].z, 0.0F, 0.02F);
    CHECK_NEAR(works[0].pos.y, 8.0F, 0.01F);
}

TEST(a_trail_grows_a_point_a_step_and_then_fades)
{
    static const Uint8 us[] = {0, 0, 112, 112, 144, 144, 112, 112, 255, 255};
    NJS_POINT3COL *strip;
    int i;

    trailing(10);
    strip = STRIP(&tasks[0]);
    for (i = 4; i <= 10; i++) {
        CHECK(tasks[0].step == trail_step);
        follow.z += 1.0F;
        run(1);
        CHECK_INT(strip->num, i);
        CHECK_NEAR(works[0].pos.z, follow.z, 0.001F);
        CHECK_NEAR(strip->p[i - 1].z, follow.z + 1.0F, 0.001F);
    }
    CHECK(tasks[0].step == trail_fade);
    CHECK_INT(seen->n, 8);
    for (i = 0; i < 10; i++) {
        CHECK_INT(strip->tex[i].tex.u, us[i]);
        CHECK_INT(strip->tex[i].tex.v, i & 1 ? 255 : 0);
    }
    run(1);
    CHECK_INT(strip->col[0].argb.a, 250);
    CHECK_INT(strip->col[9].argb.a, 250);
    run(49);
    CHECK_INT(strip->col[9].argb.a, 5);
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
#ifdef SA_US
    CHECK(tasks[0].draw == NULL);
#endif
}

TEST(a_trail_fades_once_it_stops)
{
    trailing(10);
    follow.z += 0.04F;
    run(1);
    CHECK_INT(STRIP(&tasks[0])->num, 3);
    CHECK(tasks[0].step == trail_fade);
    frame_step = 1;
    run(1);
    CHECK_INT(draw_count, 2);
}

TEST(a_trail_without_way_or_room_ends)
{
    int i;

    setup();
    trail_create(&follow, 8);
    run(1);
    CHECK_INT(STRIP(&tasks[0])->num, 1);
    CHECK_INT(kills, 1);
    made = kills = 0;
    trailing(3);
    CHECK_INT(kills, 1);
    CHECK_INT(draw_count, 0);
    for (i = 0; i < 4; i++) {
        kills = made = blocks = 0;
        trail_create(&follow, 8);
        blocks_room = i;
        run(1);
        CHECK_INT(kills, 1);
        /* only the strip itself is left for its task to free */
        CHECK_INT(blocks, i > 0);
    }
    made = 0;
    room = 0;
    trail_create(&follow, 8);
    CHECK_INT(made, 0);
}

/* sparks, lights and ice */

TEST(a_spark_flies_its_count_with_a_trail)
{
    setup();
    player.pos.x = 10.0F;
    randoms[0] = UNIT / 4 * 3;
    charge_spark_create(&player, 6);
    CHECK_INT(made, 2);
    CHECK_NEAR(works[0].scl.x, 0.25F, 0.001F);
    CHECK_NEAR(works[0].scl.y, 0.25F, 0.001F);
    CHECK_NEAR(works[0].scl.z, 0.25F, 0.001F);
    CHECK_PTR(TRAIL(&works[1])->follow, &works[0].pos);
    CHECK_INT(TRAIL(&works[1])->count, 6);
    CHECK_INT(TRAIL(&works[1])->color.color, 0xffdedede);
    CHECK_FLOAT(works[1].pos.x, 10.0F);
    run(6);
    CHECK_NEAR(works[0].pos.x, 11.5F, 0.001F);
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_NEAR(works[0].pos.x, 11.5F, 0.001F);
    made = 0;
    room = 1;
    charge_spark_create(&player, 6);
    CHECK_INT(kills, 2);
    CHECK_PTR(killed, &tasks[0]);
    charge_spark_create(&player, 6);
    CHECK_INT(kills, 2);
}

TEST(a_light_starts_round_him_with_a_trail)
{
    Float flat;

    setup();
    shape.center.x = 100.0F;
    shape.center.y = 50.0F;
    player.ang.y = 0x1000;
    randoms_count = 3;
    randoms[0] = UNIT / 3; /* 30 off */
    randoms[1] = 0x4000; /* pitched 0x1800 - 0x800 */
    randoms[2] = UNIT / 4; /* along x */
    charge_create(&player, 20);
    CHECK_INT(made, 2);
    flat = 30.0F * njCos(0x1000);
    CHECK_NEAR(works[0].pos.x, 100.0F + flat, 0.01F);
    CHECK_NEAR(works[0].pos.y, 50.0F + (30.0F * njSin(0x1000)), 0.01F);
    CHECK_NEAR(works[0].pos.z, 0.0F, 0.01F);
    CHECK_INT((Uint16)works[0].ang.y, 0x7000);
    CHECK_INT(CHARGE(&works[0])->timer, 21);
    CHECK_INT(works[0].tick, 0);
    CHECK_PTR(TRAIL(&works[1])->follow, &works[0].pos);
    CHECK_INT(TRAIL(&works[1])->count, 20);
    CHECK_PTR(shape_given, &charge_shape);
    CHECK(tasks[0].draw == charge_draw);
    made = 0;
    record.upgrades = PLAYER_SONIC_CRYSTAL_RING;
    charge_create(&player, 20);
    CHECK_INT(works[0].tick, 1);
    CHECK_INT(works[1].tick, 1);
    made = 0;
    room = 1;
    shape_given = NULL;
    charge_create(&player, 20);
    CHECK_INT(kills, 1);
#ifdef SA_US
    CHECK_PTR(shape_given, NULL);
#else
    CHECK_PTR(shape_given, &charge_shape);
#endif
    charge_create(&player, 20);
    CHECK_INT(kills, 1);
}

TEST(a_light_turns_and_flies_to_him)
{
    struct task_work *work = effect(charge_step);
    int i;

    CHARGE(work)->timer = 32;
    shape.center.x = 10.0F;
    run(1);
    /* it may turn 0x700 a step, and faces z */
    CHECK_INT(work->ang.y, 0x700);
    CHECK_NEAR(work->pos.x, 3.0F * njSin(0x700), 0.001F);
    CHECK_NEAR(work->pos.z, 3.0F * njCos(0x700), 0.001F);
    CHECK_INT(stub_calls("collision_register"), 1);
    CHECK_PTR(seen->what, &charge_sprites[0]);
    CHECK_NEAR(seen->m[0], 31.0F / 32.0F, 0.001F);
    CHECK_INT(fogs, 0);
    CHECK_INT(destination, NJD_COLOR_BLENDING_INVSRCALPHA);
    work->pos.x = work->pos.y = work->pos.z = 0.0F;
    work->ang.y = 0;
    shape.center.x = 0.0F;
    shape.center.y = 2.0F;
    run(1);
    /* up is a negative pitch, 0x400 a step at most, and it flies no more
     * than is left */
    CHECK_INT(work->ang.x, -0x400);
    CHECK_NEAR(work->pos.y, 2.0F * njSin(0x400), 0.001F);
    CHECK_NEAR(work->pos.z, 2.0F * njCos(0x400), 0.001F);
    /* there, it only waits */
    work->pos = shape.center;
    i = draw_count;
    run(1);
    CHECK_INT(draw_count, i);
    CHECK_INT(kills, 0);
    run(29);
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
}

TEST(a_light_without_him_flies_to_where_he_was)
{
    struct task_work *work = effect(charge_step);

    CHARGE(work)->timer = 9;
    work->tick = 1;
    work->scl.z = 9.0F;
    player_work[0] = NULL;
    camera.ang.y = 0x4000;
    run(1);
    CHECK_NEAR(work->pos.z, 3.0F, 0.001F);
    CHECK_PTR(seen->what, &charge_sprites[1]);
    CHECK_NEAR(seen->m[2], -0.25F, 0.001F);
    frame_step = 1;
    run(1);
    CHECK_INT(draw_count, 1);
}

TEST(ice_holds_him_until_his_action_changes)
{
    int i;

    setup();
    record.anim.action = 7;
    shape.center.x = 5.0F;
    ice_create(0);
    CHECK(tasks[0].step == ice_start);
    run(1);
    CHECK_INT(draw_count, 0);
    run(1);
    CHECK_PTR(seen->what, &sonic_ice_object);
    CHECK_PTR(seen->texlist, &sonic_ice_texlist);
    saw_at(5.0F, 0.0F, 0.0F);
    CHECK_FLOAT(seen->m[0], 1.0F);
    record.anim.action = 8;
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(made, 17);
    for (i = 1; i < 17; i++) {
        CHECK(tasks[i].step == ice_piece_start);
        CHECK_FLOAT(works[i].pos.x, 5.0F);
        CHECK_NEAR(works[i].ang.y, 0x8000, 1);
        CHECK_NEAR(works[i].scl.y, 1.0F, 0.001F);
    }
    tasks[0].destructor(&tasks[0]);
    room = made = 0;
    ice_create(0);
    CHECK_INT(made, 0);
}

TEST(a_piece_of_ice_flies_out_tumbling_and_falls)
{
    struct task_work *work = effect(ice_piece_start);

    randoms[0] = UNIT / 4;
    work->scl.y = 0.5F;
    work->ang.y = 0x4000;
    run(1);
    CHECK_FLOAT(work->scl.x, 0.75F);
    CHECK_FLOAT(work->scl.z, 0.75F);
    CHECK_INT(work->ang.x, 0x4000);
    CHECK_INT(work->ang.z, 0x4000);
    run(1);
    CHECK_PTR(seen->what, &sonic_ice_piece_object);
    CHECK_NEAR(work->pos.x, 2.0F, 0.001F);
    CHECK_NEAR(work->pos.y, 0.5F, 0.001F);
    CHECK_NEAR(work->pos.z, 0.0F, 0.001F);
    CHECK_NEAR(work->scl.y, 0.4F, 0.001F);
    CHECK_INT(work->ang.x, 0x4100);
    run(80);
    CHECK_FLOAT(work->scl.y, -6.0F);
    leaving = TRUE;
    run(1);
    CHECK_INT(draw_count, 81);
}
