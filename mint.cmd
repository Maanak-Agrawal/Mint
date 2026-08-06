@echo off
setlocal

:: This works for my local machine; not for external ones though. I have to figure out how to get this working still.
set ROOT=C:\Users\maana\Documents\coding_projects\c_projects\Mint\

set PYTHONPATH=%ROOT%

"%ROOT%.venv\Scripts\python.exe" -m tooling %*

endlocal
