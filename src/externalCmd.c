#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>

#include "exeternalCmd.h"

#define CMDARRAYSIZE 100

char** exeternalCmds = NULL;

int compare_strings(const void *a, const void *b);
static char** getDirs(char*);

void buildExeternalCmds(void) {
  char* paths = getenv("PATH");
  paths = strdup(paths);

  char** dirs = getDirs(paths);

  if (!dirs)
    return;

  size_t dirIndex = 0, exeternalCmdIndex = 0, exeternalCmdCapacity = CMDARRAYSIZE;
  exeternalCmds = calloc(CMDARRAYSIZE, sizeof(char*));

  while (dirs[dirIndex]) {
    DIR* dirPtr = opendir(dirs[dirIndex++]);
    if (!dirPtr) 
      continue;

    struct dirent* fileData;

    while ((fileData = readdir(dirPtr))) {
      if (strcmp(fileData->d_name, ".") && strcmp(fileData->d_name, ".."))  {
        char* cmdName = strdup(fileData->d_name);
        if (!cmdName)
          continue;

        if (exeternalCmdIndex + 1 >= exeternalCmdCapacity) {
          exeternalCmdCapacity += CMDARRAYSIZE; 
          char** newCmds = realloc(exeternalCmds, exeternalCmdCapacity * sizeof(char*));

          if (!newCmds) {
            free(cmdName);
            closedir(dirPtr);
            goto end;
          }
          exeternalCmds = newCmds;
        }
        exeternalCmds[exeternalCmdIndex++] = cmdName;
      }

    }
    closedir(dirPtr);
  }


end:
  qsort(exeternalCmds, exeternalCmdIndex, sizeof(char*), compare_strings);
  exeternalCmds[exeternalCmdIndex] = NULL;
  free(dirs);
  free(paths);
}

void freeExeternalCmds(void) {
  for (int i = 0; exeternalCmds[i]; ++i) 
    free(exeternalCmds[i]);

  free(exeternalCmds);
}

int compare_strings(const void *a, const void *b) {
  const char *str1 = *(const char **)a;
  const char *str2 = *(const char **)b;

  return strcmp(str1, str2);
}

static char** getDirs(char* envPath) {

  if (!envPath)
    return NULL;

  char** dirs = NULL;
  int dirCount = 0;
  int dirCapacity = 100;

  dirs = calloc(dirCapacity, sizeof(char*));

  char* sep = ":";
  char* newDirName = strtok(envPath, sep);
  
  while (newDirName) {
    if (dirCount + 1 >= dirCapacity) {
      int newCapacity = dirCapacity * 2;
      char** newDir = realloc(dirs, newCapacity * sizeof(char*));

      if (!newDir)
        break;

      dirCapacity = newCapacity;
      dirs = newDir;
    }

    dirs[dirCount++] = newDirName;
    newDirName = strtok(NULL, sep);
  }

  dirs[dirCount] = NULL;

  return dirs;
}
