#pragma once
#include "storage.h"

typedef struct {
    const char *filename;
} SdFileCtx;

StorageIo sd_io_make(SdFileCtx *ctx, const char *filename);
