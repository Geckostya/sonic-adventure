/* src/collision/collision.c's records: a record's radius from its shapes,
 * its making with its own copy of the shapes and its freeing, its entry in
 * its kind's list each step with the reset of last step's marks and the
 * lists' limits, the notes of a touch with the hits a player's record keeps
 * and the hits a shape fixes, the hurts by attack and guard, the pushes by
 * group and firmness, the player a record hit, a shape's center as its task
 * stands, and the normal of a record's hit for each kind of shape */
#include "collision/collision.c"

#include "collision_fakes.h"

/* ---- the radius ------------------------------------------------------------ */

static Float radius_of(void)
{
    collision_set_radius(&records[0]);
    return records[0].radius;
}

TEST(a_records_radius_reaches_past_its_farthest_shape)
{
    collision_setup();
    shape_of(0, 0, SHAPE_SPHERE, 5.0F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 5.0F * 1.01F);
    /* a center's distance, and the shape's half diagonal */
    set_point(&shapes[0][0].center, 3.0F, 4.0F, 0.0F);
    shape_of(0, 0, SHAPE_CYLINDER, 1.0F, 2.0F, 2.0F);
    set_point(&shapes[0][0].center, 3.0F, 4.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 8.0F * 1.01F);
    shape_of(0, 0, SHAPE_RECTANGLE, 2.0F, 3.0F, 6.0F);
    set_point(&shapes[0][0].center, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 7.0F * 1.01F);
}

TEST(a_capsules_reach_is_its_radius_and_half_length)
{
    collision_setup();
    shape_of(0, 0, SHAPE_CAPSULE, 2.0F, 10.0F, 99.0F);
    set_point(&shapes[0][0].center, 0.0F, 3.0F, 4.0F);
    CHECK_FLOAT(radius_of(), 17.0F * 1.01F);
    /* a flag above the kind leaves it a capsule */
    shapes[0][0].flags |= SHAPE_OFF | SHAPE_IN_WORLD;
    CHECK_FLOAT(radius_of(), 17.0F * 1.01F);
}

TEST(the_farthest_of_the_shapes_wins)
{
    collision_setup();
    records[0].count = 3;
    shape_of(0, 0, SHAPE_SPHERE, 2.0F, 0.0F, 0.0F);
    shape_of(0, 1, SHAPE_SPHERE, 9.0F, 0.0F, 0.0F);
    shape_of(0, 2, SHAPE_SPHERE, 4.0F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 9.0F * 1.01F);
    shape_of(0, 1, SHAPE_SPHERE, 1.0F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 4.0F * 1.01F);
    /* only count shapes count */
    records[0].count = 1;
    shape_of(0, 1, SHAPE_SPHERE, 50.0F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 2.0F * 1.01F);
}

TEST(a_reach_under_a_tenth_takes_25)
{
    collision_setup();
    shape_of(0, 0, SHAPE_SPHERE, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 25.0F);
    shape_of(0, 0, SHAPE_SPHERE, 0.09F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 25.0F);
    shape_of(0, 0, SHAPE_SPHERE, 0.1F, 0.0F, 0.0F);
    CHECK_FLOAT(radius_of(), 0.1F * 1.01F);
    records[0].count = 0;
    CHECK_FLOAT(radius_of(), 25.0F);
}

/* ---- making and freeing a record ------------------------------------------ */

static struct collision_shape made[3];
static struct task maker;
static struct task_work maker_work;

static void maker_setup(void)
{
    collision_setup();
    memset(made, 0, sizeof made);
    memset(&maker, 0, sizeof maker);
    memset(&maker_work, 0, sizeof maker_work);
    maker.work = &maker_work;
    made[0].flags = SHAPE_SPHERE;
    made[0].radius = 3.0F;
    made[1].flags = SHAPE_CAPSULE;
    made[1].radius = 1.0F;
    made[1].size_y = 5.0F;
    made[2].flags = SHAPE_SPHERE;
    made[2].radius = 2.0F;
}

TEST(a_made_record_owns_a_copy_of_its_shapes)
{
    struct collision_work *collision;

    maker_setup();
    collision_init(&maker, made, COLLISION_OBJECT, 99, 3);
    {
        char expected[64];

        snprintf(expected, sizeof expected, "calloc:1*%d calloc:3*%d",
                 (int)sizeof(struct collision_work),
                 (int)sizeof(struct collision_shape));
        CHECK_STR(trace, expected);
    }
    collision = maker_work.collision;
    CHECK_PTR(collision, allocations[0]);
    CHECK_PTR(collision->shapes, allocations[1]);
    CHECK(collision->shapes != made);
    CHECK(memcmp(collision->shapes, made, sizeof made) == 0);
    CHECK_INT(collision->flags, COLLISION_OWN_SHAPES);
    CHECK_INT(collision->kind, COLLISION_OBJECT);
    CHECK_INT(collision->count, 3);
    CHECK_PTR(collision->owner, &maker);
    CHECK_FLOAT(collision->radius, 6.0F * 1.01F);
    CHECK_PTR(collision->hit, NULL);
    CHECK_INT(collision->own_shape, 0);
    /* the copy is its own */
    made[0].radius = 50.0F;
    CHECK_FLOAT(collision->shapes[0].radius, 3.0F);
    trace[0] = '\0';
    collision_free(&maker_work);
    CHECK_STR(trace, "free:1 free:0");
    CHECK_PTR(maker_work.collision, NULL);
}

TEST(items_enemies_and_rings_are_targets)
{
    int kind;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        maker_setup();
        collision_init(&maker, made, kind, 0, 1);
        if (kind == COLLISION_ITEM || kind == COLLISION_ENEMY ||
            kind == COLLISION_RING) {
            CHECK_INT(maker_work.collision->flags,
                      COLLISION_OWN_SHAPES | COLLISION_TARGET);
        } else {
            CHECK_INT(maker_work.collision->flags, COLLISION_OWN_SHAPES);
        }
        /* a player's and an attack's reach is 25 */
        if (kind == COLLISION_PLAYER || kind == COLLISION_ATTACK) {
            CHECK_FLOAT(maker_work.collision->radius, 25.0F);
        } else {
            CHECK_FLOAT(maker_work.collision->radius, 3.0F * 1.01F);
        }
        collision_free(&maker_work);
    }
}

TEST(a_record_whose_shapes_cant_be_copied_is_freed)
{
    struct collision_work earlier;

    maker_setup();
    maker_work.collision = &earlier;
    calloc_fails = 2;
    collision_init(&maker, made, COLLISION_ITEM, 0, 2);
    /* the game leaks it; this side frees it, and keeps the work's record */
    {
        char expected[64];

        snprintf(expected, sizeof expected, "calloc:1*%d calloc:2*%d=null free:0",
                 (int)sizeof(struct collision_work),
                 (int)sizeof(struct collision_shape));
        CHECK_STR(trace, expected);
    }
    CHECK_PTR(maker_work.collision, &earlier);
}

TEST(freeing_a_record_frees_only_shapes_it_owns)
{
    maker_setup();
    collision_init(&maker, made, COLLISION_OBJECT, 0, 1);
    maker_work.collision->flags &= ~COLLISION_OWN_SHAPES;
    trace[0] = '\0';
    collision_free(&maker_work);
    CHECK_STR(trace, "free:0");
    free(allocations[1]);
    maker_setup();
    collision_init(&maker, made, COLLISION_OBJECT, 0, 1);
    free(maker_work.collision->shapes);
    allocations[1] = NULL;
    maker_work.collision->shapes = NULL;
    trace[0] = '\0';
    collision_free(&maker_work);
    CHECK_STR(trace, "free:0");
    /* none to free */
    trace[0] = '\0';
    collision_free(&maker_work);
    CHECK_STR(trace, "");
}

/* ---- the lists -------------------------------------------------------------- */

static Uint16 *count_of(int kind)
{
    static Uint16 *const counts[] = {
        &collision_player_count, &collision_attack_count,
        &collision_item_count,   &collision_enemy_count,
        &collision_object_count, &collision_mutual_object_count,
        &collision_pickup_count, &collision_ring_count,
        &collision_wall_count};

    return counts[kind];
}

static struct collision_work **list_of(int kind)
{
    static struct collision_work **const lists[] = {
        collision_players,       collision_attacks,  collision_items,
        collision_enemies,       collision_objects,  collision_mutual_objects,
        collision_pickups,       collision_rings,    collision_walls};

    return lists[kind];
}

static int room_of(int kind)
{
    static const int rooms[] = {8, 128, 128, 256, 512, 128, 256, 256, 256};

    return rooms[kind];
}

TEST(each_kind_enters_its_own_list)
{
    int kind;
    int other;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        collision_setup();
        record(0, kind, 1);
        record(1, kind, 1);
        collision_register(&works[0]);
        collision_register(&works[1]);
        for (other = COLLISION_PLAYER; other <= COLLISION_WALL; other++) {
            CHECK_INT(*count_of(other), other == kind ? 2 : 0);
        }
        CHECK_PTR(list_of(kind)[0], &records[0]);
        CHECK_PTR(list_of(kind)[1], &records[1]);
    }
}

TEST(a_full_list_takes_no_more)
{
    int kind;
    int i;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        collision_setup();
        record(0, kind, 1);
        record(1, kind, 1);
        for (i = 0; i < room_of(kind) - 1; i++) {
            collision_register(&works[0]);
        }
        CHECK_INT(*count_of(kind), room_of(kind) - 1);
        collision_register(&works[1]);
        CHECK_INT(*count_of(kind), room_of(kind));
        CHECK_PTR(list_of(kind)[room_of(kind) - 1], &records[1]);
        /* the last is reset all the same */
        records[2] = records[1];
        record(2, kind, 1);
        records[2].flags = COLLISION_HIT;
        collision_register(&works[2]);
        CHECK_INT(*count_of(kind), room_of(kind));
        CHECK_INT(records[2].flags, 0);
    }
}

TEST(a_kind_past_the_last_is_reset_and_left_out)
{
    int kind;

    collision_setup();
    record(0, COLLISION_WALL + 1, 1);
    records[0].flags = COLLISION_HIT;
    collision_register(&works[0]);
    CHECK_INT(records[0].flags, 0);
    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        CHECK_INT(*count_of(kind), 0);
    }
}

TEST(clearing_the_lists_zeroes_every_count)
{
    int kind;

    collision_setup();
    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        *count_of(kind) = (Uint16)(kind + 1);
    }
    dat_8c1b010c = 3;
    dat_8c1b010d = 4;
    collision_clear_lists();
    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        CHECK_INT(*count_of(kind), 0);
    }
    CHECK_INT(dat_8c1b010c, 0);
    CHECK_INT(dat_8c1b010d, 0);
}

static struct collision_work other_record;

TEST(registering_clears_last_steps_marks)
{
    struct collision_work *collision;

    collision_setup();
    collision = record(0, COLLISION_ENEMY, 2);
    collision->flags = 0xffff;
    collision->own_shape = 1;
    collision->hit_shape = 0;
    collision->hit = &other_record;
    shapes[0][0].flags = 0xffffffff;
    shapes[0][0].levels = 0xff;
    shapes[0][0].hit = &other_record;
    shapes[0][0].hit_shape = 1;
    shapes[0][1].flags = SHAPE_DRAWN | SHAPE_CAPSULE;
    shapes[0][1].levels = SHAPE_HURT | ATTACK(2);
    shapes[0][1].hit = &other_record;
    shapes[0][2].hit = &other_record; /* past its count */
    works[0].flags = (Sint16)0xffff;
    collision_register(&works[0]);
    CHECK_INT(collision->flags,
              0xffff & ~(0x8000 | COLLISION_HIT | COLLISION_HIT_TOP |
                         COLLISION_HIT_SIDE | COLLISION_HIT_BOTTOM |
                         COLLISION_HIT_END | COLLISION_PUSHED |
                         COLLISION_HIT_KEPT));
    CHECK_INT(collision->own_shape, -1);
    CHECK_INT(collision->hit_shape, -1);
    CHECK_PTR(collision->hit, NULL);
    CHECK_INT(shapes[0][0].flags, 0xffffffff & ~SHAPE_DRAWN);
    CHECK_INT(shapes[0][0].levels, 0xff & ~SHAPE_HURT);
    CHECK_PTR(shapes[0][0].hit, NULL);
    CHECK_INT(shapes[0][0].hit_shape, -1);
    CHECK_INT(shapes[0][1].flags, SHAPE_CAPSULE);
    CHECK_INT(shapes[0][1].levels, ATTACK(2));
    CHECK_PTR(shapes[0][1].hit, NULL);
    CHECK_PTR(shapes[0][2].hit, &other_record);
    CHECK_INT((Uint16)works[0].flags,
              0xffff & ~(COLLISION_DAMAGED | COLLISION_TOUCHED));
}

TEST(nothing_registers_in_the_editor_or_without_a_record)
{
    collision_setup();
    record(0, COLLISION_ENEMY, 1);
    records[0].flags = COLLISION_HIT;
    edit_mode = 1;
    collision_register(&works[0]);
    CHECK_INT(collision_enemy_count, 0);
    CHECK_INT(records[0].flags, COLLISION_HIT);
    edit_mode = 0;
    works[0].collision = NULL;
    collision_register(&works[0]);
    CHECK_INT(collision_enemy_count, 0);
    /* nor in the split frame's second picture */
    works[0].collision = &records[0];
    frame_redrawing = 1;
    collision_register(&works[0]);
    CHECK_INT(collision_enemy_count, 0);
    frame_redrawing = 0;
    collision_register(&works[0]);
    CHECK_INT(collision_enemy_count, 1);
}

TEST(a_killed_task_registers_only_in_the_japanese_release)
{
    collision_setup();
    record(0, COLLISION_ENEMY, 1);
    tasks[0].step = task_destroy;
    records[0].flags = COLLISION_HIT;
    collision_register(&works[0]);
#ifdef SA_US
    CHECK_INT(collision_enemy_count, 0);
    CHECK_INT(records[0].flags, COLLISION_HIT);
#else
    CHECK_INT(collision_enemy_count, 1);
    CHECK_INT(records[0].flags, 0);
#endif
}

/* ---- a touch's notes ---------------------------------------------------------- */

static void touch_setup(int kind, int other_kind)
{
    collision_setup();
    record(0, kind, 3);
    record(1, other_kind, 3);
    records[0].current = 2;
    records[1].current = 1;
}

TEST(a_touch_notes_both_records_and_both_shapes)
{
    touch_setup(COLLISION_ENEMY, COLLISION_OBJECT);
    works[0].flags = 0x100;
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_PTR(records[0].hit, &records[1]);
    CHECK_INT(records[0].hit_shape, 1);
    CHECK_INT(records[0].own_shape, 2);
    CHECK_PTR(shapes[0][2].hit, &records[1]);
    CHECK_INT(shapes[0][2].hit_shape, 1);
    CHECK_PTR(records[1].hit, &records[0]);
    CHECK_INT(records[1].hit_shape, 2);
    CHECK_INT(records[1].own_shape, 1);
    CHECK_PTR(shapes[1][1].hit, &records[0]);
    CHECK_INT(shapes[1][1].hit_shape, 2);
    CHECK_PTR(shapes[0][0].hit, NULL);
    CHECK_PTR(shapes[1][0].hit, NULL);
    CHECK_INT(records[0].flags, COLLISION_HIT);
    CHECK_INT(records[1].flags, COLLISION_HIT);
    CHECK_INT(works[0].flags, 0x100 | COLLISION_TOUCHING);
    CHECK_INT(works[1].flags, COLLISION_TOUCHING);
}

TEST(a_player_hit_is_kept_against_other_kinds)
{
    int kind;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        int kept_shape, kept_shape_of_shape;

        touch_setup(COLLISION_ENEMY, kind);
        record(2, COLLISION_PLAYER, 1);
        records[0].hit = &records[2];
        shapes[0][2].hit = &records[2];
        kept_shape = records[0].hit_shape;
        kept_shape_of_shape = shapes[0][2].hit_shape;
        collision_hit(&works[0], &records[0], &works[1], &records[1]);
        if (kind == COLLISION_PLAYER || kind == COLLISION_ATTACK) {
            CHECK_PTR(records[0].hit, &records[1]);
            CHECK_PTR(shapes[0][2].hit, &records[1]);
            /* the shapes' indexes are the later touch's */
            CHECK_INT(records[0].hit_shape, 1);
            CHECK_INT(shapes[0][2].hit_shape, 1);
        } else {
            CHECK_PTR(records[0].hit, &records[2]);
            CHECK_PTR(shapes[0][2].hit, &records[2]);
            /* the later touch's index 1 lies past the kept record's one
             * shape: the repair keeps the index each had */
            CHECK_INT(records[0].hit_shape, kept_shape);
            CHECK_INT(shapes[0][2].hit_shape, kept_shape_of_shape);
        }
        CHECK_INT(records[0].own_shape, 2);
    }
    /* an attack's too, and another kind's not */
    touch_setup(COLLISION_ENEMY, COLLISION_RING);
    record(2, COLLISION_ATTACK, 1);
    records[1].hit = &records[2];
    shapes[1][1].hit = &records[2];
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_PTR(records[1].hit, &records[2]);
    CHECK_PTR(shapes[1][1].hit, &records[2]);
    touch_setup(COLLISION_ENEMY, COLLISION_RING);
    record(2, COLLISION_ITEM, 1);
    records[1].hit = &records[2];
    shapes[1][1].hit = &records[2];
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_PTR(records[1].hit, &records[0]);
    CHECK_PTR(shapes[1][1].hit, &records[0]);
}

TEST(a_kept_hit_takes_no_later_touch)
{
    touch_setup(COLLISION_ENEMY, COLLISION_OBJECT);
    records[0].flags = COLLISION_HIT_KEPT;
    records[0].hit = &other_record;
    records[0].hit_shape = 0;
    records[0].own_shape = 0;
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_PTR(records[0].hit, &other_record);
    CHECK_INT(records[0].hit_shape, 0);
    CHECK_INT(records[0].own_shape, 0);
    CHECK_PTR(shapes[0][2].hit, NULL);
    CHECK_INT(records[0].flags, COLLISION_HIT_KEPT | COLLISION_HIT);
    CHECK_PTR(records[1].hit, &records[0]);
    CHECK(works[0].flags & COLLISION_TOUCHING);
    touch_setup(COLLISION_ENEMY, COLLISION_OBJECT);
    records[1].flags = COLLISION_HIT_KEPT;
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_PTR(records[1].hit, NULL);
    CHECK_INT(records[1].hit_shape, -1);
    CHECK_PTR(shapes[1][1].hit, NULL);
    CHECK_INT(records[1].flags, COLLISION_HIT_KEPT | COLLISION_HIT);
    CHECK_PTR(records[0].hit, &records[1]);
}

TEST(a_shape_that_keeps_hits_keeps_the_others)
{
    touch_setup(COLLISION_ENEMY, COLLISION_OBJECT);
    shapes[1][1].flags = SHAPE_KEEPS_HIT;
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_KEPT);
    CHECK_INT(records[1].flags, COLLISION_HIT);
    touch_setup(COLLISION_ENEMY, COLLISION_OBJECT);
    shapes[0][2].flags = SHAPE_KEEPS_HIT;
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_INT(records[0].flags, COLLISION_HIT);
    CHECK_INT(records[1].flags, COLLISION_HIT | COLLISION_HIT_KEPT);
    /* already kept, the shape keeps nothing more */
    touch_setup(COLLISION_ENEMY, COLLISION_OBJECT);
    shapes[1][1].flags = SHAPE_KEEPS_HIT;
    records[0].flags = COLLISION_HIT_KEPT;
    collision_hit(&works[0], &records[0], &works[1], &records[1]);
    CHECK_INT(records[0].flags, COLLISION_HIT | COLLISION_HIT_KEPT);
}

/* ---- hurts -------------------------------------------------------------------- */

/* record 0's current shape, with levels, against record 1's, of kind */
static void hurt_setup(Uint8 levels, int kind, Uint8 other_levels,
                       Uint32 other_flags)
{
    touch_setup(COLLISION_ATTACK, kind);
    shapes[0][2].levels = levels;
    shapes[1][1].levels = other_levels;
    shapes[1][1].flags = other_flags;
}

static Bool hurts(Uint8 levels, int kind, Uint8 other_levels,
                  Uint32 other_flags)
{
    hurt_setup(levels, kind, other_levels, other_flags);
    collision_hurt(&records[0], &records[1]);
    CHECK_INT(!!(works[1].flags & COLLISION_DAMAGED),
              !!(shapes[1][1].levels & SHAPE_HURT));
    CHECK_INT(works[0].flags, 0);
    return (shapes[1][1].levels & SHAPE_HURT) != 0;
}

TEST(an_attack_hurts_past_the_guard)
{
    CHECK(hurts(ATTACK(1) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, GUARD(0),
                SHAPE_HURTABLE));
    CHECK(!hurts(ATTACK(1) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, GUARD(1),
                 SHAPE_HURTABLE));
    CHECK(hurts(ATTACK(3) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, GUARD(2),
                SHAPE_HURTABLE));
    CHECK(!hurts(ATTACK(2) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, GUARD(3),
                 SHAPE_HURTABLE));
    CHECK(!hurts(ATTACK(0) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, GUARD(0),
                 SHAPE_HURTABLE));
    /* the other's attack is no guard */
    CHECK(hurts(ATTACK(1) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, ATTACK(3),
                SHAPE_HURTABLE));
    /* the shape must be hurtable */
    CHECK(!hurts(ATTACK(3) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, GUARD(0),
                 0));
    CHECK(hurts(ATTACK(3) | SHAPE_HURTS_ENEMIES, COLLISION_ENEMY, GUARD(0),
                SHAPE_HURTABLE | SHAPE_CAPSULE | SHAPE_OFF));
}

TEST(an_attack_hurts_the_kinds_its_flags_name)
{
    static const struct {
        int kind;
        Uint8 flag;
    } kinds[] = {{COLLISION_PLAYER, SHAPE_HURTS_PLAYERS},
                 {COLLISION_ITEM, SHAPE_HURTS_ENEMIES},
                 {COLLISION_ENEMY, SHAPE_HURTS_ENEMIES},
                 {COLLISION_OBJECT, SHAPE_HURTS_OBJECTS},
                 {COLLISION_OBJECT_MUTUAL, SHAPE_HURTS_OBJECTS}};
    int i;

    for (i = 0; i < 5; i++) {
        CHECK(hurts(ATTACK(1) | kinds[i].flag, kinds[i].kind, 0,
                    SHAPE_HURTABLE));
        CHECK(!hurts(ATTACK(1) | (SHAPE_HURTS_PLAYERS | SHAPE_HURTS_ENEMIES |
                                  SHAPE_HURTS_OBJECTS) &
                                     ~kinds[i].flag,
                     kinds[i].kind, 0, SHAPE_HURTABLE));
    }
    /* attacks, pickups, rings and walls take no hurt */
    CHECK(!hurts(0xff & ~SHAPE_HURT, COLLISION_ATTACK, 0, SHAPE_HURTABLE));
    CHECK(!hurts(0xff & ~SHAPE_HURT, COLLISION_PICKUP, 0, SHAPE_HURTABLE));
    CHECK(!hurts(0xff & ~SHAPE_HURT, COLLISION_RING, 0, SHAPE_HURTABLE));
    CHECK(!hurts(0xff & ~SHAPE_HURT, COLLISION_WALL, 0, SHAPE_HURTABLE));
}

TEST(each_shape_hurts_the_other)
{
    static const struct {
        int kind;
        Uint8 flag;
    } kinds[] = {{COLLISION_PLAYER, SHAPE_HURTS_PLAYERS},
                 {COLLISION_ITEM, SHAPE_HURTS_ENEMIES},
                 {COLLISION_ENEMY, SHAPE_HURTS_ENEMIES},
                 {COLLISION_OBJECT, SHAPE_HURTS_OBJECTS},
                 {COLLISION_OBJECT_MUTUAL, SHAPE_HURTS_OBJECTS},
                 {COLLISION_PICKUP, 0xe0}};
    int i;

    for (i = 0; i < 6; i++) {
        touch_setup(kinds[i].kind, COLLISION_ENEMY);
        shapes[0][2].flags = SHAPE_HURTABLE;
        shapes[0][2].levels = GUARD(1);
        shapes[1][1].levels = ATTACK(2) | kinds[i].flag;
        collision_hurt(&records[0], &records[1]);
        CHECK_INT(!!(shapes[0][2].levels & SHAPE_HURT),
                  kinds[i].kind != COLLISION_PICKUP);
        CHECK_INT(!!(works[0].flags & COLLISION_DAMAGED),
                  kinds[i].kind != COLLISION_PICKUP);
        CHECK_INT(shapes[1][1].levels & SHAPE_HURT, 0);
        CHECK_INT(works[1].flags, 0);
        /* past the guard only */
        touch_setup(kinds[i].kind, COLLISION_ENEMY);
        shapes[0][2].flags = SHAPE_HURTABLE;
        shapes[0][2].levels = GUARD(2);
        shapes[1][1].levels = ATTACK(2) | kinds[i].flag;
        collision_hurt(&records[0], &records[1]);
        CHECK_INT(shapes[0][2].levels & SHAPE_HURT, 0);
        /* and only hurtable */
        touch_setup(kinds[i].kind, COLLISION_ENEMY);
        shapes[0][2].levels = GUARD(0);
        shapes[1][1].levels = ATTACK(3) | 0xe0;
        collision_hurt(&records[0], &records[1]);
        CHECK_INT(shapes[0][2].levels & SHAPE_HURT, 0);
    }
}

TEST(a_hurt_clears_last_touchs_hurt_first)
{
    hurt_setup(SHAPE_HURT | ATTACK(1), COLLISION_ENEMY, SHAPE_HURT | GUARD(3),
               SHAPE_HURTABLE);
    collision_hurt(&records[0], &records[1]);
    CHECK_INT(shapes[0][2].levels, ATTACK(1));
    CHECK_INT(shapes[1][1].levels, GUARD(3));
    /* both hurt at once */
    touch_setup(COLLISION_PLAYER, COLLISION_ENEMY);
    shapes[0][2].flags = SHAPE_HURTABLE;
    shapes[0][2].levels = ATTACK(2) | GUARD(1) | SHAPE_HURTS_ENEMIES;
    shapes[1][1].flags = SHAPE_HURTABLE;
    shapes[1][1].levels = ATTACK(2) | GUARD(1) | SHAPE_HURTS_PLAYERS;
    collision_hurt(&records[0], &records[1]);
    CHECK(shapes[0][2].levels & SHAPE_HURT);
    CHECK(shapes[1][1].levels & SHAPE_HURT);
    CHECK_INT(works[0].flags, COLLISION_DAMAGED);
    CHECK_INT(works[1].flags, COLLISION_DAMAGED);
}

/* ---- pushes ------------------------------------------------------------------- */

static int pushes(int kind, Uint8 push, int pusher_kind, Uint8 pusher_push)
{
    collision_setup();
    record(0, kind, 1);
    record(1, pusher_kind, 1);
    shapes[0][0].push = push;
    shapes[1][0].push = pusher_push;
    return try_mark_pushed(&records[0], &shapes[0][0], &records[1],
                           &shapes[1][0]);
}

static int group_of(int kind)
{
    switch (kind) {
    case COLLISION_PLAYER:
        return PUSH_PLAYERS;
    case COLLISION_ITEM:
    case COLLISION_ENEMY:
        return PUSH_ENEMIES;
    case COLLISION_OBJECT:
    case COLLISION_OBJECT_MUTUAL:
        return PUSH_OBJECTS;
    case COLLISION_PICKUP:
    case COLLISION_RING:
        return PUSH_OTHERS;
    default:
        return 0;
    }
}

TEST(a_shape_pushes_the_groups_its_push_names)
{
    int kind;
    int pusher;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_WALL; kind++) {
        for (pusher = COLLISION_PLAYER; pusher <= COLLISION_WALL; pusher++) {
            int expected = group_of(kind) != 0 &&
                           !(kind == COLLISION_PLAYER &&
                             pusher == COLLISION_PLAYER);

            CHECK_INT(pushes(kind, 0, pusher, PUSH_ALL), expected);
            CHECK_INT(records[0].flags, expected ? COLLISION_PUSHED : 0);
            CHECK_INT(records[1].flags, 0);
            CHECK_INT(pushes(kind, 0, pusher, PUSH_ALL & ~group_of(kind)), 0);
            CHECK_INT(records[0].flags, 0);
            if (group_of(kind)) {
                CHECK_INT(pushes(kind, 0, pusher, group_of(kind)), expected);
            }
        }
    }
}

TEST(a_firm_shape_resists_its_groups)
{
    int kind;
    int pusher;

    for (pusher = COLLISION_PLAYER; pusher <= COLLISION_WALL; pusher++) {
        for (kind = COLLISION_ITEM; kind <= COLLISION_RING; kind++) {
            int expected = group_of(pusher) == 0;

            CHECK_INT(pushes(kind, PUSH_FIRM(PUSH_ALL), pusher, PUSH_ALL),
                      expected);
            CHECK_INT(records[0].flags, expected ? COLLISION_PUSHED : 0);
            if (group_of(pusher)) {
                CHECK_INT(pushes(kind, PUSH_FIRM(group_of(pusher)), pusher,
                                 PUSH_ALL),
                          0);
                CHECK_INT(pushes(kind,
                                 PUSH_FIRM(PUSH_ALL & ~group_of(pusher)),
                                 pusher, PUSH_ALL),
                          1);
            }
        }
    }
    /* firmness is no push, and a push no firmness */
    CHECK_INT(pushes(COLLISION_ENEMY, PUSH_ALL, COLLISION_OBJECT, PUSH_ALL), 1);
    CHECK_INT(pushes(COLLISION_ENEMY, 0, COLLISION_OBJECT, PUSH_FIRM(PUSH_ALL)),
              0);
}

/* ---- the player hit ------------------------------------------------------------ */

TEST(the_player_a_record_hit)
{
    collision_setup();
    record(0, COLLISION_ENEMY, 1);
    record(1, COLLISION_PLAYER, 1);
    record(2, COLLISION_PLAYER, 1);
    player_work[0] = &works[1];
    player_work[1] = &works[2];
    CHECK_INT(collision_get_hit_player(&works[0]), -1);
    records[0].hit = &records[1];
    CHECK_INT(collision_get_hit_player(&works[0]), 0);
    records[0].hit = &records[2];
    CHECK_INT(collision_get_hit_player(&works[0]), 1);
    records[0].hit = &records[3];
    CHECK_INT(collision_get_hit_player(&works[0]), -1);
    /* by the task, not the kind */
    player_work[0] = &works[3];
    CHECK_INT(collision_get_hit_player(&works[0]), 0);
    player_work[0] = NULL;
    player_work[1] = NULL;
    records[0].hit = &records[1];
    CHECK_INT(collision_get_hit_player(&works[0]), -1);
    works[0].collision = NULL;
    CHECK_INT(collision_get_hit_player(&works[0]), -1);
}

/* ---- centers -------------------------------------------------------------------- */

typedef void center_of(struct task_work *, struct collision_shape *,
                       NJS_POINT3 *);

static NJS_POINT3 center(center_of *find, Uint32 flags, Angle x, Angle y)
{
    NJS_POINT3 out = {99.0F, 99.0F, 99.0F};

    collision_setup();
    place(0, 10.0F, 20.0F, 30.0F);
    works[0].ang.x = x;
    works[0].ang.y = y;
    shape_of(0, 0, flags, 1.0F, 0.0F, 0.0F);
    set_point(&shapes[0][0].center, 1.0F, 0.0F, 0.0F);
    find(&works[0], &shapes[0][0], &out);
    return out;
}

static void check_centers(center_of *find)
{
    NJS_POINT3 found;

    /* in the world, as it is */
    found = center(find, SHAPE_IN_WORLD, 0x4000, 0x4000);
    CHECK_POINT(found, 1.0F, 0.0F, 0.0F);
    found = center(find, SHAPE_IN_WORLD | SHAPE_UNTURNED, 0x4000, 0x4000);
    CHECK_POINT(found, 1.0F, 0.0F, 0.0F);
    /* unturned, offset */
    found = center(find, SHAPE_UNTURNED, 0x4000, 0x4000);
    CHECK_POINT(found, 11.0F, 20.0F, 30.0F);
    /* turned about y, then x: x goes to -z, then -z to y */
    found = center(find, 0, 0x4000, 0x4000);
    CHECK_POINT(found, 10.0F, 21.0F, 30.0F);
    /* turned about x first, which leaves x, then y */
    found = center(find, SHAPE_TURN_YZX, 0x4000, 0x4000);
    CHECK_POINT(found, 10.0F, 20.0F, 29.0F);
    found = center(find, 0, 0, 0);
    CHECK_POINT(found, 11.0F, 20.0F, 30.0F);
}

TEST(a_shapes_center_as_its_task_stands)
{
    check_centers(collision_get_shape_center);
    check_centers(shape_get_center);
}

TEST(a_shapes_center_turns_about_z_too)
{
    NJS_POINT3 found;

    collision_setup();
    place(0, 0.0F, 0.0F, 0.0F);
    works[0].ang.z = 0x4000;
    shape_of(0, 0, 0, 1.0F, 0.0F, 0.0F);
    set_point(&shapes[0][0].center, 1.0F, 0.0F, 0.0F);
    collision_get_shape_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 1.0F, 0.0F);
    shape_get_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 1.0F, 0.0F);
    shape_get_box_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 1.0F, 0.0F);
    shapes[0][0].flags = SHAPE_TURN_YZX;
    collision_get_shape_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 1.0F, 0.0F);
    shape_get_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 1.0F, 0.0F);
    shape_get_box_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 1.0F, 0.0F);
    /* z after y in z-x-y order: about y first, then z */
    works[0].ang.y = 0x4000;
    shapes[0][0].flags = 0;
    collision_get_shape_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 0.0F, -1.0F);
    /* in y-z-x order, about z first: x to y, which y keeps */
    shapes[0][0].flags = SHAPE_TURN_YZX;
    shape_get_box_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 1.0F, 0.0F);
    set_point(&shapes[0][0].center, 0.0F, 1.0F, 0.0F);
    shape_get_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 0.0F, 0.0F, 1.0F);
    shapes[0][0].flags = 0;
    shape_get_box_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, -1.0F, 0.0F, 0.0F);
}

TEST(a_box_center_as_its_task_stands)
{
    check_centers(shape_get_box_center);
}

TEST(a_standing_center_is_half_its_height_above_its_task)
{
    NJS_POINT3 found;

    collision_setup();
    place(0, 1.0F, 2.0F, 3.0F);
    works[0].ang.x = 0x4000;
    shape_of(0, 0, SHAPE_IN_WORLD, 1.0F, 5.0F, 7.0F);
    set_point(&shapes[0][0].center, 50.0F, 60.0F, 70.0F);
    shape_get_standing_center(&works[0], &shapes[0][0], &found);
    CHECK_POINT(found, 1.0F, 7.0F, 3.0F);
}

/* ---- the normal of a hit ----------------------------------------------------------- */

/* record 0 at pos with a sphere at its center, its hit record 1's shape 0
 * of kind at 10, 0, 20 */
static void normal_setup(Uint32 kind, Float x, Float y, Float z)
{
    collision_setup();
    record(0, COLLISION_PLAYER, 1);
    record(1, COLLISION_OBJECT, 2);
    place(0, x, y, z);
    place(1, 10.0F, 0.0F, 20.0F);
    shape_of(0, 0, SHAPE_SPHERE, 2.0F, 0.0F, 0.0F);
    shape_of(1, 0, kind, 4.0F, 3.0F, 6.0F);
    records[0].hit = &records[1];
    records[0].hit_shape = 0;
}

static NJS_VECTOR normal;

static int normal_of(void)
{
    set_point(&normal, 7.0F, 7.0F, 7.0F);
    return collision_get_hit_normal(&works[0], &normal);
}

TEST(a_spheres_normal_points_between_the_centers)
{
    normal_setup(SHAPE_SPHERE, 13.0F, 4.0F, 20.0F);
    CHECK_INT(normal_of(), 1);
#ifdef SA_US
    CHECK_POINT(normal, 0.6F, 0.8F, 0.0F);
#else
    CHECK_POINT(normal, -0.6F, -0.8F, 0.0F);
#endif
    normal_setup(SHAPE_SPHERE, 10.0F, 0.0F, 20.0F);
    CHECK_INT(normal_of(), 1);
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
    /* the hit shape's own center counts */
    normal_setup(SHAPE_SPHERE, 10.0F, 0.0F, 25.0F);
    set_point(&shapes[1][0].center, 0.0F, 0.0F, 10.0F);
    CHECK_INT(normal_of(), 1);
#ifdef SA_US
    CHECK_POINT(normal, 0.0F, 0.0F, -1.0F);
#else
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
#endif
}

TEST(an_upright_shapes_normal_lies_across_x_and_z)
{
    static const Uint32 kinds[] = {SHAPE_CYLINDER, SHAPE_CYLINDER2,
                                   SHAPE_CAPSULE, SHAPE_RECTANGLE2};
    int i;

    for (i = 0; i < 4; i++) {
        normal_setup(kinds[i], 13.0F, 50.0F, 24.0F);
        CHECK_INT(normal_of(), 1);
        CHECK_POINT(normal, 0.6F, 0.0F, 0.8F);
        normal_setup(kinds[i], 10.0F, 50.0F, 20.0F);
        CHECK_INT(normal_of(), 1);
        CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
        /* the first shape's center, and the hit's, turned with their tasks */
        normal_setup(kinds[i], 10.0F, 0.0F, 30.0F);
        set_point(&shapes[0][0].center, 1.0F, 0.0F, 0.0F);
        works[0].ang.y = 0x4000;
        set_point(&shapes[1][0].center, 0.0F, 0.0F, 1.0F);
        works[1].ang.y = 0x4000;
        CHECK_INT(normal_of(), 1);
        {
            Float x = 10.0F - 11.0F;
            Float z = 29.0F - 20.0F;
            Float length = sqrtf((x * x) + (z * z));

            CHECK_POINT(normal, x / length, 0.0F, z / length);
        }
    }
}

TEST(a_rectangles_normal_is_its_nearest_faces)
{
    /* 4 wide and 6 deep, grown by the sphere's 2: the corners' diagonals
     * split the faces */
    normal_setup(SHAPE_RECTANGLE, 10.0F, 0.0F, 30.0F);
    CHECK_INT(normal_of(), 1);
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
    normal_setup(SHAPE_RECTANGLE, 10.0F, 0.0F, 10.0F);
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, -1.0F);
    normal_setup(SHAPE_RECTANGLE, 20.0F, 0.0F, 20.0F);
    normal_of();
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    normal_setup(SHAPE_RECTANGLE, 0.0F, 0.0F, 20.0F);
    normal_of();
    CHECK_POINT(normal, -1.0F, 0.0F, 0.0F);
    /* the diagonal runs 6 across to 8 along: 6, 8 is on it, toward x */
    normal_setup(SHAPE_RECTANGLE, 16.0F, 0.0F, 28.0F);
    normal_of();
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    normal_setup(SHAPE_RECTANGLE, 15.9F, 0.0F, 28.0F);
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
    /* the task's position, not its shape's center */
    normal_setup(SHAPE_RECTANGLE, 10.0F, 0.0F, 30.0F);
    set_point(&shapes[0][0].center, 0.0F, 0.0F, -40.0F);
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
}

TEST(a_rectangles_normal_turns_with_it)
{
    /* turned a quarter about y, its z face points along x */
    normal_setup(SHAPE_RECTANGLE, 20.0F, 0.0F, 20.0F);
    works[1].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    normal_setup(SHAPE_RECTANGLE, 10.0F, 0.0F, 30.0F);
    works[1].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
    /* by its own angle as well */
    normal_setup(SHAPE_RECTANGLE, 10.0F, 0.0F, 30.0F);
    works[1].ang.y = 0x2000;
    shapes[1][0].ang.y = 0x2000;
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
    /* in the world or unturned, its own angle alone */
    normal_setup(SHAPE_RECTANGLE | SHAPE_UNTURNED, 20.0F, 0.0F, 20.0F);
    works[1].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    normal_setup(SHAPE_RECTANGLE | SHAPE_IN_WORLD, 20.0F, 0.0F, 20.0F);
    set_point(&shapes[1][0].center, 10.0F, 0.0F, 20.0F);
    works[1].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    normal_setup(SHAPE_RECTANGLE | SHAPE_IN_WORLD, 20.0F, 0.0F, 20.0F);
    set_point(&shapes[1][0].center, 10.0F, 0.0F, 20.0F);
    shapes[1][0].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    /* a point along z of a box turned a quarter faces its side */
    normal_setup(SHAPE_RECTANGLE | SHAPE_IN_WORLD, 10.0F, 0.0F, 40.0F);
    set_point(&shapes[1][0].center, 10.0F, 0.0F, 20.0F);
    shapes[1][0].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
}

TEST(walls_bounds_and_unknown_kinds_have_no_normal)
{
    static const Uint32 kinds[] = {SHAPE_WALL, SHAPE_BOUND, 8, 15};
    int i;

    for (i = 0; i < 4; i++) {
        normal_setup(kinds[i], 13.0F, 4.0F, 20.0F);
        CHECK_INT(normal_of(), 0);
        CHECK_POINT(normal, 0.0F, 0.0F, 0.0F);
    }
}

TEST(no_normal_without_a_hit_or_a_shape)
{
    normal_setup(SHAPE_SPHERE, 13.0F, 4.0F, 20.0F);
    records[0].hit = NULL;
    CHECK_INT(normal_of(), 0);
    CHECK_POINT(normal, 0.0F, 0.0F, 0.0F);
    /* the hit's second shape, its last, then past it */
    normal_setup(SHAPE_SPHERE, 13.0F, 4.0F, 20.0F);
    shape_of(1, 1, SHAPE_CYLINDER, 1.0F, 1.0F, 1.0F);
    records[0].hit_shape = 1;
    CHECK_INT(normal_of(), 1);
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    records[0].hit_shape = 2;
    CHECK_INT(normal_of(), 0);
    records[0].hit_shape = 3;
    CHECK_INT(normal_of(), 0);
    /* a record without shapes */
    normal_setup(SHAPE_SPHERE, 13.0F, 4.0F, 20.0F);
    records[0].shapes = NULL;
    CHECK_INT(normal_of(), 0);
}

void draw_line(Float x1, Float y1, Float z1, Float x2, Float y2, Float z2)
{
    add("line:%g,%g,%g:%g,%g,%g", x1, y1, z1, x2, y2, z2);
}

TEST(a_normal_draws_its_line_while_debugging)
{
    /* 15 out from the hit's center, level */
    normal_setup(SHAPE_CYLINDER, 13.0F, 50.0F, 24.0F);
    debug_hidden = 0;
    CHECK_INT(normal_of(), 1);
    CHECK_STR(trace, "line:10,0,20:19,0,32");
    normal_setup(SHAPE_CYLINDER, 13.0F, 50.0F, 24.0F);
    CHECK_INT(normal_of(), 1);
    CHECK_STR(trace, "");
}

TEST(a_spheres_normal_counts_every_axis)
{
    /* the y of both centers */
    normal_setup(SHAPE_SPHERE, 13.0F, 9.0F, 20.0F);
    place(1, 10.0F, 5.0F, 20.0F);
    normal_of();
#ifdef SA_US
    CHECK_POINT(normal, 0.6F, 0.8F, 0.0F);
#else
    CHECK_POINT(normal, -0.6F, -0.8F, 0.0F);
#endif
    /* a length whose squares would cancel by a sign */
    normal_setup(SHAPE_SPHERE, 13.0F, 5.0F, 24.0F);
    normal_of();
#ifdef SA_US
    CHECK_POINT(normal, 3.0F / sqrtf(50.0F), 5.0F / sqrtf(50.0F),
                4.0F / sqrtf(50.0F));
#else
    CHECK_POINT(normal, -3.0F / sqrtf(50.0F), -5.0F / sqrtf(50.0F),
                -4.0F / sqrtf(50.0F));
#endif
    normal_setup(SHAPE_SPHERE, 13.0F, 4.0F, 25.0F);
    normal_of();
#ifdef SA_US
    CHECK_POINT(normal, 3.0F / sqrtf(50.0F), 4.0F / sqrtf(50.0F),
                5.0F / sqrtf(50.0F));
#else
    CHECK_POINT(normal, -3.0F / sqrtf(50.0F), -4.0F / sqrtf(50.0F),
                -5.0F / sqrtf(50.0F));
#endif
}

TEST(an_upright_shapes_normal_on_the_diagonal)
{
    static const Uint32 kinds[] = {SHAPE_CYLINDER, SHAPE_CYLINDER2,
                                   SHAPE_CAPSULE, SHAPE_RECTANGLE2};
    int i;

    for (i = 0; i < 4; i++) {
        normal_setup(kinds[i], 13.0F, 0.0F, 23.0F);
        CHECK_INT(normal_of(), 1);
        CHECK_POINT(normal, 0.7071068F, 0.0F, 0.7071068F);
    }
}

TEST(a_rectangles_normal_turns_by_its_tasks_angle_and_its_own)
{
    /* 6.5 across and 7.5 along the unturned box is past its x face; in the
     * box turned a quarter it's past the z face, which faces z back */
    normal_setup(SHAPE_RECTANGLE | SHAPE_IN_WORLD, 16.5F, 0.0F, 27.5F);
    set_point(&shapes[1][0].center, 10.0F, 0.0F, 20.0F);
    works[1].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 1.0F, 0.0F, 0.0F);
    normal_setup(SHAPE_RECTANGLE, 16.5F, 0.0F, 27.5F);
    works[1].ang.y = 0x4000;
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
    /* the task's angle and its own add */
    normal_setup(SHAPE_RECTANGLE, 16.5F, 0.0F, 27.5F);
    works[1].ang.y = 0x2000;
    shapes[1][0].ang.y = 0x2000;
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, 1.0F);
}

TEST(a_rectangles_faces_meet_on_their_diagonals)
{
    /* 3 back and 4 along lies on the -x face's diagonal, where the +z
     * face's test fails: the -x face */
    normal_setup(SHAPE_RECTANGLE, 7.0F, 0.0F, 24.0F);
    normal_of();
    CHECK_POINT(normal, -1.0F, 0.0F, 0.0F);
    /* at the center, both fail: the -z face */
    normal_setup(SHAPE_RECTANGLE, 10.0F, 0.0F, 20.0F);
    normal_of();
    CHECK_POINT(normal, 0.0F, 0.0F, -1.0F);
    /* the +z face's normal is z exactly */
    normal_setup(SHAPE_RECTANGLE, 10.0F, 0.0F, 30.0F);
    normal_of();
    CHECK_FLOAT(normal.x, 0.0F);
    CHECK_FLOAT(normal.z, 1.0F);
}

TEST(a_rectangles_normal_names_its_face_while_debugging)
{
    static const Float places[][2] = {
        {10.0F, 30.0F}, {0.0F, 20.0F}, {20.0F, 20.0F}, {10.0F, 10.0F}};
    static const char *const names[] = {"side1", "side2", "side3", "side4"};
    char text[64];
    int i;

    for (i = 0; i < 4; i++) {
        normal_setup(SHAPE_RECTANGLE, places[i][0], 0.0F, places[i][1]);
        debug_hidden = 0;
        normal_of();
        snprintf(text, sizeof text, "print:%x:%s ",
                 (unsigned)NJM_LOCATION(50, 50), names[i]);
        CHECK(strncmp(trace, text, strlen(text)) == 0);
        normal_setup(SHAPE_RECTANGLE, places[i][0], 0.0F, places[i][1]);
        normal_of();
        CHECK_STR(trace, "");
    }
}


/* ---- more hurts and centers ------------------------------------------------------ */

extern Sint32 _stack_size_;

TEST(the_other_hurts_only_the_kinds_its_flags_name)
{
    static const struct {
        int kind;
        Uint8 flag;
    } kinds[] = {{COLLISION_PLAYER, SHAPE_HURTS_PLAYERS},
                 {COLLISION_ITEM, SHAPE_HURTS_ENEMIES},
                 {COLLISION_ENEMY, SHAPE_HURTS_ENEMIES},
                 {COLLISION_OBJECT, SHAPE_HURTS_OBJECTS},
                 {COLLISION_OBJECT_MUTUAL, SHAPE_HURTS_OBJECTS}};
    int i;

    for (i = 0; i < 5; i++) {
        touch_setup(kinds[i].kind, COLLISION_ENEMY);
        shapes[0][2].flags = SHAPE_HURTABLE;
        shapes[0][2].levels = GUARD(0);
        shapes[1][1].levels =
            ATTACK(3) | ((SHAPE_HURTS_PLAYERS | SHAPE_HURTS_ENEMIES |
                          SHAPE_HURTS_OBJECTS) &
                         ~kinds[i].flag);
        collision_hurt(&records[0], &records[1]);
        CHECK_INT(shapes[0][2].levels & SHAPE_HURT, 0);
        CHECK_INT(works[0].flags, 0);
    }
}

TEST(an_unturned_center_adds_every_axis_of_its_offset)
{
    static center_of *const finds[] = {collision_get_shape_center,
                                       shape_get_center, shape_get_box_center};
    NJS_POINT3 found;
    int i;

    for (i = 0; i < 3; i++) {
        collision_setup();
        place(0, 10.0F, 20.0F, 30.0F);
        works[0].ang.y = 0x4000;
        shape_of(0, 0, SHAPE_UNTURNED, 1.0F, 0.0F, 0.0F);
        set_point(&shapes[0][0].center, 1.0F, 2.0F, 3.0F);
        finds[i](&works[0], &shapes[0][0], &found);
        CHECK_POINT(found, 11.0F, 22.0F, 33.0F);
        CHECK_INT(_stack_size_, 1);
        /* turned, the stack is left as it was */
        shapes[0][0].flags = 0;
        finds[i](&works[0], &shapes[0][0], &found);
        CHECK_POINT(found, 13.0F, 22.0F, 29.0F);
        CHECK_INT(_stack_size_, 1);
    }
}

/* the record can't be allocated: the game waits for the debug, then prints
 * its complaint for ever. the print leaves the loop here */
TEST(a_record_that_cant_be_allocated_waits_for_the_debug_and_complains)
{
    static jmp_buf out;
    char expected[64];

    maker_setup();
    calloc_fails = 1;
    debug_hidden = 0;
    print_escape = &out;
    if (setjmp(out) == 0) {
        collision_init(&maker, made, COLLISION_ITEM, 0, 2);
        CHECK(!"collision_init returned");
    }
    print_escape = NULL;
    snprintf(expected, sizeof expected,
             "calloc:1*%d=null print:1e0028:CANT GET COLLI_WORK!!!!",
             (int)sizeof(struct collision_work));
    CHECK_STR(trace, expected);
}

/* the marker as it is drawn: the matrix's first column and its place */
static NJS_MATRIX drawn_matrix;
static int drawn_markers;

void njSimpleDrawObject(NJS_OBJECT *object)
{
    (void)object;
    njGetMatrix(&drawn_matrix);
    drawn_markers++;
}

/* the radius marker: a ball a tenth of the record's radius across, at its
 * task, and the matrix as it was */
TEST(the_radius_marker_is_a_tenth_of_the_radius_at_the_task)
{
    collision_setup();
    record(0, COLLISION_OBJECT, 1);
    records[0].radius = 30.0F;
    place(0, 4.0F, 5.0F, 6.0F);
    drawn_markers = 0;
    collision_draw_radius(&records[0]);
    CHECK_INT(drawn_markers, 1);
    CHECK_NEAR(drawn_matrix[0], 3.0F, 1e-5F);
    CHECK_NEAR(drawn_matrix[5], 3.0F, 1e-5F);
    CHECK_NEAR(drawn_matrix[10], 3.0F, 1e-5F);
    CHECK_NEAR(drawn_matrix[12], 4.0F, 1e-5F);
    CHECK_NEAR(drawn_matrix[13], 5.0F, 1e-5F);
    CHECK_NEAR(drawn_matrix[14], 6.0F, 1e-5F);
    CHECK_INT(_stack_size_, 1);
    /* drawn again inside a push, it pops only its own */
    njPushMatrix(NULL);
    collision_draw_radius(&records[0]);
    CHECK_INT(_stack_size_, 2);
}

/* a shape in two checks of a step is drawn once: the first marks it */
TEST(a_shape_is_drawn_once_a_step)
{
    struct collision_shape *ball;
    NJS_POINT3 at = {1.0F, 2.0F, 3.0F};

    collision_setup();
    record(0, COLLISION_OBJECT, 1);
    ball = shape_of(0, 0, SHAPE_SPHERE, 0.0F, 0.0F, 0.0F);
    drawn_markers = 0;
    shape_draw(&works[0], ball, &at);
    CHECK(ball->flags & SHAPE_DRAWN);
    shape_draw(&works[0], ball, &at);
    CHECK_INT(drawn_markers, 1);
}
