package dev.clawz.android;

import android.content.Context;
import android.os.Build;
import android.view.MotionEvent;

import java.io.File;

/**
 * JNI bridge for loading Clawz inside a supported Android Minecraft host process.
 * This library does not launch Minecraft or inject into another process.
 */
public final class ClawzBridge {
    private static boolean loaded;

    private ClawzBridge() { }

    public static synchronized boolean initialize(Context context) {
        if (context == null) return false;
        if (!loaded) {
            try {
                System.loadLibrary("clawz_android");
                loaded = true;
            } catch (UnsatisfiedLinkError error) {
                return false;
            }
        }

        Context appContext = context.getApplicationContext();
        if (appContext != null) context = appContext;
        File data = new File(context.getFilesDir(), "clawz");
        if (!data.exists() && !data.mkdirs()) return false;
        String abi = Build.SUPPORTED_ABIS.length == 0 ? "unknown" : Build.SUPPORTED_ABIS[0];
        return nativeInitialize(data.getAbsolutePath(), Build.VERSION.SDK_INT, abi);
    }

    public static synchronized void shutdown() {
        if (loaded) nativeShutdown();
    }

    public static String statusJson() {
        return loaded ? nativeStatusJson() : "{\"initialized\":false}";
    }

    public static int featureCount() {
        return loaded ? nativeFeatureCount() : 0;
    }

    public static String featureName(int index) {
        return loaded ? nativeFeatureName(index) : "";
    }

    public static String featureCategory(int index) {
        return loaded ? nativeFeatureCategory(index) : "";
    }

    public static String featureNote(int index) {
        return loaded ? nativeFeatureNote(index) : "Android engine adapter unavailable";
    }

    /** Returns a stable status string; current Android engine work is intentionally marked pending. */
    public static String featureStatus(int index) {
        return loaded ? nativeFeatureStatus(index) : "not_initialized";
    }

    /** Feature toggles are rejected until that feature has a verified Android implementation. */
    public static boolean setFeatureEnabled(int index, boolean enabled) {
        return loaded && nativeSetFeatureEnabled(index, enabled);
    }

    public static void setMenuOpen(boolean open) {
        if (loaded) nativeSetMenuOpen(open);
    }

    /** Call from the host's Minecraft render thread while the game's graphics context is current. */
    public static void onFrame(int surfaceWidth, int surfaceHeight, float density) {
        if (loaded) nativeOnFrame(surfaceWidth, surfaceHeight, density);
    }

    /** Forward Android touch events from the host view. Returns true only when Clawz consumes them. */
    public static boolean onTouch(MotionEvent event) {
        if (!loaded || event == null) return false;
        int pointerCount = event.getPointerCount();
        if (pointerCount <= 0) return false;
        int index = Math.max(0, Math.min(event.getActionIndex(), pointerCount - 1));
        return nativeOnTouch(event.getActionMasked(), event.getPointerId(index),
                event.getX(index), event.getY(index));
    }

    public static boolean onKey(int keyCode, boolean down, boolean repeat) {
        return loaded && nativeOnKey(keyCode, down, repeat);
    }

    private static native boolean nativeInitialize(String dataDirectory, int sdkInt, String abi);
    private static native void nativeShutdown();
    private static native String nativeStatusJson();
    private static native int nativeFeatureCount();
    private static native String nativeFeatureName(int index);
    private static native String nativeFeatureCategory(int index);
    private static native String nativeFeatureNote(int index);
    private static native String nativeFeatureStatus(int index);
    private static native boolean nativeSetFeatureEnabled(int index, boolean enabled);
    private static native void nativeSetMenuOpen(boolean open);
    private static native void nativeOnFrame(int width, int height, float density);
    private static native boolean nativeOnTouch(int action, int pointerId, float x, float y);
    private static native boolean nativeOnKey(int keyCode, boolean down, boolean repeat);
}
