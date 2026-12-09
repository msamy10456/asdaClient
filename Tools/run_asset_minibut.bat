@echo off
rem Copyright (c) 2026 @sitxovski (Discord)
setlocal
call "%~dp0asda_ue_engine.bat"
"%ASDA_UE_EDITOR_CMD%" "D:\game\Newfolder2\AstoryClient\AsdaReborn.uproject" -ExecutePythonScript="D:\game\Newfolder2\AstoryClient\Tools\asda_party_minibut_frames.py" -unattended -nopause -nosplash -nosound -NullRHI -stdout -abslog="D:\game\Newfolder2\Reports\_party_minibut_fix.log"
