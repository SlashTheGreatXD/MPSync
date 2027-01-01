#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <dirent.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "mp3.h"



void wipeSyncDir(char *directoryPath) {
  char file[512];
  struct dirent *entry;
  struct stat buf;
  DIR *directory = opendir(directoryPath);
  if (directory == NULL) {
    printf("%s Does not Exist\n", directory);
    return;
  }
  entry = readdir(directory);
  entry = readdir(directory);

  entry = readdir(directory);
  while(entry != NULL)  {
    
    sprintf(file, "%s/%s", directoryPath, entry->d_name );
    remove(file);
    entry = readdir(directory);
  }
  closedir(directory);
  return;
}

void recurseDirectories(char *currentPath, char* outputDir) {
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
      recurseDirectories(newEntryPath, outputDir);
    }
    else  {
      printf("FILE: %s\n",newEntryPath);
      readMp3(newEntryPath, outputDir);
    }
    entry = readdir(directory);
  }
  closedir(directory);
  return;

}

enum syncState  {
  SYNC_NONE, SYNC_MASTER, SYNC_SLAVE
};


int sync(int argc, char* argv[])  {
  if (argc < 3) {
    printf("Not Enough Parameters");
    return(-1);
  }
  char *master = NULL;
  char *slaveDirectory[256];
  int slaveCount = 0;

  enum syncState state = SYNC_NONE;
  for(int i = 2; i < argc; i+=1)  {
    int eq;
    eq = strcmp(argv[i], "-m");
    if (eq == 0)  {
      state = SYNC_MASTER;
      printf("-m - %d\n", i);
      continue;
    }

    eq = strcmp(argv[i], "-s");
    if (eq == 0)  {
      state = SYNC_SLAVE;
      printf("-s - %d\n", i);
      continue;
    }



    switch(state) {


      case SYNC_MASTER:
        if (master != NULL)  {
          printf("Error: Too Many Masters Argument-%d\n", i);
          return(1);
        }
        master = argv[i];
        break;

      case SYNC_SLAVE:
      
        break;
    }
  }
  if (master == NULL)  {
    printf("No master given");
    return(1);
  }
  char SyncDir[250]; 
  sprintf(SyncDir, "%s/test",master);
  mkdir(SyncDir);
  wipeSyncDir(SyncDir);
  

  //recurseDirectories(argv[1]);
  recurseDirectories(master, SyncDir);

  return (0);
}