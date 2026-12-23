/* the shared test of how a request ends a character's guard, which he has
 * as he attacks. every request that uncurls him from a ball ends it; out of
 * one, some leave it be. include it after character_situations.h, and give
 * REQUEST_TEST the character's answer to a request */
#ifndef REQUEST_CASES_H
#define REQUEST_CASES_H

#define ATTACK_REQUESTS 50

typedef Bool request_fn(struct task_work *work, struct task_motion *motion,
                        struct player *record);

/* what becomes of a guard as request comes: 'k' kept, 'e' ended, 'b' ended
 * only from a ball, 's' ended only out of one, and 'g' ended with the ball
 * kept */
static char attack_after(request_fn *answer, int character, int request)
{
    Bool kept[2];
    int ball;

    for (ball = 0; ball < 2; ball++) {
        struct player *record;

        reset();
        record = start(0, character);
        memset(near_tasks, 0, sizeof near_tasks[0] * 4);
        prop_setup(record);
        work.mode = 0;
        work.flags = PLAYER_REQUEST | (ball ? PLAYER_ATTACKING : PLAYER_GUARD);
        work.submode = (Sint8)request;
        if (request == PLAYER_MODE_HOLD) {
            PLAYER_VARS(&work)->arg.carry = &prop_task;
        } else if (request == PLAYER_MODE_PATH ||
                   request == PLAYER_MODE_PATH_SPIN ||
                   request == PLAYER_MODE_JOIN_PATH ||
                   request == PLAYER_MODE_PATH_SLIDE ||
                   request == PLAYER_MODE_HANG ||
                   request == PLAYER_MODE_LEDGE) {
            PLAYER_VARS(&work)->arg.path = &straight_path;
        }
        answer(&work, &motion, record);
        kept[ball] = (work.flags & PLAYER_GUARD) != 0;
    }
    if (!kept[1] && (work.flags & PLAYER_BALL)) {
        return 'g';
    }
    return kept[0] ? (kept[1] ? 'k' : 'b') : (kept[1] ? 's' : 'e');
}

/* pinned has a letter for each request from 1 */
static void requests_end_attacks(request_fn *answer, int character,
                                 const char *pinned)
{
    char got[ATTACK_REQUESTS + 1];
    int i;

    for (i = 0; i < ATTACK_REQUESTS; i++) {
        got[i] = attack_after(answer, character, i + 1);
    }
    got[ATTACK_REQUESTS] = '\0';
    CHECK_STR(got, pinned);
}

#define REQUEST_TEST(name, answer, character, pinned)                          \
    TEST(name)                                                                 \
    {                                                                          \
        requests_end_attacks(answer, character, pinned);                       \
    }

#endif
