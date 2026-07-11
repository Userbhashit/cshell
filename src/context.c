#include <stdio.h>
#include <stdlib.h>

#include "context.h"

static void freeCmd(char** command);

struct context commandContext = {NULL, NULL, false, false};

void setCommandContext(char** command, char* outputFilePath, bool append) {
  commandContext.command = command;
  
  if (outputFilePath) {
    commandContext.redirectStdout = true;
    commandContext.outputFile = outputFilePath;
    commandContext.append = append;
  } else {
    commandContext.redirectStdout = false;
    commandContext.outputFile = NULL;
    commandContext.append = false;
  }
}

void resetCommandContext(void) {
  freeCmd(commandContext.command);
  free(commandContext.outputFile);
  commandContext = (struct context){NULL, NULL, false, false};
}

static void freeCmd(char** command) {
  for (int i = 0; command[i]; i++) {
    free(command[i]);
  }
  free(command);
}
