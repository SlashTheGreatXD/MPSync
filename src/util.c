#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define TRUE 1
#define FALSE 0

uint32_t rotateLeft(uint32_t a, uint32_t b) {
  uint32_t c = a << b;
  uint32_t d = a >> (32-b);
  return (c|b);
}


uint64_t fSHA1(FILE *fptr, int start, int length) {
  //For now Just Sum Check
  uint32_t h0 = 0x0;
  uint32_t h1 = 0x0;
  uint32_t h2 = 0x0;
  uint32_t h3 = 0x0;
  uint32_t h4 = 0x0;
  uint64_t ml = 0;
  fseek(fptr, start, SEEK_SET);
  uint64_t sum = 0;
  int left = length;
  uint64_t tmp;
  while (left > sizeof(uint64_t))  {
    fread(&tmp,sizeof(uint64_t),1,fptr);
    sum+=tmp;
    left-= sizeof(uint64_t);
  }
  fread(&tmp,left,1,fptr);


  return(sum);
}


int cmpBytes(void* a, void* b, int bytes) {
  char *aC = (char*)a;
  char *bC = (char*)b;
  int i = 0;
  while(i < bytes)  {
    if(aC[i] !=bC[i]) {
      return(0);
    }
    i+=1;
  }
  return(1);
}

typedef struct  {
  int realLength;
  int length;
  char *realData;
  char *data;
} STRING;

void buildString(STRING *string, char *a)  {
  int i = 0;
  while( TRUE) {
    if (a[i] == '\0') {
      string->realLength = i + 1;
      string->length = i;
      string->realData = malloc(string->realLength);
      string->data = string->realData;
      break;

    }
    i+=1;
  }
  i = 0 ;
  while( i < string->realLength)  {
    string->data[i] = a[i];
    i+=1;
  }
  return;
}

void breakString(STRING *string)  {
  free(string->realData);
  string->realData = NULL;
  string->data = NULL;
  string->length = -1;
  string->realLength = -1;

  return;
}


int strCmp(STRING *a, STRING *b)  {
  int minLength;
  if (a->length < b->length) {
    minLength = a->length;
  }
  else  {minLength = b->length;}
  for(int i = 0; i < minLength; i+=1) {
    if (a->data[i] != b->data[i]) {
      return(-1);
    }
  }
  return 5;
}