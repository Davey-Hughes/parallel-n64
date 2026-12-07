#ifndef PARALLEL_N64_SAVE_ITEMS_H
#define PARALLEL_N64_SAVE_ITEMS_H

#include <libretro.h>
#ifndef RETRO_SAVE_INTERFACE_VERSION
#include "save_api_trial.h"
#endif
#include "libretro_memory.h"

enum
{
   N64_SAVE_SRM,
   N64_SAVE_DD,
   N64_SAVE_TPAK1,
   N64_SAVE_TPAK2,
   N64_SAVE_TPAK3,
   N64_SAVE_TPAK4,
   N64_SAVE_SLOT_COUNT
};

void n64_save_begin(retro_environment_t env, unsigned content_index,
      save_memory_data *memory);
bool n64_save_can_persist(void);
void n64_save_register(void);
void n64_save_publish_changes(void);
void n64_save_add_file(unsigned slot, unsigned root, const char *path,
      unsigned content_index);
void n64_save_remove_file(unsigned slot);
void n64_save_note_write(unsigned slot);
void n64_save_begin_file_write(unsigned slot);
void n64_save_end_file_write(unsigned slot);
void n64_save_end_frame(unsigned vi_hz);
void n64_save_end(void);

#endif
