@echo off
setlocal
cd /d "%~dp0" || exit /b 1

set "ferramentas=%CD%\.venv\Scripts"
set "compilador=C:\msys64\ucrt64\bin"
set "PATH=%ferramentas%;%compilador%;%PATH%"

if /i "%~1"=="testar" goto testar
if /i "%~1"=="compilar" goto compilar
if /i "%~1"=="medir" goto medir
if /i "%~1"=="portas" goto portas

echo Uso: chorinho.cmd testar ^| compilar ^| medir ^| portas
exit /b 2

:testar
echo Testando backup e relatorios da interface...
"%ferramentas%\python.exe" -m unittest -b scripts.test_backup scripts.test_metricas_ui
if errorlevel 1 exit /b 1

echo Testando os menus no computador...
"%ferramentas%\pio.exe" test -e native
exit /b %errorlevel%

:compilar
"%ferramentas%\pio.exe" run -e cardputer
exit /b %errorlevel%

:medir
"%ferramentas%\pio.exe" run -e cardputer_metricas
exit /b %errorlevel%

:portas
"%ferramentas%\pio.exe" device list
exit /b %errorlevel%
