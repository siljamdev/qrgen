#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "types.h"

extern bool inverted;
extern bool ascii;
extern bool doub; //double

void printImage(uint16_t size, const Pixel pixels[size][size]);
void printHelp();