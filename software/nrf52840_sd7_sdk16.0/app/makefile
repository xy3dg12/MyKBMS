
ROOTDIR  = ..

OBJECTS  = arm_startup_nrf52840.o main.o nrf_sdh_soc.o nrfx_clock.o nrf_drv_clock.o \
           xy_usbhid.o led.o s140.o hids.o config.o xy_gazell.o keyboard.o power.o  \
           timer_task.o trackpoint.o


TARGET   = xykbms_app
LIBNAME  = components.lib external.lib intergration.lib modules.lib gzll_nrf52840_arm.lib dbgtools.lib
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
    .\prog_boot.bat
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
