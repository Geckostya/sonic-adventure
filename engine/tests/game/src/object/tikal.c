/* src/object/tikal.c: Tikal's hints */
#include "check.h"

#include "src/object/same_place.h"

#include "object/tikal.c"

#include "src/object/objects.h"

static struct task light;
static Float light_scale, light_alpha;
static NJS_POINT3 moved_to;
static Float moved_by;
static int flashes;
static Bool nothing_to_say;
static int picked_row;
static struct script_pages last_shown;
static int blocks;
static Bool no_memory;

struct task *tikal_light_create(struct task *parent, struct task **holder,
                                NJS_POINT3 *origin)
{
    CHECK_PTR(holder, &TIKAL(parent)->light);
    CHECK_PTR(origin, &TIKAL(parent)->pos);
    say("light;");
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
    flashes++;
}

void tikal_light_move_toward(NJS_POINT3 *pos, NJS_POINT3 *to, Float distance)
{
    moved_to = *to;
    moved_by = distance;
}

Float point_distance_squared(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float dx = to->x - from->x;
    Float dy = to->y - from->y;
    Float dz = to->z - from->z;

    return (dx * dx) + (dy * dy) + (dz * dz);
}

Bool script_pick(int row, struct script_pages *pick)
{
    picked_row = row;
    pick->voice = 77;
    return !nothing_to_say;
}

void script_show(struct script_pages *pick)
{
    say("show;");
    last_shown = *pick;
}

void message_set_shown(Uint8 *shown)
{
    *shown = 1;
}

void message_cut(void)
{
    say("cut;");
}

void marker_draw(NJS_POINT3 *pos, Float size)
{
    CHECK_FLOAT(size, 4.0F);
    say("marker;");
}

void *heap_alloc(int size)
{
    if (no_memory) {
        return NULL;
    }
    blocks++;
    return calloc(1, (size_t)size);
}

void player_set_look_task(Uint8 player, struct task *task, NJS_POINT3 *offset)
{
    CHECK_PTR(offset, NULL);
    say("look %d;", player);
}

void player_clear_look(Uint8 player)
{
    say("look away %d;", player);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    say("held %d;", se);
    return 0;
}

void sound_stop_id(int id)
{
    say("quiet;");
}

void njPrintColor(Uint32 c)
{
    say("color %x;", (unsigned)c);
}

#define LIGHT_WORK TIKAL(SELF)

static void begin(void)
{
    world_begin();
    memset(&units[0].body, 0, sizeof units[0].body);
    SELF->extra = NULL;
    place(&LIGHT_WORK->pos, 10.0F, 20.0F, 30.0F);
    LIGHT_WORK->row = 4.0F;
}

/* have player 0 this far from the place */
static void stand(Float distance)
{
    place(&PLAYER(0)->pos, 10.0F + distance, 20.0F, 30.0F);
}

static void started(void)
{
    begin();
    stand(100.0F);
    tikal_init(SELF);
    world_log[0] = 0;
}

static void steps(int count)
{
    while (count-- > 0) {
        SELF->step(SELF);
    }
}

TEST(a_placed_hint_starts_once_near)
{
    begin();
    stand(200.0F);
    tikal_init(SELF);
    CHECK_INT(picked_row, 4);
    CHECK(SELF->step == NULL);
    CHECK_LOG("");
    CHECK_INT(blocks, 1);
    stand(199.0F);
    LIGHT_WORK->mode = 7;
    tikal_init(SELF);
    CHECK_LOG("light;");
    CHECK_INT(blocks, 1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_RISE);
    CHECK_INT(LIGHT_WORK->submode, TIKAL_PLACED);
    CHECK_INT(LIGHT_WORK->timer, 60);
    CHECK_FLOAT(light_scale, 0.0F);
    CHECK_FLOAT(light_alpha, 0.0F);
    CHECK(SELF->step == tikal_step);
    CHECK(SELF->destructor == tikal_destroy);
    CHECK_VEC(*(NJS_POINT3 *)SELF->extra, 10.0F, 20.0F, 30.0F, 0.0F);
    SELF->destructor(SELF);
    CHECK_LOG("quiet;");
}

TEST(with_nothing_to_say_only_the_editor_starts_it)
{
    begin();
    stand(10.0F);
    nothing_to_say = TRUE;
    tikal_init(SELF);
    CHECK(SELF->step == NULL);
    CHECK_LOG("");
    edit_mode = TRUE;
    tikal_init(SELF);
    CHECK_LOG("marker;");
    editing = TRUE;
    tikal_init(SELF);
    CHECK(SELF->step == tikal_step);
    CHECK_LOG("light;");
}

TEST(it_does_not_start_out_of_range_or_laid_out_otherwise)
{
    begin();
    stand(10.0F);
    leaves = TRUE;
    tikal_init(SELF);
    CHECK(SELF->step == NULL);
    leaves = FALSE;
    same_place = 0;
    tikal_init(SELF);
    CHECK(SELF->step == NULL);
    CHECK_PTR(tikal_hint_create(NULL, 0), NULL);
    CHECK_INT(made, 1);
}

TEST(it_rises_20_in_60_steps)
{
    started();
    steps(1);
    CHECK_NEAR(light_scale, 4.0F / 60.0F, 1e-6F);
    CHECK_NEAR(light_alpha, 0.8F / 60.0F, 1e-6F);
    CHECK_NEAR(LIGHT_WORK->pos.y, 20.0F + (20.0F / 60.0F), 1e-5F);
    steps(58);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_RISE);
    steps(1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_WAIT);
    CHECK_FLOAT(light_scale, 4.0F);
    CHECK_FLOAT(light_alpha, 0.8F);
    CHECK_NEAR(LIGHT_WORK->pos.y, 20.0F + (20.0F * 59.0F / 60.0F), 1e-3F);
}

TEST(leaving_stops_the_rise_and_the_wait)
{
    started();
    leaves = TRUE;
    steps(1);
    CHECK_INT(LIGHT_WORK->timer, 60);
    LIGHT_WORK->mode = TIKAL_WAIT;
    stand(0.0F);
    steps(1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_WAIT);
}

TEST(it_speaks_to_a_player_within_15)
{
    started();
    LIGHT_WORK->mode = TIKAL_WAIT;
    LIGHT_WORK->alpha = 0.8F;
    stand(15.0F);
    steps(1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_WAIT);
    world_log[0] = 0;
    stand(14.9F);
    editing = TRUE;
    tikal_wait(SELF);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_WAIT);
    editing = FALSE;
    present[1] = TRUE;
    steps(1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_CIRCLE);
    CHECK_LOG("step children;stop 0;look 0;sound 6;show;");
    CHECK_FLOAT(light_scale, 4.0F);
    CHECK_FLOAT(light_alpha, 1.0F);
    CHECK_INT(last_shown.voice, 77);
    CHECK_INT(LIGHT_WORK->shown, 1);
}

TEST(a_circle_is_15_out_and_bobs)
{
    NJS_POINT3 pos;

    begin();
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 3.0F);
    tikal_place(&pos, 0);
    CHECK_VEC(pos, 1.0F, 7.0F, 18.0F, 1e-3F);
    tikal_place(&pos, 0x4000);
    CHECK_NEAR(pos.x, 16.0F, 1e-3F);
    CHECK_NEAR(pos.z, 3.0F, 1e-3F);
    tikal_place(&pos, 0x3000);
    CHECK_NEAR(pos.y, 9.5F, 1e-3F);
    tikal_place(&pos, 0x1000);
    CHECK_NEAR(pos.y, 8.25F, 1e-3F);
    tikal_place(&pos, 0x9000);
    CHECK_NEAR(pos.y, 4.5F, 1e-3F);
}

TEST(it_circles_until_the_message_ends)
{
    NJS_POINT3 to;

    started();
    LIGHT_WORK->mode = TIKAL_CIRCLE;
    LIGHT_WORK->shown = 1;
    steps(2);
    CHECK_INT(LIGHT_WORK->phase, 2 * 0x2b7);
    tikal_place(&to, 2 * 0x2b7);
    CHECK_VEC(moved_to, to.x, to.y, to.z, 0.0F);
    CHECK_FLOAT(moved_by, 1.0F);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_CIRCLE);
    world_log[0] = 0;
    LIGHT_WORK->shown = 0;
    steps(1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_LEAVE);
    CHECK_INT(LIGHT_WORK->timer, 240);
    CHECK_FLOAT(LIGHT_WORK->speed, 1.0F);
    CHECK_LOG("step children;look away 0;held 721;");
}

static void leaving(int kind)
{
    started();
    LIGHT_WORK->submode = kind;
    LIGHT_WORK->mode = TIKAL_LEAVE;
    LIGHT_WORK->timer = 240;
    LIGHT_WORK->speed = 1.0F;
    stand(0.0F);
}

TEST(it_leaves_faster_and_higher)
{
    leaving(TIKAL_PLACED);
    LIGHT_WORK->pos.y = 50.0F;
    steps(1);
    CHECK_NEAR(LIGHT_WORK->speed, 1.0791667F, 1e-6F);
    CHECK_FLOAT(moved_by, LIGHT_WORK->speed);
    CHECK_NEAR((int)LIGHT_WORK->phase, 750, 1);
    CHECK_FLOAT(moved_to.y, 50.5F);
    CHECK_NEAR(moved_to.x, 10.0F + (15.0F * njSin(LIGHT_WORK->phase)), 1e-3F);
    CHECK_NEAR(moved_to.z, 30.0F + (15.0F * njCos(LIGHT_WORK->phase)), 1e-3F);
    CHECK_INT(flashes, 1);
    steps(1);
    CHECK_INT(flashes, 1);
    CHECK_NEAR((int)LIGHT_WORK->phase, 750 + 805, 2);
    steps(1);
    CHECK_INT(flashes, 2);
}

TEST(a_placed_hint_rests_then_starts_over)
{
    leaving(TIKAL_PLACED);
    steps(239);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_LEAVE);
    world_log[0] = 0;
    steps(1);
    CHECK_INT(flashes, 120);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_REST);
    CHECK_INT(LIGHT_WORK->timer, 300);
    CHECK_LOG("step children;quiet;destroy children;");
    place(&LIGHT_WORK->pos, 500.0F, 500.0F, 500.0F);
    steps(300);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_REST);
    CHECK_FLOAT(LIGHT_WORK->pos.x, 500.0F);
    world_log[0] = 0;
    steps(1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_RISE);
    CHECK_VEC(LIGHT_WORK->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_LOG("step children;light;");
}

TEST(with_no_room_to_keep_its_place_it_starts_where_it_is)
{
    no_memory = TRUE;
    started();
    CHECK_PTR(SELF->extra, NULL);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_RISE);
    LIGHT_WORK->mode = TIKAL_REST;
    LIGHT_WORK->timer = 0;
    LIGHT_WORK->pos.x = 50.0F;
    steps(1);
    CHECK_INT(LIGHT_WORK->mode, TIKAL_RISE);
    CHECK_FLOAT(LIGHT_WORK->pos.x, 50.0F);
}

TEST(a_bosss_hint_ends_as_it_leaves)
{
    leaving(TIKAL_BOSS);
    steps(239);
    world_log[0] = 0;
    steps(1);
    CHECK_LOG("step children;destroy;");
}

TEST(the_editor_warns_of_the_rows_it_uses)
{
    started();
    editing = TRUE;
    steps(1);
    CHECK_LOG("color ffff0000;print 16 Don't EDIT!;print 17 Don't EDIT!;"
              "print 18 Don't EDIT!;print 19 Don't EDIT!;"
              "print 20 Don't EDIT!;color ffc0c0c0;print 21 <-MessageID;"
              "step children;");
}

/* a boss's hint */

static struct task *boss;
static struct script_page pages[2];

static void boss_begin(void)
{
    begin();
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 3.0F);
    boss = tikal_hint_create(pages, 55);
    world_log[0] = 0;
}

static void boss_steps(int count)
{
    while (count-- > 0) {
        boss->step(boss);
    }
}

TEST(a_bosss_hint_starts_beside_the_player)
{
    boss_begin();
    CHECK_PTR(boss, &MADE(0)->task);
    CHECK_INT(MADE(0)->level, 3);
    CHECK(boss->step == tikal_hint_step);
    CHECK_VEC(TIKAL(boss)->pos, 1.0F, 7.0F, 18.0F, 1e-3F);
    CHECK_PTR(TIKAL(boss)->hint.pages, pages);
    CHECK_INT(TIKAL(boss)->hint.voice, 55);
    CHECK_INT(TIKAL(boss)->hint.flag, -1);
    CHECK_INT(TIKAL(boss)->submode, TIKAL_BOSS);
    CHECK_FLOAT(light_scale, 0.0F);
    CHECK_FLOAT(light_alpha, 0.0F);
    CHECK_PTR(tikal_hint_task, boss);
}

TEST(a_bosss_hint_grows_then_speaks)
{
    boss_begin();
    boss_steps(22);
    CHECK_INT(TIKAL(boss)->mode, TIKAL_HINT_SHOW);
    CHECK_NEAR(light_scale, 22.0F / 6.0F, 1e-4F);
    CHECK_NEAR(light_alpha, 22.0F / 24.0F, 1e-4F);
    CHECK_INT(TIKAL(boss)->phase, 22 * 0x2b7);
    CHECK_FLOAT(moved_by, 1.0F);
    world_log[0] = 0;
    boss_steps(1);
    CHECK_LOG("step children;show;");
    CHECK_INT(TIKAL(boss)->mode, TIKAL_HINT_CIRCLE);
    CHECK_FLOAT(light_scale, 4.0F);
    CHECK_FLOAT(light_alpha, 1.0F);
    CHECK_INT(last_shown.voice, 55);
}

TEST(a_hint_ended_early_fades_unheard)
{
    int count = 0;

    boss_begin();
    boss_steps(3);
    tikal_hint_end();
    CHECK_INT(TIKAL(boss)->mode, TIKAL_HINT_FADE);
    boss_steps(1);
    CHECK_NEAR(light_scale, 2.0F / 6.0F, 1e-5F);
    CHECK_NEAR(light_alpha, 2.0F / 24.0F, 1e-5F);
    CHECK_INT(TIKAL(boss)->phase, 4 * 0x2b7);
    tikal_hint_end();
    CHECK_INT(TIKAL(boss)->mode, TIKAL_HINT_FADE);
    while (strstr(world_log, "destroy;") == NULL) {
        boss_steps(1);
        count++;
    }
    CHECK(count == 2 || count == 3);
}

TEST(a_fade_ends_on_either_the_scale_or_the_alpha)
{
    boss_begin();
    TIKAL(boss)->mode = TIKAL_HINT_FADE;
    TIKAL(boss)->scale = 3.0F;
    TIKAL(boss)->alpha = 0.01F;
    boss_steps(1);
    CHECK_LOG("step children;destroy;");
    TIKAL(boss)->scale = 0.1F;
    TIKAL(boss)->alpha = 0.9F;
    boss_steps(1);
    CHECK_LOG("step children;destroy;");
}

TEST(a_fade_to_just_nothing_goes_on)
{
    boss_begin();
    TIKAL(boss)->mode = TIKAL_HINT_FADE;
    TIKAL(boss)->scale = HINT_SCALE_STEP;
    TIKAL(boss)->alpha = 0.9F;
    boss_steps(1);
    CHECK_LOG("step children;");
    CHECK_FLOAT(light_scale, 0.0F);
    TIKAL(boss)->scale = 3.0F;
    TIKAL(boss)->alpha = HINT_ALPHA_STEP;
    boss_steps(1);
    CHECK_LOG("step children;");
    CHECK_FLOAT(light_alpha, 0.0F);
}

TEST(a_hint_ended_as_it_speaks_is_cut)
{
    boss_begin();
    TIKAL(boss)->mode = TIKAL_HINT_CIRCLE;
    tikal_hint_end();
    CHECK_LOG("cut;");
    CHECK_INT(TIKAL(boss)->mode, TIKAL_HINT_CIRCLE);
    TIKAL(boss)->mode = TIKAL_HINT_LEAVE;
    tikal_hint_end();
    CHECK_LOG("");
}

TEST(an_ended_hint_is_forgotten)
{
    boss_begin();
    boss->destructor(boss);
    CHECK_LOG("quiet;");
    TIKAL(boss)->mode = TIKAL_HINT_CIRCLE;
    tikal_hint_end();
    CHECK_LOG("");
    boss_begin();
    no_tasks = TRUE;
    CHECK_PTR(tikal_hint_create(pages, 1), NULL);
    CHECK_PTR(tikal_hint_task, NULL);
}
