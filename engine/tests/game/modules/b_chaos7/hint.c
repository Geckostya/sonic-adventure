/* modules/b_chaos7/hint.c: when Tikal's hint shows */
#include "check.h"

#include "b_chaos7/hint.c"

#include "modules/b_chaos0/children.h"

static int retries, shown;

int stage_get_retries(void)
{
    return retries;
}

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    CHECK_PTR(pages, chaos7_hint_pages);
    CHECK_INT(voice, 855);
    shown++;
    return NULL;
}

TEST(it_shows_once_after_a_retry)
{
    int i;

    children_begin();
    task_create(TASK_WORK, 1, chaos7_hint_step);
    for (i = 0; i < 100; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(shown, 0);
    retries = 1;
    memset(CHILD(0), 0, sizeof *CHILD(0));
    for (i = 0; i < 60; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(shown, 0);
    STEP_CHILD(0);
    CHECK_INT(shown, 1);
    CHECK_INT((int)VARS(CHILD(0))->wait, 720);
    for (i = 0; i < 2000; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(shown, 1);
    CHECK_INT((int)VARS(CHILD(0))->wait, 0);
}
