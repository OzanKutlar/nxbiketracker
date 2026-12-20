#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "activity.h"
#include "workout.h"

#define STORAGE_SETTINGS_BUF_SIZE 512
#define STORAGE_EVENTS_BUF_SIZE 4608
#define STORAGE_HISTORY_BUF_SIZE 6144
#define STORAGE_ACTIVITY_BUF_SIZE 6144

typedef bool (*StorageReadFn)(void *ctx, uint8_t *buf, size_t cap, size_t *out_size);
typedef bool (*StorageWriteFn)(void *ctx, const uint8_t *buf, size_t size);

typedef struct {
    StorageReadFn read;
    StorageWriteFn write;
    void *ctx;
} StorageIo;

bool storage_settings_serialize(const WorkoutSettings *s, uint8_t *out, size_t cap, size_t *out_size);
bool storage_settings_deserialize(WorkoutSettings *s, const uint8_t *buf, size_t size);
bool storage_settings_load(WorkoutSettings *s, const StorageIo *io);
bool storage_settings_save(const WorkoutSettings *s, const StorageIo *io);

size_t storage_event_sanitize(const uint8_t *src, size_t len, char *dst, size_t cap);
bool storage_events_serialize(const EventList *list, uint8_t *out, size_t cap, size_t *out_size);
bool storage_events_deserialize(EventList *list, const uint8_t *buf, size_t size);
bool storage_events_load(EventList *list, const StorageIo *io);
bool storage_events_save(const EventList *list, const StorageIo *io);

bool storage_history_serialize(const RideHistory *h, uint8_t *out, size_t cap, size_t *out_size);
bool storage_history_deserialize(RideHistory *h, const uint8_t *buf, size_t size);
bool storage_history_load(RideHistory *h, const StorageIo *io);
bool storage_history_save(const RideHistory *h, const StorageIo *io);

bool storage_activity_serialize(const ActivityLog *log, uint8_t *out, size_t cap, size_t *out_size);
bool storage_activity_deserialize(ActivityLog *log, const uint8_t *buf, size_t size);
bool storage_activity_load(ActivityLog *log, const StorageIo *io);
bool storage_activity_save(const ActivityLog *log, const StorageIo *io);
