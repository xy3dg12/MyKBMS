
ROOTDIR  = ..

OPTIMIZE = -O3 -Otime

OBJECTS  =  startup_stm32f103xb.o main.o gpio.o                         \
            system_stm32f1xx.o stm32f1xx_it.o stm32f1xx_hal_msp.o       \
            usbd_hid.o usb_device.o usbd_conf.o usbd_desc.o             \
            app_scheduler.o timer_task.o config.o led.o keyboard.o      \
            trackpoint.o

TARGET   = xykbms_app
LIBNAME  = Drivers.lib Middlewares.lib WT_lib.lib
LIBPATH  = --userlibpath $(ROOTDIR)/lib                                                         \
           --userlibpath $(ROOTDIR)/ST_lib/STemWinLibrary522_4x9i/Lib                           \
           --libpath C:\Keil_v5\ARM\ARMCC\lib

###############################################################################
include <$(ROOTDIR)/include/makefile.inc>

$(TARGET).axf : $(OBJECTS)
    @echo linking $(LFLAGS) $(TARGET).axf...
	$(LD) $(LFLAGS) $(LIBPATH) $(LIBNAME) $(OBJECTS) -o $(TARGET).axf
    $(ELF2HEX) $(TARGET).hex $(TARGET).axf
    $(ELF2BIN) $(TARGET).bin $(TARGET).axf
    $(CP) $(TARGET).* $(ROOTDIR)\debug
    $(RM) $(TARGET).*
    cd $(ROOTDIR)\debug
    ..\..\Bin2Release\Debug\Bin2Release.exe $(TARGET).bin $(TARGET)_release.bin

.SUFFIXES: .s .c .o .a

.c.o:
    @echo compiling $(CFLAG) $(OPTIMIZE) $*.c...
    $(CC) $(CFLAG) $(OPTIMIZE) $(INCPATH) -o $*.o $*.c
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

