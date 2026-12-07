#ifndef PARALLEL_N64_SAVE_ITEMS_H
#define PARALLEL_N64_SAVE_ITEMS_H

#include <libretro.h>
#ifndef RETRO_SAVE_INTERFACE_VERSION
#include "save_api_trial.h"
#endif
#include "libretro_memory.h"

void n64_save_begin(retro_environment_t env, unsigned content_index,
      save_memory_data *memory);
bool n64_save_can_persist(void);
void n64_save_register(void);
void n64_save_end(void);

#endif
