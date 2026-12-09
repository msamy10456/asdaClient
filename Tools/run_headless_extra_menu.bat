@echo off
rem Copyright (c) 2026 @sitxovski (Discord)
REM Живая PIE-проверка ДОП-МЕНЮ «Прочее» (окно ETC_NEW_WIN 74600).
REM Отличия от run_headless.bat: БЕЗ -NullRHI (нужны кадры и живой Slate) и -ExecCmds="py ..."
REM (нужен ТИК: подсистема строит окно, режет иконки и считает клик-зоны в рантайме).
setlocal
call "%~dp0asda_ue_engine.bat"
set ENGINE=%ASDA_UE_EDITOR_CMD%
set PROJECT=D:\game\Newfolder2\AstoryClient\AsdaReborn.uproject
set SCRIPT=D:\game\Newfolder2\AstoryClient\Tools\asda_extra_menu_live_check.py
set LOG=D:\game\Newfolder2\Reports\headless_asda_extra_menu_live_check.log
"%ENGINE%" "%PROJECT%" -ExecCmds="py %SCRIPT%" -unattended -nopause -nosplash -nosound -AsdaNoNet -RenderOffscreen -ResX=1600 -ResY=1000 -WinX=0 -WinY=0 -stdout -FullStdOutLogOutput -abslog="%LOG%"
