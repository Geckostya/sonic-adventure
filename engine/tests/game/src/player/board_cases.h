/* the shared tests of a character on his board: he leans the way the stick
 * turns him, his action's frame easing toward the lean, crouches with a
 * button held, and stands once he is slow. include it after
 * character_situations.h, and define BOARD_SET as the character's step that
 * chooses the action, BOARD_LEFT and BOARD_RIGHT as his leans, and
 * BOARD_SLOWEST as what he does after ACTION_BOARD_SLOW */
#ifndef BOARD_CASES_H
#define BOARD_CASES_H

/* a step from action at frame, driven by the stick or with it let go. the
 * new action, with the frame checked */
static int leant(int action, Float frame, Float drive, Bool stick,
                 Uint32 buttons, Float speed, Float to)
{
    struct player *record;

    reset();
    record = start(0, BOARD_CHARACTER);
    work.flags = PLAYER_ON_LAND;
    record->launch_steps = 0;
    record->anim.action = (Uint16)action;
    record->anim.frame = frame;
    record->speed.x = speed;
    motion.drive = drive;
    pad_sticks[0].stroke = stick ? 1.0F : 0.0F;
    pad_records[0].on = buttons;
    BOARD_SET(&work, &motion, record);
    CHECK_NEAR(record->anim.frame, to, 1e-5F);
    return record->anim.action;
}

TEST(other_actions_leave_his_board_be)
{
    CHECK_INT(leant(ACTION_FALL, 5.0F, 1.0F, TRUE, 0, 9.0F, 5.0F), ACTION_FALL);
    CHECK_INT(
        leant(ACTION_FALL, 5.0F, 0.0F, FALSE, pad_jump_buttons, 0.0F, 5.0F),
        ACTION_FALL);
}

TEST(the_stick_leans_him_on_his_board)
{
    static const int level[4] = {ACTION_BOARD, ACTION_BOARD_CROUCH,
                                 ACTION_BOARD_SLOW, BOARD_SLOWEST};
    int i, right;

    for (right = 0; right < 2; right++) {
        int lean = right ? BOARD_RIGHT : BOARD_LEFT;
        int other = right ? BOARD_LEFT : BOARD_RIGHT;
        Float way = right ? 1.0F : -1.0F;

        /* from level it starts at 0, by at least half a frame a step */
        for (i = 0; i < 4; i++) {
            CHECK_INT(leant(level[i], 7.0F, way * 0.25F, TRUE, 0, 9.0F, 0.5F),
                      lean);
            CHECK_INT(leant(level[i], 7.0F, way * 0.75F, TRUE, 0, 9.0F, 0.75F),
                      lean);
        }
        /* toward 4 and 12 times the drive, and there it stays */
        CHECK_INT(leant(lean, 8.9F, way * 0.5F, TRUE, 0, 9.0F, 9.4F), lean);
        CHECK_INT(leant(lean, 9.0F, way * 0.5F, TRUE, 0, 9.0F, 10.0F), lean);
        CHECK_INT(leant(lean, 9.5F, way * 0.5F, TRUE, 0, 9.0F, 10.0F), lean);
        CHECK_INT(leant(lean, 10.0F, way * 0.5F, TRUE, 0, 9.0F, 10.0F), lean);
        CHECK_INT(leant(lean, 10.5F, way * 0.5F, TRUE, 0, 9.0F, 10.0F), lean);
        CHECK_INT(leant(lean, 12.0F, way * 0.5F, TRUE, 0, 9.0F, 11.5F), lean);
        CHECK_INT(leant(lean, 15.0F, way * 0.75F, TRUE, 0, 9.0F, 14.25F), lean);
        /* leaning the other way he comes level first, two frames a step */
        CHECK_INT(leant(other, 5.0F, way * 0.5F, TRUE, 0, 9.0F, 3.0F), other);
        CHECK_INT(leant(other, 1.5F, way * 0.5F, TRUE, 0, 9.0F, 0.0F), other);
        CHECK_INT(leant(other, 0.0F, way * 0.75F, TRUE, 0, 9.0F, 0.75F), lean);
    }
}

TEST(undriven_or_let_go_he_comes_level_on_his_board)
{
    static const int leans[2] = {BOARD_LEFT, BOARD_RIGHT};
    int i, stick;

    reset(); /* which sets the masks of buttons read below */
    for (i = 0; i < 2; i++) {
        for (stick = 0; stick < 2; stick++) {
            CHECK_INT(leant(leans[i], 5.0F, 0.0F, stick, 0, 9.0F, 4.0F),
                      leans[i]);
            CHECK_INT(leant(leans[i], 1.0F, 0.0F, stick, 0, 9.0F, 0.0F),
                      ACTION_BOARD);
            CHECK_INT(leant(leans[i], 0.5F, 0.0F, stick, pad_jump_buttons, 9.0F,
                            0.0F),
                      ACTION_BOARD_CROUCH);
            CHECK_INT(leant(leans[i], 0.5F, 0.0F, stick, pad_action_buttons,
                            9.0F, 0.0F),
                      ACTION_BOARD_CROUCH);
        }
    }
}

TEST(a_button_crouches_him_and_a_slow_board_stands_him)
{
    static const int level[3] = {ACTION_BOARD, ACTION_BOARD_SLOW,
                                 BOARD_SLOWEST};
    Float slow = PLAYER_BOARD_SPEED * 0.3F;
    int i, stick;

    reset(); /* which sets the masks of buttons read below */
    for (i = 0; i < 3; i++) {
        for (stick = 0; stick < 2; stick++) {
            CHECK_INT(leant(level[i], 5.0F, 0.0F, stick, pad_jump_buttons, 9.0F,
                            5.0F),
                      ACTION_BOARD_CROUCH);
            CHECK_INT(leant(level[i], 5.0F, 0.0F, stick, pad_action_buttons,
                            0.0F, 5.0F),
                      ACTION_BOARD_CROUCH);
        }
        CHECK_INT(leant(level[i], 5.0F, 0.0F, TRUE, 0, 0.0F, 5.0F), level[i]);
        CHECK_INT(leant(level[i], 5.0F, 0.0F, FALSE, 0, slow, 5.0F), level[i]);
    }
    CHECK_INT(leant(ACTION_BOARD, 5.0F, 0.0F, FALSE, 0, slow - 0.01F, 5.0F),
              ACTION_BOARD_SLOW);
    CHECK_INT(
        leant(ACTION_BOARD_SLOW, 5.0F, 0.0F, FALSE, 0, slow - 0.01F, 5.0F),
        BOARD_SLOWEST);
    CHECK_INT(leant(BOARD_SLOWEST, 5.0F, 0.0F, FALSE, 0, 0.0F, 5.0F),
              BOARD_SLOWEST);
}

#endif
