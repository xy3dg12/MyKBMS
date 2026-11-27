
ROOTDIR  = ..

include objfilelist.txt

TARGET   = ST_lib

###############################################################################
include <$(ROOTDIR)\include\makefile.inc>

$(TARGET).lib:  $(OBJECTS)
    @echo linking $(TARGET).lib...
    $(AR) $(RFLAGS) $(TARGET).lib $(OBJECTS)
    $(CP) $(TARGET).lib $(ROOTDIR)\lib
    $(RM) $(TARGET).lib

.SUFFIXES: .s .asm .c .o .lib

.c.o:
    @echo compiling $*.c...
    $(CC) $(CFLAG) $(INCPATH) -o $*.o $*.c
.s.o:
    @echo assembling $*.s...
    $(AS) $(AFLAG) -o $*.o $*.s
.asm.o:
    @echo assembling $*.asm...
    $(AS) $(AFLAG) -o $*.o $*.asm

clean:
	$(RM) *.o
