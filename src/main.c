#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <dirent.h>
#include <termios.h>

#include "context.h"
#include "parseAndExecute.h"

#define bufSize 1024
#define MAXSUGGESTIONLEN 100 // max suggestions we will show
#define NAMEPOOLBUFSIZE 8192 // 8KB buffer for suggestion name

static int compare_strings(const void *a, const void *b) {
    const char *str1 = *(const char **)a;
    const char *str2 = *(const char **)b;
    
    return strcmp(str1, str2);
}

char* getTabSuggestions(char* incompleteQuery) {
  char* slashPtr = strrchr(incompleteQuery, '/');
  char* basename = (slashPtr) ? (slashPtr + 1) : incompleteQuery;

  DIR* dirPtr = NULL;

  if (slashPtr) {
    if (slashPtr == incompleteQuery) {
      dirPtr = opendir("/");
    } else {
      *slashPtr = '\0';            
      dirPtr = opendir(incompleteQuery);
      *slashPtr = '/';            
    }
  } else {
    dirPtr = opendir(".");
  }

  if (!dirPtr)
    return NULL;

  char namePool[NAMEPOOLBUFSIZE];
  char* suggestions[MAXSUGGESTIONLEN];
  int index = 0, poolOffset = 0;
  int baselen = (*basename) ? strlen(basename) : 0; 

  struct dirent* fileData;

  while ((index < MAXSUGGESTIONLEN) && (fileData = readdir(dirPtr))) {
    if (!strcmp(fileData->d_name, ".") || !strcmp(fileData->d_name, ".."))
      continue;

    if (!strncmp(fileData->d_name, basename, baselen)) {
      size_t len = strlen(fileData->d_name) + 1;

      if (poolOffset + len > NAMEPOOLBUFSIZE) 
        continue;

      memcpy(namePool + poolOffset, fileData->d_name, len);
      suggestions[index++] = namePool + poolOffset;
      poolOffset += len; 
    }
  }

  closedir(dirPtr);

  if (!index) return NULL;

  if (index == 1) {
    size_t dirPrefixLen = slashPtr ? (slashPtr - incompleteQuery + 1) : 0;
    size_t fullLen = dirPrefixLen + strlen(suggestions[0]) + 1;

    char *returnVal = malloc(fullLen);
    if (!returnVal) return NULL;

    if (slashPtr) {
      snprintf(returnVal, fullLen, "%.*s%s", (int)dirPrefixLen, incompleteQuery, suggestions[0]);
    } else {
      strcpy(returnVal, suggestions[0]);
    }

    return returnVal;
  }

  // Multiple matches display names
  qsort(suggestions, index, sizeof(char*), compare_strings);

  printf("\n");
  for (int i = 0; i < index; i++) 
    printf("%s  ", suggestions[i]);

  printf("\n");
  return NULL;
}

char* takeQuery(char* queryBuffer) {
  struct termios old_t, new_t;
  tcgetattr(STDIN_FILENO, &old_t);
  new_t = old_t;
  new_t.c_lflag &= ~(ICANON); 
  tcsetattr(STDIN_FILENO, TCSANOW, &new_t);

  int c; 
  unsigned index = 0, bufferSize = bufSize, currentWord = 0;
  if (!queryBuffer) {
    queryBuffer = malloc(bufferSize);

    if (!queryBuffer) {
      perror("cshell");
      exit(EXIT_FAILURE);
    }
  }

  while ((c = getchar())) {
    switch (c) {
    case '\n': 
      // break out of the loop
      goto loop_end;
    case 4: 
      // if query is empty exit the shell else ignore it
      if (!index) return NULL;

      continue;
    case 9:
      queryBuffer[index] = '\0';
      char* incompleteQuery = strdup(queryBuffer + currentWord);
      char* suggestion = getTabSuggestions(incompleteQuery);
      if (suggestion) {
        snprintf(queryBuffer + currentWord, bufferSize - currentWord, "%s", suggestion);
        index = strlen(queryBuffer); 
      }

      printf("\rcshell> %s", queryBuffer);
      free(suggestion);
      free(incompleteQuery);
      break;
    default:
      queryBuffer[index++] = c;

      if (c == ' ') 
        currentWord = index;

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

loop_end:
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
