#ifndef FREERTOS_CONFIG_LOCAL_OVERRIDE_H
#define FREERTOS_CONFIG_LOCAL_OVERRIDE_H

#include "../../../Core/Inc/FreeRTOSConfig.h"

#undef configTOTAL_HEAP_SIZE
#define configTOTAL_HEAP_SIZE ((size_t)8192)

#endif
