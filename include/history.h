#ifndef HISTORY
#define HISTORY

#include <stdio.h>

#define HISTORY_LIMIT 100

// ring buffer
typedef struct {
  char* queryLog[HISTORY_LIMIT];
  size_t count;
} historyNode;

void InitHistory(void);
void flushHistory(void);
void historyAdd(char* query);
const char* getPrevQuery(void);
const char* getNextQuery(void);
void resetHistoryOffset(void);

#endif
