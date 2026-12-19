@echo off
setlocal EnableExtensions
cd /d "%~dp0"
title SkyDesk launcher

rem ============================================================================
rem  SkyDesk - one-click start for a computer with NO software installed.
rem  It starts the bundled MariaDB database, creates it on the very first start,
rem  runs the program and stops the database again when the program is closed.
rem  (If you want another root password, change ROOTPW BEFORE the first start.)
rem ============================================================================
set "PORT=3307"
set "ROOTPW=CHANGE_ME_ROOT_PASSWORD"
set "MDB=%~dp0mariadb\bin"
set "DATA=%~dp0dbdata"
set "PATH=%~dp0vcredist;%PATH%"

if not exist "%~dp0skydesk.exe" goto :no_exe
if not exist "%MDB%\mariadbd.exe" goto :no_db

set "CLI=%MDB%\mariadb.exe"
if not exist "%CLI%" set "CLI=%MDB%\mysql.exe"
set "ADM=%MDB%\mariadb-admin.exe"
if not exist "%ADM%" set "ADM=%MDB%\mysqladmin.exe"
set "INST=%MDB%\mariadb-install-db.exe"
if not exist "%INST%" set "INST=%MDB%\mysql_install_db.exe"

rem ---- first start only: create the empty database folder ----
if exist "%DATA%\mysql" goto :init_done
echo.
echo First start on this computer: creating the database. Please wait 1 to 3 minutes...
"%INST%" --datadir="%DATA%" --password=%ROOTPW% --port=%PORT% >nul 2>&1
if errorlevel 1 goto :fail_init
:init_done

rem ---- start the database server (unless it is already running) ----
"%ADM%" --protocol=TCP -h127.0.0.1 -P%PORT% -uroot -p%ROOTPW% ping >nul 2>&1
if not errorlevel 1 goto :db_ready
echo Starting the database...
start "SkyDesk Database - do not close" /min "%MDB%\mariadbd.exe" --no-defaults --datadir="%DATA%" --port=%PORT% --bind-address=127.0.0.1 --character-set-server=utf8mb4 --collation-server=utf8mb4_unicode_ci --console
set /a tries=0
:wait_db
"%ADM%" --protocol=TCP -h127.0.0.1 -P%PORT% -uroot -p%ROOTPW% ping >nul 2>&1
if not errorlevel 1 goto :db_ready
set /a tries+=1
if %tries% geq 90 goto :fail_start
timeout /t 1 /nobreak >nul
goto :wait_db

:db_ready
rem ---- first start only: create the tables, the crew and the flights ----
if exist "%DATA%\.imported" goto :demo_step
echo Loading the SkyDesk tables and flights. This takes about 1 minute...
"%CLI%" --protocol=TCP -h127.0.0.1 -P%PORT% -uroot -p%ROOTPW% < "%~dp0database\skydesk_schema.sql"
if errorlevel 1 goto :fail_import
echo ok> "%DATA%\.imported"

:demo_step
rem ---- once: make sure the ready-made demo customer exists (demo@example.com / Demo@1234) ----
if exist "%DATA%\.demo2" goto :run_app
"%CLI%" --protocol=TCP -h127.0.0.1 -P%PORT% -uroot -p%ROOTPW% < "%~dp0database\demo_account.sql" >nul 2>&1
if not errorlevel 1 echo ok> "%DATA%\.demo2"

:run_app
echo Starting SkyDesk...
start "" /wait "%~dp0skydesk.exe"

echo Closing the database...
"%ADM%" --protocol=TCP -h127.0.0.1 -P%PORT% -uroot -p%ROOTPW% shutdown >nul 2>&1
exit /b 0

:no_exe
echo skydesk.exe was not found next to this file.
echo Right-click the zip file, choose Extract All, and start this file from the extracted folder.
pause
exit /b 1

:no_db
echo The database program was not found: mariadb\bin\mariadbd.exe
echo See docs\PORTABLE_PACKAGE.md - the portable MariaDB folder must be inside this folder.
pause
exit /b 1

:fail_init
echo The database could not be created.
echo Delete the folder dbdata if it exists, then start this file again.
if exist "%DATA%" rmdir /s /q "%DATA%"
pause
exit /b 1

:fail_start
echo The database did not start within 90 seconds.
echo Look at the minimised window named SkyDesk Database to read the error.
echo A missing vcruntime140 message means the folder vcredist is incomplete.
pause
exit /b 1

:fail_import
echo Loading database\skydesk_schema.sql failed. Read the message above.
echo Close this window and start the file again to retry.
pause
exit /b 1
