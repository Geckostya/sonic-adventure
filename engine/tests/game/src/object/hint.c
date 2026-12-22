/* src/object/hint.c: the hint box */
#include "check.h"

#include "src/object/same_place.h"

#include "object/hint.c"

#include "src/object/objects.h"

static Bool event;
static Bool nothing_to_say;
static struct script_page some_pages[2];
static int picked_row;
static struct script_pages last_shown;
static Uint8 *shown_flag;
static NJS_POINT3 marked_at;
static int blocks;
static int fail_at; /* the allocation that fails, from 1, or 0 for none */
static int allocations;
static Float ground = 5.0F;
static struct unit the_camera;
static NJS_MODEL box_model;
static NJS_MATERIAL box_mats[12];

Bool event_in_control(void)
{
    return event;
}

Bool script_pick(int row, struct script_pages *pick)
{
    picked_row = row;
    if (nothing_to_say) {
        return FALSE;
    }
    pick->pages = some_pages;
    pick->voice = 77;
    pick->flag = -1;
    return TRUE;
}

void script_show(struct script_pages *pick)
{
    say("show;");
    last_shown = *pick;
}

void message_set_shown(Uint8 *shown)
{
    shown_flag = shown;
    *shown = 1;
}

void marker_draw(NJS_POINT3 *pos, Float size)
{
    say("marker;");
    marked_at = *pos;
    CHECK_FLOAT(size, 7.0F);
}

Angle angle_arc_tan2(Float y, Float x)
{
    return (Angle)(atan2f(y, x) * (32768.0F / 3.14159265F));
}

Float point_distance_squared_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float dx = to->x - from->x;
    Float dz = to->z - from->z;

    return (dx * dx) + (dz * dz);
}

Float vector_unit(NJS_VECTOR *vector, NJS_VECTOR *out)
{
    *out = *vector;
    return njUnitVector(out);
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    return ground;
}

static void *allocate(int size)
{
    if (++allocations == fail_at) {
        return NULL;
    }
    blocks++;
    return calloc(1, (size_t)size);
}

void *heap_alloc(int size)
{
    return allocate(size);
}

void *heap_calloc(int count, int size)
{
    return allocate(count * size);
}

void heap_free(void *block)
{
    if (block != NULL) {
        blocks--;
        free(block);
    }
}

void player_set_look_point(Uint8 player, NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &HINT(SELF)->pos);
    say("look %d;", player);
}

void player_clear_look(Uint8 player)
{
    say("look away %d;", player);
}

Bool talk_add(void *id, NJS_POINT3 *pos, Angle *ang, Bool *active, Float radius,
              Sint32 flags)
{
    CHECK_PTR(id, SELF);
    CHECK_PTR(pos, &HINT(SELF)->pos);
    CHECK_PTR(ang, NULL);
    CHECK_PTR(active, &HINT(SELF)->talking);
    CHECK_FLOAT(radius, 25.0F);
    CHECK_INT(flags, 0);
    say("talk;");
    return TRUE;
}

void talk_remove(void *id)
{
    CHECK_PTR(id, SELF);
    say("no talk;");
}

void time_stop(void)
{
    say("time stop;");
}

void time_start(void)
{
    say("time start;");
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK(step == camera_step_work_view);
    CHECK_INT(adjust, 1);
    CHECK_INT(type, CAMERA_LOOK_AT);
    say("camera;");
}

void camera_restore(void)
{
    say("camera back;");
}

void njDrawModel(NJS_MODEL *model)
{
    note_draw(model);
}

void njEasyDrawModel(NJS_MODEL *model)
{
    note_draw(model);
}

static Bool second_picture;

int present_drawing(const struct task *task)
{
    return second_picture;
}

#define BOX HINT(SELF)
#define RECORD ((struct hint_extra *)SELF->extra)

/* a box at 10, 20, 30 that faces player 0 on its -x side */
static void begin(void)
{
    world_begin();
    collision_place = offsetof(struct hint_work, collision);
    SELF->extra = NULL;
    memset(&units[0].body, 0, sizeof units[0].body);
    place(&BOX->pos, 10.0F, 20.0F, 30.0F);
    BOX->row = 3.0F;
    their_records[0].consts.radius = 5.0F;
    hint_object[0].model = &box_model;
    box_model.mats = box_mats;
    box_model.nbMat = 12;
    box_model.r = 6.0F;
    box_mats[3].diffuse.color = 0x12345678;
    box_mats[11].attrflags = 0x55aa;
    box_mats[LAMP_MATERIAL].diffuse.color = 0xffffffff;
    unit_init(&the_camera);
    camera_work = &the_camera.body.work;
}

static void started(void)
{
    begin();
    hint_init(SELF);
    world_log[0] = 0;
}

/* have player 0 this far from the box, at an angle from its front */
static void stand(Float distance, Float degrees)
{
    Float turn = degrees * (3.14159265F / 180.0F);

    place(&PLAYER(0)->pos, 10.0F - (distance * cosf(turn)), 0.0F,
          30.0F + (distance * sinf(turn)));
}

static Uint32 lamp_color(void)
{
    return RECORD->model->mats[LAMP_MATERIAL].diffuse.color;
}

TEST(a_box_starts_with_its_message)
{
    begin();
    BOX->ang.y = 0x1234;
    hint_init(SELF);
    CHECK_INT(picked_row, 3);
    CHECK_INT(BOX->mode, HINT_WAIT);
    CHECK_INT(RECORD->home, 0x1234);
    CHECK_FLOAT(RECORD->base_y, 20.0F);
    CHECK_FLOAT(RECORD->ground_y, 5.0F);
    CHECK_FLOAT(RECORD->reach, 20.0F);
    CHECK_INT(BOX->pick->voice, 77);
    CHECK_PTR(BOX->pick->pages, some_pages);
    CHECK_INT(BOX->collision->kind, COLLISION_OBJECT);
    CHECK_INT(BOX->collision->count, 1);
    CHECK(SELF->step == hint_step);
    CHECK(SELF->draw == hint_draw);
    CHECK(SELF->destructor == hint_destroy);
    CHECK_LOG("");
}

TEST(its_model_is_a_copy_with_the_lamp_off)
{
    started();
    CHECK(RECORD->model != &box_model);
    CHECK(RECORD->model->mats != box_mats);
    CHECK_INT(RECORD->model->nbMat, 12);
    CHECK_INT(RECORD->model->mats[3].diffuse.color, 0x12345678);
    CHECK_FLOAT(RECORD->model->r, 6.0F);
    CHECK_INT(RECORD->model->mats[11].attrflags, 0x55aa);
    CHECK_INT(lamp_color(), 0xff000000);
    CHECK_INT(box_mats[LAMP_MATERIAL].diffuse.color, 0xffffffff);
}

TEST(with_no_player_its_reach_is_15)
{
    begin();
    present[0] = FALSE;
    hint_init(SELF);
    CHECK_FLOAT(RECORD->reach, 15.0F);
}

TEST(a_box_with_nothing_to_say_goes)
{
    begin();
    nothing_to_say = TRUE;
    hint_init(SELF);
    CHECK_LOG("destroy;");
    CHECK_INT(blocks, 0);
    CHECK(SELF->step == NULL);
}

TEST(a_box_with_no_room_frees_all_and_goes)
{
    for (fail_at = 1; fail_at <= 4; fail_at++) {
        begin();
        allocations = 0;
        hint_init(SELF);
        CHECK_LOG("destroy;");
        CHECK_INT(blocks, 0);
        CHECK(SELF->step == NULL);
    }
}

TEST(a_work_laid_out_otherwise_does_nothing)
{
    begin();
    same_place = 0;
    hint_init(SELF);
    CHECK(SELF->step == NULL);
    CHECK_LOG("");
}

TEST(while_editing_it_is_a_marker)
{
    begin();
    edit_mode = TRUE;
    hint_init(SELF);
    CHECK_LOG("marker;print 19 <-CAM Dist(def. 80.0);"
              "print 20 <-CAM Hight;print 21 <-Message ID;");
    CHECK_VEC(marked_at, 7.5F, 18.5F, 30.0F, 0.0F);
    CHECK(SELF->step == NULL);
}

TEST(it_wakes_for_a_player_near_in_front)
{
    started();
    stand(20.5F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_WAIT);
    CHECK_LOG("step children;");
    stand(19.5F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_NEAR);
    CHECK_LOG("look 0;sound 14;talk;step children;");
    CHECK(BOX->lamp != NULL);
    CHECK(BOX->lamp->step == hint_lamp_step);
}

TEST(its_front_is_30_degrees_each_way)
{
    static const struct {
        Float degrees;
        Bool wakes;
    } sides[] = {{29.0F, TRUE},   {-29.0F, TRUE}, {31.0F, FALSE},
                 {-31.0F, FALSE}, {90.0F, FALSE}, {180.0F, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        started();
        stand(10.0F, sides[i].degrees);
        hint_step(SELF);
        CHECK_INT(BOX->mode, sides[i].wakes ? HINT_NEAR : HINT_WAIT);
    }
}

/* the reach and the front hold their edges */
TEST(just_in_reach_and_just_in_front)
{
    started();
    stand(20.0F, 0.0F);
    CHECK(hint_aim_and_test_reach(SELF, 20.0F));
    RECORD->home = RECORD->aim - FACING;
    CHECK(hint_aim_and_test_reach(SELF, 20.0F));
    RECORD->home--;
    CHECK(!hint_aim_and_test_reach(SELF, 20.0F));
}

TEST(its_front_turns_with_its_home)
{
    begin();
    BOX->ang.y = 0x4000;
    hint_init(SELF);
    stand(10.0F, 90.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_NEAR);
}

TEST(in_an_event_it_neither_calls_nor_looks)
{
    started();
    event = TRUE;
    stand(10.0F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_WAIT);
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 0);
    CHECK_LOG("");
    event_flags[FLAG_HINTS_IN_EVENTS] = 1;
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_NEAR);
    CHECK_LOG("talk;step children;");
    stand(100.0F, 0.0F);
    hint_step(SELF);
    CHECK_LOG("no talk;step children;");
}

TEST(a_player_leaving_sends_it_home)
{
    started();
    stand(10.0F, 0.0F);
    hint_step(SELF);
    world_log[0] = 0;
    stand(29.0F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_NEAR);
    CHECK_LOG("step children;");
    stand(31.0F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_RETURN);
    CHECK_LOG("look away 0;no talk;step children;");
    CHECK(!((struct hint_lamp *)BOX->lamp->extra)->on);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_WAIT);
}

TEST(a_player_back_while_it_returns_wakes_it)
{
    started();
    BOX->mode = HINT_RETURN;
    BOX->ang.y = 0x3000;
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_RETURN);
    stand(10.0F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_NEAR);
}

TEST(a_turn_speeds_up_toward_its_aim)
{
    started();
    RECORD->aim = 0x2000;
    CHECK(!hint_turn_to_player(SELF));
    CHECK_INT(RECORD->turn, 78);
    CHECK_INT(BOX->ang.y, 78);
    CHECK(!hint_turn_to_player(SELF));
    CHECK_INT(RECORD->turn, 144);
    CHECK_INT(BOX->ang.y, 222);
    RECORD->turn = 0;
    BOX->ang.y = 0;
    RECORD->aim = -0x2000;
    CHECK(!hint_turn_to_player(SELF));
    CHECK_INT(RECORD->turn, -78);
    CHECK_INT(BOX->ang.y, -78);
}

TEST(a_turn_takes_the_short_way)
{
    started();
    BOX->ang.y = 0x7000;
    RECORD->aim = -0x7000;
    hint_turn_to_player(SELF);
    CHECK_INT(RECORD->turn, 78);
}

TEST(a_turn_within_20_degrees_is_done)
{
    started();
    RECORD->aim = 3700;
    CHECK(!hint_turn_to_player(SELF));
    RECORD->turn = 0;
    BOX->ang.y = 0;
    RECORD->aim = 3600;
    /* and with no speed to speak of it stops */
    CHECK(hint_turn_to_player(SELF));
    CHECK_INT(RECORD->turn, 0);
    CHECK_INT(BOX->ang.y, 0);
    RECORD->aim = 1000;
    RECORD->turn = 500;
    CHECK(hint_turn_to_player(SELF));
    CHECK_INT(RECORD->turn, 438);
    CHECK_INT(BOX->ang.y, 438);
}

TEST(a_turn_home_is_done_only_once_slow)
{
    started();
    RECORD->home = 1000;
    RECORD->turn = 500;
    CHECK(!hint_turn_home(SELF));
    CHECK_INT(BOX->ang.y, 438);
    BOX->ang.y = 0;
    RECORD->turn = 0;
    CHECK(hint_turn_home(SELF));
    CHECK_INT(BOX->ang.y, 0);
    RECORD->home = 0x2000;
    CHECK(!hint_turn_home(SELF));
    CHECK_INT(BOX->ang.y, 78);
}

/* the turn that eases a speed to just TURN_SLOW */
static int turn_to_slow(Angle speed)
{
    int turn;

    for (turn = 0; turn < TURN_CLOSE; turn++) {
        if (speed + TURN_EASE(speed, turn) == TURN_SLOW) {
            return turn;
        }
    }
    CHECK(!"no such turn");
    return 0;
}

TEST(a_turn_at_its_limits)
{
    started();
    RECORD->aim = TURN_CLOSE;
    CHECK(!hint_turn_to_player(SELF));
    RECORD->turn = TURN_SLOW;
    BOX->ang.y = 0;
    RECORD->aim = turn_to_slow(TURN_SLOW);
    CHECK(hint_turn_to_player(SELF));
    CHECK_INT(RECORD->turn, TURN_SLOW);
    BOX->ang.y = 0;
    RECORD->home = turn_to_slow(TURN_SLOW);
    CHECK(!hint_turn_home(SELF));
    CHECK_INT(RECORD->turn, TURN_SLOW);
    BOX->ang.y = 0;
    RECORD->turn = 0;
    RECORD->home = TURN_CLOSE;
    CHECK(!hint_turn_home(SELF));
    /* and back to a home of 0 */
    BOX->ang.y = 0x2000;
    RECORD->turn = 0;
    RECORD->home = 0;
    CHECK(!hint_turn_home(SELF));
    CHECK_INT(RECORD->turn, -78);
}

TEST(a_talk_turns_it_then_shows_its_message)
{
    started();
    stand(10.0F, 0.0F);
    hint_step(SELF);
    BOX->talking = TRUE;
    world_log[0] = 0;
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_TURN);
    CHECK_LOG("time stop;step children;");
    blocks = 0;
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_SPEAK);
    CHECK_LOG("show;camera;step children;");
    /* a new message took the old one's place */
    CHECK_INT(blocks, 0);
    CHECK_PTR(shown_flag, &BOX->shown);
    CHECK_INT(last_shown.voice, 77);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_SPEAK);
    CHECK_LOG("step children;");
    BOX->shown = 0;
    stand(100.0F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_WAIT);
    CHECK_LOG("look away 0;no talk;time start;camera back;step children;");
}

TEST(a_message_done_wakes_it_again_for_a_player_still_there)
{
    started();
    BOX->mode = HINT_SPEAK;
    stand(10.0F, 0.0F);
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_NEAR);
    CHECK_LOG("look away 0;no talk;look 0;sound 14;talk;time start;"
              "camera back;step children;");
}

TEST(it_does_not_speak_until_it_faces_the_player)
{
    started();
    BOX->mode = HINT_TURN;
    RECORD->aim = 0x2000;
    hint_step(SELF);
    CHECK_INT(BOX->mode, HINT_TURN);
    CHECK_LOG("step children;");
}

TEST(with_no_new_message_it_shows_the_last)
{
    struct script_pages *pick;

    started();
    pick = BOX->pick;
    pick->voice = 5;
    nothing_to_say = TRUE;
    blocks = 0;
    BOX->mode = HINT_TURN;
    hint_step(SELF);
    CHECK_PTR(BOX->pick, pick);
    CHECK_INT(last_shown.voice, 5);
    CHECK_INT(blocks, 0);
    nothing_to_say = FALSE;
    fail_at = allocations + 1;
    BOX->mode = HINT_TURN;
    hint_step(SELF);
    CHECK_PTR(BOX->pick, pick);
    CHECK_INT(BOX->mode, HINT_SPEAK);
}

TEST(the_camera_looks_from_the_players_side)
{
    started();
    place(&PLAYER(0)->pos, 13.0F, 500.0F, 34.0F);
    hint_take_camera(SELF);
    CHECK_VEC(camera_work->scl, 58.0F, 20.0F, 94.0F, 1e-3F);
    CHECK_VEC(CAMERA_VARS(camera_work)->target, 10.0F, 20.0F, 30.0F, 0.0F);
    BOX->camera_distance = 10.0F;
    BOX->camera_height = 7.0F;
    hint_take_camera(SELF);
    CHECK_VEC(camera_work->scl, 16.0F, 27.0F, 38.0F, 1e-3F);
    BOX->camera_distance = 0.1F; /* the nearest it takes */
    hint_take_camera(SELF);
    CHECK_VEC(camera_work->scl, 10.06F, 27.0F, 30.08F, 1e-3F);
}

TEST(it_bobs_a_frame_at_a_time)
{
    started();
    RECORD->bob = 0x4000 - BOB_STEP;
    hint_step(SELF);
    CHECK_NEAR(BOX->pos.y, 21.5F, 1e-4F);
    CHECK_NEAR(RECORD->lift, 5.0F - 21.5F + 0.3F, 1e-4F);
    CHECK_INT(registers, 1);
    frame_step = 1;
    hint_step(SELF);
    CHECK_INT(RECORD->bob, 0x4000);
    CHECK_INT(registers, 2);
}

TEST(out_of_range_it_does_nothing)
{
    started();
    leaves = TRUE;
    hint_step(SELF);
    CHECK_INT(RECORD->bob, 0);
    CHECK_INT(registers, 0);
}

TEST(the_editor_follows_the_ground)
{
    started();
    editing = TRUE;
    ground = 9.0F;
    hint_step(SELF);
    CHECK_FLOAT(RECORD->ground_y, 9.0F);
    CHECK_LOG("print 19 <-CAM Dist(def. 80.0);print 20 <-CAM Hight;"
              "print 21 <-Message ID;step children;");
}

TEST(it_draws_with_a_shadow_that_shrinks)
{
    started();
    BOX->ang.y = 0x4000;
    RECORD->lift = -50.0F;
    hint_draw(SELF);
    CHECK_VEC(viewed_at, 7.5F, 18.5F, 30.0F, 0.0F);
    CHECK_FLOAT(viewed_radius, 7.0F);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, RECORD->model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-4F);
    CHECK_PTR(drawn[1].what, &shadow_model);
    CHECK_VEC(drawn[1].at, 10.0F, -30.0F, 30.0F, 1e-4F);
    /* 1.5 / 2.5, and four fifths of it along z */
    CHECK_VEC(drawn[1].x, 0.0F, 0.0F, -0.6F, 1e-4F);
    CHECK_VEC(drawn[1].y, 0.0F, 0.6F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[1].z, 0.48F, 0.0F, 0.0F, 1e-4F);
    CHECK_POPPED();
}

TEST(it_draws_in_view_on_the_first_step_alone)
{
    started();
    frame_step = 1;
    hint_draw(SELF);
    CHECK_INT(draws, 0);
    frame_step = 0;
    out_of_view = TRUE;
    hint_draw(SELF);
    CHECK_INT(draws, 0);
    out_of_view = FALSE;
    heap_free(RECORD->model->mats);
    heap_free(RECORD->model);
    RECORD->model = NULL;
    hint_draw(SELF);
    CHECK_INT(draws, 1);
}

TEST(the_second_picture_is_half_a_frame_on)
{
    started();
    second_picture = TRUE;
    RECORD->bob = 0x4000 - (BOB_STEP / 2);
    RECORD->lift = 3.0F;
    RECORD->turn = 0x400;
    hint_draw(SELF);
    CHECK_NEAR(drawn[0].at.y, 21.5F, 1e-4F);
    CHECK_NEAR(drawn[1].at.y, 5.3F, 1e-4F);
    CHECK_FLOAT(RECORD->lift, 3.0F);
    CHECK_INT(BOX->ang.y, 0);
    BOX->mode = HINT_NEAR;
    hint_draw(SELF);
    CHECK_INT(BOX->ang.y, 0x200);
}

TEST(it_frees_its_model_and_its_message)
{
    started();
    hint_destroy(SELF);
    /* the task's own end frees its record */
    CHECK_INT(blocks, 1);
    CHECK_LOG("no talk;");
    started();
    heap_free(RECORD->model->mats);
    heap_free(RECORD->model);
    RECORD->model = NULL;
    blocks = 2;
    hint_destroy(SELF);
    CHECK_INT(blocks, 1);
}

/* the lamp */

static struct task *lamp_task;

static void lamp_step(int steps)
{
    while (steps-- > 0) {
        lamp_task->step(lamp_task);
    }
}

TEST(the_lamp_fades_on_in_six_frames)
{
    started();
    lamp_task = hint_lamp_on(SELF);
    CHECK_INT(MADE(0)->flags, 0);
    CHECK_INT(lamp_color(), 0xff000000);
    lamp_step(1);
    CHECK_INT(lamp_color(), 0xff1d1d1d);
    frame_step = 1;
    lamp_step(1);
    CHECK_INT(lamp_color(), 0xff1d1d1d);
    frame_step = 0;
    lamp_step(4);
    CHECK_INT(lamp_color(), 0xff949494);
    lamp_step(1);
    CHECK_INT(lamp_color(), 0xffb2b2b2);
    lamp_step(3);
    CHECK_INT(lamp_color(), 0xffb2b2b2);
}

TEST(a_lamp_told_the_same_goes_on)
{
    struct hint_lamp *lamp;

    started();
    BOX->lamp = lamp_task = hint_lamp_on(SELF);
    lamp = lamp_task->extra;
    lamp_step(2);
    CHECK_PTR(hint_lamp_on(SELF), lamp_task);
    CHECK_INT(lamp->timer, 3);
    CHECK_INT(made, 2);
}

/* 5.9999999F, which SHC reads as just under 6, is 6 to the host's compiler.
 * the game's own builds truncate it as SHC does, so only here, in a plain
 * build, a lamp turned back fades for a frame more than the image's
 * 5 less its timer: here 3 frames, not 2. the third takes the level below 0,
 * and the gray's byte wraps, a flash of one frame before it goes dark */
TEST(in_a_plain_build_a_lamp_turned_back_flashes)
{
    struct hint_lamp *lamp;

    started();
    BOX->lamp = lamp_task = hint_lamp_on(SELF);
    lamp = lamp_task->extra;
    lamp_step(2);
    CHECK_PTR(hint_lamp_off(SELF), lamp_task);
    CHECK(!lamp->on);
    CHECK_INT(lamp->timer, 3);
    lamp_step(2);
    CHECK_INT(lamp_color() & 0xff, 0);
    lamp_step(1);
    CHECK((lamp_color() & 0xff) > 0x80);
    lamp_step(1);
    CHECK_INT(lamp_color(), 0xff000000);
}

/* @bug: a new lamp turning off starts at level 0xff, not 1 */
TEST(a_new_lamp_turning_off_starts_far_past_on)
{
    struct hint_lamp *lamp;

    started();
    lamp_task = hint_lamp_off(SELF);
    lamp = lamp_task->extra;
    CHECK_FLOAT(lamp->level, 255.0F);
    lamp_step(1);
    CHECK_INT(lamp_color(), 0xff303030);
    lamp_step(5);
    CHECK_INT(lamp_color(), 0xff000000);
}

TEST(with_no_room_for_a_lamp_the_gray_jumps)
{
    started();
    no_tasks = TRUE;
    CHECK_PTR(hint_lamp_on(SELF), NULL);
    CHECK_INT(lamp_color(), 0xffffffff);
    CHECK_PTR(hint_lamp_off(SELF), NULL);
    CHECK_INT(lamp_color(), 0xff000000);
    CHECK_LOG("");
    no_tasks = FALSE;
    fail_at = allocations + 1;
    CHECK_PTR(hint_lamp_on(SELF), NULL);
    CHECK_INT(lamp_color(), 0xffffffff);
    CHECK_LOG("destroy;");
}

TEST(a_box_with_no_model_has_no_lamp)
{
    started();
    RECORD->model = NULL;
    CHECK_PTR(hint_lamp_on(SELF), NULL);
    CHECK_INT(made, 1);
}
