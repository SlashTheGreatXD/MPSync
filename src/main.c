#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <dirent.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "mp3.h"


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



void recurseDirectories(char *currentPath) {
  char newEntryPath[512];
  struct dirent *entry;
  struct stat buf;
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
    return(1);
  }

  char outputFile[32];

  recurseDirectories(argv[1]);
  
  printf("Success!");

  return 0;
}//https://community.mp3tag.de/t/understanding-id3-mcdi-frame-size/17878/6
//https://stackoverflow.com/questions/58023222/mp3-id3-tags-confusing-apic-frame-structure