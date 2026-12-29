package org.lineageos.x9recents;

import android.accessibilityservice.AccessibilityService;
import android.content.Intent;
import android.view.KeyEvent;
import android.view.accessibility.AccessibilityEvent;

public final class Shortcut extends AccessibilityService {
    private final android.os.Handler handler = new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable show = () -> startActivity(new Intent(this, Switcher.class)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP));
    private long lastUp;
    private int device;
    private boolean consume;

    @Override protected boolean onKeyEvent(KeyEvent e) {
        if (e.getKeyCode() != KeyEvent.KEYCODE_HOME) {
            if (e.getAction() == KeyEvent.ACTION_DOWN) lastUp = 0;
            return false;
        }
        if (e.getAction() == KeyEvent.ACTION_DOWN && e.getRepeatCount() == 0) {
            consume = lastUp != 0 && device == e.getDeviceId()
                    && e.getEventTime() - lastUp <= 380;
            lastUp = 0;
            handler.removeCallbacks(show);
            // The first Home press still goes to Android. Allow its delayed
            // launcher dispatch to finish before presenting the task list.
            if (consume) handler.postDelayed(show, 320);
        }
        boolean handled = consume;
        if (e.getAction() == KeyEvent.ACTION_UP) {
            if (!consume && !e.isCanceled() && e.getEventTime() - e.getDownTime() < 450) {
                lastUp = e.getEventTime();
                device = e.getDeviceId();
            }
            consume = false;
        }
        return handled;
    }

    @Override public void onAccessibilityEvent(AccessibilityEvent event) {}
    @Override public void onInterrupt() { handler.removeCallbacks(show); lastUp = 0; consume = false; }
}
