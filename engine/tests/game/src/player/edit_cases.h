/* the shared tests of a character's edit mode, which flies it about by the
 * stick. include it after character_situations.h, and give EDIT_TESTS the
 * character's step of the mode */
#ifndef EDIT_CASES_H
#define EDIT_CASES_H

typedef void edit_fn(struct task_work *work, struct task_motion *motion,
                     struct player *record);

static int edit_places;

void stage_place_player(struct task_work *placed)
{
    CHECK_PTR(placed, &work);
    edit_places++;
}

/* where a step takes it from 0, 0, 0 with the stick at x, y */
static void edit_check(edit_fn *edit, int character, Uint32 on, int x, int y,
                       Angle camera, Float to_x, Float to_y, Float to_z)
{
    static struct task_work edit_camera;
    struct player *record;

    reset();
    record = start(0, character);
    memset(&work.pos, 0, sizeof work.pos);
    camera_work = &edit_camera;
    edit_camera.ang.y = camera;
    pad_records[0].on = on;
    pad_records[0].x1 = (Sint16)x;
    pad_records[0].y1 = (Sint16)y;
    edit_places = 0;
    edit(&work, &motion, record);
    CHECK_NEAR(work.pos.x, to_x, 2e-3F);
    CHECK_NEAR(work.pos.y, to_y, 2e-3F);
    CHECK_NEAR(work.pos.z, to_z, 2e-3F);
    CHECK_INT(edit_places, 0);
}

static void edit_flies_by_the_stick(edit_fn *edit, int character)
{
    static const int sides[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int i;

    for (i = 0; i < 4; i++) {
        int x = sides[i][0];
        int y = sides[i][1];

        /* 12 is still in the dead zone, and 13 moves as far as 127 */
        edit_check(edit, character, 0, x * 12, y * 12, 0, 0.0F, 0.0F, 0.0F);
        edit_check(edit, character, 0, x * 13, y * 13, 0, (Float)x * 5.0F, 0.0F,
                   (Float)y * 5.0F);
        edit_check(edit, character, 0, x * 127, y * 127, 0, (Float)x * 5.0F,
                   0.0F, (Float)y * 5.0F);
        /* the camera a quarter round */
        edit_check(edit, character, 0, x * 100, y * 100, 0x4000,
                   (Float)y * 5.0F, 0.0F, (Float)x * -5.0F);
        /* with X held, up and down */
        edit_check(edit, character, PDD_DGT_TX, x * 12, y * 12, 0, 0.0F, 0.0F,
                   0.0F);
        edit_check(edit, character, PDD_DGT_TX, x * 13, y * 13, 0, 0.0F,
                   (Float)y * -5.0F, 0.0F);
    }
    edit_check(edit, character, 0, 100, 100, 0, 3.5355F, 0.0F, 3.5355F);
    edit_check(edit, character, PDD_DGT_TX, 100, -1, 0, 0.0F, 5.0F, 0.0F);
}

static void edit_places_the_player(edit_fn *edit, int character)
{
    struct player *record;

    reset();
    record = start(0, character);
    edit_places = 0;
    pad_records[0].press = PDD_DGT_TB;
    edit(&work, &motion, record);
    CHECK_INT(edit_places, 1);
}

#define EDIT_TESTS(edit, character)                                            \
    TEST(the_edit_mode_flies_by_the_stick)                                     \
    {                                                                          \
        edit_flies_by_the_stick(edit, character);                              \
    }                                                                          \
    TEST(the_edit_mode_places_the_player_at_a_press)                           \
    {                                                                          \
        edit_places_the_player(edit, character);                               \
    }

#endif
