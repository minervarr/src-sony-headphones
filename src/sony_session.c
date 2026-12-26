#include "sony/sony_session.h"

void sony_session_init(sony_session *s, const sony_session_config *cfg)
{
    s->cfg = *cfg;
    sony_session_reset(s);
}

void sony_session_reset(sony_session *s)
{
    s->state = SONY_SESS_IDLE;
    s->send_seq = 0;
    s->last_recv_seq = -1;
    s->pending_len = 0;
    s->sent_at_ms = 0;
    s->resends = 0;
}

sony_status sony_session_send(sony_session *s, uint8_t type, const uint8_t *payload, size_t len,
                              uint32_t now_ms, uint8_t *out, size_t cap, size_t *out_len)
{
    sony_status st;
    size_t n;
    if (!s || !out || !out_len) return SONY_ERR_ARG;
    if (s->state != SONY_SESS_IDLE || !sony_data_type_ack_required(type)) return SONY_ERR_ARG;
    st = sony_frame_encode(type, s->send_seq, payload, len, s->pending, sizeof s->pending, &n);
    if (st != SONY_OK) return st;
    if (n > cap) return SONY_ERR_NOSPACE;
    for (size_t i = 0; i < n; i++) out[i] = s->pending[i];
    s->pending_len = n;
    s->sent_at_ms = now_ms;
    s->resends = 0;
    s->state = SONY_SESS_WAIT_ACK;
    *out_len = n;
    return SONY_OK;
}

sony_status sony_session_on_frame(sony_session *s, const sony_frame *f, sony_event *ev,
                                  uint8_t *out, size_t cap, size_t *ack_len)
{
    if (!s || !f || !ev || !out || !ack_len) return SONY_ERR_ARG;
    *ack_len = 0;
    if (f->type == SONY_DT_ACK) {
        if (f->seq == s->send_seq) { *ev = SONY_EV_BAD_ACK; return SONY_OK; }
        s->send_seq = f->seq;       /* vo.c$b.a: the ACK carries the next sequence to use, applied even when idle */
        if (s->state != SONY_SESS_WAIT_ACK) { *ev = SONY_EV_NO_PENDING; return SONY_OK; }
        s->state = SONY_SESS_IDLE;
        s->pending_len = 0;
        *ev = SONY_EV_ACKED;
        return SONY_OK;
    }
    if (sony_data_type_ack_required(f->type)) {
        sony_status st = sony_frame_encode(SONY_DT_ACK, (uint8_t)(1u - (f->seq & 1u)), 0, 0, out, cap, ack_len);
        if (st != SONY_OK) { *ack_len = 0; return st; }
    }
    if (s->last_recv_seq == (int)f->seq && !s->cfg.accept_duplicates) {
        *ev = SONY_EV_DUPLICATE;
        return SONY_OK;
    }
    s->last_recv_seq = f->seq;
    *ev = SONY_EV_DELIVER;
    return SONY_OK;
}

sony_status sony_session_poll(sony_session *s, uint32_t now_ms, uint8_t *out, size_t cap, size_t *resend_len)
{
    if (!s || !out || !resend_len) return SONY_ERR_ARG;
    *resend_len = 0;
    if (s->state != SONY_SESS_WAIT_ACK) return SONY_OK;
    if ((uint32_t)(now_ms - s->sent_at_ms) < s->cfg.ack_timeout_ms) return SONY_OK;
    if (s->resends >= s->cfg.max_resends) { s->state = SONY_SESS_FAILED; return SONY_OK; }
    if (s->pending_len > cap) return SONY_ERR_NOSPACE;
    for (size_t i = 0; i < s->pending_len; i++) out[i] = s->pending[i];
    *resend_len = s->pending_len;
    s->resends++;
    s->sent_at_ms = now_ms;
    return SONY_OK;
}
