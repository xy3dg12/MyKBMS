
ROOTDIR  = ..

OBJECTS  = boot_startup_stm32f10x_cl.o boot_main.o boot_stm32xxx_it.o

TARGET   = xykbms_usbboot
LIBNAME  = ST_lib.lib wt_lib.lib bsp.lib
LIBPATH  = --userlibpath $(ROOTDIR)/lib  --libpath C:\Keil\ARM\ARMCC\lib

###############################################################################
include <$(ROOTDIR)/include/makefile.inc>

$(TARGET).axf : $(OBJECTS)
    @echo linking $(TARGET).axf...
	$(LD) $(LFLAGS) $(LIBPATH) $(LIBNAME) $(OBJECTS) -o $(TARGET).axf
    $(ELF2HEX) $(TARGET).hex $(TARGET).axf
    $(ELF2BIN) $(TARGET).bin $(TARGET).axf
    $(CP) $(TARGET).* $(ROOTDIR)\debug
    $(RM) $(TARGET).*

.SUFFIXES: .s .c .o .a

.c.o:
    @echo compiling $*.c...
    $(CC) $(CFLAG) $(INCPATH) -o $*.o $*.c
.s.o:
    @echo assembling $*.s...
    $(AS) $(AFLAG) -o $*.o $*.s

######################################################
clean:
    $(RM)  *.o

######################################################
cleanall:
    $(RM) $(ROOTDIR)\*.o

