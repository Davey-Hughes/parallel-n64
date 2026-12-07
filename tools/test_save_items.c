#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "save_items.h"

#define CHECK(condition) do { \
   if (!(condition)) \
   { \
      fprintf(stderr, "%d: %s\n", __LINE__, #condition); \
      exit(1); \
   } \
} while (0)

static save_memory_data memory;
static bool provide_interface;
static bool accept_set;
static bool provide_path_callback;
static unsigned instance;
static unsigned version;
static uint64_t storage_kinds;
static unsigned num_registrations;
static unsigned registered_content;

static size_t RETRO_CALLCONV omitted_path(unsigned item, char *buf, size_t len)
{
   (void)item;
   (void)buf;
   (void)len;
   return 0;
}

static bool RETRO_CALLCONV environment(unsigned command, void *data)
{
   static const size_t sizes[] = {
      0x800, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x20000
   };
   const struct retro_save_interface *set;
   const struct retro_save_item *item;
   unsigned i;
   size_t offset = 0;

   if (command == RETRO_ENVIRONMENT_GET_SAVE_FRONTEND_INTERFACE)
   {
      struct retro_save_frontend_interface *frontend =
            (struct retro_save_frontend_interface *)data;
      CHECK(frontend->interface_version == RETRO_SAVE_INTERFACE_VERSION);
      if (!provide_interface)
         return false;
      frontend->interface_version = version;
      frontend->instance = instance;
      frontend->storage_kinds &= storage_kinds;
      if (provide_path_callback)
         frontend->get_path = omitted_path;
      return true;
   }
   CHECK(command == RETRO_ENVIRONMENT_SET_SAVE_INTERFACE);
   set = (const struct retro_save_interface *)data;
   num_registrations++;
   CHECK(set->interface_version == RETRO_SAVE_INTERFACE_VERSION);
   CHECK(set->item_size == sizeof(*item));
   CHECK(set->num_items == 1);
   item = &set->items[0];
   registered_content = item->content_index;
   CHECK(strcmp(item->id, "srm") == 0);
   CHECK(strcmp(item->path, "srm") == 0);
   CHECK(strcmp(item->format, "mupen64plus:srm") == 0);
   CHECK(item->storage == RETRO_SAVE_STORAGE_FRONTEND_BUFFER);
   CHECK(item->root == RETRO_SAVE_ROOT_FRONTEND);
   CHECK(item->scope == RETRO_SAVE_SCOPE_CONTENT);
   CHECK(item->legacy_memory == RETRO_MEMORY_SAVE_RAM);
   CHECK(item->role == RETRO_SAVE_ROLE_PROGRESS);
   CHECK(item->state_relation == RETRO_SAVE_STATE_NOT_IN_STATE);
   CHECK(item->write_timing == RETRO_SAVE_WRITE_FRONTEND);
   CHECK(item->flags == (RETRO_SAVE_FLAG_EXACT_SIZE |
                         RETRO_SAVE_FLAG_HARDWARE_SHARED));
   CHECK(item->num_segments == sizeof(sizes) / sizeof(sizes[0]));
   for (i = 0; i < item->num_segments; i++)
   {
      CHECK(item->segments[i].data == (uint8_t *)&memory + offset);
      CHECK(item->segments[i].size == sizes[i]);
      offset += sizes[i];
   }
   CHECK(offset == 0x48800);
   return accept_set;
}

static void test_srm_registration(void)
{
   static const unsigned content_indices[] = { 0, 2, 0 };
   unsigned i;

   provide_interface = true;
   accept_set = true;
   instance = RETRO_SAVE_INSTANCE_PRIMARY;
   version = RETRO_SAVE_INTERFACE_VERSION;
   storage_kinds = RETRO_SAVE_STORAGE_BIT(RETRO_SAVE_STORAGE_FRONTEND_BUFFER);
   for (i = 0; i < sizeof(content_indices) / sizeof(content_indices[0]); i++)
   {
      num_registrations = 0;
      n64_save_begin(environment, content_indices[i], &memory);
      CHECK(num_registrations == 0);
      n64_save_register();
      CHECK(num_registrations == 1);
      CHECK(registered_content == content_indices[i]);
      memory.eeprom[0] = 0x79;
      n64_save_register();
      CHECK(num_registrations == 2);
      CHECK(memory.eeprom[0] == 0x79);
      n64_save_end();
      n64_save_register();
      CHECK(num_registrations == 2);
   }
}

static void test_instance_fallback(void)
{
   static const unsigned denied[] = {
      RETRO_SAVE_INSTANCE_SECONDARY, RETRO_SAVE_INSTANCE_READ_ONLY, 99
   };
   unsigned i;

   provide_interface = false;
   num_registrations = 0;
   n64_save_begin(environment, 0, &memory);
   CHECK(n64_save_can_persist());
   n64_save_register();
   CHECK(num_registrations == 0);

   provide_interface = true;
   accept_set = false;
   for (i = 0; i < sizeof(denied) / sizeof(denied[0]); i++)
   {
      instance = denied[i];
      provide_path_callback = i != 0;
      n64_save_begin(environment, 0, &memory);
      CHECK(!n64_save_can_persist());
      n64_save_register();
      CHECK(num_registrations == i + 1);
      CHECK(!n64_save_can_persist());
      n64_save_end();
      CHECK(!n64_save_can_persist());
   }

   storage_kinds = 0;
   num_registrations = 0;
   n64_save_begin(environment, 0, &memory);
   n64_save_register();
   CHECK(num_registrations == 0);
   CHECK(!n64_save_can_persist());

   version = 0;
   n64_save_begin(environment, 0, &memory);
   n64_save_register();
   CHECK(num_registrations == 0);
   CHECK(n64_save_can_persist());
   n64_save_end();
}

int main(void)
{
   test_srm_registration();
   test_instance_fallback();
   puts("test_save_items: all checks passed");
   return 0;
}
