CROSS_COMPILE = /home/linux/rk3506/rk3506/prebuilts/gcc/linux-x86/arm/gcc-arm-10.3-2021.07-x86_64-arm-none-linux-gnueabihf/bin/arm-none-linux-gnueabihf-
CC=$(CROSS_COMPILE)gcc
CXX=$(CROSS_COMPILE)g++

CFLAGS= -DELPP_THREAD_SAFE -std=c++11 -Wall -MMD -MP \
        -I./include \
        -I./include/third_party \
        -I./include/third_party/cjson \
        -I./include/third_party/sqlite3 \
        -I./include/third_party/mosquitto

LDFLAGS=-L ./include/third_party/mosquitto \
        -L ./include/third_party/sqlite3 \
        -lmosquitto \
        -lsqlite3 \
        -lpthread \
        -Wl,--allow-shlib-undefined

# 手动列出所有源文件（避免重复）
CPP_SRC = $(shell find ./src -type f -name "*.cpp")
C_SRC = ./include/third_party/cjson/cJSON.c

# 合并源文件
ALL_SRC = $(CPP_SRC) $(C_SRC)
OBJS = $(patsubst %.cpp, %.o, $(CPP_SRC))
OBJS += $(patsubst %.c, %.o, $(C_SRC))

TARGET = sensorBridge
TARGET_PATH ?= /home/linux/rk3506/rk3506/device/rockchip/common/overlays/rootfs/custom-rootfs/usr/bin/
STR2STR_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../../../external/str2str/app/str2str/gcc)

.PHONY: all clean str2str

all : $(TARGET) str2str
	mkdir -p $(TARGET_PATH)
	cp ./$(TARGET) $(TARGET_PATH)

str2str:
	$(MAKE) -C $(STR2STR_DIR) CC="$(CROSS_COMPILE)gcc" CROSS_COMPILE="$(CROSS_COMPILE)" BINDIR="$(abspath $(TARGET_PATH))" install

$(TARGET): $(OBJS)
	$(CXX) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build complete: $(TARGET)"

%.o: %.cpp
	$(CXX) $(CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean :
	rm -f $(OBJS) $(TARGET)
	rm -f $(OBJS:.o=.d)
	rm -f $(TARGET_PATH)$(TARGET)
	@echo "Clean complete"

-include $(OBJS:.o=.d)
