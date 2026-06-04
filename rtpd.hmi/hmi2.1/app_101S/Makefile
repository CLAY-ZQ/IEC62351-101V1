# make file

.EXPORT_ALL_VARIABLES:
GCCDIR   = C:\Xilinx\SDK\2015.2\gnu\arm\nt\bin
PREX     = $(GCCDIR)/arm-xilinx-linux-gnueabi
AR       = $(PREX)-ar
CC       = $(PREX)-gcc

DIR_SYS  = ../../../rtpd.sys.src
DIR_SRC  = ./src
DIR_OBJ  = ./obj
DIR_LIB  = ./lib
DIR_INC  = ./inc
DIR_LIB_SYS = C:\Xilinx\SDK\2015.2\gnu\arm\nt\arm-xilinx-linux-gnueabi\libc\usr\lib
DIR_COM_APP_SRC = $(DIR_SRC)/../../com_app
DIR_COM_PLAT_SRC = $(DIR_SRC)/../../com_plat/SRC
#================================================================
# USER difine INC
INC =  -I$(DIR_INC)   
INC += -I ../com_plat/INC -I ../com_app -I $(DIR_LIB)
INC += -I $(DIR_SYS)/sys-inc -I $(DIR_SYS)/common_zynq_arm/inc -I $(DIR_SYS)/common_mpc5200/include

#================================================================
# USER difine CFLAGS
CFLAGS_USER =

# Compile CFLAGS
CFLAGS  = -mcpu=cortex-a9 -Wall -Os -Dlinux -DLINUX -D__linux__ -Dunix -fno-builtin
CFLAGS += -DEMBED -D OMAP_CPU_TYPE -D DRA62X_CPU_TYPE -fno-strict-aliasing

#================================================================
# PREREQUSITE for all objs define
COMPILE_PREREQUSITE_FOR_ALL =./inc/*.h \
                             ../com_plat/INC/*.h \
                             $(DIR_SYS)/sys-inc/*.h \
                             $(DIR_SYS)/common_zynq_arm/inc/*.h \
                             $(DIR_SYS)/common_mpc5200/include/*.h

# LDFLAGS = -lpthread -lsqlite3 -lm -ldl
LDFLAGS = -lpthread -lm -ldl

EXEC    = $(DIR_SYS)/common_zynq_arm/binary/comm101S

SRC_APP =   $(DIR_COM_APP_SRC)/FuncNorm.c\
			$(DIR_COM_APP_SRC)/FuncClock.c\
			$(DIR_COM_APP_SRC)/cJSON.c\
			$(DIR_COM_APP_SRC)/FuncSem.c\
			$(DIR_COM_APP_SRC)/FuncUdp.c\
			$(DIR_COM_APP_SRC)/FuncTcp.c\
			$(DIR_COM_APP_SRC)/stateMachine.c\
			$(DIR_COM_APP_SRC)/QueueTag.c\
			$(DIR_COM_PLAT_SRC)/HMISub.c\
			$(DIR_COM_PLAT_SRC)/FaultInfo.c\
			$(DIR_COM_APP_SRC)/log.c\
			$(DIR_SRC)/AppInit.c\
			$(DIR_SRC)/uart.c\
			$(DIR_SRC)/ModDataManage_60870.c\
			$(DIR_SRC)/ModProtocal_101S.c\
			$(DIR_SRC)/ModBackDoor.c \
			$(DIR_SRC)/print_hex.c \
			$(DIR_SRC)/_security.c \
			$(DIR_SRC)/timer.c \
			
          	
OBJ_APP  = $(subst $(DIR_SRC), $(DIR_OBJ), $(SRC_APP))
OBJ_APP := $(OBJ_APP:.c=.o)

LIB_PLAT = $(DIR_LIB_SYS)/libxml2.a \
					$(DIR_SYS)/common_zynq_arm/lib/SRAMManager.lib \
          $(DIR_SYS)/common_zynq_arm/lib/otherslave.lib

OPENSSL = 	$(DIR_LIB)/libssl.a \
			$(DIR_LIB)/libcrypto.a


all: $(EXEC)

$(EXEC) : $(OBJ_APP) $(LIB_PLAT) $(OPENSSL)
	cp ./dev_cfg.ini ../../../rtpd.sys.src/common_zynq_arm/binary
	cp ./cfg.db ../../../rtpd.sys.src/common_zynq_arm/binary
	$(CC) -o $(EXEC) $^ $(LDFLAGS)

$(DIR_OBJ)/%.o:$(DIR_SRC)/%.c
	$(RM) $@ 
	$(CC) $(CFLAGS) $(INC) -c $^ -o $@

clean:
	rm -f $(DIR_OBJ)/*.o
	rm -f $(DIR_COM_APP_SRC)/*.o
	rm -f $(DIR_COM_PLAT_SRC)/*.o
	rm -f $(EXEC) 
