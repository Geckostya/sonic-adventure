/* src/debug/seq_editor.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "debug/seq_editor.c"

#include "src/smoke/smoke.h"

TEST(seq_editor_init_runs)
{
    smoke_boot();
    seq_editor_init();
    smoke_frames(60);
}

TEST(seq_editor_exec_runs)
{
    smoke_boot();
    seq_editor_exec();
    smoke_frames(60);
}
