/* src/debug/fog_editor.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "debug/fog_editor.c"

#include "src/smoke/smoke.h"

TEST(fog_editor_init_runs)
{
    smoke_boot();
    fog_editor_init();
    smoke_frames(60);
}

TEST(fog_editor_exec_runs)
{
    smoke_boot();
    fog_editor_exec();
    smoke_frames(60);
}

TEST(fog_editor_reset_runs)
{
    smoke_boot();
    fog_editor_reset();
    smoke_frames(60);
}

TEST(fun_8c0a8d62_runs)
{
    smoke_boot();
    fun_8c0a8d62();
    smoke_frames(60);
}

TEST(fog_editor_set_tables_runs)
{
    smoke_boot();
    fog_editor_set_tables((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(fog_editor_set_color_runs)
{
    smoke_boot();
    fog_editor_set_color((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fog_editor_set_density_runs)
{
    smoke_boot();
    fog_editor_set_density((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_8c0a8da0_runs)
{
    smoke_boot();
    fun_8c0a8da0(0, 0);
    smoke_frames(60);
}

TEST(fog_editor_make_table_runs)
{
    smoke_boot();
    fog_editor_make_table(0, 0, 1.0F);
    smoke_frames(60);
}
