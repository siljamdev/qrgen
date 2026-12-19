#pragma once

typedef enum Pixel{
	PIXEL_EMPTY, PIXEL_WHITE, PIXEL_BLACK
} Pixel;

typedef enum Mode{
	MODE_NUMERIC = 0,
	MODE_ALPHANUMERIC = 1,
	MODE_BYTES = 2
} Mode;