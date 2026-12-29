APP_STL := c++_shared
APP_ABI := arm64-v8a x86_64
APP_PLATFORM := android-23
APP_LDFLAGS += -Wl,-z,max-page-size=16384
