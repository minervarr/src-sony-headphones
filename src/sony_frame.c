#include "sony/sony_frame.h"

int sony_data_type_ack_required(uint8_t type)
{
    switch (type) {
    case SONY_DT_DATA: case SONY_DT_DATA_MC_NO1: case SONY_DT_DATA_SSH: case SONY_DT_DATA_ICD:
    case SONY_DT_DATA_EV: case SONY_DT_DATA_MDR: case SONY_DT_DATA_COMMON: case SONY_DT_DATA_MDR_NO2:
    case SONY_DT_LARGE_DATA_SSH: case SONY_DT_LARGE_DATA_COMMON:
        return 1;
    default:
        return 0;
    }
}

uint8_t sony_checksum(const uint8_t *data, size_t len)
{
    uint8_t s = 0;
    for (size_t i = 0; i < len; i++) s = (uint8_t)(s + data[i]);
    return s;
}

sony_status sony_escape(const uint8_t *in, size_t len, uint8_t *out, size_t cap, size_t *out_len)
{
    size_t o = 0;
    if ((!in && len) || !out || !out_len) return SONY_ERR_ARG;
    for (size_t i = 0; i < len; i++) {
        uint8_t b = in[i];
        if (b == 0x3Cu || b == 0x3Du || b == 0x3Eu) {
            if (o + 2 > cap) return SONY_ERR_NOSPACE;
            out[o++] = SONY_FRAME_ESC;
            out[o++] = (uint8_t)(b & 0xEFu); /* 3C->2C, 3D->2D, 3E->2E */
        } else {
            if (o + 1 > cap) return SONY_ERR_NOSPACE;
            out[o++] = b;
        }
    }
    *out_len = o;
    return SONY_OK;
}

sony_status sony_unescape(const uint8_t *in, size_t len, uint8_t *out, size_t cap, size_t *out_len)
{
    size_t o = 0;
    if ((!in && len) || !out || !out_len) return SONY_ERR_ARG;
    for (size_t i = 0; i < len; i++) {
        uint8_t b = in[i];
        if (b == SONY_FRAME_ESC) {
            if (++i >= len) return SONY_ERR_ESCAPE;
            b = (uint8_t)(in[i] | 0x10u);
        }
        if (o + 1 > cap) return SONY_ERR_NOSPACE;
        out[o++] = b;
    }
    *out_len = o;
    return SONY_OK;
}

sony_status sony_frame_encode(uint8_t type, uint8_t seq, const uint8_t *payload, size_t payload_len,
                              uint8_t *out, size_t cap, size_t *out_len)
{
    uint8_t body[SONY_MAX_BODY];
    size_t n = 0, esc_len;
    sony_status st;
    if ((!payload && payload_len) || !out || !out_len) return SONY_ERR_ARG;
    if (payload_len > 0xFFFFFFFFu || payload_len + 7u > SONY_MAX_BODY) return SONY_ERR_NOSPACE;
    body[n++] = type;
    body[n++] = seq;
    body[n++] = (uint8_t)(payload_len >> 24);
    body[n++] = (uint8_t)(payload_len >> 16);
    body[n++] = (uint8_t)(payload_len >> 8);
    body[n++] = (uint8_t)payload_len;
    for (size_t i = 0; i < payload_len; i++) body[n++] = payload[i];
    body[n] = sony_checksum(body, n);
    n++;
    if (cap < 2) return SONY_ERR_NOSPACE;
    st = sony_escape(body, n, out + 1, cap - 2, &esc_len);
    if (st != SONY_OK) return st;
    out[0] = SONY_FRAME_START;
    out[1 + esc_len] = SONY_FRAME_END;
    *out_len = esc_len + 2;
    return SONY_OK;
}

void sony_decoder_init(sony_decoder *d)
{
    d->raw_len = 0;
    d->in_frame = 0;
    d->overflow = 0;
}

sony_status sony_decoder_feed(sony_decoder *d, uint8_t byte, sony_frame *out)
{
    size_t n;
    sony_status st;
    uint32_t declared;
    if (!d || !out) return SONY_ERR_ARG;
    if (!d->in_frame) {
        if (byte == SONY_FRAME_START) { d->in_frame = 1; d->raw_len = 0; d->overflow = 0; }
        return SONY_NEED_MORE;
    }
    if (byte != SONY_FRAME_END) {
        if (d->raw_len < sizeof d->raw) d->raw[d->raw_len++] = byte; else d->overflow = 1;
        return SONY_NEED_MORE;
    }
    d->in_frame = 0;
    if (d->overflow) return SONY_ERR_OVERFLOW;
    st = sony_unescape(d->raw, d->raw_len, d->body, sizeof d->body, &n);
    if (st == SONY_ERR_NOSPACE) return SONY_ERR_OVERFLOW;
    if (st != SONY_OK) return st;
    if (n < 7u) return SONY_ERR_TOO_SHORT;
    if (d->body[n - 1] != sony_checksum(d->body, n - 1)) return SONY_ERR_CHECKSUM;
    declared = ((uint32_t)d->body[2] << 24) | ((uint32_t)d->body[3] << 16) |
               ((uint32_t)d->body[4] << 8) | (uint32_t)d->body[5];
    if ((size_t)declared > n - 7u) return SONY_ERR_LENGTH;
    out->type = d->body[0];
    out->seq = d->body[1];
    out->payload = d->body + 6;
    out->payload_len = declared;
    out->length_mismatch = ((size_t)declared != n - 7u);
    return SONY_FRAME_READY;
}
