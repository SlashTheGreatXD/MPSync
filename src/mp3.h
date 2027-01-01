
#ifndef MP3_h
#define MP3_h


#define MP3_HEADER_SIZE 10
#define ID3_HEADER_SIZE 10
#define FRAME_HEADER_SIZE 4
#define TRUE 1
#define FALSE 0
#define KILOBYTE 1024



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


typedef struct  {
  int headerStart;
  int dataStart;
  int nextTag;
  int frameSize;
  char name[5];
  bool isTag;
} TAG;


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

} Mp3Header;


int findFrame(FILE*fptr, int start);


int readFrameHeader(FILE *fptr,FRAME *frame, int headerStart);



void readTag(FILE *fptr,TAG *tag, int headerStart);


void readMp3(char *fileName, char *fileOutputDir);

#endif