#ifndef APP_NET_H
#define APP_NET_H

#include <stdbool.h>

bool AppNet_Init(void);
void AppNet_Process(void);
const char *AppNet_GetStateText(void);

#endif
