@echo off
setlocal

set "REPO_ROOT=%~dp0"
if "%REPO_ROOT:~-1%"=="\" set "REPO_ROOT=%REPO_ROOT:~0,-1%"

docker image inspect libstm32-builder >nul 2>&1
if errorlevel 1 (
    echo [Docker] Building image libstm32-builder...
    docker build -t libstm32-builder "%REPO_ROOT%"
)

docker run --rm ^
    -v "%REPO_ROOT%:/libstm32" ^
    -v "%CD%:/project" ^
    -w /project ^
    libstm32-builder make %*
