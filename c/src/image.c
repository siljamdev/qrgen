#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "data.h"
#include "image.h"

static inline int min(int a, int b){
	return a > b ? b : a;
}

int16_t getPixelSize(int8_t version){
	return (version * 4) + 21;
}

bool isMaskApplicable(int16_t row, int16_t column, uint8_t maskNumber){
	switch(maskNumber) {
		case 0: return ((row + column) % 2 == 0);
		case 1: return ((row % 2) == 0);
		case 2: return ((column % 3) == 0);
		case 3: return ((row + column) % 3 == 0);
		case 4: return ((((row / 2) + (column / 3)) % 2) == 0); //double check floor
		case 5: return ((((row * column) % 2) + ((row * column) % 3)) == 0);
		case 6: return ((((row * column) % 2) + ((row * column) % 3)) % 2 == 0);
		case 7: return ((((row + column) % 2) + ((row * column) % 3)) % 2 == 0);
	}
	return false;
}

//pixels [0][0] is top-left corner
void generateImage(int8_t version, int16_t size, Pixel pixels[size][size], const uint8_t data[], uint8_t maskNumber){
	//Place finders
	
	//Outermost
	for(int i = 0; i < 7; i++){
		pixels[0][i] = PIXEL_BLACK; //Top left
		pixels[1][i] = PIXEL_BLACK;
		pixels[2][i] = PIXEL_BLACK;
		pixels[3][i] = PIXEL_BLACK;
		pixels[4][i] = PIXEL_BLACK;
		pixels[5][i] = PIXEL_BLACK;
		pixels[6][i] = PIXEL_BLACK;
		
		pixels[size - 7][i] = PIXEL_BLACK; //Bottom left
		pixels[size - 6][i] = PIXEL_BLACK;
		pixels[size - 5][i] = PIXEL_BLACK;
		pixels[size - 4][i] = PIXEL_BLACK;
		pixels[size - 3][i] = PIXEL_BLACK;
		pixels[size - 2][i] = PIXEL_BLACK;
		pixels[size - 1][i] = PIXEL_BLACK;
		
		pixels[0][size - 1 - i] = PIXEL_BLACK; //Top right
		pixels[1][size - 1 - i] = PIXEL_BLACK;
		pixels[2][size - 1 - i] = PIXEL_BLACK;
		pixels[3][size - 1 - i] = PIXEL_BLACK;
		pixels[4][size - 1 - i] = PIXEL_BLACK;
		pixels[5][size - 1 - i] = PIXEL_BLACK;
		pixels[6][size - 1 - i] = PIXEL_BLACK;
	}
	
	//Middle
	for(int i = 1; i < 6; i++){
		pixels[i][1] = PIXEL_WHITE; //Top left
		pixels[i][5] = PIXEL_WHITE;
		pixels[1][i] = PIXEL_WHITE;
		pixels[5][i] = PIXEL_WHITE;
		
		pixels[size - 1 - i][1] = PIXEL_WHITE; //Bottom left
		pixels[size - 1 - i][5] = PIXEL_WHITE;
		pixels[size - 2][i] = PIXEL_WHITE;
		pixels[size - 6][i] = PIXEL_WHITE;
		
		pixels[i][size - 2] = PIXEL_WHITE; //Top right
		pixels[i][size - 6] = PIXEL_WHITE;
		pixels[1][size - 1 - i] = PIXEL_WHITE;
		pixels[5][size - 1 - i] = PIXEL_WHITE;
	}
	
	//Separators
	for(int i = 0; i < 8; i++){
		pixels[7][i] = PIXEL_WHITE; //Top left
		pixels[i][7] = PIXEL_WHITE;
		
		pixels[size - 8][i] = PIXEL_WHITE; //Bottom left
		pixels[size - 1 - i][7] = PIXEL_WHITE;
		
		pixels[7][size - 1- i] = PIXEL_WHITE; //Top right
		pixels[i][size - 8] = PIXEL_WHITE;
	}
	
	//insert alignment patterns
	if(version > 0){ //no pattern for QR Version 1
		uint8_t center[7] = {0};
		center[0] = 6; //Always
		
		for(int i = 1; i < 7; i++)
			center[i] = codeword_parameters[version][5 + i];

		for(int i = 0; i < 7; i++){
			for(int j = 0; j < 7; j++){
				if((center[i] != 0) && (center[j] != 0)){
					if(pixels[center[i]][center[j]] != PIXEL_EMPTY) //only add if bit is currently empty
						continue;
					
					for(int16_t k=0; k < 5; k++){
						pixels[center[i]-2][center[j]-2+k] = PIXEL_BLACK;
						pixels[center[i]+2][center[j]-2+k] = PIXEL_BLACK;
						
						pixels[center[i]-1][center[j]-2+k] = PIXEL_WHITE;
						pixels[center[i]][center[j]-2+k] = PIXEL_WHITE;
						pixels[center[i]+1][center[j]-2+k] = PIXEL_WHITE;
					}
					
					pixels[center[i]-1][center[j]-2] = PIXEL_BLACK;
					pixels[center[i]-1][center[j]+2] = PIXEL_BLACK;
					pixels[center[i]][center[j]-2] = PIXEL_BLACK;
					pixels[center[i]][center[j]+2] = PIXEL_BLACK;
					pixels[center[i]+1][center[j]-2] = PIXEL_BLACK;
					pixels[center[i]+1][center[j]+2] = PIXEL_BLACK;
					
					pixels[center[i]][center[j]] = PIXEL_BLACK;
				}
			}
		}
	}
	
	//Timing patterns
	bool alternate = false;
	for(int i = 8; i < size - 8; i++){
		if(pixels[6][i] == PIXEL_EMPTY)
			pixels[6][i] = alternate ? PIXEL_WHITE : PIXEL_BLACK;
		
		if(pixels[i][6] == PIXEL_EMPTY)
			pixels[i][6] = alternate ? PIXEL_WHITE : PIXEL_BLACK;
		
		alternate = !alternate;
	}
	
	//Dark module
	pixels[4 * version + 13][8] = PIXEL_BLACK; //9 -> 13 bc version starts at 0
	
	// format information
	int16_t mask = mask_info[maskNumber];
	int skip = 0;
	for(int i = 0; i < 8; i++){
		if(i == 6) //Skip 
			skip++;
		Pixel p = (mask & 1) > 0 ? PIXEL_BLACK : PIXEL_WHITE;
		pixels[8][size - 1 - i] = p;
		pixels[i + skip][8] = p;
		mask >>= 1;
	}

	skip = 0;
	for(int i = 0; i < 7; i++){
		if(i == 1)
			skip = -1;
		Pixel p = (mask & 1) > 0 ? PIXEL_BLACK : PIXEL_WHITE;
		pixels[size - 7 + i][8] = p;
		pixels[8][7 - i + skip] = p;
		mask >>= 1;
	}
	
	//version information
	if(version > 5){
		int16_t offset = (version - 6) * 3;
		for(int i = 0; i < 3; i++){
			uint8_t ver = version_info[offset+i];
			for(int j = 0; j < 2; j++){
				for(int k = 0; k < 3; k++) {
					Pixel p = (ver & 1) > 0 ? PIXEL_BLACK : PIXEL_WHITE;
					
					pixels[0 + j + (i * 2)][size - 11 + k] = p;
					pixels[size - 11 + k][0 + j + (i * 2)] = p;
					
					ver >>= 1;
				}
			}
		}
	}
	
	//Place data
	bool dirIsUp = true;
	int row = size - 1;
	int col = size - 1;
	int i = 0; //byte index
	int j = 7; //bit index
	
	while(col > 0){
		if(dirIsUp){
			while(row >= 0){
				if(pixels[row][col] == PIXEL_EMPTY){
					pixels[row][col] = (isMaskApplicable(row, col, maskNumber) ^ (data[i] & (1 << j)) >> j == 1) ? PIXEL_BLACK : PIXEL_WHITE;
					j--;
					if(j < 0){ //Reset j
						j = 7;
						i++;
					}
				}
				
				col--;
				
				if(pixels[row][col] == PIXEL_EMPTY){
					pixels[row][col] = (isMaskApplicable(row, col, maskNumber) ^ (data[i] & (1 << j)) >> j == 1) ? PIXEL_BLACK : PIXEL_WHITE;
					j--;
					if(j < 0){ //Reset j
						j = 7;
						i++;
					}
				}
				
				col++;
				row--;
			}
			
			dirIsUp = false;
			col -= 2;
			if(col == 6)
				col--;
			row = 0;
		}else{
			while(row < size){
				if(pixels[row][col] == PIXEL_EMPTY){
					pixels[row][col] = (isMaskApplicable(row, col, maskNumber) ^ (data[i] & (1 << j)) >> j == 1) ? PIXEL_BLACK : PIXEL_WHITE;
					j--;
					if(j < 0){ //Reset j
						j = 7;
						i++;
					}
				}
				
				col--;
				
				if(pixels[row][col] == PIXEL_EMPTY){
					pixels[row][col] = (isMaskApplicable(row, col, maskNumber) ^ (data[i] & (1 << j)) >> j == 1) ? PIXEL_BLACK : PIXEL_WHITE;
					j--;
					if(j < 0){ //Reset j
						j = 7;
						i++;
					}
				}
				
				col++;
				row++;
			}
			
			dirIsUp = true;
			col -= 2;
			if(col == 6)
				col--;
			row = size - 1;
		}
	}
}

int16_t calculatePenaltyScore(int16_t size, Pixel pixels[size][size]){
	int16_t penalty = 0;
	
	//Condition 1
	for(int i = 0; i < size; i++){
		int c = 0;
		Pixel last = PIXEL_EMPTY;
		for(int j = 0; j < size; j++){
			if(pixels[i][j] == last)
				c++;
			else{
				last = pixels[i][j];
				c = 0;
			}
			
			if(c == 5){
				penalty += 3;
			}else if(c > 5){
				penalty++;
			}
		}
	}
	
	//Condition 1
	for(int i = 0; i < size; i++){
		int c = 0;
		Pixel last = PIXEL_EMPTY;
		for(int j = 0; j < size; j++){
			if(pixels[j][i] == last)
				c++;
			else{
				last = pixels[j][i];
				c = 0;
			}
			
			if(c == 5){
				penalty += 3;
			}else if(c > 5){
				penalty++;
			}
		}
	}
	
	//Condition 2
	for(int i = 0; i < size - 1; i++){
		for(int j = 0; j < size - 1; j++){
			if(pixels[i][j] == pixels[i + 1][j] && pixels[i][j] == pixels[i][j + 1] && pixels[i][j] == pixels[i + 1][j + 1])
				penalty += 3;
		}
	}
	
	//Condition 3
	for(int i = 0; i < size; i++){
		for(int j = 0; j < size - 10; j++){
			if(pixels[i][j] == PIXEL_BLACK && pixels[i][j + 1] == PIXEL_WHITE && pixels[i][j + 2] == PIXEL_BLACK && pixels[i][j + 3] == PIXEL_BLACK
				&& pixels[i][j + 4] == PIXEL_BLACK && pixels[i][j + 5] == PIXEL_WHITE && pixels[i][j + 6] == PIXEL_BLACK && pixels[i][j + 7] == PIXEL_WHITE
				&& pixels[i][j + 8] == PIXEL_WHITE && pixels[i][j + 9] == PIXEL_WHITE && pixels[i][j + 10] == PIXEL_WHITE)
				penalty += 40;
			else if(pixels[i][j] == PIXEL_WHITE && pixels[i][j + 1] == PIXEL_WHITE && pixels[i][j + 2] == PIXEL_WHITE && pixels[i][j + 3] == PIXEL_WHITE
				&& pixels[i][j + 4] == PIXEL_BLACK && pixels[i][j + 5] == PIXEL_WHITE && pixels[i][j + 6] == PIXEL_BLACK && pixels[i][j + 7] == PIXEL_BLACK
				&& pixels[i][j + 8] == PIXEL_BLACK && pixels[i][j + 9] == PIXEL_WHITE && pixels[i][j + 10] == PIXEL_BLACK)
				penalty += 40;
		}
	}
	
	//Condition 3
	for(int i = 0; i < size; i++){
		for(int j = 0; j < size - 10; j++){
			if(pixels[j][i] == PIXEL_BLACK && pixels[j + 1][i] == PIXEL_WHITE && pixels[j + 2][i] == PIXEL_BLACK && pixels[j + 3][i] == PIXEL_BLACK
				&& pixels[j + 4][i] == PIXEL_BLACK && pixels[j + 5][i] == PIXEL_WHITE && pixels[j + 6][i] == PIXEL_BLACK && pixels[j + 7][i] == PIXEL_WHITE
				&& pixels[j + 8][i] == PIXEL_WHITE && pixels[j + 9][i] == PIXEL_WHITE && pixels[j + 10][i] == PIXEL_WHITE)
				penalty += 40;
			else if(pixels[j][i] == PIXEL_WHITE && pixels[j + 1][i] == PIXEL_WHITE && pixels[j + 2][i] == PIXEL_WHITE && pixels[j + 3][i] == PIXEL_WHITE
				&& pixels[j + 4][i] == PIXEL_BLACK && pixels[j + 5][i] == PIXEL_WHITE && pixels[j + 6][i] == PIXEL_BLACK && pixels[j + 7][i] == PIXEL_BLACK
				&& pixels[j + 8][i] == PIXEL_BLACK && pixels[j + 9][i] == PIXEL_WHITE && pixels[j + 10][i] == PIXEL_BLACK)
				penalty += 40;
		}
	}
	
	//Condition 4
	int dark = 0;
	int total = size*size;
	for(int i = 0; i < size; i++){
		for(int j = 0; j < size; j++){
			if(pixels[i][j] == PIXEL_BLACK)
				dark++;
		}
	}
	int percent = dark * 100 / total;
	int m = abs((percent / 5) * 5 - 50) / 5;
	int x = abs(((percent / 5) * 5 + 5) - 50) / 5;
	
	penalty += 10 * min(m, x);
	
	return penalty;
}