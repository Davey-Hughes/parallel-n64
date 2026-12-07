#include <string.h>

#include "save_items.h"

#define N64_SRM_FLAGS (RETRO_SAVE_FLAG_EXACT_SIZE | RETRO_SAVE_FLAG_HARDWARE_SHARED)
#define N64_SRM_STORAGE RETRO_SAVE_STORAGE_BIT(RETRO_SAVE_STORAGE_FRONTEND_BUFFER)

static retro_environment_t save_env;
static unsigned save_instance;
static struct retro_save_segment srm_segments[7];
static struct retro_save_item srm_item;

void n64_save_begin(retro_environment_t env, unsigned content_index,
      save_memory_data *memory)
{
   struct retro_save_frontend_interface frontend;
   unsigned i;

   save_env = NULL;
   save_instance = RETRO_SAVE_INSTANCE_PRIMARY;
   memset(&frontend, 0, sizeof(frontend));
   frontend.interface_version = RETRO_SAVE_INTERFACE_VERSION;
   frontend.storage_kinds = N64_SRM_STORAGE;
   frontend.item_flags = N64_SRM_FLAGS;
   if (!env(RETRO_ENVIRONMENT_GET_SAVE_FRONTEND_INTERFACE, &frontend)
         || frontend.interface_version < RETRO_SAVE_INTERFACE_VERSION)
      return;

   save_instance = frontend.instance;
   if (!(frontend.storage_kinds & N64_SRM_STORAGE))
      return;

   srm_segments[0].data = memory->eeprom;
   srm_segments[0].size = sizeof(memory->eeprom);
   for (i = 0; i < 4; i++)
   {
      srm_segments[i + 1].data = memory->mempack[i];
      srm_segments[i + 1].size = sizeof(memory->mempack[i]);
   }
   srm_segments[5].data = memory->sram;
   srm_segments[5].size = sizeof(memory->sram);
   srm_segments[6].data = memory->flashram;
   srm_segments[6].size = sizeof(memory->flashram);

   memset(&srm_item, 0, sizeof(srm_item));
   srm_item.flags = N64_SRM_FLAGS & frontend.item_flags;
   srm_item.id = "srm";
   srm_item.label = "Cartridge and Controller Pak save";
   srm_item.path = "srm";
   srm_item.format = "mupen64plus:srm";
   srm_item.segments = srm_segments;
   srm_item.num_segments = sizeof(srm_segments) / sizeof(srm_segments[0]);
   srm_item.storage = RETRO_SAVE_STORAGE_FRONTEND_BUFFER;
   srm_item.scope = RETRO_SAVE_SCOPE_CONTENT;
   srm_item.content_index = content_index;
   srm_item.root = RETRO_SAVE_ROOT_FRONTEND;
   srm_item.legacy_memory = RETRO_MEMORY_SAVE_RAM;
   srm_item.role = RETRO_SAVE_ROLE_PROGRESS;
   srm_item.state_relation = RETRO_SAVE_STATE_NOT_IN_STATE;
   srm_item.write_timing = RETRO_SAVE_WRITE_FRONTEND;
   save_env = env;
}

bool n64_save_can_persist(void)
{
   return save_instance == RETRO_SAVE_INSTANCE_PRIMARY;
}

void n64_save_register(void)
{
   struct retro_save_interface registration;

   if (!save_env)
      return;

   memset(&registration, 0, sizeof(registration));
   registration.interface_version = RETRO_SAVE_INTERFACE_VERSION;
   registration.item_size = sizeof(srm_item);
   registration.items = &srm_item;
   registration.num_items = 1;
   save_env(RETRO_ENVIRONMENT_SET_SAVE_INTERFACE, &registration);
}

void n64_save_end(void)
{
   /* Renderer teardown can still run after retro_unload_game. */
   save_env = NULL;
}
