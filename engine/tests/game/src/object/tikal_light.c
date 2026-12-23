/* src/object/tikal_light.c: Tikal's light, its sparks and its flashes */
#include <stdlib.h>

static int randoms[4];
static int randoms_taken;

static int test_rand(void)
{
    return randoms[randoms_taken++ & 3];
}

#include "check.h"

#include "src/object/same_place.h"

#define rand test_rand
#include "object/tikal_light.c"
#undef rand

#include "src/object/objects.h"

static Bool event;
static NJS_ARGB color;
static int untimed;
static NJS_POINT3 origin = {10.0F, 20.0F, 30.0F};
static struct task *holder;
static struct task *light;

static struct sprite_drawn {
    const NJS_SPRITE *sprite;
    NJS_ARGB color;
    NJS_POINT3 at;
    Float scale;
    int texanim;
} sprite;
static int sprites;

Bool event_in_control(void)
{
    return event;
}

Float vector_unit(NJS_VECTOR *vector, NJS_VECTOR *out)
{
    *out = *vector;
    return njUnitVector(out);
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njControl3D(Uint32 flags)
{
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    color = *mat;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_INT(untimed, 1);
    CHECK_INT(attr, NJD_SPRITE_COLOR | NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    CHECK_FLOAT(sp->sx, sp->sy);
    sprite.sprite = sp;
    sprite.color = color;
    sprite.at = sp->p;
    sprite.scale = sp->sx;
    sprite.texanim = n;
    sprites++;
}

#define CHECK_COLOR(c, ca, cr, cg, cb, tolerance)                              \
    do {                                                                       \
        CHECK_NEAR((c).a, ca, tolerance);                                      \
        CHECK_NEAR((c).r, cr, tolerance);                                      \
        CHECK_NEAR((c).g, cg, tolerance);                                      \
        CHECK_NEAR((c).b, cb, tolerance);                                      \
    } while (0)

static void begin(void)
{
    world_begin();
    holder = light = tikal_light_create(SELF, &holder, &origin);
}

/* step the light with no room for its sparks */
static void light_steps(int count)
{
    while (count-- > 0) {
        no_tasks = TRUE;
        light->step(light);
        no_tasks = FALSE;
    }
}

TEST(a_light_is_white_and_full)
{
    begin();
    CHECK_PTR(light->parent, SELF);
    CHECK(light->step == tikal_light_step);
    CHECK(light->draw == tikal_light_draw);
    CHECK_COLOR(LIGHT(light)->color, 1.0F, 1.0F, 1.0F, 1.0F, 0.0F);
    CHECK_FLOAT(LIGHT(light)->scale, 4.0F);
    CHECK_PTR(LIGHT(light)->origin, &origin);
    CHECK_INT(tikal_light_pace, 1);
    event = TRUE;
    tikal_light_create(SELF, NULL, &origin);
    CHECK_INT(tikal_light_pace, 2);
}

TEST(with_no_task_there_is_no_light)
{
    begin();
    tikal_light_pace = 2;
    no_tasks = TRUE;
    CHECK_PTR(tikal_light_create(SELF, &holder, &origin), NULL);
    CHECK_INT(tikal_light_pace, 2);
    tikal_light_set(NULL, 1.0F, 1.0F);
    tikal_light_flash(NULL);
    tikal_light_flash(light);
}

TEST(a_light_ending_clears_its_owners_pointer)
{
    begin();
    light->destructor(light);
    CHECK_PTR(holder, NULL);
    LIGHT(light)->holder = NULL;
    light->destructor(light);
}

TEST(a_light_takes_its_scale_and_alpha)
{
    begin();
    tikal_light_set(light, 2.0F, 0.5F);
    CHECK_FLOAT(LIGHT(light)->scale, 2.0F);
    CHECK_COLOR(LIGHT(light)->color, 0.5F, 1.0F, 1.0F, 1.0F, 0.0F);
}

TEST(a_light_bobs_at_its_origin)
{
    begin();
    light_steps(1);
    CHECK_VEC(LIGHT(light)->pos, 10.0245F, 20.0957F, 30.0245F, 1e-4F);
    light_steps(3);
    CHECK_NEAR(LIGHT(light)->pos.y, 20.25F, 1e-4F);
    light_steps(12);
    CHECK_VEC(LIGHT(light)->pos, 10.25F, 20.0F, 30.25F, 1e-4F);
    light_steps(32);
    CHECK_VEC(LIGHT(light)->pos, 9.75F, 20.0F, 29.75F, 1e-4F);
}

TEST(in_an_event_it_bobs_twice_as_fast_and_far)
{
    event = TRUE;
    begin();
    light_steps(2);
    CHECK_NEAR(LIGHT(light)->pos.y, 20.5F, 1e-4F);
    light_steps(6);
    CHECK_NEAR(LIGHT(light)->pos.x, 10.5F, 1e-4F);
}

TEST(it_shows_each_texanim_for_a_frame)
{
    int i;

    begin();
    for (i = 1; i < 40; i++) {
        light_steps(1);
        CHECK_INT(sprite.texanim, (i % 16) / 2);
    }
    event = TRUE;
    begin();
    for (i = 1; i < 20; i++) {
        light_steps(1);
        CHECK_INT(sprite.texanim, i % 8);
    }
}

TEST(a_light_draws_its_scale_as_its_radius)
{
    begin();
    tikal_light_set(light, 2.0F, 0.5F);
    LIGHT(light)->pos = origin;
    light->draw(light);
    CHECK_PTR(sprite.sprite, &tikal_light_sprite);
    CHECK_FLOAT(sprite.scale, 2.0F / 32.0F);
    CHECK_VEC(sprite.at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_COLOR(sprite.color, 0.5F, 1.0F, 1.0F, 1.0F, 0.0F);
    CHECK_COLOR(color, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(untimed, 0);
}

TEST(it_draws_on_step_1_only_for_a_later_picture)
{
    begin();
    frame_step = 1;
    light->draw(light);
    CHECK_INT(sprites, 0);
    frame_later_draws = TRUE;
    light->draw(light);
    CHECK_INT(sprites, 1);
    frame_step = 2;
    light->draw(light);
    CHECK_INT(sprites, 1);
}

TEST(a_bright_big_light_sheds_a_spark_a_step)
{
    static const struct {
        Float scale, alpha;
        int sparks;
    } lights[] = {{4.0F, 1.0F, 1},
                  {4.0F, 0.05F, 0},
                  {4.0F, 0.06F, 1},
                  {0.25F, 1.0F, 0},
                  {0.26F, 1.0F, 1}};
    int i;

    for (i = 0; i < 5; i++) {
        event = FALSE;
        begin();
        tikal_light_set(light, lights[i].scale, lights[i].alpha);
        made = 1;
        light->step(light);
        CHECK_INT(made - 1, lights[i].sparks);
        CHECK_INT(units[1].level, lights[i].sparks ? 6 : units[1].level);
        event = TRUE;
        begin();
        tikal_light_set(light, lights[i].scale, lights[i].alpha);
        made = 1;
        light->step(light);
        CHECK_INT(made - 1, 2 * lights[i].sparks);
        if (lights[i].sparks) {
            CHECK_INT(units[1].level, 6);
            CHECK_INT(units[2].level, 6);
        }
        made = 1;
    }
}

static struct task *spark;

/* a spark at the origin, of a light of scale 4 */
static void spark_begin(Float alpha)
{
    begin();
    randoms[0] = 0;
    randoms[1] = 0x6000;
    randoms[2] = 0x4000;
    spark = task_create(TASK_WORK, 6, tikal_spark_step);
    tikal_spark_init(spark, &origin, 4.0F, alpha);
}

TEST(a_spark_starts_below_the_light)
{
    spark_begin(0.75F);
    CHECK_VEC(SPARK(spark)->pos, 10.0F, 18.4F, 30.0F, 1e-5F);
    CHECK_VEC(SPARK(spark)->speed, 0.05F, -0.05F, -0.025F, 1e-6F);
    CHECK_COLOR(SPARK(spark)->color, 0.75F, 1.0F, 1.0F, 1.0F, 0.0F);
    CHECK_INT(SPARK(spark)->timer, 60);
    CHECK(spark->draw == tikal_spark_draw);
    spark->draw(spark);
    CHECK_PTR(sprite.sprite, &tikal_spark_sprite);
    CHECK_FLOAT(sprite.scale, 0.03125F);
    CHECK_INT(sprite.texanim, 0);
    spark->destructor(spark);
}

TEST(a_spark_goes_either_way_across)
{
    begin();
    randoms[0] = 0x2000;
    randoms[1] = 0x6000;
    spark = task_create(TASK_WORK, 6, tikal_spark_step);
    tikal_spark_init(spark, &origin, 4.0F, 1.0F);
    CHECK_NEAR(SPARK(spark)->speed.x, 0.025F, 1e-6F);
    CHECK_NEAR(SPARK(spark)->speed.z, -0.025F, 1e-6F);
}

TEST(a_spark_at_its_limits)
{
    spark_begin(1.0F);
    SPARK(spark)->speed.y = -FALL_LIMIT;
    SPARK(spark)->color.a = 1.0F / 60.0F;
    world_log[0] = 0;
    spark->step(spark);
    CHECK_FLOAT(SPARK(spark)->speed.y, -FALL_LIMIT);
    CHECK_FLOAT(SPARK(spark)->color.a, 0.0F);
    CHECK_LOG("");
}

TEST(a_spark_falls_and_reddens)
{
    Float alpha = 1.0F - (1.0F / 60.0F);

    spark_begin(1.0F);
    spark->step(spark);
    CHECK_VEC(SPARK(spark)->speed, 0.05F * 0.999F, -0.06F, -0.025F * 0.999F,
              1e-6F);
    CHECK_VEC(SPARK(spark)->pos, 10.04995F, 18.34F, 29.975025F, 1e-4F);
    CHECK_INT(SPARK(spark)->timer, 59);
    CHECK_INT(SPARK(spark)->pulse, 0x4000 + 819);
    CHECK_COLOR(sprite.color, alpha, alpha - (alpha * alpha) + 1.0F,
                alpha * alpha, (njSin(0x4000 + 819) + 1.0F) * 0.5F, 1e-5F);
}

TEST(in_an_event_a_spark_goes_at_twice_the_pace)
{
    event = TRUE;
    spark_begin(1.0F);
    CHECK_INT(SPARK(spark)->timer, 30);
    CHECK_NEAR(SPARK(spark)->speed.y, -0.1F, 1e-6F);
    spark->step(spark);
    CHECK_VEC(SPARK(spark)->speed, 0.05F * 0.998001F, -0.14F,
              -0.025F * 0.998001F, 1e-6F);
    CHECK_INT(SPARK(spark)->pulse, 0x4000 + 1638);
    CHECK_NEAR(SPARK(spark)->color.a, 1.0F - (1.0F / 30.0F), 1e-6F);
}

TEST(a_sparks_fall_has_a_limit)
{
    spark_begin(1.0F);
    SPARK(spark)->speed.y = -0.395F;
    spark->step(spark);
    CHECK_NEAR(SPARK(spark)->speed.y, -0.405F, 1e-6F);
    spark->step(spark);
    CHECK_NEAR(SPARK(spark)->speed.y, -0.405F, 1e-6F);
    tikal_light_pace = 2;
    SPARK(spark)->speed.y = -0.79F;
    spark->step(spark);
    CHECK_NEAR(SPARK(spark)->speed.y, -0.83F, 1e-6F);
    spark->step(spark);
    CHECK_NEAR(SPARK(spark)->speed.y, -0.83F, 1e-6F);
}

/* the steps a task takes to end itself */
static int life(struct task *task)
{
    int steps = 0;

    world_log[0] = 0;
    while (strcmp(world_log, "destroy;") != 0) {
        sprites = 0;
        task->step(task);
        steps++;
        CHECK_INT(sprites, world_log[0] == 0);
        CHECK(steps < 100);
    }
    return steps;
}

TEST(a_spark_lives_a_second_or_until_it_fades)
{
    int steps;

    spark_begin(2.0F);
    CHECK_INT(life(spark), 60);
    spark_begin(0.505F);
    steps = life(spark);
    CHECK_INT(steps, 31);
    event = TRUE;
    spark_begin(2.0F);
    CHECK_INT(life(spark), 30);
}

TEST(a_flash_is_the_lights_red_where_it_is)
{
    struct task *flash;

    begin();
    LIGHT(light)->pos = origin;
    LIGHT(light)->color.r = 0.8F;
    LIGHT(light)->tick = 5;
    tikal_light_flash(light);
    flash = &units[made - 1].task;
    CHECK(flash->step == tikal_flash_step);
    CHECK(flash->draw == tikal_flash_draw);
    CHECK_INT(units[made - 1].level, 6);
    CHECK_INT(LIGHT(flash)->tick, 5);
    CHECK_INT(LIGHT(flash)->timer, 19);
    CHECK_VEC(LIGHT(flash)->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    flash->draw(flash);
    CHECK_PTR(sprite.sprite, &tikal_spark_sprite);
    CHECK_FLOAT(sprite.scale, 0.5F);
    CHECK_INT(sprite.texanim, 0);
    CHECK_COLOR(sprite.color, 0.3F, 0.8F, 0.0F, 0.0F, 0.0F);
    flash->step(flash);
    CHECK_NEAR(LIGHT(flash)->color.a, 0.3F - (1.8F / (19.8F * 19.8F)), 1e-5F);
    flash->destructor(flash);
}

TEST(a_flash_fades_in_15_steps_or_7)
{
    begin();
    tikal_light_flash(light);
    CHECK_INT(life(&units[made - 1].task), 15);
    event = TRUE;
    begin();
    tikal_light_flash(light);
    CHECK_INT(LIGHT(&units[made - 1].task)->timer, 9);
    CHECK_INT(life(&units[made - 1].task), 7);
}

TEST(a_flash_faded_to_just_nothing_goes_on)
{
    struct light_work *flash;

    begin();
    tikal_light_flash(light);
    flash = LIGHT(&units[made - 1].task);
    flash->color.a = (1.0F / FLASH_STEPS) * (1.0F / FLASH_STEPS) *
                     (FLASH_STEPS - (flash->timer - 1));
    world_log[0] = 0;
    units[made - 1].task.step(&units[made - 1].task);
    CHECK_FLOAT(flash->color.a, 0.0F);
    CHECK_LOG("");
}

TEST(a_flash_ends_with_its_timer_too)
{
    begin();
    tikal_light_flash(light);
    LIGHT(&units[made - 1].task)->color.a = 100.0F;
    CHECK_INT(life(&units[made - 1].task), 19);
}

TEST(a_move_goes_its_distance_toward_the_point)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 to = {1.0F, 5.0F, 7.0F};

    world_begin();
    tikal_light_move_toward(&pos, &to, 10.0F);
    CHECK_VEC(pos, 1.0F, 8.0F, 11.0F, 1e-5F);
}

TEST(works_laid_out_otherwise_are_left_alone)
{
    same_place = 0;
    begin();
    CHECK_PTR(light->draw, NULL);
    spark = task_create(TASK_WORK, 6, tikal_spark_step);
    tikal_spark_init(spark, &origin, 4.0F, 1.0F);
    CHECK_PTR(spark->draw, NULL);
}
