#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>

#include "context.h"
#include "parseAndExecute.h"

#define bufSize 1024

char* takeQuery(char* queryBuffer) {
  struct termios old_t, new_t;
  tcgetattr(STDIN_FILENO, &old_t);
  new_t = old_t;
  new_t.c_lflag &= ~(ICANON); 
  tcsetattr(STDIN_FILENO, TCSANOW, &new_t);

  int c; 
  unsigned index = 0, bufferSize = bufSize;
  if (!queryBuffer) {
    queryBuffer = malloc(bufferSize);

    if (!queryBuffer) {
      perror("cshell");
      exit(EXIT_FAILURE);
    }
  }

  while ((c = getchar())) {
    if (c == '\n')
      break;
    else if (c == 4) {
      if (index == 0)
        return NULL;
      
      continue;
    }
    else {
      queryBuffer[index++] = c;

      if (index >= bufferSize) {
        bufferSize += bufSize;

        void* newBuff = realloc(queryBuffer, bufferSize);

        if (!newBuff) {
          perror("cshell");
          free(queryBuffer);
          exit(EXIT_FAILURE);
        } 
          
        queryBuffer = newBuff;
      }
    }
  } 

  queryBuffer[index] = '\0';

  tcsetattr(STDIN_FILENO, TCSANOW, &old_t);
  return queryBuffer;
}

void shellLoop(void) {
  char* queryBuffer = NULL;
  while (1) {
    printf("chsell> ");

    queryBuffer = takeQuery(queryBuffer);
    if (!queryBuffer)
      break;

    parseIntoCommandContet(queryBuffer);
    execute();

    resetCommandContext();
  }

  printf("\n");
  free(queryBuffer);
}

int main(void) {
  shellLoop();
  return EXIT_SUCCESS;
}
