@echo off
setlocal
call "%~dp0VisualStudio.cmd" --setup %*
exit /b %errorlevel%
