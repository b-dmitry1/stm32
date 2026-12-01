@echo off

rem Set your CPU name here
if "%cpu%"=="" set "cpu=h7b0"


for %%I in (.) do set "d=%%~nxI"
cd ..
call compile_%cpu%.bat %d%
cd %d%
