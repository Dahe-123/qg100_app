
## 是否发行为release版本
RLSVERS:=0
ifeq ($(rlsv), yes)
RLSVERS:=1
endif

##
## 缺省的目标机器的CPU体系结构
##
MACHINE:=arm

# 按CPU体系结构选择编译器
ifeq ($(MACHINE), arm)
	CC:=$(CROSS_COMPILE)gcc -std=c++11
	CXX:=$(CROSS_COMPILE)g++ -std=c++11
else
	CC:= gcc -std=c++11
	CXX:= g++ -std=c++11
endif

CXXDEFS:=
ifneq ($(PLATFORM), )
	CXXDEFS += -D$(PLATFORM)
endif
ifneq ($(PRJ698_HW_SPEC), )
	CXXDEFS += -D$(PRJ698_HW_SPEC)
endif
ifneq ($(PRJ698_AREA_SPEC), )
	CXXDEFS += -D$(PRJ698_AREA_SPEC)
endif

##
## 项目代码的根目录 
##
ifeq ($(PRJ698), )
	PRJ698 = ../../
endif

ROOT_OUTPUT				= $(PRJ698)/00_output/$(MACHINE)
ROOT_SENIOR_BUSINESS 	= $(PRJ698)/01_senior_business
ROOT_BASIC_BUSINESS 	= $(PRJ698)/02_basic_business
ROOT_BASIC_APP 			= $(PRJ698)/03_basic_app
ROOT_COMMON_LIBRARY 	= $(PRJ698)/04_common_library
ROOT_3RD_LIBRARY		= $(PRJ698)/05_3rd_sources
ROOT_DRIVE 				= $(PRJ698)/06_hal

INCLUDE_DRIVE 			= $(ROOT_DRIVE)/include
INCLUDE_COMMON_LIBRARY 	= $(ROOT_COMMON_LIBRARY)/include

ROOT_3rdLIB=$(ROOT_OUTPUT)/3rd

CXXFLAG = 

ifeq ($(CC), gcc)
	SQLITE3INC = $(ROOT_3RD_LIBRARY)/sqlite3
	SQLITE3LIB = -L$(ROOT_OUTPUT)/3rd -lsqlite3 
	CXXFLAG    = $(opmz698) $(CXXDEFS) -DSQLITE3DB_ON_ARM_ARCH
else
	SQLITE3INC = $(ROOT_3RD_LIBRARY)/sqlite3
	SQLITE3LIB = -L$(ROOT_OUTPUT)/3rd -lsqlite3 
	CXXFLAG    = $(opmz698) $(CXXDEFS) -DSQLITE3DB_ON_ARM_ARCH
endif

##
## DIRS: 由子项目维护的源文件目录列表（当make时，将自动搜索DIRS中的.c和.cpp文件，加入到编译源文件列表）
##
DIRS := $(shell find . -maxdepth 3 -type d)

FILES = $(foreach dir, $(DIRS), $(wildcard $(dir)/*.c*))
FILES := $(filter %.c %.cpp,$(FILES))
COBJS = $(patsubst %.c,%.o,$(FILES))
source = $(patsubst %.cpp,%.o,$(COBJS))

##
## HEADERS: 由子项目维护的头文件搜索路径列表（当make时，将按HEADERS声明的顺序查找#include声明的头文件）
##
HEADERS := $(GXXHEADERS) . $(ROOT_3RD_LIBRARY) $(INCLUDE_DRIVE) $(INCLUDE_COMMON_LIBRARY) 
HEADERS := $(foreach dir, $(HEADERS), $(shell find $(dir) -maxdepth 1 -type d))
HEADERS := $(foreach dir, $(HEADERS), $(addprefix -I,$(dir)))

## LIBS: 由子项目维护的.so动态库和.a静态库文件列表（当make时，将按LIBS的声明加载.so文件或.a文件）
ifeq ($(CC), gcc)
LIBS = -lstdc++ -L$(ROOT_OUTPUT)/lib
else
LIBS = -lstdc++ -L$(ROOT_OUTPUT)/lib
endif
WOPT = -Wl,--rpath=./:$(ROOT_OUTPUT)

##
## TARGET: 子项目make时生成的可执行文件名称
##
TARGET = libcjson.so

.PHONY:all  clean  install  debug  show  bsp

all:$(TARGET) 
	@echo ''
	@echo -e '\033[1;33m--------------------------------------------------------------------------------\033[0m'
	@echo -e '\033[1;32m Library\033[1;35m $(TARGET)\033[1;32m created (ARCH:$(MACHINE)). \033[0m'
	@echo -n -e '\033[1;32m Version \033[1;35m'
	@strings $(TARGET) | grep VERSION_C_DECLARED\ = | sed 's/^[^=]*=\ */v/' 
	@echo -e '\033[1;32m Then, you can: \033[0m'
	@echo -e '\033[1;36m cp ./$(TARGET) /media/datadisk/rootfs/home/lib/ \033[0m'
	@echo -e '\033[1;33m--------------------------------------------------------------------------------\033[0m'
$(TARGET): $(source) 
	@echo -e '  LD\t'$@
	@$(CXX)  -shared -fPIC -w -o $@ $^ $(WOPT) 
	@if [ $(RLSVERS) -gt 0 ]; then echo '  STRIP\t$@'; $(CROSS_COMPILE)strip $(TARGET); fi
%.o:%.c
	@echo -e '  CC\t'$^
	@$(CXX) -fPIC $(CXXFLAG) $(HEADERS) -o $@ -c $^
%.o:%.cpp
	@echo -e '  CC\t'$^
	@$(CXX) -fPIC $(CXXFLAG) $(HEADERS) -o $@ -c $^
clean:
	@echo -e '  RM\tclean'
	@$(RM)  *.o  $(TARGET) $(patsubst %,%/*.o,$(DIRS)) *.bak $(patsubst %,%/*.bak,$(DIRS)) 
cleanup:
	@echo -e '  RM\tcleanup'
	@$(RM)  *.o  $(TARGET) $(patsubst %,%/*.o,$(DIRS)) *.bak $(patsubst %,%/*.bak,$(DIRS)) $(ROOT_OUTPUT)/$(TARGET)
install:
	@echo -e '  COPY\t'$(TARGET)' TO '$(ROOT_OUTPUT)'/lib'
	@cp -u $(TARGET) $(ROOT_OUTPUT)/lib
	@echo -e '  COPY\t'$(TARGET)' TO '$(INSTALL_PATH)'/lib'
	@cp -u $(TARGET) $(INSTALL_PATH)/lib
bsp:$(TARGET)
	@echo -e '\033[1;33m--------------------------------------------------------------------------------\033[0m'
	@echo -e '\033[1;32m Library\033[1;35m $(TARGET)\033[1;32m created (ARCH:$(MACHINE)). \033[0m'
	@echo -n -e '\033[1;32m Version \033[1;35m'
	@strings $(TARGET) | grep VERSION_C_DECLARED\ = | sed 's/^[^=]*=\ */v/'
	@echo -n -e '\033[1;32m Size    \033[1;35m'
	@ls -lht $(TARGET) | awk '{print $$5}'
	@echo -e '\033[1;33m--------------------------------------------------------------------------------\033[0m'
	@echo -n -e '\033[1;36m'
	@echo -e '\033[1;32m Done. \033[0m'
debug:
	$(RM)  ../Debug
show:
	@echo ''
	@echo '$(CC) -c $(HEADERS) '
	@echo ''
	@echo $(FILES)
	@echo ''
	@echo $(COBJS)
	@echo ''
	@echo $(source)
	@echo ''

