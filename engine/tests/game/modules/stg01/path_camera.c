/* modules/stg01/path_camera.c: Emerald Coast's path cameras: each one's
 * settings, and the cases the four stages' cameras share */
#include "check.h"

#include <ninja.h>

#include "stg01/path_camera.c"

#define PC(name) beach_path_camera_##name
#define PATH_CAMERA beach_path_camera
#define LOST_TIMER 0
#define HOLDERS 3
#define ENTRIES                                                                \
    {beach_path_camera_0, &beach_path_cameras[0]},                             \
        {beach_path_camera_1, &beach_path_cameras[0]},                         \
        {beach_path_camera_2, &beach_path_cameras[0]},                         \
        {beach_path_camera_3, &beach_path_cameras[0]},                         \
        {beach_path_camera_4, &beach_path_cameras[0]},                         \
        {beach_path_camera_5, &beach_path_cameras[1]},                         \
        {beach_path_camera_6, &beach_path_cameras[2]},                         \
        {beach_path_camera_7, &beach_path_cameras[0]},

#include "modules/stg07/path_camera_cases.h"
