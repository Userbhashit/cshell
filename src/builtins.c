#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>

#include "context.h"
#include "builtins.h"
#include "parseAndExecute.h" // To get the lastCommandExitCode

static void toUpperCase(char* str);

struct builtins commands[] = {
  {"cd", cmdCd, true},
  {"pwd", cmdPwd, true},
  {"echo", cmdEcho, false},
  {"true", cmdTrue, false},
  {"which", cmdWhich, false},
  {"false", cmdFalse, false},
};
int builtinsCmds = sizeof(commands)/sizeof(commands[0]);

void (*getBuiltinCMDFunction(const char* commandName, bool* runInParent)) (void){
  for (int i = 0; i < builtinsCmds; i++) {
    if (strcmp(commands[i].name, commandName) == 0) {
      if (runInParent) *runInParent = commands[i].runInParent;
      return commands[i].fp;
    }
  }

  return NULL;
}

void cmdEcho(void) {
  if (commandContext->command[1] && (commandContext->command[1][0] == '$')) {
    if (commandContext->command[1][1] == '?') {
      printf("%d\n", lastCommandExitCode);
      lastCommandExitCode = EXIT_SUCCESS;
      return;
    }
    
    // since env variable are case sensitive
    char* envName = strdup(commandContext->command[1] + 1); // skip the $
    toUpperCase(envName); 
    char* env = getenv(envName);
    printf("%s", (env) ? env : " ");
  } else {
    for (int i = 1; commandContext->command[i]; i++) {
      printf("%s ", commandContext->command[i]);
    }
  }

  printf("\n");
  lastCommandExitCode = EXIT_SUCCESS;
}

void cmdTrue(void) {
  exit(EXIT_SUCCESS);
}

void cmdFalse(void) {
  exit ((commandContext->command[1]) ? atoi(commandContext->command[1]) : 1);
}

void cmdCd(void) {
  if (!commandContext->command[1]) {
    fprintf(stderr, "cshell: Usage cd <path-to-directory>\n");
    lastCommandExitCode = EXIT_FAILURE;
  } else if (chdir(commandContext->command[1]) < 0) {
    perror("cshell: cd");
    lastCommandExitCode = EXIT_FAILURE;
  } else {
    lastCommandExitCode = EXIT_SUCCESS;
  }
}

void cmdPwd(void) {
  int bufSize = 1024;
  char* currentDir = malloc(bufSize);
  getcwd(currentDir, bufSize);

  if (!currentDir) {
    lastCommandExitCode = EXIT_FAILURE;
    perror("pwd");
  } else {
    lastCommandExitCode = EXIT_SUCCESS;
    printf("%s\n", currentDir);
    free(currentDir);
  }
}

int searchDir(const char* dirPath, const char* programName) {
  DIR* dirPtr = opendir(dirPath);
  if (!dirPtr) 
    return 0;

  struct dirent* dirData = readdir(dirPtr);
  int found = 0;

  while (dirData) {
    if (strcmp(programName, dirData->d_name) == 0) {
      printf("%s/%s\n", dirPath, dirData->d_name);
      found = 1;
      break;
    }
    dirData = readdir(dirPtr);
  }

  closedir(dirPtr);
  return found;
}

void cmdWhich(void) {
  if (!commandContext->command || !commandContext->command[1])
    exit(EXIT_FAILURE);

  if (getBuiltinCMDFunction(commandContext->command[1], NULL)) {
    printf("%s is a shell builtin command.\n", commandContext->command[1]);
    exit(EXIT_SUCCESS);
  }

  char* pathEnvPtr = getenv("PATH");
  if (!pathEnvPtr) {
    fprintf(stderr, "Unable to get PATH variable.\n");
    exit(EXIT_FAILURE);
  }

  char* pathEnv = strdup(pathEnvPtr);

  const char* sep = ":\n";
  char* dirPath = strtok(pathEnv, sep); 

  while (dirPath) {
    if (searchDir(dirPath, commandContext->command[1])) {
      exit(EXIT_SUCCESS);
    } else {
      dirPath = strtok(NULL, sep);
   }
  }

  free(pathEnv);
  exit(EXIT_FAILURE);
}


static void toUpperCase(char* str) {
  for (int i = 0; str[i] != '\0'; i++) {
    str[i] = toupper(str[i]);
  }
}
