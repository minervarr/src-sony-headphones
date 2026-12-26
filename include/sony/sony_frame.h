/* Sony headphone frame layer. Portable C11; no libc, OS, clock or thread use.
 * Behavior mirrors the decompiled app (see docs_book/03_protocolLayer.tex). */
#ifndef SONY_FRAME_H
#define SONY_FRAME_H

#include <stddef.h>
#include <stdint.h>

#define SONY_FRAME_START 0x3Eu
#define SONY_FRAME_END   0x3Cu
#define SONY_FRAME_ESC   0x3Du

/* Largest unescaped body (type..checksum) the decoder accepts. Override at build time. */
#ifndef SONY_MAX_BODY
#define SONY_MAX_BODY 2048u
#endif

typedef enum {
    SONY_DT_DATA = 0, SONY_DT_ACK = 1, SONY_DT_DATA_MC_NO1 = 2, SONY_DT_DATA_SSH = 7,
    SONY_DT_DATA_ICD = 9, SONY_DT_DATA_EV = 10, SONY_DT_DATA_MDR = 12,
    SONY_DT_DATA_COMMON = 13, SONY_DT_DATA_MDR_NO2 = 14, SONY_DT_SHOT = 16,
    SONY_DT_SHOT_MC_NO1 = 18, SONY_DT_SHOT_ICD = 25, SONY_DT_SHOT_EV = 26,
    SONY_DT_SHOT_MDR = 28, SONY_DT_SHOT_COMMON = 29, SONY_DT_SHOT_MDR_NO2 = 30,
    SONY_DT_LARGE_DATA_SSH = 39, SONY_DT_LARGE_DATA_COMMON = 45
} sony_data_type;

typedef enum {
    SONY_OK = 0,
    SONY_NEED_MORE = 1,        /* decoder: byte consumed, no frame yet */
    SONY_FRAME_READY = 2,      /* decoder: a frame is available */
    SONY_ERR_ARG = -1,
    SONY_ERR_NOSPACE = -2,     /* output buffer too small */
    SONY_ERR_ESCAPE = -3,      /* ESC at end or unknown escaped byte */
    SONY_ERR_CHECKSUM = -4,
    SONY_ERR_TOO_SHORT = -5,   /* fewer than 7 body bytes */
    SONY_ERR_LENGTH = -6,      /* declared payload longer than the body */
    SONY_ERR_OVERFLOW = -7     /* body exceeded SONY_MAX_BODY */
} sony_status;

/* 1 when the data type requires an ACK (DATA*, LARGE_DATA*), else 0. */
int sony_data_type_ack_required(uint8_t type);

/* Byte sum modulo 256. */
uint8_t sony_checksum(const uint8_t *data, size_t len);

/* Escape 0x3C/0x3D/0x3E. Returns SONY_OK and sets *out_len, or SONY_ERR_NOSPACE. */
sony_status sony_escape(const uint8_t *in, size_t len, uint8_t *out, size_t cap, size_t *out_len);
/* Inverse (next byte | 0x10 after ESC). */
sony_status sony_unescape(const uint8_t *in, size_t len, uint8_t *out, size_t cap, size_t *out_len);

/* Build a complete frame: 0x3E esc(type seq len32be payload sum) 0x3C. */
sony_status sony_frame_encode(uint8_t type, uint8_t seq, const uint8_t *payload, size_t payload_len,
                              uint8_t *out, size_t cap, size_t *out_len);

typedef struct {
    uint8_t type;
    uint8_t seq;
    const uint8_t *payload;   /* points into the decoder; valid until the next feed call */
    size_t payload_len;       /* the declared length */
    int length_mismatch;      /* 1 when the body holds more bytes than declared (still delivered) */
} sony_frame;

typedef struct {
    uint8_t raw[SONY_MAX_BODY * 2u + 2u]; /* worst case: every byte escaped */
    size_t raw_len;
    uint8_t body[SONY_MAX_BODY];
    int in_frame;
    int overflow;
} sony_decoder;

void sony_decoder_init(sony_decoder *d);
/* Feed one byte. Bytes before a start marker are ignored. On SONY_FRAME_READY, *out is filled.
 * Any negative status drops the frame in progress and the decoder resyncs on the next 0x3E. */
sony_status sony_decoder_feed(sony_decoder *d, uint8_t byte, sony_frame *out);

#endif
