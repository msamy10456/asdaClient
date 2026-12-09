@echo off
rem Copyright (c) 2026 @sitxovski (Discord)
setlocal
call "%~dp0asda_ue_engine.bat"
set ENGINE=%ASDA_UE_EDITOR_CMD%
set PROJECT=D:\game\Newfolder2\AstoryClient\AsdaReborn.uproject
"%ENGINE%" "%PROJECT%" -ExecutePythonScript="D:\game\Newfolder2\AstoryClient\Tools\_probe_party_real.py" -unattended -nopause -nosplash -nosound -NullRHI -stdout -FullStdOutLogOutput -abslog="D:\game\Newfolder2\Reports\_party_real_probe.log"
