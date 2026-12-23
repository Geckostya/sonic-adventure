/* the menus' camera collisions, src/camera/advertise.c: room for the most
 * collisions a layout may hold, and the layout that points into it */
#include "check.h"

#include "camera/advertise.c"

TEST(the_collisions_have_room_for_the_editors_most)
{
    CHECK_INT(sizeof advertise_collisions / sizeof advertise_collisions[0],
              CAMERA_COLLISIONS_MAX);
    CHECK_INT(CAMERA_COLLISIONS_MAX, 0x1ff);
}

TEST(the_layout_is_one_global)
{
    struct camera_layout *layout = &camera_advertise_layout;

    /* the build's stub data leaves it empty; the image's holds one */
    CHECK(layout->count == 0 || layout->count == 1);
    CHECK(layout->collisions == NULL ||
          layout->collisions == advertise_collisions);
}
