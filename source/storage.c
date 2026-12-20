#include "storage.h"
#include <stdio.h>
#include <string.h>

static bool key_equals(const char *key, size_t len, const char *name) {
    size_t nlen = strlen(name);
    return len == nlen && memcmp(key, name, nlen) == 0;
}

static bool parse_bool(const char *val, size_t len, bool *out) {
    if (len == 1 && val[0] == '0') {
        *out = false;
        return true;
    }
    if (len == 1 && val[0] == '1') {
        *out = true;
        return true;
    }
    return false;
}

static bool parse_u64(const char *val, size_t len, size_t max_digits, uint64_t *out) {
    if (len == 0 || len > max_digits || (len > 1 && val[0] == '0')) return false;
    uint64_t acc = 0;
    for (size_t i = 0; i < len; i++) {
        if (val[i] < '0' || val[i] > '9') return false;
        acc = acc * 10ULL + (uint64_t)(val[i] - '0');
    }
    *out = acc;
    return true;
}

bool storage_settings_serialize(const WorkoutSettings *s, uint8_t *out, size_t cap, size_t *out_size) {
    if (!s || !out || !out_size || cap == 0) return false;
    WorkoutSettings cfg = *s;
    workout_settings_clamp(&cfg);
    int n = snprintf((char *)out, cap,
                     "version=1\n"
                     "mode=%u\n"
                     "main_min=%u\n"
                     "slow_half_min=%u\n"
                     "fast_half_min=%u\n"
                     "warmup_half_min=%u\n"
                     "cooldown_half_min=%u\n"
                     "events_enabled=%u\n"
                     "event_freq=%u\n"
                     "sound_enabled=%u\n"
                     "sound_volume=%u\n"
                     "heartbeat=%u\nformula=%u\nage=%u\nweight_kg=%u\n",
                     (unsigned)cfg.mode,
                     (unsigned)cfg.main_min,
                     (unsigned)cfg.slow_half_min,
                     (unsigned)cfg.fast_half_min,
                     (unsigned)cfg.warmup_half_min,
                     (unsigned)cfg.cooldown_half_min,
                     cfg.events_enabled ? 1u : 0u,
                     (unsigned)cfg.event_freq,
                     cfg.sound_enabled ? 1u : 0u,
                     (unsigned)cfg.sound_volume,
                     cfg.profile.enabled ? 1u : 0u, (unsigned)cfg.profile.formula,
                     (unsigned)cfg.profile.age, (unsigned)cfg.profile.kg);
    if (n <= 0 || (size_t)n >= cap) return false;
    *out_size = (size_t)n;
    return true;
}

static bool parse_settings_line(const char *line, size_t len, WorkoutSettings *parsed, bool *saw_version) {
    if (len > 0 && line[len - 1] == '\r') len--;
    if (len == 0) return true;
    const char *eq = memchr(line, '=', len);
    if (!eq || eq == line) return false;
    size_t klen = (size_t)(eq - line);
    const char *val = eq + 1;
    size_t vlen = len - klen - 1;
    uint64_t num = 0;

    if (key_equals(line, klen, "version")) {
        if (vlen != 1 || val[0] != '1') return false;
        *saw_version = true;
        return true;
    }
    if (key_equals(line, klen, "mode")) {
        if (!parse_u64(val, vlen, 1, &num) || num > 1ULL) return false;
        parsed->mode = (WorkoutMode)num;
        return true;
    }
    if (key_equals(line, klen, "main_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 360ULL) return false;
        parsed->main_min = (uint16_t)num;
        return true;
    }
    if (key_equals(line, klen, "slow_half_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 120ULL) return false;
        parsed->slow_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(line, klen, "fast_half_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 120ULL) return false;
        parsed->fast_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(line, klen, "warmup_half_min")) {
        if (!parse_u64(val, vlen, 2, &num) || num > 60ULL) return false;
        parsed->warmup_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(line, klen, "cooldown_half_min")) {
        if (!parse_u64(val, vlen, 2, &num) || num > 60ULL) return false;
        parsed->cooldown_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(line, klen, "events_enabled")) return parse_bool(val, vlen, &parsed->events_enabled);
    if (key_equals(line, klen, "event_freq")) {
        if (!parse_u64(val, vlen, 1, &num) || num >= EVENT_FREQ_COUNT) return false;
        parsed->event_freq = (uint8_t)num;
        return true;
    }
    if (key_equals(line, klen, "sound_enabled")) return parse_bool(val, vlen, &parsed->sound_enabled);
    if (key_equals(line, klen, "sound_volume")) {
        if (!parse_u64(val, vlen, 1, &num) || num < SOUND_VOL_LOW || num > SOUND_VOL_HIGH) return false;
        parsed->sound_volume = (uint8_t)num;
        return true;
    }
    PulseProfile *p = &parsed->profile;
    if (key_equals(line, klen, "heartbeat")) return parse_bool(val, vlen, &p->enabled);
    if (key_equals(line, klen, "formula")) {
        if (!parse_u64(val, vlen, 1, &num) || num > FORMULA_MALE) return false;
        p->formula = (CalorieFormula)num;
    } else if (key_equals(line, klen, "age")) {
        if (!parse_u64(val, vlen, 3, &num) || (num && (num < PROFILE_MIN_AGE || num > PROFILE_MAX_AGE))) return false;
        p->age = (uint16_t)num;
    } else if (key_equals(line, klen, "weight_kg")) {
        if (!parse_u64(val, vlen, 3, &num) || (num && (num < PROFILE_MIN_KG || num > PROFILE_MAX_KG))) return false;
        p->kg = (uint16_t)num;
    }
    return true;
}

bool storage_settings_deserialize(WorkoutSettings *s, const uint8_t *buf, size_t size) {
    if (!s || !buf || size == 0 || size > STORAGE_SETTINGS_BUF_SIZE) return false;
    WorkoutSettings parsed;
    workout_settings_defaults(&parsed);
    bool saw_version = false;
    size_t pos = 0;
    for (size_t guard = 0; pos < size && guard < STORAGE_SETTINGS_BUF_SIZE; guard++) {
        size_t start = pos;
        while (pos < size && buf[pos] != '\n') {
            if (buf[pos] == 0) return false;
            pos++;
        }
        if (!parse_settings_line((const char *)(buf + start), pos - start, &parsed, &saw_version)) {
            return false;
        }
        if (pos < size && buf[pos] == '\n') pos++;
    }
    if (!saw_version) return false;
    workout_settings_clamp(&parsed);
    *s = parsed;
    return true;
}

bool storage_settings_load(WorkoutSettings *s, const StorageIo *io) {
    if (!s) return false;
    workout_settings_defaults(s);
    if (!io || !io->read) return false;
    uint8_t buf[STORAGE_SETTINGS_BUF_SIZE];
    size_t sz = 0;
    return io->read(io->ctx, buf, sizeof(buf), &sz) && storage_settings_deserialize(s, buf, sz);
}

bool storage_settings_save(const WorkoutSettings *s, const StorageIo *io) {
    if (!s || !io || !io->write) return false;
    uint8_t buf[STORAGE_SETTINGS_BUF_SIZE];
    size_t sz = 0;
    return storage_settings_serialize(s, buf, sizeof(buf), &sz) && io->write(io->ctx, buf, sz);
}

// Normalizes UTF-8 dashes, bullets, and quotes into crisp ASCII for the 8x8 font.
static size_t sanitize_event_line(const uint8_t *src, size_t len, char *dst, size_t cap) {
    if (!src || !dst || cap == 0) return 0;
    size_t out = 0;
    for (size_t i = 0; i < len && out + 1 < cap; i++) {
        uint8_t b = src[i];
        if (b == 0xE2 && i + 2 < len && src[i + 1] == 0x80) {
            uint8_t b2 = src[i + 2];
            if (b2 == 0x93 || b2 == 0x94) { dst[out++] = '-'; i += 2; continue; }
            if (b2 == 0xA2) { dst[out++] = '*'; i += 2; continue; }
            if (b2 == 0x98 || b2 == 0x99) { dst[out++] = '\''; i += 2; continue; }
            if (b2 == 0x9C || b2 == 0x9D) { dst[out++] = '"'; i += 2; continue; }
        }
        if (b >= 32 && b <= 126) {
            dst[out++] = (char)b;
        } else if (b == '\t') {
            dst[out++] = ' ';
        }
    }
    while (out > 0 && dst[out - 1] == ' ') out--;
    size_t lead = 0;
    while (lead < out && dst[lead] == ' ') lead++;
    if (lead > 0) {
        memmove(dst, dst + lead, out - lead);
        out -= lead;
    }
    dst[out] = '\0';
    return out;
}

bool storage_events_serialize(const EventList *list, uint8_t *out, size_t cap, size_t *out_size) {
    if (!list || !out || !out_size || cap == 0) return false;
    size_t pos = 0;
    uint16_t count = list->count > WORKOUT_MAX_EVENTS ? WORKOUT_MAX_EVENTS : list->count;
    for (uint16_t i = 0; i < count; i++) {
        int n = snprintf((char *)out + pos, cap - pos, "%s\n", list->items[i]);
        if (n <= 0 || pos + (size_t)n >= cap) return false;
        pos += (size_t)n;
    }
    *out_size = pos;
    return true;
}

bool storage_events_deserialize(EventList *list, const uint8_t *buf, size_t size) {
    if (!list || !buf || size == 0 || size > STORAGE_EVENTS_BUF_SIZE) return false;
    EventList parsed;
    memset(&parsed, 0, sizeof(parsed));
    size_t pos = 0;
    for (size_t guard = 0; pos < size && guard < STORAGE_EVENTS_BUF_SIZE; guard++) {
        size_t start = pos;
        while (pos < size && buf[pos] != '\n') {
            if (buf[pos] == 0) return false;
            pos++;
        }
        size_t line_len = pos - start;
        if (line_len > 0 && buf[start + line_len - 1] == '\r') line_len--;
        if (parsed.count < WORKOUT_MAX_EVENTS && line_len > 0) {
            char clean[WORKOUT_EVENT_TEXT_MAX];
            if (sanitize_event_line(buf + start, line_len, clean, sizeof(clean)) > 0) {
                snprintf(parsed.items[parsed.count], sizeof(parsed.items[0]), "%s", clean);
                parsed.count++;
            }
        }
        if (pos < size && buf[pos] == '\n') pos++;
    }
    if (parsed.count == 0u) return false;
    *list = parsed;
    return true;
}

bool storage_events_load(EventList *list, const StorageIo *io) {
    if (!list) return false;
    workout_events_defaults(list);
    if (!io || !io->read) return false;
    uint8_t buf[STORAGE_EVENTS_BUF_SIZE];
    size_t sz = 0;
    return io->read(io->ctx, buf, sizeof(buf), &sz) && storage_events_deserialize(list, buf, sz);
}

bool storage_events_save(const EventList *list, const StorageIo *io) {
    if (!list || !io || !io->write) return false;
    uint8_t buf[STORAGE_EVENTS_BUF_SIZE];
    size_t sz = 0;
    return storage_events_serialize(list, buf, sizeof(buf), &sz) && io->write(io->ctx, buf, sz);
}

bool storage_history_serialize(const RideHistory *h, uint8_t *out, size_t cap, size_t *out_size) {
    if (!h || !out || !out_size || cap == 0) return false;
    int hdr = snprintf((char *)out, cap, "version=2\n");
    if (hdr <= 0 || (size_t)hdr >= cap) return false;
    size_t pos = (size_t)hdr;
    uint16_t count = h->count > WORKOUT_MAX_HISTORY ? WORKOUT_MAX_HISTORY : h->count;
    for (uint16_t i = 0; i < count; i++) {
        const RideHistoryItem *it = &h->items[i];
        int n = snprintf((char *)out + pos, cap - pos, "%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                         (unsigned long long)it->timestamp_sec,
                         (unsigned)(it->mode == WORKOUT_MODE_INTERVALS ? 1u : 0u),
                         (unsigned)it->active_sec,
                         it->completed_naturally ? 1u : 0u,
                         (unsigned)it->quests_completed,
                         (unsigned)it->pulse.kcal_tenths, (unsigned)it->pulse.covered_sec,
                         (unsigned)it->pulse.mean_bpm, (unsigned)it->pulse.peak_bpm,
                         (unsigned)it->pulse.readings);
        if (n <= 0 || pos + (size_t)n >= cap) return false;
        pos += (size_t)n;
    }
    *out_size = pos;
    return true;
}

static bool parse_history_csv_line(const char *line, size_t len, bool extended, RideHistoryItem *out) {
    uint64_t fields[10] = {0};
    size_t field = 0;
    size_t start = 0;
    for (size_t i = 0; i <= len; i++) {
        if (i == len || line[i] == ',') {
            if (field >= 10u) return false;
            size_t flen = i - start;
            if (!parse_u64(line + start, flen, field == 0 ? 19u : 10u, &fields[field])) return false;
            field++;
            start = i + 1;
        }
    }
    if (field != (extended ? 10u : 5u) || fields[1] > 1ULL || fields[3] > 1ULL) return false;
    if (fields[5] > UINT32_MAX || fields[6] > fields[2] || fields[6] > UINT32_MAX ||
        fields[7] > fields[8] || fields[8] > PULSE_MAX_BPM || fields[9] > UINT16_MAX ||
        (fields[9] && fields[7] < PULSE_MIN_BPM) ||
        (!fields[9] && (fields[5] || fields[6] || fields[7] || fields[8]))) return false;
    out->pulse = (PulseSummary){
        .kcal_tenths = (uint32_t)fields[5], .covered_sec = (uint32_t)fields[6],
        .mean_bpm = (uint16_t)fields[7], .peak_bpm = (uint16_t)fields[8], .readings = (uint16_t)fields[9],
    };
    out->timestamp_sec = fields[0];
    out->mode = (WorkoutMode)fields[1];
    out->active_sec = fields[2] > UINT32_MAX ? UINT32_MAX : (uint32_t)fields[2];
    out->completed_naturally = (fields[3] == 1ULL);
    out->quests_completed = fields[4] > UINT16_MAX ? UINT16_MAX : (uint16_t)fields[4];
    return true;
}

bool storage_history_deserialize(RideHistory *h, const uint8_t *buf, size_t size) {
    if (!h || !buf || size == 0 || size > STORAGE_HISTORY_BUF_SIZE) return false;
    RideHistory parsed;
    bool extended = false;
    memset(&parsed, 0, sizeof(parsed));
    bool saw_version = false;
    size_t pos = 0;
    for (size_t guard = 0; pos < size && guard < STORAGE_HISTORY_BUF_SIZE; guard++) {
        size_t start = pos;
        while (pos < size && buf[pos] != '\n') {
            if (buf[pos] == 0) return false;
            pos++;
        }
        size_t len = pos - start;
        if (len > 0 && buf[start + len - 1] == '\r') len--;
        if (len > 0) {
            const char *line = (const char *)(buf + start);
            if (!saw_version) {
                if (len != 9 || memcmp(line, "version=", 8) != 0 || (line[8] != '1' && line[8] != '2')) return false;
                extended = line[8] == '2';
                saw_version = true;
            } else if (parsed.count < WORKOUT_MAX_HISTORY) {
                RideHistoryItem item;
                if (parse_history_csv_line(line, len, extended, &item)) {
                    parsed.items[parsed.count++] = item;
                }
            }
        }
        if (pos < size && buf[pos] == '\n') pos++;
    }
    if (!saw_version) return false;
    *h = parsed;
    return true;
}

bool storage_history_load(RideHistory *h, const StorageIo *io) {
    if (!h) return false;
    memset(h, 0, sizeof(*h));
    if (!io || !io->read) return false;
    uint8_t buf[STORAGE_HISTORY_BUF_SIZE];
    size_t sz = 0;
    return io->read(io->ctx, buf, sizeof(buf), &sz) && storage_history_deserialize(h, buf, sz);
}

bool storage_history_save(const RideHistory *h, const StorageIo *io) {
    if (!h || !io || !io->write) return false;
    uint8_t buf[STORAGE_HISTORY_BUF_SIZE];
    size_t sz = 0;
    return storage_history_serialize(h, buf, sizeof(buf), &sz) && io->write(io->ctx, buf, sz);
}
