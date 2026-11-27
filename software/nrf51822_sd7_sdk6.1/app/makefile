
ROOTDIR  = ..

OBJECTS  = arm_startup_nrf51.o main.o system_nrf51.o timer_task.o \
           hids.o trackpoint.o keyboard.o power.o s110.o led.o config.o   \
           xy_gazell.o xy_device_manager_peripheral.o  backlight.o

TARGET   = xykbms_app
LIBNAME  = Source.lib dbgtools.lib gzll_sd_resources_arm.lib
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
!IF $(BOARDTYPECODE) == 0
    .\prog_app.bat
!ENDIF

.SUFFIXES: .s .c .o .a

.c.o:
    @echo compiling $(CFLAG) $*.c...
    $(CC) $(CFLAG) $(INCPATH) -o $*.o $*.c
.s.o:
    @echo assembling $(AFLAG) $*.s...
    $(AS) $(AFLAG) -o $*.o $*.s
.asm.o:
    @echo assembling $(AFLAG) $*.asm...
    $(AS) $(AFLAG) -o $*.o $*.asm

######################################################
clean:
    $(RM)  *.o

######################################################
cleanall:
    $(RM) $(ROOTDIR)\*.o
    $(RM) $(ROOTDIR)\*.lib
