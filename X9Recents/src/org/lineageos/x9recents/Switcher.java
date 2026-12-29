package org.lineageos.x9recents;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.text.TextUtils;
import android.util.Log;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.widget.HorizontalScrollView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;
import java.util.ArrayList;
import java.util.List;

public final class Switcher extends Activity {
    private final List<Integer> tasks = new ArrayList<>();
    private LinearLayout row;
    private HorizontalScrollView rail;
    private TextView hint;
    private int index;
    private int step;

    private int dp(int n) { return Math.round(n * getResources().getDisplayMetrics().density); }

    private TextView label(int res, int size, int color) {
        TextView t = new TextView(this);
        if (res != 0) t.setText(res);
        t.setTextSize(size);
        t.setTextColor(color);
        t.setGravity(Gravity.CENTER);
        return t;
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setBackgroundColor(0xff0a1622);
        root.addView(label(R.string.name, 30, 0xfff2f8ff));
        rail = new HorizontalScrollView(this);
        rail.setHorizontalScrollBarEnabled(false);
        rail.setFocusable(false);
        row = new LinearLayout(this);
        row.setGravity(Gravity.CENTER_VERTICAL);
        step = dp(190);
        int pad = Math.max(dp(16), (getResources().getDisplayMetrics().widthPixels - step) / 2);
        row.setPadding(pad, 0, pad, 0);
        rail.addView(row);
        root.addView(rail, -1, dp(212));
        hint = label(R.string.hint, 17, 0xffbad0e0);
        root.addView(hint);
        setContentView(root);
        refresh();
    }

    @Override protected void onNewIntent(Intent i) {
        super.onNewIntent(i);
        index = 0;
        refresh();
    }

    @SuppressWarnings("deprecation")
    private void refresh() {
        tasks.clear();
        row.removeAllViews();
        PackageManager pm = getPackageManager();
        Intent home = new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME);
        android.content.ComponentName launcher = home.resolveActivity(pm);
        for (ActivityManager.RecentTaskInfo task :
                getSystemService(ActivityManager.class).getRecentTasks(40, 0)) {
            if (task.baseIntent == null || task.baseIntent.getComponent() == null ||
                    task.persistentId < 0 || task.baseIntent.hasCategory(Intent.CATEGORY_HOME)) continue;
            String pkg = task.baseIntent.getComponent().getPackageName();
            if (pkg.equals(getPackageName()) || pkg.equals("com.android.systemui") ||
                    launcher != null &&
                    pkg.equals(launcher.getPackageName())) continue;
            try {
                ApplicationInfo app = pm.getApplicationInfo(pkg, 0);
                if (!app.enabled) continue;
                LinearLayout card = new LinearLayout(this);
                card.setGravity(Gravity.CENTER);
                card.setOrientation(LinearLayout.VERTICAL);
                ImageView icon = new ImageView(this);
                icon.setImageDrawable(app.loadIcon(pm));
                card.addView(icon, dp(68), dp(68));
                TextView name = label(0, 16, 0xffffffff);
                name.setSingleLine();
                name.setEllipsize(TextUtils.TruncateAt.END);
                name.setPadding(dp(8), dp(12), dp(8), 0);
                name.setText(app.loadLabel(pm));
                card.addView(name, -1, -2);
                LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(step - dp(16), dp(150));
                lp.setMargins(dp(8), 0, dp(8), 0);
                int pos = tasks.size();
                card.setOnClickListener(v -> { index = pos; activate(false); });
                row.addView(card, lp);
                tasks.add(task.persistentId);
            } catch (PackageManager.NameNotFoundException ignored) {}
        }
        index = Math.max(0, Math.min(index, tasks.size() - 1));
        hint.setText(tasks.isEmpty() ? R.string.empty : R.string.hint);
        highlight();
    }

    private void highlight() {
        for (int i = 0; i < tasks.size(); i++) {
            View card = row.getChildAt(i);
            boolean on = i == index;
            GradientDrawable bg = new GradientDrawable();
            bg.setCornerRadius(dp(14));
            bg.setColor(on ? 0xff18565d : 0xff1c3042);
            if (on) bg.setStroke(dp(3), 0xff68edda);
            card.setBackground(bg);
            card.setSelected(on);
            card.setAlpha(on ? 1f : .74f);
        }
        rail.post(() -> rail.scrollTo(index * step, 0));
    }

    private void activate(boolean dismiss) {
        if (tasks.isEmpty()) return;
        int id = tasks.get(index);
        try {
            // Android 10 platform APIs, also callable in the standalone platform-signed build.
            Object service = Class.forName("android.app.ActivityTaskManager")
                    .getMethod("getService").invoke(null);
            Class<?> api = Class.forName("android.app.IActivityTaskManager");
            if (dismiss) {
                if (!(Boolean) api.getMethod("removeTask", int.class).invoke(service, id))
                    throw new IllegalStateException("Task already removed");
                refresh();
            } else {
                int result = (Integer) api.getMethod("startActivityFromRecents", int.class,
                        Bundle.class).invoke(service, id, null);
                if (result < 0) throw new IllegalStateException("Start result " + result);
                finish();
            }
        } catch (ReflectiveOperationException | RuntimeException e) {
            Log.w("X9Recents", "Task action failed", e);
            Toast.makeText(this, R.string.failed, Toast.LENGTH_SHORT).show();
            refresh();
        }
    }

    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        boolean down = e.getAction() == KeyEvent.ACTION_DOWN;
        switch (e.getKeyCode()) {
            case KeyEvent.KEYCODE_DPAD_LEFT:
            case KeyEvent.KEYCODE_DPAD_RIGHT:
                if (down && !tasks.isEmpty()) {
                    int delta = e.getKeyCode() == KeyEvent.KEYCODE_DPAD_LEFT ? -1 : 1;
                    index = Math.max(0, Math.min(tasks.size() - 1, index + delta));
                    highlight();
                }
                return true;
            case KeyEvent.KEYCODE_DPAD_UP:
            case KeyEvent.KEYCODE_DPAD_DOWN:
                if (down && e.getRepeatCount() == 0)
                    activate(true);
                return true;
            case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_ENTER:
                if (down && e.getRepeatCount() == 0)
                    activate(false);
                return true;
            default: return super.dispatchKeyEvent(e);
        }
    }
}
