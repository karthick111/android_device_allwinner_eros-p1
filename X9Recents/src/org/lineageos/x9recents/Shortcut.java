package org.lineageos.x9recents;

import android.accessibilityservice.AccessibilityService;
import android.content.Intent;
import android.os.Handler;
import android.os.Looper;
import android.view.KeyCharacterMap;
import android.view.KeyEvent;
import android.view.ViewConfiguration;
import android.view.accessibility.AccessibilityEvent;

public final class Shortcut extends AccessibilityService {
    private final Handler handler = new Handler(Looper.getMainLooper());
    private boolean held;
    private boolean shown;
    private int device;
    private final Runnable show = () -> {
        if (!held || shown) return;
        shown = true;
        startActivity(new Intent(this, Switcher.class)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP));
    };

    @Override protected boolean onKeyEvent(KeyEvent e) {
        // Leave Assistant and synthetic Home actions (including our own) alone.
        if (e.getKeyCode() != KeyEvent.KEYCODE_HOME ||
                e.getDeviceId() == KeyCharacterMap.VIRTUAL_KEYBOARD) return false;
        if (e.getAction() == KeyEvent.ACTION_DOWN && e.getRepeatCount() == 0) {
            reset();
            device = e.getDeviceId();
            held = true;
            handler.postAtTime(show, e.getDownTime() + ViewConfiguration.getLongPressTimeout());
        } else if (held && device == e.getDeviceId() && e.getAction() == KeyEvent.ACTION_UP) {
            if (!e.isCanceled() && !shown) {
                if (e.getEventTime() - e.getDownTime() >= ViewConfiguration.getLongPressTimeout())
                    show.run();
                else
                    performGlobalAction(GLOBAL_ACTION_HOME);
            }
            reset();
        }
        return true;
    }

    private void reset() {
        handler.removeCallbacks(show);
        held = false;
        shown = false;
    }

    @Override public void onAccessibilityEvent(AccessibilityEvent event) {}
    @Override public void onInterrupt() { reset(); }
    @Override public void onDestroy() {
        reset();
        super.onDestroy();
    }
}
