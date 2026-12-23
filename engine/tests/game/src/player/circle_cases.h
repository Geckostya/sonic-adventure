/* the shared tests of a character circling a pole: the stick turns him
 * left or right, past its dead zone alone, and dropping he lands at the
 * pole's foot. include it after character_situations.h, and give
 * CIRCLE_TESTS his traits */
#ifndef CIRCLE_CASES_H
#define CIRCLE_CASES_H

struct circle_traits {
    void (*choose)(struct task_work *work, struct task_motion *motion,
                   struct player *record);
    int character;
    int circle, down, left, right; /* his modes */
    int act_circle, act_left, act_right, act_land;
};

/* from mode with the stick at x, the mode he takes, whose action it checks */
static int circled(const struct circle_traits *traits, int mode, int x)
{
    struct player *record;

    reset();
    record = start(0, traits->character);
    prop_setup(record);
    prop_work.id = CARRY_KIND_LARGE;
    work.mode = (Sint8)mode;
    work.flags = 0;
    work.timer = 5;
    record->anim.action = 98;
    pad_records[0].on = pad_records[0].press = 0;
    pad_records[0].x1 = (Sint16)x;
    traits->choose(&work, &motion, record);
    CHECK_PTR(record->held, &prop_task);
    CHECK_INT(record->anim.action,
              work.mode == mode             ? 98
              : work.mode == traits->circle ? traits->act_circle
              : work.mode == traits->left   ? traits->act_left
                                            : traits->act_right);
    return work.mode;
}

static void circle_by_the_stick(const struct circle_traits *traits)
{
    CHECK_INT(circled(traits, traits->circle, 0), traits->circle);
    CHECK_INT(circled(traits, traits->circle, 12), traits->circle);
    CHECK_INT(circled(traits, traits->circle, 13), traits->right);
    CHECK_INT(circled(traits, traits->circle, -12), traits->circle);
    CHECK_INT(circled(traits, traits->circle, -13), traits->left);
    CHECK_INT(circled(traits, traits->left, -13), traits->left);
    CHECK_INT(circled(traits, traits->left, -12), traits->left);
    CHECK_INT(circled(traits, traits->left, -11), traits->circle);
    CHECK_INT(circled(traits, traits->right, 13), traits->right);
    CHECK_INT(circled(traits, traits->right, 12), traits->right);
    CHECK_INT(circled(traits, traits->right, 11), traits->circle);
}

static void circle_down_to_the_foot(const struct circle_traits *traits)
{
    int i;

    for (i = 0; i < 2; i++) {
        struct player *record;

        circled(traits, traits->circle, 0);
        record = motion.record;
        /* the foot is at 10 + 2 - 4 */
        prop_work.pos.y = 10.0F;
        work.mode = (Sint8)traits->down;
        work.pos.y = i ? 8.0F : 8.1F;
        traits->choose(&work, &motion, record);
        CHECK_INT(work.mode, i ? traits->circle : traits->down);
        CHECK_INT(record->anim.action, i ? traits->act_land : 98);
        CHECK_PTR(record->held, &prop_task);
    }
}

#define CIRCLE_TESTS(traits)                                                   \
    TEST(the_stick_turns_him_round_a_pole)                                     \
    {                                                                          \
        circle_by_the_stick(&(traits));                                        \
    }                                                                          \
    TEST(he_drops_down_a_pole_to_its_foot)                                     \
    {                                                                          \
        circle_down_to_the_foot(&(traits));                                    \
    }

#endif
