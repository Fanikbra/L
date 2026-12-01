LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE    := GpsTest
LOCAL_SRC_FILES := main.cpp
LOCAL_LDLIBS    := -ldl
LOCAL_CPPFLAGS  := -std=c++17 -fno-exceptions -fno-rtti -fvisibility=hidden -O2
include $(BUILD_SHARED_LIBRARY)
