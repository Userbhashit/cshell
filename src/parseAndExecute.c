#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#include "context.h"
#include "builtins.h"
#include "parseAndExecute.h"

#define PIPEREADING 0
#define PIPEWRITING 1

// Helper function
static void executeInChild(void(builtinsCmdFp)(void));
static void executeInPipe(void);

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

static int addToken(char*** tokens, size_t* capacity, size_t* count, char* token) {
	if (!token) {
		(*tokens)[(*count)++] = token;
	} else {
		char* expandedToken = expandHomePath(token);
		if (!expandedToken) {
			return 1;
		}

		(*tokens)[(*count)++] = expandedToken;
	}

	if (*count >= *capacity) {
		*capacity += TOKEN_BUF_SIZE;
		*tokens = realloc(*tokens, (*capacity) * sizeof (char*));

		if (!(*tokens)) {
			fprintf(stderr, "Unable to allocate memory.\n");
			exit(EXIT_FAILURE);
		}
	}
	return 0;
}

void parseIntoCommandContet(char* query) {
  size_t pos = 0, bufSize = TOKEN_BUF_SIZE;
  size_t pipedCmdCount = 0;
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
    } else if (!strcmp("|", token)){
    	// check if pipe process is compelete
    	char* nextCommand = strtok(NULL, DELIMITERS);

     	if (!nextCommand) {
     		fprintf(stderr, "Error: incomplete pipe command.\n");
       	goto error_cleanup;
      }

      addToken(&tokens, &bufSize, &pos, NULL); // Add NULL as a seprator for multiple commands
      ++pipedCmdCount;
      if (addToken(&tokens, &bufSize, &pos, nextCommand)) {
      	goto error_cleanup;
      }
    } else {
	   	if (addToken(&tokens, &bufSize, &pos, token)) {
		    goto error_cleanup;
	    }
    }

    token = strtok(NULL, DELIMITERS);
  }

  tokens[pos] = NULL;
  setCommandContext(tokens, &redirect, pipedCmdCount);
  return;

error_cleanup:
    for (size_t i = 0; i < pos; i++) free(tokens[i]);
    free(tokens);
    if (redirect.outputFile) free((void*)redirect.outputFile);
    if (redirect.inputFile)  free((void*)redirect.inputFile);
}

void execute(void) {
  if (!commandContext->command || !commandContext->command[0]) {
    return;
  }

  if (commandContext->pipeCmdsCount)
  	executeInPipe();
  else {
  	if (!setIo())
   		return;
	  bool runInParent;
	  void (*builtinCmdFp)(void) = getBuiltinCMDFunction(commandContext->command[0], &runInParent);
	  (builtinCmdFp && runInParent) ? builtinCmdFp() : executeInChild(builtinCmdFp);
  }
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

static void executeInPipe(void) {

  pid_t* pids = malloc(sizeof(pid_t) * commandContext->pipeCmdsCount);

  int pipeFd[2] = {-1, -1};
  int prevReadFd = -1;

  char** cmd = (char**)commandContext->command;
  for (size_t cmdCount = 0; cmdCount <= commandContext->pipeCmdsCount; cmdCount++) { 
    if (cmdCount < commandContext->pipeCmdsCount) {
      if (pipe(pipeFd)) {
        perror("pipe");
        break;
      }
    }

    pid_t pid = fork();
    if (pid < 0) {
      perror("fork");
      close(pipeFd[PIPEREADING]);
      close(pipeFd[PIPEWRITING]);
      break;
    }

    // child
    if (!pid) {
      if (cmdCount > 0) {
        dup2(prevReadFd, STDIN_FILENO); 
        close(prevReadFd);
      }


      if (cmdCount < commandContext->pipeCmdsCount) {
        close(pipeFd[PIPEREADING]);
        dup2(pipeFd[PIPEWRITING], STDOUT_FILENO);
        close(pipeFd[PIPEWRITING]);
      } else {
        setIo();
      }

      void (*builtinCmdFp) (void) = getBuiltinCMDFunction(cmd[0], NULL);

      if (builtinCmdFp) {
        setCommandContext(cmd, NULL, 0);
        builtinCmdFp();
        
        // Only commands that are suppose to run in parent will need this as child 
        // commands exit on their own setting exit code
        (!lastCommandExitCode) ? _exit(EXIT_SUCCESS) : _exit(EXIT_FAILURE);
      }

      execvp(cmd[0], cmd);
      fprintf(stderr, "%s: ", cmd[0]);
      perror("");
      _exit(EXIT_FAILURE);
    }

    pids[cmdCount] = pid;

    if(cmdCount) {
      close(prevReadFd);
    } 

    if (cmdCount < commandContext->pipeCmdsCount) {
      close(pipeFd[PIPEWRITING]);
      prevReadFd = pipeFd[PIPEREADING];
    }

    while (*cmd) {
      cmd++;
    }
    cmd++;
  }

  int status = -1;
  for (size_t i = 0; i <= commandContext->pipeCmdsCount; i++) {
    waitpid(pids[i], &status, 0);
  }
  lastCommandExitCode = WIFEXITED(status);

  free(pids);
}
