#include "sony/sony_link.h"

void sony_link_init(sony_link *l, const sony_transport *tp, const sony_session_config *cfg,
                    sony_frame_cb cb, void *user)
{
    l->tp = *tp;
    sony_decoder_init(&l->dec);
    sony_session_init(&l->sess, cfg);
    l->on_frame = cb;
    l->user = user;
    l->dropped_frames = 0;
}

sony_status sony_link_send(sony_link *l, uint8_t type, const uint8_t *payload, size_t len, uint32_t now_ms)
{
    uint8_t buf[SONY_MAX_BODY * 2u + 2u];
    size_t n;
    sony_status st = sony_session_send(&l->sess, type, payload, len, now_ms, buf, sizeof buf, &n);
    if (st != SONY_OK) return st;
    return l->tp.write(l->tp.ctx, buf, n) == 0 ? SONY_OK : SONY_ERR_ARG;
}

sony_status sony_link_step(sony_link *l, uint32_t now_ms, uint32_t timeout_ms)
{
    uint8_t buf[512], out[SONY_MAX_BODY * 2u + 2u];
    size_t n;
    int got;
    sony_status st = sony_session_poll(&l->sess, now_ms, out, sizeof out, &n);
    if (st != SONY_OK) return st;
    if (n > 0 && l->tp.write(l->tp.ctx, out, n) != 0) return SONY_ERR_ARG;
    if (l->sess.state == SONY_SESS_FAILED) return SONY_ERR_ARG;
    got = l->tp.read(l->tp.ctx, buf, sizeof buf, timeout_ms);
    if (got < 0) return SONY_ERR_ARG;
    for (int i = 0; i < got; i++) {
        sony_frame f;
        sony_event ev;
        size_t an;
        st = sony_decoder_feed(&l->dec, buf[i], &f);
        if (st == SONY_FRAME_READY) {
            if (sony_session_on_frame(&l->sess, &f, &ev, out, sizeof out, &an) != SONY_OK) { l->dropped_frames++; continue; }
            if (an > 0 && l->tp.write(l->tp.ctx, out, an) != 0) return SONY_ERR_ARG;
            if (ev == SONY_EV_DELIVER && l->on_frame) l->on_frame(l->user, &f);
        } else if (st < 0) {
            l->dropped_frames++;
        }
    }
    return SONY_OK;
}
