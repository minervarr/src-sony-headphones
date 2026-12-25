#include <jni.h>
#include <stdlib.h>
#include <string.h>
#include "sony/sony_link.h"

#define QUEUE 16

typedef struct { uint8_t data[SONY_MAX_BODY]; size_t len; } qitem;

typedef struct {
    sony_link link;
    JNIEnv *env;            /* valid only inside a native call made by the owning thread */
    jobject transport;      /* global reference */
    jmethodID m_read, m_write;
    qitem q[QUEUE];
    int head, count;
} handle_t;

static int jni_read(void *ctx, uint8_t *buf, size_t cap, uint32_t timeout_ms)
{
    handle_t *h = ctx;
    JNIEnv *env = h->env;
    jbyteArray arr = (*env)->NewByteArray(env, (jsize)cap);
    jint n;
    if (!arr) return -1;
    n = (*env)->CallIntMethod(env, h->transport, h->m_read, arr, (jint)timeout_ms);
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); n = -1; }
    if (n > 0) (*env)->GetByteArrayRegion(env, arr, 0, n, (jbyte *)buf);
    (*env)->DeleteLocalRef(env, arr);
    return (int)n;
}

static int jni_write(void *ctx, const uint8_t *buf, size_t len)
{
    handle_t *h = ctx;
    JNIEnv *env = h->env;
    jbyteArray arr = (*env)->NewByteArray(env, (jsize)len);
    jint r;
    if (!arr) return -1;
    (*env)->SetByteArrayRegion(env, arr, 0, (jsize)len, (const jbyte *)buf);
    r = (*env)->CallIntMethod(env, h->transport, h->m_write, arr);
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); r = -1; }
    (*env)->DeleteLocalRef(env, arr);
    return r;
}

static void jni_close(void *ctx) { (void)ctx; }

static void on_frame(void *user, const sony_frame *f)
{
    handle_t *h = user;
    if (h->count == QUEUE || f->payload_len + 2 > SONY_MAX_BODY) return;   /* drop when the app does not drain */
    qitem *it = &h->q[(h->head + h->count) % QUEUE];
    it->data[0] = f->type;
    it->data[1] = f->seq;
    memcpy(it->data + 2, f->payload, f->payload_len);
    it->len = f->payload_len + 2;
    h->count++;
}

JNIEXPORT jlong JNICALL Java_org_minervarr_sony_SonyCore_nativeCreate(JNIEnv *env, jclass cls, jobject t, jint ackMs, jint resends)
{
    (void)cls;
    handle_t *h = calloc(1, sizeof *h);
    jclass tc;
    sony_transport tp;
    sony_session_config cfg;
    if (!h) return 0;
    tc = (*env)->GetObjectClass(env, t);
    h->m_read = (*env)->GetMethodID(env, tc, "read", "([BI)I");
    h->m_write = (*env)->GetMethodID(env, tc, "write", "([B)I");
    if (!h->m_read || !h->m_write) { free(h); return 0; }
    h->transport = (*env)->NewGlobalRef(env, t);
    tp.ctx = h; tp.read = jni_read; tp.write = jni_write; tp.close = jni_close;
    cfg.ack_timeout_ms = (uint32_t)ackMs; cfg.max_resends = (uint32_t)resends; cfg.accept_duplicates = 0;
    sony_link_init(&h->link, &tp, &cfg, on_frame, h);
    return (jlong)(intptr_t)h;
}

JNIEXPORT jint JNICALL Java_org_minervarr_sony_SonyCore_nativeSend(JNIEnv *env, jclass cls, jlong hh, jint type, jbyteArray payload, jlong now)
{
    (void)cls;
    handle_t *h = (handle_t *)(intptr_t)hh;
    jsize n = payload ? (*env)->GetArrayLength(env, payload) : 0;
    uint8_t buf[SONY_MAX_BODY];
    if ((size_t)n + 7u > SONY_MAX_BODY) return SONY_ERR_NOSPACE;
    h->env = env;
    if (n) (*env)->GetByteArrayRegion(env, payload, 0, n, (jbyte *)buf);
    return (jint)sony_link_send(&h->link, (uint8_t)type, buf, (size_t)n, (uint32_t)now);
}

JNIEXPORT jint JNICALL Java_org_minervarr_sony_SonyCore_nativeStep(JNIEnv *env, jclass cls, jlong hh, jlong now, jint timeoutMs)
{
    (void)cls;
    handle_t *h = (handle_t *)(intptr_t)hh;
    h->env = env;
    return (jint)sony_link_step(&h->link, (uint32_t)now, (uint32_t)timeoutMs);
}

JNIEXPORT jbyteArray JNICALL Java_org_minervarr_sony_SonyCore_nativePoll(JNIEnv *env, jclass cls, jlong hh)
{
    (void)cls;
    handle_t *h = (handle_t *)(intptr_t)hh;
    qitem *it;
    jbyteArray arr;
    if (h->count == 0) return NULL;
    it = &h->q[h->head];
    arr = (*env)->NewByteArray(env, (jsize)it->len);
    if (arr) (*env)->SetByteArrayRegion(env, arr, 0, (jsize)it->len, (const jbyte *)it->data);
    h->head = (h->head + 1) % QUEUE;
    h->count--;
    return arr;
}

JNIEXPORT void JNICALL Java_org_minervarr_sony_SonyCore_nativeDestroy(JNIEnv *env, jclass cls, jlong hh)
{
    (void)cls;
    handle_t *h = (handle_t *)(intptr_t)hh;
    if (!h) return;
    (*env)->DeleteGlobalRef(env, h->transport);
    free(h);
}
