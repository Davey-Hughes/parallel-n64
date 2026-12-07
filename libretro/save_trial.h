#ifndef PARALLEL_N64_SAVE_TRIAL_H
#define PARALLEL_N64_SAVE_TRIAL_H

static bool save_trial_enabled;
static unsigned save_trial_vi;

static void save_trial_reset(void)
{
    struct retro_variable opt;

    opt.key = "parallel-n64-save-test";
    opt.value = NULL;
    save_trial_enabled = environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &opt)
        && opt.value && strcmp(opt.value, "enabled") == 0;
    save_trial_vi = 0;
}

static void save_trial_step(void)
{
    static const uint8_t pattern[] = { 'N', '6', '4', '-', 'S', 'A', 'V', 'E' };
    uint8_t status = 0xff;
    unsigned port;

    if (!save_trial_enabled || ++save_trial_vi < 3 || save_trial_vi > 6)
        return;
    eeprom_write_block(&g_dev.cart.eeprom, 8 + save_trial_vi - 3, pattern, &status);
    if (status == 0)
        log_cb(RETRO_LOG_INFO, "[save trial] EEPROM write at VI %u\n", save_trial_vi);
    if (save_trial_vi != 6)
        return;
    for (port = 0; port < GAME_CONTROLLERS_COUNT; port++) {
        struct gb_cart* cart = &g_dev.gb_carts[port];
        const struct storage_backend_interface* backend = cart->iram_storage;
        if (cart->ram_storage && backend && backend->size(cart->ram_storage) >= 16 + sizeof(pattern)) {
            memcpy(backend->data(cart->ram_storage) + 16, pattern, sizeof(pattern));
            backend->save(cart->ram_storage, 16, sizeof(pattern));
            log_cb(RETRO_LOG_INFO, "[save trial] Transfer Pak write on port %u\n", port + 1);
        }
    }
    if (g_dev.dd.disk && g_dev.dd.idisk) {
        const struct storage_backend_interface* backend = g_dev.dd.idisk;
        size_t size = backend->size(g_dev.dd.disk);
        if (size >= sizeof(pattern)) {
            size_t offset = size - sizeof(pattern);
            memcpy(backend->data(g_dev.dd.disk) + offset, pattern, sizeof(pattern));
            backend->save(g_dev.dd.disk, offset, sizeof(pattern));
            log_cb(RETRO_LOG_INFO, "[save trial] 64DD write\n");
        }
    }
}

#endif
