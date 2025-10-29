LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LIBSRC_PATH		:= LibSrc/

LOCAL_MODULE    := Grp
LOCAL_SRC_FILES := $(LIBSRC_PATH)JNIMain.cpp  $(LIBSRC_PATH)AndroidApp.cpp $(LIBSRC_PATH)aflOpenGL.cpp $(LIBSRC_PATH)afl3DBase.cpp $(LIBSRC_PATH)aflStd.cpp $(LIBSRC_PATH)aflOpenGLUnit.cpp $(LIBSRC_PATH)aflOpenGLWorld.cpp $(LIBSRC_PATH)aflOpenGLField.cpp $(LIBSRC_PATH)aflInput.cpp
LOCAL_SRC_FILES += NMain.cpp  Unit.cpp
LOCAL_LDLIBS:=-llog -lGLESv2 -lOpenSLES -landroid
LOCAL_CFLAGS    += -Wno-psabi -march=armv7-a  -mfpu=neon 
LOCAL_C_INCLUDES += ./jni/include

include $(BUILD_SHARED_LIBRARY)
