#ifndef CONTEXT
#define CONTEXT

#include <stddef.h>
typedef struct {
  const char* const* command;
  const char* outputFile;
  const char* inputFile;
  size_t pipeCmdsCount;
  bool redirectStdout;
  bool append;
} context;

typedef struct {
  const char* outputFile;
  const char* inputFile;
  bool outputAppend;
} redirectInfo;

extern const context* const commandContext;

void setCommandContext(char**, redirectInfo*, size_t);
void resetCommandContext(void);
int setIo(void);

#endif
