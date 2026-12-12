#ifndef RNRR_SCALE2X_H
#define RNRR_SCALE2X_H
#include <stdint.h>
/* Source and destination cannot overlap. Destination holds 4*w*h pixels. */
void rnrr_scale2x(const uint32_t *src,int w,int h,uint32_t *dst);
#endif
