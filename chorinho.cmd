@echo off
setlocal
cd /d "%~dp0" || exit /b 1

set "ferramentas=%CD%\.venv\Scripts"
set "compilador=C:\msys64\ucrt64\bin"
set "PATH=%ferramentas%;%compilador%;%PATH%"

if /i "%~1"=="testar" goto testar
if /i "%~1"=="compilar" goto compilar
if /i "%~1"=="portas" goto portas

echo Uso: chorinho.cmd testar ^| compilar ^| portas
exit /b 2

:testar
echo Testando o backup com dados simulados...
"%ferramentas%\python.exe" -m unittest -b scripts.test_backup
if errorlevel 1 exit /b 1

echo Testando os menus no computador...
"%ferramentas%\pio.exe" test -e native
exit /b %errorlevel%

:compilar
"%ferramentas%\pio.exe" run -e cardputer
exit /b %errorlevel%

:portas
"%ferramentas%\pio.exe" device list
exit /b %errorlevel%
