@echo off
REM Install MSYS2 ITK for MinGW builds (run once)
C:\msys64\usr\bin\bash.exe -lc "pacman -Sy --noconfirm mingw-w64-x86_64-itk mingw-w64-x86_64-gdcm mingw-w64-x86_64-eigen3"
echo Done. Re-configure nifti-viewer in Qt Creator with MinGW kit.
