/* modules/al_main/vms.c: the memory card station's button, takes and puts */
#include "check.h"

#include "al_main/vms.c"

#include "src/object/objects.h"

struct card_menu card_menu;
Bool garden_camera_fixed;
NJS_POINT3 garden_camera_fixed_pos, garden_camera_fixed_target;
Sint32 alife_paused;
static PDS_PERIPHERAL pads[4];
PDS_PERIPHERAL *per_info[4] = {&pads[0], &pads[1], &pads[2], &pads[3]};

static struct vms_motion motion;
static struct collision_work collision, toucher;
static struct collision_shape shapes[5];
static struct alife_entry entry, chao_entry;
static struct unit chao_unit;
static struct alife_chao chao_motion;
static struct chao chao_record, slot, empty;
static int crowd, busy, drive_asked;
static Bool no_room, write_fails;
static NJS_POINT3 fruit_at;
static NJS_VECTOR fruit_speed;

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &vms_open_action);
    note_draw(action);
}

Bool alife_entry_add(struct task *task, Uint16 category, Uint16 kind,
                     Float radius)
{
    say("entry %d %d %g;", category, kind, radius);
    return TRUE;
}

int alife_get_garden(void)
{
    return GARDEN_EGG_CARRIER;
}

int alife_get_chao_count(void)
{
    return crowd;
}

struct chao *chao_find_empty(void)
{
    return no_room ? NULL : &empty;
}

struct task *alife_chao_create(struct chao *record)
{
    say("create;");
    chao_motion.record = record;
    return &chao_unit.task;
}

void alife_chao_remove(struct task *task)
{
    CHECK_PTR(task, &chao_unit.task);
    say("remove;");
}

void chao_list_add(int garden, struct chao *chao)
{
    CHECK_PTR(chao, &empty);
    say("list %d;", garden);
}

int card_delete_exec(Sint32 drive)
{
    say("delete exec %d;", drive);
    return 1;
}

int fun_0c902760(Sint32 drive)
{
    say("clear egg %d;", drive);
    return 1;
}

int card_clear_chao(Sint32 drive)
{
    say("clear chao %d;", drive);
    return 1;
}

int card_write_chao(Sint32 drive, const struct chao *chao)
{
    CHECK_PTR(chao, &chao_record);
    say("write chao %d;", drive);
    return !write_fails;
}

int card_write_egg(Sint32 drive, const struct chao *egg)
{
    CHECK_PTR(egg, &chao_record);
    say("write egg %d;", drive);
    return !write_fails;
}

Bool save_write_chao_mail(int unused, struct chao *chao)
{
    CHECK_PTR(chao, &chao_record);
    say("mail;");
    return TRUE;
}

int card_get_save_drive(void)
{
    return 5;
}

int alife_save(void)
{
    say("save;");
    return 1;
}

Sint32 buStat(Sint32 drive)
{
    drive_asked = drive;
    return busy;
}

void card_drives_end(void)
{
    say("end;");
}

void card_menu_take_create(void)
{
    say("take menu;");
}

void card_menu_put_create(void)
{
    say("put menu;");
}

void card_menu_notice_create(Sint16 message)
{
    say("notice %d;", message);
}

void pad_enable_player(Uint8 player)
{
    say("pad %d on;", player);
}

void alife_fruit_create(NJS_POINT3 *pos, NJS_VECTOR *velocity, Sint8 kind)
{
    say("fruit %d;", kind);
    fruit_at = *pos;
    fruit_speed = *velocity;
}

static void begin(int submode, int mode)
{
    world_begin();
    memset(&motion, 0, sizeof motion);
    memset(&card_menu, 0, sizeof card_menu);
    memset(&entry, 0, sizeof entry);
    memset(&chao_entry, 0, sizeof chao_entry);
    memset(&chao_motion, 0, sizeof chao_motion);
    memset(&chao_record, 0, sizeof chao_record);
    memset(&slot, 0, sizeof slot);
    memset(&empty, 0, sizeof empty);
    memset(&chao_unit, 0, sizeof chao_unit);
    memset(shapes, 0, sizeof shapes);
    memset(&pads, 0, sizeof pads);
    unit_init(&chao_unit);
    chao_unit.task.motion = (struct task_motion *)&chao_motion;
    chao_motion.record = &chao_record;
    chao_entry.task = &chao_unit.task;
    chao_entry.kind = ALIFE_HATCHED;
    entry.hits[0] = &chao_entry;
    card_menu.cursor = 6;
    card_menu.record = &slot;
    SELF->motion = (struct task_motion *)&motion;
    SELF->extra = &entry;
    collision.shapes = shapes;
    WORK->collision = &collision;
    WORK->submode = submode;
    WORK->mode = mode;
    WORK->timer = 0;
    WORK->tick = 0;
    WORK->flags = 0;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    VARS(WORK)->release_wait = 0;
    VARS(WORK)->monitor = 0x4000;
    vms_button_object.pos[1] = 4.55F;
    toucher.kind = COLLISION_PLAYER;
    crowd = busy = 0;
    drive_asked = -1;
    no_room = write_fails = FALSE;
    vms_mail = FALSE;
    alife_paused = 1;
    garden_camera_fixed = TRUE;
    registers = draws = 0;
    world_log[0] = 0;
}

static void steps(int count)
{
    while (count--) {
        world_log[0] = 0;
        vms_step(SELF);
    }
    CHECK(strstr(world_log, "step children;") != NULL);
    *strstr(world_log, "step children;") = 0;
}

TEST(it_starts_shut_with_the_menu_s_view)
{
    begin(VMS_PUTTING, 0);
    WORK->flags = VMS_PRESSED;
    WORK->ang.y = 0x2b00 + 0x4000;
    motion.frame = 5.0F;
    vms_init(SELF);
    CHECK_LOG("entry %d %d 18;", ALIFE_PLACES, ALIFE_VMS);
    CHECK_PTR(SELF->step, vms_step);
    CHECK_PTR(SELF->draw, vms_draw);
    CHECK_INT(WORK->submode, VMS_IDLE);
    CHECK_INT(WORK->flags & VMS_PRESSED, 0);
    CHECK_FLOAT(motion.frame, 0.0F);
    CHECK_INT(WORK->collision->count, 5);
    CHECK_INT(vms_monitor_materials[SCREEN_MATERIAL].attr_texId, 1);
    CHECK_NEAR(vms_monitor_object.pos[1], 1.2F, 1e-5F);
    CHECK_VEC(garden_camera_fixed_pos, 10.0F, 43.0F, 1.0F, 1e-3F);
    CHECK_VEC(garden_camera_fixed_target, 10.0F, 25.0F, 30.0F, 0.0F);
    CHECK_INT(garden_camera_fixed, FALSE);
    CHECK_INT(alife_paused, 0);
    SELF->destructor(SELF);
    CHECK_INT(stub_calls("alife_entry_remove"), 1);
    editing = TRUE;
    vms_init(SELF);
    CHECK_PTR(SELF->step, vms_draw);
}

TEST(the_button_goes_down_under_a_player)
{
    int i;

    begin(VMS_IDLE, 0);
    shapes[4].hit = &toucher;
    for (i = 0; i < 8; i++) {
        steps(1);
        CHECK_LOG("%s", "");
    }
    CHECK_NEAR(vms_button_object.pos[1], 3.51F, 1e-4F);
    CHECK_NEAR(vms_monitor_object.pos[1], MONITOR_TOP, 1e-5F);
    CHECK_INT(garden_camera_fixed, FALSE);
    steps(1);
    CHECK_LOG("sound %d;", SE_BUTTON);
    CHECK_FLOAT(vms_button_object.pos[1], 3.5F);
    CHECK_INT(WORK->submode, VMS_TAKING);
    CHECK_INT(WORK->flags, VMS_DOWN);
    begin(VMS_IDLE, 0);
    toucher.kind = COLLISION_ENEMY;
    shapes[4].hit = &toucher;
    steps(20);
    CHECK_FLOAT(vms_button_object.pos[1], 4.55F);
}

TEST(a_button_held_down_presses_once)
{
    begin(VMS_IDLE, 0);
    shapes[4].hit = &toucher;
    PLAYER(0)->flags = PLAYER_HOLDING;
    steps(9);
    CHECK_INT(WORK->submode, VMS_PUTTING);
    WORK->submode = VMS_IDLE;
    steps(50);
    CHECK_INT(WORK->submode, VMS_IDLE);
    shapes[4].hit = NULL;
    steps(31);
    CHECK_INT(WORK->flags, VMS_DOWN);
    CHECK_FLOAT(vms_button_object.pos[1], 4.55F);
    steps(1);
    CHECK_INT(WORK->flags, 0);
}

#define ENDED() CHECK_LOG("%s", "end;pad 0 on;")

static void check_ended(void)
{
    CHECK_INT(WORK->submode, VMS_IDLE);
    CHECK_INT(WORK->mode, 0);
    CHECK_INT(alife_paused, 0);
    CHECK_INT(garden_camera_fixed, FALSE);
}

TEST(a_full_garden_takes_none)
{
    begin(VMS_TAKING, 0);
    crowd = ALIFE_CHAO_FULL;
    steps(1);
    CHECK_LOG("notice %d;end;pad 0 on;", NOTICE_FULL);
    check_ended();
    begin(VMS_TAKING, 0);
    crowd = ALIFE_CHAO_FULL - 1;
    steps(1);
    CHECK_LOG("take menu;");
    CHECK_INT(WORK->mode, 1);
    CHECK_INT(alife_paused, 1);
}

TEST(a_take_ends_with_no_slot_chosen)
{
    int mode;

    for (mode = 0; mode < 2; mode++) {
        begin(VMS_TAKING, mode);
        card_menu.failed = TRUE;
        steps(1);
        CHECK_LOG("%send;pad 0 on;", mode ? "" : "take menu;");
        check_ended();
    }
    begin(VMS_TAKING, 1);
    steps(5);
    CHECK_INT(WORK->mode, 1);
    card_menu.closing = TRUE;
    steps(1);
    ENDED();
    begin(VMS_TAKING, 1);
    card_menu.closing = card_menu.chosen = TRUE;
    steps(1);
    CHECK_INT(WORK->mode, 2);
}

TEST(a_take_throws_the_chao_out)
{
    begin(VMS_TAKING, 2);
    WORK->ang.y = 0x4000;
    slot.type = CHAO_RUN;
    slot.fruit[0] = 4;
    slot.fruit[CHAO_FRUIT - 1] = 7;
    steps(12);
    CHECK_INT(WORK->mode, 2);
    steps(1);
    CHECK_INT(WORK->mode, 3);
    CHECK_FLOAT(motion.frame, 0.999F);
    steps(1);
    CHECK_LOG("create;clear chao 3;list %d;", GARDEN_EGG_CARRIER);
    CHECK_INT(empty.type, CHAO_RUN);
    CHECK_INT(empty.garden, GARDEN_EGG_CARRIER);
    CHECK_INT(empty.fruit[0] | empty.fruit[CHAO_FRUIT - 1], 0);
    CHECK_INT(alife_paused, 0);
    CHECK_VEC(chao_unit.body.work.pos, 10.0F, 23.0F, 30.0F, 0.0F);
    CHECK_VEC(empty.pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(chao_unit.body.work.ang.y, 0x4000);
    CHECK_VEC(chao_motion.speed, 0.0F, 1.0F, -0.5F, 1e-5F);
    CHECK_INT(chao_motion.handling, HANDLING_THROWN);
    busy = 1;
    steps(10);
    CHECK_LOG("%s", "");
    CHECK_INT(drive_asked, 3);
    busy = 0;
    steps(1);
    CHECK_LOG("save;");
    CHECK_INT(WORK->mode, 5);
}

TEST(a_take_empties_an_egg_s_slot_or_deletes_the_file)
{
    begin(VMS_TAKING, 3);
    slot.type = CHAO_EGG;
    card_menu.cursor = 5;
    steps(1);
    CHECK_LOG("create;clear egg 2;list %d;", GARDEN_EGG_CARRIER);
    begin(VMS_TAKING, 3);
    slot.type = CHAO_EGG;
    slot.flags = CHAO_DELETE_EXEC | 1;
    steps(1);
    CHECK_LOG("create;delete exec 3;list %d;", GARDEN_EGG_CARRIER);
    CHECK_INT(empty.flags, 1);
}

TEST(its_fruit_drops_from_the_last_slot)
{
    int i;

    begin(VMS_TAKING, 5);
    memset(&vms_taken, 0, sizeof vms_taken);
    vms_taken.fruit[0] = 4;
    vms_taken.fruit[CHAO_FRUIT - 1] = 7;
    VARS(WORK)->fruit_left = CHAO_FRUIT;
    steps(21);
    CHECK_LOG("%s", "");
    steps(1);
    CHECK_LOG("fruit 7;sound %d;", SE_DROP);
    CHECK_VEC(fruit_at, 10.0F, 24.0F, 30.0F, 0.0F);
    CHECK_VEC(fruit_speed, -0.5F, 1.0F, 0.0F, 1e-5F);
    for (i = CHAO_FRUIT - 2; i > 0; i--) {
        WORK->timer = 21;
        steps(1);
        CHECK_LOG("%s", "");
        CHECK_INT(WORK->mode, 5);
    }
    WORK->timer = 21;
    steps(1);
    CHECK_LOG("fruit 4;sound %d;", SE_DROP);
    CHECK_INT(WORK->mode, 6);
    busy = 1;
    steps(1);
    CHECK_INT(drive_asked, 5);
    CHECK_INT(WORK->mode, 6);
    busy = 0;
    motion.frame = 0.05F;
    steps(2);
    CHECK_INT(WORK->mode, 7);
    CHECK_NEAR(motion.frame, 0.02F, 1e-6F);
    steps(1);
    ENDED();
    CHECK_FLOAT(motion.frame, 0.0F);
    check_ended();
}

/* a put waits 61 steps for something to touch the station */
TEST(a_put_waits_for_a_chao)
{
    begin(VMS_PUTTING, 0);
    steps(60);
    CHECK_LOG("%s", "");
    CHECK_INT(WORK->submode, VMS_PUTTING);
    steps(1);
    CHECK_INT(WORK->submode, VMS_PUTTING);
    steps(1);
    ENDED();
    begin(VMS_PUTTING, 0);
    entry.flags = ENTRY_TOUCHING;
    chao_unit.body.work.flags = CARRY_HELD;
    steps(200);
    CHECK_INT(WORK->mode, 0);
    chao_entry.kind = ALIFE_FRUIT;
    chao_unit.body.work.flags = 0;
    steps(1);
    CHECK_INT(WORK->mode, 0);
    chao_entry.kind = ALIFE_HATCHED;
    steps(1);
    CHECK_LOG("put menu;");
    CHECK_INT(WORK->mode, 1);
    CHECK_PTR(card_menu.held, &chao_record);
    CHECK_INT(card_menu.held_chao, TRUE);
    WORK->mode = 0;
    chao_entry.kind = ALIFE_EGG;
    steps(1);
    CHECK_INT(card_menu.held_chao, FALSE);
}

TEST(a_put_ends_with_no_drive_chosen)
{
    begin(VMS_PUTTING, 0);
    card_menu.failed = TRUE;
    steps(1);
    ENDED();
    begin(VMS_PUTTING, 1);
    card_menu.failed = TRUE;
    steps(1);
    ENDED();
    begin(VMS_PUTTING, 1);
    card_menu.closing = TRUE;
    steps(1);
    ENDED();
    begin(VMS_PUTTING, 1);
    card_menu.closing = card_menu.placed = TRUE;
    pads[0].on = PDD_DGT_TY;
    steps(1);
    CHECK_INT(vms_mail, TRUE);
    CHECK_INT(WORK->mode, 2);
    WORK->mode = 1;
    pads[0].on = 0;
    steps(1);
    CHECK_INT(vms_mail, FALSE);
}

TEST(a_put_draws_the_chao_in)
{
    begin(VMS_PUTTING, 2);
    place(&chao_unit.body.work.pos, 12.0F, 20.0F, 28.0F);
    steps(1);
    CHECK_VEC(chao_unit.body.work.pos, 11.94F, 20.0F, 28.06F, 1e-5F);
    place(&chao_unit.body.work.pos, 5.0F, 20.0F, 35.0F);
    steps(1);
    CHECK_VEC(chao_unit.body.work.pos, 5.06F, 20.0F, 34.94F, 1e-5F);
    chao_entry.kind = ALIFE_FRUIT;
    steps(39);
    CHECK_LOG("%s", "");
    CHECK_FLOAT(chao_unit.body.work.pos.y, 20.0F);
    CHECK_NEAR(chao_unit.body.work.pos.x, 5.06F, 1e-5F);
    steps(1);
    CHECK_LOG("sound %d;", SE_WORKING);
    CHECK_INT(WORK->mode, 3);
}

/* the write of a put whose doors have just opened */
static void write_put(int kind, Bool mail, Bool fails)
{
    begin(VMS_PUTTING, 3);
    entry.flags = ENTRY_TOUCHING;
    card_menu.held = &chao_record;
    card_menu.held_chao = kind == ALIFE_HATCHED;
    vms_mail = mail;
    write_fails = fails;
    motion.frame = 0.95F;
    steps(1);
}

TEST(a_put_writes_a_chao_or_an_egg)
{
    write_put(ALIFE_HATCHED, FALSE, FALSE);
    CHECK_LOG("write chao 3;");
    CHECK_INT(WORK->mode, 4);
    CHECK_FLOAT(motion.frame, 0.999F);
    CHECK_PTR(VARS(WORK)->chao, &chao_unit.task);
    CHECK_INT(chao_entry.flags, ENTRY_LET_GO);
    write_put(ALIFE_HATCHED, TRUE, FALSE);
    CHECK_LOG("mail;write chao 3;");
    write_put(ALIFE_EGG, TRUE, FALSE);
    CHECK_LOG("write egg 3;");
    CHECK_INT(WORK->mode, 4);
    begin(VMS_PUTTING, 3); /* it has gone meanwhile */
    motion.frame = 0.95F;
    steps(1);
    ENDED();
    /* and the doors stay open */
    CHECK_FLOAT(motion.frame, 0.999F);
}

TEST(a_failed_write_throws_it_back)
{
    int i;

    for (i = 0; i < 2; i++) {
        write_put(i ? ALIFE_EGG : ALIFE_HATCHED, FALSE, TRUE);
        CHECK_LOG("write %s 3;notice %d;", i ? "egg" : "chao", NOTICE_FAILED);
        CHECK_INT(WORK->mode, 100);
        CHECK_VEC(chao_unit.body.work.pos, 10.0F, 23.0F, 30.0F, 0.0F);
        CHECK_VEC(chao_record.pos, 10.0F, 20.0F, 30.0F, 0.0F);
        CHECK_VEC(chao_motion.speed, -0.5F, 1.0F, 0.0F, 1e-5F);
        CHECK_INT(chao_unit.body.work.ang.y, -0x4000);
        CHECK_INT(chao_motion.handling, HANDLING_THROWN);
        motion.frame = 0.05F;
        motion.shake_x = motion.shake_z = 5;
        steps(1);
        CHECK_INT(WORK->mode, 100);
        steps(1);
        CHECK_INT(WORK->mode, 101);
        steps(1);
        ENDED();
        CHECK_FLOAT(motion.frame, 0.0F);
        CHECK_INT(motion.shake_x | motion.shake_z, 0);
    }
}

TEST(a_put_shuts_then_waits_on_the_card)
{
    begin(VMS_PUTTING, 4);
    VARS(WORK)->chao = &chao_unit.task;
    steps(61);
    CHECK_LOG("%s", "");
    steps(1);
    CHECK_LOG("sound %d;", SE_WORKING);
    motion.frame = 0.05F;
    steps(2);
    CHECK_INT(WORK->mode, 6);
    CHECK_FLOAT(motion.frame, 0.0F);
    busy = 1;
    WORK->timer = 0;
    steps(1);
    CHECK_LOG("sound %d;", SE_WORKING);
    CHECK_INT(motion.shake_x, 0x1000);
    CHECK_INT(motion.shake_z, 0x1900);
    CHECK_INT(drive_asked, 3);
    steps(19);
    CHECK_LOG("%s", "");
    steps(1);
    CHECK_LOG("sound %d;", SE_WORKING);
    busy = 0;
    steps(1);
    CHECK_LOG("remove;save;");
    CHECK_INT(WORK->mode, 7);
    busy = 1;
    steps(1);
    CHECK_INT(drive_asked, 5);
    CHECK_INT(motion.shake_x, 22 * 0x1000);
    busy = 0;
    steps(1);
    CHECK_INT(WORK->mode, 8);
}

TEST(a_put_gives_up_on_a_stuck_card)
{
    int mode;

    for (mode = 6; mode <= 7; mode++) {
        begin(VMS_PUTTING, mode);
        busy = 1;
        steps(1801);
        CHECK_INT(WORK->mode, mode);
        steps(1);
        CHECK_LOG("notice %d;", NOTICE_FAILED);
        CHECK_INT(WORK->mode, 100);
    }
}

TEST(a_finished_put_flashes_the_screen)
{
    int i, flashes = 0;
    Uint32 *texture = &vms_monitor_materials[SCREEN_MATERIAL].attr_texId;

    begin(VMS_PUTTING, 8);
    *texture = 1;
    motion.shake_x = 7;
    steps(61);
    CHECK_LOG("%s", "");
    steps(1);
    CHECK_INT(WORK->mode, 9);
    CHECK(strncmp(world_log, "sound ", 6) == 0);
    CHECK(strstr(world_log, "vib") != NULL);
    for (i = 0; WORK->submode == VMS_PUTTING && i < 1000; i++) {
        Uint32 was = *texture;

        steps(1);
        if (*texture == 2 && was == 1) {
            flashes++;
            CHECK_LOG("sound %d;", SE_FLASH);
        }
    }
    CHECK_INT(flashes, 3);
    CHECK_INT(*texture, 1);
    CHECK_INT(WORK->tick, 0);
    CHECK_INT(motion.shake_x, 0);
    ENDED();
    check_ended();
}

TEST(it_shakes_as_it_draws)
{
    begin(VMS_IDLE, 0);
    WORK->ang.y = 0x4000;
    motion.shake_x = 0x4000;
    vms_draw(SELF);
    CHECK_VEC(drawn[0].at, 10.1F, 20.05F, 30.0F, 1e-5F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.5F, 1e-5F);
    motion.shake_x = 0;
    motion.shake_z = 0x4000;
    steps(1);
    CHECK_VEC(drawn[1].at, 10.0F, 20.05F, 30.1F, 1e-5F);
    CHECK_INT(registers, 1);
    CHECK_POPPED();
}

TEST(a_card_s_type_byte_may_have_its_top_bit_set)
{
    Uint8 type;
    int i;

    for (i = 0; i < 128; i++) {
        type = i;
        CHECK_INT(card_admit_type(&type), i <= CHAO_EGG || i == CHAO_PARTNER);
        CHECK_INT(type, i);
        type = i + 128;
        CHECK_INT(card_admit_type(&type), i <= CHAO_EGG || i == CHAO_PARTNER);
        CHECK_INT(type, i);
    }
}
