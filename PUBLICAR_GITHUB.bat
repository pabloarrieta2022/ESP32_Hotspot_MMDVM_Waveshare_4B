@echo off
setlocal
cd /d "%~dp0"
set "REPO=pabloarrieta2022/ESP32_Hotspot_MMDVM_Waveshare_4b"
where git >nul 2>&1 || goto missing
where gh >nul 2>&1 || goto missing
gh auth status || gh auth login --hostname github.com --web --git-protocol https || goto fail
for /f %%A in ('gh api user --jq .login') do set "LOGIN=%%A"
if /i not "%LOGIN%"=="pabloarrieta2022" goto fail
gh auth setup-git || goto fail
if exist .git goto fail
gh repo view "%REPO%" >nul 2>&1
if not errorlevel 1 (
 echo El repositorio ya existe. No se sobrescribira ni borrara.
 goto fail
)
git init -b main || goto fail
git add -A || goto fail
git -c user.name="Pablo Arrieta" -c user.email="pabloarrieta2022@users.noreply.github.com" commit -m "Initial Waveshare 4B release 1.0.0" || goto fail
gh repo create "%REPO%" --public --source=. --remote=origin --push || goto fail
gh api --method POST "repos/%REPO%/pages" -f "source[branch]=main" -f "source[path]=/docs" || goto pages
 echo Pages solicitado. Esperar despliegue y comprobar URL:
 echo https://pabloarrieta2022.github.io/ESP32_Hotspot_MMDVM_Waveshare_4b/
 start "" "https://github.com/%REPO%/settings/pages"
 pause
 exit /b 0
:pages
 echo Repositorio publicado. Configurar Pages manualmente: main, /docs.
 start "" "https://github.com/%REPO%/settings/pages"
 pause
 exit /b 1
:missing
 echo Instalar Git y GitHub CLI: https://git-scm.com/ y https://cli.github.com/
:fail
 echo Operacion detenida. No se borraron repositorios. Revisar mensajes anteriores.
 pause
 exit /b 1
