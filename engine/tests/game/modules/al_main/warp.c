/* modules/al_main/warp.c: the gardens' warps and the rings they send up */
#include "check.h"

#include "al_main/warp.c"

#include "src/object/objects.h"

int card_saving;
static struct collision_work collision;
static struct collision_shape shapes[4];
static struct collision_work toucher;
static int flags_set[4], flags_count; /* the event flags that are set */
static Float material;

void event_flag_set(int flag)
{
    CHECK(flags_count < 4);
    flags_set[flags_count++] = flag;
}

Bool event_flag_check(int flag)
{
    int i;

    for (i = 0; i < flags_count; i++) {
        if (flags_set[i] == flag) {
            return TRUE;
        }
    }
    return FALSE;
}

void chao_set_carried_to(Sint8 garden)
{
    say("carry to %d;", garden);
}

void chao_clear_carried(void)
{
    say("carry none;");
}

void stage_set_entrance(Sint8 entrance)
{
    say("entrance %d;", entrance);
}

void stage_fade_to(Uint8 stage, Uint8 act)
{
    say("stage %d %d;", stage, act);
}

void pad_disable_player(Uint8 player)
{
    say("pad %d off;", player);
}

int alife_save(void)
{
    say("save;");
    return 1;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material = alpha;
    say("material %g;", alpha);
}

/* an open warp to garden at 10, 20, 30, in mode */
static void begin(int garden, int mode)
{
    world_begin();
    memset(&collision, 0, sizeof collision);
    memset(shapes, 0, sizeof shapes);
    collision.shapes = shapes;
    SELF->step = NULL;
    WORK->collision = &collision;
    WORK->mode = mode;
    WORK->timer = 0;
    WORK->flags = WARP_OPEN;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    VARS(WORK)->garden = garden;
    VARS(WORK)->emblem = VARS(WORK)->glow = NULL;
    if (garden != WARP_EGG) {
        VARS(WORK)->emblem = &warp_station_square_object;
        VARS(WORK)->glow = &warp_station_square_glow_object;
    }
    toucher.kind = COLLISION_PLAYER;
    flags_count = 0;
    card_saving = 0;
    registers = draws = 0;
    out_of_view = TRUE; /* the draws come in tests of their own */
    world_log[0] = 0;
}

static void steps(int count)
{
    while (count--) {
        warp_step(SELF);
    }
}

TEST(a_garden_opens_once_visited_with_the_warps_on)
{
    begin(0, 0);
    alife_character = 2;
    alife_garden = GARDEN_EGG_CARRIER;
    CHECK(!warp_mark_visit_check_open(GARDEN_EGG_CARRIER));
    CHECK_INT(flags_count, 1);
    CHECK_INT(flags_set[0], 295 + GARDEN_EGG_CARRIER);
    event_flag_set(FLAG_KNUCKLES_UNK_84);
    CHECK(warp_mark_visit_check_open(GARDEN_EGG_CARRIER));
    CHECK(!warp_mark_visit_check_open(GARDEN_STATION_SQUARE));
}

TEST(each_garden_s_warp_sets_up_after_ten_calls)
{
    static void (*const inits[3])(struct task *) = {
        warp_station_square_init,
        warp_egg_carrier_init,
        warp_mystic_ruins_init,
    };
    static const int gardens[3] = {GARDEN_STATION_SQUARE, GARDEN_EGG_CARRIER,
                                   GARDEN_MYSTIC_RUINS};
    NJS_OBJECT *const looks[3][2] = {
        {&warp_station_square_object, &warp_station_square_glow_object},
        {&warp_egg_carrier_object, &warp_egg_carrier_glow_object},
        {&warp_mystic_ruins_object, &warp_mystic_ruins_glow_object},
    };
    int i, j;

    for (i = 0; i < 3; i++) {
        begin(0, 0);
        alife_character = 0;
        alife_garden = gardens[(i + 1) % 3];
        event_flag_set(FLAG_SONIC_UNK_82);
        for (j = 0; j < 11; j++) {
            inits[i](SELF);
            CHECK(SELF->step != warp_step);
        }
        CHECK_LOG("%s", "");
        inits[i](SELF);
        CHECK_PTR(SELF->step, warp_step);
        CHECK_PTR(SELF->draw, warp_draw);
        CHECK_LOG("carry none;");
        CHECK_INT(WORK->flags & WARP_OPEN, 0); /* not visited */
        CHECK_INT(WORK->timer, 0);
        CHECK_INT(WORK->collision->count, 4);
        CHECK_INT(VARS(WORK)->garden, gardens[i]);
        CHECK_PTR(VARS(WORK)->emblem, looks[i][0]);
        CHECK_PTR(VARS(WORK)->glow, looks[i][1]);
        begin(0, 0);
        event_flag_set(FLAG_SONIC_UNK_82);
        event_flag_set(visit_flags[0][gardens[i]]);
        WORK->flags = 0;
        WORK->timer = 11;
        inits[i](SELF);
        CHECK_INT(WORK->flags & WARP_OPEN, WARP_OPEN);
        SELF->destructor(SELF);
    }
}

TEST(the_egg_warp_sets_up_open_at_once)
{
    begin(0, 0);
    WORK->flags = 0;
    warp_egg_init(SELF);
    CHECK_INT(WORK->flags & WARP_OPEN, WARP_OPEN);
    CHECK_INT(VARS(WORK)->garden, WARP_EGG);
    CHECK_PTR(VARS(WORK)->emblem, NULL);
    CHECK_INT(WORK->collision->count, 4);
    CHECK_LOG("carry none;");
}

TEST(standing_on_it_a_while_sets_it_off)
{
    begin(GARDEN_MYSTIC_RUINS, WARP_WAIT);
    shapes[3].hit = &toucher;
    steps(51);
    CHECK_LOG("%s", "");
    CHECK_INT(WORK->mode, WARP_WAIT);
    steps(1);
    CHECK_LOG("pad 0 off;carry none;");
    CHECK_INT(WORK->mode, WARP_HOLD);
    CHECK_INT(VARS(WORK)->ring_countdown, 60);
    CHECK_INT(registers, 52);
}

TEST(a_step_off_starts_the_wait_again)
{
    begin(GARDEN_MYSTIC_RUINS, WARP_WAIT);
    shapes[3].hit = &toucher;
    steps(51);
    shapes[3].hit = NULL;
    steps(1);
    CHECK_INT(WORK->timer, 1);
    shapes[3].hit = &toucher;
    steps(49);
    toucher.kind = COLLISION_OBJECT;
    steps(1);
    CHECK_INT(WORK->timer, 1);
    toucher.kind = COLLISION_PLAYER;
    WORK->flags &= ~WARP_OPEN;
    steps(100);
    CHECK_INT(WORK->mode, WARP_WAIT);
    CHECK_INT(WORK->timer, 1);
    CHECK_LOG("%s", "");
}

TEST(a_held_chao_goes_along_to_a_garden)
{
    begin(GARDEN_EGG_CARRIER, WARP_WAIT);
    shapes[3].hit = &toucher;
    PLAYER(0)->flags = PLAYER_HOLDING;
    WORK->timer = 51;
    steps(1);
    CHECK_LOG("pad 0 off;carry to %d;", GARDEN_EGG_CARRIER);
    begin(WARP_EGG, WARP_WAIT);
    shapes[3].hit = &toucher;
    PLAYER(0)->flags = PLAYER_HOLDING;
    WORK->timer = 51;
    steps(1);
    CHECK_LOG("pad 0 off;");
}

TEST(it_saves_then_sends_up_five_rings)
{
    int i;

    begin(GARDEN_EGG_CARRIER, WARP_HOLD);
    VARS(WORK)->ring_countdown = 60;
    steps(3);
    CHECK_LOG("%s", "");
    steps(1);
    CHECK_LOG("save;");
    CHECK_INT(WORK->mode, WARP_RINGS);
    CHECK_INT(WORK->ang.x, 0);
    WORK->timer = 0;
    steps(21);
    CHECK_INT(made, 1);
    CHECK_INT(WORK->ang.x, 21 * 0x2000);
    CHECK_INT(WORK->ang.z, 21 * 0x1200);
    for (i = 1; i < 5; i++) {
        steps(1);
        CHECK_INT(made, 1 + i);
        CHECK_INT(WORK->mode, WARP_RINGS);
        steps(20);
    }
    CHECK_INT(made, 5);
    steps(1);
    CHECK_INT(made, 6);
    CHECK_INT(WORK->mode, WARP_GO);
    CHECK_VEC(MADE(4)->task.work->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_FLOAT(RING_BASE(MADE(4)->task.work), 22.0F);
}

TEST(it_goes_once_the_card_is_done)
{
    static const int ways[4][3] = {
        {GARDEN_STATION_SQUARE, STAGE_ALIFE_SS, 0},
        {GARDEN_EGG_CARRIER, STAGE_ALIFE_EG, 0},
        {GARDEN_MYSTIC_RUINS, STAGE_ALIFE_MR, 0},
        {WARP_EGG, STAGE_EGG_CARRIER_INSIDE, 5},
    };
    int i;

    for (i = 0; i < 4; i++) {
        begin(ways[i][0], WARP_GO);
        card_saving = 1;
        steps(3);
        CHECK_LOG("%s", "");
        card_saving = 0;
        steps(1);
        CHECK_LOG("entrance 1;stage %d %d;", ways[i][1], ways[i][2]);
    }
}

TEST(edited_it_only_draws)
{
    begin(GARDEN_EGG_CARRIER, WARP_GO);
    edit_mode = 1;
    out_of_view = FALSE;
    steps(1);
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 3);
    CHECK_INT(WORK->timer, 0);
}

TEST(the_glow_flickers_over_the_pad)
{
    begin(GARDEN_STATION_SQUARE, WARP_WAIT);
    out_of_view = FALSE;
    WORK->ang.y = 0x4000;
    warp_draw(SELF);
    CHECK_LOG("material -0.5;material 0;");
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &warp_station_square_object);
    CHECK_PTR(drawn[1].what, &warp_station_square_glow_object);
    CHECK_PTR(drawn[2].what, &warp_pad_object);
    CHECK_VEC(drawn[2].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[2].x, 0.0F, 0.0F, -0.7F, 1e-5F);
    warp_draw(SELF);
    CHECK_LOG("material 0;material 0;");
    CHECK_INT(WORK->flags & WARP_GLOW, 0);
    WORK->flags = 0;
    draws = 0;
    warp_draw(SELF);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &warp_pad_object);
    CHECK_LOG("material 0;");
    VARS(WORK)->garden = WARP_EGG;
    warp_draw(SELF);
    CHECK_PTR(drawn[1].what, &warp_egg_object);
    CHECK_LOG("%s", "");
    out_of_view = TRUE;
    warp_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_POPPED();
}

TEST(a_warp_setting_off_trembles)
{
    begin(WARP_EGG, WARP_WAIT);
    out_of_view = FALSE;
    WORK->ang.x = 0x4000;
    warp_draw(SELF);
    CHECK_VEC(drawn[0].at, 10.03F, 20.05F, 30.0F, 1e-5F);
    WORK->ang.x = 0;
    WORK->ang.z = 0x4000;
    warp_draw(SELF);
    CHECK_VEC(drawn[1].at, 10.0F, 20.05F, 30.08F, 1e-5F);
}

TEST(a_ring_climbs_and_flattens)
{
    int i;

    begin(0, 0);
    warp_ring_init(SELF);
    CHECK_PTR(SELF->step, warp_ring_step);
    CHECK_PTR(SELF->draw, warp_ring_draw);
    WORK->mode = 0;
    WORK->ang.y = 0;
    RING_BASE(WORK) = 22.0F;
    SELF->step(SELF);
    CHECK_FLOAT(WORK->scl.x, 0.998F);
    CHECK_FLOAT(WORK->pos.y, 22.0F);
    CHECK_INT(WORK->ang.y, 0x180);
    CHECK_INT(WORK->ang.x, 0x222);
    CHECK_PTR(drawn[0].what, &warp_ring_model);
    CHECK_LOG("material %g;material 0;", -1.0F / 55.0F);
    for (i = 2; i <= 30; i++) {
        SELF->step(SELF);
        world_log[0] = 0;
    }
    CHECK_NEAR(WORK->scl.y, 1.0F, 1e-2F);
    CHECK_NEAR(WORK->pos.y, 31.0F, 0.1F);
    CHECK_NEAR(drawn[29].y.y, 4.5F, 0.02F);
    CHECK_NEAR(njScalor(&drawn[29].x), 0.7F * 0.94F, 1e-3F);
    for (; i <= 60; i++) {
        SELF->step(SELF);
        world_log[0] = 0;
    }
    CHECK_NEAR(WORK->pos.y, 39.6F, 0.5F);
    CHECK_INT(WORK->ang.x, 60 * 0x222);
    SELF->step(SELF);
    CHECK(strstr(world_log, "kill;") != NULL);
    CHECK_POPPED();
    SELF->draw(SELF);
    SELF->destructor(SELF);
}
