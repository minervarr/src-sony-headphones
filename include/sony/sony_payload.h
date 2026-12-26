/* Structural payload codec for every command variant found in the decompiled app (both versions).
 * An entry is (table, command id, optional selector byte) plus the payload length rule derived from the
 * validators. It identifies a payload (parse) and validates/assembles one (build). Typed field accessors
 * exist only for the groups listed in sony_connect.h / sony_messages.h. */
#ifndef SONY_PAYLOAD_H
#define SONY_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>
#include "sony/sony_frame.h"

enum { SONY_TBL_V1T1 = 0, SONY_TBL_V1T2 = 1, SONY_TBL_V2T1 = 2, SONY_TBL_V2T2 = 3 };
enum { SONY_VER_10_4_2 = 1, SONY_VER_13_4_0 = 2, SONY_VER_ANY = 3 };
enum {
    SONY_PF_VAR = 1,    /* length depends on a count byte inside the payload; range is only a bound */
    SONY_PF_OR = 2,     /* the validator accepts alternative lengths; any length passes the length check */
    SONY_PF_WEAK = 4,   /* v1 class: minimum derived from the bytes the parser touches, no validator exists */
    SONY_PF_NOSEL = 8   /* no selector byte: the command id alone identifies the entry */
};

typedef struct { uint16_t min, max; } sony_len_range;

typedef struct {
    uint8_t table;
    uint8_t cmd;
    int16_t sel_index;      /* index of the selector byte inside the payload, -1 when none */
    int16_t sel_byte;       /* selector value, -1 when none */
    uint8_t versions;       /* SONY_VER_* bits: where the entry exists */
    sony_len_range len10;
    sony_len_range len13;
    uint8_t flags;
    const char *name;       /* COMMAND or COMMAND/SELECTOR */
    uint16_t field_first;   /* index into sony_field_table */
    uint8_t field_count;    /* enum-typed bytes checked by the app's validator for this entry */
} sony_payload_desc;

typedef struct { const char *name; const uint8_t *values; uint16_t count; } sony_enum_desc;   /* valid byte values */
typedef struct { uint8_t index; uint16_t enum_id; } sony_field_desc;                          /* payload byte index -> enum */
extern const sony_enum_desc sony_enum_table[];
extern const unsigned sony_enum_table_len;
extern const sony_field_desc sony_field_table[];
extern const unsigned sony_field_table_len;

/* Checks the enum-typed bytes of an entry. Returns -1 when every field holds a value the app accepts, otherwise the payload
 * index of the first offending byte (also returned when the payload is too short to hold the field). */
int sony_payload_check_fields(const sony_payload_desc *d, const uint8_t *p, size_t len);

/* Like sony_payload_build, and additionally refuses payloads whose enum-typed bytes the app would reject. */
size_t sony_payload_build_checked(const sony_payload_desc *d, const uint8_t *tail, size_t tail_len, unsigned version_mask,
                                  uint8_t *out, size_t cap);

extern const sony_payload_desc sony_payload_table[];
extern const unsigned sony_payload_table_len;

/* 1 when the payload length satisfies the entry's rule for the given version(s). */
int sony_payload_length_ok(const sony_payload_desc *d, size_t len, unsigned version_mask);

/* Parse: find every entry matching (table, payload). Writes up to cap pointers; returns the match count
 * (may exceed cap). Entries with a selector are preferred by the caller; compare sel_index. */
size_t sony_payload_match(uint8_t table, const uint8_t *p, size_t len, unsigned version_mask,
                          const sony_payload_desc **out, size_t cap);

/* Build: tail = every payload byte after the command byte. The function checks that the selector (if any)
 * and the length fit the entry, then writes cmd + tail to out. Returns the payload length or 0 on mismatch. */
size_t sony_payload_build(const sony_payload_desc *d, const uint8_t *tail, size_t tail_len, unsigned version_mask,
                          uint8_t *out, size_t cap);

#endif
