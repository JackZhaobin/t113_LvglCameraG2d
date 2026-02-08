# 编译器
#CC := gcc
#CC := arm-openwrt-linux-gcc
CC := arm-openwrt-linux-g++
# 编译选项
CFLAGS := -Wall -O2
#CFLAGS := -Wall -O0 -g3
LDFLAGS := -lm -lpthread

# 顶层目录
ROOT_DIR := $(shell pwd)
# 源文件目录
SRC_DIR := $(ROOT_DIR)/src
# 头文件目录
INC_DIR += $(ROOT_DIR)/include
# 对象文件目录
OBJ_DIR := $(ROOT_DIR)/obj
# 最终生成的可执行文件
#BIN := $(ROOT_DIR)/lvgl_app
#BIN := $(ROOT_DIR)/lvgl_app_argb_0302v02
#BIN := $(ROOT_DIR)/lvgl_app_dvp_0323v02
#BIN := $(ROOT_DIR)/lvgl_app_dvp_04223v01
#BIN := $(ROOT_DIR)/lvgl_app_dvp_0426v09
#BIN := $(ROOT_DIR)/lvgl_app_usb_0506v01
#BIN := $(ROOT_DIR)/lvgl_app_dvp_0510v01  ok
#BIN := $(ROOT_DIR)/lvgl_app_bld_0511v03
#BIN := $(ROOT_DIR)/lvgl_app_bld_0525v16
#BIN := $(ROOT_DIR)/lvgl_app_videosync_0817v08

#BIN := $(ROOT_DIR)/lvgl_app_videosync_0831v10
#BIN := $(ROOT_DIR)/lvgl_app_videosync_0831v13
#BIN := $(ROOT_DIR)/lvgl_app_videosync_0831v14
#BIN := $(ROOT_DIR)/lvgl_app_videosync_0907v05
#BIN := $(ROOT_DIR)/lvgl_app_videosync_0907v06_
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1102v03
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1102v04_only_dvp
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1102v06_dvp_and_usb_donot_show
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1104v03_lvgl_local_argb
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1109v04_lvgl_only_show_1s
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1130v06_lvgl_only_static_argb
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1130v08_not_lvgl
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1130v10_lvgl
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1130v12_lvgl_tcon_and_encoder
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1221v01_lvgl_tcon_jpeg
BIN := $(ROOT_DIR)/lvgl_app_videosync_1228v02_lvgl_tcon_yuv
#BIN := $(ROOT_DIR)/lvgl_app_videosync_1109v02_lvgl_local_argb_100_show


##################
#添加lib目录
LIB_DIR := $(ROOT_DIR)/lib



#CFLAGS += -O3 -fPIC -g0 -fpermissive -std=c++11 -Wall -Wshadow -Wundef -Wmissing-prototypes -Wno-discarded-qualifiers -Wall -Wextra -Wno-unused-function -Wno-error=strict-prototypes -Wpointer-arith -fno-strict-aliasing -Wno-error=cpp -Wuninitialized -Wmaybe-uninitialized -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wno-cast-qual -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wformat-security -Wno-ignored-qualifiers -Wno-error=pedantic -Wno-sign-compare -Wno-error=missing-prototypes -Wdouble-promotion -Wclobbered -Wdeprecated -Wempty-body -Wtype-limits -Wshift-negative-value -Wstack-usage=2048 -Wno-unused-value -Wno-unused-parameter -Wno-missing-field-initializers -Wuninitialized -Wmaybe-uninitialized -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wpointer-arith -Wno-cast-qual -Wmissing-prototypes -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wno-discarded-qualifiers -Wformat-security -Wno-ignored-qualifiers -Wno-sign-compare
#CFLAGS += -O0 -fPIC -g3 -fpermissive -std=c++11 -Wall -Wshadow -Wundef -Wmissing-prototypes -Wno-discarded-qualifiers -Wall -Wextra -Wno-unused-function -Wno-error=strict-prototypes -Wpointer-arith -fno-strict-aliasing -Wno-error=cpp -Wuninitialized -Wmaybe-uninitialized -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wno-cast-qual -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wformat-security -Wno-ignored-qualifiers -Wno-error=pedantic -Wno-sign-compare -Wno-error=missing-prototypes -Wdouble-promotion -Wclobbered -Wdeprecated -Wempty-body -Wtype-limits -Wshift-negative-value -Wstack-usage=2048 -Wno-unused-value -Wno-unused-parameter -Wno-missing-field-initializers -Wuninitialized -Wmaybe-uninitialized -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wpointer-arith -Wno-cast-qual -Wmissing-prototypes -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wno-discarded-qualifiers -Wformat-security -Wno-ignored-qualifiers -Wno-sign-compare
CFLAGS += -O2 -fPIC -fpermissive -std=c++11 -Wall -Wshadow -Wundef -Wmissing-prototypes -Wno-discarded-qualifiers -Wall -Wextra -Wno-unused-function -Wno-error=strict-prototypes -Wpointer-arith -fno-strict-aliasing -Wno-error=cpp -Wuninitialized -Wmaybe-uninitialized -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wno-cast-qual -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wformat-security -Wno-ignored-qualifiers -Wno-error=pedantic -Wno-sign-compare -Wno-error=missing-prototypes -Wdouble-promotion -Wclobbered -Wdeprecated -Wempty-body -Wtype-limits -Wshift-negative-value -Wstack-usage=2048 -Wno-unused-value -Wno-unused-parameter -Wno-missing-field-initializers -Wuninitialized -Wmaybe-uninitialized -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wpointer-arith -Wno-cast-qual -Wmissing-prototypes -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wno-discarded-qualifiers -Wformat-security -Wno-ignored-qualifiers -Wno-sign-compare

INC_DIR += $(LIB_DIR)/lvgl8.1/include 
INC_DIR += $(ROOT_DIR)/include/misc 
INC_DIR += $(ROOT_DIR)/include/module  
INC_DIR += $(ROOT_DIR)/include/thread
INC_DIR += $(LIB_DIR)/zlog/include
INC_DIR += $(LIB_DIR)/g2d/include
INC_DIR += $(LIB_DIR)/usbCamera/include
INC_DIR += $(LIB_DIR)/dvpCamera/include

#hzhy 20250514
STAGING_DIR := /home/meetyoo/t113/Tina-Linux/out/t113-bingpi_m2/staging_dir/target
INC_DIR += $(STAGING_DIR)/usr/include/allwinner/include 
INC_DIR += $(STAGING_DIR)/usr/include/allwinner

LDFLAGS := -L$(LIB_DIR)/lvgl8.1/lib -llvgl
LDFLAGS += -L$(LIB_DIR)/zlog/lib -lzlog
LDFLAGS += -L$(LIB_DIR)/usbCamera/library/armLinux -lhpr -lHCUSBSDK 

#hzhy add 20250514
LDFLAGS += -L$(STAGING_DIR)/usr/lib -lvencoder -lMemAdapter -lpthread -ldl -lm
#######################

# 查找所有的 .c 文件（支持子目录）
#SRCS := $(shell find $(SRC_DIR) -name "*.c")
SRCS := $(shell find $(SRC_DIR) -name "*.cpp")
# 将源文件 (.c) 转为目标文件 (.o)
OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

# 包含头文件的路径
CPPFLAGS := $(addprefix -I, $(INC_DIR))

$(info INC_DIR= $(INC_DIR))
$(info CPPFLAGS= $(CPPFLAGS))

# 默认目标
all: create_dirs $(BIN)

# 链接目标文件生成可执行文件
$(BIN): $(OBJS)
	@echo "Linking: $@"
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

# 编译每个 .c 文件到 .o 文件
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@echo "Compiling: $<"
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# 创建必要的目录
create_dirs:
	@mkdir -p $(OBJ_DIR)

# 清理生成的文件
clean:
	@echo "Cleaning..."
	@rm -rf $(OBJ_DIR) $(BIN)

# 显示源文件和对象文件（用于调试）
print:
	@echo "Source Files: $(SRCS)"
	@echo "Object Files: $(OBJS)"
