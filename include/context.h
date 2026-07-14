#ifndef CONTEXT
#define CONTEXT

typedef struct {
  const char* const* command;
  const char* outputFile;
  bool redirectStdout;
  bool append;
} context;

extern const context* const commandContext;

void setCommandContext(char**, char*, bool);
void resetCommandContext(void);
int setStdout(void);

#endif
