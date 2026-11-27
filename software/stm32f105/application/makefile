
ROOTDIR  = ..

OBJECTS  = startup_stm32f10x_cl.o main.o bsp.o usbh_usr.o usb_bsp.o \
           stm32xxx_it.o trackpoint.o os_bsp.o

TARGET   = xykbms_usb
LIBNAME  = ST_lib.lib wt_lib.lib ucosii.lib bsp.lib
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
    cd $(ROOTDIR)\debug
    ..\..\Bin2Release\Debug\Bin2Release.exe $(TARGET).bin $(TARGET)_release.bin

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

