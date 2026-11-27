#
# Operating System and Developing system specific macros
#
RM        = del /s /q
CP        = copy
NMAKE     = "C:\Program Files\Microsoft Visual Studio\VC98\Bin\NMAKE.EXE"

TOOLSPATH = C:\Keil_v5\ARM\ARMCC\bin
CC        = $(TOOLSPATH)\armcc.exe
AS        = $(TOOLSPATH)\armasm.exe
AR        = $(TOOLSPATH)\armar.exe
LD        = $(TOOLSPATH)\armlink.exe
ELF2BIN   = $(TOOLSPATH)\fromelf.exe --bin -o
ELF2HEX   = $(TOOLSPATH)\fromelf.exe --i32 -o

AFLAG  =          --cpu Cortex-M3 -g --apcs=interwork --pd "__MICROLIB SETA 1" --xref
CFLAG  = --c99 -c --cpu Cortex-M3 -g --apcs=interwork --li  --split_sections \
         -DUSE_HAL_DRIVER \
         -DSTM32F103xB \

RFLAGS = -r
LFLAGS = --cpu Cortex-M3  --strict --autoat --summary_stderr --library_type=microlib    \
         --map --xref --callgraph --symbols                                             \
         --info summarysizes --info sizes --info totals --info unused --info veneers    \
         --list "$(TARGET).map" --scatter "link.sct"
INCPATH  =  -I C:\Keil_v5\ARM\RV31\INC
INCPATH  =  $(INCPATH) -I C:\Keil_v5\ARM\Pack\ARM\CMSIS\4.2.0\CMSIS\Include
INCPATH  =  $(INCPATH) -I $(ROOTDIR)
include    <$(ROOTDIR)/incfolderlist.txt>
