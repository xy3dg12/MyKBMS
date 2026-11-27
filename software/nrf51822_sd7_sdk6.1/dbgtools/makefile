
ROOTDIR  = ..

OBJECTS  = dbgtl_assert.o dbgtl_log.o dbgtl_stackchk.o 

TARGET   = dbgtools

###############################################################################
include <$(ROOTDIR)\include\makefile.inc>

$(TARGET).lib:  $(OBJECTS)
    @echo linking $(TARGET).lib...
    $(AR) $(RFLAGS) $(TARGET).lib $(OBJECTS)
    $(CP) $(TARGET).lib $(ROOTDIR)\lib
    $(RM) $(TARGET).lib

.SUFFIXES: .s .asm .c .o .lib

.c.o:
    @echo compiling $(CFLAG) $*.c...
    $(CC) $(CFLAG) $(INCPATH) -o $*.o $*.c
.s.o:
    @echo assembling $(AFLAG) $*.s...
    $(AS) $(AFLAG) -o $*.o $*.s
.asm.o:
    @echo assembling $(AFLAG) $*.asm...
    $(AS) $(AFLAG) -o $*.o $*.asm

clean:
	$(RM) *.o
