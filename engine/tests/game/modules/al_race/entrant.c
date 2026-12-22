/* modules/al_race/entrant.c: the places the race's Chao take */
#include "check.h"

#include "al_race/entrant.c"

#include "src/object/objects.h"

static struct entrant entrant;
static struct alife_chao chao;
static NJS_POINT3 spot = {1.0F, 2.0F, 3.0F};

/* the Chao and the place come in either order */
TEST(a_place_is_ready_with_both_halves)
{
    world_begin();
    chao.task = SELF;
    CHECK_PTR(entrant_init(&entrant, &spot), &entrant);
    CHECK_INT(entrant_ready(&entrant), FALSE);
    entrant_set_chao(&entrant, WORK, &chao);
    CHECK_INT(entrant_ready(&entrant), TRUE);
    CHECK_PTR(entrant.work, WORK);
    entrant_remove(&entrant);
    CHECK_LOG("destroy;");
    CHECK_INT(entrant_ready(&entrant), FALSE);
    CHECK_PTR(entrant.chao, NULL);
    entrant_set_chao(&entrant, WORK, &chao);
    CHECK_INT(entrant_ready(&entrant), FALSE);
    entrant_init(&entrant, &spot);
    CHECK_INT(entrant_ready(&entrant), TRUE);
    CHECK_PTR(entrant.chao, &chao);
}

/* one that came to a place not yet held is forgotten, not destroyed */
TEST(removing_an_unready_place_leaves_its_chao)
{
    world_begin();
    chao.task = SELF;
    entrant_set_chao(&entrant, WORK, &chao);
    entrant_remove(&entrant);
    CHECK_LOG("%s", "");
    CHECK_INT(entrant.flags, 0);
}

TEST(each_state_tells_once)
{
    static const struct {
        int state, command, shown, placed;
    } states[] = {
        {ENTRANT_RESET, ENTRANT_TELL_RESET, 0, 0},
        {ENTRANT_BOARD, ENTRANT_TELL_BOARD, 1, 1},
        {ENTRANT_CURSOR, ENTRANT_TELL_CURSOR, 1, 1},
        {ENTRANT_ENTERED, ENTRANT_TELL_ENTERED, 1, 1},
        {ENTRANT_GATES, ENTRANT_TELL_GATES, 1, 0},
    };
    int i;

    world_begin();
    entrant_init(&entrant, &spot);
    entrant_set_chao(&entrant, WORK, &chao);
    for (i = 0; i < 5; i++) {
        entrant.state = states[i].state;
        place(&WORK->pos, 9.0F, 9.0F, 9.0F);
        entrant_step(&entrant);
        CHECK_INT(entrant.state, states[i].state + 1);
        CHECK_INT(!!(entrant.flags & ENTRANT_SHOW), states[i].shown);
        CHECK_FLOAT(WORK->pos.x, states[i].placed ? 1.0F : 9.0F);
        CHECK_INT(entrant_at_cursor(&entrant), i == 2);
        CHECK_INT(entrant_entered(&entrant), i == 3);
        CHECK_INT(entrant_take_command(&entrant, states[i].command), TRUE);
        CHECK_INT(entrant_take_command(&entrant, states[i].command), FALSE);
        entrant_step(&entrant);
        CHECK_INT(entrant.command, 0);
        CHECK_INT(!!(entrant.flags & ENTRANT_SHOW), states[i].shown);
    }
}

TEST(out_of_view_nothing_is_told)
{
    world_begin();
    entrant_init(&entrant, &spot);
    entrant_set_chao(&entrant, WORK, &chao);
    entrant.state = ENTRANT_BOARD;
    out_of_view = TRUE;
    entrant_step(&entrant);
    CHECK_INT(entrant.state, ENTRANT_BOARD);
    CHECK_INT(entrant.command, 0);
}

TEST(the_rarest_egg_shows)
{
    static const NJS_OBJECT *const eggs[] = {
        &alife_egg_object, &alife_begg_egg_object, &alife_pal_egg_object,
        &alife_gold_egg_object};
    int i;

    world_begin();
    entrant_init(&entrant, &spot);
    CHECK_INT(entrant_shows_egg(&entrant), FALSE);
    entrant_step(&entrant);
    CHECK_INT(draws, 0);
    for (i = 0; i < 4; i++) {
        entrant.flags |= ENTRANT_EGG << i;
        CHECK_INT(entrant_shows_egg(&entrant), TRUE);
        entrant_step(&entrant);
        CHECK_INT(draws, i + 1);
        CHECK_PTR(drawn[i].what, eggs[i]);
    }
    CHECK_POPPED();
    entrant_clear(&entrant);
    CHECK_INT(entrant_shows_egg(&entrant), FALSE);
}
