/* modules/al_race/item.c: what the race's items tell its Chao, and zones */
#include "check.h"

#include "al_race/item.c"

#include "src/object/objects.h"

static int heard_command, heard_kind, told;
static struct task *heard_from;
static struct racer racer;
static Bool riderless;

int racer_has_chao(struct racer *of)
{
    return !riderless;
}

int racer_tell(struct racer *of, Sint8 mode, struct task *source, Sint8 kind)
{
    CHECK_PTR(of, &racer);
    heard_command = mode;
    heard_from = source;
    heard_kind = kind;
    return 7;
}

#define TELL(name, number)                                                     \
    int name(struct task *task, struct task *other, Sint8 command)             \
    {                                                                          \
        told = number;                                                         \
        return command;                                                        \
    }
TELL(coconut_palm_tell, 0)
TELL(palm_coconut_tell, 1)
TELL(ball_tell, 2)
TELL(watering_can_tell, 3)
TELL(bugle_tell, 4)
TELL(scoop_tell, 5)

void zone_destroy(struct task *task)
{
}

TEST(only_a_chao_counts_as_hit)
{
    struct collision_work zone = {0}, other = {0};

    CHECK_PTR(item_hit_chao(&zone), NULL);
    other.owner = SELF;
    other.kind = COLLISION_ENEMY;
    zone.hit = &other;
    CHECK_PTR(item_hit_chao(&zone), NULL); /* a touch gone by */
    zone.flags = COLLISION_HIT;
    CHECK_PTR(item_hit_chao(&zone), SELF);
    other.kind = COLLISION_PLAYER;
    CHECK_PTR(item_hit_chao(&zone), NULL);
    zone.hit = NULL;
    CHECK_PTR(item_hit_chao(&zone), NULL);
}

TEST(a_chao_hears_an_item)
{
    world_begin();
    CHECK_INT(item_tell_chao(NULL, SELF, 1, 2), 0);
    CHECK_INT(item_tell_chao(SELF, NULL, 1, 2), 0);
    CHECK_INT(item_tell_chao(SELF, SELF, 1, 2), 0); /* no racer yet */
    RACER_VARS(WORK)->racer = &racer;
    CHECK_INT(item_tell_chao(SELF, &players[0].task, 1, 2), 7);
    CHECK_INT(heard_command, 1);
    CHECK_INT(heard_kind, 2);
    CHECK_PTR(heard_from, &players[0].task);
    riderless = TRUE;
    CHECK_INT(item_tell_chao(SELF, SELF, 1, 2), 0);
}

TEST(each_kind_of_item_hears_its_own)
{
    int kind;

    world_begin();
    for (kind = 0; kind < 6; kind++) {
        CHECK_INT(item_tell(SELF, SELF, 9 + kind, kind), 9 + kind);
        CHECK_INT(told, kind);
    }
    CHECK_INT(item_tell(NULL, SELF, 9, 0), 0);
    CHECK_INT(item_tell(SELF, NULL, 9, 0), 0);
}

TEST(a_distance_between_two)
{
    world_begin();
    place(&PLAYER(0)->pos, 13.0F, 24.0F, 42.0F);
    CHECK_FLOAT(item_distance_squared(SELF, &players[0].task), 169.0F);
    CHECK_FLOAT(item_distance_squared(SELF, SELF), 0.0F);
    CHECK_FLOAT(item_distance_squared(NULL, SELF), -1.0F);
}

TEST(a_zone_is_small_or_large_by_its_scale)
{
    struct collision_work zone = {0};

    world_begin();
    CHECK_INT(zone_get_size(NULL), ZONE_NONE);
    CHECK_INT(zone_get_size(&zone), ZONE_NONE);
    zone.owner = SELF;
    CHECK_INT(zone_get_size(&zone), ZONE_NONE); /* not a zone's */
    SELF->destructor = zone_destroy;
    WORK->scl.z = 10.0F;
    CHECK_INT(zone_get_size(&zone), ZONE_SMALL);
    WORK->scl.z = 10.5F;
    CHECK_INT(zone_get_size(&zone), ZONE_LARGE);
}
