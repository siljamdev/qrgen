#pragma once

#include <stdint.h>

#include "types.h"

extern uint16_t getPixelSize(int8_t version);
extern void generateImage(int8_t version, int16_t size, Pixel pixels[size][size], const uint8_t data[], uint8_t maskNumber);
extern int16_t calculatePenaltyScore(int16_t size, Pixel pixels[size][size]);