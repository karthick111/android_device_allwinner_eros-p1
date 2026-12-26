# Allwinner eros-p1 X9 recovery

This Android 11 TeamWin device tree builds the FE01 IR remote helper as a static ARM binary. Use this tree at device/allwinner/eros-p1 and build with the standard TeamWin sources. The build needs no external UI patch or post-build repack.

~~~sh
source build/envsetup.sh
lunch twrp_x9-eng
m recoveryimage
python3 device/allwinner/eros-p1/tools/check_ir.py out/target/product/eros-p1/recovery.img
~~~

The landscape XML is adapted from TeamWin android_bootable_recovery revision 8bd48201c3ed825a0acecc0e6dcf125449ab1ec2. The device overlays replace only the XML, retaining the common TeamWin fonts and graphics. Update the map and XML together for the 1280x720 framebuffer. The init service uses the privileged userdebug recovery domain to read sunxi-ir and create virtual input devices. It runs only in recovery. Android init uses recovery.fstab for misc while TWRP uses system/etc/twrp.fstab.

## Remote

Use arrows and OK for navigation and Mouse to switch to pointer mode. The first arrow in a submenu focuses a control. Back and Home follow page bindings. Terminal includes a keyboard grid. Screen timeout and the bottom navigation bar are disabled.

## Wipe confirmations

On Wipe or Advanced Wipe, focus the slider at the right. OK arms it for eight seconds. Tap Right three separate times until the confirmation bar appears. A final OK sends the stock swipe and can erase data immediately. Back cancels the armed sequence. Held arrows do not count. Ordinary mouse and touch gestures retain their normal TWRP behavior.

Test the guard offline with a host C compiler. Never confirm a wipe for navigation testing.

~~~sh
cc tools/test_wipe.c -o /tmp/x9-test-wipe
/tmp/x9-test-wipe
~~~

## Recovery AVB

The standalone 32 MiB recovery uses the public AOSP RSA-4096 development key.
Anyone can sign with this key. Verification against it checks packaging and
does not establish OEM trust or guarantee bootloader acceptance. The recovery
build does not require flashing a replacement vbmeta partition.

From the initialized TWRP build environment, keep the filename `recovery.img`
when verifying the recovery descriptor.

```sh
avbtool verify_image --image out/target/product/eros-p1/recovery.img --key external/avb/test/data/testkey_rsa4096.pem
```
