#ifndef CONTEXT
#define CONTEXT

struct context {
  char** command;
  char* outputFile;
  bool redirectStdout;
  bool append;
};

extern struct context commandContext;

void setCommandContext(char**, char*, bool);
void resetCommandContext(void);

#endif
