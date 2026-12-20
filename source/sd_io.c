#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "sd_io.h"
#include <stdio.h>
#include <sys/stat.h>

#ifndef NXBIKETRACKER_DATA_DIR
#define NXBIKETRACKER_DATA_DIR "sdmc:/switch/nxbiketracker"
#endif

static void ensure_data_dir(void) {
#ifdef __SWITCH__
    mkdir("sdmc:/switch", 0777);
#endif
    mkdir(NXBIKETRACKER_DATA_DIR, 0777);
}

static bool make_data_path(char *out, size_t cap, const char *name, const char *suffix) {
    int n = snprintf(out, cap, "%s/%s%s", NXBIKETRACKER_DATA_DIR, name, suffix ? suffix : "");
    return n > 0 && (size_t)n < cap;
}

static bool sd_read_exact(const char *path, uint8_t *buf, size_t cap, size_t *out_size) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    *out_size = fread(buf, 1, cap, f);
    int extra = fgetc(f);
    fclose(f);
    return extra == EOF;
}

static bool sd_read_cb(void *ctx, uint8_t *buf, size_t cap, size_t *out_size) {
    const SdFileCtx *fc = (const SdFileCtx *)ctx;
    char path[256], bak[272];
    if (!fc || !make_data_path(path, sizeof(path), fc->filename, "")) return false;
    if (sd_read_exact(path, buf, cap, out_size)) return true;
    if (!make_data_path(bak, sizeof(bak), fc->filename, ".bak")) return false;
    return sd_read_exact(bak, buf, cap, out_size);
}

static bool sd_write_cb(void *ctx, const uint8_t *buf, size_t size) {
    const SdFileCtx *fc = (const SdFileCtx *)ctx;
    char path[256], tmp[272], bak[272];
    if (!fc || !make_data_path(path, sizeof(path), fc->filename, "") ||
            !make_data_path(tmp, sizeof(tmp), fc->filename, ".tmp") ||
            !make_data_path(bak, sizeof(bak), fc->filename, ".bak")) {
        return false;
    }
    ensure_data_dir();
    FILE *f = fopen(tmp, "wb");
    if (!f) return false;
    size_t written = fwrite(buf, 1, size, f);
    int flush_rc = fflush(f);
    int close_rc = fclose(f);
    if (written != size || flush_rc != 0 || close_rc != 0) {
        remove(tmp);
        return false;
    }
    remove(bak);
    bool has_bak = (rename(path, bak) == 0);
    if (rename(tmp, path) != 0) {
        remove(tmp);
        if (has_bak) (void)rename(bak, path);
        return false;
    }
    return true;
}

StorageIo sd_io_make(SdFileCtx *ctx, const char *filename) {
    if (ctx) ctx->filename = filename;
    return (StorageIo){
        .read = sd_read_cb,
        .write = sd_write_cb,
        .ctx = ctx,
    };
}
