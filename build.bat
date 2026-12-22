@echo off
setlocal
where geode >nul 2>nul
if errorlevel 1 (
  echo Geode CLI was not found. Install the Geode CLI and add it to PATH.
  exit /b 1
)
geode build
if errorlevel 1 exit /b %errorlevel%
endlocal
