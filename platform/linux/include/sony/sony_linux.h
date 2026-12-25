/* Linux transport: RFCOMM over kernel Bluetooth sockets, with a built-in minimal SDP client.
 * No libbluetooth or BlueZ D-Bus dependency; the device must already be paired (BlueZ/OS UI). */
#ifndef SONY_LINUX_H
#define SONY_LINUX_H

#include <stddef.h>
#include <stdint.h>
#include "sony/sony_link.h"

/* "AA:BB:CC:DD:EE:FF" -> 6 bytes, most significant first. Returns 0 or -1. */
int sony_linux_parse_mac(const char *text, uint8_t out[6]);

/* Pure helper (testable without hardware): find the RFCOMM channel in an SDP attribute list that
 * holds a ProtocolDescriptorList. Returns the channel 1..30 or -1. INFERRED pattern, see docs. */
int sony_sdp_find_rfcomm_channel(const uint8_t *data, size_t len);

/* Build an SDP ServiceSearchAttributeRequest for a 128-bit UUID (big-endian bytes) and attribute 0x0004.
 * cont/cont_len: continuation state from the previous response (cont_len 0 for the first request).
 * Returns the PDU length or -1 if out is too small. */
int sony_sdp_build_request(const uint8_t uuid[16], uint16_t tid, const uint8_t *cont, size_t cont_len,
                           uint8_t *out, size_t cap);

/* Ask the device's SDP server for the RFCOMM channel of the 128-bit service UUID. Returns channel or -1. */
int sony_linux_find_channel(const uint8_t mac[6], const uint8_t uuid[16], uint32_t timeout_ms);

/* Connect RFCOMM (channel 0 = look it up with SDP) and fill tp. Returns 0 or -1 (errno set). */
int sony_linux_connect(const uint8_t mac[6], const uint8_t uuid[16], int channel, uint32_t timeout_ms,
                       sony_transport *tp);

#endif
