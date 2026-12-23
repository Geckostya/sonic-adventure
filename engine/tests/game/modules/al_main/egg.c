/* modules/al_main/egg.c: an egg, from waiting to its shell's last bounce */
#include "dice.h"

#include "check.h"

#define rand() dice()
#include "al_main/egg.c"
#undef rand

#include "pet.h"

static struct alife_entry own, vms;
static struct chao *carried;
static struct unit born;
static struct alife_chao born_chao;
static Float ground;
static int garden_to = -1;

struct task *alife_chao_create(struct chao *record)
{
    unit_init(&born);
    born.task.motion = (struct task_motion *)&born_chao;
    born_chao.record = record;
    say("born %d;", record->type);
    return &born.task;
}

void chao_list_add(int garden, struct chao *chao)
{
    say("list %d;", garden);
}

void chao_list_remove(struct chao *chao)
{
    say("unlist;");
}

struct chao *chao_get_carried(void)
{
    return carried;
}

Sint8 chao_get_carried_to(void)
{
    return garden_to;
}

void status_raise_like(struct task_work *work, struct alife_chao *chao,
                       int amount)
{
    say("like %d;", amount);
}

void status_hurt(struct task_work *work, struct alife_chao *chao, int amount)
{
    say("hurt %d;", amount);
}

Float shadow_draw(struct task_work *work, Float size)
{
    return ground;
}

static int shells;

void njSimpleDrawModel(NJS_MODEL *model)
{
    shells++;
}

static void begin(void)
{
    pet_begin();
    memset(&pet_record, 0, sizeof pet_record);
    pet_unit.task.extra = &own;
    pet_record.type = CHAO_EGG;
    PET->scl.x = PET->scl.y = 1.0F;
    PET->mode = EGG_WAIT;
    PET->submode = 0;
    PET->timer = 0;
    PET->flags = 0;
    VARS(PET)->wait = 15000;
    VARS(PET)->shakes = 0;
    pet.handling = HANDLING_FREE;
    player_work[0] = PLAYER(0);
    PLAYER(0)->flags = PLAYER_HOLDING;
    alife_garden = 1;
    alife_character = 2;
    alife_paused = FALSE;
    DICE(0.5);
}

static void step(int steps)
{
    while (steps--) {
        egg_step(&pet_unit.task);
    }
}

TEST(it_starts_with_a_wait_of_its_own)
{
    begin();
    DICE(0.0);
    alife_egg_start(&pet_unit.task);
    CHECK_INT(VARS(PET)->wait, 14400);
    CHECK_INT(PET->collision->shapes[0].levels & SHAPE_GUARD, GUARD(3));
    CHECK_INT(PET->collision->shapes[1].levels & SHAPE_GUARD, GUARD(3));
    CHECK_INT(stub_calls("player_hand_task"), 0);
    begin();
    DICE(0.9999);
    carried = &pet_record;
    PET->flags = EGG_SHAKEN | EGG_THROWN | EGG_HATCHED | 1;
    alife_egg_start(&pet_unit.task);
    CHECK_INT(VARS(PET)->wait, 21599);
    CHECK_INT(PET->flags, 1);
    CHECK_INT(stub_calls("player_hand_task"), 1);
    CHECK_INT(stub_calls("chao_clear_carried"), 1);
    world_log[0] = 0;
    pet_unit.task.destructor(&pet_unit.task);
    CHECK_LOG("unlist;");
}

TEST(left_alone_it_hops_and_hatches)
{
    int i;

    begin();
    VARS(PET)->wait = 101;
    PET->flags = CHAO_ON_GROUND;
    pet_record.flags = CHAO_PAL;
    step(1);
    CHECK_INT(PET->mode, EGG_WAIT);
    step(1);
    CHECK_INT(PET->mode, EGG_STIR);
    PET->flags = 0;
    step(200); /* it won't hop in the air */
    CHECK_INT(PET->mode, EGG_STIR);
    PET->flags = CHAO_ON_GROUND;
    PET->timer = 0;
    step(121);
    CHECK_INT(PET->mode, EGG_STIR);
    step(1);
    CHECK_INT(PET->mode, EGG_HOP_1);
    CHECK_FLOAT(pet.speed.y, 0.5F);
    CHECK_FLOAT(pet.scale_speed, 0.16F);
    step(60);
    CHECK_INT(PET->mode, EGG_HOP_1);
    step(1);
    CHECK_INT(PET->mode, EGG_HOP_2);
    step(31);
    CHECK_INT(PET->mode, EGG_HOP_3);
    CHECK_INT(voices, 3);
    step(41);
    CHECK_INT(PET->mode, EGG_HATCH);
    CHECK_LOG("%s", "");
    step(30);
    CHECK_INT(PET->mode, EGG_HATCH);
    step(1);
    CHECK_LOG("born %d;list 1;", CHAO_CHILD);
    CHECK_INT(voices, 4);
    CHECK_INT(pet_record.user_like, 50);
    CHECK_INT(pet_record.likes[2].like, 50);
    CHECK_INT(pet_record.garden, 1);
    CHECK_INT(born.body.work.mode, 13);
    CHECK_FLOAT(born.body.work.pos.z, 3.0F);
    CHECK_INT(made, 3);
    for (i = 0; i < 2; i++) {
        CHECK_INT(MADE(i)->body.work.tick, SHELL_PAL);
        CHECK_FLOAT(MADE(i)->body.work.pos.x, 1.0F);
    }
    CHECK_INT(PET->flags & EGG_HATCHED, EGG_HATCHED);
    step(1);
    CHECK_LOG("kill;");
}

TEST(the_editor_stops_a_free_egg)
{
    begin();
    edit_mode = 1;
    VARS(PET)->wait = 0;
    step(5);
    CHECK_INT(PET->mode, EGG_WAIT);
    CHECK_INT(stub_calls("alife_apply_speed"), 0);
}

TEST(a_paused_egg_only_shows)
{
    begin();
    alife_paused = TRUE;
    VARS(PET)->wait = 0;
    step(5);
    CHECK_INT(PET->mode, EGG_WAIT);
    CHECK_INT(draws, 5);
    CHECK_INT(PET->timer, 0);
}

/* into player 0's hands */
static void hold(void)
{
    begin();
    world_log[0] = 0;
    PET->flags |= CARRY_HELD;
    step(1);
    CHECK_INT(pet.handling, HANDLING_HELD);
    CHECK_LOG("like 1;");
    CHECK_INT(PET->timer, 1);
}

TEST(shaken_it_stirs_early)
{
    int i, last;

    hold();
    PLAYER(0)->ang.y = 0x1000;
    pet.accel.x = 0.02F;
    for (i = 0; VARS(PET)->shakes < 10; i++) {
        CHECK(i < 1000);
        step(1);
    }
    last = PET->timer;
    CHECK_INT(PET->ang.y, -0x1000);
    CHECK_INT(PET->flags & EGG_SHAKEN, 0);
    for (i = 0; !(PET->flags & EGG_SHAKEN); i++) {
        step(1);
    }
    CHECK_INT(last, 1);
    CHECK_INT(i, 11); /* both counts go: a shake each eleven steps */
    PET->flags &= ~CARRY_HELD;
    step(1);
    CHECK_INT(pet.handling, HANDLING_FREE);
    step(1);
    CHECK_INT(PET->mode, EGG_STIR);
}

TEST(still_hands_don_t_shake_it)
{
    hold();
    pet.accel.x = 0.009F;
    step(1000);
    CHECK_INT(VARS(PET)->shakes, 0);
}

TEST(a_player_who_lets_go_frees_it)
{
    hold();
    PLAYER(0)->flags = 0;
    step(1);
    CHECK_INT(pet.handling, HANDLING_FREE);
}

TEST(held_it_takes_the_hold_of_another_off)
{
    begin();
    own.held = &vms;
    vms.flags = ENTRY_HELD | ENTRY_TOUCHING;
    PET->flags |= CARRY_HELD;
    step(2);
    CHECK_PTR(own.held, NULL);
    CHECK_INT(vms.flags, ENTRY_TOUCHING);
}

TEST(a_warp_takes_it_along)
{
    hold();
    step(1);
    CHECK_INT(stub_calls("chao_move"), 0);
    garden_to = 0;
    step(1);
    CHECK_INT(stub_calls("chao_set_carried"), 1);
    CHECK_INT(stub_calls("chao_move"), 1);
}

/* thrown, it lands, cracks at once and bears a grudge */
TEST(thrown_it_hatches_a_foe)
{
    hold();
    PET->flags &= ~CARRY_HELD;
    pet_record.flags = CHAO_GOLD;
    pet.speed.x = 1.0F;
    pet.speed.y = 0.5F;
    step(1);
    CHECK_LOG("hurt 3;");
    CHECK_INT(pet.handling, HANDLING_THROWN);
    CHECK_VEC(pet.speed, 0.6F, 0.7F, 0.0F, 1e-5F);
    step(1);
    CHECK_VEC(PET->pos, 1.6F, 2.65F, 3.0F, 1e-5F);
    place(&PET->pos, 1.0F, 2.0F, 3.0F);
    pet.speed.x = 0.0F;
    pet.speed.y = 0.05F;
    PET->flags |= CHAO_ON_GROUND;
    step(1);
    PET->timer = 100;
    step(1);
    CHECK_INT(pet.handling, HANDLING_THROWN);
    step(1);
    CHECK_INT(pet.handling, HANDLING_FREE);
    place(&PET->pos, 1.0F, 2.0F, 3.0F);
    step(1);
    CHECK_INT(PET->mode, EGG_LAND);
    step(1);
    CHECK_INT(PET->mode, EGG_CRACK);
    step(1);
    CHECK_LOG("born %d;list 1;", CHAO_CHILD);
    CHECK_INT(pet_record.user_like, -50);
    CHECK_INT(pet_record.likes[2].like, -50);
    CHECK_INT(born.body.work.mode, MODE_NEWBORN);
    CHECK_INT(MADE(0)->body.work.tick, SHELL_GOLD);
    step(1);
    CHECK_LOG("kill;");
}

/* one that already stirs keeps to its hops, and holds no grudge */
TEST(thrown_while_it_stirs_it_hatches_a_friend)
{
    begin();
    PET->mode = EGG_HATCH;
    PET->flags = EGG_THROWN | CHAO_ON_GROUND;
    PET->timer = 31;
    step(1);
    CHECK_INT(pet_record.user_like, 50);
}

TEST(a_throw_has_a_top_speed)
{
    hold();
    PET->flags &= ~CARRY_HELD;
    pet.speed.x = 30.0F;
    pet.speed.y = 0.0F;
    step(1);
    CHECK_VEC(pet.speed, 2.0F, 0.0F, 0.0F, 1e-5F);
    hold();
    PET->flags &= ~CARRY_HELD;
    pet.speed.x = 1.0F; /* no faster than this, it is dropped */
    pet.speed.y = 0.0F;
    step(1);
    CHECK_INT(pet.handling, HANDLING_FREE);
}

TEST(caught_in_the_air_it_is_held)
{
    begin();
    pet.handling = HANDLING_THROWN;
    PET->flags = CARRY_HELD;
    step(1);
    CHECK_INT(pet.handling, HANDLING_HELD);
    CHECK_INT(PET->submode, 0);
}

static void drop_on_vms(void)
{
    vms.kind = ALIFE_VMS;
    own.flags = ENTRY_TOUCHING;
    own.hits[0] = &vms;
    pet.speed.x = pet.speed.y = pet.speed.z = 0.0F;
    PET->flags &= ~CARRY_HELD;
    step(1);
    CHECK_INT(pet.handling, HANDLING_VMS);
}

TEST(on_the_vms_it_sinks_once_asked)
{
    hold();
    drop_on_vms();
    step(5);
    CHECK_INT(PET->submode, 1);
    own.flags |= ENTRY_LET_GO;
    step(2);
    CHECK_NEAR(PET->pos.y, 1.84F, 1e-5F);
    CHECK_INT(PET->ang.y, 0x1200);
    alife_paused = TRUE; /* the screen's pause doesn't stop it */
    step(1000);
    CHECK_FLOAT(PET->pos.y, -100.0F);
}

/* its wait on the VMS starts with the time it was in his hands: carried for
 * 300 steps unshaken, it goes free at once */
TEST(long_carried_it_won_t_stay_on_the_vms)
{
    int i;

    hold();
    drop_on_vms();
    for (i = 0; pet.handling == HANDLING_VMS; i++) {
        CHECK(i < 400);
        step(1);
    }
    CHECK_INT(i, 300);
    hold();
    step(300);
    drop_on_vms();
    step(1);
    CHECK_INT(pet.handling, HANDLING_FREE);
}

TEST(a_reborn_s_egg_keeps_still)
{
    begin();
    pet.handling = HANDLING_REBORN;
    step(100);
    CHECK_INT(pet.handling, HANDLING_REBORN);
    PET->submode = 1;
    PET->timer = 60;
    step(1);
    CHECK_INT(pet.handling, HANDLING_REBORN);
    step(1);
    CHECK_INT(pet.handling, HANDLING_FREE);
}

TEST(on_the_ground_it_slows)
{
    begin();
    PET->flags = CHAO_ON_GROUND;
    pet.speed.x = 1.0F;
    pet.speed.y = -0.31F;
    pet.scale_speed = 0.0F;
    step(1);
    CHECK_NEAR(pet.accel.x, -0.8F, 1e-6F);
    CHECK_FLOAT(pet.scale_speed, 0.16F);
}

TEST(each_kind_shows_its_shell)
{
    static const int flags[] = {0, CHAO_GOLD, CHAO_PAL, CHAO_BEGG};
    NJS_OBJECT *const eggs[] = {&alife_egg_object, &alife_gold_egg_object,
                                &alife_pal_egg_object, &alife_begg_egg_object};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        draws = 0;
        pet_record.flags = flags[i];
        egg_draw(&pet_unit.task);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].what, eggs[i]);
        CHECK_NEAR(drawn[0].x.x, 0.85F, 1e-5F);
    }
    out_of_view = TRUE;
    egg_draw(&pet_unit.task);
    CHECK_INT(draws, 1);
    CHECK_POPPED();
}

TEST(a_shell_s_top_bounces_and_fades)
{
    int i;
    Float speed;

    begin();
    task_create(TASK_MOTION | TASK_WORK, 3, shell_top_step);
    MADE(0)->task.work->pos.y = 10.0F;
    MADE(0)->task.motion->speed.x = 1.0F;
    MADE(0)->task.motion->speed.y = -1.0F;
    ground = 8.0F;
    shell_top_step(&MADE(0)->task);
    CHECK_FLOAT(MADE(0)->task.work->pos.y, 10.0F);
    speed = MADE(0)->task.motion->speed.y;
    CHECK_NEAR(speed, 0.63F, 1e-5F);
    CHECK_NEAR(MADE(0)->task.motion->speed.x, 0.7F, 1e-5F);
    ground = -1000.0F;
    for (i = 1; world_log[0] == 0; i++) {
        CHECK(i < 200);
        shell_top_step(&MADE(0)->task);
    }
    CHECK(i == 100 || i == 101);
    CHECK_POPPED();
}

TEST(a_shell_s_bottom_sinks_at_one_pace)
{
    int i;

    begin();
    task_create(TASK_MOTION | TASK_WORK, 3, shell_bottom_step);
    place(&MADE(0)->task.work->pos, 0.0F, 10.0F, 0.0F);
    MADE(0)->task.motion->speed.z = 0.6F;
    ground = 0.0F;
    for (i = 0; i < 20; i++) {
        shell_bottom_step(&MADE(0)->task);
    }
    CHECK_NEAR(MADE(0)->task.work->pos.y, 9.0F, 1e-4F);
    CHECK_NEAR(MADE(0)->task.work->pos.z, 12.0F, 1e-4F);
    ground = 8.0F;
    shell_bottom_step(&MADE(0)->task);
    CHECK_FLOAT(MADE(0)->task.work->pos.y, 10.0F);
    CHECK_NEAR(MADE(0)->task.motion->speed.z, 0.42F, 1e-5F);
    CHECK_POPPED();
}
