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

LOCAL_PATH := $(call my-dir)

ifneq ($(filter eros_p1 eros-p1 x9,$(TARGET_DEVICE)),)

include $(CLEAR_VARS)
LOCAL_MODULE := MiracastReceiver
LOCAL_MODULE_CLASS := APPS
LOCAL_MODULE_SUFFIX := $(COMMON_ANDROID_PACKAGE_SUFFIX)
LOCAL_PREBUILT_MODULE_FILE := vendor/allwinner/eros-p1/proprietary/app/MiracastReceiver/MiracastReceiver.apk
# The receiver shares android.uid.system.
LOCAL_CERTIFICATE := platform
LOCAL_MULTILIB := 32
LOCAL_DEX_PREOPT := false
include $(BUILD_PREBUILT)

include $(CLEAR_VARS)
LOCAL_MODULE := libawvp9HwAL
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MODULE_SUFFIX := .so
LOCAL_VENDOR_MODULE := true
LOCAL_MULTILIB := 32
LOCAL_STRIP_MODULE := false
LOCAL_CHECK_ELF_FILES := false
LOCAL_PREBUILT_MODULE_FILE := $(PRODUCT_OUT)/obj/X9_VP9/libawvp9HwAL.so
$(LOCAL_PREBUILT_MODULE_FILE): vendor/allwinner/eros-p1/proprietary/vendor/lib/libawvp9HwAL.so $(LOCAL_PATH)/patch-vp9.py
	@mkdir -p $(dir $@)
	python3 $(word 2,$^) $< $@
include $(BUILD_PREBUILT)

endif
