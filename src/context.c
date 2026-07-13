#include <stdio.h>
#include <stdlib.h>

#include "context.h"

// helper function
static void freeCmd(char** command);

static context mutableContext = {NULL, NULL, false, false};
const context* const commandContext = &mutableContext;

void setCommandContext(char** command, char* outputFilePath, bool append) {
  mutableContext.command = (const char* const*)command;

  if (outputFilePath) {
    mutableContext.redirectStdout = true;
    mutableContext.outputFile = outputFilePath;
    mutableContext.append = append;
  } else {
    mutableContext.redirectStdout = false;
    mutableContext.outputFile = NULL;
    mutableContext.append = false;
  }
}

void resetCommandContext(void) {
  freeCmd((void*)mutableContext.command);
  free((void*) mutableContext.outputFile);
  mutableContext = (context){NULL, NULL, false, false};
}

static void freeCmd(char** command) {
  for (int i = 0; command[i]; i++) {
    free(command[i]);
  }
  free(command);
}
