@echo off

rem Set your CPU name here
if "%cpu%"=="" set "cpu=h750"


for %%I in (.) do set "d=%%~nxI"
cd ..
call compile_%cpu%.bat %d%
cd %d%
