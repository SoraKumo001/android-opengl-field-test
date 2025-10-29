rem @echo off
xcopy /D /Y  aflMath.*      ..\..\..\include\
xcopy /D /Y  afl3DBase.h    ..\..\..\include\ 
xcopy /D /Y  afl3DBase.cpp  ..\..\..\LibSrc\ 
xcopy /D /Y  aflOpenGL*.h   ..\..\..\include\ 
xcopy /D /Y  aflOpenGL*.cpp ..\..\..\LibSrc\ 
xcopy /D /Y  aflStd.h       ..\..\..\include\ 
xcopy /D /Y  aflStd.cpp     ..\..\..\LibSrc\ 
xcopy /D /Y  NMain.h        ..\..\..\OpenGL\GLTest\src\
xcopy /D /Y  NMain.cpp      ..\..\..\OpenGL\GLTest\src\
xcopy /D /Y  Unit.h        ..\..\..\OpenGL\GLTest\src\
xcopy /D /Y  Unit.cpp      ..\..\..\OpenGL\GLTest\src\
