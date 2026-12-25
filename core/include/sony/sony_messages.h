/* Payload builders/parsers for commands read in the decompiled app. Tables are in sony_commandIds.h. */
#ifndef SONY_MESSAGES_H
#define SONY_MESSAGES_H

#include "sony/sony_frame.h"

/* CONNECT_GET_PROTOCOL_INFO (rp.c): 00 00. Carry in DATA_MDR. Returns 2. */
size_t sony_msg_get_protocol_info(uint8_t out[2]);

typedef struct {
    uint32_t protocol_version;  /* big endian, payload bytes 2..5 (rp.k.d) */
    uint8_t flag_a;             /* payload byte 6: 0 ENABLE, 1 DISABLE (EnableDisable) */
    uint8_t flag_b;             /* payload byte 7 */
} sony_protocol_info;

/* CONNECT_RET_PROTOCOL_INFO (rp.k): exactly 8 bytes, id 0x01, byte1 == 0, flags in {0,1}. */
sony_status sony_msg_parse_protocol_info(const uint8_t *p, size_t len, sony_protocol_info *out);

/* NCASM_SET_PARAM with inquired type NC_ON_OFF (bq.k1): 68 01 status onoff onoff2. Returns 5.
 * status: 0 UNDER_CHANGING, 1 CHANGED. onoff values: 0 OFF, 1 ON. */
size_t sony_msg_ncasm_set_nc_on_off(uint8_t status, uint8_t onoff, uint8_t onoff2, uint8_t out[5]);

#endif
