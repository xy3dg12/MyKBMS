
##############################################################################
# 根据传入参数配置变量
##############################################################################

!IFNDEF BOARDTYPECODE
BOARDTYPECODE = 0                    # 通用ID，用于调试
BOARDTYPE     = BOARDTYPE_NODEF
!ENDIF

!IF $(BOARDTYPECODE)==1
BOARDTYPE = BOARDTYPE_TP
!ENDIF
!IF $(BOARDTYPECODE)==2
BOARDTYPE = BOARDTYPE_NONE
!ENDIF
!IF $(BOARDTYPECODE)==3
BOARDTYPE = BOARDTYPE_MX
!ENDIF
!IF $(BOARDTYPECODE)==4
BOARDTYPE = BOARDTYPE_MX60
!ENDIF
!IF $(BOARDTYPECODE)==5
BOARDTYPE = BOARDTYPE_TP2
!ENDIF
!IF $(BOARDTYPECODE)==6
BOARDTYPE = BOARDTYPE_MX602
!ENDIF

!IFNDEF BOARDTYPE
!ERROR BOARDTYPE not define !!!
!ENDIF

!MESSAGE ******************************************************
!MESSAGE BOARDTYPE     = $(BOARDTYPE)
!MESSAGE BOARDTYPECODE = $(BOARDTYPECODE)
!MESSAGE ******************************************************

##############################################################################
# 系统命令和工具链
##############################################################################
RM        = del /s /q
CP        = copy

TOOLSPATH = C:\Keil\ARM\ARMCC\bin
CC        = $(TOOLSPATH)\armcc.exe
AS        = $(TOOLSPATH)\armasm.exe
AR        = $(TOOLSPATH)\armar.exe
LD        = $(TOOLSPATH)\armlink.exe
ELF2BIN   = $(TOOLSPATH)\fromelf.exe --bin -o
ELF2HEX   = $(TOOLSPATH)\fromelf.exe --i32 -o

##############################################################################
# 工具链选项
##############################################################################
AFLAG  = --cpu Cortex-M4.fp -g --apcs=interwork                             \
         --pd "__MICROLIB SETA 1"                                           \
         --pd "BOARDTYPECODE EQU $(BOARDTYPECODE)"                          \

CFLAG  = -c --cpu Cortex-M4.fp -D__MICROLIB -g -O0 --apcs=interwork --split_sections --c99 --reduce_paths  \
         -D$(BOARDTYPE)                 \
#         -DCONFIG_GPIO_AS_PINRESET      \
         -DCONFIG_NFCT_PINS_AS_GPIOS    \
         -DNRF52840_XXAA                \
         -DS140                         \
         -DSOFTDEVICE_PRESENT           \
         -DDEBUG_NRF                    \

RFLAGS = -r
LFLAGS = --cpu Cortex-M4.fp --library_type=microlib --strict --summary_stderr --info summarysizes   \
         --map --xref --callgraph --symbols --info sizes --info totals --info unused                \
         --info veneers                                                                             \
         --list "$(TARGET).map" --scatter "link.sct"

INCPATH  =  -I C:\Keil\ARM\RV31\INC
INCPATH  =  $(INCPATH) -I C:\Keil\ARM\CMSIS\Include
INCPATH  =  $(INCPATH) -I $(ROOTDIR)
include    <$(ROOTDIR)/incfolderlist.txt>

