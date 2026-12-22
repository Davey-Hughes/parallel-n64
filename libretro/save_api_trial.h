/*
 * Copyright (C) 2010-2024 The RetroArch team
 *
 * Permission is hereby granted, free of charge,
 * to any person obtaining a copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software,
 * and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef PARALLEL_N64_SAVE_API_TRIAL_H
#define PARALLEL_N64_SAVE_API_TRIAL_H

#include <libretro.h>

/* Experimental save ABI from RetroArch 53b14fe464. */
#ifdef __cplusplus
extern "C" {
#endif

#define RETRO_ENVIRONMENT_GET_SAVE_FRONTEND_INTERFACE (111 | RETRO_ENVIRONMENT_EXPERIMENTAL)
#define RETRO_ENVIRONMENT_SET_SAVE_INTERFACE (112 | RETRO_ENVIRONMENT_EXPERIMENTAL)

/** @defgroup RETRO_SAVE Save items
 * @{
 */

/** The version of the save item interface this header describes. */
#define RETRO_SAVE_INTERFACE_VERSION 1

/** Who writes an item's bytes. */
enum retro_save_storage
{
   /** The core writes one file and only describes it here. */
   RETRO_SAVE_STORAGE_CORE_FILE       = 0,

   /** The core writes a folder and only describes it here. */
   RETRO_SAVE_STORAGE_CORE_FOLDER     = 1,

   /**
    * The frontend loads and writes the item from \c segments, concatenated
    * in order, as it does for \c RETRO_MEMORY_SAVE_RAM today. Every frontend
    * that implements this interface supports this kind.
    */
   RETRO_SAVE_STORAGE_FRONTEND_BUFFER = 2,

   /**
    * The core encodes and decodes variable-length bytes through the blob
    * callbacks; the frontend owns the file I/O.
    */
   RETRO_SAVE_STORAGE_FRONTEND_BLOB   = 3,

   /** The save is written into the content file itself. */
   RETRO_SAVE_STORAGE_IN_CONTENT      = 4,

   /** A real device or another process holds the data. */
   RETRO_SAVE_STORAGE_EXTERNAL        = 5,

   /** Rebuilt on every load, or deliberately not persisted. */
   RETRO_SAVE_STORAGE_NOT_PERSISTED   = 6,

   RETRO_SAVE_STORAGE_DUMMY           = INT_MAX
};

/** Bit for a storage kind in
 * \c retro_save_frontend_interface::storage_kinds. */
#define RETRO_SAVE_STORAGE_BIT(s) ((uint64_t)1 << (s))

/** How many games an item belongs to. */
enum retro_save_scope
{
   /**
    * Not stated. A frontend describes the item, never restores it from a
    * backup, and treats it as per-game when a state loads.
    */
   RETRO_SAVE_SCOPE_UNKNOWN       = 0,

   /** One loaded content, named by \c content_index. */
   RETRO_SAVE_SCOPE_CONTENT       = 1,

   /** One game across its discs and files, named by \c game_key. */
   RETRO_SAVE_SCOPE_GAME          = 2,

   /** Every game of this core, per \c scope_key. */
   RETRO_SAVE_SCOPE_SHARED        = 3,

   /** A peripheral shared by the games that use it, per \c scope_key. */
   RETRO_SAVE_SCOPE_ACCESSORY     = 4,

   /** The emulated machine itself: firmware, NVRAM, clock, per \c scope_key. */
   RETRO_SAVE_SCOPE_CONSOLE       = 5,

   /**
    * Another game's save, named by \c game_key and \c port, written live by
    * this core (a Transfer Pak, a GBA slot). Needs
    * \c RETRO_SAVE_FEATURE_FOREIGN. Under \c RETRO_SAVE_ROOT_FRONTEND,
    * \c game_key is "path:<that content's path>" and the frontend resolves
    * it to that content's own save file, with the extension in \c path.
    */
   RETRO_SAVE_SCOPE_OTHER_CONTENT = 6,

   RETRO_SAVE_SCOPE_DUMMY         = INT_MAX
};

/** Where \c retro_save_item::path is relative to. */
enum retro_save_root
{
   /**
    * The frontend names the file as it names \c .srm today, from the content
    * at \c content_index and the extension in \c path, and reports the result
    * through \c get_path.
    */
   RETRO_SAVE_ROOT_FRONTEND     = 0,

   /** \c RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY. */
   RETRO_SAVE_ROOT_SAVE_DIR     = 1,

   /** \c RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY. */
   RETRO_SAVE_ROOT_SYSTEM_DIR   = 2,

   /** The directory of the content at \c content_index. */
   RETRO_SAVE_ROOT_CONTENT_DIR  = 3,

   /** The content file itself, for \c RETRO_SAVE_STORAGE_IN_CONTENT only;
    * \c path is ignored. A frontend writes it only to restore a copy while
    * the content is closed. */
   RETRO_SAVE_ROOT_CONTENT_FILE = 4,

   /** \c path is absolute, chosen by the core (an ini setting, for example). */
   RETRO_SAVE_ROOT_ABSOLUTE     = 5,

   RETRO_SAVE_ROOT_DUMMY        = INT_MAX
};

/** What an item holds, so a frontend can decide what to back up. */
enum retro_save_role
{
   RETRO_SAVE_ROLE_UNKNOWN    = 0,

   /** Battery saves, slots, cards. */
   RETRO_SAVE_ROLE_PROGRESS   = 1,

   /** Configuration the game or core keeps. Not backed up by default. */
   RETRO_SAVE_ROLE_SETTINGS   = 2,

   /** Progress mixed with settings, installs or caches. */
   RETRO_SAVE_ROLE_MIXED      = 3,

   RETRO_SAVE_ROLE_HISCORE    = 4,

   /** A clock. Restore it together with its \c group. */
   RETRO_SAVE_ROLE_CLOCK      = 5,

   /** An SD card or hard disk image that may hold anything. */
   RETRO_SAVE_ROLE_USER_DRIVE = 6,

   /** Never backed up. */
   RETRO_SAVE_ROLE_CACHE      = 7,

   RETRO_SAVE_ROLE_DUMMY      = INT_MAX
};

/** What loading a save state does to an item. */
enum retro_save_state_relation
{
   RETRO_SAVE_STATE_UNKNOWN          = 0,

   /** The item is not in states; a load leaves it alone. */
   RETRO_SAVE_STATE_NOT_IN_STATE     = 1,

   /** A load replaces the bytes in memory; the file follows at the next
    * write. */
   RETRO_SAVE_STATE_LOAD_OVERWRITES  = 2,

   /** A load rewrites the file during \c retro_unserialize. */
   RETRO_SAVE_STATE_LOAD_WRITES_FILE = 3,

   /** Saved in states but ignored when one is loaded. */
   RETRO_SAVE_STATE_STORED_IGNORED   = 4,

   RETRO_SAVE_STATE_DUMMY            = INT_MAX
};

/** When a core-written item reaches disk. */
enum retro_save_write_timing
{
   RETRO_SAVE_WRITE_UNKNOWN   = 0,

   /** On every game write. */
   RETRO_SAVE_WRITE_THROUGH   = 1,

   /** Some time after the last write, in host or emulated time. */
   RETRO_SAVE_WRITE_DEBOUNCED = 2,

   /** On a timer. */
   RETRO_SAVE_WRITE_PERIODIC  = 3,

   /** Only at unload; the file is stale while the game runs. */
   RETRO_SAVE_WRITE_AT_UNLOAD = 4,

   /** The frontend writes it (\c RETRO_SAVE_STORAGE_FRONTEND_*). */
   RETRO_SAVE_WRITE_FRONTEND  = 5,

   RETRO_SAVE_WRITE_DUMMY     = INT_MAX
};

/** Item flags. Negotiated: the frontend clears bits it does not understand,
 * and a core must not depend on a cleared bit. */

/** The file embeds the content (a flash image with the game in it). Never
 * exported or uploaded. */
#define RETRO_SAVE_FLAG_CONTAINS_CONTENT       ((uint64_t)1 << 0)

/** The file is a patch against the content named by \c base_hash. */
#define RETRO_SAVE_FLAG_DIFF_OF_CONTENT        ((uint64_t)1 << 1)

/** A reload takes effect only at the next \c retro_reset. */
#define RETRO_SAVE_FLAG_RELOAD_NEEDS_RESET     ((uint64_t)1 << 2)

/** The core overwrites parts of the item from its options after a load, so
 * a restore is not byte-exact. */
#define RETRO_SAVE_FLAG_CORE_REWRITES          ((uint64_t)1 << 3)

/** The authoritative copy lives elsewhere until unload; the file is stale. */
#define RETRO_SAVE_FLAG_LIVE_ELSEWHERE         ((uint64_t)1 << 4)

/** The clock inside is anchored to host time. */
#define RETRO_SAVE_FLAG_HOST_CLOCK             ((uint64_t)1 << 5)

/** Holds credentials or personal data. A frontend never uploads it. */
#define RETRO_SAVE_FLAG_SENSITIVE              ((uint64_t)1 << 6)

/** Other programs read this file directly: a frontend writes it raw, whatever
 * its save file compression. Frontend-owned items only. */
#define RETRO_SAVE_FLAG_RAW_ONLY               ((uint64_t)1 << 7)

/** The hardware shares this memory more widely than it is stored (a console
 * EEPROM stored per game). */
#define RETRO_SAVE_FLAG_HARDWARE_SHARED        ((uint64_t)1 << 8)

/** A \c RETRO_SAVE_STORAGE_FRONTEND_BUFFER file is exactly the item's size:
 * a frontend drops the bytes of a longer file past the item, after keeping a
 * copy. Without it they are written back. This preserves file-size-based
 * type detection or retires an unused tail still reported by a legacy
 * memory. */
#define RETRO_SAVE_FLAG_EXACT_SIZE             ((uint64_t)1 << 9)

/** The core writes the item while unloading (an emulated power-off, a final
 * export) and finishes those writes before \c retro_unload_game returns. A
 * frontend writes the image it takes after \c retro_unload_game returns, not
 * the one just before, and the core keeps the item's buffers and callbacks
 * working until \c retro_deinit. */
#define RETRO_SAVE_FLAG_UNLOAD_WRITES          ((uint64_t)1 << 10)

/** The blob's encoding is the core's own, compressed or not. When the user
 * picks \c RETRO_SAVE_COMPRESSION_CORE, a frontend stores the bytes
 * \c blob_save gives as they are; otherwise it treats them as any blob.
 * \c RETRO_SAVE_STORAGE_FRONTEND_BLOB only. Such an encoding never begins
 * with the bytes "#RZIPv". */
#define RETRO_SAVE_FLAG_CORE_ENCODES           ((uint64_t)1 << 11)

/** One memory block of a frontend-owned buffer. */
struct retro_save_segment
{
   void *data;
   size_t size;
};

/**
 * One save item. \c retro_save_interface::item_size is the stride only:
 * a member appended after version 1 is read only when
 * \c interface_version says it exists. Members are appended only.
 */
struct retro_save_item
{
   /** \c RETRO_SAVE_FLAG_*. */
   uint64_t flags;

   /** Stable within this core. A new meaning gets a new id. Never derived
    * from a file extension. */
   const char *id;

   /** Shown to the user. */
   const char *label;

   /** Items with the same group are restored together; may be \c NULL. */
   const char *group;

   /** Key for \c RETRO_SAVE_SCOPE_SHARED, \c _ACCESSORY and \c _CONSOLE: a
    * region, a port, a size, a BIOS name; may be \c NULL. */
   const char *scope_key;

   /**
    * The game this item belongs to when the content path does not say:
    * "<scheme>:<value>", for example "serial:SLUS-00594", "title:Doom",
    * "sha1:...". \c NULL means the content path.
    */
   const char *game_key;

   /** Under \c RETRO_SAVE_ROOT_FRONTEND, the extension without a dot ("srm").
    * Under other roots, a path relative to the root, or absolute. Ignored
    * under \c RETRO_SAVE_ROOT_CONTENT_FILE. */
   const char *path;

   /**
    * \c NULL-terminated earlier names under the same root, oldest last.
    * A frontend reads the first that exists when \c path does not, the next
    * when the core refuses one, and never writes, deletes or renames them.
    * On a \c RETRO_SAVE_STORAGE_FRONTEND_BUFFER item, only names in a layout
    * that loads raw, unless \c legacy_load converts them. Never another
    * item's file. List a large file in the registration made from
    * \c retro_load_game: a later registration's files are read between two
    * frames. May be \c NULL.
    */
   const char *const *legacy_paths;

   /**
    * \c NULL-terminated patterns naming the files of a \c CORE_FOLDER item.
    * A pattern is matched against a file's path relative to the folder,
    * with '/' between directories on every platform and case ignored: '*'
    * matches any run of characters, '/' included, '?' any one character,
    * "[abc]" one of the characters listed (no ranges or negation), and a
    * backslash makes the next character literal. \c NULL or an empty list
    * means everything.
    *
    * A folder at the root directory itself (\c path "") must list its own
    * files, as that directory also holds files the core does not write:
    * other games' saves, the frontend's \c .srm, \c .rtc, savestates,
    * replays and disk index and their write temps, BIOS files. A game
    * that saves beside its data files, in a directory of its own, uses
    * \c RETRO_SAVE_ROOT_CONTENT_DIR, \c path "" and include
    * { "*.sav", NULL }. A core that owns a whole directory names a
    * subfolder instead.
    */
   const char *const *include;

   /** \c NULL-terminated patterns, as for \c include, of files a
    * \c CORE_FOLDER item leaves out; may be \c NULL. */
   const char *const *exclude;

   /**
    * Cross-core identity of the bytes. \c NULL means unknown: the frontend
    * compares no tag for the item. While the content stays loaded, a change
    * between \c RETRO_SAVE_STORAGE_FRONTEND_BUFFER and
    * \c RETRO_SAVE_STORAGE_FRONTEND_BLOB, or for a buffer another \c id at
    * another size, still counts as a changed type: the frontend keeps a copy
    * of the file first.
    * In that time an untagged item does not clear the tag its file was last
    * written under: a later tagged item at that file is compared with that
    * tag. Grammar:
    *   "<system>:<memory>[+<memory>...]"  a raw hardware layout, segments in
    *                                        the listed order ("nes:wram+n163");
    *   "<core>:<name>[+<memory>...]"        a core-private layout, memories
    *                                        appended after it.
    * Cores sharing a private layout use the same <core> name, from the core
    * family that defined the layout.
    * A tag is a prefix of itself with one or more "+<memory>" appended: a
    * frontend loads a file of either tag into an item of the other. A
    * changed layout is a new tag; a tag is reused only for exactly its own
    * layout.
    */
   const char *format;

   /** \c NULL-terminated tags this core can load into this item besides its
    * own; may be \c NULL. On a \c RETRO_SAVE_STORAGE_FRONTEND_BUFFER item,
    * only tags whose files load raw, unless \c legacy_load converts them. */
   const char *const *accepts;

   /** Content hash the patch applies to, "<algo>:<hex>", for
    * \c RETRO_SAVE_FLAG_DIFF_OF_CONTENT; else \c NULL. */
   const char *base_hash;

   /** Memory blocks written concatenated, in file order. Required for
    * \c RETRO_SAVE_STORAGE_FRONTEND_BUFFER; else \c NULL. */
   const struct retro_save_segment *segments;

   /** Upper bound of a \c RETRO_SAVE_STORAGE_FRONTEND_BLOB; 0 = unknown. */
   size_t max_size;

   /** \c enum retro_save_storage. */
   unsigned storage;

   /** \c enum retro_save_scope. */
   unsigned scope;

   /** Owning content in a multi-content session; 0 otherwise. */
   unsigned content_index;

   /** Instance of a per-port item (a Controller Pak); 0 when not per port. */
   unsigned port;

   /** \c enum retro_save_root. */
   unsigned root;

   /**
    * The legacy memory this item replaces: \c RETRO_MEMORY_SAVE_RAM,
    * \c RETRO_MEMORY_RTC, a subsystem memory type, or
    * \c RETRO_SAVE_NO_LEGACY_MEMORY. Registration retires the frontend's
    * file handling for that memory. One item per legacy memory: on the
    * first load, the old file's bytes have one place to go. 0 is
    * \c RETRO_MEMORY_SAVE_RAM: an item that replaces none sets
    * \c RETRO_SAVE_NO_LEGACY_MEMORY.
    */
   unsigned legacy_memory;

   /** The core's revision of the bytes under \c format, compared only
    * between equal tags; 0 when none. A layout change is a new tag, not a
    * revision. */
   unsigned format_version;

   /** \c enum retro_save_role. */
   unsigned role;

   /** \c enum retro_save_state_relation. */
   unsigned state_relation;

   /** \c enum retro_save_write_timing. */
   unsigned write_timing;

   unsigned num_segments;
};

/** \c retro_save_item::legacy_memory when no legacy memory is replaced. */
#define RETRO_SAVE_NO_LEGACY_MEMORY 0xffffffffu

/** Operations a frontend requests from a core. */
enum retro_save_op
{
   /** Write one consistent image of a core-written item now, with nothing
    * left in the core's own buffers or threads. */
   RETRO_SAVE_OP_FLUSH  = 0,

   /** Re-read a core-written item from disk, as a hardware re-insert would. */
   RETRO_SAVE_OP_RELOAD = 1,

   RETRO_SAVE_OP_DUMMY  = INT_MAX
};

/** Results of requests, redirects and entry transfers. */
enum retro_save_result
{
   RETRO_SAVE_RESULT_DONE        = 0,

   /** Started; poll \c get_result. */
   RETRO_SAVE_RESULT_PENDING     = 1,

   RETRO_SAVE_RESULT_FAILED      = 2,

   /** Not safe now; the core declines. */
   RETRO_SAVE_RESULT_REFUSED     = 3,

   RETRO_SAVE_RESULT_NO_SPACE    = 4,
   RETRO_SAVE_RESULT_NAME_EXISTS = 5,

   /** The entry is copy- or move-protected. */
   RETRO_SAVE_RESULT_PROTECTED   = 6,

   RETRO_SAVE_RESULT_BAD_FORMAT  = 7,
   RETRO_SAVE_RESULT_UNSUPPORTED = 8,

   RETRO_SAVE_RESULT_DUMMY       = INT_MAX
};

/** Events a core reports through \c retro_save_frontend_interface::notify. */
enum retro_save_event
{
   /** The bytes of a frontend-owned buffer changed outside a game write
    * (a state load). */
   RETRO_SAVE_EVENT_CONTENTS_CHANGED = 0,

   /** The entry list of an item is stale. */
   RETRO_SAVE_EVENT_ENTRIES_CHANGED  = 1,

   RETRO_SAVE_EVENT_DUMMY            = INT_MAX
};

/** What the frontend keeps of this instance's saves. */
enum retro_save_instance
{
   /** Loads and keeps its own saves. */
   RETRO_SAVE_INSTANCE_PRIMARY   = 0,

   /** A copy run for run-ahead. Persists nothing. */
   RETRO_SAVE_INSTANCE_SECONDARY = 1,

   /** Loads its saves as a primary does and writes none: a second
    * player's game run from the first player's saves, for example. */
   RETRO_SAVE_INSTANCE_READ_ONLY = 2,

   RETRO_SAVE_INSTANCE_DUMMY     = INT_MAX
};

/** Features negotiated in \c retro_save_frontend_interface::features. */

/** The frontend calls \c request and \c get_result. */
#define RETRO_SAVE_FEATURE_REQUESTS    ((uint64_t)1 << 0)

/** The frontend acts on \c notify. */
#define RETRO_SAVE_FEATURE_EVENTS      ((uint64_t)1 << 1)

/** The frontend uses \c retro_save_entry_interface. */
#define RETRO_SAVE_FEATURE_ENTRIES     ((uint64_t)1 << 2)

/** The frontend resolves \c RETRO_SAVE_SCOPE_OTHER_CONTENT items. */
#define RETRO_SAVE_FEATURE_FOREIGN     ((uint64_t)1 << 3)

/** The frontend hands files in an earlier layout to \c legacy_load. */
#define RETRO_SAVE_FEATURE_LEGACY_LOAD ((uint64_t)1 << 4)

/**
 * Writes the resolved path of an item into \c buf.
 * @param item Index into the most recently registered item array; inside
 * \c retro_unload_game, the one registered when it was called.
 * @return The length the full path needs, excluding the terminator; 0 if
 * the item has no path. The result is truncated when it does not fit.
 */
typedef size_t (RETRO_CALLCONV *retro_save_get_path_t)(unsigned item,
      char *buf, size_t len);

/** Reports a \c retro_save_event for an item. */
typedef void (RETRO_CALLCONV *retro_save_notify_t)(unsigned event,
      unsigned item);

/** What a frontend did about a finding of \c get_issues. */
enum retro_save_verdict
{
   /** The call was refused. */
   RETRO_SAVE_VERDICT_REFUSED  = 0,

   /** The item was left out: \c get_path returns 0 for it. */
   RETRO_SAVE_VERDICT_LEFT_OUT = 1,

   /** The field was ignored, or read as its \c UNKNOWN value. */
   RETRO_SAVE_VERDICT_IGNORED  = 2,

   RETRO_SAVE_VERDICT_DUMMY    = INT_MAX
};

/** The member of \c retro_save_interface or \c retro_save_item a finding
 * is about. */
enum retro_save_field
{
   /** The call as a whole. */
   RETRO_SAVE_FIELD_NONE              = 0,

   RETRO_SAVE_FIELD_INTERFACE_VERSION = 1,
   RETRO_SAVE_FIELD_NUM_ITEMS         = 2,
   RETRO_SAVE_FIELD_ITEM_SIZE         = 3,
   RETRO_SAVE_FIELD_ITEMS             = 4,
   RETRO_SAVE_FIELD_REQUEST           = 5,
   RETRO_SAVE_FIELD_GET_RESULT        = 6,
   RETRO_SAVE_FIELD_GET_GENERATION    = 7,
   RETRO_SAVE_FIELD_CAN_SNAPSHOT      = 8,
   RETRO_SAVE_FIELD_LOADED            = 9,
   RETRO_SAVE_FIELD_LEGACY_LOAD       = 10,
   RETRO_SAVE_FIELD_REDIRECT          = 11,
   RETRO_SAVE_FIELD_BLOB_SIZE         = 12,
   RETRO_SAVE_FIELD_BLOB_SAVE         = 13,
   RETRO_SAVE_FIELD_BLOB_LOAD         = 14,
   RETRO_SAVE_FIELD_ENTRIES           = 15,

   RETRO_SAVE_FIELD_FLAGS             = 16,
   RETRO_SAVE_FIELD_ID                = 17,
   RETRO_SAVE_FIELD_LABEL             = 18,
   RETRO_SAVE_FIELD_GROUP             = 19,
   RETRO_SAVE_FIELD_SCOPE_KEY         = 20,
   RETRO_SAVE_FIELD_GAME_KEY          = 21,
   RETRO_SAVE_FIELD_PATH              = 22,
   RETRO_SAVE_FIELD_LEGACY_PATHS      = 23,
   RETRO_SAVE_FIELD_INCLUDE           = 24,
   RETRO_SAVE_FIELD_EXCLUDE           = 25,
   RETRO_SAVE_FIELD_FORMAT            = 26,
   RETRO_SAVE_FIELD_ACCEPTS           = 27,
   RETRO_SAVE_FIELD_BASE_HASH         = 28,
   RETRO_SAVE_FIELD_SEGMENTS          = 29,
   RETRO_SAVE_FIELD_MAX_SIZE          = 30,
   RETRO_SAVE_FIELD_STORAGE           = 31,
   RETRO_SAVE_FIELD_SCOPE             = 32,
   RETRO_SAVE_FIELD_CONTENT_INDEX     = 33,
   RETRO_SAVE_FIELD_PORT              = 34,
   RETRO_SAVE_FIELD_ROOT              = 35,
   RETRO_SAVE_FIELD_LEGACY_MEMORY     = 36,
   RETRO_SAVE_FIELD_FORMAT_VERSION    = 37,
   RETRO_SAVE_FIELD_ROLE              = 38,
   RETRO_SAVE_FIELD_STATE_RELATION    = 39,
   RETRO_SAVE_FIELD_WRITE_TIMING      = 40,
   RETRO_SAVE_FIELD_NUM_SEGMENTS      = 41,

   RETRO_SAVE_FIELD_DUMMY             = INT_MAX
};

/** \c retro_save_issue::item for a finding about the call as a whole. */
#define RETRO_SAVE_ISSUE_NO_ITEM 0xffffffffu

/** One finding of a \c SET_SAVE_INTERFACE call. This struct never changes
 * size; a later version adds a new struct and callback instead. */
struct retro_save_issue
{
   /** Index into the item array, or \c RETRO_SAVE_ISSUE_NO_ITEM. */
   unsigned item;

   /** \c enum retro_save_field. */
   unsigned field;

   /** \c enum retro_save_verdict. */
   unsigned verdict;

   /** For people; differs between frontends and versions. */
   const char *text;
};

/**
 * The findings of the last \c SET_SAVE_INTERFACE call, refused or not, in
 * item order. Points \c *issues at them, valid until the next call or
 * until the content unloads, and returns how many. A finding of the
 * check at the first fill (see \c SET_SAVE_INTERFACE, Ownership) follows
 * them while the pointer stays valid: only the count grows. A frontend
 * may return 0. A call from inside \c retro_unload_game that returns
 * \c true leaves the findings as they were.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_get_issues_t)(
      const struct retro_save_issue **issues);

/** What \c retro_save_frontend_interface::compression reports. */
enum retro_save_compression
{
   /** Save files are written raw. */
   RETRO_SAVE_COMPRESSION_OFF      = 0,

   /** The frontend compresses the frontend-owned files it writes, except
    * \c RETRO_SAVE_FLAG_RAW_ONLY items. Core-written files stay raw. */
   RETRO_SAVE_COMPRESSION_STANDARD = 1,

   /** As \c _STANDARD, but blobs marked \c RETRO_SAVE_FLAG_CORE_ENCODES are
    * stored as the core encodes them, and a core may compress the files it
    * writes itself in its own format. */
   RETRO_SAVE_COMPRESSION_CORE     = 2,

   RETRO_SAVE_COMPRESSION_DUMMY    = INT_MAX
};

/**
 * Filled by the frontend. Callbacks are valid after a \c true return from
 * \c RETRO_ENVIRONMENT_GET_SAVE_FRONTEND_INTERFACE.
 */
struct retro_save_frontend_interface
{
   /** In: the version the core was built for. Out: the version the
    * frontend provides, never above the core's. */
   unsigned interface_version;

   /** Out: \c enum retro_save_instance. */
   unsigned instance;

   /** In: \c RETRO_SAVE_STORAGE_BIT of the kinds the core wants.
    * Out: the kinds supported. */
   uint64_t storage_kinds;

   /** In: the \c RETRO_SAVE_FLAG_* bits the core uses.
    * Out: those understood. */
   uint64_t item_flags;

   /** In/out: \c RETRO_SAVE_FEATURE_*. */
   uint64_t features;

   retro_save_get_path_t   get_path;
   retro_save_notify_t     notify;
   retro_save_get_issues_t get_issues;

   /** Out: \c enum retro_save_compression, the user's choice when the call
    * was made. \c RETRO_SAVE_FRONTEND_EVENT_COMPRESSION_CHANGED reports a
    * later change. */
   unsigned compression;
};

/**
 * Starts an operation. Returns \c RETRO_SAVE_RESULT_DONE, \c _PENDING,
 * \c _FAILED, \c _REFUSED or \c _UNSUPPORTED.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_request_t)(unsigned item,
      unsigned op);

/** Polls the last request of \c op on \c item. */
typedef unsigned (RETRO_CALLCONV *retro_save_get_result_t)(unsigned item,
      unsigned op);

/** A counter that changes on every write to the item, including writes
 * from the core's own threads. */
typedef uint64_t (RETRO_CALLCONV *retro_save_get_generation_t)(unsigned item);

/**
 * Whether a copy of the item taken now holds a save the game finished.
 * False while the game is partway through writing it: a card, flash or
 * EEPROM write sequence, file system changes the game has not committed,
 * or a write still running on another thread. A core that cannot see
 * where the game's writes end may return false until the item has not
 * changed for a short time, as standalone emulators wait before writing
 * a card. About one second of emulated time is a reasonable starting
 * point. After \c retro_unload_game returns, a
 * core returns true for an item with \c RETRO_SAVE_FLAG_UNLOAD_WRITES: it
 * has finished its writes to that item (see Ordering at unload).
 */
typedef bool (RETRO_CALLCONV *retro_save_can_snapshot_t)(unsigned item);

/** Called after the frontend filled a frontend-owned item, or found no file
 * to fill it from. */
typedef void (RETRO_CALLCONV *retro_save_loaded_t)(unsigned item);

/**
 * Converts a file in an earlier layout into the item: its segments for a
 * buffer, its state for a blob. The file is \c legacy_paths[index], or, when
 * \c index is \c RETRO_SAVE_LEGACY_NONE, a copy tagged \c format that the
 * frontend restores. \c format is \c NULL when the tag is not known; \c buf
 * holds the whole file and is valid during the call. Returns \c false,
 * leaving the item unchanged, when it cannot; the frontend then tries the
 * next name, if any. The frontend never writes the file it read.
 */
typedef bool (RETRO_CALLCONV *retro_save_legacy_load_t)(unsigned item,
      unsigned index, const char *format, const void *buf, size_t len);

/** \c index of a \c legacy_load call for a file not in \c legacy_paths. */
#define RETRO_SAVE_LEGACY_NONE 0xffffffffu

/**
 * Asks the core to write a core-written item at \c path (a file for
 * \c CORE_FILE, a directory for \c CORE_FOLDER) until \c retro_unload_game.
 * Returns \c RETRO_SAVE_RESULT_DONE, \c _REFUSED or \c _FAILED.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_redirect_t)(unsigned item,
      const char *path);

/** Size the next \c blob_save needs. */
typedef size_t (RETRO_CALLCONV *retro_save_blob_size_t)(unsigned item);

/** Encodes the item into \c buf, filling all \c len bytes, with the same
 * bytes for the same contents: a frontend writes when the bytes change. */
typedef bool (RETRO_CALLCONV *retro_save_blob_save_t)(unsigned item,
      void *buf, size_t len);

/** Decodes \c buf, a whole file, into the item. May refuse by returning
 * \c false, leaving the item unchanged; for a \c legacy_paths name the
 * frontend then tries the next. */
typedef bool (RETRO_CALLCONV *retro_save_blob_load_t)(unsigned item,
      const void *buf, size_t len);

struct retro_save_entry_interface;

/** Events a frontend reports through \c retro_save_interface::frontend_event.
 * A core ignores an event it does not know. */
enum retro_save_frontend_event
{
   /** The user changed the save file compression: \c value is the new
    * \c enum retro_save_compression. A core encodes the files it writes
    * from then on; files already written may stay as they are, since every
    * encoding it wrote must still load. */
   RETRO_SAVE_FRONTEND_EVENT_COMPRESSION_CHANGED = 0,

   RETRO_SAVE_FRONTEND_EVENT_DUMMY               = INT_MAX
};

/** Reports a \c retro_save_frontend_event with its value. Called on the main
 * thread between \c retro_run calls, never inside another save callback, and
 * only for a \c RETRO_SAVE_INSTANCE_PRIMARY instance. A
 * \c RETRO_ENVIRONMENT_SET_SAVE_INTERFACE call made from inside it returns
 * \c false and leaves the registered set as it is. */
typedef void (RETRO_CALLCONV *retro_save_frontend_event_t)(unsigned event,
      uint64_t value);

/**
 * Filled by the core. Optional callbacks may be \c NULL. Requests never
 * block: a long operation returns \c RETRO_SAVE_RESULT_PENDING and the
 * frontend polls \c get_result.
 */
struct retro_save_interface
{
   /** \c RETRO_SAVE_INTERFACE_VERSION: the version the core was built for. */
   unsigned interface_version;

   unsigned num_items;

   /** \c sizeof(struct retro_save_item) in the core's build; the stride of
    * \c items. */
   size_t item_size;

   const struct retro_save_item *items;

   retro_save_request_t        request;        /* Optional - may be NULL */
   retro_save_get_result_t     get_result;     /* Required with request */
   retro_save_get_generation_t get_generation; /* Optional - may be NULL */
   retro_save_can_snapshot_t   can_snapshot;   /* Optional - may be NULL */
   retro_save_loaded_t         loaded;         /* Optional - may be NULL */
   retro_save_legacy_load_t    legacy_load;    /* Optional - may be NULL */
   retro_save_redirect_t       redirect;       /* Optional - may be NULL */

   /* Required when any item is RETRO_SAVE_STORAGE_FRONTEND_BLOB. */
   retro_save_blob_size_t      blob_size;
   retro_save_blob_save_t      blob_save;
   retro_save_blob_load_t      blob_load;

   /** Entry listing for containers and folders; \c NULL when none. */
   const struct retro_save_entry_interface *entries;

   retro_save_frontend_event_t frontend_event; /* Optional - may be NULL */
};

/** What kind of save an entry is. */
enum retro_save_entry_kind
{
   RETRO_SAVE_ENTRY_KIND_UNKNOWN = 0,
   RETRO_SAVE_ENTRY_KIND_MANUAL  = 1,
   RETRO_SAVE_ENTRY_KIND_AUTO    = 2,
   RETRO_SAVE_ENTRY_KIND_QUICK   = 3,

   /** Console data every game needs; never offered for deletion. */
   RETRO_SAVE_ENTRY_KIND_SYSTEM  = 4,

   RETRO_SAVE_ENTRY_KIND_DUMMY   = INT_MAX
};

/** Whether the core could load an entry. */
enum retro_save_entry_verdict
{
   RETRO_SAVE_ENTRY_VERDICT_UNKNOWN     = 0,
   RETRO_SAVE_ENTRY_VERDICT_LOADABLE    = 1,

   /** Content or data files the entry needs are missing. */
   RETRO_SAVE_ENTRY_VERDICT_NEEDS_FILES = 2,

   /** Written by a version the core no longer reads. */
   RETRO_SAVE_ENTRY_VERDICT_TOO_OLD     = 3,

   /** Belongs to other content. */
   RETRO_SAVE_ENTRY_VERDICT_OTHER_GAME  = 4,

   RETRO_SAVE_ENTRY_VERDICT_DUMMY       = INT_MAX
};

/** The core's answer to "does this entry belong to the loaded content". */
#define RETRO_SAVE_ENTRY_CURRENT_CONTENT ((uint64_t)1 << 0)

/** Copy- or move-protected on the emulated hardware. */
#define RETRO_SAVE_ENTRY_PROTECTED       ((uint64_t)1 << 1)

/** Inserted in a slot right now. */
#define RETRO_SAVE_ENTRY_MOUNTED         ((uint64_t)1 << 2)

/**
 * One entry of a container or folder. Every member but \c handle and
 * \c num_files may be \c NULL, 0 or -1 when unknown.
 * \c retro_save_entry_interface::entry_size is the stride; a later member is
 * read only if \c interface_version has it.
 */
struct retro_save_entry
{
   /** Bytes on the container. */
   uint64_t size;

   /** \c RETRO_SAVE_ENTRY_*. */
   uint64_t flags;

   /** Unix seconds; -1 when unknown. */
   int64_t mtime;

   /** Core-owned; valid until \c RETRO_SAVE_EVENT_ENTRIES_CHANGED. */
   const char *handle;

   const char *title;
   const char *detail;

   /** "<scheme>:<value>", as \c retro_save_item::game_key. */
   const char *game_id;

   /** The save format version the entry was written with. */
   const char *version;

   /** \c enum retro_save_entry_kind. */
   unsigned kind;

   /** \c enum retro_save_entry_verdict. */
   unsigned verdict;

   /** Files one export of this entry produces; at least 1. */
   unsigned num_files;
};

/** An entry's icon, as the core renders it. This struct never changes size;
 * a later version adds a new struct and callback instead. */
struct retro_save_icon
{
   /** XRGB8888, \c frames frames stacked vertically; core-owned until the
    * next \c get_icon or \c RETRO_SAVE_EVENT_ENTRIES_CHANGED. */
   const void *pixels;

   unsigned width;
   unsigned height;

   /** At least 1. */
   unsigned frames;

   /** Milliseconds per frame; 0 when not animated. */
   unsigned frame_ms;
};

/**
 * Lists the entries of \c item. Returns a \c retro_save_result; on
 * \c RETRO_SAVE_RESULT_DONE, \c entries and \c count describe a core-owned
 * array valid until \c RETRO_SAVE_EVENT_ENTRIES_CHANGED.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_entry_list_t)(unsigned item,
      const struct retro_save_entry **entries, unsigned *count);

/** Fills \c icon for \c handle. Returns \c false when there is none. */
typedef bool (RETRO_CALLCONV *retro_save_entry_get_icon_t)(unsigned item,
      const char *handle, struct retro_save_icon *icon);

/**
 * Starts exporting \c handle in the interchange \c format ("gci",
 * "vms+vmi", "psu", ...). Returns an operation handle, or \c NULL with
 * \c *result set to \c RETRO_SAVE_RESULT_REFUSED when the entry is in
 * use, \c _UNSUPPORTED when the format is, or \c _PROTECTED when the
 * entry may not be copied.
 */
typedef void *(RETRO_CALLCONV *retro_save_export_begin_t)(unsigned item,
      const char *handle, const char *format, unsigned *result);

/**
 * Selects file \c file of the export and writes its suggested name into
 * \c name. Returns \c false past the last file.
 */
typedef bool (RETRO_CALLCONV *retro_save_export_file_t)(void *op,
      unsigned file, char *name, size_t name_len);

/**
 * Produces at most \c max_bytes of the selected file into \c buf and
 * reports how many in \c written. Returns \c RETRO_SAVE_RESULT_PENDING
 * while the file has more, \c _DONE after its last byte, else an error.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_export_step_t)(void *op,
      void *buf, size_t max_bytes, size_t *written);

/**
 * Starts importing an entry in \c format. The core picks the final name,
 * using \c name_hint if it can. Returns an operation handle, or \c NULL
 * with \c *result set to \c RETRO_SAVE_RESULT_REFUSED when the container
 * is in use, \c _UNSUPPORTED when the format is, or \c _NO_SPACE.
 */
typedef void *(RETRO_CALLCONV *retro_save_import_begin_t)(unsigned item,
      const char *format, const char *name_hint, unsigned *result);

/**
 * Starts file \c file of the import, named \c name. Returns
 * \c RETRO_SAVE_RESULT_DONE or \c _PENDING once the file is started; its
 * bytes follow through \c import_step either way. Any other result ends
 * the import.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_import_file_t)(void *op,
      unsigned file, const char *name);

/**
 * Hands \c len bytes of the current file to the core; \c len 0 (\c buf
 * may be \c NULL) says the frontend has no more. As with \c export_step,
 * \c RETRO_SAVE_RESULT_PENDING means call again: the bytes were taken and
 * the file is not complete yet. \c _DONE means the core has the whole
 * file, at the latest in answer to \c len 0. Any other result ends the
 * import.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_import_step_t)(void *op,
      const void *buf, size_t len);

/**
 * Ends a transfer. With \c commit the import is applied as one unit and a
 * typed result says why it was not; without, nothing changes. The handle is
 * freed either way.
 */
typedef unsigned (RETRO_CALLCONV *retro_save_transfer_end_t)(void *op,
      bool commit);

/** Deletes \c handle. */
typedef unsigned (RETRO_CALLCONV *retro_save_entry_remove_t)(unsigned item,
      const char *handle);

/**
 * Entry access for containers (memory cards, backup RAM), folders of slots
 * and slot-mounted libraries. Export and import run in bounded steps so a
 * frontend can pace them.
 */
struct retro_save_entry_interface
{
   /** \c RETRO_SAVE_INTERFACE_VERSION: the version the core was built for. */
   unsigned interface_version;

   /** \c sizeof(struct retro_save_entry) in the core's build. */
   size_t entry_size;

   retro_save_entry_list_t     list;
   retro_save_entry_get_icon_t get_icon;     /* Optional - may be NULL */
   retro_save_export_begin_t   export_begin; /* Optional - may be NULL */
   retro_save_export_file_t    export_file;  /* Required with export_begin */
   retro_save_export_step_t    export_step;  /* Required with export_begin */
   retro_save_import_begin_t   import_begin; /* Optional - may be NULL */
   retro_save_import_file_t    import_file;  /* Required with import_begin */
   retro_save_import_step_t    import_step;  /* Required with import_begin */
   retro_save_transfer_end_t   transfer_end; /* Required with either begin */
   retro_save_entry_remove_t   remove;       /* Optional - may be NULL */
};

/** @} */

#ifdef __cplusplus
}
#endif

#endif
