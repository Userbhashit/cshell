#ifndef EXE_CMD
#define EXE_CMD

extern char** exeternalCmds;
int compare_strings(const void *a, const void *b);
void buildExeternalCmds(void);
void freeExeternalCmds(void);

#endif
