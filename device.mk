#
# Copyright (C) 2026 The LineageOS Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

DEVICE_PATH := device/allwinner/eros-p1

# Overlays
DEVICE_PACKAGE_OVERLAYS += $(DEVICE_PATH)/overlay

# The vendor dump and ATV base already declare Leanback, USB, LAN and radios.
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.audio.output.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.audio.output.xml \
    frameworks/native/data/etc/android.hardware.hdmi.cec.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.hdmi.cec.xml

# Rootdir & Init scripts
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/rootdir/etc/fstab.sun50iw9p1:$(TARGET_COPY_OUT_RAMDISK)/fstab.sun50iw9p1 \
    $(DEVICE_PATH)/rootdir/etc/fstab.sun50iw9p1:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.sun50iw9p1 \
    $(DEVICE_PATH)/rootdir/etc/init.sun50iw9p1.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.sun50iw9p1.rc \
    $(DEVICE_PATH)/rootdir/etc/init.sun50iw9p1.usb.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.sun50iw9p1.usb.rc \
    $(DEVICE_PATH)/rootdir/etc/init.device.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.device.rc \
    $(DEVICE_PATH)/rootdir/etc/init.common.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.common.rc \
    $(DEVICE_PATH)/rootdir/etc/ueventd.sun50iw9p1.rc:$(TARGET_COPY_OUT_VENDOR)/ueventd.rc

# Audio and Media
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/configs/audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_configuration.xml \
    $(DEVICE_PATH)/configs/media_codecs.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs.xml \
    $(DEVICE_PATH)/configs/media_profiles_V1_0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_profiles_V1_0.xml

# Keylayout (IR Remote & Input)
PRODUCT_COPY_FILES += $(call find-copy-subdir-files,*.kl,$(DEVICE_PATH)/keylayout,$(TARGET_COPY_OUT_VENDOR)/usr/keylayout)

# System Properties
PRODUCT_PROPERTY_OVERRIDES += \
    ro.sf.lcd_density=320 \
    ro.product.model=X9 \
    ro.product.brand=Allwinner \
    ro.product.name=eros_p1 \
    ro.product.device=eros-p1 \
    ro.board.platform=cupid \
    ro.hardware=sun50iw9p1 \
    ro.hdmi.device_type=4 \
    ro.opengles.version=196610 \
    vendor.audio.output.active=AUDIO_CODEC,AUDIO_HDMI,AUDIO_SPDIF \
    vendor.audio.input.active=AUDIO_AC107 \
    persist.vendor.bluetooth_port=/dev/ttyS1 \
    ro.bt.bdaddr_path=/sys/class/addr_mgt/addr_bt \
    ro.frp.pst=/dev/block/by-name/frp \
    persist.sys.timezone=Asia/Kolkata \
    persist.vendor.usb0device=1 \
    wifi.interface=wlan0

PRODUCT_PACKAGES += x9_ir_tv
PRODUCT_PACKAGES += x9_display_margin
PRODUCT_PACKAGES += X9Display

# TV & Shipping API Level
PRODUCT_SHIPPING_API_LEVEL := 29
PRODUCT_SUPPORTS_CAMERA := false
USE_OEM_TV_APP := false
PRODUCT_SUPPORTS_TUNER := false

# Inherit Android TV Leanback packages
$(call inherit-product, device/google/atv/products/atv_base.mk)

# Inherit 2GB Dalvik heap configuration
$(call inherit-product, frameworks/native/build/phone-xhdpi-2048-dalvik-heap.mk)

# Inherit vendor proprietary blobs
$(call inherit-product, vendor/allwinner/eros-p1/eros_p1-vendor.mk)
