/* the shared tests of a character's hands: he grips or lifts what he
 * touches by its kind, takes it in the lift, throws it or puts it down, and
 * lets go at the throw's frame. include it after character_situations.h,
 * and give GRAB_TESTS his traits */
#ifndef GRAB_CASES_H
#define GRAB_CASES_H

typedef Bool grab_fn(struct task_work *work, struct task_motion *motion,
                     struct player *record);

/* only the US release sounds some lifts */
#ifndef SE_LIFT
#define SE_LIFT 0
#endif

struct grab_traits {
    int character;
    grab_fn *grab;
    grab_fn *take;
    grab_fn *throw_it;
    grab_fn *release; /* or NULL, for one with tests of his own */
    int grip, lift, hold, put_down, throwing, air_throw, stand,
        fall; /* modes */
    int act_grip, act_lift, act_lift_small, act_put_down, act_throw,
        act_throw_at, act_air_throw, act_air_throw_at, act_fall;
    Bool head_on; /* he grabs only what he faces head on */
    Bool trots; /* the lift slows him to a trot */
    Float lift_frame;
    Float put_down_frame, throw_frame, throw_at_frame;
    Float ahead, up, at; /* a throw's speeds, and one at a target's */
    int se_lift; /* or 0, for one who sounds it otherwise */
    int se_throw;
};

static int hands_set_down;
static Bool hands_face_it; /* whether the US turn to the thing finds it */

#ifdef SA_US
void player_put_down_held(struct task_work *own, struct task_work *held,
                          struct player *record)
{
    CHECK_PTR(own, &work);
    CHECK_PTR(held, &prop_work);
    CHECK_PTR(record, motion.record);
    hands_set_down++;
}
#endif

/* he touches a thing of kind ahead of him, at rest, pressing nothing */
static struct player *hands_begin(const struct grab_traits *traits, int kind)
{
    struct player *record;

    reset();
    record = start(0, traits->character);
    memset(near_tasks, 0, sizeof near_tasks[0] * 4);
    prop_setup(record);
    record->held = NULL;
    prop_work.id = (Sint8)kind;
    memset(&work.ang, 0, sizeof work.ang);
    memset(&work.pos, 0, sizeof work.pos);
    memset(&motion.speed, 0, sizeof motion.speed);
    memset(&record->speed, 0, sizeof record->speed);
    record->consts.trot_speed = 1.5F;
    record->anim.action = 98;
    record->anim.frame = 0.0F;
    motion.aim.y = 0;
    work.mode = 99;
    work.flags = PLAYER_ON_LAND;
    work.collision->flags = COLLISION_HIT | COLLISION_HIT_SIDE;
    work.collision->hit = &prop_collision;
    hit_normal.x = -1.0F;
    hit_normal.y = hit_normal.z = 0.0F;
    hit_normal_found = TRUE;
    pad_records[0].press = pad_records[0].on = 0;
    hands_set_down = 0;
    hands_face_it = TRUE;
    heard = 0;
    return record;
}

static void hands_check(int mode, int action)
{
    CHECK_INT(work.mode, mode);
    CHECK_INT(motion.record->anim.action, action);
}

static void hands_grab_by_kind(const struct grab_traits *traits)
{
    struct player *record;
    Bool big = traits->character == CHARACTER_BIG;

    /* unpressed, he grabs nothing */
    record = hands_begin(traits, CARRY_KIND_MEDIUM);
    CHECK(!traits->grab(&work, &motion, record));
    hands_check(99, 98);
    /* a medium thing he grips to push */
    pad_records[0].press = pad_grab_buttons;
    CHECK(traits->grab(&work, &motion, record));
    hands_check(traits->grip, traits->act_grip);
    CHECK_PTR(record->held, &prop_task);
    CHECK(work.flags & PLAYER_HOLDING);
    /* one that shakes he grips without holding it */
    record = hands_begin(traits, CARRY_KIND_SHAKE);
    pad_records[0].press = pad_grab_buttons;
    CHECK(traits->grab(&work, &motion, record));
    hands_check(traits->grip, traits->act_grip);
    CHECK_PTR(record->held, NULL);
    CHECK(!(work.flags & PLAYER_HOLDING));
    /* a small one he lifts */
    record = hands_begin(traits, CARRY_KIND_SMALL);
    pad_records[0].press = pad_grab_buttons;
    record->speed.x = 2.0F;
    CHECK(traits->grab(&work, &motion, record));
    hands_check(traits->lift, traits->act_lift_small);
    CHECK_FLOAT(record->speed.x, traits->trots ? 1.5F : 2.0F);
    CHECK_PTR(record->held, NULL);
    record = hands_begin(traits, CARRY_KIND_SMALL);
    pad_records[0].press = pad_grab_buttons;
    record->speed.x = 1.0F;
    CHECK(traits->grab(&work, &motion, record));
    CHECK_FLOAT(record->speed.x, 1.0F);
    /* a large one only Big moves */
    record = hands_begin(traits, CARRY_KIND_LARGE);
    pad_records[0].press = pad_grab_buttons;
    CHECK_INT(traits->grab(&work, &motion, record), big);
    CHECK_INT(work.mode, big ? traits->grip : 99);
}

static void hands_grab_by_facing(const struct grab_traits *traits)
{
    int i;

    for (i = 0; i < 4; i++) {
        struct player *record = hands_begin(traits, CARRY_KIND_SMALL);

        pad_records[0].press = pad_grab_buttons;
        work.ang.y = 0x10 + (i * 0x2a00);
        CHECK_INT(traits->grab(&work, &motion, record),
                  i == 0 || !traits->head_on);
    }
}

static void hands_take_in_the_lift(const struct grab_traits *traits)
{
    struct player *record = hands_begin(traits, CARRY_KIND_SMALL);

    work.flags |= COLLISION_TOUCHING;
    record->anim.frame = traits->lift_frame - 0.5F;
    CHECK(!traits->take(&work, &motion, record));
    hands_check(99, 98);
    record->anim.frame = traits->lift_frame;
    CHECK(traits->take(&work, &motion, record));
    CHECK_INT(work.mode, traits->hold);
    CHECK_PTR(record->held, &prop_task);
    CHECK(work.flags & PLAYER_HOLDING);
    CHECK_INT(prop_work.flags, CARRY_HOLDABLE | CARRY_HELD);
    if (traits->se_lift != 0) {
        CHECK_INT(heard, traits->se_lift * 7);
    }
    /* turned from it, or with a thing he can't carry, he gives up */
    record = hands_begin(traits, CARRY_KIND_SMALL);
    work.ang.y = 0x8000;
    record->anim.frame = traits->lift_frame;
    CHECK(!traits->take(&work, &motion, record));
    CHECK_INT(work.mode, traits->stand);
    CHECK_PTR(record->held, NULL);
    record = hands_begin(traits, CARRY_KIND_SHAKE);
    record->anim.frame = traits->lift_frame;
    traits->take(&work, &motion, record);
    CHECK_PTR(record->held, NULL);
    CHECK(!(work.flags & PLAYER_HOLDING));
    CHECK_INT(prop_work.flags, CARRY_HOLDABLE);
}

/* he holds the thing, and presses the button or not */
static struct player *hands_hold(const struct grab_traits *traits, Bool press)
{
    struct player *record = hands_begin(traits, CARRY_KIND_SMALL);

    record->held = &prop_task;
    prop_work.flags |= CARRY_HELD;
    work.flags |= PLAYER_HOLDING;
    pad_records[0].press = press ? pad_grab_buttons : 0;
    return record;
}

static void hands_throw_or_put_down(const struct grab_traits *traits)
{
    struct player *record;
    int target;

    record = hands_hold(traits, FALSE);
    CHECK(!traits->throw_it(&work, &motion, record));
    hands_check(99, 98);
    record = hands_hold(traits, TRUE);
    record->speed.x = 1.4F;
    CHECK(traits->throw_it(&work, &motion, record));
    CHECK_INT(work.mode, traits->put_down);
    CHECK_FLOAT(record->speed.x, 0.0F);
    CHECK_PTR(record->held, &prop_task);
    prop_work.id = CARRY_KIND_MEDIUM;
    traits->throw_it(&work, &motion, record);
    hands_check(traits->put_down, traits->act_put_down);
    for (target = 0; target < 2; target++) {
        record = hands_hold(traits, TRUE);
        near_tasks[0].work = target ? &prop_work : NULL;
        record->speed.x = 1.5F;
        CHECK(traits->throw_it(&work, &motion, record));
        hands_check(traits->throwing,
                    target ? traits->act_throw_at : traits->act_throw);
        CHECK_FLOAT(record->speed.x, 1.5F);
        record = hands_hold(traits, TRUE);
        near_tasks[0].work = target ? &prop_work : NULL;
        work.flags &= ~PLAYER_ON_GROUND;
        CHECK(traits->throw_it(&work, &motion, record));
        hands_check(traits->air_throw,
                    target ? traits->act_air_throw_at : traits->act_air_throw);
    }
    if (traits->release == NULL) {
        return; /* he sees to the rest elsewhere */
    }
    /* what he held gone from his hands, he stands or falls */
    record = hands_hold(traits, FALSE);
    work.flags &= ~PLAYER_HOLDING;
    CHECK(traits->throw_it(&work, &motion, record));
    CHECK_INT(work.mode, traits->stand);
    CHECK_PTR(record->held, NULL);
    CHECK_INT(prop_work.flags, CARRY_HOLDABLE);
    record = hands_hold(traits, FALSE);
    work.flags = 0;
    CHECK(traits->throw_it(&work, &motion, record));
    hands_check(traits->fall, traits->act_fall);
}

/* a step of the release at frame of action, turned a quarter. TRUE when he
 * lets go */
static Bool hands_release(const struct grab_traits *traits, int action,
                          Float frame)
{
    struct player *record = motion.record;
    Bool gone;

    record->anim.action = (Uint16)action;
    record->anim.frame = frame;
    work.ang.y = 0x4000;
    prop_motion.speed.x = prop_motion.speed.y = prop_motion.speed.z = 0.0F;
    gone = traits->release(&work, &motion, record);
    CHECK_PTR(record->held, gone ? NULL : &prop_task);
    CHECK_INT((work.flags & PLAYER_HOLDING) != 0, !gone);
    CHECK_INT((prop_work.flags & CARRY_HELD) != 0, !gone);
    return gone;
}

static void hands_check_toss(Float x, Float y, Float z)
{
    CHECK_NEAR(prop_motion.speed.x, x, 1e-4F);
    CHECK_NEAR(prop_motion.speed.y, y, 1e-4F);
    CHECK_NEAR(prop_motion.speed.z, z, 1e-4F);
}

static void hands_let_go_at_the_frame(const struct grab_traits *traits)
{
    struct player *record;
    Float side;

    /* which way ahead is, turned a quarter */
    {
        NJS_VECTOR ahead;

        hands_hold(traits, FALSE);
        work.ang.y = 0x4000;
        ahead.x = 1.0F;
        ahead.y = ahead.z = 0.0F;
        player_turn_to_world(&work, &ahead);
        side = ahead.z;
        CHECK_NEAR(_builtin_fabsf(side), 1.0F, 1e-5F);
    }
    hands_hold(traits, FALSE);
    CHECK(!hands_release(traits, traits->act_throw, traits->throw_frame - 1));
    CHECK(!hands_release(traits, traits->act_throw, traits->throw_frame + 1));
    CHECK(!hands_release(traits, traits->act_air_throw, 5.0F));
    CHECK(!hands_release(traits, traits->act_put_down, 5.0F));
    CHECK(!hands_release(traits, traits->act_fall, traits->throw_frame));
    CHECK_INT(heard, 0);
    CHECK(hands_release(traits, traits->act_throw, traits->throw_frame));
    hands_check_toss(0.0F, traits->up, traits->ahead * side);
    CHECK_INT(heard, traits->se_throw * 7);
    hands_hold(traits, FALSE);
    CHECK(hands_release(traits, traits->act_air_throw, 6.0F));
    hands_check_toss(0.0F, traits->up, traits->ahead * side);
    CHECK_INT(heard, traits->se_throw * 7);
    /* put down, it isn't tossed */
    hands_hold(traits, FALSE);
    CHECK(hands_release(traits, traits->act_put_down, traits->put_down_frame));
    hands_check_toss(0.0F, 0.0F, 0.0F);
    CHECK_INT(heard, 0);
#ifdef SA_US
    CHECK_INT(hands_set_down, traits->character != CHARACTER_BIG);
#endif
    /* with nothing in them, his hands are only let go */
    record = hands_hold(traits, FALSE);
    record->held = NULL;
    CHECK(traits->release(&work, &motion, record));
    CHECK(!(work.flags & PLAYER_HOLDING));
    CHECK(!traits->release(&work, &motion, record));
}

static void hands_throw_at_the_nearest(const struct grab_traits *traits)
{
    static struct task_work others[3];
    static struct collision_work collisions[3];
    static struct collision_shape shapes[3];
    static const Float far[3] = {50.0F, 20.0F, 30.0F};
    int i, air;

    for (air = 0; air < 2; air++) {
        int action = air ? traits->act_air_throw_at : traits->act_throw_at;
        Float frame = air ? 7.0F : traits->throw_at_frame;

        hands_hold(traits, FALSE);
        memset(others, 0, sizeof others);
        memset(shapes, 0, sizeof shapes);
        for (i = 0; i < 3; i++) {
            others[i].collision = &collisions[i];
            collisions[i].shapes = &shapes[i];
            near_tasks[i].work = &others[i];
            near_tasks[i].distance = far[i];
        }
        near_tasks[3].work = NULL;
        /* 30 and 40 to the sides make 50, and 120 up */
        work.pos.x = 1.0F;
        work.pos.y = 2.0F;
        work.pos.z = 3.0F;
        others[1].pos.x = 21.0F;
        others[1].pos.y = 102.0F;
        others[1].pos.z = 23.0F;
        shapes[1].center.x = 10.0F;
        shapes[1].center.y = 20.0F;
        shapes[1].center.z = 20.0F;
        CHECK(!hands_release(traits, action, frame - 1.0F));
        CHECK(hands_release(traits, action, frame));
        CHECK_NEAR(_builtin_fabsf(prop_motion.speed.z),
                   traits->at * 5.0F / 13.0F, 1e-4F);
        CHECK_NEAR(prop_motion.speed.y, traits->at * 12.0F / 13.0F, 1e-4F);
        CHECK_NEAR(prop_motion.speed.x, 0.0F, 1e-4F);
        CHECK_INT(heard, traits->se_throw * 7);
        /* none near, he keeps it */
        hands_hold(traits, FALSE);
        CHECK(!hands_release(traits, action, frame));
    }
}

#define GRAB_TESTS(traits)                                                     \
    TEST(he_grabs_a_thing_by_its_kind)                                         \
    {                                                                          \
        hands_grab_by_kind(&(traits));                                         \
    }                                                                          \
    TEST(he_grabs_a_thing_by_the_way_he_faces)                                 \
    {                                                                          \
        hands_grab_by_facing(&(traits));                                       \
    }                                                                          \
    TEST(he_takes_a_thing_in_the_lift)                                         \
    {                                                                          \
        hands_take_in_the_lift(&(traits));                                     \
    }                                                                          \
    TEST(a_press_throws_what_he_holds_or_puts_it_down)                         \
    {                                                                          \
        hands_throw_or_put_down(&(traits));                                    \
    }

#define RELEASE_TESTS(traits)                                                  \
    TEST(he_lets_go_at_the_throws_frame)                                       \
    {                                                                          \
        hands_let_go_at_the_frame(&(traits));                                  \
    }                                                                          \
    TEST(he_throws_at_the_nearest_thing_near)                                  \
    {                                                                          \
        hands_throw_at_the_nearest(&(traits));                                 \
    }

#endif
