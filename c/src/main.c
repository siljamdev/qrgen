#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "data.h"
#include "printing.h"
#include "types.h"
#include "image.h"

#define ARRAY_LENGTH(arr) (sizeof(arr) / sizeof((arr)[0]))

//Always error correction level Q

//str upper
void upper(size_t len, const char* txt, char* copy){
	for(int i = 0; i < len; i++){
		char c = txt[i];
		copy[i] = (c >= 'a' && c <= 'z') ? c - ('a' - 'A') : c;
	}
}

static inline int16_t blocksG1(int8_t version){
	return codeword_parameters[version][1];
}

static inline int16_t blocksG2(int8_t version){
	return codeword_parameters[version][3];
}

//Data codewords in blocks of group 1
static inline int16_t datacwG1(int8_t version){
	return codeword_parameters[version][2];
}

//Data codewords in blocks of group 2
static inline int16_t datacwG2(int8_t version){
	return codeword_parameters[version][4];
}

//Error codewords in each block
static inline int16_t errorcw(int8_t version){
	return codeword_parameters[version][0];
}

static inline uint16_t valueOfDecimalDigit(char d){
	return d - '0';
}

static inline uint8_t charCountBitLen(int8_t version, Mode mode){
	return char_count_bit_length[mode][(version > 8) + (version > 25)];
}

Mode determineMode(size_t textLen, char *text){
	bool onlyNums = true;
	
	for(int i = 0; i < textLen; i++){
		if(onlyNums && (text[i] < '0' || text[i] > '9'))
			onlyNums = false;
		
		if(!onlyNums
			&& ((text[i] < '0' && text[i] != ' ' && text[i] != '$' && text[i] != '%' && text[i] != '*' && text[i] != '+' && text[i] != '-' && text[i] != '.' && text[i] != '/')
			|| (text[i] > '9' && text[i] < 'A' && text[i] != ':')
			|| (text[i] > 'Z')))
			return MODE_BYTES;
	}
	
	return onlyNums ? MODE_NUMERIC : MODE_ALPHANUMERIC;
}

void writeModeIndicator(uint8_t *data, Mode mode){
	switch(mode){
		case MODE_NUMERIC:
			data[0] = 0b00010000;
			break;
		case MODE_ALPHANUMERIC:
			data[0] = 0b00100000;
			break;
		case MODE_BYTES:
			data[0] = 0b01000000;
			break;
	}
}

//returns bit offset
int writeCharLen(uint8_t *data, int8_t version, Mode mode, size_t textLen){
	uint8_t bl = charCountBitLen(version, mode); //bit length of this field
	
	if(bl >= 13){ //Three bytes written
		data[0] |= textLen >> (bl - 4);
		data[1] = textLen >> (bl - 12);
		data[2] = textLen << (20 - bl);
	}else{
		data[0] |= textLen >> (bl - 4);
		data[1] = textLen << (12 - bl);
	}
	
	return 4 + bl;
}

uint8_t alphanumericValue(char c){
	switch(c){
		case ' ':
			return 36;
		case '$':
			return 37;
		case '%':
			return 38;
		case '*':
			return 39;
		case '+':
			return 40;
		case '-':
			return 41;
		case '.':
			return 42;
		case '/':
			return 43;
		case ':':
			return 44;
		default:
			return c >= 'A' ? c - 'A' + 10 : c - '0';
	}
} 

//return bit offset
int writePayload(uint8_t *data, int bitOffset, Mode mode, size_t textLen, char *text){
	if(mode == MODE_BYTES){
		for(int i = 0; i < textLen; i++){
			uint8_t value = text[i];
			int byteOffset = bitOffset / 8;
			int inBit = bitOffset % 8;
			data[byteOffset] |= value >> inBit;
			data[byteOffset + 1] = value << (8 - inBit);
			bitOffset += 8;
		}
		return bitOffset;
	}else if(mode == MODE_NUMERIC){
		int c = 0;
		uint16_t ac = 0;
		for(int i = 0; i < textLen; i++){
			ac *= 10;
			ac += valueOfDecimalDigit(text[i]);
			c++;
			
			if(c >= 3){				
				int byteOffset = bitOffset / 8;
				int inBit = bitOffset % 8;
				if(inBit == 7){ //Three bytes
					data[byteOffset] |= (uint8_t) (ac >> 9);
					data[byteOffset + 1] = (uint8_t) (ac >> 1);
					data[byteOffset + 2] = (uint8_t) (ac << 7);
				}else{
					data[byteOffset] |= (uint8_t) (ac >> (inBit + 2));
					data[byteOffset + 1] = (uint8_t) (ac << (6 - inBit));
				}
				
				ac = 0;
				c = 0;
				bitOffset += 10;
			}
		}
		
		if(c == 1){
			int byteOffset = bitOffset / 8;
			int inBit = bitOffset % 8;
			if(inBit >= 5){
				data[byteOffset] |= (uint8_t) (ac >> (inBit - 4));
				data[byteOffset + 1] = (uint8_t) (ac << (12 - inBit));
			}else{
				data[byteOffset] |= (uint8_t) (ac << (4 - inBit));
			}
			bitOffset += 4;
		}else if(c == 2){
			int byteOffset = bitOffset / 8;
			int inBit = bitOffset % 8;
			if(inBit >= 2){ //2 bytes
				data[byteOffset] |= (uint8_t) (ac >> (inBit - 1));
				data[byteOffset + 1] = (uint8_t) (ac << (9 - inBit));
			}else{
				data[byteOffset] |= (uint8_t) (ac << (1 - inBit));
			}
			bitOffset += 7;
		}
		
		return bitOffset;
	}else if(mode == MODE_ALPHANUMERIC){
		int i;
		for(i = 0; i + 1 < textLen; i += 2){
			int16_t value = 45 * alphanumericValue(text[i]) + alphanumericValue(text[i + 1]);
			
			int byteOffset = bitOffset / 8;
			int inBit = bitOffset % 8;
			if(inBit >= 6){ //Three bytes
				data[byteOffset] |= (uint8_t) (value >> (inBit + 3));
				data[byteOffset + 1] = (uint8_t) (value >> (inBit - 5));
				data[byteOffset + 2] = (uint8_t) (value << (13 - inBit));
			}else{
				data[byteOffset] |= (uint8_t) (value >> (inBit + 3));
				data[byteOffset + 1] = (uint8_t) (value << (5 - inBit));
			}
			
			bitOffset += 11;
		}
		
		//Last charachter is alone
		if(i < textLen){
			int16_t value = alphanumericValue(text[i]);
			
			int byteOffset = bitOffset / 8;
			int inBit = bitOffset % 8;
			if(inBit >= 3){ //Two bytes
				data[byteOffset] |= (uint8_t) (value >> (inBit - 2));
				data[byteOffset + 1] = (uint8_t) (value << (10 - inBit));
			}else{
				data[byteOffset] |= (uint8_t) (value << (2 - inBit));
			}
			
			bitOffset += 6;
		}
		
		return bitOffset;
	}
	
	return bitOffset;
}

int16_t totalDatacw(int8_t version){
	//Basic by summing number of data codewords in each group by number of groups of block 1 and 2
	return blocksG1(version) * datacwG1(version) + blocksG2(version) * datacwG2(version);
}

int16_t maxPayloadBits(int8_t version, Mode mode){
	int16_t payloadBits = 8 * totalDatacw(version); //Data bits
	
	//mode indicator
	payloadBits -= 4;
	
	//Char count
	payloadBits -= charCountBitLen(version, mode);
	
	return payloadBits;
}

//Maximum input length in datacw (without the format)
size_t maxTextLen(int8_t version, Mode mode){
	int16_t payloadBits = maxPayloadBits(version, mode);
	
	switch(mode){
		case MODE_NUMERIC:
			return (payloadBits / 10) * 3 + (payloadBits % 10 >= 7 ? 2 : payloadBits % 10 >= 4 ? 1 : 0);
		case MODE_ALPHANUMERIC:
			return (payloadBits / 11) * 2 + (payloadBits % 11 >= 6);
		case MODE_BYTES:
			return payloadBits / 8;
	}
	
	return -1;
}

int8_t determineVersion(Mode mode, size_t textLen){
	int8_t version;
	for(version = 0; version < ARRAY_LENGTH(codeword_parameters); version++){
		size_t c = maxTextLen(version, mode);
		
		if(textLen <= c){
			return version;
		}
	}
	
	return -1; //Invalid
}

//errorcode is of length 31 and initialized with 0s
void reedSolomon(int16_t dataCodewords, int16_t errorCodewords, int16_t dataIndex, const uint8_t data[], uint8_t errorcode[]){
	//Get generator, g poly. it has an implicit highest monomial x^e with coefficient 1
	const uint8_t *g = &gen_poly[gen_offset[errorCodewords - 13]];
	
	//Load D poly
	for(int i = 0; i < dataCodewords; i++)
		errorcode[i] = data[dataIndex + i];

	for(int j = 0; j < dataCodewords; j++){ //j is not used
		if(errorcode[0] != 0){
			int16_t lead = a_inv[errorcode[0]]; //Leading term in alpha notation
			
			for(int16_t i = 0; i < errorCodewords; i++){
				errorcode[i] = errorcode[i + 1] ^ a[(g[i] + lead) % 255]; //Doing the division + shifting
			}
		}else{ // polynomial division step is greatly simiplified (just a shift of all terms left) if leading coeff. is zero
			for(int16_t i = 0; i < errorCodewords; i++)
				errorcode[i] = errorcode[i+1];
		}
		
		//Shifting other part
		for(int16_t i = errorCodewords; i < dataCodewords; i++){
			errorcode[i] = errorcode[i+1];
		}
	}
}

bool uppercasing = false;

//Returns error code
int parseCLI(int argc, char *argv[], char **text){	
	int i = 1;
	while(i < argc){
		if(!strcmp(argv[i], "-a") || !strcmp(argv[i], "--ascii")){
			if(ascii){
				fprintf(stderr, "ASCII flag already specified");
				return 2;
			}
			doub = true;
			ascii = true;
		}else if(!strcmp(argv[i], "-i") || !strcmp(argv[i], "--invert")){
			if(inverted){
				fprintf(stderr, "Invert flag already specified");
				return 2;
			}
			inverted = true;
		}else if(!strcmp(argv[i], "-d") || !strcmp(argv[i], "--double")){
			if(doub){
				fprintf(stderr, "Double flag already specified or implied");
				return 2;
			}
			doub = true;
		}else if(!strcmp(argv[i], "-u") || !strcmp(argv[i], "--uppercasing")){
			if(uppercasing){
				fprintf(stderr, "Uppercasing flag already specified");
				return 2;
			}
			uppercasing = true;
		}else{
			if(!strncmp("-", argv[i], 1)){
				fprintf(stderr, "Unknown flag: '%s'", argv[i]);
				return 3;
			}
			
			if(*text){
				fprintf(stderr, "Text already specified");
				return 4;
			}
			
			*text = argv[i];
		}
		i++;
	}
	
	return 0;
}

int main(int argc, char *argv[]){
	if(argc == 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))){
		printHelp();
		return 0;
	}
	
	char *text = NULL;
	
	int ec = parseCLI(argc, argv, &text);
	if(ec)
		return ec;
	
	if(!text){
		fprintf(stderr, "Text not specified");
		return 4;
	}
	
	size_t textLen = strlen(text);
	
	Mode mode = determineMode(textLen, text);
	
	//We need this here because if its defined inside the if scope, when it goes out of scope everything is messed up
	char textCopy[textLen + 1] = {};
	
	if(uppercasing && mode == MODE_BYTES){
		upper(textLen, text, textCopy);
		Mode possibleMode = determineMode(textLen, textCopy);
		if(possibleMode == MODE_ALPHANUMERIC){
			text = textCopy;
			mode = possibleMode;
		}
	}
	
	#ifdef DEBUG
		printf("Text gotten: '%s'\n", text);
		printf("Using mode: %d\n", mode);
	#endif
	
	int8_t version = determineVersion(mode, textLen);
	
	if(version == -1){
		fprintf(stderr, "Invalid QR version\n");
		return 1;
	}
	
	uint8_t data[1666] = {};
	
	//Mode and char count
	writeModeIndicator(data, mode);
	int bitOffset = writeCharLen(data, version, mode, textLen);
	
	//Add text as payload
	bitOffset = writePayload(data, bitOffset, mode, textLen, text);
	
	int16_t dataCodewordsTotal = totalDatacw(version);
	int16_t requiredBits = dataCodewordsTotal * 8;
	
	//implicit terminator
	if(requiredBits - bitOffset < 4){
		bitOffset = requiredBits;
	}else{
		bitOffset += 4;
	}
	
	//Make length multiple of 8
	if(bitOffset % 8 != 0)
		bitOffset += 8 - (bitOffset % 8);
	
	int dataIndex = bitOffset / 8;
	
	//pad bytes
	bool alternatePad = false;
	for(; dataIndex < dataCodewordsTotal; dataIndex++){
		data[dataIndex] = alternatePad ? 17 : 236;
		alternatePad = !alternatePad;
	}
	//We now have data filled correctly
	
	//Error shi
	int16_t errorCodewordsInBlock = errorcw(version);
	
	int blockNum = 0;
	int blocksInGroup1 = blocksG1(version);
	int blocksInGroup2 = blocksG2(version);
	int dataCodewordsInBlockGroup1 = datacwG1(version);
	int totalBlocks = blocksInGroup1 + blocksInGroup2;
	uint8_t out[3706] = {};
	
	//group 1
	dataIndex = 0;
	for(int i = 0; i < blocksInGroup1; i++){
		uint8_t errorcode[31] = {};
		uint16_t dataCodewordsInBlock = dataCodewordsInBlockGroup1;
		reedSolomon(dataCodewordsInBlock, errorCodewordsInBlock, dataIndex, data, errorcode);
		
		//Data
		int index = blockNum;
		for(int i = 0; i < dataCodewordsInBlock; i++){
			out[index] = data[dataIndex + i];
			
			index += blocksInGroup1; //Add as many as blocks in group because they for sure havent run out
			index += blocksInGroup2; //Group 2 blocks are always larger than group 1 blocks
		}
		
		//Error codes
		index = blockNum + dataCodewordsTotal;
		for(int i = 0; i < errorCodewordsInBlock; i++){
			out[index] = errorcode[i];
			
			index += totalBlocks; //All are the same length
		}
		
		dataIndex += dataCodewordsInBlock;
		blockNum++;
	}
	
	//group 2
	for(int i = 0; i < blocksInGroup2; i++){
		uint8_t errorcode[31] = {};
		uint16_t dataCodewordsInBlock = datacwG2(version);
		reedSolomon(dataCodewordsInBlock, errorCodewordsInBlock, dataIndex, data, errorcode);
		
		//Data
		int index = blockNum;
		for(int i = 0; i < dataCodewordsInBlock; i++){
			out[index] = data[dataIndex + i];
			
			index += blocksInGroup2; //Add as many as blocks in group because they for sure havent run out
			if(i + 1 < dataCodewordsInBlockGroup1)
				index += blocksInGroup1;
		}
		
		//Error codes
		index = blockNum + dataCodewordsTotal;
		for(int i = 0; i < errorCodewordsInBlock; i++){
			out[index] = errorcode[i];
			
			index += totalBlocks; //All are the same length
		}
		
		dataIndex += dataCodewordsInBlock;
		blockNum++;
	}
	
	uint16_t size = getPixelSize(version);
	
	Pixel images[ARRAY_LENGTH(mask_info)][size][size];
	int16_t penalties[ARRAY_LENGTH(mask_info)] = {};
	int minPenaltyIndex = 0;
	
	for(size_t k = 0; k < ARRAY_LENGTH(mask_info); k++){
		for(uint16_t i = 0; i < size; i++)
			for(uint16_t j = 0; j < size; j++)
				images[k][i][j] = PIXEL_EMPTY;
		
		generateImage(version, size, images[k], out, k);
		penalties[k] = calculatePenaltyScore(size, images[k]);
		if(penalties[k] < penalties[minPenaltyIndex])
			minPenaltyIndex = k;
	}
	
	printImage(size, images[minPenaltyIndex]);
	
	return 0;
}