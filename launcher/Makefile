ARCHS = arm64 arm64e
TARGET = iphone:clang:latest:15.0
include $(THEOS)/makefiles/common.mk
APPLICATION_NAME = FFLauncher
FFLauncher_FILES = main.m AppDelegate.m
FFLauncher_FRAMEWORKS = UIKit Foundation CoreFoundation
FFLauncher_CFLAGS = -fobjc-arc
include $(THEOS_MAKE_PATH)/application.mk
