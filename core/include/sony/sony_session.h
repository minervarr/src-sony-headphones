/* Stop-and-wait session state machine (mirrors vo.c in 10.4.2 / wl0.c in 13.4.0).
 * Pure: no I/O and no clock. The caller passes the current time in milliseconds
 * (any monotonic origin) and writes the returned bytes to its transport. */
#ifndef SONY_SESSION_H
#define SONY_SESSION_H

#include "sony/sony_frame.h"

typedef struct {
    uint32_t ack_timeout_ms;   /* time to wait for an ACK before resending (caller-defined: UNKNOWN in the app) */
    uint32_t max_resends;      /* resends before the session fails (caller-defined: UNKNOWN in the app) */
    int accept_duplicates;     /* 1: accept a repeated sequence number like the app's flag does */
} sony_session_config;

typedef enum { SONY_SESS_IDLE = 0, SONY_SESS_WAIT_ACK = 1, SONY_SESS_FAILED = 2 } sony_session_state;

typedef struct {
    sony_session_config cfg;
    sony_session_state state;
    uint8_t send_seq;          /* sequence used for the next data frame, initially 0 */
    int last_recv_seq;         /* -1 until the first data frame */
    uint8_t pending[SONY_MAX_BODY * 2u + 2u];
    size_t pending_len;
    uint32_t sent_at_ms;
    uint32_t resends;
} sony_session;

void sony_session_init(sony_session *s, const sony_session_config *cfg);
/* Reset sequence numbers (vo.c$c.a). Pending data is dropped. */
void sony_session_reset(sony_session *s);

/* Encode a data frame into out and remember it for resending. Fails with SONY_ERR_ARG when an ACK
 * is outstanding or the type needs no ACK; use sony_frame_encode directly for SHOT frames. */
sony_status sony_session_send(sony_session *s, uint8_t type, const uint8_t *payload, size_t len,
                              uint32_t now_ms, uint8_t *out, size_t cap, size_t *out_len);

typedef enum {
    SONY_EV_NONE = 0,
    SONY_EV_DELIVER = 1,       /* new data frame: hand frame->payload to the command layer */
    SONY_EV_DUPLICATE = 2,     /* repeated sequence: ignored (still ACKed) */
    SONY_EV_ACKED = 3,         /* our pending frame was acknowledged */
    SONY_EV_BAD_ACK = 4,       /* ACK with an unexpected sequence: ignored */
    SONY_EV_NO_PENDING = 5     /* ACK with a new sequence while idle: sequence updated, nothing released */
} sony_event;

/* Process a decoded frame. If an ACK must be sent, *ack_len > 0 and out holds its bytes. */
sony_status sony_session_on_frame(sony_session *s, const sony_frame *f, sony_event *ev,
                                  uint8_t *out, size_t cap, size_t *ack_len);

/* Call periodically. Returns SONY_OK with *resend_len > 0 when the pending frame must be resent
 * (bytes are in out), SONY_OK with 0 when idle/waiting, SONY_ERR_NOSPACE if cap is too small.
 * After max_resends resends the next timeout sets state SONY_SESS_FAILED and returns SONY_OK with 0. */
sony_status sony_session_poll(sony_session *s, uint32_t now_ms, uint8_t *out, size_t cap, size_t *resend_len);

#endif
