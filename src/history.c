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
