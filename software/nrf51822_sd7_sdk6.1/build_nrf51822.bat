

@echo off

@echo %date% %time%                                                      > build_log_nrf51.txt

set BINDIR=..\..\bin%date:~2,2%%date:~5,2%%date:~8,2%

@echo +++++++++++++++ 删除原BIN文件夹 +++++++++++++++                   >> build_log_nrf51.txt
rd %BINDIR% /q /s                                                       >> build_log_nrf51.txt

@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo +++++++++++++++ 拷贝接收器文件 +++++++++++++++                    >> build_log_nrf51.txt
@echo +++++++++++++++ 拷贝接收器文件 +++++++++++++++

mkdir %BINDIR%\dongle
copy  ..\nrf24lu1p\Debug\xykbms_dongle.* %BINDIR%\dongle                >> build_log_nrf51.txt

@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo +++++++++++++++ 拷贝TP3 STM32文件 ++++++++++++                    >> build_log_nrf51.txt
@echo +++++++++++++++ 拷贝TP3 STM32文件 ++++++++++++

mkdir %BINDIR%\TP3STM32
copy  ..\stm32f042_51822\Debug\MyKBMS_usb_app.* %BINDIR%\TP3STM32       >> build_log_nrf51.txt

@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo +++++++++++++++ 编译库文件 +++++++++++++++                        >> build_log_nrf51.txt
@echo +++++++++++++++ 编译库文件 +++++++++++++++

echo. | makefile_gen.exe                                                >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt

cd Source
echo. | makefile_gen.exe                                                >> ..\build_log_nrf51.txt
@echo.                                                                  >> ..\build_log_nrf51.txt
@echo.                                                                  >> ..\build_log_nrf51.txt
..\..\nmake.exe /s /A                                                   >> ..\build_log_nrf51.txt
cd ..\dbgtools
..\..\nmake.exe /s /A                                                   >> ..\build_log_nrf51.txt
cd ..

@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译 TP +++++++++++++++
call :buld_board "BOARDTYPECODE=1" tp   TPDIY键盘升级程序%date:~2,2%%date:~5,2%%date:~8,2%

@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译 NONE +++++++++++++++
call :buld_board "BOARDTYPECODE=2" none 无线模块键盘升级程序%date:~2,2%%date:~5,2%%date:~8,2%


@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译 MX +++++++++++++++
call :buld_board "BOARDTYPECODE=3" mx   小红点机械键盘升级程序%date:~2,2%%date:~5,2%%date:~8,2%

@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译 MX60 +++++++++++++++
call :buld_board "BOARDTYPECODE=4" mx60  小红点60机械键盘升级程序%date:~2,2%%date:~5,2%%date:~8,2%

@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译 TP2 +++++++++++++++
call :buld_board "BOARDTYPECODE=5" tp2   TPDIY2键盘升级程序%date:~2,2%%date:~5,2%%date:~8,2%

@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译 MX602 +++++++++++++++
call :buld_board "BOARDTYPECODE=6" mx602  小红点602机械键盘升级程序%date:~2,2%%date:~5,2%%date:~8,2%

@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译 TP3 +++++++++++++++
call :buld_board "BOARDTYPECODE=7" tp3   TPDIY3键盘升级程序%date:~2,2%%date:~5,2%%date:~8,2%

@echo.
@echo.
@echo.
@echo.+++++++++++++++ 拷贝日志 +++++++++++++++
copy build_log_nrf51.txt %BINDIR%

@echo.
@echo.
@echo.
@echo +++++++++++++++ 删除文件? +++++++++++++++
pause

cd Source
..\..\nmake.exe clean                                                   >> ..\build_log_nrf51.txt
del IncFolderList.txt ObjFileList.txt
cd ..\dbgtools
..\..\nmake.exe clean                                                   >> ..\build_log_nrf51.txt
cd ..\app
..\..\nmake.exe clean                                                   >> ..\build_log_nrf51.txt
cd ..\boot
..\..\nmake.exe clean                                                   >> ..\build_log_nrf51.txt
cd ..
del Debug\xykbms_*.* lib\dbgtools.lib lib\Source.lib
del build_log_nrf51.txt IncFolderList.txt ObjFileList.txt vc6.*

@echo.
@echo.
@echo.
@echo +++++++++++++++ 编译完成 +++++++++++++++
pause
exit /b /0

::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:buld_board
@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo.                                                                  >> build_log_nrf51.txt
@echo +++++++++++++++ 编译 %1 +++++++++++++++                           >> build_log_nrf51.txt

del Debug\xykbms_*.*

cd app
..\..\nmake.exe /s /A %1                                                >> ..\build_log_nrf51.txt
cd ..\boot
..\..\nmake.exe /s /A %1                                                >> ..\build_log_nrf51.txt
cd ..\bootupdate
..\..\nmake.exe /s /A %1                                                >> ..\build_log_nrf51.txt
cd ..

mkdir %BINDIR%\%2\%3

@echo copy files :  %2  %3                                              >> build_log_nrf51.txt

copy  Debug\xykbms_*.*                                  %BINDIR%\%2    >> build_log_nrf51.txt
copy  Debug\prog_all.bat                                %BINDIR%\%2    >> build_log_nrf51.txt
copy  ..\BoardFiles\%2\*.cfg                            %BINDIR%\%2    >> build_log_nrf51.txt
copy  ..\BoardFiles\s110_nrf51822_7.0.0_softdevice.hex  %BINDIR%\%2    >> build_log_nrf51.txt
copy  ..\SwUpdate\Debug\XYKBMS_SwUpdate.exe             %BINDIR%\%2    >> build_log_nrf51.txt

copy  %BINDIR%\%2\xykbms_app_release.bin                %BINDIR%\%2\%3 >> build_log_nrf51.txt
copy  %BINDIR%\%2\xykbms_bootupdate_release.bin         %BINDIR%\%2\%3 >> build_log_nrf51.txt
copy  %BINDIR%\%2\*.cfg                                 %BINDIR%\%2\%3 >> build_log_nrf51.txt
copy  %BINDIR%\%2\XYKBMS_SwUpdate.exe                   %BINDIR%\%2\%3 >> build_log_nrf51.txt

exit  /b /0

::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
