
                AREA    BOOTIMAGE, DATA, READONLY

                EXPORT  BOOT_IMAGE_START
                EXPORT  BOOT_IMAGE_END

BOOT_IMAGE_START
   INCBIN ../debug/xykbms_boot.bin
BOOT_IMAGE_END

    END
