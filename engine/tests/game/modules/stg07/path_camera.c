/* modules/stg07/path_camera.c: Lost World's path cameras: each one's settings,
 * and the cases the four stages' cameras share */
#include "check.h"

#include <ninja.h>

#include "stg07/path_camera.c"

#define PC(name) ruin_path_camera_##name
#define PATH_CAMERA ruin_path_camera
#define LOST_TIMER 0
#define HOLDERS 3
#define ENTRIES                                                                \
    {ruin_path_camera_0, &ruin_path_camera_setting},                           \
    {                                                                          \
        ruin_path_camera_1, &ruin_path_camera_setting                          \
    }

#include "modules/stg07/path_camera_cases.h"
