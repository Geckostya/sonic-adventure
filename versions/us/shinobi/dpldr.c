/* new in the US release: hand the console to another program on the disc.
 * the names are placeholders */
#include <sg_xpt.h>
#include <shinobi.h>

void sbExitSystem(void);

/* load the file name from the disc's root to dest, stop the system, and jump
 * to dest. with no such file, it jumps to whatever dest holds. mode goes
 * unused */
Sint32 us_dpldr_run_8c644d98(const char *name, void *dest, Sint32 mode)
{
    GDFS gdfs;
    Sint32 sectors;

    gdFsChangeDir("/");
    gdfs = gdFsOpen(name, NULL);
    if (gdfs != NULL) {
        gdFsGetFileSctSize(gdfs, &sectors);
        gdFsRead(gdfs, sectors, dest);
        gdFsClose(gdfs);
    }
    sbExitSystem();
    ((void (*)(void))dest)();
    return 1;
}

/* run the disc's loader, sg_dpldr.bin, from the system area's 0x8c008300 */
void us_sofdec_finish_8c644de4(void)
{
    us_dpldr_run_8c644d98("sg_dpldr.bin", (void *)0x8c008300, 1);
}
