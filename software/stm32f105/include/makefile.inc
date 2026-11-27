#
# Operating System and Developing system specific macros
#
RM        = del /s /q
CP        = copy

TOOLSPATH = C:\Keil\ARM\ARMCC\bin
CC        = $(TOOLSPATH)\armcc.exe
AS        = $(TOOLSPATH)\armasm.exe
AR        = $(TOOLSPATH)\armar.exe
LD        = $(TOOLSPATH)\armlink.exe
ELF2BIN   = $(TOOLSPATH)\fromelf.exe --bin -o
ELF2HEX   = $(TOOLSPATH)\fromelf.exe --i32 -o

AFLAG  = --cpu Cortex-M3 -g --apcs=interwork --pd "__MICROLIB SETA 1" --xref
CFLAG  = -c --cpu Cortex-M3 -g -O2 -Otime --apcs=interwork --split_sections --c99 --diag-suppress 111 \
         -D__MICROLIB               \
         -DUSE_STDPERIPH_DRIVER     \
         -DSTM32F10X_CL             \
         -DUSE_USB_OTG_FS           \

RFLAGS = -r
LFLAGS = --cpu Cortex-M3  --strict --autoat --summary_stderr                           \
         --map --xref --callgraph --symbols                                             \
         --info summarysizes --info sizes --info totals --info unused --info veneers    \
         --list "$(TARGET).map" --scatter "link.sct" 

INCPATH  =  -I C:\Keil\ARM\RV31\INC
INCPATH  =  $(INCPATH) -I C:\Keil\ARM\CMSIS\Include
INCPATH  =  $(INCPATH) -I $(ROOTDIR)
include    <$(ROOTDIR)/incfolderlist.txt>
