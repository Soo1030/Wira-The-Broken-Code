@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist Saved\Feel\Tests mkdir Saved\Feel\Tests
for %%T in (rules_tests WiraCampaignCollections WiraGuidanceProgression WiraMarketCode) do (
  cl.exe /nologo /EHsc /std:c++20 /utf-8 /I Source\Wira Tests\%%T.cpp /FoSaved\Feel\Tests\%%T.obj /FeSaved\Feel\Tests\%%T.exe
  if errorlevel 1 exit /b 1
  Saved\Feel\Tests\%%T.exe
  if errorlevel 1 exit /b 1
)
endlocal
