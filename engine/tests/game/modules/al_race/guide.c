/* modules/al_race/guide.c: where the race sends its racers */
#include "check.h"

#include "al_race/guide.c"

static struct race_game game;
static NJS_POINT3 targets[20];
const struct race_course race_course = {5, NULL, NULL, NULL, targets};
static int progress;
static int dealt = 1;
static NJS_POINT3 went;
static Float went_radius;

int racer_go_to(struct racer *racer, NJS_POINT3 *target, Float radius,
                int timeout)
{
    went = *target;
    went_radius = radius;
    CHECK_INT(timeout, radius == 10.0F ? 1800 : 480);
    return progress;
}

int racer_set_behavior(struct racer_behavior *behavior,
                       void (*step)(struct racer *), int priority)
{
    behavior->step = step;
    behavior->state = 0;
    behavior->priority = priority;
    return 1;
}

void racer_override_behavior(struct racer_behavior *behavior,
                             void (*step)(struct racer *))
{
    behavior->step = step;
    behavior->state = 0;
    behavior->priority++;
}

void racer_clear_behavior(struct racer_behavior *behavior)
{
    behavior->step = NULL;
}

int deal_take(NJS_POINT3 *pos, int lane)
{
    pos->x = 100.0F + lane;
    return dealt;
}

static void begin(int kind)
{
    int i;

    game.kind = kind;
    for (i = 0; i < RACE_LANES; i++) {
        game.racers[i].lane = i;
        targets[i].x = i;
    }
    race_guide_racers(&game);
}

TEST(each_kind_has_its_way)
{
    static void (*const steps[])(struct racer *) = {
        racer_to_target, racer_to_target, NULL, NULL, racer_to_target_4};
    int kind, i;

    for (kind = 0; kind < 5; kind++) {
        memset(&game, 0, sizeof game);
        begin(kind);
        for (i = 0; i < RACE_LANES; i++) {
            CHECK(game.racers[i].behavior.step == steps[kind]);
            CHECK_INT(game.racers[i].route, ROUTE_TARGET);
        }
    }
}

TEST(it_stops_at_the_target_or_far_enough)
{
    struct racer *racer = &game.racers[3];

    begin(0);
    racer->distance = 216.0F;
    racer->behavior.step(racer);
    CHECK_FLOAT(went.x, 3.0F);
    CHECK_INT(racer->behavior.state, GUIDE_GOING);
    racer->distance = 216.5F;
    racer->behavior.step(racer);
    CHECK_INT(racer->behavior.state, GUIDE_DONE);
    racer->behavior.step(racer);
    CHECK_INT(racer->behavior.state, GUIDE_DONE);
    racer->behavior.state = GUIDE_GOING;
    racer->distance = 0.0F;
    progress = PROGRESS_TIMED_OUT;
    racer->behavior.step(racer);
    CHECK_INT(racer->behavior.state, GUIDE_DONE);
}

TEST(in_the_last_kind_only_the_target_stops_it)
{
    struct racer *racer = &game.racers[3];

    begin(RACE_KIND_LAST);
    racer->distance = 5000.0F;
    racer->behavior.step(racer);
    CHECK_INT(racer->behavior.state, GUIDE_GOING);
    progress = PROGRESS_DONE;
    racer->behavior.step(racer);
    CHECK_INT(racer->behavior.state, GUIDE_DONE);
}

/* a curious racer in a zone goes for its item, once */
TEST(a_curious_racer_looks_in_a_zone)
{
    struct racer *racer = &game.racers[5];

    begin(0);
    racer->in_zone = 1;
    race_guide_racers(&game);
    CHECK_INT(racer->route, ROUTE_TARGET);
    racer->flags = RACER_CURIOUS;
    race_guide_racers(&game);
    CHECK_INT(racer->route, ROUTE_ITEM);
    race_guide_racers(&game);
    CHECK_INT(racer->behavior.priority, 2);
    racer->behavior.step(racer);
    CHECK_FLOAT(went.x, 105.0F);
    CHECK_FLOAT(went_radius, 1.0F);
    progress = PROGRESS_DONE;
    racer->behavior.step(racer);
    CHECK_INT(racer->behavior.state, GUIDE_DONE);
    racer->behavior.step(racer);
    CHECK_INT(racer->flags & RACER_CURIOUS, 0);
    CHECK_INT(racer->route, ROUTE_TARGET);
    race_guide_racers(&game);
    CHECK_INT(racer->route, ROUTE_TARGET);
}

TEST(with_no_item_it_gives_up)
{
    struct racer *racer = &game.racers[5];

    begin(0);
    racer->in_zone = 1;
    racer->flags = RACER_CURIOUS;
    race_guide_racers(&game);
    dealt = 0;
    racer->behavior.step(racer);
    CHECK_INT(racer->behavior.state, GUIDE_DONE);
    CHECK_FLOAT(went_radius, 0.0F);
}
