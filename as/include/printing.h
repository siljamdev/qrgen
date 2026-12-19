#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "types.h"

extern bool inverted;
extern bool ascii;

void printImage(int16_t size, const Pixel pixels[size][size]);
void printHelp();