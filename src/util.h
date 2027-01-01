#ifndef util_h
#define util_h

uint32_t rotateLeft(uint32_t a, uint32_t b);


uint64_t fSHA1(FILE *fptr, int start, int length);


int cmpBytes(void* a, void* b, int bytes);


typedef struct  {
  int realLength;
  int length;
  char *realData;
  char *data;
} STRING;

void buildString(STRING *string, char *a);

void breakString(STRING *string);

//int strCmp(STRING *a, STRING *b);

#endif