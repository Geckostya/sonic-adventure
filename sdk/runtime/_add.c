#include <multiprec.h>

#ifdef SA_US
/* the US release's _add walks a pointer down to the first byte, where the
 * JP one counts n down. it steps a copy of from, f, so from keeps R5 for
 * the pointer into to and f takes R6, as the US build has them */
void _add(unsigned char *to, unsigned char *from, int n)
{
    int sum;
    int carry = 0;
    unsigned char *p;
    unsigned char *f;

    sum = n - 1;
    f = from + sum;
    p = to + sum;
    for (; p >= to; --p, --f) {
        *p = sum = *p + *f + carry;
        carry = sum / 256;
    }
}
#else
void _add(unsigned char *to, unsigned char *from, int n)
{
    int sum;
    int carry = 0;

    --n;
    from += n;
    to += n;
    for (; n >= 0; --n, --from, --to) {
        /* @hack spelling: the store and the sum in one statement, which keeps
         * the sum in R14 and carry in R7 (MOV #0,R7 at 0x8c1281c4); as two
         * statements, the two trade and 8 of 31 words differ in each image */
        *to = sum = *to + *from + carry;
        carry = sum / 256;
    }
}
#endif
