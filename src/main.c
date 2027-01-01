#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <stdint.h>
#include <stdbool.h>

#include "sync.h"


int main(int argc, char* argv[])  {
  if (argc < 2) {
    printf("Argument directory location not provided");
    return(1);
  }
  //printf("\n%d\n", strcpy(argv[1], "SYNC"));
  int ret = 0;
  if (strcmp(argv[1], "SYNC") == 0){
    ret = sync(argc, argv);
    
  }
  
  
  printf("Success!");

  return (ret);
}
//https://community.mp3tag.de/t/understanding-id3-mcdi-frame-size/17878/6
//https://stackoverflow.com/questions/58023222/mp3-id3-tags-confusing-apic-frame-structure