#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>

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

int setStdout(void) {
  if (commandContext->redirectStdout) {
    // Create the file if not exist and append or truncate as needed and give read and write permission
    int flag = (O_WRONLY | ((commandContext->append) ? O_APPEND : O_TRUNC) | O_CREAT); 
    mode_t mode = S_IRUSR | S_IWUSR;
    int fd = open(commandContext->outputFile, flag, mode);

    if (fd < 0) {
      perror("open");
      return 0;
    }

    // close stdout and open redirect file
    int redirect = dup2(fd, STDOUT_FILENO);
    close(fd);

    if (redirect < 0) {
      perror("redirect");
      return 0;
    }
  }

  return 1;
}

static void freeCmd(char** command) {
  if (command) {
    for (int i = 0; command[i]; i++) {
      free(command[i]);
    }
  }
  free(command);
}
