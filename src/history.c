#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "history.h"

static historyNode history = {
  .queryLog = {NULL},
  .count = 0,
};

char* historyFilePath = NULL;
static char* buldHistoryFilePath(void) {
  char* envHistFile = getenv("HISTFILE");
  if (envHistFile) {
    char* historyFilePath = strdup(envHistFile);
    
    if (!historyFilePath) 
      return NULL;

    return historyFilePath;
  }

  char* fileName = ".cshell_history";
  char* envHomePath = getenv("HOME");
  if (envHomePath) {
    int len = strlen(envHomePath) + strlen(fileName) + 2; // 2 for '/' and '\0'
    char* historyFilePath = malloc(len);

    if (!historyFilePath) 
      return NULL;

    snprintf(historyFilePath, len, "%s/%s", envHomePath, fileName);
    return historyFilePath;
  }

  return fileName;
}

void InitHistory(void) {
  historyFilePath = buldHistoryFilePath();
}

static void freeHistory(void) {
  for (size_t i = 0; i < history.count; i++) {
    free(history.queryLog[i]);
    history.queryLog[i] = NULL;
  }
   history.count = 0;
}

void flushHistory(void) {
  int historyFileFd = open(historyFilePath, O_WRONLY | O_CREAT | O_APPEND, 0644);

  if (historyFileFd < 0) {
    perror("Unable to open history file: ");
    return;
  }

  for (size_t i = 0; i < history.count; i++) {
    dprintf(historyFileFd, "%s;\n", history.queryLog[i]);
  }

  freeHistory();
  close(historyFileFd);
}

void historyAdd(char* query) {
  history.queryLog[history.count++] = query;

  if (history.count == HISTORY_LIMIT) {
    flushHistory();
  }
}

static int offset = 1;

const char* getPrevQuery(void) {
  if (((int)history.count - offset) < 0)
    return NULL;

  return history.queryLog[history.count - (offset++)];
}

const char* getNextQuery(void) {
  if (offset <= 1) {
    return NULL;
  }

  int nextIdx = ((int)history.count - (offset--) + 2);

  if (nextIdx >= (int)history.count) {
    offset = 1;
    return NULL;
  }

  return history.queryLog[nextIdx];
}

void resetHistoryOffset(void) {
  offset = 1;
}
