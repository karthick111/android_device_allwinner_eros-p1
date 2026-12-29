package org.lineageos.x9audio;

import android.app.*;
import android.content.Context;
import android.content.Intent;
import android.media.audiofx.LoudnessEnhancer;
import android.os.IBinder;
import android.util.Log;
import android.widget.Toast;

public final class BoostService extends Service {
    static final String KEY = "gain";
    private LoudnessEnhancer effect;

    static int saved(Context context) {
        return context.getSharedPreferences("audio", MODE_PRIVATE).getInt(KEY, 0);
    }

    private void save(int gain) {
        getSharedPreferences("audio", MODE_PRIVATE).edit().putInt(KEY, gain).apply();
    }

    @Override public int onStartCommand(Intent intent, int flags, int id) {
        int gain = intent == null ? saved(this) : intent.getIntExtra(KEY, saved(this));
        if (gain != 3 && gain != 6) {
            stopBoost(id);
            return START_NOT_STICKY;
        }
        NotificationManager nm = getSystemService(NotificationManager.class);
        nm.createNotificationChannel(new NotificationChannel("boost", "Audio Boost",
                NotificationManager.IMPORTANCE_LOW));
        PendingIntent settings = PendingIntent.getActivity(this, 0,
                new Intent(this, BoostActivity.class), PendingIntent.FLAG_IMMUTABLE);
        startForeground(1, new Notification.Builder(this, "boost")
                .setSmallIcon(android.R.drawable.ic_lock_silent_mode_off)
                .setContentTitle("Audio Boost  +" + gain + " dB")
                .setContentIntent(settings).setOngoing(true).build());
        try {
            // Session zero follows the X9 mixer across player and track changes.
            if (effect == null) {
                effect = new LoudnessEnhancer(0);
                if (!effect.hasControl() || effect.getEnabled() || effect.getTargetGain() != 0) {
                    effect.release();
                    effect = null;
                    throw new IllegalStateException("Output effect already in use");
                }
            }
            effect.setTargetGain(gain * 100);
            if (effect.setEnabled(true) != 0 || !effect.getEnabled()
                    || effect.getTargetGain() != gain * 100) {
                throw new IllegalStateException("Gain was not applied");
            }
            save(gain);
            return START_STICKY;
        } catch (RuntimeException e) {
            Log.e("X9Audio", "Cannot apply boost", e);
            Toast.makeText(this, "Audio Boost unavailable", Toast.LENGTH_LONG).show();
            stopBoost(id);
            return START_NOT_STICKY;
        }
    }

    private void stopBoost(int id) {
        release();
        save(0);
        stopForeground(true);
        stopSelf(id);
    }

    private void release() {
        if (effect == null) return;
        try {
            if (effect.hasControl()) {
                effect.setEnabled(false);
                effect.setTargetGain(0);
            }
        } catch (RuntimeException e) {
            Log.w("X9Audio", "Output effect disconnected", e);
        } finally {
            effect.release();
            effect = null;
        }
    }

    @Override public void onDestroy() {
        release();
        super.onDestroy();
    }

    @Override public IBinder onBind(Intent intent) { return null; }
}
