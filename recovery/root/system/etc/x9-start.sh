#!/system/bin/sh
export PATH=/system/bin:/sbin
exec >/tmp/x9-nav.log 2>&1
cp /system/etc/x9-map /tmp/x9-map || exit 1
for i in 1 2 3 4 5 6 7 8 9 10; do
    if [ -c /dev/uinput ] && [ -c /dev/input/event1 ] && [ -c /dev/graphics/fb0 ] && [ -f /tmp/recovery.log ]; then
        break
    fi
    sleep 1
done
exec /system/bin/x9-nav --nav
