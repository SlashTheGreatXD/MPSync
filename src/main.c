#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <stdint.h>
#include <stdbool.h>

#define MP3_HEADER_SIZE 10
#define ID3_HEADER_SIZE 10
#define TRUE 1
#define KILOBYTE 1024

#define DEBUG_PAUSE int* E; scanf("%p",E);

enum MpegVersion {
  v1 = 3,
  v2 = 2,
  reserved = 1,
  v25 = 0,
};

enum MpegLayer  {
  lReserved = 0,
  l3 = 1,
  l2 = 2,
  l1 = 3,
};

int BITRATE_V1_L1[] = {0,32,64,96,128,160,192,224,256,288,320,352,384,416, 448, -1};
typedef struct  {
  int length;
  char *data;
} STRING;
typedef struct  {
  int headerStart;
  int dataStart;
  int nextTag;
  int frameSize;
  char name[5];

}TAG;
typedef struct  {
  void* data;

}Mp3Header;

int strCmp()  {
  return 5;
}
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
void readTag(FILE *fptr,TAG *tag, int headerStart) {
  fseek(fptr, headerStart, SEEK_SET);
  tag->headerStart = headerStart;

  char frameHeader[ID3_HEADER_SIZE + 1];
  frameHeader[ID3_HEADER_SIZE] = '\n';
  fread(frameHeader,sizeof(char),ID3_HEADER_SIZE,fptr);

  uint32_t sizeA = (uint8_t)frameHeader[4];
  uint32_t sizeB = (uint8_t)frameHeader[5];
  uint32_t sizeC = (uint8_t)frameHeader[6];
  uint32_t sizeD = (uint8_t)frameHeader[7];
  printf("A: %d, B: %d, C: %d, D: %d;",sizeA,sizeB,sizeC,sizeD);
  tag->frameSize = sizeA << 24 | sizeB << 16 | sizeC << 8 | sizeD;
  printf("Size of Frame is %d\n", tag->frameSize);

  fseek(fptr, headerStart, SEEK_SET);

  char *tagName = tag->name;
  fread(tagName,sizeof(char),4,fptr);
  tagName[4] = '\0';

  printf("%s, \n", tagName);
  int count = 0;
  if (tagName[0] == 'A' && tagName[1] == 'P' && tagName[2] == 'I' && tagName[3] == 'C')  {
    fseek(fptr, headerStart + ID3_HEADER_SIZE, SEEK_SET);
    while( 1== 1)  {
      uint8_t i = 100;
      char a;
      a = 'a';
      while(a != (char)0xFF)  {
        if (i < 0)  {
          //printf("Error in ReadTags Function Past Limit 100 :/");
        }
        fread(&a, sizeof(char), 1, fptr);
        printf("%c, %d", a, i);
        
        count+=1;
        i-=1;
      }
      
      char b;
      fread(&b, sizeof(char), 1, fptr);
      count+=1;
      printf("\"%c\"\n", b);
      if (b == (char)0xD8)  {
        count -=2; // 0xFF and 0xD8 Accounted for
        printf("Count: %d\n", count);
        break;
      }
      a = b;
    }
  }
  tag->dataStart = headerStart + ID3_HEADER_SIZE + count;
  tag->nextTag = headerStart + ID3_HEADER_SIZE + tag->frameSize + count;
  return;
}

void readMp3(char *fileName)  {
  FILE *fptr;
  fptr = fopen(fileName,"rb");
  if (fptr == NULL) {
        perror("Error opening file");
        return;
    }
  int framePosition;
  char fbuffer[MP3_HEADER_SIZE + 1];
  fbuffer[MP3_HEADER_SIZE] = '\0';
  //fseek(fptr, 0, SEEK_SET);
  fread(fbuffer,sizeof(char),MP3_HEADER_SIZE,fptr);
  if (fbuffer[0] == 'I' && fbuffer[1] == 'D' && fbuffer[2] == '3') {
    printf("Is MP3\n");
  }
  else  {
    return;
  }
  int frameSize;
  uint32_t sizeA = (uint8_t)fbuffer[6];// & (~0x80);
  uint32_t sizeB = (uint8_t)fbuffer[7];// & (~0x80);
  uint32_t sizeC = (uint8_t)fbuffer[8];// & (~0x80);
  uint32_t sizeD = (uint8_t)fbuffer[9];// & (~0x80);
  frameSize = sizeA << 21 | sizeB << 14 | sizeC << 7 | sizeD;
  printf("%d\n", frameSize);
  fseek(fptr, MP3_HEADER_SIZE, SEEK_SET);


  int headerStart = ftell(fptr);
  char name[32] = "fileEE.bin";
  name[5] = 'A';
  FILE *bFile = fopen(name,"wb");

  TAG tag;
  uint64_t sum;
  for(int i = 0; i < 12; i+=1)  {
    readTag(fptr,&tag, headerStart);
    sum = fSHA1(fptr,tag.dataStart,tag.frameSize);
    fwrite(&(tag.name[0]),sizeof(char), 5, bFile);
    fwrite(&sum,sizeof(uint64_t), 1, bFile);
    printf("SUM IS \"%x\"",sum);
    
    fputc('\n',bFile);
    headerStart = tag.nextTag;
  }
  



  fclose(bFile);
  FILE *img = fopen("img.jpg","wb");
  fseek(fptr, tag.dataStart, SEEK_SET);
  char readBuffer[KILOBYTE];
  int left = tag.frameSize;//tag->frameSize;// 71365; //tag->frameSize;// 71365;//tag->frameSize;
  printf("\n Here left: %d\n", left);
  while (left >= KILOBYTE)  {
    fread(readBuffer, sizeof(char),KILOBYTE,fptr);
    fwrite(readBuffer,sizeof(char), KILOBYTE, img);
    left -= KILOBYTE;
  }
  fread(readBuffer, sizeof(char),left,fptr);
  fwrite(readBuffer,sizeof(char), left, img);
  fclose(img);
  printf("End is %d \n", tag.nextTag);
  uint8_t read;
  fseek(fptr, tag.nextTag, SEEK_SET);
  fread(&read, sizeof(uint8_t), 1, fptr);
  int location;
  while(1) {
    if (read == 0xFF) {
      fread(&read, sizeof(uint8_t), 1, fptr);
      if(read & 0b11100000 == 0b11100000) {
        location = ftell(fptr) - 1;
        printf("MusicFrame At \"%x\"\n",ftell(fptr));
        break;
      }
    }
    else  {
      fread(&read, sizeof(uint8_t), 1, fptr);
    }
  }
  int readData;
  uint8_t fileBuffer[KILOBYTE];
  fseek(fptr, tag.nextTag, SEEK_SET);
  readData = fread(fileBuffer, sizeof(uint8_t), KILOBYTE, fptr);
  int i = 0;
  while(TRUE) {
    if(i + 2 >= KILOBYTE) {
      i = 0;
      int sub = 1;
      fileBuffer[0] = fileBuffer[i];
      if (i + 1 < fileBuffer[i]) {
        sub = 2;
        fileBuffer[1] = fileBuffer[i+1];
      }
      readData = fread(fileBuffer + sub, sizeof(uint8_t), KILOBYTE - sub, fptr);
    }

    if (fileBuffer[i] == 0xFF) {
      if(fileBuffer[i + 1] & 0b11100000 == 0b11100000) {
        //fseek(fptr, ftell(fptr) - KILOBYTE + i, SEEK_SET);
        fseek(fptr, location, SEEK_SET);
        fread(fileBuffer, sizeof(uint8_t), KILOBYTE, fptr);
        printf("MusicFrame At \"%x\"\n",ftell(fptr));
        enum MpegVersion version = fileBuffer[0] >> 3 & 0b00000011;
        enum MpegLayer layer = fileBuffer[0] >> 1 & 0b00000011;
        bool protect = fileBuffer[0] & 0b00000001;
        int bitrate;
        if (fileBuffer[1] >> 4 == 0)  {
          bitrate = -1;
        }

        else if (version == v1) {
          int slope;
          switch(layer) {
            case l1:
              slope = 32;
              break;
            case l2:
              slope = 16;
            case l3:
              slope = 8;
          }
          bitrate = 32 + ((fileBuffer[1] >> 4) - 1) * slope ;
        }
        else if(version == v2)  {
          if (layer = l1)  {
            32 + ((fileBuffer[1] >> 4) - 1) * 8;
          }
          else  {
            0 + ((fileBuffer[1] >> 4)) * 8;
          }
        }
        printf("Version: %d\n", version);
        printf("Layer: %d\n", layer);
        printf("Bitrate: %d\n", bitrate);
        break;
      }
    }
    else  {
    }
    i+=1;
  }
  int a = 5;
  int b = 4;
  printf("CMP %d\n", cmpBytes(&a,&b,sizeof(int)));
  
  fclose(fptr);

  return;
}
int main(int argc, char* argv[])  {

  //DIR *a = opendir("This PC/Tessie/Internal storage/Music/Music");
  //dp = readdir(dirp,)
  //closedir(a);
  readMp3("Don'tTellMeBig.mp3");
  
  
  //printf("%s", fbuffer);
  printf("%d\n", argc);
  if (argc >0)  {
    printf("%s\n",argv[1]);
  }
  int* E;
  scanf("%p",E);



  return 5;
}//https://community.mp3tag.de/t/understanding-id3-mcdi-frame-size/17878/6
//https://stackoverflow.com/questions/58023222/mp3-id3-tags-confusing-apic-frame-structure