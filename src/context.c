#include <stdio.h>
#include <stdlib.h>

#include "context.h"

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
  commandContext = (struct context){NULL, NULL, false, false};
}
