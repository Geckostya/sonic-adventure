/* modules/shooting/reticle.c: the tornado's reticle and its locks */
#include "check.h"

#include "shooting/reticle.c"

#include "src/object/objects.h"

#define ITEM(i) (&units[10 + (i)].task)
#define TARGETS 9

static Bool charged, event;
static struct {
    int frame;
    NJS_SPRITE sprite;
    Float pri;
    Uint32 attr;
} sprites[8];
static int count;
static struct collision_work marks[TARGETS];
static int own_ends;

Bool tornado_count_charge(void)
{
    return charged;
}

Bool shooting_event_playing(void)
{
    return event;
}

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sprite, &lock_sprite);
    CHECK(count < 8);
    sprites[count].frame = n;
    sprites[count].sprite = *sprite;
    sprites[count].pri = pri;
    sprites[count++].attr = attr;
}

/* a unit off the view's axis is a pixel off the screen's center */
void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    NJS_POINT3 point;

    njCalcPoint(m, p3, &point);
    p2->x = 320.0F + point.x;
    p2->y = 240.0F + point.y;
}

/* of a turn and a move */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    Float *f = (Float *)host_matrix(m);
    Float in[16];
    int i, j;

    memcpy(in, f, sizeof in);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            f[(i * 4) + j] = in[(j * 4) + i];
        }
        f[12 + i] = -((in[12] * in[i * 4]) + (in[13] * in[(i * 4) + 1]) +
                      (in[14] * in[(i * 4) + 2]));
    }
    return TRUE;
}

static void own_end(struct task *task)
{
    own_ends++;
}

static void own_step(struct task *task)
{
}

static void other_step(struct task *task)
{
}

/* the reticle at the screen's center, and the tornado at 0,0,0 */
static void begin(void)
{
    int i;

    port_view_aspect = 1.0F;
    world_begin();
    made = 1;
    place(&PLAYER(0)->pos, 0.0F, 0.0F, 0.0F);
    for (i = 0; i < TARGETS; i++) {
        unit_init(&units[10 + i]);
        ITEM(i)->extra = NULL;
        ITEM(i)->step = own_step;
        ITEM(i)->destructor = own_end;
        marks[i].owner = ITEM(i);
    }
    collision_item_count = collision_enemy_count = 0;
    WORK->mode = 0;
    reticle_step(SELF);
    count = 0;
    world_log[0] = 0;
}

static void add_item(int i, Float x, Float y, Float z)
{
    place(&ITEM(i)->work->pos, x, y, z);
    collision_items[collision_item_count++] = &marks[i];
}

static void add_enemy(int i, Float x, Float y, Float z)
{
    place(&ITEM(i)->work->pos, x, y, z);
    collision_enemies[collision_enemy_count++] = &marks[i];
}

TEST(it_starts_in_the_middle)
{
    begin();
    CHECK_VEC(WORK->pos, 320.0F, 240.0F, -1000.0F, 0.0F);
    CHECK_INT(WORK->mode, RETICLE_AIM);
    CHECK_PTR(SELF->child, &MADE(0)->task);
    CHECK_PTR(SELF->draw, reticle_set_sprite);
    SELF->destructor(SELF);
    SELF->step = reticle_step;
    reticle_step(SELF);
    CHECK_LOG("step children;");
    CHECK_PTR(reticle_target, SELF->child);
    WORK->mode = RETICLE_GONE;
    reticle_step(SELF);
    CHECK_LOG("destroy;");
}

TEST(an_event_holds_it)
{
    begin();
    event = TRUE;
    pad_records[0].x1 = 100;
    reticle_step(SELF);
    CHECK_FLOAT(WORK->pos.x, 320.0F);
    CHECK_INT(count, 0);
    CHECK_LOG("%s", "");
}

TEST(the_stick_moves_it_within_its_bounds)
{
    begin();
    pad_records[0].x1 = 127;
    pad_records[0].y1 = -100;
    reticle_step(SELF);
    CHECK_NEAR(WORK->pos.x, 320.0F + 9.7536F, 1e-3F);
    CHECK_NEAR(WORK->pos.y, 240.0F - 7.68F, 1e-3F);
    CHECK_INT(WORK->ang.z & 0xffff, (0x400 * 1) & 0xffff);
    pad_records[0].y1 = 0;
    WORK->pos.x = 559.0F;
    reticle_step(SELF);
    CHECK_FLOAT(WORK->pos.x, 560.0F);
    WORK->pos.x = 81.0F;
    pad_records[0].x1 = -127;
    reticle_step(SELF);
    CHECK_FLOAT(WORK->pos.x, 80.0F);
    WORK->pos.y = 399.0F;
    pad_records[0].y1 = 127;
    reticle_step(SELF);
    CHECK_FLOAT(WORK->pos.y, 400.0F);
    WORK->pos.y = 81.0F;
    pad_records[0].y1 = -127;
    reticle_step(SELF);
    CHECK_FLOAT(WORK->pos.y, 80.0F);
    /* a wider window has it go out further */
    port_view_aspect = 0.75F;
    WORK->pos.x = -1000.0F;
    reticle_step(SELF);
    CHECK_FLOAT(WORK->pos.x, 0.0F);
    WORK->pos.x = 1000.0F;
    reticle_step(SELF);
    CHECK_FLOAT(WORK->pos.x, 640.0F);
}

TEST(it_turns_until_every_lock_is_taken)
{
    int i;

    begin();
    lock_sprite.ang = 0;
    lock_sprite.sy = 0.1F;
    reticle_step(SELF);
    reticle_step(SELF);
    CHECK_INT(count, 2);
    CHECK_INT(sprites[1].frame, TEXANIM_RETICLE);
    CHECK_INT(sprites[1].sprite.ang, 0x400);
    CHECK_FLOAT(sprites[1].sprite.p.x, 320.0F);
    CHECK_FLOAT(sprites[1].sprite.p.y, 240.0F);
    CHECK_FLOAT(sprites[1].sprite.sy, 1.0F);
    CHECK_FLOAT(sprites[1].pri, -150.0F);
    for (i = 0; i < LOCKS; i++) {
        CHECK_INT(locks_full(), FALSE);
        lock_targets[i] = ITEM(i);
    }
    lock_sprite.sy = 0.1F;
    frame_step = 1;
    reticle_step(SELF);
    CHECK_INT(sprites[2].frame, TEXANIM_FULL);
    CHECK_INT(sprites[2].sprite.ang, 0x2000);
    CHECK_FLOAT(sprites[2].sprite.sy, 0.1F); /* set at a frame's first step */
    locks_clear();
    CHECK_INT(locks_full(), FALSE);
}

TEST(the_point_ahead_of_the_camera)
{
    struct task *point;

    begin();
    point = SELF->child;
    WORK->pos.x = 330.0F;
    WORK->pos.y = 220.0F;
    /* a camera at 5,6,7 that faces as the view does */
    njTranslate(NULL, -5.0F, -6.0F, -7.0F);
    point->step(point);
    CHECK_VEC(point->work->pos, 15.0F, -14.0F, 1007.0F, 1e-3F);
    /* and one turned about y */
    njUnitMatrix(NULL);
    njRotateY(NULL, 0x4000);
    point->step(point);
    CHECK_VEC(point->work->pos, -1000.0F, -20.0F, 10.0F, 1e-2F);
}

TEST(what_is_under_the_reticle)
{
    static const struct {
        NJS_POINT3 pos;
        Bool in;
    } places[] = {
        {{31.9F, 0.0F, 100.0F}, TRUE},   {{32.0F, 0.0F, 100.0F}, FALSE},
        {{0.0F, -31.9F, 100.0F}, TRUE},  {{0.0F, 32.0F, 100.0F}, FALSE},
        {{23.0F, 23.0F, 100.0F}, FALSE}, {{22.0F, 22.0F, 100.0F}, TRUE},
        {{0.0F, 0.0F, 0.0F}, TRUE},      {{0.0F, 0.0F, -0.1F}, FALSE},
        {{0.0F, 0.0F, 2999.9F}, TRUE},   {{0.0F, 0.0F, 3000.0F}, FALSE}};
    int i, enemy;

    for (i = 0; i < (int)(sizeof places / sizeof places[0]); i++) {
        for (enemy = 0; enemy < 2; enemy++) {
            begin();
            (enemy ? add_enemy : add_item)(0, places[i].pos.x, places[i].pos.y,
                                           places[i].pos.z);
            reticle_step(SELF);
            CHECK_PTR(reticle_target, places[i].in ? ITEM(0) : SELF->child);
            /* and not one that has a lock */
            ITEM(0)->extra = SELF;
            reticle_step(SELF);
            CHECK_PTR(reticle_target, SELF->child);
        }
    }
    CHECK_POPPED();
}

TEST(a_bullet_takes_the_nearest_of_the_first_six)
{
    begin();
    add_item(0, 0.0F, 0.0F, 900.0F);
    add_item(1, 0.0F, 0.0F, 700.0F);
    add_enemy(2, 0.0F, 0.0F, 800.0F);
    reticle_step(SELF);
    CHECK_PTR(reticle_target, ITEM(1));
    add_enemy(3, 0.0F, 0.0F, 600.0F);
    add_enemy(4, 0.0F, 0.0F, 500.0F);
    add_enemy(5, 0.0F, 0.0F, 400.0F);
    reticle_step(SELF);
    CHECK_PTR(reticle_target, ITEM(5));
    add_enemy(6, 0.0F, 0.0F, 300.0F);
    reticle_step(SELF);
    CHECK_PTR(reticle_target, ITEM(5));
    /* items fill the six before any enemy */
    add_item(7, 0.0F, 0.0F, 650.0F);
    reticle_step(SELF);
    CHECK_PTR(reticle_target, ITEM(4));
    begin();
    add_item(0, 0.0F, 0.0F, 900.0F);
    add_item(1, 0.0F, 0.0F, 900.0F);
    add_item(2, 0.0F, 0.0F, 900.0F);
    add_item(3, 0.0F, 0.0F, 900.0F);
    add_item(4, 0.0F, 0.0F, 900.0F);
    add_item(5, 0.0F, 0.0F, 800.0F);
    add_item(6, 0.0F, 0.0F, 100.0F);
    add_enemy(7, 0.0F, 0.0F, 100.0F);
    reticle_step(SELF);
    CHECK_PTR(reticle_target, ITEM(5));
}

TEST(a_charged_reticle_takes_a_lock_a_step)
{
    int i;

    begin();
    add_enemy(6, 0.0F, 0.0F, 100.0F);
    add_enemy(5, 0.0F, 0.0F, 5000.0F); /* out of reach */
    add_enemy(7, 0.0F, 0.0F, 4999.0F);
    for (i = 0; i < 5; i++) {
        add_item(i, 0.0F, 0.0F, 4000.0F);
    }
    reticle_step(SELF);
    CHECK_INT(made, 2);
    CHECK_LOG("step children;");
    charged = TRUE;
    for (i = 0; i < 6; i++) {
        reticle_step(SELF);
        CHECK_INT(made, 3 + i);
        CHECK_PTR(lock_targets[i], ITEM(i < 5 ? i : 6));
        CHECK_PTR(MADE(1 + i)->task.parent, lock_targets[i]);
        CHECK_LOG("sound %d;step children;", SE_LOCK);
        CHECK_INT(lock_holds(ITEM(i < 5 ? i : 6)), TRUE);
        CHECK_INT(lock_holds(ITEM(7)), FALSE);
        /* a free place holds null */
        CHECK_INT(lock_holds(NULL), i < 5);
        MADE(1 + i)->task.step(&MADE(1 + i)->task);
        CHECK_PTR(lock_targets[i]->extra, &MADE(1 + i)->task);
    }
    /* six at most */
    reticle_step(SELF);
    CHECK_INT(made, 8);
    CHECK_LOG("step children;");
}

TEST(a_lock_not_yet_begun_is_not_taken_twice)
{
    begin();
    charged = TRUE;
    add_item(0, 0.0F, 0.0F, 100.0F);
    lock_targets[2] = ITEM(0);
    reticle_step(SELF);
    CHECK_INT(made, 2);
    lock_targets[2] = NULL;
    no_tasks = TRUE;
    reticle_step(SELF);
    CHECK_PTR(lock_targets[0], NULL);
    no_tasks = FALSE;
    reticle_step(SELF);
    CHECK_PTR(lock_targets[0], ITEM(0));
}

/* a lock on target 0, which stands at 10,20,100 */
static struct task *lock_begin(void)
{
    struct task *lock;

    memset(&units[1], 0, 2 * sizeof units[1]);
    begin();
    charged = TRUE;
    add_item(0, 10.0F, 20.0F, 100.0F);
    reticle_step(SELF);
    charged = FALSE;
    lock = &MADE(1)->task;
    count = 0;
    lock->step(lock);
    CHECK_INT(count, 0);
    world_log[0] = 0;
    return lock;
}

TEST(a_marker_grows_and_follows)
{
    struct task *lock = lock_begin();
    Float height = 0.0F, growth = 0.5F;
    int i;

    CHECK_PTR(ITEM(0)->destructor, lock_target_destroy);
    for (i = 0; i < 100; i++) {
        ITEM(0)->work->pos.x = i;
        count = 0;
        lock->step(lock);
        height += growth * growth;
        growth *= 0.85F;
        CHECK_INT(count, 1);
        CHECK_INT(sprites[0].frame, TEXANIM_LOCK);
        CHECK_NEAR(sprites[0].sprite.sy, height, 1e-5F);
        CHECK_NEAR(sprites[0].sprite.p.x, 320.0F + i, 1e-3F);
        CHECK_NEAR(sprites[0].sprite.p.y, 260.0F, 1e-3F);
        CHECK_FLOAT(sprites[0].pri, 1000.0F);
    }
    /* it never stands full height */
    CHECK_NEAR(height, 0.9009F, 1e-4F);
    CHECK_INT(lock->work->mode, LOCK_GROW);
    frame_step = 1;
    lock->draw(lock);
    frame_step = 0;
    event = TRUE;
    lock->draw(lock);
    lock->step(lock);
    CHECK_INT(count, 1);
    event = FALSE;
    lock->draw(lock);
    CHECK_INT(count, 2);
    /* had it, it would hold there */
    LOCK_HEIGHT(lock->work) = 0.9F;
    LOCK_GROWTH(lock->work) = 0.5F;
    lock->step(lock);
    CHECK_INT(lock->work->mode, LOCK_HOLD);
    CHECK_FLOAT(LOCK_HEIGHT(lock->work), 1.0F);
    ITEM(0)->work->pos.x = 7.0F;
    lock->step(lock);
    CHECK_FLOAT(lock->work->pos.x, 7.0F);
    CHECK_FLOAT(sprites[3].sprite.sy, 1.0F);
    CHECK_POPPED();
}

TEST(a_lock_ends_after_ten_seconds)
{
    int hold, i;
    struct task *lock;

    for (hold = 0; hold < 2; hold++) {
        lock = lock_begin();
        if (hold) {
            lock->work->mode = LOCK_HOLD;
        }
        for (i = 0; i < 599; i++) {
            count = 0;
            lock->step(lock);
        }
        CHECK_INT(count, 1);
        lock->step(lock);
        CHECK_INT(count, 1);
        CHECK_INT(lock->work->mode, LOCK_GONE);
        CHECK_LOG("%s", "");
        lock->step(lock);
        CHECK_LOG("destroy;");
        locks_clear();
    }
}

TEST(a_lock_ends_with_its_target_s_step_or_behind)
{
    struct task *lock = lock_begin();

    ITEM(0)->step = other_step;
    lock->step(lock);
    CHECK_INT(lock->work->mode, LOCK_GONE);
    locks_clear();
    lock = lock_begin();
    ITEM(0)->work->pos.z = -1.0F;
    lock->step(lock); /* tested where the target was */
    CHECK_INT(lock->work->mode, LOCK_GROW);
    lock->step(lock);
    CHECK_INT(lock->work->mode, LOCK_GONE);
}

TEST(a_lock_gives_the_destructor_back)
{
    struct task *lock = lock_begin();

    lock_targets[3] = ITEM(4);
    lock->destructor(lock);
    CHECK_PTR(ITEM(0)->destructor, own_end);
    CHECK_PTR(ITEM(0)->extra, NULL);
    CHECK_PTR(lock->parent, NULL);
    CHECK_PTR(lock_targets[0], NULL);
    CHECK_PTR(lock_targets[3], ITEM(4));
}

TEST(a_target_s_end_takes_its_lock_along)
{
    struct task *lock = lock_begin();

    ITEM(0)->destructor(ITEM(0));
    CHECK_INT(own_ends, 1);
    CHECK_LOG("destroy;");
    CHECK_PTR(ITEM(0)->extra, NULL);
    ITEM(0)->destructor = NULL;
    lock->destructor(lock);
    CHECK_PTR(lock_targets[0], NULL);
    CHECK_PTR(ITEM(0)->destructor, NULL); /* let be: it's not hooked now */
}

TEST(a_lock_can_be_taken_off)
{
    lock_begin();
    lock_release(ITEM(1));
    CHECK_LOG("%s", "");
    lock_release(ITEM(0));
    CHECK_LOG("destroy;");
    CHECK_PTR(ITEM(0)->destructor, own_end);
    CHECK_PTR(ITEM(0)->extra, NULL);
    CHECK_INT(own_ends, 0);
}
