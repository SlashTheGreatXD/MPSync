#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <dirent.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>


#define MP3_HEADER_SIZE 10
#define ID3_HEADER_SIZE 10
#define FRAME_HEADER_SIZE 4
#define TRUE 1
#define FALSE 0
#define KILOBYTE 1024
#define BITRATE_INDEX_V1_L3 {32,40,48,56,64,80,96,112,128,160,192,224,256,320}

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

//int BITRATE_V1_L1[] = {0,32,64,96,128,160,192,224,256,288,320,352,384,416, 448, -1};
typedef struct  {
  int headerStart;
  int dataStart;
  int nextTag;
  int frameSize;
  char name[5];

}TAG;


typedef struct  {
  int headerStart;
  int bitrate;
  float sampleRate;
  int dataStart;
  int frameSize;
  int nextFrame;
  enum MpegVersion version;
  enum MpegLayer layer;
  bool protect;
  bool padding;
} FRAME;



typedef struct  {
  void* data;

}Mp3Header;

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


int findFrame(FILE*fptr, int start) {
  bool endOfFile = FALSE;
  //printf("Find\n");
  int window = 6;
  int readData;
  uint8_t fileBuffer[KILOBYTE];
  fseek(fptr, start, SEEK_SET);
  readData = fread(fileBuffer, sizeof(uint8_t), KILOBYTE, fptr);
  if (readData < (KILOBYTE - window)) {endOfFile = TRUE;}
  for(int i = 0; i < 5 + KILOBYTE; i+=1) {
    if (i >= readData) {return (-1);}
    if(i + window + 1 >= KILOBYTE) {
      int j = 0;
      while (j + i < KILOBYTE)  {
        fileBuffer[j] = fileBuffer[j + i];
        j+=1;
      }
      i = 0;
      readData = fread(fileBuffer + window + 1, sizeof(uint8_t), KILOBYTE - window, fptr); // 4163
      if (readData < (KILOBYTE - window)) {endOfFile = TRUE;}
      //printf("%d\n", readData);
    }

    if (fileBuffer[i] != 0xFF) {
      continue;
    }
    if((fileBuffer[i + 1] & 0b11110000) != 0b11110000) {
        continue;
    }
    if((fileBuffer[i + 1] & 0b00000110) == 0b00000110) {
        continue;
    }
    if ((fileBuffer[i + 2] >> 4) == 0b1111)  {
      //printf("Badd BitRate\n\n");
      continue;
    }
    //printf("\n00, %x \n",(fileBuffer[i + 2]) & 0b00001100);
    if ((fileBuffer[i + 2]>>2) & 0b000011 == 0b000011)  {
      //printf("Badd Sample\n\n");
      continue;
    }
    return(ftell(fptr) - KILOBYTE + i);
  }
  return(-1);
}
int readFrameHeader(FILE *fptr,FRAME *frame, int headerStart)  {
  uint8_t fileBuffer[KILOBYTE];
  frame->headerStart = headerStart;
  fseek(fptr, headerStart, SEEK_SET);
  fread(fileBuffer, sizeof(uint8_t), KILOBYTE, fptr);
  //printf("\n[0] is: %x\n", fileBuffer[0]);
  //printf("[1] is: %x\n", fileBuffer[1]);
  //printf("[2] is: %x\n", fileBuffer[2] >>2);
  

    //printf("Starts: %x\n", headerStart);


  enum MpegVersion version = fileBuffer[1] >> 3 & 0b00000011;
  enum MpegLayer layer = fileBuffer[1] >> 1 & 0b00000011;
  bool protect = fileBuffer[1] & 0b00000001;
  bool padding = (fileBuffer[2]>> 1) & 0b00000001;
  
  frame->version = version;
  frame->layer = layer;
  frame->protect = protect;
  frame->padding = padding;
  frame->dataStart = FRAME_HEADER_SIZE + headerStart;

  int bitrate;
  if (fileBuffer[1] >> 4 == 0)  {
    printf("VBR");
    bitrate = 1;
    return(-1);
  }

  else if (version == v1) {
    int bitrateIndexL2[14] = {32,48,56,64,80,96,112,128,160,192,224,256,320,384};
    int bitrateIndexL3[14] = {32,40,48,56,64,80,96,112,128,160,192,224,256,320};
    
    switch(layer) {
      
      case l1:
        bitrate = (fileBuffer[2] >> 4 - 1) * 32;
        break;
      case l2:
        bitrate = bitrateIndexL2[(fileBuffer[2] >> 4) - 1];
        break;
      case l3:
        bitrate = bitrateIndexL3[(fileBuffer[2] >> 4) - 1];
        break;
      
    }
  }
  else if(version == v2 || version == v25)  {
    int bitrateIndexL1[14] = {32,48,56,64,80,96,112,128,144,160,176,192,224,256};
    int bitrateIndex[14] = {8,16,24,32,40,48,56,64,80,96,112,128,144,160};
    //printf("V2 Used");
    if (layer = l1)  {
      bitrate = bitrateIndexL1[(fileBuffer[2] >> 4) - 1];
      //32 + ((fileBuffer[1] >> 4) - 1) * 8;
    }
    else  {
      bitrate = bitrateIndex[(fileBuffer[2] >> 4) - 1];
      //0 + ((fileBuffer[1] >> 4)) * 8;
    }
  }
  bitrate = bitrate * 1000;
  frame->bitrate = bitrate;

  
  int sampleRateIndexV1[] = {44100,48000,32000,1};
  int sampleRateIndexV2[] = {22050,24000,16000,1};
  float sampleRate;
  if (version == v1) {
    sampleRate = (float)sampleRateIndexV1[((fileBuffer[2] >> 2) & 0b11)];
  }
  else  {
    sampleRate = (float)sampleRateIndexV2[(fileBuffer[2] >> 2) & 0b11];
  }
  
  frame->sampleRate = sampleRate;
  //printf("Version: %d\n", 4-version);
  //printf("Layer: %d\n", 4-layer);
  //printf("Bitrate: %d\n", bitrate);
  //printf("SampleRate: %f\n", sampleRate);
  int frameSize;
  if (layer == l1) {
    frameSize = (12 * bitrate / sampleRate + padding);
  }
  else  {
    frameSize = 144 * bitrate / sampleRate + padding;
  }
  frame->frameSize = frameSize;
  frame->nextFrame = frameSize + FRAME_HEADER_SIZE + headerStart;
  return(0);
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
  //printf("A: %d, B: %d, C: %d, D: %d;",sizeA,sizeB,sizeC,sizeD);
  tag->frameSize = sizeA << 24 | sizeB << 16 | sizeC << 8 | sizeD;
  //printf("Size of Frame is %d\n", tag->frameSize);

  fseek(fptr, headerStart, SEEK_SET);

  char *tagName = tag->name;
  fread(tagName,sizeof(char),4,fptr);
  tagName[4] = '\0';

  printf("%s, \n", tagName);
  int count = 0;
  if (tagName[0] == 'A' && tagName[1] == 'P' && tagName[2] == 'I' && tagName[3] == 'C')  {
    fseek(fptr, headerStart + ID3_HEADER_SIZE, SEEK_SET);
    while( TRUE)  {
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
        //printf("Count: %d\n", count);
        break;
      }
      a = b;
    }
  }
  tag->dataStart = headerStart + ID3_HEADER_SIZE + count;
  tag->nextTag = headerStart + ID3_HEADER_SIZE + tag->frameSize + count;
  return;
}

void readMp3(char *fileName){//, //char *outputFile)  {
  char fileExtention[] = ".mp3\0";
  int i = 0;
  while(fileName[i] != '\0')  {
    if (fileName[i] == '.') {break;}
    //printf("%c\n", fileName[i]);
    i+=1;
  }
  //printf("Hi");
  if (fileName[i] == '\0')  {
    printf("\"%s\" does not contain File Extention, needs \"%s\"\n", fileName, fileExtention);
    return;
  }
  for(int j = 0; j < 4; j+=1) {
    if (fileName[i+j] != fileExtention[j])  {
      printf("\"%s\" is not a \"%s\" File Extention\n", fileName, fileExtention);
      return;
    }
  }

  FILE *fptr;
  //printf("Hi");
  fptr = fopen(fileName,"rb");
  if (fptr == NULL) {
        printf("Error opening file\n");
        return;
    }
  
  int framePosition;
  //printf("Hi");
  char fbuffer[MP3_HEADER_SIZE + 1];
  fbuffer[MP3_HEADER_SIZE] = '\0';
  fread(fbuffer,sizeof(char),MP3_HEADER_SIZE,fptr);
  if (fbuffer[0] == 'I' && fbuffer[1] == 'D' && fbuffer[2] == '3') {
    printf("Is MP3\n");
  }
  else  {
    printf("Not MP3\n");
    return;
  }
  fseek(fptr, -128, SEEK_END);
  int mp3End = ftell(fptr);
  //printf("mp3END at %x\n", mp3End);
  int frameSize;
  uint32_t sizeA = (uint8_t)fbuffer[6];// & (~0x80);
  uint32_t sizeB = (uint8_t)fbuffer[7];// & (~0x80);
  uint32_t sizeC = (uint8_t)fbuffer[8];// & (~0x80);
  uint32_t sizeD = (uint8_t)fbuffer[9];// & (~0x80);
  frameSize = sizeA << 24 | sizeB << 16 | sizeC << 8 | sizeD;
  //printf("%d\n", frameSize);
  fseek(fptr, MP3_HEADER_SIZE, SEEK_SET);

  
  int headerStart;
  char name[64];
  uint64_t sum;

  FRAME frame;
  int totalSize = 0;
  headerStart = findFrame(fptr,frameSize + MP3_HEADER_SIZE);
  readFrameHeader(fptr,&frame,headerStart);
  int j = 0;
  while( TRUE)  {
    headerStart = findFrame(fptr,frame.nextFrame);
    //printf(" e"); // Program Seems to not work without this print statement 
    if (ftell(fptr) >= mp3End)  {
      printf("\n%d Packets found\n", j);
      break; 
    }
    int result = readFrameHeader(fptr,&frame,headerStart);
    if (result == 0)  {
      //printf("Frame Ends %x\n\n",frame.dataStart + frame.frameSize);
      totalSize+= frame.frameSize;
      sum = fSHA1(fptr,frame.dataStart,frame.frameSize);
      //printf("Size: %x\n", frame.frameSize);
      //printf("FILE: %x\n", sum);
    }
    else  {
      j-=1;
      frame.nextFrame = headerStart + 1;
    }
    //printf("F");
    j +=1;
  }
  printf("%x\n\n", frame.headerStart);
  //printf("\nFILE: %x\n", sum);
  //printf("\nTotalSize: %x\n", totalSize);
  sprintf(name, "test/%x.mpSync",sum);
  FILE *bFile = fopen(name,"wb");
  int flength = 0;
  while (fileName[flength] != '\0') {flength+=1;}

  fwrite(fileName, sizeof(char), flength, bFile);

  TAG tag;
  //Read Tags
  fseek(fptr, MP3_HEADER_SIZE, SEEK_SET);
  headerStart = ftell(fptr);
  for(int i = 0; i < 3; i+=1)  {
    //Read Next Tag
    readTag(fptr,&tag, headerStart);
    // Get Sum Check
    sum = fSHA1(fptr,tag.dataStart, frameSize + MP3_HEADER_SIZE);
    fwrite(&(tag.name[0]),sizeof(char), 5, bFile);
    fwrite(&sum,sizeof(uint64_t), 1, bFile);
    //printf("SUM IS \"%x\"",sum);
    
    fputc('\n',bFile);
    headerStart = tag.nextTag;
  }
  fseek(bFile,0,SEEK_SET);
  //char C[8] = "Hi Jack\0";
  //fwrite(C, sizeof(char), 7, bFile);
  fclose(bFile);


  //Save Cover Image
  if( 1== 0)  {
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
  printf("End is %x \n", tag.nextTag);
}

  
  int a = 5;
  int b = 4;
  printf("CMP %d\n", cmpBytes(&a,&b,sizeof(int)));
  
  fclose(fptr);

  return;
}

void recurseDirectories(char *currentPath) {
  char newEntryPath[512];
  struct dirent *entry;
  struct stat buf;
  //sprintf(newDirectory, "%s/%s", currentPath, entry->d_name);
  DIR *directory = opendir(currentPath);
  if (directory == NULL) {
    printf("%s Does not Exist\n", currentPath);
    return;
  }
  entry = readdir(directory);
  entry = readdir(directory);
  entry = readdir(directory);
  while(entry != NULL)  {
    sprintf(newEntryPath, "%s/%s\0", currentPath, entry->d_name);
    if (stat(newEntryPath, &buf) != 0)  {
      printf("NoStat");
    }
    else if(S_ISDIR(buf.st_mode)) {
      printf("DIR: %s\n",newEntryPath);
      recurseDirectories(newEntryPath);
    }
    else  {
      printf("FILE: %s\n",newEntryPath);
      readMp3(newEntryPath);
    }
    entry = readdir(directory);
  }
  closedir(directory);
  return;

}
int main(int argc, char* argv[])  {
  if (argc < 2) {
    printf("Argument directory location not provided");
    return (1);
  }
  //dp = readdir(dirp,)
  //closedir(a);

  char outputFile[32];
  char location[512];
  struct dirent *entry;
  ino_t directories[512];
  ino_t files[512];
  int fileLength = 0;
  int directoryLength = 1;
  struct stat buf;


  recurseDirectories(argv[1]);
  //recurseDirectories("DirB");
  
  printf("Success!");
  if (1==1) {return(1);}
  //readMp3("DirB\\Don'tTellMe.mp3",outputFile);
  //readMp3(location,outputFile);
  

  //printf("%s", fbuffer);
  //printf("%d\n", argc);
  if (argc >0)  {
    printf("%s\n",argv[1]);
  }
  int* E;
  //scanf("%p",E);



  return 5;
}//https://community.mp3tag.de/t/understanding-id3-mcdi-frame-size/17878/6
//https://stackoverflow.com/questions/58023222/mp3-id3-tags-confusing-apic-frame-structure