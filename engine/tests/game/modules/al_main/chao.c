/* modules/al_main/chao.c: a garden's Chao, as a player handles it, and where
 * it starts */
#include "check.h"

#include "dice.h"

static unsigned int seed_given;
#define rand() dice()
#define srand(seed) (seed_given = (seed))
#include "al_main/chao.c"
#undef rand
#undef srand

#include "pet.h"

Sint16 edit_mode;
static struct alife_entry entry, other;
static int carried_to;
static struct chao *carried;
static struct chao_node nodes[3];
static SYS_RTC_DATE clock_date;
static Bool no_heap, in_water;
static int glitters, slow_glitters;
static NJS_POINT3 glitter_at;

void *heap_calloc(int count, int size)
{
    CHECK_INT(size, sizeof(struct alife_chao));
    return no_heap ? NULL : calloc(count, size);
}

Sint8 chao_get_carried_to(void)
{
    return carried_to;
}

struct chao *chao_get_carried(void)
{
    return carried;
}

void chao_set_carried(struct chao *chao)
{
    say("carry;");
}

void chao_clear_carried(void)
{
    say("clear carried;");
}

Bool chao_move(struct chao *chao, int garden)
{
    say("move %d;", garden);
    return TRUE;
}

void player_hand_task(Uint8 player, struct task *task)
{
    CHECK_PTR(task, &pet_unit.task);
    say("hand;");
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

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return way > step ? from + step : way < -step ? from - step : to;
}

Bool fun_0c915b00(struct task_work *work, struct alife_chao *chao)
{
    return in_water;
}

void alife_glitter_create(NJS_POINT3 *pos)
{
    glitters++;
    glitter_at = *pos;
}

void alife_glitter_create_slow(NJS_POINT3 *pos)
{
    slow_glitters++;
    glitter_at = *pos;
}

struct chao_node *chao_get_list(int garden)
{
    return garden == 1 ? &nodes[0] : NULL;
}

Sint32 syRtcGetDate(SYS_RTC_DATE *date)
{
    *date = clock_date;
    return 0;
}

static void begin(int handling)
{
    pet_begin();
    memset(&pet.speed, 0, sizeof pet.speed);
    memset(&pet.accel, 0, sizeof pet.accel);
    memset(&pet.motion, 0, sizeof pet.motion);
    memset(&entry, 0, sizeof entry);
    memset(&other, 0, sizeof other);
    memset(&pet_record, 0, sizeof pet_record);
    pet_record.type = CHAO_STANDARD;
    pet_unit.task.extra = &entry;
    pet.handling = handling;
    pet.flags = 0;
    PET->flags = 0;
    PET->submode = 0;
    PET->timer = 0;
    PET->mode = 21;
    PLAYER(0)->flags = PLAYER_HOLDING;
    carried_to = -1;
    carried = NULL;
    edit_mode = 0;
    in_water = FALSE;
    world_log[0] = 0;
    registers = 0;
    DICE(0.5);
    stub_reset();
}

static void step(void)
{
    chao_step(&pet_unit.task);
}

TEST(a_task_for_each_type)
{
    int type;

    begin(0);
    for (type = 0; type < CHAO_NOTHING; type++) {
        struct task *task;

        pet_record.type = type;
        pet_record.unk_17a = 0;
        task = alife_chao_create(&pet_record);
        CHECK_PTR(task, &MADE(type)->task);
        CHECK_PTR(task->step, type == CHAO_EGG ? alife_egg_start : chao_start);
        CHECK_INT(pet_record.unk_17a, 1);
        CHECK_PTR(((struct alife_chao *)task->motion)->record, &pet_record);
        CHECK_PTR(((struct alife_chao *)task->motion)->task, task);
        CHECK_FLOAT(((struct alife_chao *)task->motion)->scale, 1.0F);
        CHECK_INT(((struct alife_chao *)task->motion)->flags, CHAO_SHAPE_SHOWN);
    }
    pet_record.type = CHAO_NOTHING;
    pet_record.unk_17a = 0;
    CHECK_PTR(alife_chao_create(&pet_record), NULL);
    CHECK_INT(pet_record.unk_17a, 0);
    pet_record.type = CHAO_CHILD;
    no_tasks = TRUE;
    CHECK_PTR(alife_chao_create(&pet_record), NULL);
    CHECK_LOG("%s", "");
    no_tasks = FALSE;
    no_heap = TRUE;
    CHECK_PTR(alife_chao_create(&pet_record), NULL);
    /* the alloc destroyed it: the repair kills it no more */
    CHECK_LOG("destroy;");
}

TEST(a_chao_starts)
{
    begin(0);
    pet_record.v_pos = 0.25F;
    pet_record.h_pos = 0.5F;
    pet_record.growth = 0.75F;
    pet_record.flags = CHAO_GROWTH_DUE | CHAO_GOLD;
    pet.flags = 0xffffffff;
    PET->ang.x = PET->ang.z = PET->ang.y = 9;
    PET->submode = 5;
    pet.name_frames = 7;
    chao_start(&pet_unit.task);
    CHECK_INT(PET->mode | PET->submode | PET->timer | PET->tick, 0);
    CHECK_INT(PET->ang.x | PET->ang.z, 0);
    CHECK_INT(PET->ang.y, 9);
    CHECK_FLOAT(pet.v_pos, 0.25F);
    CHECK_FLOAT(pet.h_pos, 0.5F);
    CHECK_FLOAT(pet.growth, 0.75F);
    CHECK_INT(pet_record.flags, CHAO_GOLD);
    CHECK_INT(~pet.flags, (CHAO_SHOW_NAME | CHAO_IN_COCOON | CHAO_UNK_8 |
                           CHAO_NO_FAR_TREES));
    CHECK_INT(pet.name_frames, 0);
    CHECK_INT(PET->collision->count, 3);
    CHECK_INT(PET->collision->flags & COLLISION_TARGET, 0);
    CHECK_INT(stub_calls("alife_entry_add"), 1);
    CHECK_PTR(pet_unit.task.step, chao_step);
    CHECK_PTR(pet_unit.task.draw, alife_chao_draw);
    CHECK_LOG("%s", "");
    pet_unit.task.destructor(&pet_unit.task);
    CHECK_INT(stub_calls("chao_list_remove"), 1);
    CHECK_INT(stub_calls("alife_entry_remove"), 1);
    CHECK_INT(stub_calls("alife_shape_free"), 1);
}

TEST(a_carried_chao_starts_in_the_player_s_hands)
{
    begin(0);
    carried = &pet_record;
    chao_start(&pet_unit.task);
    CHECK_LOG("%s", "");
    carried_to = 1;
    carried = NULL;
    chao_start(&pet_unit.task);
    CHECK_LOG("%s", "");
    carried = &pet_record;
    chao_start(&pet_unit.task);
    CHECK_LOG("hand;clear carried;");
}

TEST(a_free_chao_behaves_until_picked_up)
{
    begin(HANDLING_FREE);
    edit_mode = 1;
    step();
    CHECK_INT(stub_calls("alife_behave"), 0);
    CHECK_INT(registers, 0);
    edit_mode = 0;
    step();
    CHECK_INT(stub_calls("alife_behave"), 1);
    CHECK_INT(stub_calls("alife_interrupt"), 1);
    CHECK_INT(stub_calls("alife_collide_terrain"), 1);
    CHECK_INT(registers, 1);
    CHECK_INT(pet.handling, HANDLING_FREE);
    PET->flags = CARRY_HELD;
    pet.motion.current = 1;
    world_log[0] = 0;
    step();
    CHECK_INT(pet.handling, HANDLING_HELD);
    CHECK_INT(registers, 1);
    CHECK_INT(pet.motion.flags, 0);
    CHECK_INT(PET->timer, 1);
    CHECK_LOG("like 1;step children;");
    pet.handling = HANDLING_FREE;
    pet.motion.current = 2;
    step();
    CHECK_INT(pet.motion.id, 17);
    CHECK_INT(pet.motion.flags, MOTION_NEW);
}

TEST(a_held_chao_drops_what_it_holds_and_faces_the_player)
{
    begin(HANDLING_HELD);
    entry.held = &other;
    other.flags = ENTRY_HELD | ENTRY_TOUCHING;
    pet.flags = CHAO_SHAKEN;
    pet.limit = 5;
    pet.speed.x = 1.0F;
    PLAYER(0)->ang.y = -0x4000;
    PET->ang.y = 0;
    step();
    CHECK_PTR(entry.held, NULL);
    CHECK_INT(other.flags, ENTRY_TOUCHING);
    CHECK_INT(pet.flags, CHAO_SHOW_NAME);
    CHECK_INT(pet.limit, 0);
    CHECK_FLOAT(pet.speed.x, 0.0F);
    CHECK_INT(PET->ang.y, 0x800);
    CHECK_INT(PET->submode, 1);
    PET->timer = 29;
    step();
    CHECK_INT(PET->ang.y, 0x1000);
    PET->timer = 30;
    step();
    CHECK_INT(PET->ang.y, 0x4000);
}

TEST(a_held_chao_goes_along_to_another_garden)
{
    begin(HANDLING_HELD);
    step();
    CHECK_LOG("step children;");
    carried_to = 2;
    step();
    CHECK_LOG("carry;move 2;step children;");
}

/* each step counts twice as it is shaken, once here and once in chao_step */
TEST(shakes_please_it_once_a_hold)
{
    int i;

    begin(HANDLING_HELD);
    pet_record.pleasure = 10;
    step();
    pet.accel.x = 0.02F;
    world_log[0] = 0;
    for (i = 0; pet.limit < 10; i++) {
        CHECK(i < 500);
        step();
    }
    CHECK_INT(pet_record.pleasure, 10);
    for (i = 0; !(pet.flags & CHAO_SHAKEN); i++) {
        CHECK(i < 40);
        world_log[0] = 0;
        step();
    }
    CHECK_LOG("like 2;step children;");
    CHECK_INT(pet_record.pleasure, 50);
    for (i = 0; i < 300; i++) {
        world_log[0] = 0;
        step();
    }
    CHECK_INT(pet.limit, 11);
    CHECK_INT(pet_record.pleasure, 50);
}

TEST(a_still_hold_isn_t_a_shake)
{
    int i;

    begin(HANDLING_HELD);
    pet.accel.x = 0.0099F;
    for (i = 0; i < 100; i++) {
        world_log[0] = 0;
        step();
    }
    CHECK_INT(pet.limit, 0);
}

static int please(int curio, int pleasure)
{
    begin(HANDLING_HELD);
    step();
    pet.accel.x = 1.0F;
    pet.limit = 10;
    PET->timer = 21;
    pet_record.curio = curio;
    pet_record.pleasure = pleasure;
    step();
    CHECK_INT(pet.flags & CHAO_SHAKEN, CHAO_SHAKEN);
    return pet_record.pleasure;
}

TEST(a_shake_s_pleasure)
{
    CHECK_INT(please(-100, 0), 20);
    CHECK_INT(please(-61, 0), 20);
    CHECK_INT(please(-60, 0), 30);
    CHECK_INT(please(100, 0), 70);
    CHECK_INT(please(0, 170), 200);
    CHECK_INT(please(60, 195), 200);
    CHECK_INT(please(60, 196), 0); /* past a byte, it wraps */
    CHECK_INT(please(100, 186), 0);
}

static void let_go(Float x, Float y, Float z)
{
    begin(HANDLING_HELD);
    step();
    place(&pet.speed, x, y, z);
    place(&pet.last_pos, 7.0F, 8.0F, 9.0F);
    PLAYER(0)->flags = 0;
    world_log[0] = 0;
}

TEST(put_down_it_goes_free)
{
    let_go(1.0F, 0.0F, 0.0F);
    step();
    CHECK_INT(pet.handling, HANDLING_FREE);
    CHECK_INT(PET->mode | PET->submode, 0);
    CHECK_INT(pet.flags & CHAO_SHOW_NAME, 0);
    CHECK_FLOAT(PET->pos.x, 1.0F);
    CHECK_LOG("step children;");
}

TEST(put_down_on_the_vms_it_waits)
{
    let_go(0.0F, 0.0F, 0.0F);
    entry.flags = ENTRY_TOUCHING;
    entry.hits[0] = &other;
    other.kind = ALIFE_TREE;
    step();
    CHECK_INT(pet.handling, HANDLING_FREE);
    let_go(0.0F, 0.0F, 0.0F);
    entry.flags = ENTRY_TOUCHING;
    entry.hits[0] = &other;
    other.kind = ALIFE_VMS;
    step();
    CHECK_INT(pet.handling, HANDLING_VMS);
    CHECK_INT(PET->submode, 0);
    let_go(0.0F, 0.0F, 0.0F);
    entry.hits[0] = &other; /* from before */
    other.kind = ALIFE_VMS;
    step();
    CHECK_INT(pet.handling, HANDLING_FREE);
}

TEST(thrown_it_flies_and_is_hurt)
{
    let_go(1.0F, 1.0F, -1.0F);
    step();
    CHECK_INT(pet.handling, HANDLING_THROWN);
    CHECK_VEC(pet.speed, 0.4F, 1.1F, -0.4F, 1e-6F);
    CHECK_FLOAT(PET->pos.x, 7.0F);
    CHECK_LOG("hurt 5;step children;");
    CHECK_INT(pet_record.anger | pet_record.fear, 0);
    let_go(0.0F, 10.0F, 0.0F);
    step();
    CHECK_VEC(pet.speed, 0.0F, 2.0F, 0.0F, 1e-6F);
}

static void throw(int curio, int agres, int feeling)
{
    let_go(2.0F, 0.0F, 0.0F);
    pet_record.curio = curio;
    pet_record.agres = agres;
    pet_record.anger = pet_record.fear = feeling;
    step();
}

TEST(a_throw_angers_or_scares_a_shy_one)
{
    throw(0, 5, 10);
    CHECK_INT(pet_record.anger, 10);
    CHECK_INT(pet_record.fear, 10);
    throw(-1, 1, 10);
    CHECK_INT(pet_record.anger, 40);
    CHECK_INT(pet_record.fear, 10);
    throw(-1, 0, 10);
    CHECK_INT(pet_record.anger, 10);
    CHECK_INT(pet_record.fear, 40);
    throw(-1, 1, 180);
    CHECK_INT(pet_record.anger, 200);
    throw(-1, 0, 180);
    CHECK_INT(pet_record.fear, 200);
}

TEST(a_throw_ends_on_its_feet)
{
    begin(HANDLING_THROWN);
    pet_record.agres = 1;
    step();
    CHECK_LOG("sound %d;step children;", 0x391);
    CHECK_INT(pet.motion.id, 18);
    CHECK_INT(pet.icon.kind, ICON_GLAD);
    CHECK_INT(pet.icon.timer, 200);
    CHECK_INT(pet.flags & 0x80, 0x80);
    CHECK_INT(registers, 1);
    step();
    CHECK_INT(PET->submode, 1);
    PET->flags = CHAO_ON_GROUND;
    place(&pet.speed, 1.0F, -0.1F, 2.0F);
    pet.scale_speed = 0.0F;
    step();
    CHECK_INT(pet.motion.id, 19);
    CHECK_VEC(pet.accel, -0.3F, 0.0F, -0.6F, 1e-6F);
    CHECK_FLOAT(pet.scale_speed, 0.0F);
    pet.speed.y = -0.11F;
    PET->timer = 200;
    step();
    CHECK_INT(PET->submode, 2);
    CHECK_FLOAT(pet.scale_speed, 0.16F);
    step();
    CHECK_INT(pet.motion.id, 2);
    pet.motion.flags = 0;
    step();
    CHECK_INT(pet.handling, HANDLING_THROWN);
    pet.motion.flags = MOTION_ENDED;
    step();
    CHECK_INT(pet.handling, HANDLING_FREE);
    CHECK_INT(PET->mode, 1);
    CHECK_INT(PET->submode, 0);
    begin(HANDLING_THROWN);
    step();
    CHECK_LOG("sound %d;step children;", 0x358);
}

TEST(a_throw_into_water_or_hands)
{
    begin(HANDLING_THROWN);
    in_water = TRUE;
    step();
    CHECK_INT(pet.handling, HANDLING_FREE);
    CHECK_INT(PET->mode, 1);
    CHECK_INT(PET->submode, 0);
    begin(HANDLING_THROWN);
    PET->flags = CARRY_HELD;
    step();
    CHECK_INT(pet.handling, HANDLING_HELD);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(pet.motion.id, 17);
    CHECK_INT(registers, 0);
    begin(HANDLING_THROWN);
    PET->flags = CARRY_HELD;
    pet.motion.current = 1;
    step();
    CHECK_INT(pet.motion.id, 18);
}

TEST(the_vms_takes_it_or_lets_it_go)
{
    int i;

    begin(HANDLING_VMS);
    step();
    CHECK_LOG("sound %d;step children;", 0x34d);
    CHECK_INT(PET->timer, 1);
    PET->timer = 150;
    step();
    CHECK_INT(pet.handling, HANDLING_VMS);
    step();
    CHECK_INT(pet.handling, HANDLING_FREE);
    begin(HANDLING_VMS);
    PET->ang.y = 0;
    entry.flags = ENTRY_LET_GO;
    step();
    CHECK_INT(entry.flags, 0);
    CHECK_INT(PET->submode, 2);
    for (i = 0; i < 10; i++) {
        step();
    }
    CHECK_NEAR(PET->pos.y, 0.4F, 1e-4F);
    CHECK_INT(PET->ang.y, 0xb400);
    PET->pos.y = -99.9F;
    step();
    CHECK_FLOAT(PET->pos.y, -100.0F);
}

/* a pause stops all but its way into the VMS, whose timer then waits */
TEST(a_pause_stops_it)
{
    begin(HANDLING_FREE);
    alife_paused = 1;
    PET->tick = 0;
    step();
    CHECK_INT(stub_calls("alife_behave"), 0);
    CHECK_INT(stub_calls("alife_motion_step"), 0);
    CHECK_INT(stub_calls("alife_chao_show"), 1);
    CHECK_INT(PET->tick | PET->timer, 0);
    CHECK_LOG("step children;");
    begin(HANDLING_VMS);
    PET->submode = 2;
    step();
    CHECK_NEAR(PET->pos.y, 1.84F, 1e-6F);
    CHECK_INT(PET->timer, 0);
}

TEST(a_chaos_chao_glitters)
{
    begin(HANDLING_FREE);
    DICE(0.0);
    step();
    CHECK_INT(slow_glitters, 0);
    pet_record.type = CHAO_CHAOS;
    DICE(0.051);
    step();
    CHECK_INT(slow_glitters + glitters, 0);
    DICE(0.049, 0.0, 0.5, 0.75, 0.79);
    step();
    CHECK_INT(slow_glitters, 1);
    CHECK_VEC(glitter_at, 0.0F, 3.3F, 3.5F, 1e-5F);
    DICE(0.0, 0.0, 0.5, 0.75, 0.81);
    step();
    CHECK_INT(glitters, 1);
}

TEST(a_removed_chao_leaves_an_empty_record)
{
    begin(0);
    alife_chao_remove(&pet_unit.task);
    CHECK_INT(pet_record.type, CHAO_NOTHING);
    CHECK_LOG("kill;");
    fun_0c9002ac(PET, &pet);
    CHECK_INT(stub_calls("alife_shape_free"), 1);
}

TEST(a_garden_s_chao_start_about_its_spots)
{
    static struct chao records[3];

    begin(0);
    records[0].type = records[1].type = records[2].type = CHAO_STANDARD;
    nodes[0].chao = &records[0];
    nodes[0].next = &nodes[1];
    nodes[1].chao = &records[1];
    nodes[1].next = &nodes[2];
    nodes[2].chao = &records[2];
    clock_date.minute = 3;
    clock_date.second = 2;
    /* spot 0 is high, spot 3 low, and spot 15 the last */
    DICE(0.0, 0.0, 0.5, 0.5, 0.1875, 0.5, 1.0 - 1.0 / 32768.0, 0.0,
         1.0 - 1.0 / 32768.0, 0.5);
    alife_chao_create_garden(1);
    CHECK_INT(seed_given, 3 << 18);
    CHECK_VEC(MADE(0)->task.work->pos, 115.0F, 70.9F, -39.0F, 1e-3F);
    CHECK_INT(MADE(0)->task.work->ang.y, 32767);
    CHECK_VEC(MADE(1)->task.work->pos, 17.3F, 2.0F, -287.2F, 1e-2F);
    CHECK_INT(MADE(1)->task.work->ang.y, 0);
    CHECK_VEC(MADE(2)->task.work->pos, 105.0F, 70.9F, -39.0F, 1e-3F);
    CHECK_INT(made, 4);
    /* from second 16, the shift goes round */
    clock_date.second = 17;
    alife_chao_create_garden(0);
    CHECK_INT(seed_given, 3 << 1);
    CHECK_INT(made, 4);
}
