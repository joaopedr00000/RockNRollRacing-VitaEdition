#include "input.h"
#include <stdio.h>
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
int main(void)
{
    CHECK(rnrr_pad_mask(0,128,128)==0);
    CHECK(rnrr_pad_mask(RNRR_CROSS|RNRR_L,128,128)==(RNRR_CROSS|RNRR_L));
    CHECK(rnrr_pad_mask(0,0,255)==(RNRR_LEFT|RNRR_DOWN));
    CHECK(rnrr_pad_mask(0,80,176)==0);
    CHECK(rnrr_pad_mask(RNRR_RIGHT,0,128)==RNRR_RIGHT);
    CHECK(rnrr_pad_mask(RNRR_LEFT|RNRR_RIGHT,128,128)==0);
    CHECK(rnrr_pad_mask(RNRR_UP|RNRR_DOWN,128,128)==0);
    CHECK(rnrr_pad_mask(0xf000,128,128)==0);
    for(unsigned i=0;i<12;i++) CHECK(rnrr_pad_mask(1u<<i,128,128)==(1u<<i));
    puts("Vita input mapping tests passed");
    return 0;
}
