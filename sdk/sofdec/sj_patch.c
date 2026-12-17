/* middleware wrapper for SJ_SplitChunk */
#include <sg_xpt.h>
#include <sj.h>

void mwSjSplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2)
{
#ifdef SA_US
    /* the US release copies SJ_SplitChunk's body in place of the call */
    *ck1 = *ck;
    ck2->len = ck1->len;
    if (ck1->len > nbyte) {
        ck1->len = nbyte;
    }
    ck2->data = ck1->data + ck1->len;
    ck2->len -= ck1->len;
#else
    SJ_SplitChunk(ck, nbyte, ck1, ck2);
#endif
}
