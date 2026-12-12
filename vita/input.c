#include "input.h"
uint16_t rnrr_pad_mask(uint16_t buttons, uint8_t lx, uint8_t ly)
{
    uint16_t pad = buttons & 0x0fff;
    /* D-pad takes precedence per axis; analog dead zone around 128. */
    if (!(pad & (RNRR_LEFT | RNRR_RIGHT))) {
        if (lx < 80) pad |= RNRR_LEFT;
        else if (lx > 176) pad |= RNRR_RIGHT;
    }
    if (!(pad & (RNRR_UP | RNRR_DOWN))) {
        if (ly < 80) pad |= RNRR_UP;
        else if (ly > 176) pad |= RNRR_DOWN;
    }
    if ((pad & (RNRR_LEFT | RNRR_RIGHT)) == (RNRR_LEFT | RNRR_RIGHT))
        pad &= ~(RNRR_LEFT | RNRR_RIGHT);
    if ((pad & (RNRR_UP | RNRR_DOWN)) == (RNRR_UP | RNRR_DOWN))
        pad &= ~(RNRR_UP | RNRR_DOWN);
    return pad;
}
