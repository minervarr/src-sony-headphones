#define _GNU_SOURCE
#include "sony/sony_linux.h"
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#ifndef AF_BLUETOOTH
#define AF_BLUETOOTH 31
#endif
#define SONY_BTPROTO_L2CAP 0
#define SONY_BTPROTO_RFCOMM 3

/* Kernel ABI (include/net/bluetooth); bdaddr is stored least significant byte first. */
struct sony_sockaddr_l2 { sa_family_t family; uint16_t psm; uint8_t bdaddr[6]; uint16_t cid; uint8_t bdaddr_type; };
struct sony_sockaddr_rc { sa_family_t family; uint8_t bdaddr[6]; uint8_t channel; };

int sony_linux_parse_mac(const char *text, uint8_t out[6])
{
    unsigned v[6]; char tail;
    if (!text || sscanf(text, "%2x:%2x:%2x:%2x:%2x:%2x%c", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &tail) != 6) return -1;
    for (int i = 0; i < 6; i++) out[i] = (uint8_t)v[i];
    return 0;
}

int sony_sdp_find_rfcomm_channel(const uint8_t *d, size_t n)
{
    /* RFCOMM protocol descriptor: UUID16 element 0x19 0x00 0x03 followed by uint8 element 0x08 <channel>. */
    for (size_t i = 0; i + 5 <= n; i++)
        if (d[i] == 0x19 && d[i + 1] == 0x00 && d[i + 2] == 0x03 && d[i + 3] == 0x08 && d[i + 4] >= 1 && d[i + 4] <= 30)
            return d[i + 4];
    return -1;
}

int sony_sdp_build_request(const uint8_t uuid[16], uint16_t tid, const uint8_t *cont, size_t cont_len,
                           uint8_t *out, size_t cap)
{
    size_t plen = 2 + 17 /* pattern */ + 2 /* max bytes */ + 5 /* attr list */ + 1 + cont_len, n = 0;
    if (cont_len > 16 || cap < 5 + plen) return -1;
    out[n++] = 0x06; out[n++] = (uint8_t)(tid >> 8); out[n++] = (uint8_t)tid;
    out[n++] = (uint8_t)(plen >> 8); out[n++] = (uint8_t)plen;
    out[n++] = 0x35; out[n++] = 0x11; out[n++] = 0x1C;
    for (int i = 0; i < 16; i++) out[n++] = uuid[i];
    out[n++] = 0x04; out[n++] = 0x00;                       /* max attribute byte count 1024 */
    out[n++] = 0x35; out[n++] = 0x03; out[n++] = 0x09; out[n++] = 0x00; out[n++] = 0x04;
    out[n++] = (uint8_t)cont_len;
    for (size_t i = 0; i < cont_len; i++) out[n++] = cont[i];
    return (int)n;
}

static int wait_fd(int fd, short ev, uint32_t timeout_ms)
{
    struct pollfd p = {fd, ev, 0};
    int r;
    do { r = poll(&p, 1, (int)timeout_ms); } while (r < 0 && errno == EINTR);
    if (r == 0) { errno = ETIMEDOUT; return -1; }
    return r < 0 ? -1 : 0;
}

int sony_linux_find_channel(const uint8_t mac[6], const uint8_t uuid[16], uint32_t timeout_ms)
{
    struct sony_sockaddr_l2 a = {0};
    uint8_t req[64], rsp[1024], acc[4096], cont[16];
    size_t acc_len = 0, cont_len = 0;
    int fd = socket(AF_BLUETOOTH, SOCK_SEQPACKET | SOCK_CLOEXEC, SONY_BTPROTO_L2CAP), found = -1;
    if (fd < 0) return -1;
    a.family = AF_BLUETOOTH; a.psm = 1; /* SDP */
    for (int i = 0; i < 6; i++) a.bdaddr[i] = mac[5 - i];
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0 && errno != EINPROGRESS) goto done;
    if (wait_fd(fd, POLLOUT, timeout_ms) < 0) goto done;
    for (uint16_t tid = 1; tid < 8; tid++) {
        int rl = sony_sdp_build_request(uuid, tid, cont, cont_len, req, sizeof req), got;
        if (rl < 0 || write(fd, req, (size_t)rl) != rl) goto done;
        if (wait_fd(fd, POLLIN, timeout_ms) < 0) goto done;
        got = (int)read(fd, rsp, sizeof rsp);
        if (got < 9 || rsp[0] != 0x07) goto done;             /* ServiceSearchAttributeResponse */
        size_t lists = ((size_t)rsp[5] << 8) | rsp[6];
        if (7 + lists + 1 > (size_t)got || acc_len + lists > sizeof acc) goto done;
        for (size_t i = 0; i < lists; i++) acc[acc_len++] = rsp[7 + i];
        cont_len = rsp[7 + lists];
        if (cont_len == 0) { found = sony_sdp_find_rfcomm_channel(acc, acc_len); break; }
        if (cont_len > sizeof cont || 7 + lists + 1 + cont_len > (size_t)got) goto done;
        for (size_t i = 0; i < cont_len; i++) cont[i] = rsp[7 + lists + 1 + i];
    }
done:
    close(fd);
    return found;
}

typedef struct { int fd; } rc_ctx;

static int rc_read(void *ctx, uint8_t *buf, size_t cap, uint32_t timeout_ms)
{
    rc_ctx *c = ctx;
    if (wait_fd(c->fd, POLLIN, timeout_ms) < 0) return errno == ETIMEDOUT ? 0 : -1;
    ssize_t r = read(c->fd, buf, cap);
    return r > 0 ? (int)r : -1;   /* 0 from read() means the link was closed */
}

static int rc_write(void *ctx, const uint8_t *buf, size_t len)
{
    rc_ctx *c = ctx;
    while (len) {
        ssize_t w = write(c->fd, buf, len);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) return -1;
        buf += w; len -= (size_t)w;
    }
    return 0;
}

static void rc_close(void *ctx)
{
    rc_ctx *c = ctx;
    if (c->fd >= 0) close(c->fd);
    free(c);
}

int sony_linux_connect(const uint8_t mac[6], const uint8_t uuid[16], int channel, uint32_t timeout_ms,
                       sony_transport *tp)
{
    struct sony_sockaddr_rc a = {0};
    rc_ctx *c;
    int fd;
    if (channel == 0) channel = sony_linux_find_channel(mac, uuid, timeout_ms);
    if (channel < 1 || channel > 30) { errno = ENOENT; return -1; }
    fd = socket(AF_BLUETOOTH, SOCK_STREAM | SOCK_CLOEXEC, SONY_BTPROTO_RFCOMM);
    if (fd < 0) return -1;
    a.family = AF_BLUETOOTH; a.channel = (uint8_t)channel;
    for (int i = 0; i < 6; i++) a.bdaddr[i] = mac[5 - i];
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0 && errno != EINPROGRESS) { int e = errno; close(fd); errno = e; return -1; }
    if (wait_fd(fd, POLLOUT, timeout_ms) < 0) { int e = errno; close(fd); errno = e; return -1; }
    c = malloc(sizeof *c);
    if (!c) { close(fd); errno = ENOMEM; return -1; }
    c->fd = fd;
    tp->ctx = c; tp->read = rc_read; tp->write = rc_write; tp->close = rc_close;
    return 0;
}
