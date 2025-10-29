NDK_TOOLCHAIN_VERSION := clang3.1
APP_ABI := armeabi-v7a
APP_STL := stlport_static
APP_CFLAGS := -O2 -mcpu=cortex-a8 -mfpu=neon -mfloat-abi=softfp -fPIC -march=armv7-a -ffunction-sections -funwind-tables -fstack-protector -fno-short-enums -fno-exceptions