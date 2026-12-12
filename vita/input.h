#ifndef RNRR_VITA_INPUT_H
#define RNRR_VITA_INPUT_H
#include <stdint.h>
/* Platform-independent Vita controls. Translate SDK buttons at the edge.
 * SNES mask uses conventional serial order B,Y,Select,Start,Up,Down,Left,Right,A,X,L,R.
 * The runner's actual input contract must be verified before connecting it. */
enum RnrrPad {
 RNRR_CROSS=1u<<0, RNRR_SQUARE=1u<<1, RNRR_SELECT=1u<<2, RNRR_START=1u<<3,
 RNRR_UP=1u<<4, RNRR_DOWN=1u<<5, RNRR_LEFT=1u<<6, RNRR_RIGHT=1u<<7,
 RNRR_CIRCLE=1u<<8, RNRR_TRIANGLE=1u<<9, RNRR_L=1u<<10, RNRR_R=1u<<11
};
uint16_t rnrr_pad_mask(uint16_t buttons, uint8_t lx, uint8_t ly);
#endif
