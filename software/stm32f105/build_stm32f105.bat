
@echo off

mkdir Debug

del  Debug\xykbms_usb*.*
del  ..\..\bin\tp\xykbms_usb*.*
del  ..\..\bin\tp\TPDIY¼üÅÌÉý¼¶³ÌÐò\xykbms_usb*.*

echo. | makefile_gen.exe        >  build_log_stm32.txt

cd WT_lib
echo. | makefile_gen.exe        >> ../build_log_stm32.txt
..\..\nmake.exe /s /A           >> ../build_log_stm32.txt
..\..\nmake.exe clean           >> ../build_log_stm32.txt
del IncFolderList.txt ObjFileList.txt

cd ..\uCOS-II
echo. | makefile_gen.exe        >> ../build_log_stm32.txt
..\..\nmake.exe /s /A           >> ../build_log_stm32.txt
..\..\nmake.exe clean           >> ../build_log_stm32.txt
del IncFolderList.txt ObjFileList.txt

cd ..\ST_lib
echo. | makefile_gen.exe        >> ../build_log_stm32.txt
..\..\nmake.exe /s /A           >> ../build_log_stm32.txt
..\..\nmake.exe clean           >> ../build_log_stm32.txt
del IncFolderList.txt ObjFileList.txt

cd ..\bsp
..\..\nmake.exe /s /A           >> ../build_log_stm32.txt
..\..\nmake.exe clean           >> ../build_log_stm32.txt

cd ..\application
..\..\nmake.exe /s /A           >> ../build_log_stm32.txt
..\..\nmake.exe clean           >> ../build_log_stm32.txt

cd ..\boot
..\..\nmake.exe /s /A           >> ../build_log_stm32.txt
..\..\nmake.exe clean           >> ../build_log_stm32.txt

cd ..
mkdir ..\..\bin\tp\TPDIY¼üÅÌÉý¼¶³ÌÐò
copy  Debug\xykbms_usb*.*                 ..\..\bin\tp                        >> build_log_stm32.txt
copy  ..\BoardFiles\tp\*.cmm              ..\..\bin\tp                        >> build_log_stm32.txt

copy  build_log_stm32.txt ..\..\bin
del build_log_stm32.txt IncFolderList.txt ObjFileList.txt vc6.*
del lib\*.* /q
del Debug\*.* /q

pause
