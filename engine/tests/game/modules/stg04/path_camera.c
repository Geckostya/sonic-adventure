/* modules/stg04/path_camera.c: Speed Highway's path cameras: each one's
 * settings, and the cases the four stages' cameras share */
#include "check.h"

#include <ninja.h>

#include "stg04/path_camera.c"

#define PC(name) highway_path_camera_##name
#define PATH_CAMERA highway_path_camera
#define LOST_TIMER 0
#define HOLDERS 3
#define ENTRIES                                                                \
    {highway_path_camera_0, &highway_path_cameras[0]},                         \
        {highway_path_camera_1, &highway_path_cameras[1]},                     \
        {highway_path_camera_2, &highway_path_cameras[2]},                     \
        {highway_path_camera_3, &highway_path_cameras[3]},                     \
        {highway_path_camera_4, &highway_path_cameras[4]},

#include "modules/stg07/path_camera_cases.h"
