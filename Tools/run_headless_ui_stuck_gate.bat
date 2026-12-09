@echo off
rem Copyright (c) 2026 @sitxovski (Discord)
REM ЖИВАЯ (PIE) проверка дефекта «залип весь интерфейс» (жалоба владельца 30.08.2026).
REM   БЕЗ -NullRHI: нужен живой Slate (фокус поля ввода и настоящие события мыши),
REM   -RenderOffscreen: окон на экране не показывается.
setlocal
call "%~dp0asda_ue_engine.bat"
set ENGINE=%ASDA_UE_EDITOR_CMD%
set PROJECT=D:\game\Newfolder2\AstoryClient\AsdaReborn.uproject
set SCRIPT=D:\game\Newfolder2\AstoryClient\Tools\asda_ui_stuck_gate_live_check.py
set LOG=D:\game\Newfolder2\Reports\headless_asda_ui_stuck_gate.log
"%ENGINE%" "%PROJECT%" -ExecCmds="py %SCRIPT%" -unattended -nopause -nosplash -nosound -AsdaNoNet -RenderOffscreen -ResX=1600 -ResY=1000 -WinX=0 -WinY=0 -stdout -FullStdOutLogOutput -abslog="%LOG%"
