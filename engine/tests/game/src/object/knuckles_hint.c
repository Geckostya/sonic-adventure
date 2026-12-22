/* src/object/knuckles_hint.c: the light that leads Knuckles to a piece */
#include "check.h"

#include "object/common.h"
/* on the host a pointer moves the work's fields, so the test says whether
 * they lie in the same places */
static int same_place = 1;
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) same_place

#include "object/knuckles_hint.c"

#include "src/object/objects.h"

static struct task light;
static Float light_scale, light_alpha;
static Bool a_piece = TRUE;
static NJS_POINT3 piece_at = {1.0F, 2.0F, 3.0F};
static NJS_POINT3 moved_to;
static struct script_pages shown;

struct task *tikal_light_create(struct task *parent, struct task **holder,
                                NJS_POINT3 *origin)
{
    CHECK_PTR(parent, SELF);
    CHECK_PTR(holder, &HINT(SELF)->light);
    CHECK_PTR(origin, &HINT(SELF)->pos);
    return &light;
}

void tikal_light_set(struct task *task, Float scale, Float alpha)
{
    CHECK_PTR(task, &light);
    light_scale = scale;
    light_alpha = alpha;
}

void tikal_light_flash(struct task *task)
{
    CHECK_PTR(task, &light);
    say("flash;");
}

void tikal_light_move_toward(NJS_POINT3 *pos, NJS_POINT3 *to, Float distance)
{
    CHECK_PTR(pos, &HINT(SELF)->pos);
    CHECK_FLOAT(distance, 3.2F);
    moved_to = *to;
    say("move;");
}

Bool knuckles_nearest_piece(NJS_POINT3 *from, NJS_POINT3 *pos, Float *distance)
{
    CHECK_PTR(from, &HINT(SELF)->pos);
    *pos = piece_at;
    return a_piece;
}

Float point_distance_squared(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float dx = to->x - from->x;
    Float dy = to->y - from->y;
    Float dz = to->z - from->z;

    return (dx * dx) + (dy * dy) + (dz * dz);
}

void script_show(struct script_pages *pick)
{
    say("show;");
    shown = *pick;
}

void player_set_look_task(Uint8 player, struct task *task, NJS_POINT3 *offset)
{
    CHECK_PTR(task, SELF);
    CHECK_PTR(offset, NULL);
    say("look %d;", player);
}

void player_clear_look(Uint8 player)
{
    say("look away %d;", player);
}

static void begin(void)
{
    world_begin();
    character = CHARACTER_KNUCKLES;
    memset(&units[0].body, 0, sizeof units[0].body);
    place(&HINT(SELF)->pos, 10.0F, 20.0F, 30.0F);
    knuckles_hint_init(SELF);
}

/* have the point 5 above player 0 this far from the light */
static void stand(Float distance)
{
    place(&PLAYER(0)->pos, 10.0F + distance, 15.0F, 30.0F);
}

static void step(void)
{
    SELF->step(SELF);
}

TEST(it_starts_dark)
{
    begin();
    CHECK_INT(HINT(SELF)->mode, KNUCKLES_HINT_WAIT);
    CHECK_FLOAT(light_scale, 4.0F);
    CHECK_FLOAT(light_alpha, 0.0F);
    CHECK(SELF->step == knuckles_hint_step);
    CHECK_PTR(SELF->draw, NULL);
    CHECK_LOG("");
    SELF->destructor(SELF);
}

TEST(a_work_laid_out_otherwise_does_nothing)
{
    same_place = 0;
    begin();
    CHECK(SELF->step == NULL);
}

/* @bug: the kill's step is overwritten */
TEST(for_another_character_the_kill_is_undone)
{
    begin();
    character = CHARACTER_SONIC;
    knuckles_hint_init(SELF);
    CHECK_LOG("placement kill;");
    CHECK(SELF->step == knuckles_hint_step);
    editing = TRUE;
    knuckles_hint_init(SELF);
    CHECK_LOG("");
}

TEST(it_brightens_near_and_dims_far)
{
    int i;

    begin();
    stand(100.0F);
    step();
    CHECK_FLOAT(light_alpha, 0.03F);
    step();
    CHECK_FLOAT(light_alpha, 0.06F);
    stand(100.5F);
    step();
    CHECK_NEAR(light_alpha, 0.03F, 1e-6F);
    for (i = 0; i < 3; i++) {
        step();
    }
    CHECK_FLOAT(light_alpha, 0.0F);
    stand(50.0F);
    for (i = 0; i < 40; i++) {
        step();
    }
    CHECK_FLOAT(light_alpha, 1.0F);
    CHECK_INT(HINT(SELF)->mode, KNUCKLES_HINT_WAIT);
    CHECK_INT(leave_asks, 46);
}

TEST(reached_it_calls)
{
    begin();
    stand(8.0F);
    step();
    CHECK_INT(HINT(SELF)->mode, KNUCKLES_HINT_WAIT);
    CHECK_INT(hints_used, 0);
    world_log[0] = 0;
    stand(7.9F);
    step();
    CHECK_INT(HINT(SELF)->mode, KNUCKLES_HINT_CALL);
    CHECK_INT(HINT(SELF)->timer, 102);
    CHECK_INT(hints_used, 1);
    CHECK_LOG("step children;show;");
    CHECK_INT(shown.voice, VOICE_CALL);
    CHECK_INT(shown.flag, -1);
    CHECK_INT(shown.pages[0].steps, 60);
    CHECK_PTR(shown.pages[1].text, NULL);
}

#ifdef SA_US
TEST(it_calls_in_each_language)
{
    static const char *const calls[5] = {
        "\a\x82\xb1\x82\xc1\x82\xbf\x82\xe6\x81I", "\aThis way!", "\aPar ici!",
        "\a\xa1Por aqu\xed!", "\aHier entlang!"};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        us_language_8c754bfc = i;
        stand(0.0F);
        step();
        CHECK_STR(shown.pages[0].text, calls[i]);
        CHECK_INT(shown.pages[0].steps, 60);
        CHECK_PTR(shown.pages[1].text, NULL);
    }
}
#endif

TEST(the_editor_holds_the_call)
{
    begin();
    editing = TRUE;
    stand(0.0F);
    step();
    CHECK_INT(HINT(SELF)->mode, KNUCKLES_HINT_WAIT);
    CHECK_INT(hints_used, 0);
}

TEST(calling_it_circles_for_102_steps)
{
    int i;

    begin();
    stand(0.0F);
    step();
    step();
    CHECK_INT(HINT(SELF)->phase, 0x1000);
    CHECK_NEAR(HINT(SELF)->pos.x, 10.0F + 0.765367F, 1e-4F);
    CHECK_NEAR(HINT(SELF)->pos.z, 30.0F + 1.847759F, 1e-4F);
    CHECK_FLOAT(HINT(SELF)->pos.y, 20.0F);
    for (i = 0; i < 15; i++) {
        step();
    }
    /* sixteen steps make a circle */
    CHECK_NEAR(HINT(SELF)->pos.x, 10.0F, 1e-3F);
    CHECK_NEAR(HINT(SELF)->pos.z, 30.0F, 1e-3F);
    for (i = 0; i < 85; i++) {
        step();
    }
    CHECK_INT(HINT(SELF)->mode, KNUCKLES_HINT_CALL);
    world_log[0] = 0;
    step();
    CHECK_INT(HINT(SELF)->mode, KNUCKLES_HINT_LEAD);
    CHECK_INT(HINT(SELF)->timer, 180);
    CHECK_LOG("step children;sound 747;look 0;");
}

TEST(it_leads_to_the_nearest_piece_for_180_steps)
{
    int i;

    begin();
    HINT(SELF)->mode = KNUCKLES_HINT_LEAD;
    HINT(SELF)->timer = 180;
    for (i = 0; i < 179; i++) {
        step();
        CHECK_LOG("step children;flash;move;");
    }
    CHECK_VEC(moved_to, 1.0F, 2.0F, 3.0F, 0.0F);
    step();
    CHECK_LOG("step children;flash;move;look away 0;placement kill;");
}

TEST(with_no_piece_left_it_ends_still_looked_at)
{
    begin();
    HINT(SELF)->mode = KNUCKLES_HINT_LEAD;
    HINT(SELF)->timer = 180;
    a_piece = FALSE;
    step();
    CHECK_LOG("step children;flash;placement kill;");
}
