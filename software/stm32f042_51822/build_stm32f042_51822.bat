
@echo off

mkdir Debug

del  Debug\xykbms_usb*.*

echo. | makefile_gen.exe        >  build_log_stm32f042_51822.txt

cd WT_lib
echo. | makefile_gen.exe        >> ../build_log_stm32f042_51822.txt
..\..\nmake.exe /s /A           >> ../build_log_stm32f042_51822.txt
..\..\nmake.exe clean           >> ../build_log_stm32f042_51822.txt
del IncFolderList.txt ObjFileList.txt

cd ..\Middlewares
echo. | makefile_gen.exe        >> ../build_log_stm32f042_51822.txt
..\..\nmake.exe /s /A           >> ../build_log_stm32f042_51822.txt
..\..\nmake.exe clean           >> ../build_log_stm32f042_51822.txt
del IncFolderList.txt ObjFileList.txt


cd ..\Drivers
echo. | makefile_gen.exe        >> ../build_log_stm32f042_51822.txt
..\..\nmake.exe /s /A           >> ../build_log_stm32f042_51822.txt
..\..\nmake.exe clean           >> ../build_log_stm32f042_51822.txt
del IncFolderList.txt ObjFileList.txt

cd ..\app
..\..\nmake.exe /s /A           >> ../build_log_stm32f042_51822.txt
..\..\nmake.exe clean           >> ../build_log_stm32f042_51822.txt


cd ..

pause
