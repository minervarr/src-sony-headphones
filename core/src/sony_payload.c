#include "sony/sony_payload.h"

int sony_payload_length_ok(const sony_payload_desc *d, size_t len, unsigned version_mask)
{
    if ((version_mask & SONY_VER_10_4_2) && (d->versions & SONY_VER_10_4_2) &&
        len >= d->len10.min && len <= d->len10.max) return 1;
    if ((version_mask & SONY_VER_13_4_0) && (d->versions & SONY_VER_13_4_0) &&
        len >= d->len13.min && len <= d->len13.max) return 1;
    return 0;
}

static int selector_ok(const sony_payload_desc *d, const uint8_t *p, size_t len)
{
    if (d->sel_index < 0) return 1;
    return (size_t)d->sel_index < len && p[d->sel_index] == (uint8_t)d->sel_byte;
}

size_t sony_payload_match(uint8_t table, const uint8_t *p, size_t len, unsigned version_mask,
                          const sony_payload_desc **out, size_t cap)
{
    size_t n = 0;
    if (!p || len == 0) return 0;
    for (unsigned i = 0; i < sony_payload_table_len; i++) {
        const sony_payload_desc *d = &sony_payload_table[i];
        if (d->table != table || d->cmd != p[0] || !(d->versions & version_mask)) continue;
        if (!selector_ok(d, p, len) || !sony_payload_length_ok(d, len, version_mask)) continue;
        if (n < cap && out) out[n] = d;
        n++;
    }
    return n;
}

size_t sony_payload_build(const sony_payload_desc *d, const uint8_t *tail, size_t tail_len, unsigned version_mask,
                          uint8_t *out, size_t cap)
{
    size_t total = tail_len + 1;
    if (!d || (!tail && tail_len) || !out || total > cap) return 0;
    if (!(d->versions & version_mask) || !sony_payload_length_ok(d, total, version_mask)) return 0;
    out[0] = d->cmd;
    for (size_t i = 0; i < tail_len; i++) out[i + 1] = tail[i];
    if (!selector_ok(d, out, total)) return 0;
    return total;
}

int sony_payload_check_fields(const sony_payload_desc *d, const uint8_t *p, size_t len)
{
    for (unsigned i = 0; i < d->field_count; i++) {
        const sony_field_desc *f = &sony_field_table[d->field_first + i];
        const sony_enum_desc *e = &sony_enum_table[f->enum_id];
        int ok = 0;
        if (f->index >= len) return f->index;
        for (unsigned k = 0; k < e->count; k++) if (e->values[k] == p[f->index]) { ok = 1; break; }
        if (!ok) return f->index;
    }
    return -1;
}

size_t sony_payload_build_checked(const sony_payload_desc *d, const uint8_t *tail, size_t tail_len, unsigned version_mask,
                                  uint8_t *out, size_t cap)
{
    size_t n = sony_payload_build(d, tail, tail_len, version_mask, out, cap);
    if (n && sony_payload_check_fields(d, out, n) >= 0) return 0;
    return n;
}
