package org.lineageos.x9audio;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

public final class BootReceiver extends BroadcastReceiver {
    @Override public void onReceive(Context context, Intent intent) {
        if (Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())
                && BoostService.saved(context) != 0) {
            context.startForegroundService(new Intent(context, BoostService.class));
        }
    }
}
