#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stddef.h>
#include <sys/stat.h>

#include "context.h"

struct IoFd {
  int in;   // stdin 
  int out; // stdout 
  int err;// stderr  
};

static struct IoFd stdIoFd;

// helper function
static void freeCmd(char** command);
static int setInput(void);
static int setOutput(void);
static int setStdIoFd(void);
static void resetStdIoFd(void);

static context mutableContext = {NULL, NULL, NULL, 0, false, false};
const context* const commandContext = &mutableContext;

void setCommandContext(char** command, redirectInfo* info, size_t pipeCmdCount) {
  if (!command) {
    fprintf(stderr, "Invalid command array.\n");
    return;
  }

  if (!setStdIoFd()) return;
  mutableContext.command = (const char* const*)command;

  if (info) {
    if (info->outputFile) {
      mutableContext.redirectStdout = true;
      mutableContext.outputFile = info->outputFile;
      mutableContext.append = info->outputAppend;
    } else {
      mutableContext.redirectStdout = false;
      mutableContext.outputFile = NULL;
      mutableContext.append = false;
    }

    mutableContext.inputFile = (info->inputFile) ? info->inputFile : NULL;
  }

  if (pipeCmdCount) {
   	mutableContext.pipeCmdsCount = pipeCmdCount;
  }
}

void resetCommandContext(void) {
  resetStdIoFd();
  freeCmd((void*)mutableContext.command);
  free((void*) mutableContext.outputFile);
  free((void*) mutableContext.inputFile);
  mutableContext = (context){NULL, NULL, NULL, 0, false, false};
}

int setIo(void) {
	if (commandContext->pipeCmdsCount)
		return setOutput();
	else
  	return setInput() && setOutput();
}

static int setOutput(void) {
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

static int setInput(void) {
  if (commandContext->inputFile) {
    int fd = open(commandContext->inputFile, O_RDONLY);
    if (fd < 0) {
      perror("open");
      return 0;
    }

    int redirect = dup2(fd, STDIN_FILENO);
    close(fd);

    if (redirect < 0) {
      perror("redirect");
      return 0;
    }
  }

  return 1;
}

static int setStdIoFd(void) {
  stdIoFd.in = dup(STDIN_FILENO);
  stdIoFd.out = dup(STDOUT_FILENO);
  stdIoFd.err = dup(STDERR_FILENO);

  if ((stdIoFd.in < 0) || (stdIoFd.out < 0) || (stdIoFd.err < 0)) {
    perror("cshell");
    return 0;
  }

  return 1;
}

static void resetStdIoFd(void) {
  // Since values will be -1 only if there was a error in setStdIoFd
  // we dont need to change anything or raise anyerror
  if (stdIoFd.in >= 0 && stdIoFd.out >= 0 && stdIoFd.err >= 0) {
    if (dup2(stdIoFd.in, STDIN_FILENO) < 0 || dup2(stdIoFd.out, STDOUT_FILENO) < 0 || dup2(stdIoFd.err, STDERR_FILENO) < 0) {
      perror("Unable to reset standard input/output.\nPlease restart the shell.\nerror: ");
      exit(EXIT_FAILURE);
    }
  }
}

static void freeCmd(char** command) {
  if (command) {
    for (int i = 0; command[i]; i++) {
      free(command[i]);
    }
  }
  free(command);
}
