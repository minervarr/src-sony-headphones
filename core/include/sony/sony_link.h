/* Transport interface and a pure pump that ties decoder + session + transport together.
 * The core never reads a clock: every call receives now_ms from the caller. */
#ifndef SONY_LINK_H
#define SONY_LINK_H

#include "sony/sony_session.h"

typedef struct {
    void *ctx;
    /* Read up to cap bytes waiting at most timeout_ms. Returns >0 bytes, 0 on timeout, <0 on error/closed. */
    int (*read)(void *ctx, uint8_t *buf, size_t cap, uint32_t timeout_ms);
    /* Write all len bytes. Returns 0 on success, <0 on error. */
    int (*write)(void *ctx, const uint8_t *buf, size_t len);
    void (*close)(void *ctx);
} sony_transport;

/* Called for every new data frame (not ACKs, not duplicates). */
typedef void (*sony_frame_cb)(void *user, const sony_frame *f);

typedef struct {
    sony_transport tp;
    sony_decoder dec;
    sony_session sess;
    sony_frame_cb on_frame;
    void *user;
    int dropped_frames;   /* frames discarded because of a decoder error */
} sony_link;

void sony_link_init(sony_link *l, const sony_transport *tp, const sony_session_config *cfg,
                    sony_frame_cb cb, void *user);

/* Encode and write one data frame. SONY_ERR_ARG if an ACK is still outstanding or the write fails. */
sony_status sony_link_send(sony_link *l, uint8_t type, const uint8_t *payload, size_t len, uint32_t now_ms);

/* One pump iteration: resend if the ACK timer expired, read for up to timeout_ms, decode, ACK,
 * dispatch. Returns SONY_OK, or a negative status when the transport failed or the session FAILED. */
sony_status sony_link_step(sony_link *l, uint32_t now_ms, uint32_t timeout_ms);

#endif
