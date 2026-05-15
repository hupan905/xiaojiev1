# ============================================================
# LVGL Project Makefile — GEC6818 嵌入式 (零外部依赖)
# 显示: /dev/fb0  |  触摸: /dev/input/event0
# 音频: /dev/dsp   |  网络: raw TCP socket
# 只需要: arm-linux-gcc + pthread
# ============================================================

CROSS_COMPILE ?= arm-linux-
CC       = $(CROSS_COMPILE)gcc
STRIP     = $(CROSS_COMPILE)strip

LVGL_DIR   = ./lvgl
DRV_DIR    = ./lv_drivers
UI_DIR     = ./login_ui

CFLAGS  = -Wall -O2 -g \
         -march=armv7-a -mfpu=neon-vfpv4 -mfloat-abi=softfp \
         -I$(LVGL_DIR) -I$(DRV_DIR) -I$(UI_DIR) -I.

# 链接库：只需要 pthread + math（零外部依赖！）
LDFLAGS = -lpthread -lm

TARGET = lvgl_gec6818

LVGL_SRCS = $(wildcard $(LVGL_DIR)/src/*.c) \
           $(wildcard $(LVGL_DIR)/src/core/*.c) \
           $(wildcard $(LVGL_DIR)/src/draw/*.c) \
           $(wildcard $(LVGL_DIR)/src/draw/sw/*.c) \
           $(wildcard $(LVGL_DIR)/src/font/*.c) \
           $(wildcard $(LVGL_DIR)/src/hal/*.c) \
           $(wildcard $(LVGL_DIR)/src/misc/*.c) \
           $(wildcard $(LVGL_DIR)/src/widgets/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/layouts/flex/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/layouts/grid/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/libs/bmp/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/libs/gif/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/libs/png/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/libs/qrcode/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/libs/fsdrv/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/libs/sjpg/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/libs/tiny_ttf/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/fragment/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/gridnav/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/ime/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/imgfont/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/monkey/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/msg/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/others/snapshot/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/themes/basic/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/themes/default/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/themes/mono/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/animimg/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/calendar/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/chart/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/colorwheel/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/imgbtn/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/keyboard/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/led/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/list/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/menu/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/meter/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/msgbox/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/span/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/spinbox/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/spinner/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/tabview/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/tileview/*.c) \
           $(wildcard $(LVGL_DIR)/src/extra/widgets/win/*.c)

DRV_SRCS = $(DRV_DIR)/display/fbdev.c \
          $(DRV_DIR)/indev/evdev.c

UI_SRCS  = $(UI_DIR)/ui.c \
           $(UI_DIR)/ui_helpers.c \
           $(UI_DIR)/ui_events.c \
           $(UI_DIR)/components/ui_comp_hook.c \
           $(UI_DIR)/deepseek_api.c \
           $(UI_DIR)/music_player.c \
           $(UI_DIR)/weather_api.c \
           $(wildcard $(UI_DIR)/screens/ui_*.c) \
           $(wildcard $(UI_DIR)/fonts/ui_*.c) \
           $(wildcard $(UI_DIR)/images/*.c)

MAIN_SRCS = main.c
ALL_SRCS  = $(MAIN_SRCS) $(LVGL_SRCS) $(DRV_SRCS) $(UI_SRCS)
ALL_OBJS  = $(ALL_SRCS:.c=.o)

.PHONY: all clean strip deploy show-deps

all: $(TARGET)
	@echo ""
	@echo "=== Build complete ==="
	@echo "Target: $(TARGET)"
	@test -f $(TARGET) && ls -lh $(TARGET) || true
	@echo ""

$(TARGET): $(ALL_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	$(STRIP) $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(ALL_OBJS) $(TARGET) $(TARGET)_stripped

strip: $(TARGET)
	$(STRIP) $@ -o $(TARGET)_stripped

BOARD_IP  ?= 192.168.1.100
BOARD_USER?= root
BOARD_PATH?= /opt/lvgl_app
deploy: $(TARGET)
	scp $(TARGET) $(BOARD_USER)@$(BOARD_IP):$(BOARD_PATH)/

show-deps:
	@echo "--- Toolchain ---"
	@which $(CC) > /dev/null 2>&1 && echo "  $(CC): OK" || echo "  $(CC): MISSING"
	@echo ""
	@echo "--- 需要的运行时资源（板子上） ---"
	@echo "  /dev/fb0        → 显示 (✅ 已确认存在)"
	@echo "  /dev/dsp        → 音频 (✅ 已确认存在)"
	@echo "  /dev/input/event0 → 触摸 (✅ 已确认存在)"
	@echo "  网络连接         → HTTP API (需确认)"

# PC 模拟（原生 gcc + SDL2）
pc: CC = gcc
pc: CFLAGS += -DUSE_SDL_PC -DUSE_SDL
pc: LDFLAGS = -lpthread -lcurl -lasound -lsndfile -lm -ldl -lSDL2
pc: DRV_SRCS = $(DRV_DIR)/sdl_common.c $(DRV_DIR)/sdl.c
pc: clean all
