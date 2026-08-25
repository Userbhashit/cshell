#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <dirent.h>
#include <termios.h>
#include <sys/types.h>

#include "context.h"
#include "history.h"
#include "exeternalCmd.h"
#include "parseAndExecute.h"
#include "builtins.h"
#include "input.h"

char* PROMPT = "CShell> "; // Basic prompt

#define bufSize 1024
#define MAXSUGGESTIONLEN 100 // max suggestions we will show
#define NAMEPOOLBUFSIZE 8192 // 8KB buffer for suggestion name

// get suggestions from 
char* getTabSuggestionsDirect(char* incompleteQuery) {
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
  bool isDir[MAXSUGGESTIONLEN];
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
      suggestions[index] = namePool + poolOffset;
      isDir[index] = (fileData->d_type == DT_DIR);
      index++;
      poolOffset += len; 
    }
  }

  closedir(dirPtr);

  if (!index) return NULL;

  if (index == 1) {
    size_t dirPrefixLen = slashPtr ? (slashPtr - incompleteQuery + 1) : 0;
    size_t extra = isDir[0] ? 1 : 0;
    size_t fullLen = dirPrefixLen + strlen(suggestions[0]) + 1 + extra;

    char *returnVal = malloc(fullLen);
    if (!returnVal) return NULL;

    if (slashPtr) {
      snprintf(returnVal, fullLen, "%.*s%s%c", (int)dirPrefixLen, incompleteQuery, suggestions[0], isDir[0] ? '/' : 0);
    } else {
      snprintf(returnVal, fullLen, "%s%c", suggestions[0], isDir[0] ? '/' : 0);
    }

    return returnVal;
  }

  // Multiple matches display names
  for (int sortedCount = 0; sortedCount < index - 1; sortedCount++) {
    for (int j = 0; j < index - 1 - sortedCount; j++) {
      if (strcmp(suggestions[j], suggestions[j + 1]) > 0) {
        char *tmpName = suggestions[j];
        suggestions[j] = suggestions[j + 1];
        suggestions[j + 1] = tmpName;
        bool tmpDir = isDir[j];
        isDir[j] = isDir[j + 1];
        isDir[j + 1] = tmpDir;
      }
    }
  }

  printf("\n");
  for (int i = 0; i < index; i++) {
    if (isDir[i])
      printf("%s/\t", suggestions[i]);
    else
      printf("%s\t", suggestions[i]);
  }
  printf("\n");
  return NULL;
}

char* getEnvSuggestions(char* incompleteQuery) {
  int count = 0, queryLen = strlen(incompleteQuery);
  char* suggestions[MAXSUGGESTIONLEN];
  
  for (int index = 0; exeternalCmds[index]; index++) {
    if (count >= MAXSUGGESTIONLEN)
      break;
    if (strncmp(incompleteQuery, exeternalCmds[index], queryLen) == 0)
      suggestions[count++] = exeternalCmds[index];
  }

  for (int i = 0; i < builtinsCmds && count < MAXSUGGESTIONLEN; i++) {
    if (strncmp(incompleteQuery, commands[i].name, queryLen) == 0)
      suggestions[count++] = commands[i].name;
  }

  if (count == 1) {
    char* returnVal = strdup(suggestions[0]);
    if (!returnVal)
      return NULL;

    return returnVal;
  }

  qsort(suggestions, count, sizeof(char*), compare_strings);
  printf("\n");
  for (int i = 0; i < count; i++) {
    printf("%s\t", suggestions[i]);
  }  
  printf("\n");
  return NULL;
}

char* getTabSuggestions(char* incompleteQuery, int envPath) {
  return (envPath && strncmp(incompleteQuery, "/", 1) && strncmp(incompleteQuery, "./", 2) && strncmp(incompleteQuery, "../", 3)) ?
    getEnvSuggestions(incompleteQuery) : getTabSuggestionsDirect(incompleteQuery);
}

static void recalcWord(const char* buf, unsigned length, unsigned cursor, unsigned* currentWord, unsigned* envPath) {
  unsigned w = cursor;
  while (w < length && buf[w] == ' ') w++;
  while (w > 0 && buf[w - 1] != ' ') w--;
  *currentWord = w;
  *envPath = (w == 0);
}

static void redrawLine(const char* buf, unsigned cursor) {
  printf("\r%s%s\033[K", PROMPT, buf);
  printf("\033[%dG", 9 + cursor);
}

static char* cleanupTakeQuery(char* queryBuffer, char* tempQuery, struct termios* old_t, int shouldFree) {
  if (tempQuery) free(tempQuery);
  resetHistoryOffset();
  tcsetattr(STDIN_FILENO, TCSANOW, old_t);
  if (shouldFree) {
    free(queryBuffer);
    return NULL;
  }
  return queryBuffer;
}

char* takeQuery(char* queryBuffer) {
  struct termios old_t, new_t;
  tcgetattr(STDIN_FILENO, &old_t);
  new_t = old_t;
  new_t.c_lflag &= ~(ICANON | ECHO); 
  tcsetattr(STDIN_FILENO, TCSANOW, &new_t);

  int c;
  char* tempQuery = NULL;
  unsigned cursor = 0, length = 0, bufferSize = bufSize, currentWord = 0, envPath = 1;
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
      putchar('\n');
      fflush(stdout);
      goto loop_end;
    case 4:
      if (!length)
        return cleanupTakeQuery(queryBuffer, tempQuery, &old_t, 1);
      continue;
    case 9:
      queryBuffer[length] = '\0';
      
      char* incompleteQuery = strdup(queryBuffer + currentWord);
      char* suggestion = getTabSuggestions(incompleteQuery, envPath);
      if (suggestion) {
        snprintf(queryBuffer + currentWord, bufferSize - currentWord, "%s", suggestion);
        cursor = strlen(queryBuffer);
        length = cursor;
      }
      free(suggestion);
      free(incompleteQuery);

      redrawLine(queryBuffer, cursor);
      break;
    case 27:
      getchar();
      switch (getchar()) {
        case 'A': {
          const char* prevQuery = getPrevQuery();
          if (prevQuery) {
            if (!tempQuery) {
              tempQuery = strndup(queryBuffer, length);
              if (!tempQuery) break;
            }
            size_t newBuffLen = strlen(prevQuery) + 1;
            if (newBuffLen > bufferSize) {
              char* newBuff = realloc(queryBuffer, newBuffLen);
              if (!newBuff) break;
              queryBuffer = newBuff;
              bufferSize = newBuffLen;
            }
            snprintf(queryBuffer, newBuffLen, "%s", prevQuery);
            length = newBuffLen - 1;
            cursor = length;
          }
          break;
        }
        case 'B': {
          const char* nextQuery = getNextQuery();
          if (nextQuery) {
            size_t newBuffLen = strlen(nextQuery) + 1;
            if (newBuffLen > bufferSize) {
              char* newBuff = realloc(queryBuffer, newBuffLen);
              if (!newBuff) break;
              queryBuffer = newBuff;
              bufferSize = newBuffLen;
            }

            snprintf(queryBuffer, newBuffLen, "%s", nextQuery);
            length = newBuffLen - 1;
            cursor = length;
          } else if (tempQuery) {
            size_t newLen = strlen(tempQuery) + 1;
            if (newLen > bufferSize) {
              char* newBuff = realloc(queryBuffer, newLen);
              if (!newBuff) break;
              queryBuffer = newBuff;
              bufferSize = newLen;
            }
            snprintf(queryBuffer, newLen, "%s", tempQuery);
            length = newLen - 1;
            cursor = length;
          }
          break;
        }
        case 'C': if (cursor < length) cursor++; break;
        case 'D': if (cursor > 0) cursor--; break;
      }
      recalcWord(queryBuffer, length, cursor, &currentWord, &envPath);
      redrawLine(queryBuffer, cursor);
      fflush(stdout);
      break;
    case 8:
    case 127:
      if (cursor > 0) {
        memmove(queryBuffer + cursor - 1, queryBuffer + cursor, length - cursor);
        cursor--;
        length--;
        queryBuffer[length] = '\0';
        recalcWord(queryBuffer, length, cursor, &currentWord, &envPath);
      }
      redrawLine(queryBuffer, cursor);
      break;
    default:
      putchar(c);
      fflush(stdout);
      resetHistoryOffset();
      if (length + 1 >= bufferSize) {
        bufferSize += bufSize;
        void* newBuff = realloc(queryBuffer, bufferSize);

        if (!newBuff) {
          perror("cshell");
          free(queryBuffer);
          exit(EXIT_FAILURE);
        } 

        queryBuffer = newBuff;
      }

      if (tempQuery) {
        free(tempQuery);
        tempQuery = NULL;
      }

      memmove(queryBuffer + cursor + 1, queryBuffer + cursor, length - cursor);
      queryBuffer[cursor] = c;
      cursor++;
      length++;
      resetHistoryOffset();
      queryBuffer[length] = '\0';
      recalcWord(queryBuffer, length, cursor, &currentWord, &envPath);
      redrawLine(queryBuffer, cursor);
      break;
    }
  } 

loop_end:
  queryBuffer[length] = '\0';
  
  if (length > 0 && strspn(queryBuffer, " \t") != length) {
    char* buffCopy = strdup(queryBuffer);
    if (buffCopy)
      historyAdd(buffCopy);
  }
  
  return cleanupTakeQuery(queryBuffer, tempQuery, &old_t, 0);
}

void shellLoop(void) {
  InitHistory();
  buildExeternalCmds();
  char* queryBuffer = NULL;
  while (1) {
    printf("%s", PROMPT);

    queryBuffer = takeQuery(queryBuffer);
    if (!queryBuffer)
      break;

    parseIntoCommandContet(queryBuffer);
    execute();

    resetCommandContext();
  }

  printf("\n");
  flushHistory();
  freeExeternalCmds();
}
