#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h> 

#include "context.h"
#include "builtins.h"
#include "parseAndExecute.h"

// Helper function
static void executeInChild(void(builtinsCmdFp)(void));

int lastCommandExitCode;

static char* expandHomePath(char* token) {
  char* newToken;
  if (token && (token[0] == '~')) {
    char* homePath = getenv("HOME");
    if (!homePath) 
      homePath = "";

    int len = strlen(homePath) + strlen(token); // we will skip '~' so we will have extra one for '\0'
    newToken = malloc(len);

    if (!newToken) {
      perror("cshell");
      return NULL;
    }
    
    snprintf(newToken, len, "%s%s", homePath, token+1);
  } else {
    newToken = strdup(token);
    if (!newToken) {
      perror("cshell");
      return NULL;
    }
  }

  return newToken;
}

void parseIntoCommandContet(char* query) {
  size_t pos = 0, bufSize = TOKEN_BUF_SIZE;
  char** tokens =  malloc(bufSize * sizeof(char*));
  if (!tokens) {
    fprintf(stderr, "Unable to allocate memory.\n");
    exit(EXIT_FAILURE);
  }
  char* token = strtok(query, DELIMITERS);
  
  redirectInfo redirect = {NULL, NULL, false};

  while (token) {
    if ((!strcmp(">>", token)) || (!strcmp(">", token))) {
      char* outputFilePath = strtok(NULL, DELIMITERS);
      if (!outputFilePath) {
        fprintf(stderr, "cshell: parse error after \">>\" or \">\" expected file path.\n");
        goto error_cleanup;
        return;
      }

      redirect.outputFile = expandHomePath(outputFilePath);
      if (!redirect.outputFile) {
        goto error_cleanup;
        return;
      }
      redirect.outputAppend = strcmp(">", token);
    } else if (!strcmp("<", token)) {
      char* inputFile = strtok(NULL, DELIMITERS);
      if (!inputFile) {
        fprintf(stderr, "cshell: parse error after \"<\" expected file path.\n");
        goto error_cleanup;
        return;
      }

      redirect.inputFile = expandHomePath(inputFile);
      if (!redirect.inputFile) {
        goto error_cleanup;
        return;
      }
    } else {
      char* expandedToken = expandHomePath(token);
      if (!expandedToken) {
        goto error_cleanup;
        return;
      }

      tokens[pos++] = expandedToken;

      if (pos >= bufSize) {
        bufSize += TOKEN_BUF_SIZE;
        tokens = realloc(tokens, bufSize * sizeof (char*));

        if (!tokens) {
          fprintf(stderr, "Unable to allocate memory.\n");
          exit(EXIT_FAILURE);
        } 
      }
    }

    token = strtok(NULL, DELIMITERS);
  }

  tokens[pos] = NULL;
  setCommandContext(tokens, &redirect); 
  return;

error_cleanup:
    for (size_t i = 0; i < pos; i++) free(tokens[i]);
    free(tokens);
    if (redirect.outputFile) free((void*)redirect.outputFile);
    if (redirect.inputFile)  free((void*)redirect.inputFile);
}

void execute(void) {
  if (!commandContext->command || !commandContext->command[0] || !setIo()) {
    return;
  }
  
  bool runInParent;
  void (*builtinCmdFp)(void) = getBuiltinCMDFunction(commandContext->command[0], &runInParent);
  (builtinCmdFp && runInParent) ? builtinCmdFp() : executeInChild(builtinCmdFp);
}

static void executeInChild(void(builtinsCmdFp)(void)) {
  pid_t pid = fork();
  int status;

  if (pid < 0) {
    perror("Fork: ");
    return;
  }

  // child process
  if (pid == 0) {
    
    if (builtinsCmdFp) {
      builtinsCmdFp();
      exit(EXIT_SUCCESS);
    } else if (execvp(commandContext->command[0], (char**)commandContext->command) == -1) {
      perror("cshell");
      exit(EXIT_FAILURE);
    } 
  } else {
    // Parent process
    wait(&status);

    lastCommandExitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  }
}
