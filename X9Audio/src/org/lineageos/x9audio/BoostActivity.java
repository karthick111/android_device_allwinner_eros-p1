package org.lineageos.x9audio;

import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

public final class BoostActivity extends Activity
        implements SharedPreferences.OnSharedPreferenceChangeListener {
    private final int[] levels = {0, 3, 6};
    private final Button[] rows = new Button[levels.length];

    private int dp(int n) {
        return Math.round(n * getResources().getDisplayMetrics().density);
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout menu = new LinearLayout(this);
        menu.setOrientation(LinearLayout.VERTICAL);
        menu.setGravity(Gravity.CENTER_VERTICAL);
        menu.setBackgroundColor(0xff101927);
        menu.setPadding(dp(80), dp(16), dp(80), dp(16));
        setContentView(menu);
        TextView title = new TextView(this);
        title.setText("Audio Boost");
        title.setTextSize(30);
        title.setTextColor(0xfff0f5ff);
        menu.addView(title);
        TextView hint = new TextView(this);
        hint.setText("Boosts mixed audio across apps. Choose a lower level if voices sound distorted.");
        hint.setTextSize(16);
        hint.setTextColor(0xffafbdd2);
        hint.setPadding(0, dp(8), 0, dp(12));
        menu.addView(hint);
        for (int i = 0; i < levels.length; i++) {
            int gain = levels[i];
            Button row = rows[i] = new Button(this);
            row.setAllCaps(false);
            row.setGravity(Gravity.CENTER_VERTICAL);
            row.setPadding(dp(20), 0, dp(20), 0);
            row.setTextSize(18);
            row.setOnFocusChangeListener((v, focused) -> render());
            row.setOnClickListener(v -> startService(new Intent(this, BoostService.class)
                    .putExtra(BoostService.KEY, gain)));
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, dp(52));
            lp.topMargin = dp(8);
            menu.addView(row, lp);
        }
        render();
        for (Button row : rows) if (row.isSelected()) row.requestFocus();
    }

    private void render() {
        int current = BoostService.saved(this);
        for (int i = 0; i < levels.length; i++) {
            Button row = rows[i];
            if (row == null) continue;
            boolean active = levels[i] == current;
            row.setSelected(active);
            String label = levels[i] == 0 ? "Off" : "+" + levels[i] + " dB";
            row.setText(label + (active ? "       ✓" : ""));
            row.setTextColor(row.hasFocus() ? 0xff101927 : 0xfff0f5ff);
            row.setBackgroundColor(row.hasFocus() ? 0xff76dcff : 0xff24334a);
        }
    }

    @Override public void onStart() {
        super.onStart();
        getSharedPreferences("audio", MODE_PRIVATE).registerOnSharedPreferenceChangeListener(this);
        render();
    }

    @Override public void onStop() {
        getSharedPreferences("audio", MODE_PRIVATE).unregisterOnSharedPreferenceChangeListener(this);
        super.onStop();
    }

    @Override public void onSharedPreferenceChanged(SharedPreferences prefs, String key) {
        render();
    }
}
