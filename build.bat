@echo off
setlocal

set "REPO_ROOT=%~dp0"
if "%REPO_ROOT:~-1%"=="\" set "REPO_ROOT=%REPO_ROOT:~0,-1%"

set "CUR_DIR=%CD%"
call set "REL_DIR=%%CUR_DIR:%REPO_ROOT%=%%"
set "REL_DIR=%REL_DIR:\=/%"

docker image inspect libstm32-builder >nul 2>&1
if errorlevel 1 (
    echo [Docker] Building image libstm32-builder...
    docker build -t libstm32-builder "%REPO_ROOT%"
    if errorlevel 1 exit /b 1
)

docker run --rm -v "%REPO_ROOT%:/workspace" -w "/workspace%REL_DIR%" libstm32-builder make %*
