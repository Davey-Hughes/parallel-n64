#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <streams/file_stream.h>

#include "api/callbacks.h"
#include "backends/api/clock_backend.h"
#include "backends/api/rumble_backend.h"
#include "backends/api/storage_backend.h"
#include "backends/file_storage.h"
#include "main/main.h"
#include "save_items.h"

#define CHECK(condition) do { \
   if (!(condition)) \
   { \
      fprintf(stderr, "%d: %s\n", __LINE__, #condition); \
      exit(1); \
   } \
} while (0)

struct RFILE
{
   const uint8_t *input;
   size_t offset;
};

static RFILE output;
static uint8_t gb_rom[0x8000];
static uint8_t written_save[8];
static size_t written_size;
static bool short_write;
static bool fail_close;
static bool cart_inserted;
static unsigned item_count;
static save_memory_data memory;

const char *retro_transferpak_rom_path = "trial.gb";
const char *retro_transferpak_ram_path = "trial.sav";
bool retro_transferpak_ram_sidecar;
const struct clock_backend_interface g_iclock_ctime_plus_delta = { 0 };
const struct rumble_backend_interface g_irumble_backend_plugin_compat = { 0 };

static void RETRO_CALLCONV discard_log(enum retro_log_level level, const char *fmt, ...)
{
   (void)level;
   (void)fmt;
}

retro_log_printf_t log_cb = discard_log;

void DebugMessage(int level, const char *message, ...)
{
   (void)level;
   (void)message;
}

static bool RETRO_CALLCONV environment(unsigned command, void *data)
{
   if (command == RETRO_ENVIRONMENT_GET_SAVE_FRONTEND_INTERFACE)
   {
      struct retro_save_frontend_interface *frontend = data;
      frontend->instance = RETRO_SAVE_INSTANCE_PRIMARY;
      return true;
   }
   if (command == RETRO_ENVIRONMENT_SET_SAVE_INTERFACE)
   {
      const struct retro_save_interface *set = data;
      item_count = set->num_items;
      if (item_count > 1)
         CHECK(strcmp(set->items[1].path, "trial.sav") == 0);
      return true;
   }
   return false;
}

retro_environment_t environ_cb = environment;

RFILE *filestream_open(const char *path, unsigned mode, unsigned hints)
{
   (void)hints;
   output.offset = 0;
   if (!(mode & RETRO_VFS_FILE_ACCESS_WRITE))
   {
      if (!cart_inserted || strcmp(path, "trial.gb") != 0)
         return NULL;
      output.input = gb_rom;
      return &output;
   }
   if (!(mode & RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING))
      written_size = 0;
   output.input = NULL;
   return &output;
}

int64_t filestream_get_size(RFILE *file)
{
   return file->input ? sizeof(gb_rom) : written_size;
}

int64_t filestream_read(RFILE *file, void *data, int64_t length)
{
   CHECK(file->input && length == sizeof(gb_rom));
   memcpy(data, file->input, (size_t)length);
   return length;
}

int64_t filestream_write(RFILE *file, const void *data, int64_t length)
{
   size_t count = (size_t)length;
   if (short_write)
   {
      count /= 2;
      short_write = false;
   }
   CHECK(count <= sizeof(written_save) - file->offset);
   memcpy(written_save + file->offset, data, count);
   file->offset += count;
   if (file->offset > written_size)
      written_size = file->offset;
   return count;
}

int64_t filestream_seek(RFILE *file, int64_t offset, int origin)
{
   CHECK(origin == RETRO_VFS_SEEK_POSITION_START);
   CHECK(offset >= 0 && (uint64_t)offset <= sizeof(written_save));
   file->offset = (size_t)offset;
   return offset;
}

int filestream_close(RFILE *file)
{
   if (fail_close)
   {
      written_save[file->offset - 1] = 0;
      fail_close = false;
      return -1;
   }
   return 0;
}

static void test_file_write_retry(void)
{
   uint8_t bytes[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
   struct file_storage storage;

   memset(&storage, 0, sizeof(storage));
   storage.data = bytes;
   storage.size = sizeof(bytes);
   storage.filename = "trial.sav";
   storage.first_access = 1;

   short_write = true;
   g_ifile_storage.save(&storage, 0, 2);
   bytes[4] = 9;
   g_ifile_storage.save(&storage, 4, 1);
   CHECK(written_size == sizeof(bytes));
   CHECK(memcmp(written_save, bytes, sizeof(bytes)) == 0);

   storage.first_access = 1;
   fail_close = true;
   g_ifile_storage.save(&storage, 0, 2);
   bytes[0] = 13;
   g_ifile_storage.save(&storage, 0, 1);
   CHECK(memcmp(written_save, bytes, sizeof(bytes)) == 0);

   bytes[0] = 10;
   bytes[1] = 11;
   short_write = true;
   g_ifile_storage.save(&storage, 0, 2);
   bytes[7] = 12;
   g_ifile_storage.save(&storage, 7, 1);
   CHECK(written_size == sizeof(bytes));
   CHECK(memcmp(written_save, bytes, sizeof(bytes)) == 0);
}

static void test_transfer_pak_removes_old_save(void)
{
   n64_save_begin(environment, 0, &memory);
   cart_inserted = true;
   gb_rom[0x147] = 0x03;
   gb_rom[0x149] = 0x02;
   main_change_gb_cart(0);
   n64_save_publish_changes();
   CHECK(item_count == 2);

   gb_rom[0x147] = 0;
   main_change_gb_cart(0);
   n64_save_publish_changes();
   CHECK(item_count == 1);

   gb_rom[0x147] = 0x03;
   main_change_gb_cart(0);
   n64_save_publish_changes();
   CHECK(item_count == 2);

   cart_inserted = false;
   main_change_gb_cart(0);
   n64_save_publish_changes();
   CHECK(item_count == 1);
   n64_save_end();
}

int main(void)
{
   test_file_write_retry();
   test_transfer_pak_removes_old_save();
   puts("test_save_storage: all checks passed");
   return 0;
}
