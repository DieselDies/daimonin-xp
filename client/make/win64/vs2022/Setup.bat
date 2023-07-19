rem ====================================
rem (c) 2005-2023 by the Daimonin team.
rem     www.daimonin.org
rem ====================================

rem ====================================
rem Unpack all files.
rem ====================================
tar -xf client\dll.zip -C ..\..\..
tar -xf client\lib.zip -C client
tar -xf client\include.zip -C client

rem ====================================
rem Clean up.
rem ====================================
del client\*.zip
