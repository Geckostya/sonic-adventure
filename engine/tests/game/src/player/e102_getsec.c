/* src/player/e102_getsec.c: the seconds E-102 gets, rising in the world */
#include "check.h"
#include "fakes/xmtrx.h"

#include "player/e102_getsec.c"

static NJS_MATRIX stack[8];
static struct task task;
static struct task_work work, camera, from;
static Bool no_task;
static int destroys, blends, materials, untimed, begins;
static NJS_TEXLIST *texture;
static struct {
    int number;
    NJS_POINT3 at;
} sprites[8];
static int count;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 2);
    if (no_task) {
        return NULL;
    }
    task.work = &work;
    task.step = step;
    return &task;
}

void task_destroy(struct task *of)
{
    CHECK_PTR(of, &task);
    destroys++;
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->a, 1.0F);
    materials++;
}

/* sdk.a keeps these beside njSetConstantMaterial */
void njControl3D(Uint32 flags)
{
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njColorBlendingMode(Int target, Int mode)
{
    CHECK_INT(mode, target == NJD_SOURCE_COLOR
                        ? NJD_COLOR_BLENDING_SRCALPHA
                        : NJD_COLOR_BLENDING_INVSRCALPHA);
    blends++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture = list;
    return 1;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(sp, &lockon_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_INT(untimed, 1);
    sprites[count].number = n;
    njCalcPoint(NULL, &zero, &sprites[count++].at);
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
    begins += begin;
}

static void create(int seconds)
{
    njInitMatrix(stack, 8, 0);
    camera_work = &camera;
    from.pos.x = 10.0F;
    from.pos.y = 20.0F;
    from.pos.z = 30.0F;
    frame_step = 0;
    frame_later_draws = FALSE;
    count = 0;
    memset(&work, 0, sizeof work);
    e102_getsec_create(&from, seconds);
}

/* the sprites drawn: the backdrop, then the digits from the last */
static void check_digits(int seconds, int digits, const int *want)
{
    int i;

    create(seconds);
    task.step(&task);
    CHECK_INT(count, digits + 1);
    CHECK_INT(sprites[0].number, E102TIME_GETSECBG);
    for (i = 0; i < digits; i++) {
        CHECK_INT(sprites[i + 1].number, want[i]);
    }
}

TEST(a_count_draws_its_digits_from_the_last)
{
    static const int zero[] = {0}, nine[] = {9}, ten[] = {0, 1},
                     most_of_two[] = {9, 9}, hundred[] = {0, 0, 1},
                     many[] = {3, 2, 1}, too_many[] = {4, 3, 2};

    check_digits(0, 1, zero);
    check_digits(9, 1, nine);
    check_digits(10, 2, ten);
    check_digits(99, 2, most_of_two);
    check_digits(100, 3, hundred);
    check_digits(123, 3, many);
    /* a fourth digit is lost */
    check_digits(1234, 3, too_many);
}

TEST(a_count_draws_with_its_own_texture_and_blend)
{
    create(5);
    task.step(&task);
    CHECK_PTR(texture, &e102time_texlist);
    CHECK_INT(materials, 1);
    CHECK_INT(blends, 2);
    CHECK_INT(untimed, 0);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_count_faces_the_camera_from_10_nearer)
{
    create(12);
    task.step(&task);
    /* with the camera straight on, half a turn about x sets -10 to +10,
     * and x stays */
    CHECK_NEAR(sprites[0].at.x, 10.0F, 0.01F);
    CHECK_NEAR(sprites[0].at.y, 20.0F, 0.01F);
    CHECK_NEAR(sprites[0].at.z, 40.0F, 0.01F);
    CHECK_NEAR(sprites[1].at.x, 2.0F, 0.01F);
    CHECK_NEAR(sprites[2].at.x, -6.0F, 0.01F);
    camera.ang.y = 0x4000;
    create(12);
    camera.ang.y = 0x4000;
    task.step(&task);
    CHECK_NEAR(sprites[0].at.x, 20.0F, 0.01F);
    CHECK_NEAR(sprites[0].at.z, 30.0F, 0.01F);
    CHECK_NEAR(sprites[1].at.z, 38.0F, 0.01F);
}

TEST(a_count_rises_120_steps_and_ends)
{
    int steps = 0;

    create(5);
    task.step(&task);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK_INT(work.mode, GETSEC_RISE);
    while (destroys == 0 && steps < 200) {
        count = 0;
        task.step(&task);
        steps++;
        if (steps == 1) {
            CHECK_NEAR(work.pos.y, 20.3F, 0.001F);
        }
    }
    CHECK_NEAR(steps, 120, 1);
    CHECK_NEAR(work.pos.y, 20.0F + (steps * 0.3F), 0.01F);
    /* the last step draws nothing */
    CHECK_INT(count, 0);
}

TEST(a_count_ends_at_just_its_age)
{
    create(5);
    task.step(&task);
    VARS(&work)->age = 1.0F - (1.0F / 120.0F);
    task.step(&task);
    CHECK_FLOAT(VARS(&work)->age, 1.0F);
    CHECK_INT(destroys, 1);
}

TEST(a_count_draws_once_a_frame_or_for_the_second_picture)
{
    create(5);
    frame_step = 1;
    task.step(&task);
    CHECK_INT(count, 0);
    CHECK_INT(begins, 0);
    task.step(&task);
    CHECK_NEAR(work.pos.y, 20.3F, 0.001F);
    frame_later_draws = TRUE;
    task.step(&task);
    CHECK_INT(count, 2);
    frame_step = 2;
    task.step(&task);
    CHECK_INT(count, 2);
}

TEST(no_task_no_count)
{
    no_task = TRUE;
    create(5);
    CHECK(task.step == NULL);
}
