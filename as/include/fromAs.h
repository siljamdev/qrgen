extern void upper(size_t len, const char* txt, char* copy);

extern Mode determineMode(size_t textLen, char *text);

extern void writeModeIndicator(Mode mode, uint8_t *data);

extern uint8_t alphanumericValue(unsigned char c);

extern int16_t getPixelSize(int8_t version);

extern bool isMaskApplicable(int16_t row, int16_t column, uint8_t maskNumber);