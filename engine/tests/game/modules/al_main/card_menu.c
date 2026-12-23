/* modules/al_main/card_menu.c: the menus that take from a card and put on
 * one, their parts, and the previews of the cards' Chao */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/card_menu.c"
#undef rand

#include "src/object/objects.h"

struct card_menu_drive card_menu_drives[CARD_DRIVES];
Bool garden_camera_fixed;
Sint32 alife_paused;
Uint32 pad_press_repeat[4];
static PDS_PERIPHERAL pads[4];
PDS_PERIPHERAL *per_info[4] = {&pads[0], &pads[1], &pads[2], &pads[3]};
struct task_work *camera_work;
static struct task_work camera;
static int sprites, sprite_image[4];
static NJS_SPRITE sprite_seen[4];
static struct alife_chao chao;
static struct chao record;
static Bool alloc_fails;
static NJS_OBJECT body;
static NJS_MOTION first_motion, next_motion;
static struct chao_motion_entry table[2];
static const char *drawn_by;

int card_drives_start(void)
{
    say("start;");
    return 1;
}

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    if (sprites < 4) {
        sprite_image[sprites] = n;
        sprite_seen[sprites] = *sp;
    }
    sprites++;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    note_draw(object);
    drawn_by = "simple object";
}

void draw_action_link(NJS_ACTION_LINK *link, Float ratio)
{
    note_draw(link->object);
    CHECK_PTR(link->motionlink->motion[0], &first_motion);
    CHECK_PTR(link->motionlink->motion[1], &next_motion);
    CHECK_FLOAT(link->motionlink->frame[0], 2.0F);
    CHECK_FLOAT(link->motionlink->frame[1], 3.0F);
    CHECK_FLOAT(ratio, 0.25F);
    drawn_by = "link";
}

void njSimpleActionLink(NJS_ACTION_LINK *link, Float ratio)
{
    draw_action_link(link, ratio);
    drawn_by = "simple link";
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    note_draw(object);
    CHECK_PTR(motion, &first_motion);
    CHECK_FLOAT(frame, 2.0F);
    drawn_by = "motion";
}

void njSimpleDrawMotion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    draw_motion(object, motion, frame);
    drawn_by = "simple motion";
}

/* the icon's node lies 10 up in the first motion, and 30 up in the next */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, NULL);
    CHECK_INT(node, NODE_ICON);
    CHECK_FLOAT(frame, action->motion == &first_motion ? 2.0F : 3.0F);
    njUnitMatrix(out);
    njTranslate(out, 0.0F, action->motion == &first_motion ? 10.0F : 30.0F,
                0.0F);
    return TRUE;
}

int alife_chao_alloc(struct task *task, struct chao *of)
{
    if (alloc_fails) {
        return 0;
    }
    chao.record = of;
    task->motion = (struct task_motion *)&chao;
    return 1;
}

/* the menu's own task at SELF, in mode, with the cursor at 0 */
static void begin(int menu_mode, int mode)
{
    int i;

    world_begin();
    memset(&card_menu, 0, sizeof card_menu);
    memset(card_menu_drives, 0, sizeof card_menu_drives);
    memset(pads, 0, sizeof pads);
    memset(pad_press_repeat, 0, sizeof pad_press_repeat);
    memset(&camera, 0, sizeof camera);
    memset(&chao, 0, sizeof chao);
    memset(&record, 0, sizeof record);
    for (i = 0; i < CARD_DRIVES; i++) {
        card_menu_drives[i].chao.type = CHAO_NOTHING;
        card_menu_drives[i].egg.type = CHAO_NOTHING;
    }
    camera_work = &camera;
    card_menu.mode = menu_mode;
    card_menu.held = &record;
    card_menu_cursor_steps = 0;
    WORK->mode = mode;
    WORK->timer = 0;
    WORK->tick = 0;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    place(&WORK->scl, 0.0F, 0.0F, 0.0F);
    alloc_fails = FALSE;
    frame_step = 0;
    made = 1;
    draws = sprites = 0;
    drawn_by = "none";
    world_log[0] = 0;
    DICE(0.75);
}

/* step SELF count times, and leave what the last step logs, but for its
 * children's */
static void steps(void (*step)(struct task *), int count)
{
    char *at;

    while (count--) {
        world_log[0] = 0;
        step(SELF);
    }
    at = strstr(world_log, "step children;");
    if (at != NULL) {
        memmove(at, at + 14, strlen(at + 14) + 1);
    }
}

TEST(a_menu_starts_with_its_parts)
{
    int take;

    for (take = 0; take < 2; take++) {
        struct task *menu;
        int i;

        begin(0, 0);
        for (i = 0; i < CARD_DRIVES; i++) {
            place(&card_drive_positions[i], i, 2.0F * i, 3.0F);
            card_drive_angles[i] = 100 * i;
        }
        place(&card_button_positions[5], 50.0F, 60.0F, 0.0F);
        place(&card_notice_pos, 7.0F, 8.0F, 9.0F);
        card_menu.failed = TRUE;
        (take ? card_menu_take_create : card_menu_put_create)();
        CHECK_INT(card_menu.failed, FALSE);
        CHECK_INT(card_menu.mode, take ? CARD_MENU_TAKE : CARD_MENU_PUT);
        CHECK_INT(card_menu.message, take ? MESSAGE_TAKE : MESSAGE_PUT);
        card_menu.open = card_menu.closing = card_menu.chosen =
            card_menu.placed = TRUE;
        card_menu.cursor = 7;
        card_menu.record = &record;
        menu = &MADE(0)->task;
        world_log[0] = 0;
        menu->step(menu);
        CHECK_LOG("start;sound %d;", SE_MENU_OPEN);
        CHECK(strstr(world_log, "kill;") == NULL);
        CHECK_INT(card_menu.open | card_menu.closing | card_menu.chosen |
                      card_menu.placed | card_menu.cursor | card_menu.failed,
                  0);
        CHECK_PTR(card_menu.record, NULL);
        CHECK_INT(garden_camera_fixed, TRUE);
        CHECK_INT(alife_paused, 1);
        CHECK_INT(stub_calls("pad_disable_player"), take + 1);
        CHECK_PTR(menu->step, take ? card_menu_take_step : card_menu_put_step);
        /* the menu, 8 drives, 6 buttons, a panel, and the take's cursor */
        CHECK_INT(made, 1 + 1 + 8 + 6 + 1 + take);
        CHECK_VEC(MADE(1 + 7)->task.work->pos, 7.0F, 14.0F, 3.0F, 0.0F);
        CHECK_INT(MADE(1 + 7)->task.work->ang.y, 700);
        CHECK_INT(MADE(1 + 7)->task.work->tick, 7);
        CHECK_VEC(MADE(1 + 13)->task.work->pos, 50.0F, 60.0F, 0.0F, 0.0F);
        CHECK_INT(MADE(1 + 13)->task.work->tick, 5);
        CHECK_VEC(MADE(1 + 14)->task.work->pos, 7.0F, 8.0F, 9.0F, 0.0F);
        menu->destructor(menu);
    }
}

TEST(a_menu_opens_and_closes)
{
    static void (*const menus[2])(struct task *) = {card_menu_take_step,
                                                    card_menu_put_step};
    int i;

    for (i = 0; i < 2; i++) {
        begin(i, MENU_OPENING);
        pads[0].press = PDD_DGT_TB;
        steps(menus[i], 61);
        CHECK_INT(card_menu.open, FALSE);
        steps(menus[i], 1);
        CHECK_INT(card_menu.open, TRUE);
        CHECK_INT(WORK->mode, MENU_CHOOSING);
        steps(menus[i], 1);
        CHECK_INT(WORK->mode, MENU_CLOSING);
        CHECK_INT(card_menu.closing, FALSE);
        steps(menus[i], 1);
        CHECK_INT(card_menu.closing, TRUE);
        CHECK_INT(card_menu.open, FALSE);
        CHECK_INT(card_menu.chosen | card_menu.placed, 0);
        steps(menus[i], 121);
        CHECK(strstr(world_log, "kill;") == NULL);
        steps(menus[i], 1);
        CHECK_LOG("kill;");
        CHECK_INT(stub_calls("card_drives_take_changes") > 0, 1);
    }
}

/* where a press of button takes the cursor from slot from */
static int moved(int menu, int from, Uint32 button)
{
    begin(menu, MENU_CHOOSING);
    card_menu.cursor = from;
    card_menu_cursor_steps = 11;
    pad_press_repeat[0] = button;
    steps(menu == CARD_MENU_TAKE ? card_menu_take_step : card_menu_put_step, 1);
    CHECK_LOG("sound %d;",
              menu == CARD_MENU_TAKE ? SE_TAKE_CURSOR : SE_PUT_CURSOR);
    CHECK_INT(card_menu_cursor_steps, 0);
    return card_menu.cursor;
}

TEST(the_cursor_stays_among_the_slots)
{
    int i;

    for (i = 0; i < 16; i++) {
        int row = i % 4, column = i / 4;

        CHECK_INT(moved(CARD_MENU_TAKE, i, PDD_DGT_KU), i - (row != 0));
        CHECK_INT(moved(CARD_MENU_TAKE, i, PDD_DGT_KD), i + (row != 3));
        CHECK_INT(moved(CARD_MENU_TAKE, i, PDD_DGT_KL), i - 4 * (column != 0));
        CHECK_INT(moved(CARD_MENU_TAKE, i, PDD_DGT_KR), i + 4 * (column != 3));
        CHECK_INT(moved(CARD_MENU_PUT, i, PDD_DGT_KU), i - 2 * (row >= 2));
        CHECK_INT(moved(CARD_MENU_PUT, i, PDD_DGT_KD), i + 2 * (row < 2));
        CHECK_INT(moved(CARD_MENU_PUT, i, PDD_DGT_KL), i - 4 * (column != 0));
        CHECK_INT(moved(CARD_MENU_PUT, i, PDD_DGT_KR), i + 4 * (column != 3));
    }
}

TEST(the_cursor_waits_between_presses)
{
    begin(CARD_MENU_TAKE, MENU_CHOOSING);
    pad_press_repeat[0] = PDD_DGT_KD;
    steps(card_menu_take_step, 11);
    CHECK_INT(card_menu.cursor, 0);
    steps(card_menu_take_step, 1);
    CHECK_INT(card_menu.cursor, 1);
    steps(card_menu_take_step, 11);
    CHECK_INT(card_menu.cursor, 1);
    begin(CARD_MENU_PUT, MENU_CHOOSING);
    card_menu_cursor_steps = 10000;
    steps(card_menu_put_step, 3);
    CHECK_INT(card_menu_cursor_steps, 10000);
}

TEST(a_take_chooses_a_slot_that_holds_something)
{
    begin(CARD_MENU_TAKE, MENU_CHOOSING);
    pads[0].press = PDD_DGT_TA;
    card_menu.cursor = 10;
    steps(card_menu_take_step, 1);
    CHECK_LOG("sound %d;", SE_CARD_NOTICE);
    CHECK_INT(WORK->mode, MENU_CHOOSING);
    card_menu.cursor = 11;
    steps(card_menu_take_step, 1);
    CHECK_LOG("sound %d;", SE_CARD_NOTICE);
    card_menu_drives[5].egg.type = CHAO_EGG;
    steps(card_menu_take_step, 1);
    CHECK_LOG("sound %d;", SE_SLOT_FULL);
    CHECK_PTR(card_menu.record, &card_menu_drives[5].egg);
    CHECK_INT(card_menu.chosen, TRUE);
    CHECK_INT(WORK->mode, MENU_CLOSING);
    WORK->mode = MENU_CHOOSING;
    card_menu.cursor = 10;
    card_menu_drives[5].chao.type = CHAO_CHILD;
    steps(card_menu_take_step, 1);
    CHECK_PTR(card_menu.record, &card_menu_drives[5].chao);
}

/* a put of type at drive 5, whose card holds chao and egg */
static Bool places(int type, int kept_chao, int kept_egg, Bool present)
{
    begin(CARD_MENU_PUT, MENU_CHOOSING);
    record.type = type;
    pads[0].press = PDD_DGT_TA;
    card_menu.cursor = 10;
    card_menu_drives[5].present = present;
    card_menu_drives[5].chao.type = kept_chao;
    card_menu_drives[5].egg.type = kept_egg;
    steps(card_menu_put_step, 1);
    CHECK_INT(WORK->mode, card_menu.placed ? MENU_CLOSING : MENU_CHOOSING);
    return card_menu.placed;
}

TEST(a_put_needs_the_slot_of_its_kind_empty)
{
    CHECK(places(CHAO_RUN, CHAO_NOTHING, CHAO_EGG, TRUE));
    CHECK_LOG("%s", "");
    CHECK(!places(CHAO_RUN, CHAO_CHILD, CHAO_NOTHING, TRUE));
    CHECK_LOG("sound %d;", SE_SLOT_FULL);
    CHECK(places(CHAO_EGG, CHAO_CHILD, CHAO_NOTHING, TRUE));
    CHECK(!places(CHAO_EGG, CHAO_NOTHING, CHAO_EGG, TRUE));
    CHECK_LOG("sound %d;", SE_SLOT_FULL);
    CHECK(!places(CHAO_PARTNER, CHAO_NOTHING, CHAO_NOTHING, TRUE));
    CHECK_LOG("%s", "");
    CHECK(!places(CHAO_RUN, CHAO_NOTHING, CHAO_NOTHING, FALSE));
    CHECK_LOG("sound %d;", SE_HATCH);
}

/* B with the A that chooses skips the mode that sets closing, which the
 * station waits for */
TEST(a_choice_with_b_never_closes)
{
    begin(CARD_MENU_TAKE, MENU_OPENING);
    card_menu_drives[0].chao.type = CHAO_CHILD;
    steps(card_menu_take_step, 62);
    pads[0].press = PDD_DGT_TA | PDD_DGT_TB;
    steps(card_menu_take_step, 1);
    CHECK_INT(card_menu.chosen, TRUE);
    CHECK_INT(WORK->mode, MENU_CLOSED);
    pads[0].press = 0;
    steps(card_menu_take_step, 60);
    CHECK_LOG("kill;");
    CHECK_INT(card_menu.closing, FALSE);
    CHECK_INT(card_menu.open, TRUE);
    begin(CARD_MENU_PUT, MENU_CHOOSING);
    card_menu_drives[0].present = 1;
    pads[0].press = PDD_DGT_TA | PDD_DGT_TB;
    steps(card_menu_put_step, 2);
    CHECK_INT(card_menu.placed, TRUE);
    CHECK_INT(card_menu.closing, FALSE);
}

TEST(a_drive_grows_with_a_card)
{
    begin(CARD_MENU_PUT, DRIVE_SHOWN);
    card_menu_drive_init(SELF);
    CHECK_PTR(SELF->step, card_menu_drive_step);
    WORK->tick = 3;
    card_menu.cursor = 6;
    steps(card_menu_drive_step, 1);
    CHECK_FLOAT(WORK->scl.y, 0.0F);
    card_menu_drives[3].present = 1;
    steps(card_menu_drive_step, 1);
    CHECK_FLOAT(WORK->scl.x, 1.05F);
    CHECK_NEAR(WORK->scl.y, 0.21F, 1e-6F);
    card_menu.cursor = 8;
    steps(card_menu_drive_step, 50);
    CHECK_NEAR(WORK->scl.y, 0.8F, 1e-3F);
    card_menu.mode = CARD_MENU_TAKE;
    card_menu.cursor = 6;
    steps(card_menu_drive_step, 1);
    CHECK_FLOAT(WORK->scl.x, 0.8F);
    /* it ends at once as the menu closes, still large */
    card_menu.closing = TRUE;
    steps(card_menu_drive_step, 1);
    CHECK_LOG("%s", "");
    steps(card_menu_drive_step, 1);
    CHECK_LOG("kill;");
    CHECK(WORK->scl.y > 0.5F);
}

TEST(a_new_card_s_chao_shows)
{
    struct task_work *work;

    begin(CARD_MENU_TAKE, DRIVE_SHOWN);
    WORK->tick = 3;
    card_menu_drives[3].present = card_menu_drives[3].arrived = 1;
    steps(card_menu_drive_step, 1);
    CHECK_LOG("sound %d;", SE_MENU_OPEN);
    CHECK_INT(card_menu_drives[3].was_present, 1);
    CHECK_INT(made, 1);
    card_menu_drives[3].chao.type = CHAO_CHAOS;
    steps(card_menu_drive_step, 1);
    CHECK_INT(made, 2);
    work = MADE(0)->task.work;
    CHECK_VEC(work->pos, 10.0F, 20.65F, 30.3F, 1e-5F);
    CHECK_INT(work->tick, 6);
    CHECK_INT(card_menu_drives[3].chao.unk_17a, 1);
    CHECK_PTR(MADE(0)->task.step, preview_init);
}

TEST(some_records_get_no_preview)
{
    begin(CARD_MENU_TAKE, 0);
    record.type = CHAO_NOTHING;
    CHECK_PTR(card_menu_preview_create(&record), NULL);
    record.type = CHAO_PARTNER;
    CHECK_PTR(card_menu_preview_create(&record), NULL);
    CHECK_INT(record.unk_17a, 0);
    record.type = CHAO_EGG;
    CHECK_PTR(card_menu_preview_create(&record), NULL);
    CHECK_INT(made, 1);
    record.type = CHAO_CHILD;
    CHECK(card_menu_preview_create(&record) != NULL);
    alloc_fails = TRUE;
    CHECK_PTR(card_menu_preview_create(&record), NULL);
    no_tasks = TRUE;
    CHECK_PTR(card_menu_preview_create(&record), NULL);
}

/* the egg drive 0 draws for a record's flags */
static const void *egg_shown(int flags)
{
    begin(CARD_MENU_TAKE, DRIVE_SHOWN);
    card_menu.cursor = 5;
    WORK->scl.y = 0.05F;
    card_menu_drives[0].egg.type = CHAO_EGG;
    card_menu_drives[0].egg.flags = flags;
    drive_draw(WORK);
    CHECK_INT(draws, 1);
    CHECK_VEC(drawn[0].at, 10.0F, 20.1F, 30.2F, 1e-5F);
    CHECK_NEAR(drawn[0].x.x, 0.005F, 1e-7F);
    CHECK_POPPED();
    return drawn[0].what;
}

TEST(a_drive_shows_its_egg_s_coat)
{
    CHECK_PTR(egg_shown(0), &alife_egg_object);
    CHECK_PTR(egg_shown(CHAO_GOLD | CHAO_PAL), &alife_gold_egg_object);
    CHECK_PTR(egg_shown(CHAO_PAL | CHAO_BEGG), &alife_pal_egg_object);
    CHECK_PTR(egg_shown(CHAO_BEGG), &alife_begg_egg_object);
}

TEST(a_drive_draws_in_the_camera_s_frame)
{
    begin(CARD_MENU_TAKE, DRIVE_SHOWN);
    place(&camera.pos, 100.0F, 0.0F, 0.0F);
    camera.ang.y = 0x4000;
    WORK->scl.y = 1.0F;
    card_menu.cursor = 1;
    drive_draw(WORK);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &card_drive_object);
    CHECK_VEC(drawn[0].at, 130.0F, 20.0F, -10.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.13F, 0.0F, 1e-6F);
    CHECK_PTR(drawn[1].what, &card_panel_object);
    CHECK_VEC(drawn[1].at, 129.99F, 20.65F, -10.0F, 1e-4F);
    CHECK_POPPED();
}

/* the parts that fade with the menu */
TEST(each_part_fades_in_and_out)
{
    static void (*const parts[3])(struct task *) = {
        card_menu_button_step, card_menu_cursor_step, card_menu_panel_step};
    int i;

    for (i = 0; i < 3; i++) {
        begin(CARD_MENU_TAKE, PART_HIDDEN);
        steps(parts[i], 10);
        CHECK_INT(WORK->mode, PART_HIDDEN);
        CHECK_INT(sprites, 0);
        card_menu.open = TRUE;
        steps(parts[i], 1);
        CHECK_INT(sprites, 0);
        steps(parts[i], 1);
        CHECK_FLOAT(WORK->scl.z, 0.05F);
        CHECK_INT(sprites, 0);
        steps(parts[i], 2);
        CHECK(sprites > 0);
        steps(parts[i], 20);
        CHECK_INT(WORK->mode, PART_SHOWN);
        CHECK_FLOAT(WORK->scl.z, 1.0F);
        card_menu.open = FALSE;
        steps(parts[i], 20);
        CHECK_LOG("%s", "");
        steps(parts[i], 3);
        CHECK_LOG("kill;");
    }
}

TEST(a_button_and_the_cursor_draw_in_place)
{
    begin(CARD_MENU_TAKE, PART_SHOWN);
    card_menu.open = TRUE;
    WORK->tick = 4;
    WORK->scl.z = 1.0F;
    steps(card_menu_button_step, 1);
    CHECK_INT(sprite_image[0], 4);
    CHECK_FLOAT(sprite_seen[0].p.x, 10.0F);
    CHECK_FLOAT(sprite_seen[0].p.y, 20.0F);
    CHECK_INT(sprite_seen[0].ang, 0);
    place(&card_cursor_positions[9], 90.0F, 91.0F, 0.0F);
    card_menu.cursor = 9;
    steps(card_menu_cursor_step, 1);
    CHECK_INT(sprite_image[1], CURSOR_SPRITE);
    CHECK_FLOAT(sprite_seen[1].p.x, 90.0F);
    CHECK_FLOAT(sprite_seen[1].p.y, 91.0F);
    CHECK_INT(sprite_seen[1].ang, NJM_DEG_ANG(30));
    frame_step = 1;
    steps(card_menu_cursor_step, 1);
    CHECK_INT(sprites, 2);
}

TEST(the_panel_shows_its_message)
{
    begin(CARD_MENU_TAKE, PART_SHOWN);
    card_menu.open = TRUE;
    WORK->scl.z = 0.5F;
    card_menu.message = 3;
    card_message_offsets[3] = -20.0F;
    card_message_parts[3][0] = 8;
    card_message_parts[3][1] = -1;
    steps(card_menu_panel_step, 1);
    CHECK_INT(draws, 2);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_NEAR(drawn[0].y.y, 0.06F, 1e-6F);
    CHECK_VEC(drawn[1].at, 0.0F, -0.49F, -5.5F, 1e-5F);
    CHECK_NEAR(drawn[1].y.y, 0.225F, 1e-6F);
    CHECK_INT(sprites, 1);
    CHECK_INT(sprite_image[0], 8);
    CHECK_FLOAT(sprite_seen[0].p.x, 350.0F);
    CHECK_FLOAT(sprite_seen[0].p.y, 90.0F);
    CHECK_FLOAT(sprite_seen[0].sy, 0.75F);
    card_message_parts[3][1] = 9;
    steps(card_menu_panel_step, 1);
    CHECK_INT(sprites, 3);
    CHECK_INT(sprite_image[2], 9);
    CHECK_POPPED();
}

TEST(a_notice_shows_a_while)
{
    struct task *notice;
    int i;

    begin(CARD_MENU_TAKE, 0);
    place(&card_notice_pos, 7.0F, 8.0F, 9.0F);
    card_message_parts[4][0] = 5;
    card_message_parts[4][1] = 6;
    card_menu_notice_create(4);
    notice = &MADE(0)->task;
    CHECK_VEC(notice->work->pos, 7.0F, 8.0F, 9.0F, 0.0F);
    world_log[0] = 0;
    notice->step(notice);
    CHECK_LOG("sound %d;", SE_CARD_NOTICE);
    for (i = 0; notice->work->mode == PART_FADING_IN; i++) {
        notice->step(notice);
    }
    CHECK(i == 20 || i == 21);
    CHECK_INT(sprite_image[0], 5);
    CHECK_INT(sprite_image[1], 6);
    for (i = 0; notice->work->mode == PART_SHOWN; i++) {
        notice->step(notice);
    }
    CHECK_INT(i, 152);
    CHECK_LOG("%s", "");
    for (i = 0; world_log[0] == 0; i++) {
        notice->step(notice);
    }
    CHECK(i == 20 || i == 21);
    CHECK_LOG("kill;");
    CHECK_POPPED();
}

/* a preview's Chao in SELF's task */
static void begin_preview(int mode)
{
    begin(CARD_MENU_TAKE, mode);
    SELF->motion = (struct task_motion *)&chao;
    chao.record = &record;
    chao.motion.table = table;
    chao.motion.next = 1;
    chao.motion.frame = 2.0F;
    chao.motion.next_frame = 3.0F;
    chao.motion.ratio = 0.25F;
    chao.shape.model = &body;
    chao.scale = 0.2F;
    chao.flags = CHAO_SHAPE_SHOWN;
    table[0].motion = &first_motion;
    table[1].motion = &next_motion;
    table[1].blend = 0.5F;
    table[1].end = 3;
    place(&WORK->scl, 2.0F, 3.0F, 9.0F);
    WORK->submode = 0;
}

TEST(a_preview_is_glad_under_the_cursor)
{
    begin_preview(PREVIEW_IDLE);
    WORK->tick = 4;
    steps(preview_step, 1);
    CHECK_INT(chao.motion.id, 5);
    CHECK_INT(chao.motion.flags & MOTION_NEW, MOTION_NEW);
    steps(preview_step, 3);
    CHECK_INT(WORK->mode, PREVIEW_IDLE);
    card_menu.cursor = 4;
    steps(preview_step, 1);
    CHECK_LOG("sound %d;", SE_PREVIEW_CALL);
    CHECK_INT(WORK->mode, PREVIEW_GLAD);
    chao.icon.symbol.state = chao.icon.ball.state = 2;
    steps(preview_step, 1);
    CHECK_INT(chao.motion.id, 6);
    CHECK_INT(chao.icon.kind, ICON_GLAD_1);
    CHECK_INT(chao.icon.symbol.state | chao.icon.ball.state, 0);
    CHECK_INT(chao.icon.timer, 90);
    steps(preview_step, 3);
    CHECK_INT(WORK->mode, PREVIEW_GLAD);
    card_menu.cursor = 5;
    steps(preview_step, 1);
    CHECK_INT(WORK->mode, PREVIEW_IDLE);
    CHECK_INT(chao.last_mode, PREVIEW_GLAD);
    DICE(0.5);
    card_menu.cursor = 4;
    steps(preview_step, 2);
    CHECK_LOG("sound %d;", SE_PREVIEW_CALL_2);
}

TEST(a_preview_goes_with_the_menu_or_its_record)
{
    begin_preview(PREVIEW_IDLE);
    steps(preview_step, 5);
    CHECK_LOG("%s", "");
    card_menu.closing = TRUE;
    steps(preview_step, 1);
    CHECK_LOG("kill;");
    card_menu.closing = FALSE;
    record.type = CHAO_NOTHING;
    steps(preview_step, 1);
    CHECK_LOG("kill;");
    preview_destroy(SELF);
    CHECK_INT(stub_calls("fun_0c9002ac"), 1);
}

/* what draws a preview of a record with flags */
static const char *shown_by(int flags, Bool blend)
{
    begin_preview(PREVIEW_IDLE);
    record.flags = flags;
    chao.motion.flags = blend ? MOTION_BLEND : 0;
    preview_draw(WORK, &chao);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &body);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_VEC(drawn[0].x, 0.4F, 0.0F, 0.0F, 1e-6F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.6F, 0.0F, 1e-6F);
    CHECK_INT(chao.name_alpha, 255);
    CHECK_POPPED();
    return drawn_by;
}

TEST(a_coat_draws_with_its_environment)
{
    CHECK_STR(shown_by(0, FALSE), "simple motion");
    CHECK_STR(shown_by(CHAO_JEWEL | CHAO_BEGG, FALSE), "motion");
    CHECK_STR(shown_by(CHAO_GOLD, FALSE), "motion");
    CHECK_STR(shown_by(CHAO_PAL | CHAO_BEGG, FALSE), "simple motion");
    CHECK_FLOAT(chao.icon.pos.y, 10.0F);
    CHECK_STR(shown_by(0, TRUE), "simple link");
    CHECK_STR(shown_by(CHAO_JEWEL | CHAO_BEGG, TRUE), "link");
    CHECK_STR(shown_by(CHAO_PAL, TRUE), "link");
    CHECK_STR(shown_by(CHAO_GOLD | CHAO_BEGG, TRUE), "simple link");
    CHECK_FLOAT(chao.icon.pos.y, 15.0F);
}

TEST(a_preview_s_blend_gives_way)
{
    begin_preview(PREVIEW_IDLE);
    chao.motion.flags = MOTION_BLEND;
    preview_draw(WORK, &chao);
    CHECK_FLOAT(chao.motion.ratio, 0.75F);
    CHECK_INT(chao.motion.flags, MOTION_BLEND);
    chao.motion.ratio = 0.25F;
    table[1].blend = 0.8F;
    preview_draw(WORK, &chao);
    CHECK_FLOAT(chao.motion.ratio, 0.0F);
    CHECK_INT(chao.motion.flags, MOTION_CHANGED);
    CHECK_FLOAT(chao.motion.frame, 3.0F);
    CHECK_INT(chao.motion.current, 1);
    CHECK_INT(chao.motion.end, 3);
    CHECK_FLOAT(chao.motion.rate, 1.0F);
}

TEST(a_hidden_preview_shows_only_its_name)
{
    begin_preview(PREVIEW_IDLE);
    chao.flags = 0;
    preview_draw(WORK, &chao);
    CHECK_INT(draws, 0);
    CHECK_INT(stub_calls("chao_name_step"), 1);
    frame_step = 1;
    chao.flags = CHAO_SHAPE_SHOWN;
    preview_draw(WORK, &chao);
    CHECK_INT(draws, 0);
    CHECK_INT(stub_calls("chao_name_step"), 1);
    CHECK_INT(stub_calls("alife_squash_step"), 2);
    frame_step = 0;
    chao.flags = CHAO_SHAPE_SHOWN | CHAO_IN_COCOON;
    preview_draw(WORK, &chao);
    CHECK_INT(draws, 1);
    CHECK_INT(stub_calls("alife_icon_step"), 0);
}

static NJS_MATERIAL coat[CHAO_NODES][2];
static NJS_MODEL coat_models[CHAO_NODES];
static NJS_OBJECT coat_nodes[CHAO_NODES];

/* the coat's texture for a record of flags and jewel */
static int coated(int flags, int jewel)
{
    static const int covered[14] = COAT_NODES;
    int i, j, texture = 0;

    begin_preview(7);
    memset(coat, 0, sizeof coat);
    for (i = 0; i < CHAO_NODES; i++) {
        coat_models[i].mats = coat[i];
        coat_models[i].nbMat = 2;
        coat_nodes[i].model = &coat_models[i];
        chao.shape.objects[i] = &coat_nodes[i];
    }
    record.flags = flags | CHAO_GROWTH_DUE;
    record.jewel = jewel;
    record.h_pos = 0.25F;
    record.v_pos = 0.5F;
    record.growth = 0.75F;
    chao.flags = CHAO_SHOW_NAME | CHAO_IN_COCOON | CHAO_SHAPE_SHOWN;
    preview_init(SELF);
    CHECK_PTR(SELF->step, preview_step);
    CHECK_INT(WORK->mode, PREVIEW_IDLE);
    CHECK_INT(chao.flags, CHAO_SHAPE_SHOWN);
    CHECK_INT(record.flags, flags);
    CHECK_FLOAT(chao.scale, 0.2F);
    CHECK_FLOAT(chao.h_pos, 0.25F);
    CHECK_FLOAT(chao.v_pos, 0.5F);
    CHECK_FLOAT(chao.growth, 0.75F);
    texture = coat[1][0].attr_texId;
    for (i = 0; i < CHAO_NODES; i++) {
        Bool in = FALSE;

        for (j = 0; covered[j] != -1; j++) {
            in |= covered[j] == i;
        }
        for (j = 0; j < 2; j++) {
            CHECK_INT(coat[i][j].attr_texId, in ? texture : 0);
            CHECK_INT(coat[i][j].attrflags,
                      in && texture ? NJD_FLAG_USE_ENV : 0);
        }
    }
    return texture;
}

TEST(a_preview_wears_its_coat)
{
    CHECK_INT(coated(0, 2), 0);
    CHECK_INT(coated(CHAO_JEWEL | CHAO_GOLD, 0), 217);
    CHECK_INT(coated(CHAO_JEWEL, 1), 218);
    CHECK_INT(coated(CHAO_JEWEL, 3), 220);
    CHECK_INT(coated(CHAO_JEWEL, 4), 217);
    CHECK_INT(coated(CHAO_GOLD | CHAO_PAL, 2), 158);
    CHECK_INT(coated(CHAO_PAL, 2), 161);
}
