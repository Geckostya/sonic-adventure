/* src/object/item_box_air.c: the floating item box, the row of items just
 * collected, and an explosion item's blast */
#include <stdlib.h>

#include "check.h"

#include "object/item_box_air.c"

#define OWN_DRAW_ATTRS
#include "src/object/objects.h"

static int stage_act;
static int blocks;
static NJS_POINT3 puff_at;
static Float puff_scale;
static NJS_ARGB color, offset_color;
static NJS_OBJECT panel;
static NJS_MODEL panel_model;
static NJS_MATERIAL panel_material;
static NJS_OBJECT lower;
static const void *read_at;
static Uint32 read_bytes;
static int objects_drawn;
static Bool lower_overridden;
static NJS_ARGB color_at_draw;
static struct placement placement;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void *heap_alloc(int size)
{
    char *block = malloc((size_t)size);

    /* what the heap held before */
    memset(block, 0xa5, (size_t)size);
    blocks++;
    return block;
}

void *heap_calloc(int count, int size)
{
    blocks++;
    return calloc((size_t)count, (size_t)size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

void snow_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    say("snow;");
    puff_at = *pos;
    puff_scale = scale;
    CHECK_VEC(*speed, 0.0F, 1.0F, 0.0F, 0.0F);
}

void lockon_release(struct task *task)
{
    say("release;");
}

void collision_free(struct task_work *work)
{
    say("free;");
}

void present_read(struct task *task, void *block, Uint32 bytes)
{
    read_at = block;
    read_bytes = bytes;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    color.a = a;
    color.r = r;
    color.g = g;
    color.b = b;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    say("attr %x %x;", (unsigned)and_attr, (unsigned)or_attr);
}

void draw_attr_restore(void)
{
    say("restore;");
}

void njControl3D(Uint32 flags)
{
    CHECK_INT(flags, NJD_CONTROL_3D_OFFSET_MATERIAL);
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    offset_color = *mat;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    note_draw(object);
}

void draw_object(NJS_OBJECT *object, const struct draw_override *overrides)
{
    CHECK_PTR(object, &item_box_air_object);
    objects_drawn++;
    color_at_draw = color;
    note_draw(object);
    lower_overridden = FALSE;
    for (; overrides->object != NULL; overrides++) {
        njPushMatrix(NULL);
        if (overrides->object == &item_box_air_panel) {
            overrides->draw(&panel);
        } else {
            CHECK_PTR(overrides->object, &item_box_air_lower);
            lower_overridden = TRUE;
            overrides->draw(&lower);
        }
        njPopMatrix(1);
    }
}

static struct sprite_drawn {
    const NJS_TEXLIST *list;
    int texture;
    Float x, y, scale, depth;
    int u1, v1, u2, v2;
} sprites[64];
static int sprites_drawn;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    struct sprite_drawn *sprite = &sprites[sprites_drawn++];

    CHECK_INT(n, 0);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_FLOAT(color.a, 1.0F);
    CHECK_FLOAT(sp->sx, sp->sy);
    CHECK_INT(sp->ang, 0);
    sprite->list = sp->tlist;
    sprite->texture = sp->tanim->texid;
    sprite->x = sp->p.x;
    sprite->y = sp->p.y;
    sprite->scale = sp->sx;
    sprite->depth = pri;
    sprite->u1 = sp->tanim->u1;
    sprite->v1 = sp->tanim->v1;
    sprite->u2 = sp->tanim->u2;
    sprite->v2 = sp->tanim->v2;
}

static struct task_work *given_to;

static void give(struct task_work *work)
{
    say("give;");
    given_to = work;
}

#define BOX (((struct item_box_air_extra *)SELF->extra)->box)

/* a box of a kind, which player 0 stands far from. no other character's
 * rule gives its item */
static void begin(int kind)
{
    int i;

    world_begin();
    present[1] = TRUE;
    character = CHARACTER_KNUCKLES;
    SELF->motion = heap_calloc(1, 64);
    SELF->placement = &placement;
    WORK->scl.x = (Float)kind;
    panel.model = &panel_model;
    panel_model.mats = &panel_material;
    for (i = 0; i < ITEM_COUNT; i++) {
        item_kinds[i].texture = 100 + i;
        item_kinds[i].give = give;
    }
    for (i = 0; i < CHARACTER_COUNT; i++) {
        item_1up_textures[i] = 200 + i;
    }
    item_explosion_radius = NO_BLAST;
}

static void step(void)
{
    item_box_air_step(SELF);
}

/* start it and let it grow */
static void grown(int kind)
{
    int i;

    begin(kind);
    for (i = 0; i < 25; i++) {
        step();
    }
    world_log[0] = 0;
    registers = 0;
}

TEST(a_box_is_made_with_its_kind)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    begin(0);
    item_box_air_create(&pos, ITEM_1UP);
    CHECK(MADE(0)->task.step == item_box_air_step);
    CHECK_INT(MADE(0)->flags,
              TASK_MOTION | TASK_WORK | TASK_FORCE | TASK_EXTRA);
    CHECK_INT(MADE(0)->level, 3);
    CHECK_VEC(MADE(0)->body.work.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_FLOAT(MADE(0)->body.work.scl.x, (Float)ITEM_1UP);
}

TEST(it_starts_with_a_cleared_record_and_a_lock_on)
{
    begin(ITEM_5RING);
    step();
    CHECK_INT(WORK->mode, BOX_WAIT);
    CHECK_FLOAT(BOX->grow, 0.0F);
    CHECK_FLOAT(BOX->burst, 1.0F);
    CHECK_INT(BOX->panel_ang, 0);
    CHECK_INT(BOX->kind, 0);
    /* its motion went, and a record of the lock-on's came */
    CHECK_INT(blocks, 2);
    CHECK(SELF->draw == item_box_air_draw);
    CHECK(SELF->destructor == item_box_air_destroy);
    CHECK_INT(WORK->collision->kind, COLLISION_ITEM);
    CHECK_INT(WORK->collision->count, 1);
    CHECK_FLOAT(WORK->collision->shapes[0].radius, 10.0F);
    CHECK_INT(objects_drawn, 0);
    CHECK_LOG("keep;");
}

TEST(it_starts_without_a_motion_or_a_placement)
{
    begin(ITEM_5RING);
    heap_free(SELF->motion);
    SELF->motion = NULL;
    SELF->placement = NULL;
    step();
    CHECK(SELF->motion != NULL);
    CHECK_INT(WORK->mode, BOX_WAIT);
    CHECK_LOG("");
}

TEST(the_cart_stage_does_not_keep_its_placement)
{
    begin(ITEM_5RING);
    stage_act = STAGE_ACT(STAGE_CART, 2);
    step();
    CHECK_LOG("");
}

TEST(a_box_out_of_range_does_nothing)
{
    begin(ITEM_5RING);
    leaves = TRUE;
    step();
    CHECK_INT(WORK->mode, BOX_INIT);
    CHECK(BOX == NULL);
}

TEST(it_grows_in_then_can_be_touched)
{
    int i;

    begin(ITEM_5RING);
    step();
    step();
    CHECK_NEAR(BOX->grow, 0.05F, 1e-6F);
    CHECK_INT(BOX->kind, ITEM_5RING);
    touch(WORK->collision, &players[0].task);
    for (i = 0; i < 18; i++) {
        step();
    }
    CHECK_NEAR(BOX->grow, 0.95F, 1e-5F);
    CHECK_INT(WORK->mode, BOX_WAIT);
    CHECK_INT(registers, 0);
    step();
    step();
    CHECK_INT(WORK->mode, BOX_BURST);
}

/* reaching 1, or the burst's end, on the very step */
TEST(it_grows_past_1_and_bursts_at_its_end)
{
    grown(ITEM_5RING);
    BOX->grow = just_before(1.0F, GROW_STEP);
    step();
    CHECK_FLOAT(BOX->grow, 1.0F);
    CHECK_INT(registers, 0);
    step();
    CHECK_INT(registers, 1);
    WORK->mode = BOX_BURST;
    BOX->burst = just_before(BURST_SCALE, BURST_STEP);
    step();
    CHECK_INT(WORK->mode, BOX_KILL);
}

TEST(grown_it_registers_each_step)
{
    grown(ITEM_5RING);
    CHECK_FLOAT(BOX->grow, 1.0F);
    step();
    step();
    CHECK_INT(registers, 2);
    CHECK_INT(WORK->mode, BOX_WAIT);
    CHECK_LOG("");
}

TEST(kinds_past_the_ends_wrap)
{
    grown(ITEM_5RING);
    WORK->scl.x = -1.0F;
    step();
    CHECK_FLOAT(WORK->scl.x, 8.0F);
    CHECK_INT(BOX->kind, 8);
    step();
    CHECK_INT(BOX->kind, 8);
    WORK->scl.x = 9.0F;
    step();
    CHECK_FLOAT(WORK->scl.x, 0.0F);
    CHECK_INT(BOX->kind, 0);
    /* a part of one below 0 counts as 0 */
    WORK->scl.x = -0.5F;
    step();
    CHECK_FLOAT(WORK->scl.x, -0.5F);
    CHECK_INT(BOX->kind, 0);
}

TEST(player_0_bursts_it_and_takes_its_item)
{
    grown(ITEM_10RING);
    item_rings_given = 7;
    touch(WORK->collision, &players[0].task);
    step();
    CHECK_LOG("snow;give;release;free;");
    CHECK_VEC(puff_at, 10.0F, 35.0F, 30.0F, 0.0F);
    CHECK_FLOAT(puff_scale, 1.2F);
    CHECK_PTR(given_to, WORK);
    CHECK_INT(WORK->mode, BOX_BURST);
    CHECK_INT(registers, 0);
    CHECK_INT(shown.count, 1);
    CHECK_INT(shown.items[0].kind, ITEM_10RING);
    CHECK_INT(shown.items[0].rings, 7);
    /* its shape touches nothing now */
    CHECK_INT(WORK->collision->kind, COLLISION_OBJECT);
    CHECK_INT(WORK->collision->count, 1);
    CHECK(WORK->collision->shapes[0].flags & SHAPE_OFF);
}

TEST(only_a_player_or_an_attack_bursts_it)
{
    int kind;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_OBJECT; kind++) {
        grown(ITEM_10RING);
        touch(WORK->collision, &players[0].task);
        toucher.kind = kind;
        step();
        CHECK_INT(WORK->mode, kind <= COLLISION_ATTACK ? BOX_BURST : BOX_WAIT);
        CHECK_INT(registers, kind <= COLLISION_ATTACK ? 0 : 1);
        SELF->motion = NULL;
        BOX = NULL;
        WORK->mode = BOX_INIT;
    }
}

TEST(a_kind_that_gives_nothing_shows_nothing)
{
    grown(ITEM_10RING);
    item_kinds[ITEM_10RING].give = NULL;
    touch(WORK->collision, &players[0].task);
    step();
    CHECK_LOG("snow;release;free;");
    CHECK_INT(shown.count, 0);
    CHECK_INT(WORK->mode, BOX_BURST);
}

/* whether the item is given as another's touch bursts it */
static Bool given_to_other(int whole, int first, int second)
{
    Bool given;

    grown(ITEM_10RING);
    character = whole;
    own_character[0] = first + 1;
    own_character[1] = second + 1;
    touch(WORK->collision, &players[1].task);
    shown.count = 0;
    step();
    given = strcmp(world_log, "snow;give;release;free;") == 0;
    if (!given) {
        CHECK_STR(world_log, "snow;release;free;");
    }
    CHECK_INT(shown.count, given ? 1 : 0);
    world_log[0] = 0;
    SELF->motion = NULL;
    BOX = NULL;
    WORK->mode = BOX_INIT;
    return given;
}

TEST(anothers_touch_gives_it_by_the_characters)
{
    int one;
#ifdef SA_US
    const Bool us = TRUE;
#else
    const Bool us = FALSE;
#endif

    CHECK(!given_to_other(CHARACTER_KNUCKLES, CHARACTER_KNUCKLES,
                          CHARACTER_TAILS));
    CHECK(!given_to_other(CHARACTER_AMY, CHARACTER_AMY, CHARACTER_AMY));
    CHECK(given_to_other(CHARACTER_E102, CHARACTER_E102, CHARACTER_AMY));
    CHECK_INT(given_to_other(CHARACTER_BIG, CHARACTER_BIG, CHARACTER_AMY), us);
    CHECK_INT(given_to_other(CHARACTER_SONIC, CHARACTER_SONIC, CHARACTER_AMY),
              us);
    for (one = 0; one < CHARACTER_COUNT; one++) {
        CHECK_INT(given_to_other(CHARACTER_TAILS, CHARACTER_TAILS, one),
                  one != CHARACTER_SONIC);
        CHECK_INT(given_to_other(CHARACTER_AMY, CHARACTER_SONIC, one),
                  us && one == CHARACTER_TAILS);
    }
}

TEST(a_burst_swells_then_ends_its_placement)
{
    int steps = 0;

    grown(ITEM_10RING);
    WORK->mode = BOX_BURST;
    step();
    CHECK_NEAR(BOX->burst, 1.2F, 1e-6F);
    while (WORK->mode == BOX_BURST) {
        step();
        steps++;
    }
    CHECK(steps == 19 || steps == 20);
    CHECK_FLOAT(BOX->burst, 5.0F);
    CHECK_LOG("%s", world_log);
    objects_drawn = 0;
    step();
    CHECK_LOG("placement kill;");
    CHECK_INT(objects_drawn, 0);
    SELF->placement = NULL;
    step();
    CHECK_LOG("kill;");
}

TEST(a_drawing_box_only_draws)
{
    grown(ITEM_10RING);
    WORK->mode = BOX_DRAW;
    objects_drawn = 0;
    step();
    CHECK_INT(objects_drawn, 1);
    CHECK_INT(WORK->mode, BOX_DRAW);
    CHECK_INT(registers, 0);
    CHECK_LOG("attr 0 %x;restore;", (unsigned)NJD_FLAG_USE_ALPHA);
}

TEST(a_mode_past_the_last_ends_it)
{
    grown(ITEM_10RING);
    WORK->mode = 9;
    step();
    CHECK_LOG("placement kill;");
}

TEST(the_box_draws_at_its_growth_with_its_items_face)
{
    grown(ITEM_1UP);
    BOX->grow = 0.5F;
    BOX->panel_ang = 0x4000;
    place((NJS_POINT3 *)panel.pos, 0.0F, 4.0F, 0.0F);
    draws = 0;
    item_box_air_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &item_box_air_object);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.5F, 0.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.5F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, 0.5F, 1e-4F);
    CHECK_PTR(drawn[1].what, &panel_model);
    CHECK_VEC(drawn[1].at, 10.0F, 22.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[1].x, 0.0F, 0.0F, -0.5F, 1e-4F);
    /* an extra life has the character's face */
    CHECK_INT(panel_material.attr_texId, 200 + CHARACTER_KNUCKLES);
    CHECK(!lower_overridden);
    CHECK_PTR(read_at, &BOX->panel_ang);
    CHECK_INT(read_bytes, 12);
    CHECK_POPPED();
}

TEST(the_box_and_its_panel_turn_about_every_axis)
{
    grown(ITEM_5RING);
    WORK->ang.z = 0x4000;
    BOX->panel_ang = 0;
    draws = 0;
    item_box_air_draw(SELF);
    CHECK_VEC(drawn[0].x, 0.0F, 1.0F, 0.0F, 1e-4F);
    WORK->ang.z = 0;
    WORK->ang.x = 0x4000;
    draws = 0;
    item_box_air_draw(SELF);
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 1.0F, 1e-4F);
    WORK->ang.x = 0;
    WORK->ang.y = 0x4000;
    draws = 0;
    item_box_air_draw(SELF);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-4F);
    WORK->ang.y = 0;
    panel.ang[2] = 0x4000;
    draws = 0;
    item_box_air_draw(SELF);
    CHECK_VEC(drawn[1].x, 0.0F, 1.0F, 0.0F, 1e-4F);
    panel.ang[2] = 0;
    panel.ang[0] = 0x4000;
    draws = 0;
    item_box_air_draw(SELF);
    CHECK_VEC(drawn[1].y, 0.0F, 0.0F, 1.0F, 1e-4F);
    CHECK_INT(panel_material.attr_texId, 100 + ITEM_5RING);
}

TEST(a_bursting_box_swells_and_fades)
{
    grown(ITEM_5RING);
    WORK->mode = BOX_BURST;
    BOX->burst = 3.0F;
    draws = 0;
    item_box_air_draw(SELF);
    CHECK_VEC(drawn[0].x, 3.0F, 0.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 3.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, 3.0F, 1e-4F);
    CHECK_FLOAT(color_at_draw.a, -0.5F);
    CHECK_FLOAT(color_at_draw.r, 0.0F);
    CHECK_FLOAT(color.a, 0.0F);
    CHECK(lower_overridden);
    CHECK_FLOAT(offset_color.a, 0.0F);
    CHECK_FLOAT(offset_color.r, -0.5F);
    CHECK_FLOAT(offset_color.g, -0.5F);
    CHECK_FLOAT(offset_color.b, -0.5F);
    CHECK_LOG("attr 0 %x;restore;", (unsigned)NJD_FLAG_USE_ALPHA);
    CHECK_POPPED();
}

TEST(out_of_view_nothing_draws)
{
    grown(ITEM_5RING);
    draws = 0;
    out_of_view = TRUE;
    item_box_air_draw(SELF);
    CHECK_INT(draws, 0);
}

TEST(the_panel_turns_three_degrees_a_step)
{
    Angle before;

    grown(ITEM_5RING);
    before = BOX->panel_ang;
    step();
    CHECK_INT(BOX->panel_ang - before, NJM_DEG_ANG(3));
}

TEST(the_editor_draws_and_names_the_box)
{
    begin(ITEM_EXPLOSION);
    heap_free(SELF->motion);
    editing = TRUE;
    step();
    CHECK_INT(WORK->mode, BOX_WAIT);
    CHECK(SELF->draw == item_box_air_draw);
    CHECK(SELF->destructor == item_box_air_destroy);
    CHECK_INT(objects_drawn, 1);
    CHECK_LOG("print 19 -> ITEM NUMBER ;print 20 EKUSUPUROSYON;");
    CHECK_INT(print_columns[0], 17);
    CHECK_INT(print_columns[1], 20);
    WORK->scl.x = 9.0F;
    step();
    CHECK_INT(blocks, 1);
    CHECK_INT(objects_drawn, 2);
    CHECK_LOG("print 19 -> ITEM NUMBER ;print 20 HAYAASI;");
    CHECK_INT(registers, 0);
}

TEST(the_box_frees_its_record_once)
{
    grown(ITEM_5RING);
    item_box_air_destroy(SELF);
    CHECK(BOX == NULL);
    CHECK_INT(blocks, 1);
    item_box_air_destroy(SELF);
    CHECK_INT(blocks, 1);
}

/* the row of items */

static struct task *row;

static void row_begin(void)
{
    begin(0);
    item_reset();
    row = &MADE(0)->task;
}

static void row_step(void)
{
    sprites_drawn = 0;
    row->step(row);
}

static void row_steps(int count)
{
    while (count-- > 0) {
        row_step();
    }
}

TEST(a_reset_clears_the_row_and_the_blast)
{
    shown.count = 3;
    shown.state = SHOWN_HOLD;
    row_begin();
    CHECK(row->step == shown_step);
    CHECK_INT(MADE(0)->flags, TASK_WORK);
    CHECK_INT(MADE(0)->level, 3);
    CHECK(row->draw == shown_draw);
    CHECK(row->destructor == shown_destroy);
    CHECK_INT(shown.count, 0);
    CHECK_INT(shown.state, SHOWN_NONE);
    CHECK_FLOAT(item_explosion_radius, -1.0F);
    row_step();
    CHECK_INT(sprites_drawn, 0);
    row->destructor(row);
}

TEST(one_item_slides_to_the_middle_holds_and_shrinks)
{
    row_begin();
    item_show(ITEM_5RING);
    row_step();
    CHECK_INT(sprites_drawn, 1);
    CHECK_FLOAT(sprites[0].x, -30.0F);
    CHECK_FLOAT(sprites[0].y, 370.0F);
    CHECK_FLOAT(sprites[0].scale, 2.0F);
    CHECK_FLOAT(sprites[0].depth, -10.0F);
    CHECK_INT(sprites[0].texture, 100 + ITEM_5RING);
    CHECK_PTR(sprites[0].list, &obj_regular_texlist);
    CHECK_FLOAT(color.a, 0.0F);
    /* 380 at 30 a step is in the thirteenth */
    row_steps(11);
    CHECK_INT(shown.state, SHOWN_ENTER);
    CHECK_FLOAT(sprites[0].x, 300.0F);
    row_step();
    CHECK_INT(shown.state, SHOWN_HOLD);
    CHECK_FLOAT(sprites[0].x, 320.0F);
    row_steps(60);
    CHECK_INT(shown.state, SHOWN_HOLD);
    row_step();
    CHECK_INT(shown.state, SHOWN_LEAVE);
    CHECK_FLOAT(sprites[0].scale, 2.0F);
    row_step();
    CHECK_NEAR(sprites[0].scale, 2.0F, 1e-5F);
    row_steps(30);
    CHECK_NEAR(sprites[0].scale, 1.0F, 1e-5F);
    row_steps(28);
    CHECK_INT(shown.state, SHOWN_LEAVE);
    row_step();
    CHECK_INT(shown.state, SHOWN_NONE);
    CHECK_INT(shown.count, 0);
    CHECK_INT(sprites_drawn, 0);
}

TEST(only_the_items_on_show_change_size)
{
    row_begin();
    item_show(ITEM_5RING);
    row_steps(13);
    CHECK_INT(shown.state, SHOWN_HOLD);
    shown.items[1].scale = 1.0F;
    row_step();
    CHECK_FLOAT(shown.items[1].scale, 1.0F);
    row_steps(60 + 5);
    CHECK_INT(shown.state, SHOWN_LEAVE);
    CHECK_FLOAT(shown.items[1].scale, 1.0F);
}

TEST(a_row_centers_the_newest_at_the_left)
{
    row_begin();
    item_show(ITEM_5RING);
    item_show(ITEM_BARRIER);
    item_show(ITEM_SPEED_UP);
    row_steps(20);
    CHECK_INT(shown.state, SHOWN_HOLD);
    CHECK_INT(sprites_drawn, 3);
    CHECK_FLOAT(sprites[0].x, 400.0F);
    CHECK_FLOAT(sprites[1].x, 320.0F);
    CHECK_FLOAT(sprites[2].x, 240.0F);
    CHECK_INT(sprites[1].texture, 100 + ITEM_BARRIER);
}

TEST(the_row_waits_for_its_last_item)
{
    row_begin();
    item_show(ITEM_5RING);
    item_show(ITEM_BARRIER);
    /* 280 comes in the twelfth step, and 360 in the fourteenth */
    row_steps(12);
    CHECK_FLOAT(shown.items[1].x, 280.0F);
    CHECK_FLOAT(shown.items[0].x, 300.0F);
    CHECK_INT(shown.state, SHOWN_ENTER);
    row_steps(2);
    CHECK_FLOAT(shown.items[0].x, 360.0F);
    CHECK_INT(shown.state, SHOWN_HOLD);
}

TEST(a_new_item_brings_a_shrinking_row_back)
{
    row_begin();
    item_show(ITEM_5RING);
    row_steps(13 + 61 + 31);
    CHECK_INT(shown.state, SHOWN_LEAVE);
    CHECK_NEAR(shown.items[0].scale, 1.0F, 1e-5F);
    item_show(ITEM_BARRIER);
    CHECK_INT(shown.state, SHOWN_ENTER);
    row_step();
    CHECK_NEAR(shown.items[0].scale, 1.2F, 1e-5F);
    CHECK_FLOAT(shown.items[1].scale, 2.0F);
    row_steps(6);
    CHECK_FLOAT(shown.items[0].scale, 2.0F);
}

TEST(a_holding_item_grows_back_too)
{
    row_begin();
    item_show(ITEM_5RING);
    row_steps(13);
    shown.items[0].scale = 1.0F;
    row_step();
    CHECK_NEAR(shown.items[0].scale, 1.2F, 1e-5F);
    row_steps(5);
    CHECK_FLOAT(shown.items[0].scale, 2.0F);
}

/* the image writes a 21st past the row, which the port repairs */
TEST(a_full_row_takes_no_more)
{
    int i;

    row_begin();
    for (i = 0; i < SHOWN_COUNT; i++) {
        item_show(ITEM_5RING);
    }
    CHECK_INT(shown.count, 20);
    shown.state = SHOWN_HOLD;
    item_show(ITEM_1UP);
    CHECK_INT(shown.count, 20);
    CHECK_INT(shown.items[19].kind, ITEM_5RING);
    CHECK_INT(shown.state, SHOWN_ENTER);
}

static void show_random(int rings)
{
    sprites_drawn = 0;
    shown_draw_item(ITEM_RANDOMRING, 100.0F, rings, 1.5F);
}

static void check_number(int u1, int v1, int u2, int v2)
{
    CHECK_INT(sprites_drawn, 2);
    CHECK_INT(sprites[0].texture, 100 + ITEM_RANDOMRING);
    CHECK_FLOAT(sprites[1].x, 99.0F);
    CHECK_FLOAT(sprites[1].y, 372.0F);
    CHECK_FLOAT(sprites[1].scale, 1.5F);
    CHECK_FLOAT(sprites[1].depth, -9.0F);
    CHECK_PTR(sprites[1].list, &obj_regular_texlist);
    CHECK_INT(sprites[1].u1, u1);
    CHECK_INT(sprites[1].v1, v1);
    CHECK_INT(sprites[1].u2, u2);
    CHECK_INT(sprites[1].v2, v2);
}

TEST(a_random_ring_item_shows_its_count)
{
    begin(0);
    show_random(40);
    check_number(0, 0, 127, 127);
    show_random(20);
    check_number(0, 128, 127, 255);
    show_random(15);
    check_number(128, 0, 255, 127);
    show_random(1);
    check_number(128, 128, 255, 255);
    show_random(5);
    CHECK_INT(sprites_drawn, 1);
    CHECK_INT(sprites[0].texture, 100 + ITEM_5RING);
    show_random(10);
    CHECK_INT(sprites_drawn, 1);
    CHECK_INT(sprites[0].texture, 100 + ITEM_10RING);
}

TEST(only_a_random_ring_item_shows_a_count)
{
    begin(0);
    character = CHARACTER_BIG;
    shown_draw_item(ITEM_1UP, 100.0F, 40, 2.0F);
    CHECK_INT(sprites_drawn, 1);
    CHECK_INT(sprites[0].texture, 200 + CHARACTER_BIG);
}

/* the blast */

TEST(a_blast_reaches_as_it_grows)
{
    NJS_POINT3 near = {13.0F, 24.0F, 30.0F}; /* 5 away */
    NJS_POINT3 mid = {10.0F, 20.0F, 45.0F}; /* 15 away */
    NJS_POINT3 edge = {10.0F, 40.0F, 30.0F}; /* 20 away */

    row_begin();
    CHECK(!item_explosion_reaches(&near));
    item_explosion_start(&WORK->pos);
    CHECK(item_explosion_reaches(&near));
    CHECK(!item_explosion_reaches(&mid));
    row_step();
    CHECK(item_explosion_reaches(&mid));
    CHECK(!item_explosion_reaches(&edge));
    row_step();
    CHECK(item_explosion_reaches(&edge));
}

TEST(a_blast_ends_past_500)
{
    row_begin();
    item_explosion_radius = 0.0F; /* one of no size grows */
    row_step();
    CHECK_FLOAT(item_explosion_radius, BLAST_GROWTH);
    item_explosion_start(&WORK->pos);
    row_steps(49);
    CHECK_FLOAT(item_explosion_radius, 500.0F);
    CHECK(item_explosion_reaches(&WORK->pos));
    row_step();
    CHECK_FLOAT(item_explosion_radius, -1.0F);
    CHECK(!item_explosion_reaches(&WORK->pos));
    row_step();
    CHECK_FLOAT(item_explosion_radius, -1.0F);
}
