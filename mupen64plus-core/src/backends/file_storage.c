/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *   Mupen64plus - file_storage.c                                          *
 *   Mupen64Plus homepage: https://mupen64plus.org/                        *
 *   Copyright (C) 2016 Bobby Smiles                                       *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.          *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "file_storage.h"

#include <stdlib.h>

#include "api/callbacks.h"
#include "api/m64p_types.h"
#include "backends/api/storage_backend.h"
#include "device/dd/dd_controller.h"
#include "main/util.h"

#include <libretro_private.h>
#include <save_items.h>

int open_file_storage(struct file_storage* fstorage, size_t size, const char* filename)
{
    /* ! Take ownership of filename ! */
    fstorage->filename = filename;
    fstorage->size = size;
    fstorage->first_access = 1;
    fstorage->save_slot = 0;

    /* allocate memory for holding data */
    fstorage->data = malloc(fstorage->size);
    if (fstorage->data == NULL) {
        return -1;
    }

    return read_from_file(fstorage->filename, fstorage->data, fstorage->size);
}

int open_rom_file_storage(struct file_storage* fstorage, const char* filename)
{
    fstorage->data = NULL;
    fstorage->size = 0;
    fstorage->filename = NULL;
    fstorage->first_access = 1;
    fstorage->save_slot = 0;

    file_status_t err = load_file(filename, (void**)&fstorage->data, &fstorage->size);

    if (err == file_ok) {
        /* ! take ownsership of filename ! */
        fstorage->filename = filename;
    }

    return err;
}

void close_file_storage(struct file_storage* fstorage)
{
    if(fstorage->data)
    {
        free((void*)fstorage->data);
        fstorage->data = NULL;
    }

    if(fstorage->filename)
    {
        free((void*)fstorage->filename);
        fstorage->filename = NULL;
    }
}


static uint8_t* file_storage_data(const void* storage)
{
    struct file_storage* fstorage = (struct file_storage*)storage;
    return fstorage->data;
}

static size_t file_storage_size(const void* storage)
{
    struct file_storage* fstorage = (struct file_storage*)storage;
    return fstorage->size;
}

static void file_storage_save(void* storage, size_t start, size_t size)
{
    struct file_storage* fstorage = (struct file_storage*)storage;

    file_status_t err;

    if (fstorage->save_slot)
        n64_save_begin_file_write(fstorage->save_slot);

    /* A failed write leaves ranges outside the next chunk unsaved. */
    if (fstorage->first_access)
        err = write_to_file(fstorage->filename, fstorage->data, fstorage->size);
    else
        err = write_chunk_to_file(fstorage->filename, fstorage->data + start, size, start);
    fstorage->first_access = err != file_ok;
    if (fstorage->save_slot)
        n64_save_end_file_write(fstorage->save_slot);

#ifdef PARALLEL_N64_SAVE_TEST
    if (fstorage->save_slot && log_cb)
        log_cb(RETRO_LOG_INFO, "[save trial] file write %s: %s\n",
            err == file_ok ? "completed" : "failed", fstorage->filename);
#endif

    switch(err)
    {
    case file_open_error:
        log_cb(RETRO_LOG_WARN, "Couldn't open storage file '%s' for writing\n", fstorage->filename);
        break;
    case file_write_error:
        log_cb(RETRO_LOG_WARN, "Failed to write storage file '%s'\n", fstorage->filename);
        break;
    default:
        break;
    }
}

static void file_storage_parent_save(void* storage, size_t start, size_t size)
{
    struct file_storage* fstorage = (struct file_storage*)((struct file_storage*)storage)->filename;
    file_storage_save(fstorage, start, size);
}

static void dummy_save(void* storage, size_t start, size_t size)
{
    /* do nothing */
}


const struct storage_backend_interface g_ifile_storage =
{
    file_storage_data,
    file_storage_size,
    file_storage_save
};


const struct storage_backend_interface g_ifile_storage_ro =
{
    file_storage_data,
    file_storage_size,
    dummy_save
};

static void save_ram_changed(void* storage, size_t start, size_t size)
{
    (void)storage;
    (void)start;
    (void)size;
    n64_save_note_write(N64_SAVE_SRM);
}

const struct storage_backend_interface g_ifile_storage_save_ram =
{
    file_storage_data,
    file_storage_size,
    save_ram_changed
};

const struct storage_backend_interface g_isubfile_storage =
{
    file_storage_data,
    file_storage_size,
    file_storage_parent_save
};
