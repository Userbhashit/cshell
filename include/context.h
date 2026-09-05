#ifndef CONTEXT
#define CONTEXT

typedef struct {
  const char* const* command;
  const char* outputFile;
  const char* inputFile;
  const int pipeCmdsCount;
  bool pipe;
  bool redirectStdout;
  bool append;
} context;

typedef struct {
  const char* outputFile;
  const char* inputFile;
  bool outputAppend;
} redirectInfo;

extern const context* const commandContext;

void setCommandContext(char**, redirectInfo*);
void resetCommandContext(void);
int setIo(void);

#endif
