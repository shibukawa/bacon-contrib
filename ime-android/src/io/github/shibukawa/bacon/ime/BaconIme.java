package io.github.shibukawa.bacon.ime;

import android.content.ClipData;
import android.content.ClipboardManager;
import android.graphics.Matrix;
import android.graphics.RectF;
import android.inputmethodservice.InputMethodService;
import android.net.LocalSocket;
import android.net.LocalSocketAddress;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.inputmethod.CursorAnchorInfo;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;

import java.io.DataInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;

/**
 * bacon's input method: text from the input methods of the computer that
 * shows the device (Japanese and the like as it is composed, emoji,
 * dictation), which bacon's viewer takes from them, and the clipboard of
 * that computer. There is no keyboard on the screen: the computer's keys
 * reach apps as a hardware keyboard's, and those that make text come here.
 *
 * <p>bacon's kernel serves {@link #SOCKET}. Messages both ways are a u32
 * length (of what follows, little-endian), a type byte, and the type's
 * payload; text is UTF-8.
 */
public final class BaconIme extends InputMethodService {
    private static final String TAG = "BaconIme";
    static final String SOCKET = "/dev/bacon_ime";

    // From the host.
    static final int COMPOSE = 1;  // text being composed, the cursor after it
    static final int COMMIT = 2;   // text
    static final int DELETE = 3;   // i32 before, i32 after: characters around the cursor
    static final int FINISH = 4;   // the composition as it is
    static final int CLIP_SET = 5; // the host's clipboard, text
    // To the host.
    static final int FOCUS = 101;  // i32 the editor's inputType, 0: none
    static final int CLIP = 102;   // the device's clipboard, text
    static final int CURSOR = 103; // f32 left, top, right, bottom: the cursor on the screen, in pixels

    private final Handler main = new Handler(Looper.getMainLooper());
    private final Object out = new Object();
    private OutputStream sink; // under out
    private volatile boolean running;
    private Thread reader;
    private ClipboardManager clipboard;
    private String clipFromHost; // what the host set last, not to send back
    private int focus;

    // Named classes, not lambdas (android.jar has no LambdaMetafactory for
    // javac) nor anonymous ones (build-tools 34's d8 fails on javac 21's).
    private final class ClipChanged implements ClipboardManager.OnPrimaryClipChangedListener {
        @Override
        public void onPrimaryClipChanged() {
            String text = clipText();
            if (text != null && !text.equals(clipFromHost)) {
                send(CLIP, utf8(text));
            }
        }
    }

    private final class SendFocus implements Runnable {
        @Override
        public void run() {
            sendFocus();
        }
    }

    private final class Connect implements Runnable {
        @Override
        public void run() {
            connectLoop();
        }
    }

    private final class Handle implements Runnable {
        private final int type;
        private final byte[] payload;

        Handle(int type, byte[] payload) {
            this.type = type;
            this.payload = payload;
        }

        @Override
        public void run() {
            handle(type, payload);
        }
    }

    private final ClipChanged clipChanged = new ClipChanged();
    private final SendFocus sendFocusTask = new SendFocus();

    @Override
    public void onCreate() {
        super.onCreate();
        clipboard = getSystemService(ClipboardManager.class);
        clipboard.addPrimaryClipChangedListener(clipChanged);
        running = true;
        reader = new Thread(new Connect(), "bacon-ime");
        reader.setDaemon(true);
        reader.start();
    }

    @Override
    public void onDestroy() {
        running = false;
        clipboard.removePrimaryClipChangedListener(clipChanged);
        closeSink();
        super.onDestroy();
    }

    @Override
    public boolean onEvaluateInputViewShown() {
        return false; // the computer's keyboard
    }

    @Override
    public void onStartInput(EditorInfo info, boolean restarting) {
        super.onStartInput(info, restarting);
        focus = info.inputType == 0 ? 0 : info.inputType;
        sendFocus();
        InputConnection ic = getCurrentInputConnection();
        if (ic != null && focus != 0) {
            ic.requestCursorUpdates(InputConnection.CURSOR_UPDATE_IMMEDIATE | InputConnection.CURSOR_UPDATE_MONITOR);
        }
    }

    @Override
    public void onFinishInput() {
        super.onFinishInput();
        focus = 0;
        sendFocus();
    }

    @Override
    public void onUpdateCursorAnchorInfo(CursorAnchorInfo info) {
        RectF r = new RectF(info.getInsertionMarkerHorizontal(), info.getInsertionMarkerTop(),
                info.getInsertionMarkerHorizontal(), info.getInsertionMarkerBottom());
        if (Float.isNaN(r.left)) {
            return;
        }
        Matrix m = info.getMatrix(); // the view's coordinates to the screen's
        if (m != null) {
            m.mapRect(r);
        }
        ByteBuffer b = ByteBuffer.allocate(16).order(ByteOrder.LITTLE_ENDIAN);
        b.putFloat(r.left).putFloat(r.top).putFloat(r.right).putFloat(r.bottom);
        send(CURSOR, b.array());
    }

    private void sendFocus() {
        ByteBuffer b = ByteBuffer.allocate(4).order(ByteOrder.LITTLE_ENDIAN);
        b.putInt(focus);
        send(FOCUS, b.array());
    }

    /** Connects to bacon, again whenever the connection ends. */
    private void connectLoop() {
        long wait = 500;
        while (running) {
            LocalSocket s = new LocalSocket();
            try {
                s.connect(new LocalSocketAddress(SOCKET, LocalSocketAddress.Namespace.FILESYSTEM));
                wait = 500;
                synchronized (out) {
                    sink = s.getOutputStream();
                }
                main.post(sendFocusTask);
                String clip = clipText();
                if (clip != null) {
                    send(CLIP, utf8(clip));
                }
                read(s.getInputStream());
            } catch (IOException e) {
                Log.i(TAG, "bacon: " + e.getMessage());
            } finally {
                closeSink();
                try {
                    s.close();
                } catch (IOException ignored) {
                }
            }
            try {
                Thread.sleep(wait);
            } catch (InterruptedException e) {
                return;
            }
            wait = Math.min(wait * 2, 10_000);
        }
    }

    private void read(InputStream in) throws IOException {
        DataInputStream d = new DataInputStream(in);
        byte[] head = new byte[4];
        while (running) {
            d.readFully(head);
            int n = ByteBuffer.wrap(head).order(ByteOrder.LITTLE_ENDIAN).getInt();
            if (n < 1 || n > 1 << 20) {
                throw new IOException("a message of " + n + " bytes");
            }
            byte[] msg = new byte[n];
            d.readFully(msg);
            int type = msg[0] & 0xff;
            byte[] payload = new byte[n - 1];
            System.arraycopy(msg, 1, payload, 0, n - 1);
            main.post(new Handle(type, payload));
        }
    }

    /** Runs on the main thread, where input connections are used. */
    private void handle(int type, byte[] p) {
        if (type == CLIP_SET) {
            String text = new String(p, StandardCharsets.UTF_8);
            clipFromHost = text;
            clipboard.setPrimaryClip(ClipData.newPlainText("bacon", text));
            return;
        }
        InputConnection ic = getCurrentInputConnection();
        if (ic == null) {
            return;
        }
        switch (type) {
            case COMPOSE:
                ic.setComposingText(new String(p, StandardCharsets.UTF_8), 1);
                break;
            case COMMIT:
                ic.commitText(new String(p, StandardCharsets.UTF_8), 1);
                break;
            case DELETE:
                if (p.length >= 8) {
                    ByteBuffer b = ByteBuffer.wrap(p).order(ByteOrder.LITTLE_ENDIAN);
                    ic.deleteSurroundingText(b.getInt(), b.getInt());
                }
                break;
            case FINISH:
                ic.finishComposingText();
                break;
            default:
                Log.w(TAG, "unknown message " + type);
        }
    }

    private void send(int type, byte[] payload) {
        ByteBuffer b = ByteBuffer.allocate(5 + payload.length).order(ByteOrder.LITTLE_ENDIAN);
        b.putInt(1 + payload.length).put((byte) type).put(payload);
        synchronized (out) {
            if (sink == null) {
                return;
            }
            try {
                sink.write(b.array());
                sink.flush();
            } catch (IOException e) {
                sink = null;
            }
        }
    }

    private void closeSink() {
        synchronized (out) {
            sink = null;
        }
    }

    private String clipText() {
        ClipData c = clipboard.getPrimaryClip();
        if (c == null || c.getItemCount() == 0) {
            return null;
        }
        CharSequence t = c.getItemAt(0).coerceToText(this);
        return t == null ? null : t.toString();
    }

    private static byte[] utf8(String s) {
        return s.getBytes(StandardCharsets.UTF_8);
    }
}
