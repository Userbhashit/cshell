#ifndef CONTEXT
#define CONTEXT

struct context {
  char** command;
  char* outputFile;
  bool redirectStdout;
  bool append;
};

extern struct context commandContext;

void setCommandOutput(char**, char*, bool);

#endif
