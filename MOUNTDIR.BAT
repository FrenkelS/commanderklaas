@echo off
cycles 50000

rem *** Mount the Borland C compiler directory as drive X: ***
mount x C:\DOS\PROGTAAL\TCPP100
@rem mount x C:\DOS\PROGTAAL\BC20
@rem mount x C:\DOS\PROGTAAL\BC30
@rem mount x C:\DOS\PROGTAAL\BC31

rem *** Make sure the Borland C compiler executable is in the PATH environment: ***
set PATH=X:\BIN;%PATH%
