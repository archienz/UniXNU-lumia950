@echo off
rem Host tests of the driver cores on a Windows development machine.
rem These are not part of the kernel build: the kernel links the archives made
rem by scripts/build-arm-driver.py against the recorded XNU ABI on macOS.
rem
rem Usage, from the lumia950 directory:  scripts\test-core.bat
rem Any other host, one test at a time:
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSdhci
rem       drivers/NativeSdhci/Test/check-sdhci-core.cpp drivers/NativeSdhci/SdhciCore.cpp
rem       -o build/check-sdhci-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeAdreno418
rem       drivers/NativeAdreno418/Test/check-adreno-core.cpp drivers/NativeAdreno418/AdrenoCore.cpp
rem       drivers/NativeAdreno418/IommuCore.cpp drivers/NativeAdreno418/CommandStream.cpp
rem       -o build/check-adreno-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeMdss
rem       drivers/NativeMdss/Test/check-mdss-core.cpp drivers/NativeMdss/MdssCore.cpp
rem       -o build/check-mdss-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeRmi4
rem       drivers/NativeRmi4/Test/check-rmi-core.cpp drivers/NativeRmi4/RmiCore.cpp
rem       -o build/check-rmi-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSpmi
rem       drivers/NativeSpmi/Test/check-spmi-core.cpp drivers/NativeSpmi/SpmiCore.cpp
rem       -o build/check-spmi-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeDwc3
rem       drivers/NativeDwc3/Test/check-dwc-core.cpp drivers/NativeDwc3/DwcCore.cpp
rem       -o build/check-dwc-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeQce
rem       drivers/NativeQce/Test/check-qce-core.cpp drivers/NativeQce/QceCore.cpp
rem       -o build/check-qce-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSlim
rem       drivers/NativeSlim/Test/check-slim-core.cpp drivers/NativeSlim/SlimCore.cpp
rem       -o build/check-slim-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeCsid
rem       drivers/NativeCsid/Test/check-csid-core.cpp drivers/NativeCsid/CsidCore.cpp
rem       -o build/check-csid-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeIpa
rem       drivers/NativeIpa/Test/check-ipa-core.cpp drivers/NativeIpa/IpaCore.cpp
rem       -o build/check-ipa-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSpeakerBus
rem       drivers/NativeSpeakerBus/Test/check-speaker-core.cpp
rem       drivers/NativeSpeakerBus/SpeakerCore.cpp
rem       -o build/check-speaker-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeBlspBam
rem       drivers/NativeBlspBam/Test/check-bam-core.cpp
rem       drivers/NativeBlspBam/BamCore.cpp
rem       -o build/check-bam-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeQgic2
rem       drivers/NativeQgic2/Test/check-gic-core.cpp
rem       drivers/NativeQgic2/GicCore.cpp
rem       -o build/check-gic-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativePrng
rem       drivers/NativePrng/Test/check-prng-core.cpp
rem       drivers/NativePrng/PrngCore.cpp
rem       -o build/check-prng-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeTmc
rem       drivers/NativeTmc/Test/check-tmc-core.cpp
rem       drivers/NativeTmc/TmcCore.cpp
rem       -o build/check-tmc-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeJtagFuse
rem       drivers/NativeJtagFuse/Test/check-fuse-core.cpp
rem       drivers/NativeJtagFuse/FuseCore.cpp
rem       -o build/check-fuse-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeMemTimer
rem       drivers/NativeMemTimer/Test/check-timer-core.cpp
rem       drivers/NativeMemTimer/TimerCore.cpp
rem       -o build/check-timer-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeTpdm
rem       drivers/NativeTpdm/Test/check-tpdm-core.cpp
rem       drivers/NativeTpdm/TpdmCore.cpp
rem       -o build/check-tpdm-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSaw
rem       drivers/NativeSaw/Test/check-saw-core.cpp
rem       drivers/NativeSaw/SawCore.cpp
rem       -o build/check-saw-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeJpeg
rem       drivers/NativeJpeg/Test/check-jpeg-core.cpp
rem       drivers/NativeJpeg/JpegCore.cpp
rem       -o build/check-jpeg-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeCpp
rem       drivers/NativeCpp/Test/check-cpp-core.cpp
rem       drivers/NativeCpp/CppCore.cpp
rem       -o build/check-cpp-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeCci
rem       drivers/NativeCci/Test/check-cci-core.cpp
rem       drivers/NativeCci/CciCore.cpp
rem       -o build/check-cci-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeBlsp1Bam
rem       drivers/NativeBlsp1Bam/Test/check-bam1-core.cpp
rem       drivers/NativeBlsp1Bam/Bam1Core.cpp
rem       -o build/check-bam1-core
rem   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeUsbBam
rem       drivers/NativeUsbBam/Test/check-usb-bam-core.cpp
rem       drivers/NativeUsbBam/UsbBamCore.cpp
rem       -o build/check-usb-bam-core

setlocal
set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
  echo No Visual Studio 2022 x64 environment at "%VCVARS%".
  echo Use the host compiler lines above instead.
  exit /b 2
)

call "%VCVARS%" >nul 2>&1 || exit /b 2
if not exist build mkdir build

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeSdhci ^
   drivers\NativeSdhci\Test\check-sdhci-core.cpp drivers\NativeSdhci\SdhciCore.cpp ^
   /Fe:build\check-sdhci-core.exe /Fo:build\ || exit /b 1
build\check-sdhci-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeAdreno418 ^
   drivers\NativeAdreno418\Test\check-adreno-core.cpp drivers\NativeAdreno418\AdrenoCore.cpp ^
   drivers\NativeAdreno418\IommuCore.cpp drivers\NativeAdreno418\CommandStream.cpp ^
   /Fe:build\check-adreno-core.exe /Fo:build\ || exit /b 1
build\check-adreno-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeMdss ^
   drivers\NativeMdss\Test\check-mdss-core.cpp drivers\NativeMdss\MdssCore.cpp ^
   /Fe:build\check-mdss-core.exe /Fo:build\ || exit /b 1
build\check-mdss-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeRmi4 ^
   drivers\NativeRmi4\Test\check-rmi-core.cpp drivers\NativeRmi4\RmiCore.cpp ^
   /Fe:build\check-rmi-core.exe /Fo:build\ || exit /b 1
build\check-rmi-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeSpmi ^
   drivers\NativeSpmi\Test\check-spmi-core.cpp drivers\NativeSpmi\SpmiCore.cpp ^
   /Fe:build\check-spmi-core.exe /Fo:build\ || exit /b 1
build\check-spmi-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeDwc3 ^
   drivers\NativeDwc3\Test\check-dwc-core.cpp drivers\NativeDwc3\DwcCore.cpp ^
   /Fe:build\check-dwc-core.exe /Fo:build\ || exit /b 1
build\check-dwc-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeQce ^
   drivers\NativeQce\Test\check-qce-core.cpp drivers\NativeQce\QceCore.cpp ^
   /Fe:build\check-qce-core.exe /Fo:build\ || exit /b 1
build\check-qce-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeSlim ^
   drivers\NativeSlim\Test\check-slim-core.cpp drivers\NativeSlim\SlimCore.cpp ^
   /Fe:build\check-slim-core.exe /Fo:build\ || exit /b 1
build\check-slim-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeCsid ^
   drivers\NativeCsid\Test\check-csid-core.cpp drivers\NativeCsid\CsidCore.cpp ^
   /Fe:build\check-csid-core.exe /Fo:build\ || exit /b 1
build\check-csid-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeIpa ^
   drivers\NativeIpa\Test\check-ipa-core.cpp drivers\NativeIpa\IpaCore.cpp ^
   /Fe:build\check-ipa-core.exe /Fo:build\ || exit /b 1
build\check-ipa-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeSpeakerBus ^
   drivers\NativeSpeakerBus\Test\check-speaker-core.cpp drivers\NativeSpeakerBus\SpeakerCore.cpp ^
   /Fe:build\check-speaker-core.exe /Fo:build\ || exit /b 1
build\check-speaker-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeBlspBam ^
   drivers\NativeBlspBam\Test\check-bam-core.cpp drivers\NativeBlspBam\BamCore.cpp ^
   /Fe:build\check-bam-core.exe /Fo:build\ || exit /b 1
build\check-bam-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeQgic2 ^
   drivers\NativeQgic2\Test\check-gic-core.cpp drivers\NativeQgic2\GicCore.cpp ^
   /Fe:build\check-gic-core.exe /Fo:build\ || exit /b 1
build\check-gic-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativePrng ^
   drivers\NativePrng\Test\check-prng-core.cpp drivers\NativePrng\PrngCore.cpp ^
   /Fe:build\check-prng-core.exe /Fo:build\ || exit /b 1
build\check-prng-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeTmc ^
   drivers\NativeTmc\Test\check-tmc-core.cpp drivers\NativeTmc\TmcCore.cpp ^
   /Fe:build\check-tmc-core.exe /Fo:build\ || exit /b 1
build\check-tmc-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeJtagFuse ^
   drivers\NativeJtagFuse\Test\check-fuse-core.cpp drivers\NativeJtagFuse\FuseCore.cpp ^
   /Fe:build\check-fuse-core.exe /Fo:build\ || exit /b 1
build\check-fuse-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeMemTimer ^
   drivers\NativeMemTimer\Test\check-timer-core.cpp drivers\NativeMemTimer\TimerCore.cpp ^
   /Fe:build\check-timer-core.exe /Fo:build\ || exit /b 1
build\check-timer-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeTpdm ^
   drivers\NativeTpdm\Test\check-tpdm-core.cpp drivers\NativeTpdm\TpdmCore.cpp ^
   /Fe:build\check-tpdm-core.exe /Fo:build\ || exit /b 1
build\check-tpdm-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeSaw ^
   drivers\NativeSaw\Test\check-saw-core.cpp drivers\NativeSaw\SawCore.cpp ^
   /Fe:build\check-saw-core.exe /Fo:build\ || exit /b 1
build\check-saw-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeJpeg ^
   drivers\NativeJpeg\Test\check-jpeg-core.cpp drivers\NativeJpeg\JpegCore.cpp ^
   /Fe:build\check-jpeg-core.exe /Fo:build\ || exit /b 1
build\check-jpeg-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeCpp ^
   drivers\NativeCpp\Test\check-cpp-core.cpp drivers\NativeCpp\CppCore.cpp ^
   /Fe:build\check-cpp-core.exe /Fo:build\ || exit /b 1
build\check-cpp-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeCci ^
   drivers\NativeCci\Test\check-cci-core.cpp drivers\NativeCci\CciCore.cpp ^
   /Fe:build\check-cci-core.exe /Fo:build\ || exit /b 1
build\check-cci-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeBlsp1Bam ^
   drivers\NativeBlsp1Bam\Test\check-bam1-core.cpp drivers\NativeBlsp1Bam\Bam1Core.cpp ^
   /Fe:build\check-bam1-core.exe /Fo:build\ || exit /b 1
build\check-bam1-core.exe || exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /WX /I drivers\NativeUsbBam ^
   drivers\NativeUsbBam\Test\check-usb-bam-core.cpp drivers\NativeUsbBam\UsbBamCore.cpp ^
   /Fe:build\check-usb-bam-core.exe /Fo:build\ || exit /b 1
build\check-usb-bam-core.exe || exit /b 1
