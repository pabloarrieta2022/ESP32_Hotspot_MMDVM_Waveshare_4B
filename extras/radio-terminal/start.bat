@echo off
cd /d "%~dp0"
if not exist .env (
  copy .env.example .env > nul
  echo Edit .env with the hotspot IP and administrator password, then run again.
  notepad .env
  pause
  exit /b
)
docker compose up -d --build
if errorlevel 1 (
  pause
  exit /b 1
)
docker compose logs -f
