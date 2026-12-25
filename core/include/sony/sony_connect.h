/* Typed codecs for the CONNECT group (handshake, device info, capabilities, support functions).
 * Layouts are OBSERVED in rp.* (10.4.2); see docs_book/03_protocolLayer.tex. Tables: 1 = DATA_MDR, 2 = DATA_MDR_NO2. */
#ifndef SONY_CONNECT_H
#define SONY_CONNECT_H

#include "sony/sony_frame.h"

/* Requests: 2 bytes each. */
size_t sony_msg_get_capability_info(uint8_t out[2]);                  /* 02 00 */
size_t sony_msg_get_device_info(uint8_t info_type, uint8_t out[2]);   /* 04 <type>; types: 1 model, 2 firmware, 3 series+color, 4 guide */
size_t sony_msg_get_support_function(uint8_t out[2]);                 /* 06 00 */

typedef struct {
    uint8_t number;             /* byte 2 */
    const uint8_t *text;        /* bytes 4.., not NUL terminated, clipped to 128 as the app does */
    size_t text_len;
} sony_capability_info;
/* 03 00 number n text[n]; length must equal n + 4 (rp.e). */
sony_status sony_msg_parse_capability_info(const uint8_t *p, size_t len, sony_capability_info *out);

typedef struct {
    uint8_t info_type;
    const uint8_t *text;        /* types 1 and 2: length-prefixed string, max 128 bytes (v2.table1.b) */
    size_t text_len;
    uint8_t series;             /* type 3: ModelSeries byte */
    uint8_t color;              /* type 3: ModelColor byte */
} sony_device_info;
/* 05 type ... (rp.f). Type 4 (instruction guide) is accepted but its fields are not decoded. */
sony_status sony_msg_parse_device_info(const uint8_t *p, size_t len, sony_device_info *out);

typedef struct { uint8_t function; uint8_t value; } sony_support_entry;
typedef struct {
    uint8_t count;
    sony_support_entry entries[255];
} sony_support_list;
/* 07 00 n (function value)*n ; length must equal 2n + 3 (rp.l). Unknown functions are kept. */
sony_status sony_msg_parse_support_function(const uint8_t *p, size_t len, sony_support_list *out);

typedef struct {
    uint8_t table;              /* 1 = FunctionType.Table.NO_1, 2 = NO_2 */
    uint8_t id;
    uint8_t versions;           /* bit0 present in 10.4.2, bit1 present in 13.4.0 */
    const char *name;
} sony_function_desc;
extern const sony_function_desc sony_function_table[];
extern const unsigned sony_function_table_len;

/* Name of a function id, or NULL when the app would map it to NO_USE and drop it. */
const char *sony_function_name(uint8_t table, uint8_t id);
/* 1 when the list contains the function. */
int sony_support_has(const sony_support_list *l, uint8_t function);

#endif
