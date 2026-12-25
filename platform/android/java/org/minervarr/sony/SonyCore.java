package org.minervarr.sony;

/** Java face of the portable C core (src_sonyCore) through JNI. One instance per connection. */
public final class SonyCore implements AutoCloseable {
    static {
        System.loadLibrary("sonyjni");
    }

    private long handle;

    public SonyCore(SonyRfcommTransport transport, int ackTimeoutMs, int maxResends) {
        handle = nativeCreate(transport, ackTimeoutMs, maxResends);
        if (handle == 0) throw new IllegalStateException("native create failed");
    }

    /** Encode and write a data frame (type: DataType byte, for example 12 for DATA_MDR). Returns 0 on success. */
    public int send(int type, byte[] payload, long nowMs) {
        return nativeSend(handle, type, payload, nowMs);
    }

    /** Pump once. Returns 0 on success, negative on transport failure or when resends ran out. */
    public int step(long nowMs, int timeoutMs) {
        return nativeStep(handle, nowMs, timeoutMs);
    }

    /** Next delivered data frame as {type, seq, payload...}, or null. */
    public byte[] pollFrame() {
        return nativePoll(handle);
    }

    @Override
    public void close() {
        if (handle != 0) {
            nativeDestroy(handle);
            handle = 0;
        }
    }

    private static native long nativeCreate(SonyRfcommTransport t, int ackTimeoutMs, int maxResends);
    private static native int nativeSend(long h, int type, byte[] payload, long nowMs);
    private static native int nativeStep(long h, long nowMs, int timeoutMs);
    private static native byte[] nativePoll(long h);
    private static native void nativeDestroy(long h);
}
