#ifndef APP_CONTROL_H
#define APP_CONTROL_H

#include <stdbool.h>

bool AppControl_Init(void);
void AppControl_Process(void);
bool AppControl_SetRelayOverride(bool enabled, bool on);

#endif
