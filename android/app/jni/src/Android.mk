LOCAL_PATH := $(call my-dir)
PROJECT_ROOT := $(abspath $(LOCAL_PATH)/../../../..)
include $(CLEAR_VARS)
LOCAL_MODULE := main
LOCAL_C_INCLUDES := $(PROJECT_ROOT)/core $(PROJECT_ROOT)/generated $(PROJECT_ROOT)/third_party/imgui $(PROJECT_ROOT)/third_party/imgui/backends $(LOCAL_PATH)/../SDL/include
LOCAL_CPPFLAGS := -std=c++17 -fexceptions -frtti -DNDEBUG -DNST_NO_ZLIB -ffunction-sections -fdata-sections -fno-strict-aliasing
LOCAL_SRC_FILES := $(PROJECT_ROOT)/src/Game.cpp $(PROJECT_ROOT)/src/Play.cpp $(PROJECT_ROOT)/generated/Island.cpp \
    $(wildcard $(PROJECT_ROOT)/core/*.cpp) \
    $(wildcard $(PROJECT_ROOT)/third_party/imgui/*.cpp) \
    $(PROJECT_ROOT)/third_party/imgui/backends/imgui_impl_sdl2.cpp \
    $(PROJECT_ROOT)/third_party/imgui/backends/imgui_impl_sdlrenderer2.cpp
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -llog -landroid -lGLESv2
LOCAL_SHORT_COMMANDS := true
include $(BUILD_SHARED_LIBRARY)
