
ROOTDIR  = ..

OBJECTS  = startup.obj  main.obj  dbgtl_log.obj  hal_uart_sync.obj  hal_delay.obj   \
           hal_usb.obj  hal_usb_hid.obj  usb_desc.obj  hal_nrf.obj  hal_nrf_hw.obj  \
           app_scheduler.obj  app_timer.obj  led.obj  hal_flash.obj  gzll.obj       \
           gzll_mcu.obj  gzll_radio_isr.obj  gzll_timer_isr.obj  hal_aes.obj        \
           lib_crypt.obj  lib_crypt_lu1.obj  xy_gazell.obj
OBJECTS1 = startup.obj, main.obj, dbgtl_log.obj, hal_uart_sync.obj, hal_delay.obj,  \
           hal_usb.obj, hal_usb_hid.obj, usb_desc.obj, hal_nrf.obj, hal_nrf_hw.obj, \
           app_scheduler.obj, app_timer.obj, led.obj, hal_flash.obj, gzll.obj,      \
           gzll_mcu.obj, gzll_radio_isr.obj, gzll_timer_isr.obj, hal_aes.obj,       \
           lib_crypt.obj, lib_crypt_lu1.obj, xy_gazell.obj

TARGET   = xykbms_dongle
LIBNAME  = 

###############################################################################
include <$(ROOTDIR)/include/makefile.inc>

$(TARGET).omf : $(OBJECTS)
    @echo linking $(TARGET).omf...
	$(LD) $(OBJECTS1) TO $(TARGET).omf $(LFLAGS)
    $(ELF2BIN) $(TARGET).omf
    $(CP) $(TARGET).* $(ROOTDIR)\debug
    $(RM) $(TARGET).*

.SUFFIXES: .s .c .obj .a

.c.obj:
    @echo compiling $(CFLAG) $*.c...
    $(CC) $*.c $(CFLAG) $(INCPATH)
.s.obj:
    @echo assembling  $(AFLAG) $*.s...
    $(AS) $*.s $(AFLAG)

######################################################
clean:
    $(RM)  *.obj
    $(RM)  *.lst
    $(RM)  $(TARGET).*

######################################################
cleanall:
    $(RM) $(ROOTDIR)\*.obj
    $(RM) $(ROOTDIR)\*.lib
