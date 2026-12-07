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
static retro_save_get_generation_t generation;
static retro_save_can_snapshot_t can_snapshot;

struct expected_file
{
   const char *id;
   const char *path;
   unsigned root;
   unsigned content_index;
   unsigned port;
};

static const struct expected_file *expected_files;
static unsigned expected_file_count;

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
   CHECK(set->num_items == 1 + expected_file_count);
   generation = set->get_generation;
   can_snapshot = set->can_snapshot;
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
                         RETRO_SAVE_FLAG_HARDWARE_SHARED |
                         RETRO_SAVE_FLAG_UNLOAD_WRITES));
   CHECK(item->num_segments == sizeof(sizes) / sizeof(sizes[0]));
   for (i = 0; i < item->num_segments; i++)
   {
      CHECK(item->segments[i].data == (uint8_t *)&memory + offset);
      CHECK(item->segments[i].size == sizes[i]);
      offset += sizes[i];
   }
   CHECK(offset == 0x48800);
   for (i = 0; i < expected_file_count; i++)
   {
      const struct expected_file *expected = &expected_files[i];
      item = &set->items[i + 1];
      CHECK(strcmp(item->id, expected->id) == 0);
      CHECK(strcmp(item->path, expected->path) == 0);
      CHECK(item->root == expected->root);
      CHECK(item->content_index == expected->content_index);
      CHECK(item->port == expected->port);
      CHECK(item->storage == RETRO_SAVE_STORAGE_CORE_FILE);
      CHECK(item->legacy_memory == RETRO_SAVE_NO_LEGACY_MEMORY);
      CHECK(item->state_relation == RETRO_SAVE_STATE_NOT_IN_STATE);
      CHECK(item->write_timing == RETRO_SAVE_WRITE_THROUGH);
      if (strcmp(expected->id, "dd") == 0)
      {
         CHECK(item->scope == RETRO_SAVE_SCOPE_CONTENT);
         CHECK(item->flags == RETRO_SAVE_FLAG_CONTAINS_CONTENT);
      }
      else
         CHECK(item->scope == RETRO_SAVE_SCOPE_UNKNOWN);
   }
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

static void test_device_paths_and_generations(void)
{
   static const struct expected_file files[] = {
      { "dd", "parallel_n64_dd_0000000000000000.ndd.disk_save", RETRO_SAVE_ROOT_SYSTEM_DIR, 1, 0 },
      { "tpak1", "/user/picked.sav", RETRO_SAVE_ROOT_ABSOLUTE, 0, 1 },
      { "tpak2", "n64.sav", RETRO_SAVE_ROOT_CONTENT_DIR, 0, 2 },
      { "tpak3", "game.port3.sav", RETRO_SAVE_ROOT_SAVE_DIR, 0, 3 }
   };
   static const struct expected_file replaced[] = {
      { "dd", "parallel_n64_dd_0000000000000000.ndd.disk_save", RETRO_SAVE_ROOT_SYSTEM_DIR, 1, 0 },
      { "tpak2", "n64.sav", RETRO_SAVE_ROOT_CONTENT_DIR, 0, 2 },
      { "tpak3", "game.port3.sav", RETRO_SAVE_ROOT_SAVE_DIR, 0, 3 },
      { "tpak4", "other.port4.sav", RETRO_SAVE_ROOT_SAVE_DIR, 0, 4 }
   };
   uint64_t before;
   uint64_t during;
   uint64_t old_dd;
   unsigned i;

   provide_interface = true;
   accept_set = true;
   instance = RETRO_SAVE_INSTANCE_PRIMARY;
   version = RETRO_SAVE_INTERFACE_VERSION;
   storage_kinds = RETRO_SAVE_STORAGE_BIT(RETRO_SAVE_STORAGE_FRONTEND_BUFFER) |
                   RETRO_SAVE_STORAGE_BIT(RETRO_SAVE_STORAGE_CORE_FILE);
   n64_save_begin(environment, 0, &memory);
   n64_save_add_file(1, RETRO_SAVE_ROOT_SYSTEM_DIR,
         "/system/parallel_n64_dd_0000000000000000.ndd.disk_save", 1);
   n64_save_add_file(2, RETRO_SAVE_ROOT_ABSOLUTE, "/user/picked.sav", 0);
   n64_save_add_file(3, RETRO_SAVE_ROOT_CONTENT_DIR, "/content/n64.sav", 0);
   n64_save_add_file(4, RETRO_SAVE_ROOT_SAVE_DIR, "/saves/game.port3.sav", 0);
   n64_save_add_file(5, RETRO_SAVE_ROOT_ABSOLUTE, "/user/picked.sav", 0);
   expected_files = files;
   expected_file_count = sizeof(files) / sizeof(files[0]);
   n64_save_register();

   CHECK(generation && can_snapshot);
   CHECK(can_snapshot(0));
   before = generation(0);
   old_dd = generation(1);
   n64_save_note_write(0);
   CHECK(generation(0) != before);
   CHECK(generation(1) == old_dd);
   CHECK(!can_snapshot(0));
   for (i = 0; i < 49; i++)
      n64_save_end_frame(50);
   CHECK(!can_snapshot(0));
   n64_save_end_frame(50);
   CHECK(can_snapshot(0));

   before = generation(2);
   n64_save_begin_file_write(5);
   during = generation(2);
   CHECK(during != before);
   CHECK(!can_snapshot(2));
   n64_save_end_file_write(5);
   CHECK(generation(2) != during);
   CHECK(!can_snapshot(2));
   for (i = 0; i < 59; i++)
      n64_save_end_frame(60);
   CHECK(!can_snapshot(2));
   n64_save_end_frame(60);
   CHECK(can_snapshot(2));

   before = generation(2);
   n64_save_remove_file(2);
   n64_save_begin_file_write(5);
   during = generation(2);
   CHECK(during != before);
   CHECK(!can_snapshot(2));
   n64_save_end_file_write(5);
   CHECK(generation(2) != during);
   CHECK(!can_snapshot(2));

   n64_save_add_file(2, RETRO_SAVE_ROOT_ABSOLUTE, "/user/picked.sav", 0);
   n64_save_remove_file(5);
   before = generation(2);
   n64_save_note_write(2);
   CHECK(generation(2) != before);
   n64_save_remove_file(2);

   n64_save_add_file(5, RETRO_SAVE_ROOT_SAVE_DIR, "/saves/other.port4.sav", 0);
   before = generation(2);
   n64_save_note_write(5);
   CHECK(generation(2) == before);
   CHECK(!can_snapshot(2));
   n64_save_add_file(5, RETRO_SAVE_ROOT_SAVE_DIR, "/saves/other.port4.sav", 0);
   expected_files = replaced;
   n64_save_register();
   CHECK(can_snapshot(4));
   n64_save_end();
   expected_file_count = 0;
}

int main(void)
{
   test_srm_registration();
   test_instance_fallback();
   test_device_paths_and_generations();
   puts("test_save_items: all checks passed");
   return 0;
}
