#include <string.h>

#include "save_items.h"

#define N64_SRM_FLAGS (RETRO_SAVE_FLAG_EXACT_SIZE | RETRO_SAVE_FLAG_HARDWARE_SHARED | RETRO_SAVE_FLAG_UNLOAD_WRITES)
#define N64_SRM_STORAGE RETRO_SAVE_STORAGE_BIT(RETRO_SAVE_STORAGE_FRONTEND_BUFFER)
#define N64_FILE_STORAGE RETRO_SAVE_STORAGE_BIT(RETRO_SAVE_STORAGE_CORE_FILE)
#define N64_SAVE_SLOT_BIT(slot) (1u << (slot))

struct n64_save_activity
{
   uint64_t generation;
   uint64_t last_write;
   bool writing;
};

struct n64_save_file
{
   /* Borrowed from file_storage until n64_save_remove_file. */
   const char *path;
   unsigned root;
   unsigned content_index;
   unsigned peers;
};

struct n64_save_retired
{
   struct n64_save_activity activity;
   /* Remaining writers of a path in the frontend's previous registration. */
   unsigned peers;
};

static retro_environment_t save_env;
static unsigned save_instance;
static uint64_t save_kinds;
static uint64_t save_flags;
static struct retro_save_segment srm_segments[7];
static struct retro_save_item srm_item;
static struct n64_save_file save_files[N64_SAVE_SLOT_COUNT];
static struct n64_save_activity activity[N64_SAVE_SLOT_COUNT];
static struct n64_save_retired retired[N64_SAVE_SLOT_COUNT];
static unsigned retired_mask;
static unsigned registered_mask;
static unsigned registered_slots[N64_SAVE_SLOT_COUNT];
static unsigned registered_count;
static uint64_t save_generation;
static uint64_t save_vi_count;
static unsigned save_vi_hz;
static bool devices_changed;
static bool save_finished;

void n64_save_begin(retro_environment_t env, unsigned content_index,
      save_memory_data *memory)
{
   struct retro_save_frontend_interface frontend;
   unsigned i;

   save_env = NULL;
   save_instance = RETRO_SAVE_INSTANCE_PRIMARY;
   save_kinds = 0;
   save_flags = 0;
   save_generation = 0;
   save_vi_count = 0;
   save_vi_hz = 60;
   retired_mask = 0;
   registered_mask = 0;
   registered_count = 0;
   devices_changed = false;
   save_finished = false;
   memset(save_files, 0, sizeof(save_files));
   memset(activity, 0, sizeof(activity));
   memset(&frontend, 0, sizeof(frontend));
   frontend.interface_version = RETRO_SAVE_INTERFACE_VERSION;
   frontend.storage_kinds = N64_SRM_STORAGE | N64_FILE_STORAGE;
   frontend.item_flags = N64_SRM_FLAGS | RETRO_SAVE_FLAG_CONTAINS_CONTENT;
   if (!env(RETRO_ENVIRONMENT_GET_SAVE_FRONTEND_INTERFACE, &frontend)
         || frontend.interface_version < RETRO_SAVE_INTERFACE_VERSION)
      return;

   save_instance = frontend.instance;
   save_kinds = frontend.storage_kinds;
   save_flags = frontend.item_flags;
   if (!(save_kinds & (N64_SRM_STORAGE | N64_FILE_STORAGE)))
      return;
   save_env = env;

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
}

bool n64_save_can_persist(void)
{
   return save_instance == RETRO_SAVE_INSTANCE_PRIMARY;
}

static const struct n64_save_activity *n64_save_registered_activity(unsigned item)
{
   unsigned slot;

   if (item >= registered_count)
      return NULL;
   slot = registered_slots[item];
   return (retired_mask & N64_SAVE_SLOT_BIT(slot)) ? &retired[slot].activity : &activity[slot];
}

static uint64_t RETRO_CALLCONV n64_save_get_generation(unsigned item)
{
   const struct n64_save_activity *entry = n64_save_registered_activity(item);
   return entry ? entry->generation : 0;
}

static bool RETRO_CALLCONV n64_save_can_snapshot(unsigned item)
{
   const struct n64_save_activity *entry = n64_save_registered_activity(item);
   return save_finished || !entry || (!entry->writing && (!entry->generation ||
         save_vi_count - entry->last_write >= save_vi_hz));
}

static const char *n64_save_file_name(const char *path)
{
   const char *separator = strrchr(path, '/');
#ifdef _WIN32
   const char *backslash = strrchr(path, '\\');
   if (backslash && (!separator || backslash > separator))
      separator = backslash;
#endif
   return separator ? separator + 1 : path;
}

static void n64_save_describe_file(struct retro_save_item *item, unsigned slot)
{
   static const char *const ids[] = { "dd", "tpak1", "tpak2", "tpak3", "tpak4" };
   static const char *const labels[] = {
      "64DD disk save", "Transfer Pak 1 save", "Transfer Pak 2 save",
      "Transfer Pak 3 save", "Transfer Pak 4 save"
   };
   const struct n64_save_file *file = &save_files[slot];

   memset(item, 0, sizeof(*item));
   item->id = ids[slot - N64_SAVE_DD];
   item->label = labels[slot - N64_SAVE_DD];
   item->root = file->root;
   item->path = file->root == RETRO_SAVE_ROOT_ABSOLUTE
      ? file->path : n64_save_file_name(file->path);
   item->content_index = file->content_index;
   item->storage = RETRO_SAVE_STORAGE_CORE_FILE;
   item->legacy_memory = RETRO_SAVE_NO_LEGACY_MEMORY;
   item->state_relation = RETRO_SAVE_STATE_NOT_IN_STATE;
   item->write_timing = RETRO_SAVE_WRITE_THROUGH;
   item->role = RETRO_SAVE_ROLE_PROGRESS;
   if (slot == N64_SAVE_DD)
   {
      item->flags = RETRO_SAVE_FLAG_CONTAINS_CONTENT;
      item->scope = RETRO_SAVE_SCOPE_CONTENT;
   }
   else
   {
      item->scope = RETRO_SAVE_SCOPE_UNKNOWN;
      item->port = slot - N64_SAVE_TPAK1 + 1;
   }
}

void n64_save_register(void)
{
   struct retro_save_interface registration;
   struct retro_save_item items[N64_SAVE_SLOT_COUNT];
   unsigned slots[N64_SAVE_SLOT_COUNT];
   unsigned selected = 0;
   unsigned seen = 0;
   unsigned count = 0;
   unsigned slot;

   if (!save_env)
      return;

   devices_changed = false;
   if (save_kinds & N64_SRM_STORAGE)
   {
      items[count] = srm_item;
      slots[count++] = N64_SAVE_SRM;
      selected |= N64_SAVE_SLOT_BIT(N64_SAVE_SRM);
   }
   for (slot = N64_SAVE_DD; slot < N64_SAVE_SLOT_COUNT; slot++)
   {
      const struct n64_save_file *file = &save_files[slot];
      if (!file->path || (file->peers & seen))
         continue;
      n64_save_describe_file(&items[count], slot);
      slots[count++] = slot;
      selected |= N64_SAVE_SLOT_BIT(slot);
      seen |= file->peers;
   }
   if (!count && !registered_count)
      return;

   memset(&registration, 0, sizeof(registration));
   registration.interface_version = RETRO_SAVE_INTERFACE_VERSION;
   registration.item_size = sizeof(srm_item);
   registration.items = items;
   registration.num_items = count;
   registration.get_generation = n64_save_get_generation;
   registration.can_snapshot = n64_save_can_snapshot;
   if (save_env(RETRO_ENVIRONMENT_SET_SAVE_INTERFACE, &registration))
   {
      memcpy(registered_slots, slots, count * sizeof(slots[0]));
      registered_count = count;
      registered_mask = selected;
   }
   else
   {
      registered_count = 0;
      registered_mask = 0;
   }
   retired_mask = 0;
}

void n64_save_publish_changes(void)
{
   if (devices_changed)
      n64_save_register();
}

void n64_save_remove_file(unsigned slot)
{
   unsigned i;
   unsigned bit = N64_SAVE_SLOT_BIT(slot);

   if (!save_files[slot].path)
      return;
   if ((registered_mask & bit) && !(retired_mask & bit))
   {
      retired[slot].activity = activity[slot];
      retired[slot].peers = save_files[slot].peers;
      retired_mask |= bit;
   }
   for (i = N64_SAVE_DD; i < N64_SAVE_SLOT_COUNT; i++)
   {
      save_files[i].peers &= ~bit;
      retired[i].peers &= ~bit;
   }
   memset(&save_files[slot], 0, sizeof(save_files[slot]));
   memset(&activity[slot], 0, sizeof(activity[slot]));
   devices_changed = true;
}

void n64_save_add_file(unsigned slot, unsigned root, const char *path,
      unsigned content_index)
{
   struct n64_save_file *file = &save_files[slot];
   unsigned i;

   n64_save_remove_file(slot);
   if (!(save_kinds & N64_FILE_STORAGE) || !path || !*path ||
         (slot == N64_SAVE_DD && !(save_flags & RETRO_SAVE_FLAG_CONTAINS_CONTENT)))
      return;
   file->path = path;
   file->root = root;
   file->content_index = content_index;
   file->peers = N64_SAVE_SLOT_BIT(slot);
   for (i = N64_SAVE_DD; i < N64_SAVE_SLOT_COUNT; i++)
   {
      struct n64_save_file *peer = &save_files[i];
      if (i == slot || !peer->path || strcmp(peer->path, path) != 0)
         continue;
      peer->peers |= N64_SAVE_SLOT_BIT(slot);
      file->peers |= N64_SAVE_SLOT_BIT(i);
      activity[slot] = activity[i];
   }
   for (i = N64_SAVE_DD; retired_mask && i < N64_SAVE_SLOT_COUNT; i++)
      if ((retired_mask & N64_SAVE_SLOT_BIT(i)) && (retired[i].peers & file->peers))
         retired[i].peers |= N64_SAVE_SLOT_BIT(slot);
   devices_changed = true;
}

static void n64_save_mark_write(unsigned slot, bool writing)
{
   struct n64_save_activity *entry = &activity[slot];
   unsigned bit = N64_SAVE_SLOT_BIT(slot);
   unsigned peers;
   unsigned i;

   if (!save_env)
      return;
   entry->generation = ++save_generation;
   entry->last_write = save_vi_count;
   entry->writing = writing;
   peers = save_files[slot].peers & ~bit;
   if (slot != N64_SAVE_SRM)
      for (i = N64_SAVE_DD; (peers || retired_mask) && i < N64_SAVE_SLOT_COUNT; i++)
      {
         unsigned peer = N64_SAVE_SLOT_BIT(i);
         if (peers & peer)
            activity[i] = *entry;
         if ((retired_mask & peer) && (retired[i].peers & bit))
            retired[i].activity = *entry;
      }
}

void n64_save_note_write(unsigned slot)
{
   n64_save_mark_write(slot, false);
}

void n64_save_begin_file_write(unsigned slot)
{
   n64_save_mark_write(slot, true);
}

void n64_save_end_file_write(unsigned slot)
{
   n64_save_mark_write(slot, false);
}

void n64_save_end_frame(unsigned vi_hz)
{
   if (!save_env)
      return;
   save_vi_count++;
   if (vi_hz)
      save_vi_hz = vi_hz;
}

void n64_save_end(void)
{
   /* Renderer teardown can still run after retro_unload_game. */
   save_env = NULL;
   save_finished = true;
}
