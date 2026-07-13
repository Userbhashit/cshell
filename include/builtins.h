#ifndef BUILTIN
#define BUILTIN

// returns the function pointer to appropriate command and where to run the process
void (*getBuiltinCMDFunction(const char* commandName, bool* runInParent)) (void);

// builtin commands declaration
void cmdWhich(void);
void cmdFalse(void);
void cmdEcho(void);
void cmdTrue(void);
void cmdPwd(void);
void cmdCd(void);

struct builtins {
  char* name;
  void (*fp)(void); 
  bool runInParent;
};

extern struct builtins commands[];
extern int builtinsCmds;

#endif
