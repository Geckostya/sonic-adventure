/* modules/stg09/path_camera.c: Casinopolis's path cameras: each one's settings,
 * and the cases the four stages' cameras share */
#include "check.h"

#include <ninja.h>

#include "stg09/path_camera.c"

#define PC(name) casino_path_camera_##name
#define PATH_CAMERA casino_path_camera
#define LOST_TIMER (REST + 1)
#define HOLDERS 6
#define ENTRIES                                                                \
    {casino_path_camera_0, &casino_path_cameras[0]},                           \
        {casino_path_camera_1, &casino_path_cameras[0]},                       \
        {casino_path_camera_2, &casino_path_cameras[0]},                       \
        {casino_path_camera_3, &casino_path_cameras[0]},                       \
        {casino_path_camera_4, &casino_path_cameras[0]},                       \
        {casino_path_camera_5, &casino_path_cameras[0]},                       \
        {casino_path_camera_6, &casino_path_cameras[0]},                       \
        {casino_path_camera_7, &casino_path_cameras[1]},

#include "modules/stg07/path_camera_cases.h"
