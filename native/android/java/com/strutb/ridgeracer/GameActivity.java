/* GameActivity.java: the game's one screen. The game is C (platform/); this hands it the surface, fingers, keys,
 * controllers and the phone's own keyboard, and does what only Java can ask of the system. Its other half is
 * platform/host/android/host_android.c, which calls the static methods below from the game's thread. */
package com.strutb.ridgeracer;

import android.annotation.TargetApi;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.res.AssetManager;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.Insets;
import android.graphics.PixelFormat;
import android.graphics.Rect;
import android.hardware.display.DisplayManager;
import android.hardware.input.InputManager;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.Bundle;
import android.os.CombinedVibration;
import android.os.Handler;
import android.os.Looper;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.provider.Settings;
import android.text.InputType;
import android.view.Display;
import android.view.DisplayCutout;
import android.view.HapticFeedbackConstants;
import android.view.InputDevice;
import android.view.KeyCharacterMap;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.RoundedCorner;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;
import java.io.File;
import java.util.Collections;

public final class GameActivity extends Activity
        implements SurfaceHolder.Callback2, DisplayManager.DisplayListener, InputManager.InputDeviceListener {
    static {
        System.loadLibrary("ridgeracer");
    }

    /* host_android.c */
    private static native void nativeStart(AssetManager assets, String args, String files, String outside,
                                           String locale, String user);
    private static native void nativeSurface(Surface surface, int w, int h);
    private static native void nativeResumed(boolean on);
    private static native void nativeFocus(boolean on);
    private static native void nativeClose();
    private static native void nativeLayout(float left, float top, float right, float bottom, float scale, float hz);
    private static native void nativeTouch(int id, int phase, float x, float y);
    private static native boolean nativeKey(int device, int key, int scan, boolean down, int ch);
    private static native void nativeChar(int ch);
    private static native void nativePad(int device, int vendor, String name);
    private static native void nativeAxes(int device, float x, float y, float rx, float ry, float lt, float rt,
                                          float hx, float hy);
    private static native void nativeMessageRead();

    private static final int TOUCH_DOWN = 0, TOUCH_MOVE = 1, TOUCH_UP = 2, TOUCH_CANCEL = 3;    /* host.h */

    private static final Handler main = new Handler(Looper.getMainLooper());
    private static GameActivity now;            /* main thread only */
    private static WifiManager.MulticastLock multicast;
    private static volatile boolean motor;      /* the phone has one */

    private Screen screen;
    private AudioFocusRequest audioFocus;
    private int deadKey;                        /* an accent waiting for its letter */
    private boolean typing;                     /* the phone's keyboard is wanted */
    private boolean keyboardUp;

    /* ---- the activity ---- */
    @Override
    @SuppressWarnings("deprecation")
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        now = this;
        motor = getSystemService(Vibrator.class).hasVibrator();
        Window w = getWindow();
        w.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        w.setFormat(PixelFormat.RGBA_8888);
        w.takeSurface(this);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        screen = new Screen(this);
        setContentView(screen);
        screen.requestFocus();
        if (Build.VERSION.SDK_INT >= 30)
            w.setDecorFitsSystemWindows(false);
        fullScreen();
        fastestDisplayMode();

        getSystemService(DisplayManager.class).registerDisplayListener(this, main);
        InputManager input = getSystemService(InputManager.class);
        input.registerInputDeviceListener(this, main);
        for (int id : input.getInputDeviceIds())
            onInputDeviceAdded(id);
        layout(null);

        String user = Settings.Global.getString(getContentResolver(), Settings.Global.DEVICE_NAME);
        File outside = getExternalFilesDir(null);
        nativeStart(getApplicationContext().getAssets(), getIntent().getStringExtra("args"),
                    getFilesDir().getPath(), (outside != null ? outside : getFilesDir()).getPath(),
                    getResources().getConfiguration().getLocales().get(0).toLanguageTag(),
                    user != null && !user.isEmpty() ? user : Build.MODEL);
    }

    @Override
    protected void onResume() {
        super.onResume();
        fullScreen();
        audioFocus = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
            .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
                                    .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
            .setOnAudioFocusChangeListener(change -> { }).build();
        getSystemService(AudioManager.class).requestAudioFocus(audioFocus);     /* another app's music stops */
        nativeResumed(true);
    }

    @Override
    protected void onPause() {
        nativeResumed(false);
        if (audioFocus != null)
            getSystemService(AudioManager.class).abandonAudioFocusRequest(audioFocus);
        audioFocus = null;
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        getSystemService(DisplayManager.class).unregisterDisplayListener(this);
        getSystemService(InputManager.class).unregisterInputDeviceListener(this);
        if (now == this)
            now = null;
        super.onDestroy();
        if (isFinishing())
            nativeClose();                      /* (not when the system only takes the screen down to make it again) */
    }

    /* The one there is now, or null. On the main thread. */
    static GameActivity current() {
        return now;
    }

    @Override
    public void onRequestPermissionsResult(int request, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(request, permissions, results);
        Near.answered(request);
    }

    @Override
    public void onWindowFocusChanged(boolean on) {
        super.onWindowFocusChanged(on);
        nativeFocus(on);
        if (on) {
            fullScreen();
            if (typing)
                screen.post(this::keyboardShow);
        }
    }

    @Override
    public void onConfigurationChanged(Configuration c) {
        super.onConfigurationChanged(c);
        layout(null);
    }

    /* ---- the surface: the window's own, without a view's in between ---- */
    @Override
    public void surfaceCreated(SurfaceHolder h) {
    }

    @Override
    public void surfaceChanged(SurfaceHolder h, int format, int w, int height) {
        Surface s = h.getSurface();
        if (Build.VERSION.SDK_INT >= 30 && s.isValid())
            s.setFrameRate(fastest().getRefreshRate(), Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
        nativeSurface(s, w, height);
        layout(null);
    }

    @Override
    public void surfaceRedrawNeeded(SurfaceHolder h) {
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder h) {
        nativeSurface(null, 0, 0);              /* back when the renderer has let go of it */
    }

    /* ---- the display ---- */
    @SuppressWarnings("deprecation")
    private Display display() {
        return Build.VERSION.SDK_INT >= 30 ? getDisplay() : getWindowManager().getDefaultDisplay();
    }

    /* the mode of the size the display has now with the highest refresh rate */
    private Display.Mode fastest() {
        Display.Mode is = display().getMode(), best = is;
        for (Display.Mode m : display().getSupportedModes())
            if (m.getPhysicalWidth() == is.getPhysicalWidth() && m.getPhysicalHeight() == is.getPhysicalHeight() &&
                m.getRefreshRate() > best.getRefreshRate())
                best = m;
        return best;
    }

    private void fastestDisplayMode() {
        WindowManager.LayoutParams p = getWindow().getAttributes();
        p.preferredDisplayModeId = fastest().getModeId();
        if (Build.VERSION.SDK_INT >= 30)
            p.preferMinimalPostProcessing = true;               /* a television's game mode */
        if (Build.VERSION.SDK_INT >= 35)
            p.setFrameRatePowerSavingsBalanced(false);
        getWindow().setAttributes(p);
    }

    @SuppressWarnings("deprecation")
    private void fullScreen() {
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                c.hide(WindowInsets.Type.systemBars());
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN |
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN |
                View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        }
    }

    /* What the game should know of its screen: the edges that are not to be used, the size of a point, the rate. */
    @SuppressWarnings("deprecation")
    private void layout(WindowInsets in) {
        float l = 0, t = 0, r = 0, b = 0;
        float scale = getResources().getDisplayMetrics().density;
        int keys = 0;
        boolean up = false;
        if (in == null)
            in = getWindow().getDecorView().getRootWindowInsets();
        if (in != null && Build.VERSION.SDK_INT >= 30) {
            Insets i = in.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            l = i.left;
            t = i.top;
            r = i.right;
            b = i.bottom;
            up = in.isVisible(WindowInsets.Type.ime());
            keys = up ? in.getInsets(WindowInsets.Type.ime()).bottom : 0;
        } else if (in != null) {
            DisplayCutout c = in.getDisplayCutout();
            if (c != null) {
                l = c.getSafeInsetLeft();
                t = c.getSafeInsetTop();
                r = c.getSafeInsetRight();
                b = c.getSafeInsetBottom();
            }
            keys = in.getSystemWindowInsetBottom();             /* the bars are hidden: this is the keyboard */
            up = keys > 80 * scale;
        }
        if (in != null && Build.VERSION.SDK_INT >= 31) {
            float round = 0;
            for (int i = 0; i < 4; i++) {       /* RoundedCorner.POSITION_TOP_LEFT ... _BOTTOM_LEFT */
                RoundedCorner c = in.getRoundedCorner(i);
                if (c != null)
                    round = Math.max(round, c.getRadius() * 0.293f);    /* a square corner clear of the arc */
            }
            l = Math.max(l, round);
            t = Math.max(t, round);
            r = Math.max(r, round);
            b = Math.max(b, round);
        }
        nativeLayout(l, t, r, Math.max(b, keys), scale, display().getRefreshRate());
        if (keyboardUp && !up && typing && hasWindowFocus()) {  /* the player put it away */
            typing = false;
            nativeChar(27);
        }
        keyboardUp = up;
    }

    @Override
    public void onDisplayAdded(int id) {
    }

    @Override
    public void onDisplayRemoved(int id) {
    }

    @Override
    public void onDisplayChanged(int id) {
        if (display() != null && id == display().getDisplayId())
            layout(null);
    }

    /* ---- fingers ---- */
    private void touch(MotionEvent e, int i, int phase) {
        View d = getWindow().getDecorView();
        if (d.getWidth() > 0 && d.getHeight() > 0)
            nativeTouch(e.getPointerId(i), phase, e.getX(i) / d.getWidth(), e.getY(i) / d.getHeight());
    }

    @Override
    public boolean dispatchTouchEvent(MotionEvent e) {
        int i = e.getActionIndex();
        switch (e.getActionMasked()) {
        case MotionEvent.ACTION_DOWN:
            screen.requestUnbufferedDispatch(e);                /* as they come, not once a frame */
            touch(e, i, TOUCH_DOWN);
            break;
        case MotionEvent.ACTION_POINTER_DOWN:
            touch(e, i, TOUCH_DOWN);
            break;
        case MotionEvent.ACTION_MOVE:                           /* where they are now; not the way there */
            for (i = 0; i < e.getPointerCount(); i++)
                touch(e, i, TOUCH_MOVE);
            break;
        case MotionEvent.ACTION_UP:
        case MotionEvent.ACTION_POINTER_UP:
            touch(e, i, Build.VERSION.SDK_INT >= 33 && (e.getFlags() & MotionEvent.FLAG_CANCELED) != 0
                            ? TOUCH_CANCEL : TOUCH_UP);
            break;
        case MotionEvent.ACTION_CANCEL:
            for (i = 0; i < e.getPointerCount(); i++)
                touch(e, i, TOUCH_CANCEL);
            break;
        default:
            break;
        }
        return true;
    }

    /* ---- keys and controllers ---- */
    @Override
    public boolean dispatchKeyEvent(KeyEvent e) {
        int key = e.getKeyCode(), ch = 0;
        boolean down = e.getAction() == KeyEvent.ACTION_DOWN;
        if (e.getAction() != KeyEvent.ACTION_DOWN && e.getAction() != KeyEvent.ACTION_UP)
            return super.dispatchKeyEvent(e);
        if (key == KeyEvent.KEYCODE_BACK && !isPad(e.getDevice())) {    /* the game's Escape, never the app's end */
            if (!down && !e.isCanceled()) {
                nativeKey(-1, KeyEvent.KEYCODE_ESCAPE, 0, true, 0);
                nativeKey(-1, KeyEvent.KEYCODE_ESCAPE, 0, false, 0);
            }
            return true;
        }
        if (down) {
            ch = e.getUnicodeChar();
            if ((ch & KeyCharacterMap.COMBINING_ACCENT) != 0) {
                deadKey = ch & KeyCharacterMap.COMBINING_ACCENT_MASK;
                ch = 0;
            } else if (ch != 0 && deadKey != 0) {
                int both = KeyCharacterMap.getDeadChar(deadKey, ch);
                ch = both != 0 ? both : ch;
                deadKey = 0;
            }
        }
        return nativeKey(e.getDeviceId(), key, e.getScanCode(), down, ch) || super.dispatchKeyEvent(e);
    }

    /* a real controller: phones also have fingerprint readers and the like that call themselves one */
    private static boolean isPad(InputDevice d) {
        return d != null && !d.isVirtual() && d.supportsSource(InputDevice.SOURCE_GAMEPAD) &&
               d.getMotionRange(MotionEvent.AXIS_X, InputDevice.SOURCE_JOYSTICK) != null &&
               d.hasKeys(KeyEvent.KEYCODE_BUTTON_A)[0];
    }

    private static boolean has(InputDevice d, int axis) {
        return d.getMotionRange(axis, InputDevice.SOURCE_JOYSTICK) != null;
    }

    /* an axis from its rest to its end as 0 to 1 */
    private static float trigger(InputDevice d, MotionEvent e, int axis) {
        InputDevice.MotionRange r = d.getMotionRange(axis, InputDevice.SOURCE_JOYSTICK);
        return r != null && r.getRange() > 0 ? (e.getAxisValue(axis) - r.getMin()) / r.getRange() : 0;
    }

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent e) {
        InputDevice d = e.getDevice();
        if (!e.isFromSource(InputDevice.SOURCE_JOYSTICK) || e.getActionMasked() != MotionEvent.ACTION_MOVE || !isPad(d))
            return super.dispatchGenericMotionEvent(e);
        int rx = MotionEvent.AXIS_Z, ry = MotionEvent.AXIS_RZ;
        float lt = Math.max(trigger(d, e, MotionEvent.AXIS_LTRIGGER), trigger(d, e, MotionEvent.AXIS_BRAKE));
        float rt = Math.max(trigger(d, e, MotionEvent.AXIS_RTRIGGER), trigger(d, e, MotionEvent.AXIS_GAS));
        if (has(d, MotionEvent.AXIS_RX) && has(d, MotionEvent.AXIS_RY)) {
            boolean named = has(d, MotionEvent.AXIS_LTRIGGER) || has(d, MotionEvent.AXIS_BRAKE);
            if (!has(d, rx) || !named) {        /* a controller Android has no table for */
                if (has(d, rx) && !named) {
                    lt = trigger(d, e, rx);
                    rt = trigger(d, e, ry);
                }
                rx = MotionEvent.AXIS_RX;
                ry = MotionEvent.AXIS_RY;
            }
        }
        nativeAxes(e.getDeviceId(), e.getAxisValue(MotionEvent.AXIS_X), e.getAxisValue(MotionEvent.AXIS_Y),
                   e.getAxisValue(rx), e.getAxisValue(ry), lt, rt, e.getAxisValue(MotionEvent.AXIS_HAT_X),
                   e.getAxisValue(MotionEvent.AXIS_HAT_Y));
        return true;
    }

    @Override
    public void onInputDeviceAdded(int id) {
        InputDevice d = InputDevice.getDevice(id);
        if (isPad(d))
            nativePad(id, d.getVendorId(), d.getName());
    }

    @Override
    public void onInputDeviceChanged(int id) {
        if (!isPad(InputDevice.getDevice(id)))
            nativePad(id, 0, null);
        onInputDeviceAdded(id);
    }

    @Override
    public void onInputDeviceRemoved(int id) {
        nativePad(id, 0, null);
    }

    /* ---- the phone's keyboard ---- */
    /* The view under the surface that has the focus: the keyboard needs one to write into. */
    private static final class Screen extends View {
        private final GameActivity game;

        Screen(GameActivity g) {
            super(g);
            game = g;
            setFocusable(true);
            setFocusableInTouchMode(true);
            setDefaultFocusHighlightEnabled(false);
            setBackgroundColor(Color.TRANSPARENT);
            setOnApplyWindowInsetsListener((v, in) -> {
                game.layout(in);
                return in;
            });
        }

        @Override
        protected void onLayout(boolean changed, int l, int t, int r, int b) {
            super.onLayout(changed, l, t, r, b);
            if (changed)                        /* a finger that steers from an edge does not go back */
                setSystemGestureExclusionRects(Collections.singletonList(new Rect(0, 0, r - l, b - t)));
        }

        @Override
        public boolean onCheckIsTextEditor() {
            return game.typing;
        }

        @Override
        public InputConnection onCreateInputConnection(EditorInfo info) {
            if (!game.typing)
                return null;
            /* (as a password in the clear: the type that keyboards neither guess at nor correct) */
            info.inputType = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD |
                             InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
            info.imeOptions = EditorInfo.IME_ACTION_DONE | EditorInfo.IME_FLAG_NO_EXTRACT_UI |
                              EditorInfo.IME_FLAG_NO_FULLSCREEN | EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING;
            return new Typed(this);
        }
    }

    /* What the keyboard writes, as characters. A word still being put together is typed as it stands and what
       changes of it is deleted and typed again. */
    private static final class Typed extends BaseInputConnection {
        private String word = "";

        Typed(View v) {
            super(v, false);
        }

        private static void type(String s) {
            for (int i = 0; i < s.length(); i += Character.charCount(s.codePointAt(i))) {
                int c = s.codePointAt(i);
                if (c == '\n')
                    nativeChar(13);
                else if (c >= 0x20 && c != 0x7F)
                    nativeChar(c);
            }
        }

        private static void delete(int n) {
            while (n-- > 0)
                nativeChar(8);
        }

        private void replace(CharSequence with) {
            String s = with.toString();
            int same = 0;
            while (same < word.length() && same < s.length() && word.codePointAt(same) == s.codePointAt(same))
                same += Character.charCount(s.codePointAt(same));
            delete(word.codePointCount(same, word.length()));
            type(s.substring(same));
            word = s;
        }

        @Override
        public boolean setComposingText(CharSequence s, int cursor) {
            replace(s);
            return true;
        }

        @Override
        public boolean commitText(CharSequence s, int cursor) {
            replace(s);
            word = "";
            return true;
        }

        @Override
        public boolean finishComposingText() {
            word = "";
            return true;
        }

        @Override
        public boolean setComposingRegion(int from, int to) {
            return true;
        }

        @Override
        public boolean deleteSurroundingText(int before, int after) {
            delete(before);
            return true;
        }

        @Override
        public boolean deleteSurroundingTextInCodePoints(int before, int after) {
            delete(before);
            return true;
        }

        @Override
        public boolean performEditorAction(int action) {
            nativeChar(13);
            return true;
        }

        /* some keys come as if from a real keyboard */
        @Override
        public boolean sendKeyEvent(KeyEvent e) {
            if (e.getAction() != KeyEvent.ACTION_DOWN)
                return true;
            switch (e.getKeyCode()) {
            case KeyEvent.KEYCODE_ENTER:
            case KeyEvent.KEYCODE_NUMPAD_ENTER:
                nativeChar(13);
                break;
            case KeyEvent.KEYCODE_DEL:
                nativeChar(8);
                break;
            default:
                if (e.getUnicodeChar() >= 0x20)
                    nativeChar(e.getUnicodeChar());
                break;
            }
            return true;
        }
    }

    private void keyboardShow() {
        if (!typing)
            return;
        InputMethodManager m = getSystemService(InputMethodManager.class);
        screen.requestFocus();
        m.restartInput(screen);
        m.showSoftInput(screen, 0);
    }

    private void keyboard(boolean on) {
        InputMethodManager m = getSystemService(InputMethodManager.class);
        if (on == typing && (!on || keyboardUp))
            return;
        typing = on;
        if (on) {
            keyboardShow();
        } else {
            m.hideSoftInputFromWindow(screen.getWindowToken(), 0);
            m.restartInput(screen);
            fullScreen();
        }
    }

    /* ---- called from the game's thread ---- */
    static void textInput(boolean on) {
        main.post(() -> {
            if (now != null)
                now.keyboard(on);
        });
    }

    static void tap() {
        main.post(() -> {
            if (now != null)
                now.screen.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
        });
    }

    static boolean hasMotor() {
        return motor;
    }

    /* The motors of a controller, or of the phone (-1): the heavy and the light one, 0 to 1, for ms at the most. */
    @SuppressWarnings("deprecation")
    static void rumble(int device, float heavy, float light, int ms) {
        main.post(() -> {
            if (now == null)
                return;
            InputDevice pad = device >= 0 ? InputDevice.getDevice(device) : null;
            if (device >= 0 && pad == null)
                return;
            if (pad != null && Build.VERSION.SDK_INT >= 31 && twoMotors(pad.getVibratorManager(), heavy, light, ms))
                return;
            one(pad != null ? pad.getVibrator() : now.getSystemService(Vibrator.class), Math.max(heavy, light * 0.7f), ms);
        });
    }

    private static VibrationEffect strong(float level, int ms) {
        return VibrationEffect.createOneShot(ms, Math.max(1, Math.min(255, Math.round(level * 255))));
    }

    /* false: it has not two */
    @TargetApi(31)
    private static boolean twoMotors(VibratorManager m, float heavy, float light, int ms) {
        int[] id = m.getVibratorIds();
        if (id.length < 2)
            return false;
        if (heavy <= 0 && light <= 0) {
            m.cancel();
            return true;
        }
        CombinedVibration.ParallelCombination both = CombinedVibration.startParallel();
        if (heavy > 0)
            both.addVibrator(id[0], strong(heavy, ms));
        if (light > 0)
            both.addVibrator(id[1], strong(light, ms));
        m.vibrate(both.combine());
        return true;
    }

    /* One that knows only on and off is on for what is strong. */
    @SuppressWarnings("deprecation")
    private static void one(Vibrator v, float level, int ms) {
        boolean fine = v.hasAmplitudeControl();
        if (level <= 0 || (!fine && level < 0.45f))
            v.cancel();
        else
            v.vibrate(fine ? strong(level, ms) : VibrationEffect.createOneShot(ms, VibrationEffect.DEFAULT_AMPLITUDE),
                      new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).build());
    }

    static void message(String title, String text) {
        main.post(() -> {
            if (now == null || now.isFinishing()) {
                nativeMessageRead();
                return;
            }
            new AlertDialog.Builder(now, android.R.style.Theme_DeviceDefault_Dialog_Alert).setTitle(title)
                .setMessage(text).setPositiveButton(android.R.string.ok, null)
                .setOnDismissListener(d -> nativeMessageRead()).show();
        });
    }

    /* While it is held Wi-Fi hands on what is sent to everybody: the other players' games. */
    static void multicast(boolean on) {
        main.post(() -> {
            if (multicast == null && on && now != null) {
                WifiManager w = (WifiManager) now.getApplicationContext().getSystemService(Context.WIFI_SERVICE);
                if (w == null)
                    return;
                multicast = w.createMulticastLock("ridgeracer");
                multicast.setReferenceCounted(false);
            }
            if (multicast == null)
                return;
            if (on)
                multicast.acquire();
            else
                multicast.release();
        });
    }

    /* The game has ended; the process ends when the screen is gone. */
    static void ended() {
        main.post(() -> {
            if (now != null)
                now.finishAndRemoveTask();
        });
    }
}
