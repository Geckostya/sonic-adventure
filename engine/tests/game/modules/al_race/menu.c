/* modules/al_race/menu.c: the race's menus, their slots, icons and models */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/menu.c"
#undef rand

#include "src/object/objects.h"

static struct {
    int icon;
    Float depth;
    NJS_SPRITE sprite;
    Float color[4];
} icons[16];
static int shown, glints, stage_act;
static Float color[4];
static NJS_POINT3 glint;
static Bool full;

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float depth, Uint32 attr)
{
    CHECK(shown < 16);
    icons[shown].icon = n;
    icons[shown].depth = depth;
    icons[shown].sprite = *sprite;
    memcpy(icons[shown].color, color, sizeof color);
    shown++;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    color[0] = a;
    color[1] = r;
    color[2] = g;
    color[3] = b;
}

/* the camera's frame lies 100 off along x */
int race_camera_to_world(NJS_POINT3 *out, NJS_POINT3 *point)
{
    out->x = point->x + 100.0F;
    out->y = point->y;
    out->z = point->z;
    return 1;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void sparkle_create_glint(NJS_POINT3 *pos, Float x, Float y)
{
    glint = *pos;
    glints++;
}

void *heap_calloc(int count, int size)
{
    static struct task *slots[MENU_SLOTS];

    CHECK_INT(count * size, sizeof slots);
    memset(slots, 0xa5, sizeof slots);
    return full ? NULL : slots;
}

void heap_free(void *block)
{
    CHECK_PTR(block, menu_slots);
    say("free;");
}

static void begin(void)
{
    world_begin();
    made = 1;
    shown = draws = 0;
    CHECK(menu_slots_create() != NULL);
}

/* step slot's task count times, with look before each */
static struct task_work *step(int slot, int look, int count)
{
    struct task *task = menu_slots[slot];

    while (count--) {
        CHECK_INT(menu_slot_look(slot, look), 1);
        shown = draws = 0;
        task->step(task);
        CHECK_POPPED();
    }
    return task->work;
}

TEST(the_slots_come_and_go)
{
    int i;

    /* before there are slots, all is refused */
    CHECK_INT(menu_slots_empty(), 0);
    CHECK_INT(menu_slot_look(0, LOOK_RED), 0);
    menu_slots_clear();
    menu_slots_free();
    menu_show_modes();
    menu_show_courses(0);
    menu_show_gardens();
    menu_show_entry();
    menu_show_start();
    full = TRUE;
    CHECK_PTR(menu_slots_create(), NULL);
    full = FALSE;
    CHECK_INT(made, 1);
    begin();
    CHECK_INT(menu_slots_empty(), 1);
    CHECK_INT(menu_slot_look(11, LOOK_RED), 0);
    menu_show_modes();
    CHECK_INT(menu_slots_empty(), 0);
    CHECK_INT(menu_slot_look(4, LOOK_RED), 1);
    CHECK_INT(menu_slots[4]->work->submode, LOOK_RED);
    menu_slots_clear();
    CHECK_LOG("destroy;destroy;destroy;destroy;destroy;");
    for (i = 0; i < MENU_SLOTS; i++) {
        CHECK_PTR(menu_slots[i], NULL);
    }
    menu_show_entry();
    menu_slots_free();
    CHECK_LOG("destroy;destroy;destroy;destroy;free;");
    CHECK_PTR(menu_slots, NULL);
}

/* what slot shows: its icon, or -1 less its model */
static int in_slot(int slot)
{
    struct task *task = menu_slots[slot];

    if (task == NULL) {
        return 99;
    }
    return task->step == menu_model_step ? -1 - task->work->tick
                                         : task->work->tick;
}

TEST(each_menu_fills_its_slots)
{
    begin();
    menu_show_modes();
    CHECK_INT(in_slot(0), 1);
    CHECK_INT(in_slot(1), 0);
    CHECK_INT(in_slot(4), 14);
    CHECK_INT(in_slot(5), 99);
    CHECK_VEC(menu_slots[3]->work->pos, 320.0F, 368.0F, 30.0F, 100.0F);
    world_log[0] = 0;
    menu_show_courses(0);
    CHECK_LOG("destroy;destroy;destroy;destroy;destroy;");
    CHECK_INT(in_slot(0), -1);
    CHECK_INT(in_slot(4), -5);
    CHECK_INT(in_slot(5), 17);
    CHECK_INT(in_slot(6), 15);
    CHECK_FLOAT(menu_slots[1]->work->pos.x, -1.7F);
    CHECK_FLOAT(menu_slots[4]->work->pos.y, 0.0F);
    menu_show_courses(1);
    CHECK_FLOAT(menu_slots[1]->work->pos.x, -3.0F);
    CHECK_FLOAT(menu_slots[4]->work->pos.y, 1.4F);
    menu_show_gardens();
    CHECK_INT(in_slot(0), -1 - DRIVE_MODEL);
    CHECK_INT(in_slot(1), 8);
    CHECK_INT(in_slot(5), 16);
    CHECK_FLOAT(menu_slots[2]->work->pos.x, 390.0F);
    menu_slots_clear();
    menu_show_entry();
    CHECK_INT(in_slot(0), 18);
    CHECK_INT(in_slot(3), 19);
    menu_show_start();
    CHECK_INT(in_slot(0), 20);
    menu_show_goal();
    CHECK_INT(in_slot(0), 21);
    menu_show_cool();
    CHECK_INT(in_slot(0), 22);
    menu_show_get();
    CHECK_INT(in_slot(0), 23);
    CHECK_FLOAT(menu_slots[0]->work->pos.y, 240.0F);
}

TEST(a_task_that_can_t_be_made_leaves_the_old_in_the_slot)
{
    struct task *old;

    begin();
    menu_show_start();
    old = menu_slots[0];
    no_tasks = TRUE;
    menu_show_goal();
    /* destroyed, but its slot still names it */
    CHECK_LOG("destroy;");
    CHECK_PTR(menu_slots[0], old);
    CHECK_PTR(menu_model_create(0, course_at, &menu_slots[1]), NULL);
    CHECK_PTR(menu_panel_create(&menu_slots[1]), NULL);
    menu_spin_create(0, &WORK->pos);
}

/* an icon's color in a look, and its depth */
static void looks(int look, Float red, Float green, Float blue, Float depth)
{
    step(0, look, 1);
    CHECK_INT(shown, 1);
    CHECK_FLOAT(icons[0].color[0], 1.0F);
    CHECK_FLOAT(icons[0].color[1], red);
    CHECK_FLOAT(icons[0].color[2], green);
    CHECK_FLOAT(icons[0].color[3], blue);
    CHECK_FLOAT(icons[0].depth, depth);
    CHECK_INT(menu_slots[0]->work->submode, LOOK_PLAIN);
}

TEST(an_icon_wears_its_look_for_a_step)
{
    begin();
    menu_show_modes();
    looks(LOOK_PLAIN, 1.0F, 1.0F, 1.0F, -2.0F);
    CHECK_INT(icons[0].icon, 1);
    CHECK_FLOAT(icons[0].sprite.p.x, 320.0F);
    CHECK_FLOAT(icons[0].sprite.p.y, 180.0F);
    CHECK_PTR(icons[0].sprite.tlist, &dat_0cbc089c);
    looks(LOOK_RED, 1.0F, 0.6F, 0.6F, -2.0F);
    looks(LOOK_BACK, 1.0F, 1.0F, 1.0F, -45.0F);
    looks(LOOK_YELLOW, 1.0F, 1.0F, 0.5F, -2.0F);
    looks(LOOK_PULSE, 1.0F, 1.0F, 1.0F, -1.9F);
    looks(LOOK_PULSE_YELLOW, 1.0F, 1.0F, 0.5F, -1.9F);
    looks(LOOK_RAISED, 1.0F, 1.0F, 1.0F, -2.0F);
    looks(99, 1.0F, 1.0F, 1.0F, -2.0F);
    menu_slots[0]->work->tick = FIRST_WINDOW_ICON;
    step(0, LOOK_PLAIN, 1);
    CHECK_PTR(icons[0].sprite.tlist, &alife_window_texlist);
    frame_step = 1;
    step(0, LOOK_PLAIN, 1);
    CHECK_INT(shown, 0);
}

TEST(an_icon_pulses_and_settles)
{
    struct task_work *work;

    begin();
    menu_show_modes();
    work = step(0, LOOK_RAISED, 1);
    CHECK_FLOAT(work->scl.x, 1.25F);
    step(0, LOOK_PLAIN, 1);
    CHECK_NEAR(work->scl.y, 1.2F, 1e-5F);
    step(0, LOOK_PLAIN, 9);
    CHECK_FLOAT(work->scl.x, 1.0F);
    CHECK_FLOAT(work->scl.y, 1.0F);
    work->ang.x = 0x4000;
    step(0, LOOK_PULSE, 1);
    CHECK_NEAR(work->scl.x, 1.25F, 1e-4F);
    CHECK_INT(work->ang.x, 0x4000 + NJM_DEG_ANG(4));
    work->ang.x = 0xc000;
    step(0, LOOK_PULSE_YELLOW, 1);
    CHECK_NEAR(work->scl.y, 1.0F, 1e-4F);
}

TEST(a_hidden_icon_stays_so)
{
    begin();
    menu_show_modes();
    step(0, LOOK_HIDDEN, 1);
    CHECK_INT(shown, 0);
    CHECK_INT(menu_slots[0]->work->submode, LOOK_HIDDEN);
    menu_show_courses(0);
    step(0, LOOK_HIDDEN, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(menu_slots[0]->work->submode, LOOK_HIDDEN);
}

TEST(a_task_gone_empties_only_its_own_slot)
{
    struct task *task, *other;
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        if (i) {
            menu_show_courses(0);
        } else {
            menu_show_modes();
        }
        task = menu_slots[0];
        other = menu_slots[1];
        step(0, LOOK_GONE, 1);
        CHECK_LOG("destroy;");
        CHECK_PTR(menu_slots[0], NULL);
        /* a slot that keeps another loses this one */
        menu_slots[0] = other;
        task->step(task);
        CHECK_LOG("destroy;");
        CHECK_PTR(menu_slots[0], other);
        CHECK_INT(shown + draws, 0);
    }
}

TEST(a_popped_icon_opens_shows_and_fades)
{
    struct task_work *work;
    int i;

    begin();
    menu_show_start();
    menu_slot_look(0, LOOK_POP);
    work = menu_slots[0]->work;
    work->timer = 40;
    menu_slots[0]->step(menu_slots[0]);
    CHECK_FLOAT(work->scl.x, 0.1F);
    CHECK_INT(work->timer, 0);
    for (i = 0; work->mode != POP_FADE; i++) {
        CHECK(i < 100);
        shown = 0;
        menu_slots[0]->step(menu_slots[0]);
        CHECK_INT(work->submode, LOOK_POP);
        CHECK_INT(shown, 1);
    }
    CHECK_INT(i, 61);
    CHECK_FLOAT(work->scl.x, 1.0F);
    CHECK_FLOAT(work->scl.z, 1.0F);
    /* it fades past nothing, to -1 */
    for (i = 0; menu_slots[0] != NULL; i++) {
        CHECK(i < 100);
        shown = 0;
        menu_slots[0]->step(menu_slots[0]);
    }
    CHECK(i == 41 || i == 42);
    CHECK_LOG("destroy;");
}

TEST(a_model_stands_in_the_camera_s_frame)
{
    struct task_work *work;

    begin();
    menu_show_courses(0);
    work = step(3, LOOK_PLAIN, 1);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &dat_0cbce62c);
    CHECK_VEC(drawn[0].at, 105.0F, 1.4F, -13.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    work->ang.x = 0x4000;
    step(3, LOOK_PULSE, 1);
    CHECK_INT(work->ang.y, MODEL_TURN + NJM_DEG_ANG(2));
    CHECK_INT(work->ang.x, 0x4000 + NJM_DEG_ANG(3));
    CHECK_NEAR(work->scl.z, 1.25F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 1.25F, 0.0F, 1e-4F);
    step(3, LOOK_PLAIN, 1);
    CHECK_INT(work->ang.y, MODEL_TURN + NJM_DEG_ANG(2));
    CHECK_NEAR(work->scl.x, 1.2F, 1e-4F);
    step(3, LOOK_PULSE_YELLOW, 1);
    CHECK_INT(work->ang.y, MODEL_TURN + NJM_DEG_ANG(2));
    step(3, LOOK_RED, 8);
    CHECK_INT(work->ang.y, MODEL_TURN);
    CHECK_VEC(work->scl, 1.0F, 1.0F, 1.0F, 0.0F);
    step(3, LOOK_RAISED, 1);
    CHECK_VEC(work->scl, 1.25F, 1.25F, 1.25F, 0.0F);
    step(3, LOOK_YELLOW, 1);
    CHECK_NEAR(work->scl.z, 1.2F, 1e-4F);
    work->ang.y = 0;
    step(3, LOOK_PLAIN, 1);
    CHECK_NEAR(drawn[0].x.x, 1.15F, 1e-4F);
}

TEST(the_panel_grows_behind)
{
    struct task *panel;
    int i;

    begin();
    menu_panel_close();
    CHECK_INT(menu_panel_open(), 1);
    CHECK_INT(menu_panel_open(), 0);
    CHECK_INT(made, 2);
    panel = menu_panel;
    panel->step(panel);
    CHECK_VEC(drawn[0].at, 100.0F, 0.5F, -56.5F, 1e-4F);
    CHECK_NEAR(panel->work->scl.x, 3.8F / 30, 1e-5F);
    CHECK_NEAR(panel->work->scl.y, 5.2F / 30, 1e-5F);
    for (i = 0; i < 31; i++) {
        panel->step(panel);
    }
    CHECK_FLOAT(panel->work->scl.x, 3.8F);
    CHECK_FLOAT(panel->work->scl.y, 5.2F);
    CHECK_POPPED();
    panel->work->submode = LOOK_HIDDEN;
    draws = 0;
    panel->step(panel);
    CHECK_INT(draws, 0);
    menu_panel_close();
    CHECK_LOG("destroy;");
    CHECK_PTR(menu_panel, NULL);
}

TEST(a_course_s_name_draws_without_a_task)
{
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        menu_draw_course(i);
        CHECK_INT(icons[i].icon, 3 + i);
        CHECK_FLOAT(icons[i].sprite.sx, 1.5F);
        CHECK_FLOAT(icons[i].color[2], 0.6F);
    }
    menu_draw_course(5);
    CHECK_INT(shown, 5);
    shown = 0;
    menu_draw_message();
    CHECK_INT(shown, 2);
    CHECK_INT(icons[0].icon, 24);
    CHECK_FLOAT(icons[1].sprite.p.x, 448.0F);
    shown = 0;
    menu_draw_drives();
    CHECK_INT(draws, 8);
    CHECK_PTR(drawn[7].what, &card_drive_object);
    CHECK_NEAR(drawn[7].y.y, 0.65F, 1e-5F);
    CHECK_INT(shown, 6);
    CHECK_INT(icons[5].icon, 31);
    CHECK_FLOAT(icons[5].sprite.p.y, 260.0F);
}

TEST(the_gardens_go_round)
{
    int i, kind = ENTRY_CARD;

    for (i = 0; i < 4; i++) {
        CHECK_INT(menu_garden_before(menu_garden_after(kind)), kind);
        kind = menu_garden_after(kind);
    }
    CHECK_INT(kind, ENTRY_CARD);
    CHECK_INT(menu_garden_after(ENTRY_CARD), GARDEN_STATION_SQUARE);
    CHECK_INT(menu_garden_after(GARDEN_STATION_SQUARE), GARDEN_MYSTIC_RUINS);
    CHECK_INT(menu_garden_after(50), ENTRY_CARD);
    CHECK_INT(menu_garden_before(50), GARDEN_MYSTIC_RUINS);
}

TEST(a_garden_shows_between_its_neighbours)
{
    begin();
    menu_draw_gardens(ENTRY_CARD);
    CHECK_INT(shown, 2);
    CHECK_INT(draws, 0);
    CHECK_INT(icons[0].icon, 10);
    CHECK_INT(icons[1].icon, 8);
    CHECK_FLOAT(icons[0].sprite.p.x, 65.0F);
    CHECK_FLOAT(icons[1].sprite.sx, 0.45F);
    shown = 0;
    menu_draw_gardens(GARDEN_STATION_SQUARE);
    CHECK_INT(draws, 1);
    CHECK_NEAR(drawn[0].at.x, 75.5F, 1e-4F);
    CHECK_INT(shown, 3);
    CHECK_INT(icons[0].icon, 9);
    CHECK_INT(icons[1].icon, 11);
    CHECK_FLOAT(icons[1].sprite.p.y, 320.0F);
    CHECK_FLOAT(icons[1].color[3], 0.5F);
    CHECK_INT(icons[2].icon, 8);
    CHECK_FLOAT(icons[2].sprite.p.y, 240.0F);
    CHECK_FLOAT(icons[2].color[0], 0.25F);
    CHECK_FLOAT(icons[2].depth, -45.0F);
    shown = draws = 0;
    menu_draw_gardens(GARDEN_MYSTIC_RUINS);
    CHECK_INT(draws, 0);
    CHECK_INT(icons[2].icon, 12);
    CHECK_INT(icons[3].icon, 9);
    shown = 0;
    menu_draw_gardens(GARDEN_EGG_CARRIER);
    CHECK_NEAR(drawn[0].at.x, 124.5F, 1e-4F);
    CHECK_INT(icons[1].icon, 13);
    CHECK_INT(icons[2].icon, 10);
    CHECK_INT(menu_garden_icon(ENTRY_CARD, 0), 5);
    CHECK_INT(menu_garden_icon(ENTRY_CARD, 1), 5);
}

TEST(a_sprite_draws_at_a_place)
{
    menu_draw_sprite_at(3.0F, 4.0F, 0.5F, 7);
    CHECK_INT(shown, 1);
    CHECK_INT(icons[0].icon, 7);
    CHECK_FLOAT(icons[0].sprite.p.x, 3.0F);
    CHECK_FLOAT(icons[0].sprite.p.y, 4.0F);
    CHECK_FLOAT(icons[0].sprite.sx, 0.5F);
    CHECK_FLOAT(icons[0].sprite.sy, 0.5F);
    CHECK_FLOAT(icons[0].depth, -1.8F);
    CHECK_FLOAT(icons[0].color[0], 1.0F);
    frame_step = 1;
    menu_draw_sprite_at(3.0F, 4.0F, 0.5F, 7);
    CHECK_INT(shown, 1);
}

TEST(a_course_s_model_spins_and_glints)
{
    static NJS_POINT3 at = {1.0F, 2.0F, 3.0F};
    struct task *task;
    int i;

    begin();
    DICE(0.75, 0.25, 0.5);
    stage_act = ACT_HALL + 1;
    menu_spin_create(-1, &at);
    menu_spin_create(5, &at);
    CHECK_INT(made, 1);
    for (i = 0; i < 5; i++) {
        menu_spin_create(i, &at);
        CHECK_PTR(VARS(MADE(i)->task.work)->object, menu_models[i]);
    }
    task = &MADE(2)->task;
    task->step(task);
    CHECK_PTR(drawn[0].what, menu_models[2]);
    CHECK_NEAR(drawn[0].at.y, 3.0F, 5e-3F);
    CHECK_NEAR(drawn[0].y.y, 2.7F, 1e-5F);
    CHECK_INT(task->work->ang.y, NJM_DEG_ANG(2));
    for (i = 0; i < 3; i++) {
        task->step(task);
    }
    CHECK_INT(glints, 0);
    task->step(task);
    CHECK_INT(glints, 1);
    CHECK_VEC(glint, 3.5F, 2.0F, 0.5F, 1e-4F);
    for (i = 0; i < 5; i++) {
        task->step(task);
    }
    CHECK_INT(glints, 2);
    frame_step = 1;
    draws = 0;
    task->step(task);
    CHECK_INT(draws, 0);
    stage_act = 0x500 + ACT_HALL;
    task->step(task);
    CHECK_LOG("destroy;");
}
