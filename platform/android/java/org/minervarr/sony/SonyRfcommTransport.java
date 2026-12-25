package org.minervarr.sony;

import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothSocket;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.UUID;

/**
 * RFCOMM transport for the Sony headphone protocol. The device must already be bonded.
 * The caller needs the BLUETOOTH_CONNECT runtime permission (Android 12+).
 * Methods are called from the native pump (SonyCore) on the thread that calls SonyCore.step().
 */
public final class SonyRfcommTransport {
    /** Service UUID read in the decompiled app (vo.i / wl0.i); see docs_book/03_protocolLayer.tex. */
    public static final UUID SERVICE_UUID = UUID.fromString("96CC203E-5068-46ad-B32D-E316F5E069BA");

    private final BluetoothSocket socket;
    private final InputStream in;
    private final OutputStream out;

    public SonyRfcommTransport(BluetoothDevice device, UUID uuid) throws IOException {
        // The caller should cancel discovery before connecting (BluetoothAdapter.cancelDiscovery).
        BluetoothSocket s = device.createRfcommSocketToServiceRecord(uuid);
        s.connect();
        this.socket = s;
        this.in = s.getInputStream();
        this.out = s.getOutputStream();
    }

    /** Returns bytes read (>0), 0 on timeout, -1 on error or closed link. */
    public int read(byte[] buf, int timeoutMs) {
        try {
            long deadline = System.nanoTime() + timeoutMs * 1_000_000L;
            while (in.available() == 0) {
                if (System.nanoTime() >= deadline) return 0;
                Thread.sleep(5);
            }
            int n = in.read(buf, 0, buf.length);
            return n > 0 ? n : -1;
        } catch (IOException | InterruptedException e) {
            return -1;
        }
    }

    /** Returns 0 on success, -1 on error. */
    public int write(byte[] data) {
        try {
            out.write(data);
            out.flush();
            return 0;
        } catch (IOException e) {
            return -1;
        }
    }

    public void close() {
        try {
            socket.close();
        } catch (IOException ignored) {
        }
    }
}
