#include "storage.h"
#include <stdio.h>
#include <string.h>

static bool key_equals(const char *key, size_t len, const char *name) {
    size_t nlen = strlen(name);
    return len == nlen && memcmp(key, name, nlen) == 0;
}

static bool is_space_byte(char c) { return c == ' ' || c == '\t'; }

static void trim_span(const char **ptr, size_t *len) {
    while (*len > 0 && is_space_byte((*ptr)[0])) {
        (*ptr)++;
        (*len)--;
    }
    while (*len > 0 && is_space_byte((*ptr)[*len - 1])) (*len)--;
}

static size_t skip_utf8_bom(const uint8_t *buf, size_t size) {
    if (size >= 3 && buf[0] == 0xEF && buf[1] == 0xBB && buf[2] == 0xBF) return 3;
    return 0;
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
                     "zone2_main_min=%u\n"
                     "intervals_main_min=%u\n"
                     "slow_half_min=%u\n"
                     "fast_half_min=%u\n"
                     "warmup_half_min=%u\n"
                     "cooldown_half_min=%u\n"
                     "events_enabled=%u\n"
                     "event_freq=%u\n"
                     "sound_enabled=%u\n"
                     "sound_volume=%u\n"
                     "haptics_enabled=%u\n"
                     "heartbeat=%u\nformula=%u\nage=%u\nweight_kg=%u\ndefault_bpm=%u\n"
                     "daily_time_goal_min=%u\ndaily_kcal_goal=%u\n",
                     (unsigned)cfg.mode,
                     (unsigned)cfg.main_min,
                     (unsigned)cfg.zone2_main_min,
                     (unsigned)cfg.intervals_main_min,
                     (unsigned)cfg.slow_half_min,
                     (unsigned)cfg.fast_half_min,
                     (unsigned)cfg.warmup_half_min,
                     (unsigned)cfg.cooldown_half_min,
                     cfg.events_enabled ? 1u : 0u,
                     (unsigned)cfg.event_freq,
                     cfg.sound_enabled ? 1u : 0u,
                     (unsigned)cfg.sound_volume,
                     cfg.haptics_enabled ? 1u : 0u,
                     cfg.profile.enabled ? 1u : 0u, (unsigned)cfg.profile.formula,
                     (unsigned)cfg.profile.age, (unsigned)cfg.profile.kg,
                     (unsigned)cfg.profile.default_bpm,
                     (unsigned)cfg.daily_time_goal_min, (unsigned)cfg.daily_kcal_goal);
    if (n <= 0 || (size_t)n >= cap) return false;
    *out_size = (size_t)n;
    return true;
}

static bool parse_settings_line(const char *line, size_t len, WorkoutSettings *parsed, bool *saw_version) {
    if (len > 0 && line[len - 1] == '\r') len--;
    trim_span(&line, &len);
    if (len == 0 || line[0] == '#' || line[0] == ';') return true;
    const char *eq = memchr(line, '=', len);
    if (!eq || eq == line) return false;
    const char *key = line;
    size_t klen = (size_t)(eq - line);
    const char *val = eq + 1;
    size_t vlen = len - klen - 1;
    trim_span(&key, &klen);
    trim_span(&val, &vlen);
    if (klen == 0) return false;
    uint64_t num = 0;

    if (key_equals(key, klen, "version")) {
        if (vlen != 1 || val[0] != '1') return false;
        *saw_version = true;
        return true;
    }
    if (key_equals(key, klen, "mode")) {
        if (!parse_u64(val, vlen, 1, &num) || num > 1ULL) return false;
        parsed->mode = (WorkoutMode)num;
        return true;
    }
    if (key_equals(key, klen, "main_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 360ULL) return false;
        parsed->main_min = (uint16_t)num;
        return true;
    }
    if (key_equals(key, klen, "zone2_main_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 360ULL) return false;
        parsed->zone2_main_min = (uint16_t)num;
        return true;
    }
    if (key_equals(key, klen, "intervals_main_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 360ULL) return false;
        parsed->intervals_main_min = (uint16_t)num;
        return true;
    }
    if (key_equals(key, klen, "slow_half_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 120ULL) return false;
        parsed->slow_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(key, klen, "fast_half_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < 1ULL || num > 120ULL) return false;
        parsed->fast_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(key, klen, "warmup_half_min")) {
        if (!parse_u64(val, vlen, 2, &num) || num > 60ULL) return false;
        parsed->warmup_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(key, klen, "cooldown_half_min")) {
        if (!parse_u64(val, vlen, 2, &num) || num > 60ULL) return false;
        parsed->cooldown_half_min = (uint16_t)num;
        return true;
    }
    if (key_equals(key, klen, "events_enabled")) return parse_bool(val, vlen, &parsed->events_enabled);
    if (key_equals(key, klen, "event_freq")) {
        if (!parse_u64(val, vlen, 1, &num) || num >= EVENT_FREQ_COUNT) return false;
        parsed->event_freq = (uint8_t)num;
        return true;
    }
    if (key_equals(key, klen, "sound_enabled")) return parse_bool(val, vlen, &parsed->sound_enabled);
    if (key_equals(key, klen, "sound_volume")) {
        if (!parse_u64(val, vlen, 1, &num) || num < SOUND_VOL_LOW || num > SOUND_VOL_HIGH) return false;
        parsed->sound_volume = (uint8_t)num;
        return true;
    }
    if (key_equals(key, klen, "haptics_enabled")) return parse_bool(val, vlen, &parsed->haptics_enabled);
    PulseProfile *p = &parsed->profile;
    if (key_equals(key, klen, "heartbeat")) return parse_bool(val, vlen, &p->enabled);
    if (key_equals(key, klen, "formula")) {
        if (!parse_u64(val, vlen, 1, &num) || num > FORMULA_MALE) return false;
        p->formula = (CalorieFormula)num;
    } else if (key_equals(key, klen, "age")) {
        if (!parse_u64(val, vlen, 3, &num) || (num && (num < PROFILE_MIN_AGE || num > PROFILE_MAX_AGE))) return false;
        p->age = (uint16_t)num;
    } else if (key_equals(key, klen, "weight_kg")) {
        if (!parse_u64(val, vlen, 3, &num) || (num && (num < PROFILE_MIN_KG || num > PROFILE_MAX_KG))) return false;
        p->kg = (uint16_t)num;
    } else if (key_equals(key, klen, "default_bpm")) {
        if (!parse_u64(val, vlen, 3, &num) || (num && (num < PULSE_MIN_BPM || num > PULSE_MAX_BPM))) return false;
        p->default_bpm = (uint16_t)num;
    } else if (key_equals(key, klen, "daily_time_goal_min")) {
        if (!parse_u64(val, vlen, 3, &num) || num < ACTIVITY_MIN_TIME_GOAL_MIN || num > ACTIVITY_MAX_TIME_GOAL_MIN) return false;
        parsed->daily_time_goal_min = (uint16_t)num;
    } else if (key_equals(key, klen, "daily_kcal_goal")) {
        if (!parse_u64(val, vlen, 4, &num) || num < ACTIVITY_MIN_KCAL_GOAL || num > ACTIVITY_MAX_KCAL_GOAL) return false;
        parsed->daily_kcal_goal = (uint16_t)num;
    }
    return true;
}

bool storage_settings_deserialize(WorkoutSettings *s, const uint8_t *buf, size_t size) {
    if (!s || !buf || size == 0 || size > STORAGE_SETTINGS_BUF_SIZE) return false;
    WorkoutSettings parsed;
    workout_settings_defaults(&parsed);
    parsed.zone2_main_min = 0;
    parsed.intervals_main_min = 0;
    bool saw_version = false;
    size_t pos = skip_utf8_bom(buf, size);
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

static char transliterate_latin1(uint8_t b2) {
    if (b2 >= 0x80 && b2 <= 0x85) return 'A';
    if (b2 == 0x87) return 'C';
    if (b2 >= 0x88 && b2 <= 0x8B) return 'E';
    if (b2 >= 0x8C && b2 <= 0x8F) return 'I';
    if (b2 == 0x91) return 'N';
    if ((b2 >= 0x92 && b2 <= 0x96) || b2 == 0x98) return 'O';
    if (b2 == 0x97) return 'x';
    if (b2 >= 0x99 && b2 <= 0x9C) return 'U';
    if (b2 == 0x9D) return 'Y';
    if (b2 == 0x9F) return 's';
    if (b2 >= 0xA0 && b2 <= 0xA5) return 'a';
    if (b2 == 0xA7) return 'c';
    if (b2 >= 0xA8 && b2 <= 0xAB) return 'e';
    if (b2 >= 0xAC && b2 <= 0xAF) return 'i';
    if (b2 == 0xB1) return 'n';
    if ((b2 >= 0xB2 && b2 <= 0xB6) || b2 == 0xB8) return 'o';
    if (b2 >= 0xB9 && b2 <= 0xBC) return 'u';
    if (b2 == 0xBD || b2 == 0xBF) return 'y';
    return 0;
}

// Normalizes UTF-8 punctuation and Latin-1 / Turkish characters into clean ASCII.
size_t storage_event_sanitize(const uint8_t *src, size_t len, char *dst, size_t cap) {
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
            i += 2;
            continue;
        }
        if (b == 0xC2 && i + 1 < len) {
            uint8_t b2 = src[i + 1];
            if (b2 == 0xA0) dst[out++] = ' ';
            else if (b2 == 0xB7) dst[out++] = '*';
            i++;
            continue;
        }
        if (b == 0xC3 && i + 1 < len) {
            char mapped = transliterate_latin1(src[i + 1]);
            if (mapped) dst[out++] = mapped;
            i++;
            continue;
        }
        if (b == 0xC4 && i + 1 < len) {
            uint8_t b2 = src[i + 1];
            if (b2 == 0x9E) dst[out++] = 'G';
            else if (b2 == 0x9F) dst[out++] = 'g';
            else if (b2 == 0xB0) dst[out++] = 'I';
            else if (b2 == 0xB1) dst[out++] = 'i';
            i++;
            continue;
        }
        if (b == 0xC5 && i + 1 < len) {
            uint8_t b2 = src[i + 1];
            if (b2 == 0x9E) dst[out++] = 'S';
            else if (b2 == 0x9F) dst[out++] = 's';
            i++;
            continue;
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
    size_t pos = skip_utf8_bom(buf, size);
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
            if (storage_event_sanitize(buf + start, line_len, clean, sizeof(clean)) > 0 && clean[0] != '#') {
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
    if (h->lifetime.total_rides > 0u) {
        int meta = snprintf((char *)out + pos, cap - pos, "# lifetime=%u,%llu,%u,%u\n",
                            (unsigned)h->lifetime.total_rides,
                            (unsigned long long)h->lifetime.total_active_sec,
                            (unsigned)h->lifetime.total_quests,
                            (unsigned)h->lifetime.total_kcal_tenths);
        if (meta <= 0 || pos + (size_t)meta >= cap) return false;
        pos += (size_t)meta;
    }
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

static bool parse_lifetime_line(const char *line, size_t len, LifetimeStats *out) {
    static const char PREFIX[] = "# lifetime=";
    const size_t plen = sizeof(PREFIX) - 1;
    if (len <= plen || memcmp(line, PREFIX, plen) != 0) return false;
    uint64_t fields[4] = {0};
    size_t field = 0, start = plen;
    for (size_t i = plen; i <= len; i++) {
        if (i == len || line[i] == ',') {
            if (field >= 4u) return false;
            if (!parse_u64(line + start, i - start, field == 1 ? 19u : 10u, &fields[field])) return false;
            field++;
            start = i + 1;
        }
    }
    if (field != 4u || fields[0] > UINT32_MAX || fields[2] > UINT32_MAX || fields[3] > UINT32_MAX)
        return false;
    out->total_rides = (uint32_t)fields[0];
    out->total_active_sec = fields[1];
    out->total_quests = (uint32_t)fields[2];
    out->total_kcal_tenths = (uint32_t)fields[3];
    return true;
}

bool storage_history_deserialize(RideHistory *h, const uint8_t *buf, size_t size) {
    if (!h || !buf || size == 0 || size > STORAGE_HISTORY_BUF_SIZE) return false;
    RideHistory parsed;
    bool extended = false;
    bool saw_lifetime = false;
    memset(&parsed, 0, sizeof(parsed));
    bool saw_version = false;
    size_t pos = skip_utf8_bom(buf, size);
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
            } else if (line[0] == '#') {
                if (!saw_lifetime && parse_lifetime_line(line, len, &parsed.lifetime)) saw_lifetime = true;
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
    if (!saw_lifetime || parsed.lifetime.total_rides < parsed.count) {
        LifetimeStats sum = {0};
        sum.total_rides = parsed.count;
        for (uint16_t i = 0; i < parsed.count; i++) {
            sum.total_active_sec += parsed.items[i].active_sec;
            sum.total_quests += parsed.items[i].quests_completed;
            sum.total_kcal_tenths += parsed.items[i].pulse.kcal_tenths;
        }
        parsed.lifetime = sum;
    }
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

static bool parse_fixed_digits(const char *s, size_t n, uint32_t *out) {
    uint32_t acc = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        acc = acc * 10u + (uint32_t)(s[i] - '0');
    }
    *out = acc;
    return true;
}

static bool parse_iso_date(const char *s, size_t len, ActivityDate *out) {
    if (len != 10u || s[4] != '-' || s[7] != '-') return false;
    uint32_t y = 0, m = 0, d = 0;
    if (!parse_fixed_digits(s, 4u, &y) || !parse_fixed_digits(s + 5, 2u, &m) ||
            !parse_fixed_digits(s + 8, 2u, &d)) {
        return false;
    }
    ActivityDate parsed = {(uint16_t)y, (uint8_t)m, (uint8_t)d};
    if (!activity_date_valid(parsed)) return false;
    *out = parsed;
    return true;
}

static bool parse_activity_csv_line(const char *line, size_t len, ActivityEntry *out) {
    const char *ptrs[5];
    size_t lens[5];
    size_t field = 0, start = 0;
    for (size_t i = 0; i <= len; i++) {
        if (i == len || line[i] == ',') {
            if (field >= 5u) return false;
            ptrs[field] = line + start;
            lens[field] = i - start;
            field++;
            start = i + 1;
        }
    }
    if (field != 5u) return false;
    uint64_t id = 0, mode = 0, dur = 0, kcal = 0;
    ActivityDate date = {0};
    if (!parse_u64(ptrs[0], lens[0], 10u, &id) || id == 0ULL || id > UINT32_MAX) return false;
    if (!parse_iso_date(ptrs[1], lens[1], &date)) return false;
    if (!parse_u64(ptrs[2], lens[2], 1u, &mode) || mode >= ACTIVITY_MODE_COUNT) return false;
    if (!parse_u64(ptrs[3], lens[3], 3u, &dur) || dur < 1ULL || dur > ACTIVITY_MAX_DURATION_MIN) return false;
    if (!parse_u64(ptrs[4], lens[4], 5u, &kcal) || kcal > ACTIVITY_MAX_KCAL_TENTHS) return false;
    *out = (ActivityEntry){
        .id = (uint32_t)id,
        .date = date,
        .mode = (uint8_t)mode,
        .duration_min = (uint16_t)dur,
        .kcal_tenths = (uint32_t)kcal,
    };
    return true;
}

bool storage_activity_serialize(const ActivityLog *log, uint8_t *out, size_t cap, size_t *out_size) {
    if (!log || !out || !out_size || cap == 0u) return false;
    int hdr = snprintf((char *)out, cap, "version=1\n");
    if (hdr <= 0 || (size_t)hdr >= cap) return false;
    size_t pos = (size_t)hdr;
    uint16_t count = log->count > ACTIVITY_MAX_ENTRIES ? ACTIVITY_MAX_ENTRIES : log->count;
    for (uint16_t i = 0; i < count; i++) {
        const ActivityEntry *e = &log->items[i];
        if (!activity_date_valid(e->date)) continue;
        int n = snprintf((char *)out + pos, cap - pos, "%u,%04u-%02u-%02u,%u,%u,%u\n",
                         (unsigned)e->id,
                         (unsigned)e->date.year, (unsigned)e->date.month, (unsigned)e->date.day,
                         (unsigned)e->mode, (unsigned)e->duration_min, (unsigned)e->kcal_tenths);
        if (n <= 0 || pos + (size_t)n >= cap) return false;
        pos += (size_t)n;
    }
    *out_size = pos;
    return true;
}

bool storage_activity_deserialize(ActivityLog *log, const uint8_t *buf, size_t size) {
    if (!log || !buf || size == 0u || size > STORAGE_ACTIVITY_BUF_SIZE) return false;
    ActivityLog parsed;
    activity_log_init(&parsed);
    bool saw_version = false;
    uint32_t max_id = 0u;
    size_t pos = skip_utf8_bom(buf, size);
    for (size_t guard = 0; pos < size && guard < STORAGE_ACTIVITY_BUF_SIZE; guard++) {
        size_t start = pos;
        while (pos < size && buf[pos] != '\n') {
            if (buf[pos] == 0) return false;
            pos++;
        }
        size_t len = pos - start;
        if (len > 0u && buf[start + len - 1u] == '\r') len--;
        if (len > 0u) {
            const char *line = (const char *)(buf + start);
            if (!saw_version) {
                if (len != 9u || memcmp(line, "version=1", 9u) != 0) return false;
                saw_version = true;
            } else if (line[0] != '#' && parsed.count < ACTIVITY_MAX_ENTRIES) {
                ActivityEntry entry;
                if (parse_activity_csv_line(line, len, &entry)) {
                    parsed.items[parsed.count++] = entry;
                    if (entry.id > max_id) max_id = entry.id;
                }
            }
        }
        if (pos < size && buf[pos] == '\n') pos++;
    }
    if (!saw_version) return false;
    parsed.next_id = max_id < UINT32_MAX ? (max_id + 1u) : 1u;
    *log = parsed;
    return true;
}

bool storage_activity_load(ActivityLog *log, const StorageIo *io) {
    if (!log) return false;
    activity_log_init(log);
    if (!io || !io->read) return false;
    uint8_t buf[STORAGE_ACTIVITY_BUF_SIZE];
    size_t sz = 0;
    return io->read(io->ctx, buf, sizeof(buf), &sz) && storage_activity_deserialize(log, buf, sz);
}

bool storage_activity_save(const ActivityLog *log, const StorageIo *io) {
    if (!log || !io || !io->write) return false;
    uint8_t buf[STORAGE_ACTIVITY_BUF_SIZE];
    size_t sz = 0;
    return storage_activity_serialize(log, buf, sizeof(buf), &sz) && io->write(io->ctx, buf, sz);
}
