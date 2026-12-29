@echo off
setlocal
set "EXE=%~dp0Windows\Wira.exe"
if not exist "%EXE%" set "EXE=%~dp0..\..\Saved\Wira_VR_PC\Windows\Wira.exe"
if not exist "%EXE%" (
 echo Missing Windows\Wira.exe in the PCVR archive.
 exit /b 2
)
rem Session-only PCVR rendering overrides. Never save them to the PC user settings.
"%EXE%" -vr -WiraVR -NoVSync -ExecCmds="r.MotionBlurQuality 0,r.DepthOfFieldQuality 0,r.SSR.Quality 0,r.VolumetricFog 0,r.ShadowQuality 0,r.BloomQuality 0,r.AmbientOcclusionLevels 0,r.SceneColorFringeQuality 0,r.LensFlareQuality 0,vr.PixelDensity 1.0"
exit /b %ERRORLEVEL%
