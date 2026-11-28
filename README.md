# UniXNU-lumia950

Device repository for the Microsoft Lumia 950 (MSM8992, Snapdragon 808), targeting the
UniXNU stack: the phone's own AArch64 UEFI, the UniXNU boot manager, DarwinBoot and a
patched XNU running an iOS userland.

This is a **P1 research skeleton**. `board.toml` keeps `example = true`, so the build driver
refuses to build or boot-image it — that is the intended guard, not an oversight. The
progress record is in the next section. The sections after it are the technical record:
boot route, register maps, driver rungs, and checks.

## Progress

<mark><strong>Bold highlighted sentences were added on this fork.</strong></mark>

### Changed

- <mark><strong>The CCI power sequencer is now selected to be part of the kernel file. The last measured file does not contain it. That reader only asks which version the block reports. It does not change the power state.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46199233321">46199233321</a> built revision <code>25006d1</code>. The image sha256 starts <code>0ba09ee7</code>. <code>NativeSaw</code> is 0 in that file. <code>NativeTpdm</code> is 28. This selection has not been measured.
- <mark><strong>The trace data monitor is now inside the kernel file. The phone has not loaded that file. The reader still does not record a trace and it does not unlock the block.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46199233321">46199233321</a> built revision <code>25006d1</code>. The image sha256 starts <code>0ba09ee7</code>. It is 56,340,480 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28, <code>NativeBlspBam</code> 28, <code>NativeQgic2</code> 28, <code>NativePrng</code> 28, <code>NativeTmc</code> 28, <code>NativeJtagFuse</code> 28, <code>NativeMemTimer</code> 28, <code>NativeTpdm</code> 28. <code>tpdm@fbb90000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the shared timer reader and does not contain the trace data monitor.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46198382494">46198382494</a> built revision <code>4799da0</code>. The image sha256 starts <code>766504df</code>. <code>NativeTpdm</code> is 0 in that file. <code>NativeMemTimer</code> is 28.
- <mark><strong>The shared timer reader is now inside the kernel file. The phone has not loaded that file. The reader still does not start the timer and it does not change the clock.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46198382494">46198382494</a> built revision <code>4799da0</code>. The image sha256 starts <code>766504df</code>. It is 56,336,384 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28, <code>NativeBlspBam</code> 28, <code>NativeQgic2</code> 28, <code>NativePrng</code> 28, <code>NativeTmc</code> 28, <code>NativeJtagFuse</code> 28, <code>NativeMemTimer</code> 28. <code>timer@f9020000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the debug-lock reader and does not contain the shared timer reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46197152469">46197152469</a> built revision <code>fc09cc8</code>. The image sha256 starts <code>134aa9f7</code>. <code>NativeMemTimer</code> is 0 in that file. <code>NativeJtagFuse</code> is 28.
- <mark><strong>The debug-lock reader is now inside the kernel file. The phone has not loaded that file. The reader still does not open the debug port and it does not write the lock.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46197152469">46197152469</a> built revision <code>fc09cc8</code>. The image sha256 starts <code>134aa9f7</code>. It is 56,311,808 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28, <code>NativeBlspBam</code> 28, <code>NativeQgic2</code> 28, <code>NativePrng</code> 28, <code>NativeTmc</code> 28, <code>NativeJtagFuse</code> 28. <code>jtagfuse@fc4be024</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the trace-buffer reader and does not contain the debug-lock reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46196194368">46196194368</a> built revision <code>85d1363</code>. The image sha256 starts <code>55d2fa44</code>. <code>NativeJtagFuse</code> is 0 in that file. <code>NativeTmc</code> is 28.
- <mark><strong>The trace-buffer reader is now inside the kernel file. The phone has not loaded that file. The reader still does not record a trace and it does not unlock the block.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46196194368">46196194368</a> built revision <code>85d1363</code>. The image sha256 starts <code>55d2fa44</code>. It is 56,307,712 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28, <code>NativeBlspBam</code> 28, <code>NativeQgic2</code> 28, <code>NativePrng</code> 28, <code>NativeTmc</code> 28. <code>tmc@fc325000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the random-number reader and does not contain the trace-buffer reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46195246203">46195246203</a> built revision <code>4d0c311</code>. The image sha256 starts <code>988392a8</code>. <code>NativeTmc</code> is 0 in that file. <code>NativePrng</code> is 28.
- <mark><strong>The random-number reader is now inside the kernel file. The phone has not loaded that file. The reader still does not produce random numbers and it does not start the generator.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46195246203">46195246203</a> built revision <code>4d0c311</code>. The image sha256 starts <code>988392a8</code>. It is 56,299,520 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28, <code>NativeBlspBam</code> 28, <code>NativeQgic2</code> 28, <code>NativePrng</code> 28. <code>rng@f9bff000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the interrupt controller reader and does not contain the random-number reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46193538141">46193538141</a> built revision <code>9ebc817</code>. The image sha256 starts <code>439b092d</code>. <code>NativePrng</code> is 0 in that file. <code>NativeQgic2</code> is 28.
- <mark><strong>The interrupt controller reader is now inside the kernel file. The phone has not loaded that file. The reader still does not turn interrupts on and it does not change the CPU.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46193538141">46193538141</a> built revision <code>9ebc817</code>. The image sha256 starts <code>439b092d</code>. It is 56,279,040 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28, <code>NativeBlspBam</code> 28, <code>NativeQgic2</code> 28. The kernel table matches <code>intc</code>. The image is not loaded.
- <mark><strong>The file before that one contains the second serial-port DMA reader and does not contain the interrupt controller reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46192514498">46192514498</a> built revision <code>af1b9ad</code>. The image sha256 starts <code>1ea1dbd4</code>. <code>NativeQgic2</code> is 0 in that file. <code>NativeBlspBam</code> is 28.
- <mark><strong>The second serial-port DMA reader is now inside the kernel file. The phone has not loaded that file. The reader still does not move serial data and it does not reset the engine.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46192514498">46192514498</a> built revision <code>af1b9ad</code>. The image sha256 starts <code>1ea1dbd4</code>. It is 56,274,944 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28, <code>NativeBlspBam</code> 28. <code>qcom,sps-dma@f9944000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the packet accelerator reader and does not contain the second serial-port DMA reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46191473429">46191473429</a> built revision <code>5977e68</code>. The image sha256 starts <code>63acecd8</code>. <code>NativeBlspBam</code> is 0 in that file. <code>NativeIpa</code> is 28.
- <mark><strong>The packet accelerator reader is now inside the kernel file. The phone has not loaded that file. The reader still does not move network packets and it does not reset the block.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46191473429">46191473429</a> built revision <code>5977e68</code>. The image sha256 starts <code>63acecd8</code>. It is 56,266,752 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28, <code>NativeIpa</code> 28. <code>ipa@fd4c0000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the camera decoder reader and does not contain the packet accelerator reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46190282169">46190282169</a> built revision <code>1f02bf9</code>. The image sha256 starts <code>39c40ba5</code>. <code>NativeIpa</code> is 0 in that file. <code>NativeCsid</code> is 28.
- <mark><strong>The camera decoder reader is now inside the kernel file. The phone has not loaded that file. The reader still does not take a picture and it does not reset the camera block.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46190282169">46190282169</a> built revision <code>1f02bf9</code>. The image sha256 starts <code>39c40ba5</code>. It is 56,262,656 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28, <code>NativeCsid</code> 28. <code>csid@fda08000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the audio-bus reader and does not contain the camera decoder reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46188947104">46188947104</a> built revision <code>fac9b37</code>. The image sha256 starts <code>5ebcfac3</code>. <code>NativeCsid</code> is 0 in that file. <code>NativeSlim</code> is 28.
- <mark><strong>The audio-bus reader is now inside the kernel file. The phone has not loaded that file. The reader still does not play sound and it does not start the codec.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46188947104">46188947104</a> built revision <code>fac9b37</code>. The image sha256 starts <code>5ebcfac3</code>. It is 56,258,560 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28, <code>NativeSlim</code> 28. <code>slim@fe12f000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the crypto reader and does not contain the audio-bus reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46187933127">46187933127</a> built revision <code>323001a</code>. The image sha256 starts <code>4fac6265</code>. <code>NativeSlim</code> is 0 in that file. <code>NativeQce</code> is 28.
- <mark><strong>The crypto reader is now inside the kernel file. The phone has not loaded that file. The reader still does not turn the block on and it does not encrypt anything.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46187933127">46187933127</a> built revision <code>323001a</code>. The image sha256 starts <code>4fac6265</code>. It is 56,250,368 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28, <code>NativeQce</code> 28. <code>qcrypto@fd440000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the power-controller reader and does not contain the crypto reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46186693753">46186693753</a> built revision <code>825038d</code>. The image sha256 starts <code>e031cc7a</code>. <code>NativeQce</code> is 0 in that file. <code>NativeSpmi</code> is 28.
- <mark><strong>The power-controller reader is now inside the kernel file. The phone has not loaded that file. The reader still does not read the battery and it does not change a setting.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46186693753">46186693753</a> built revision <code>825038d</code>. The image sha256 starts <code>e031cc7a</code>. It is 56,246,272 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28, <code>NativeSpmi</code> 28. <code>spmi@fc4cf000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the loudspeaker serial reader and does not contain the power-controller reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46185346254">46185346254</a> built revision <code>a79ff5d</code>. The image sha256 starts <code>d56c27da</code>. <code>NativeSpmi</code> is 0 in that file. <code>NativeSpeakerBus</code> is 28.
- <mark><strong>The loudspeaker serial reader is now inside the kernel file. The phone has not loaded that file. The reader still does not play sound and it does not turn the amplifier on.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46185346254">46185346254</a> built revision <code>a79ff5d</code>. The image sha256 starts <code>d56c27da</code>. It is 56,225,792 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28, <code>NativeSpeakerBus</code> 28. <code>i2c@f9924000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the touch reader and does not contain the loudspeaker serial reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46184420378">46184420378</a> built revision <code>0b88612</code>. The image sha256 starts <code>e141ad69</code>. <code>NativeSpeakerBus</code> is 0 in that file. <code>NativeRmi4</code> is 28.
- <mark><strong>The touch reader is now inside the kernel file. The phone has not loaded that file. The reader still does not read the touch chip and it does not start a transfer.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46184420378">46184420378</a> built revision <code>0b88612</code>. The image sha256 starts <code>e141ad69</code>. It is 56,217,600 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28, <code>NativeRmi4</code> 28. <code>i2c@f9923000</code> is present. The image is not loaded.
- <mark><strong>The file before that one contains the USB readers and does not contain the touch reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46183213574">46183213574</a> built revision <code>b0ad7ee</code>. The image sha256 starts <code>72429617</code>. <code>NativeRmi4</code> is 0 in that file. <code>NativeDwc3</code> is 28. <code>NativeUsbBam</code> is 28.
- <mark><strong>The USB controller reader is now inside the kernel file. The phone has not loaded that file, and the reader still does not start USB.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46183213574">46183213574</a> built revision <code>b0ad7ee</code>. The image sha256 starts <code>72429617</code>. It is 56,213,504 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28, <code>NativeDwc3</code> 28. <code>dwc3@f9200000</code> is present. <code>qcom,usbbam@f9304000</code> is still present. The image is not loaded.
- <mark><strong>The file before that one contains the USB DMA reader and does not contain the USB controller reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46181713871">46181713871</a> built revision <code>69653a9</code>. The image sha256 starts <code>1ff2296b</code>. <code>NativeDwc3</code> is 0 in that file. <code>NativeUsbBam</code> is 28.
- <mark><strong>The USB DMA reader is now inside the kernel file. The phone has not loaded that file, and the reader still does not move any data.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46181713871">46181713871</a> built revision <code>69653a9</code>. The image sha256 starts <code>1ff2296b</code>. It is 56,209,408 bytes, with 9 components and 12,882 bindings. <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeUsbBam</code> 28. In that file the other identity readers, including <code>NativeDwc3</code>, are 0. <code>qcom,usbbam@f9304000</code> is present. The image is not loaded.
- <mark><strong>The file before that one does not contain the USB DMA reader.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46179988690">46179988690</a> built revision <code>9269bb1</code>. The image sha256 starts <code>1f847f59</code>. <code>NativeUsbBam</code> is 0 in that file.
- <mark><strong>That older build made a kernel file and did not start it on the phone.</strong></mark> Kernel run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46179988690">46179988690</a> built revision <code>9269bb1</code>. The image sha256 starts <code>1f847f59</code>. It is 56,201,216 bytes, with 9 components and 12,882 bindings. The image is not loaded.
- <mark><strong>A name count of revision <code>9269bb1</code> finds the graphics reader and the screen reader. The USB DMA reader is absent from that older file. The screen reader draws nothing. The graphics chip has no program in this tree and offers no service.</strong></mark> <code>nm</code>: <code>NativeAdreno418</code> 31, <code>NativeMdss</code> 30, <code>NativeSdhci</code> 0, <code>NativeBlspBam</code> 0, <code>NativeQgic2</code> 0, <code>NativePrng</code> 0, <code>NativeTmc</code> 0, <code>NativeJtagFuse</code> 0, <code>NativeMemTimer</code> 0, <code>NativeTpdm</code> 0, <code>NativeSaw</code> 0, <code>NativeJpeg</code> 0, <code>NativeCpp</code> 0, <code>NativeCci</code> 0, <code>NativeBlsp1Bam</code> 0, <code>NativeUsbBam</code> 0. <code>qcom,usbbam@f9304000</code> is absent.
- <mark><strong>That older build compiled the USB DMA reader as its own library. That older kernel log does not name the library.</strong></mark> <code>archive-28</code> is <code>libNativeUsbBam.a</code>. Its <code>force_load</code> line is the archive builder. That <code>kernel.log</code> has no <code>force_load</code> line and no <code>NativeUsbBam</code> line. The newer file's name count is the proof the reader is present.
- <mark><strong>The build before that compiled the first serial-bus DMA reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46178464937">46178464937</a> built revision <code>709e196</code>. The image sha256 starts <code>3d91a58f</code>. <code>NativeBlsp1Bam</code> is 0. <code>archive-27</code> is <code>libNativeBlsp1Bam.a</code>.
- <mark><strong>The build before that compiled the camera I2C reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46177004746">46177004746</a> built revision <code>036db02</code>. The image sha256 starts <code>09b57dbb</code>. <code>NativeCci</code> is 0. <code>archive-26</code> is <code>libNativeCci.a</code>.
- <mark><strong>The build before that compiled the camera post-processor the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46175606494">46175606494</a> built revision <code>515f459</code>. The image sha256 starts <code>ad4c368b</code>. <code>NativeCpp</code> is 0. <code>archive-25</code> is <code>libNativeCpp.a</code>.
- <mark><strong>The build before that compiled the JPEG reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46174539316">46174539316</a> built revision <code>0e22e0e</code>. The image sha256 starts <code>d9668794</code>. <code>NativeJpeg</code> is 0. <code>archive-24</code> is <code>libNativeJpeg.a</code>.
- <mark><strong>The build before that compiled the power sequencer the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46172910338">46172910338</a> built revision <code>15cd8a7</code>. The image sha256 starts <code>4e9ad22a</code>. <code>NativeSaw</code> is 0. <code>archive-23</code> is <code>libNativeSaw.a</code>.
- <mark><strong>The build before that compiled the measurement reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46171415106">46171415106</a> built revision <code>2026e43</code>. The image sha256 starts <code>f419b780</code>. <code>NativeTpdm</code> is 0. <code>archive-22</code> is <code>libNativeTpdm.a</code>.
- <mark><strong>The build before that compiled the timer reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46170379857">46170379857</a> built revision <code>b248d67</code>. The image sha256 starts <code>3e659f77</code>. <code>NativeMemTimer</code> is 0. <code>archive-21</code> is <code>libNativeMemTimer.a</code>.
- <mark><strong>The build before that compiled the debug-lock reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46168943470">46168943470</a> built revision <code>e14997e</code>. The image sha256 starts <code>ca3e8497</code>. <code>NativeJtagFuse</code> is 0. <code>archive-20</code> is <code>libNativeJtagFuse.a</code>.
- <mark><strong>The build before that compiled the trace-buffer reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46167475203">46167475203</a> built revision <code>530eb2d</code>. The image sha256 starts <code>af0a01fc</code>. <code>NativeTmc</code> is 0. <code>archive-19</code> is <code>libNativeTmc.a</code>.
- <mark><strong>The build before that compiled the random-number reader the same way, and that reader is also absent.</strong></mark> Run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46164786619">46164786619</a> built revision <code>ca8cd6e</code>. The image sha256 starts <code>1fc7205c</code>. <code>NativePrng</code> is 0. <code>archive-18</code> is <code>libNativePrng.a</code>.

### New

- <mark><strong>The interrupt controller. It tells the processor which device is asking for attention. This reader only counts the lines.</strong></mark> GICv2 reads `GICD_TYPER` at offset `0x4`. A zero word is 32 lines. Host checks: 20. ArmCpu is unchanged. Kernel run [46163022752](https://github.com/archienz/UniXNU-lumia950/actions/runs/46163022752) compiled the archive. `nm` of that image shows `NativeQgic2` 0. It is not on the force-load line.
- <mark><strong>The hardware random-number block. This reader only checks whether the block says it is switched on. It does not take random numbers from it.</strong></mark> PRNG reads `PRNG_CONFIG` at offset `0x104`. Bit 1 is the hardware enable. Host checks: 21. Kernel run [46164786619](https://github.com/archienz/UniXNU-lumia950/actions/runs/46164786619) compiled the archive. `nm` of that image shows `NativePrng` 0. It is not on the force-load line.
- <mark><strong>A debug buffer that can record what the processor did. This reader only asks what kind of buffer it is. It does not start a recording.</strong></mark> CoreSight ETF reads `DEVID` at offset `0xFC8`. Bits 6–7 are the config type. Host checks: 28. Kernel run [46167475203](https://github.com/archienz/UniXNU-lumia950/actions/runs/46167475203) compiled the archive. `nm` of that image shows `NativeTmc` 0. It is not on the force-load line.
- <mark><strong>A lock on the chip's debug port. This reader only reads whether that lock is set. It does not open the lock.</strong></mark> The JTAG fuse reads `OEM_CONFIG0` and `OEM_CONFIG1`. Host checks: 26. Kernel run [46168943470](https://github.com/archienz/UniXNU-lumia950/actions/runs/46168943470) compiled the archive. `nm` of that image shows `NativeJtagFuse` 0. It is not on the force-load line.
- <mark><strong>A clock the chip can read without stopping the processor. This reader only asks which timer frames are present. It does not start the clock.</strong></mark> The memory-mapped timer reads `CNTTIDR` at offset `0x08`. A reserved bit stops the decode. A zero word implements no frame. Host checks: 31. Kernel run [46170379857](https://github.com/archienz/UniXNU-lumia950/actions/runs/46170379857) compiled the archive. `nm` of that image shows `NativeMemTimer` 0. It is not on the force-load line.
- <mark><strong>A block that watches what other parts of the chip do. This reader only asks which kinds of records that block can keep. It does not start a record.</strong></mark> CoreSight TPDM reads `PIDR0` at offset `0xFE0`. Each of the 32 bits is a dataset flag. Bits 0–5 are named. Host checks: 31. Kernel run [46171415106](https://github.com/archienz/UniXNU-lumia950/actions/runs/46171415106) compiled the archive. `nm` of that image shows `NativeTpdm` 0. It is not on the force-load line.
- <mark><strong>A power sequencer for the processor interconnect. This reader only asks which version the block reports. It does not change the power state.</strong></mark> The CCI SAW reads the version word at offset `0xFD0`. The published pairs are 2.1 and 3.0. Host checks: 25. Kernel run [46172910338](https://github.com/archienz/UniXNU-lumia950/actions/runs/46172910338) compiled the archive. `nm` of that image shows `NativeSaw` 0. It is not on the force-load line.
- <mark><strong>The camera's JPEG block. This reader only reads the block's version number. It does not compress a picture.</strong></mark> JPEG reads `JPEG_HW_VERSION` at offset 0. The published values are `0x10000000`, `0x10010000`, and `0x10020000`. Host checks: 23. Kernel run [46174539316](https://github.com/archienz/UniXNU-lumia950/actions/runs/46174539316) compiled the archive. `nm` of that image shows `NativeJpeg` 0. It is not on the force-load line.
- <mark><strong>The camera block that resizes a picture. This reader only asks which version of that block is present. It does not resize a picture.</strong></mark> The camera post-processor reads the hardware version at offset 0 of the `cpp_hw` window. Host checks: 29. Kernel run [46175606494](https://github.com/archienz/UniXNU-lumia950/actions/runs/46175606494) compiled the archive. `nm` of that image shows `NativeCpp` 0. It is not on the force-load line.
- <mark><strong>The camera's I2C block. This reader only asks which generation the block reports. It does not start a transfer.</strong></mark> The camera I2C block reads the version word at offset 0. A word at or above `0x10020000` is the newer generation. A zero word is the older generation. Host checks: 23. Kernel run [46177004746](https://github.com/archienz/UniXNU-lumia950/actions/runs/46177004746) compiled the archive. `nm` of that image shows `NativeCci` 0. It is not on the force-load line.
- <mark><strong>The DMA engine for the chip's first serial-bus block. This reader only asks which revision that engine reports. It does not move any data.</strong></mark> The BLSP1 BAM reads the NDP revision at offset `0x4`. The low 8 bits must be in 2..`0x2f`. Host checks: 34. Kernel run [46178464937](https://github.com/archienz/UniXNU-lumia950/actions/runs/46178464937) compiled the archive. `nm` of that image shows `NativeBlsp1Bam` 0. It is not on the force-load line.
- <mark><strong>The DMA engine for the USB block. This reader only asks which revision that engine reports. It does not move any data.</strong></mark> The USB BAM reads the NDP revision at offset `0x4`. The low 8 bits must be in 2..`0x2f`. Host checks: 35. Kernel run [46181713871](https://github.com/archienz/UniXNU-lumia950/actions/runs/46181713871) built revision `69653a9`. `nm` of that image shows `NativeUsbBam` 28. The match string `qcom,usbbam@f9304000` is in the file. The image is not loaded. The reader does not move any data. The newer kernel run [46183213574](https://github.com/archienz/UniXNU-lumia950/actions/runs/46183213574) also shows `NativeUsbBam` 28.
- <mark><strong>The list of hardware handed to the kernel. The checker rejects a broken list.</strong></mark> The workflow-flag ADT is 18,080 bytes. The checker rejects 31 mutants.

### In progress

- <mark><strong>The trace-buffer build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not start a recording.</strong></mark>
- <mark><strong>The debug-lock build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not open the lock.</strong></mark>
- <mark><strong>The timer build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not start the clock.</strong></mark>
- <mark><strong>The measurement build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not start a record.</strong></mark>
- <mark><strong>The power-sequencer build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not change the power state.</strong></mark>
- <mark><strong>The JPEG build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not compress a picture.</strong></mark>
- <mark><strong>The camera-geometry build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not resize a picture.</strong></mark>
- <mark><strong>The camera I2C build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not start a transfer.</strong></mark>
- <mark><strong>The first serial-bus DMA build has finished. It checked that the reader compiles. The name count is 0. It did not load the kernel on the phone, and it did not move any data.</strong></mark>
- <mark><strong>The older USB DMA build checked that the reader compiles. That file's name count is 0. It did not load the kernel on the phone, and it did not move any data.</strong></mark>
- <mark><strong>The CCI power sequencer is selected for the kernel file. The last measured name count is 0. A new build has not measured this selection, and the reader still does not change the power state.</strong></mark>
- <mark><strong>The trace data monitor is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not record a trace.</strong></mark>
- <mark><strong>The shared timer reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not start the timer.</strong></mark>
- <mark><strong>The debug-lock reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not open the debug port.</strong></mark>
- <mark><strong>The trace-buffer reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not record a trace.</strong></mark>
- <mark><strong>The random-number reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not produce random numbers.</strong></mark>
- <mark><strong>The interrupt controller reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not turn interrupts on.</strong></mark>
- <mark><strong>The second serial-port DMA reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not move serial data.</strong></mark>
- <mark><strong>The packet accelerator reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not move network packets.</strong></mark>
- <mark><strong>The camera decoder reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not take a picture.</strong></mark>
- <mark><strong>The audio-bus reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not play sound.</strong></mark>
- <mark><strong>The crypto reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not encrypt anything.</strong></mark>
- <mark><strong>The power-controller reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not read the battery.</strong></mark>
- <mark><strong>The loudspeaker serial reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not play sound.</strong></mark>
- <mark><strong>The touch reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not start a transfer.</strong></mark>
- <mark><strong>The USB controller reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not start USB.</strong></mark>
- <mark><strong>The USB DMA reader is in the kernel file. The name count is 28. The kernel was not loaded on the phone, and the reader still does not move any data.</strong></mark>
- <mark><strong>Wi-Fi, the loudspeaker amplifier, the battery gauge, and the camera sensor have no driver here, so this tree cannot join a network, play sound through the speaker, report the charge, or take a picture.</strong></mark>

## Difference from upstream

Upstream is [ManGuy-Legend/UniXNU-lumia950](https://github.com/ManGuy-Legend/UniXNU-lumia950) at `2ff4fd9`. This fork's `main` is ahead of that revision and is not behind it.

- <mark><strong>This fork links the kernel, force-loads the display driver and the Adreno 418 driver, and adds read-only identity drivers through the USB DMA reader.</strong></mark>
- <mark><strong>Storage is built and is absent from the linked image. The latest measured image is revision <code>25006d1</code>. It is not loaded. <code>example = true</code> remains. This revision selects the CCI power sequencer for the kernel link. That selection has not been measured.</strong></mark>
- <mark><strong>The camera I2C archive compiled on run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46177004746">46177004746</a> and its name count is 0. The first serial-bus DMA archive compiled on run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46178464937">46178464937</a> and its name count is 0. The USB DMA reader is in the kernel file from run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46183213574">46183213574</a>. Its name count is 28. The older file from run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46179988690">46179988690</a> has a name count of 0. The USB controller reader is in that same newer file. Its name count is 28. The file from run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46181713871">46181713871</a> has a controller name count of 0. The touch reader is in the kernel file from run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46184420378">46184420378</a>. Its name count is 28. The file from run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46183213574">46183213574</a> has a touch name count of 0. The loudspeaker serial reader is in the kernel file from run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46185346254">46185346254</a>. Its name count is 28. The file from run <a href="https://github.com/archienz/UniXNU-lumia950/actions/runs/46184420378">46184420378</a> has a loudspeaker name count of 0.</strong></mark>

## The boot route

The phone boots through its **own** UEFI, not through a firmware this repository builds.
Lumia950XLPkg already brings the MSM8992 up far enough to show a menu and to start EFI
applications from FAT on EFIESP — that is how Windows boots on these phones. The payload is
therefore plain files on that partition, launched from that menu:

| Path on EFIESP | File | Built by |
| --- | --- | --- |
| `\EFI\UniXNU\UniXNU.efi` | the menu | `package/build.sh` in the UniXNU checkout |
| `\EFI\UniXNU\unixnu.toml` | its configuration | [payload/EFI/UniXNU/unixnu.toml](payload/EFI/UniXNU/unixnu.toml) |
| `\EFI\UniXNU\Drivers\DarwinBoot.efi` | the loader, named in the config by the kernel stage | `DarwinBootPkg/DarwinBoot.dsc` |
| `\EFI\UniXNU\Payloads\kernel.macho` | the kernel, from the kernel job's artifact | `scripts/stage-kernel.py` |
| `\EFI\UniXNU\Payloads\kernel.macho.adt` | the device tree DarwinBoot hands the kernel | `scripts/make-lumia950-adt.py`, through the same script |

The stock Lumia UEFI does not speak fastboot. The Android install for this phone puts
BootShim on EFIESP and chainloads LK2ND (`emmc_appsboot.mbn`). LK2ND then speaks Android
fastboot. That mode is not EDL. EDL is the Qualcomm 9008 programmer. LK2ND is a second
stage and does not replace the UEFI. This tree's menu is that UEFI launching
`BOOTAA64.EFI`. Mu-Silicium has no MSM8992 target, so it is not this boot path.

Two firmware services decide whether the menu can work. Both were measured on the 950 on
2026-10-23:

| Service | It decides | Observed |
| --- | --- | --- |
| `EFI_GRAPHICS_OUTPUT_PROTOCOL` | whether the menu draws | present: the logo and the three cards drew on the 1440x2560 panel |
| `EFI_SIMPLE_TEXT_IN_PROTOCOL` | whether keys reach the menu | present: the volume keys move the selection |

UniXNU's menu reads `ConIn`; touch arrives as an absolute pointer, which the menu does not
consume. That the firmware publishes the buttons as a text input device is measured now,
not assumed.

### Stage two: the kernel

The menu stage proves the firmware services; the kernel stage adds the loader and a kernel to
the same tree. It is a separate command so the menu keeps working when the kernel does not:

```sh
bash scripts/build-payload.sh                     # the menu, in out/payload
python3 scripts/get-ntfs-driver.py                # out/ntfs_aa64.efi, reads MainOS
python3 scripts/stage-kernel.py --kernel kernel.macho --unique-chip-id HEX \
    --menu-tree out/payload --ntfs-driver out/ntfs_aa64.efi \
    --out build/boot --payload-out build/mainos   # 280 KB for EFIESP, 56 MB for MainOS
```

`--kernel` takes the prelinked image from the `lumia950-kernel` artifact
(`out/lumia950/kernel/kernel.macho`), not the `mach.development.bcm2837` beside it: the merged
image is the one with the kernelcache's kexts in it.

`stage-kernel.py` does four things, and checks each before anything is copied to the phone: it
requires a 64-bit ARM `MH_EXECUTE` kernel (what DarwinBoot parses), runs
`scripts/make-lumia950-adt.py` with the values in `[payload]` and `[payload.adt]`, writes the
`.adt` sidecar DarwinBoot reads as `<kernel>.adt`, and inserts the `[[driver]]` and `xnu` entry
into the staged copy of `unixnu.toml` — the same file, so the panel layout and the action
entries cannot drift between the two stages. With `--ntfs-driver` it stages a fifth thing, the
driver that makes MainOS a readable volume. Then `check-adt.py` and `check-payload.py` re-read
what it wrote; the second also refuses a tree that names a kernel without its `.adt` sidecar,
a failure that would otherwise be `EFI_NOT_FOUND` on the panel, and it accepts the split tree
only when every name the configuration uses exists in one of the two halves.

One assumption is settled by the first flash, not by anything in this repository: DarwinBoot
starts the kernel only when the firmware runs at **EL1** (`DarwinCurrentEl () == 4`). If the
Lumia's UEFI hands control over at EL2, the loader prints `unsupported inputs or exception
level; firmware retained` on the panel and returns to the menu — a visible, harmless failure
that names its own cause. Nothing here is built around it until the phone says which it is.

**Where the kernel lives.** EFIESP is 32 MB and the prelinked image is 56 MB, so the kernel
cannot go on EFIESP: it goes on **MainOS**, the phone's NTFS OS volume. `--payload-out` splits
the staged tree for that — the menu, its configuration and the drivers stay in `--out` for
EFIESP (280 KB), and `Payloads/` with the kernel and its sidecars is written to
`--payload-out` for MainOS. Two things make the split work, and both are staged:

- The Lumia's UEFI image carries EDK II's FAT driver and no NTFS driver at all, so MainOS is
  not a volume until one is started. `--ntfs-driver` stages EfiFs's read-only NTFS driver
  (`scripts/get-ntfs-driver.py` fetches v1.13 and refuses anything but its pinned hash) as
  `\EFI\UniXNU\Drivers\ntfs.efi`, first in the `[[driver]]` list; UniXNU starts it, and
  `connect_all` binds it to the partition.
- `DarwinBoot` reads the kernel from the configuration's own volume first and then from every
  other volume with a file system, and takes `.adt`, `.trustcache` and `.gpuaddon` from
  whichever volume the kernel came from. `ci/darwinboot-payload-volume.patch` carries that
  change, which `scripts/build-payload.sh` applies before it builds the loader; the panel
  prints `DARWINBOOT: payload from another volume (n of m)` when the scan is what found it.

Without the split the whole tree has to fit EFIESP, which is only true of the native 14.8 MB
kernel with no kexts — not of the image an iOS 16 boot needs.

### Testing it on the phone

Nothing in the Lumia firmware runs an application from `\EFI\UniXNU` by name. It boots the
first `\EFI\BOOT\BOOTAA64.EFI` it can load from any FAT volume it has mounted
(`Application/BootSplashApp/SplashApp.c`, `DiscoverAndBootApp`), and falls back to its own
boot manager menu only when that fails. That removable-media name is the entry point, so the
payload is staged with the menu under both names:

| On EFIESP | From the artifact |
| --- | --- |
| `\EFI\BOOT\BOOTAA64.EFI` | `EFI/BOOT/BOOTAA64.EFI` — the same `UniXNU.efi` |
| `\EFI\UniXNU\unixnu.toml` | `EFI/UniXNU/unixnu.toml` |
| `\EFI\UniXNU\Drivers\DarwinBoot.efi` | the loader, present from the menu stage on |
| `\EFI\UniXNU\Drivers\ntfs.efi` | only with `--ntfs-driver`, and only needed for a kernel on MainOS |
| `\EFI\UniXNU\Payloads\kernel.macho` and its `.adt` | not here in a split tree: on MainOS, under `\EFI\UniXNU\Payloads` |

Unlocking with WPInternals and installing the Lumia950XLPkg UEFI (`UEFI.elf` in the EFIESP
root, the Boot Shim application, a BCD entry for it) come first and are not in this
repository. That is the one step in the whole plan that can brick the phone.

How that entry is selected matters on these stores: the phone's boot manager has
`displaybootmenu No`, `timeout 0` and a persistent `bootsequence`, so adding the entry to
`displayorder` does nothing. Pointing `{bootmgr} bootsequence` at the BootShim entry is
what actually boots it, and pointing it back at the mobile-startup GUID
(`{01de5a27-8705-40db-bad6-96fa5187d4a6}`) is the revert.

1. Mount EFIESP in Mass Storage Mode and back up `\EFI\BOOT`. Windows Phone's own loader is
   ARM32 (`BOOTARM.EFI`), so `BOOTAA64.EFI` is usually free — but if one is already there it
   is somebody else's fallback loader, so rename it rather than overwriting it.
2. Copy `out/payload/EFI` over `\EFI` (menu stage), or `build/boot/EFI` (kernel stage,
   which is the same tree plus the driver entries). Nothing else on the partition changes.
3. For a split tree, mount MainOS and copy `build/mainos/EFI/UniXNU/Payloads` to
   `\EFI\UniXNU\Payloads` there — 56 MB, so check the free space first. MainOS is the volume
   Windows Phone itself boots from; the copy adds a directory and changes nothing else, and
   `\EFI\UniXNU\Payloads` there can be deleted to undo it.
4. Reboot and leave the splash alone. Expect the UniXNU menu for 20 s; in the kernel stage
   the countdown selects `iOS 16.7.16`, in the menu stage "Exit to firmware" opens the
   firmware's own menu, the one with System Info.
5. To go back to Windows, mount EFIESP again and delete `\EFI\BOOT\BOOTAA64.EFI`. While it
   is there, that file is what the firmware starts.

What each outcome means:

| What happens | Likely cause |
| --- | --- |
| no menu, the firmware menu appears after a few seconds | the image did not load: check the copy is 95232 bytes and AArch64 |
| text console instead of cards | GOP is present but the graphics path is not; see `[ui] console` |
| `DARWINBOOT: unsupported inputs or exception level; firmware retained` | the firmware runs at EL2, not EL1, or the entry passed inputs the loader refuses (read the line: it names which) |
| `DARWINBOOT:` names a file or `EFI_COMPROMISED_DATA` | the `Payloads` tree is incomplete: the kernel, its `.adt` sidecar and the placeholders in the ADT have to match what the config hands over |
| `DARWINBOOT: payload not on any of N volume(s)` | the kernel is not on the config's volume and MainOS was not mounted: `ntfs.efi` failed to start, `connect_all` is off, or the copy went somewhere else. `N` is how many volumes the loader could read |
| `DARWINBOOT: payload from another volume (n of m)` | the split worked and the kernel was read from MainOS; the boot continues from there |
| screen stays black after the entry, phone resets a few seconds later | the kernel started and stopped; nothing can be drawn after `ExitBootServices` yet (blocker 3), so this is the expected blind rung, and the reset is the watchdog |
| menu draws, `Restart` / `Power off` do nothing | MSM8992 has no PSCI SYSTEM_RESET or SYSTEM_OFF; those entries call the firmware's `ResetSystem` |
| menu draws, `Restart` or `Power off` does nothing | the firmware's `ResetSystem` for that action is a stub |

The firmware registers a `UEFI Shell` boot option from a file GUID in its volume and maps it
to Volume Up (`Library/PlatformBootManagerLib/PlatformBm.c`). The release build has no Shell
in that volume, so the volume buttons are only a menu input, not a way into a shell.

## State

| Layer | State |
| --- | --- |
| Device repository | `board.toml`, defconfig, `NativeSdhci`, build and test scripts; accepted by `unixnu status` as `[EXAMPLE]` |
| UEFI firmware | not built here; the phone's own Lumia950XLPkg was observed starting `\EFI\BOOT\BOOTAA64.EFI` |
| Chainload payload | built by the `payload` job ([run 39869583766](https://github.com/ManGuy-Legend/UniXNU-lumia950/actions/runs/39869583766)), artifact `lumia950-payload`; loaded on the phone on 2026-10-23 through the BCD `bootsequence` entry |
| UniXNU menu | drawn on the 1440x2560 panel in the portrait card layout, three action entries, volume keys move the selection; touch is not consumed |
| DarwinBoot | `DarwinBoot.efi` builds standalone from its DSC and `scripts/stage-kernel.py` names it in the staged config; not yet loaded |
| ADT | generated and checked on the host (18080 B with the workflow flags, six CPUs, NVRAM proxy, seven display windows, QUP `0xf9923000`/`0x1000`, SPMI core `0xfc4cf000`/`0x1000`, USB `0xf9200000`/`0xfc000`, crypto `0xfd440000`/`0x20000`, SLIMbus `0xfe12f000`/`0x2c000`, CSID0 `0xfda08000`/`0x400`, IPA `0xfd4c0000`/`0x29000`, loudspeaker bus `0xf9924000`/`0x1000`, BLSP2 BAM `0xf9944000`/`0x19000`, PRNG `0xf9bff000`/`0x200`, CoreSight ETF `0xfc325000`/`0x1000`, JTAG fuse `0xfc4be024`/`0x8`, memory timer `0xf9020000`/`0x1000`, TPDM `0xfbb90000`/`0x1000`, CCI SAW `0xf9065000`/`0x1000`, JPEG codec `0xfda1c000`/`0x400`, CPP micro `0xfda04000`/`0x100`, VBIF `0xfda80000`/`0x200`, version `0xfda18000`/`0x8`, camera I2C `0xfda0c000`/`0x1000`, BLSP1 BAM `0xf9904000`/`0x19000`, USB BAM `0xf9304000`/`0x9000`); not yet handed to a kernel |
| Touch, PMIC arbiter, USB, crypto, SLIMbus, CSI, IPA, loudspeaker bus | Archives compiled by run 46161438350. `nm` count in the `82f9eca` image is 0. Host checks: 31, 16, 30, 27, 37, 27, 30, 23 |
| BLSP2 BAM | Archive compiled by run 46161438350. `nm` count is 0. Host checks: 28 |
| GICv2 | Archive compiled by run 46163022752. `nm` count is 0. Host checks: 20 |
| PRNG | Archive compiled by run 46164786619. `nm` count is 0. Host checks: 21 |
| CoreSight ETF | Archive compiled by run 46167475203. `nm` count is 0. Host checks: 28 |
| JTAG fuse | Archive compiled by run 46168943470. `nm` count is 0. Host checks: 26 |
| Memory timer | Archive compiled by run 46170379857. `nm` count is 0. Host checks: 31 |
| TPDM | Archive compiled by run 46171415106. `nm` count is 0. Host checks: 31 |
| CCI SAW | Archive compiled by run 46172910338. `nm` count is 0. Host checks: 25 |
| JPEG codec | Archive compiled by run 46174539316. `nm` count is 0. Host checks: 23 |
| Camera post-processor | Archive compiled by run 46175606494. `nm` count is 0. Host checks: 29 |
| Camera I2C | Archive compiled by run 46177004746. `nm` count is 0. Host checks: 23 |
| BLSP1 BAM | Archive compiled by run 46178464937. `nm` count is 0. Host checks: 34 |
| USB BAM | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `qcom,usbbam@f9304000` is present. The image is not loaded. Host checks: 35 |
| USB controller | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `dwc3@f9200000` is present. The image is not loaded. Host checks: 30 |
| Touch | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `i2c@f9923000` is present. The image is not loaded. Host checks: 31 |
| Loudspeaker bus | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `i2c@f9924000` is present. The image is not loaded. Host checks: 23 |
| PMIC arbiter | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `spmi@fc4cf000` is present. The image is not loaded. Host checks: 16 |
| Crypto | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `qcrypto@fd440000` is present. The image is not loaded. Host checks: 27 |
| SLIMbus | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `slim@fe12f000` is present. The image is not loaded. Host checks: 37 |
| CSI decoder | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `csid@fda08000` is present. The image is not loaded. Host checks: 27 |
| IPA | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `ipa@fd4c0000` is present. The image is not loaded. Host checks: 30 |
| BLSP2 BAM | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `qcom,sps-dma@f9944000` is present. The image is not loaded. Host checks: 28 |
| GICv2 | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. The kernel table matches `intc`. The image is not loaded. Host checks: 20 |
| PRNG | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `rng@f9bff000` is present. The image is not loaded. Host checks: 21 |
| CoreSight ETF | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `tmc@fc325000` is present. The image is not loaded. Host checks: 28 |
| JTAG fuse | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `jtagfuse@fc4be024` is present. The image is not loaded. Host checks: 26 |
| Memory timer | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `timer@f9020000` is present. The image is not loaded. Host checks: 31 |
| CoreSight TPDM | Kernel run 46199233321 on revision `25006d1`. `nm` count is 28. `tpdm@fbb90000` is present. The image is not loaded. Host checks: 31 |
| CCI SAW | Archive compiled by run 46199233321. `nm` count is 0. This revision selects the archive for the kernel link. That selection has not been measured. Host checks: 25 |
| XNU kernel | Latest linked image is revision `25006d1`, [run 46199233321](https://github.com/archienz/UniXNU-lumia950/actions/runs/46199233321). sha256 `0ba09ee7…`, 56,340,480 bytes, 9 components, 12,882 bindings. `nm`: `NativeAdreno418` 31, `NativeMdss` 30, `NativeSdhci` 0, `NativeBlspBam` 28, `NativeQgic2` 28, `NativePrng` 28, `NativeTmc` 28, `NativeJtagFuse` 28, `NativeMemTimer` 28, `NativeTpdm` 28, `NativeSaw` 0, `NativeJpeg` 0, `NativeCpp` 0, `NativeCci` 0, `NativeBlsp1Bam` 0, `NativeUsbBam` 28, `NativeDwc3` 28, `NativeRmi4` 28, `NativeSpeakerBus` 28, `NativeSpmi` 28, `NativeQce` 28, `NativeSlim` 28, `NativeCsid` 28, `NativeIpa` 28. The image is not loaded |
| Prelinked kernel | merged by the kernel job: 9 components, 12,882 rebindings, a sparse prelink index; the tool marks it unqualified and it has not run. The kernel stage takes that image without changing it |
| XNU entry | the GICv2 interrupt path exists, accepts the ADT's `qcom,msm-qgic2` node and boots under QEMU (see "The interrupt controller"); the phone stages a kernel, its ADT sidecar and the loader entry with `scripts/stage-kernel.py`, so the first flash waits on EL1 and on a display driver |
| Storage driver | PIO reads written; the ADMA2 descriptor builder and the standard-register program are host-tested, and the driver reads the ADMA state the firmware left. Reads stay PIO. Never run on hardware |
| Display (`NativeMdss`) | rung 1 of 6: maps the MDP, MMSS, both DSI controllers and both PHY windows, proves `gdsc_mdss` is on, then reads the MDSS/MDP revisions and decodes each link's enable word and command stream against Duke. Publishes no framebuffer, never run on hardware |
| GPU (`NativeAdreno418`) | rung 1 of 6 runs: maps the KGSL and MMSS windows, refuses to read a collapsed domain, reads the revision, and logs that the A418 microcode images are absent. Rungs 2–4 and the fence half of 5 exist as host-tested cores, including the KGSL type-3 header and the A418 cold-load plan; none of that is wired, and the firmware blobs are not in the tree. Rung 6 has a host checker for the addon blob but no plugin built for iOS 16. Publishes no GPU service, never run on hardware |
| iOS visual effects | none, and blocked twice over: no display driver (blocker 3) and no Metal device (blocker 7). See "iOS visual effects" |
| Wi-Fi, amplifier, battery, image sensor | No driver |
| Root volume and userland | not started |

## What is verified, and how

| Check | Command | Result |
| --- | --- | --- |
| SDHCI core logic (84 checks) | `scripts\test-core.bat` (Windows) or the `g++` line inside it | all pass |
| Adreno 418 core logic (244 checks) | same runner: the second block compiles and runs `check-adreno-core` | all pass |
| Display core logic (114 checks) | same runner: the third block compiles and runs `check-mdss-core` | all pass |
| Touch core logic (31 checks) | same runner: the fourth block compiles and runs `check-rmi-core` | all pass on the host. The validate job does not run this test |
| PMIC arbiter core logic (16 checks) | same runner: the fifth block compiles and runs `check-spmi-core` | all pass on the host. The validate job does not run this test |
| USB core logic (30 checks) | same runner: the sixth block compiles and runs `check-dwc-core` | all pass on the host. The validate job does not run this test |
| Crypto core logic (27 checks) | same runner: the seventh block compiles and runs `check-qce-core` | all pass on the host. The validate job does not run this test |
| SLIMbus core logic (37 checks) | same runner: the eighth block compiles and runs `check-slim-core` | all pass on the host. The validate job does not run this test |
| CSI decoder core logic (27 checks) | same runner: the ninth block compiles and runs `check-csid-core` | all pass on the host. The validate job does not run this test |
| IPA core logic (30 checks) | same runner: the tenth block compiles and runs `check-ipa-core` | all pass on the host. The validate job does not run this test |
| Loudspeaker bus core logic (23 checks) | same runner: the eleventh block compiles and runs `check-speaker-core` | all pass on the host. The validate job does not run this test |
| BLSP2 BAM core logic (28 checks) | same runner: the twelfth block compiles and runs `check-bam-core` | all pass on the host. The validate job does not run this test |
| GICv2 distributor core logic (20 checks) | same runner: the thirteenth block compiles and runs `check-gic-core` | all pass on the host. The validate job does not run this test |
| PRNG core logic (21 checks) | same runner: the fourteenth block compiles and runs `check-prng-core` | all pass on the host. The validate job does not run this test |
| CoreSight ETF core logic (28 checks) | same runner: the fifteenth block compiles and runs `check-tmc-core` | all pass on the host. The validate job does not run this test |
| JTAG fuse core logic (26 checks) | same runner: the sixteenth block compiles and runs `check-fuse-core` | all pass on the host. The validate job does not run this test |
| Memory timer core logic (31 checks) | same runner: the seventeenth block compiles and runs `check-timer-core` | all pass on the host. The validate job does not run this test |
| TPDM core logic (31 checks) | same runner: the eighteenth block compiles and runs `check-tpdm-core` | all pass on the host. The validate job does not run this test |
| CCI SAW core logic (25 checks) | same runner: the nineteenth block compiles and runs `check-saw-core` | all pass on the host. The validate job does not run this test |
| JPEG codec core logic (23 checks) | same runner: the twentieth block compiles and runs `check-jpeg-core` | all pass on the host. The validate job does not run this test |
| Camera post-processor core logic (29 checks) | same runner: the twenty-first block compiles and runs `check-cpp-core` | all pass on the host. The validate job does not run this test |
| Camera I2C core logic (23 checks) | same runner: the twenty-second block compiles and runs `check-cci-core` | all pass on the host. The validate job does not run this test |
| BLSP1 BAM core logic (34 checks) | same runner: the twenty-third block compiles and runs `check-bam1-core` | all pass on the host. The validate job does not run this test |
| USB BAM core logic (35 checks) | same runner: the twenty-fourth block compiles and runs `check-usb-bam-core` | all pass on the host. The validate job does not run this test |
| ADT checker | `python3 scripts/check-adt.py --self-test` | the good tree passes; 31 mutants are rejected |
| GPU addon blob (17 self-test cases) | `python3 scripts/check-gpu-addon.py --self-test` | a coherent blob accepted; a bad signature, a mis-sized header, missing padding, a climbing path, a non-executable probe, an executable plist, a bundle without `Info.plist`, an iOS 17 minimum, a macOS build, a non-Mach-O binary, an entitlements plist under `daemons/`, a bad publish file, a malformed client name and a relative primelist entry all refused |
| Board and defconfig parse | `unixnu defconfig lumia950_defconfig -D lumia950` | accepted |
| Module resolution | `unixnu status -D lumia950` | `driver NativeSdhci device`, `driver NativeAdreno418 device` |
| Incomplete-board guard | `unixnu build kernel --dry-run -D lumia950` | refused, as designed |
| CI workflow file | YAML parse, `bash -n` on all 17 run blocks | clean |
| Chainload payload configuration | `python3 scripts/check-payload.py` | accepted; the keys and enums are the ones `UniXNULib/Config.c` reads |
| Payload staging | `stage-esp.py` and `check-payload.py --payload-dir` on fixture EFI files | tree staged at `EFI/UniXNU` and accepted |
| Chainload payload build | `payload` job, [run 39869583766](https://github.com/ManGuy-Legend/UniXNU-lumia950/actions/runs/39869583766) | `UniXNU.efi` and `BOOTAA64.EFI` 95232 B, `DarwinBoot.efi` 26112 B, config 2119 B; staged tree checked, artifact uploaded |
| Kernel stage | `python3 scripts/stage-kernel.py --kernel <mach-o> --unique-chip-id … --menu-tree out/payload` | ADT generated (12,212 B, six CPUs) and accepted by `check-adt.py`; config re-read with 4 entries, the kernel first and `default = "xnu"`; a non-`MH_EXECUTE` kernel and a tree missing the `.adt` sidecar are both refused |
| On-phone chainload | mass-storage copy of `out/payload/EFI`, BCD `bootsequence` pointed at the `\EFI\boot\BootShim.efi` entry | Lumia splash then the UniXNU menu with three cards; volume keys move the selection (2026-10-23) |
| ADT generator and checker | `python3 scripts/make-lumia950-adt.py --dram-size 0xC0000000 --unique-chip-id ... --chip-id 0x8015` then `python3 scripts/check-adt.py build/lumia950.adt` | 12576-byte tree with 6 CPUs, the GPU node and the display node accepted; the checker's `--self-test` rejects 9 deliberate defects, including a broken NVRAM Adler-32 and an MMSS window too short for `gdsc_mdss` |
| Kernel-ABI compile of `NativeSdhci.cpp` | `kernel` job, [run 39858813829](https://github.com/ManGuy-Legend/UniXNU-lumia950/actions/runs/39858813829) | compiled clean under `-Werror`; archive holds two ARM64 `MH_OBJECT` members |
| XNU kernel link | same run | links with the board archives |
| Kernelcache merge | `kernel` job, [run 39973639606](https://github.com/ManGuy-Legend/UniXNU-lumia950/actions/runs/39973639606) | 9 components, 12,882 rebindings, 56,127,488-byte arm64 `MH_EXECUTE` (sha256 `5ccf511d…`), sparse index of 9 headers; the tool marks it unqualified |

The driver's *kernel* half (`NativeSdhci.cpp`) compiles against the recorded kernel ABI,
and the archive holds `NativeSdhci.o` and `SdhciCore.o`, both ARM64 `MH_OBJECT`; the
archive is not byte-reproducible, because `ar` records member timestamps, so it is not
quoted as an identity.

The kernel links too. Upstream calls `native_legacy_display_probe()` from `bsd_init.c`
without the `XNU_NATIVE_LEGACY_DISPLAY` guard every other call site carries, so the symbol
is referenced even with the display provider unselected. `drivers/NativeLegacyDisplay`
defines both probe entry points and does nothing else — no framebuffer, no provider — and
the defconfig force-loads it through the kernel script's `XNU_EXTRA_LD_ARCHIVES` hook.

The merge is part of the build. `[kernel.prelink]` names the unstripped 16.x image, pins
the arm64 kernelcache of 16.7.16 (50,937,856 B out of `kernelcache.release.iphone10b`,
sha256 `2ec297ba…`) and lists the components this port takes from the cache instead of from
source: APFS, its decmpfs provider, the storage stack and corecrypto. The slide is measured,
not guessed: the native `__PRELINK_TEXT` is at `0xfffffff004004000` and the cache's at
`0xfffffff004dc8000`, so `-0xdc4000` maps the four coalesced ranges 4K aligned to the base of
the 48 MiB kext window, clear of every native segment and below `__TEXT` at
`0xfffffff007004000`.

The closure also carries what those declare as libraries — AppleEffaceableStorage,
CoreAnalyticsFamily, IOCryptoAcceleratorFamily, AppleImage4, CoreTrust — which are
Apple-SoC-adjacent and have no node in the ADT; they stay unstarted. `com.apple.kec.Libm` is
deliberately out: nothing selected depends on it, and its 16.7.16 `__text` embeds a constant
table the prelink's instruction inventory does not recognise and refuses to copy.
`early_security_init` is out too until an AMFI initializer address for this cache is
qualified; an unqualified address is worse than none.

The kernel is on 16.x now. `feeds.toml` pins `xnu-8796.141.3` — a source of the same name
replaces the base repository's 17.x entry — and `patches/xnu-8796/` is that line's overlay.
Of the 59 base patches, 46 apply unchanged and five are replaced by their 8796 form (the
non-Apple tunables guards, the external archive hook, the machine layer, the native AES
personalities and the 64-bit physical address shift); ten overlay-only patches are added. Six answer this line's
sources, the current clang or the runner's `iig`: `clang-trivial-auto-var-init`, because 16.x
passes a clang flag the runner's clang no longer knows; `clang-uio-stackbuf`, which declares
the uio stack buffer the way later XNU lines do, because current clang rejects an array of a
one-byte type carrying an eight-byte alignment, which is what every `bsd/` call site used to
say; `driverkit-rpc-kernel-content`, which keeps the kernel `IORPCMessage` in the rpc because
the runner's `iig` generates DriverKit dispatch code that reads it instead of deriving the
message from the mach header; `restore-arm64-kpc`, which restores `osfmk/arm64/kpc.c` from
`xnu-10063.141.1` because this line's file list builds it and its source drop does not publish
it — on a non-Apple SoC the file takes its own not-implemented branch; `compile-records`,
which makes the compile rules write the per-object JSON records the archive builders read to
reuse this kernel's exact flags, which this line does not write but the 17.x line's tooling
expects; and `pmap-pending-preemption`, which defines the debug pmap's preemption question in
the arm pmap this tree has, because its arm64 home is not published. Three answer the merge:
`native-prelink-sparse-index` and `native-prelink-security-init` are NativePrelink's two ABI
patches, which the kit publishes only for 10063 and which add the sparse-index ABI the tool
checks for and the early-initializer marker it uses when one is configured; and
`vfs-getvfs-with-vfsops` adds the one symbol the 16.7.16 APFS imports that the published
source lacks — the cache reports `xnu-8796.142.1.703.8`, which Apple has not published, and
the function is 10063's, unchanged. `platform-sleep-hook` defines `arm64_platform_sleep_hook` in `osfmk/arm64/cpu.c` and calls it from `ml_arm_sleep` when a driver has set it. ArmCpu references that symbol, and this XNU line did not define it. `arm_init_cpu` here takes one argument. The replaced `native-aes-personality` patch adds the NativeAdreno418 and NativeMdss rows to `gIOKernelConfigTables`, each guarded by its `XNU_NATIVE_*` flag. NativeSdhci has no row. A separate patch on that same hunk failed the second build pass of run 46152913806. Kernel run 46154583470 then failed at link because `IOBlockStorageDevice` is not in the kernel. The 16.x kernel script passes the GPU and display flags into `KernelConfigTables.cpo`. `skip.txt` names the eight this line has no mechanism
for, each with its reason: no page-guard zones, no SPTM pmap, no exclave owner chain, no
boot-progress console, and the cryptex view that continues the skipped GPU addon mount.
The build prints every skip and refuses a skip list that names a
patch the base tree no longer has, so an omission cannot become a silent hole.

An earlier 16.x kernel built, linked and merged. Run
[39973639606](https://github.com/ManGuy-Legend/UniXNU-lumia950/actions/runs/39973639606)
compiled all five components, wrote the compile records, built all six archives, linked
`mach.development.bcm2837` (14,840,992 B, sha256 `8b8c633d…`) with `NativeSdhci` and the
display stub force-loaded, then merged it with the pinned kernelcache into a
56,127,488-byte ARM64 `MH_EXECUTE` with 25 load commands and a 9-entry sparse index
(sha256 `5ccf511d93986ddff5f7d74880b096f980081b7d5ba3fb10d2dc15325cb3cb58`): 9
components, 7 kernel interfaces, 12,882 rebindings. Both images and the report ship in the
`lumia950-kernel` artifact; the job parses the candidate and its report rather than trusting
the exit status.

Seven stops stood in front of that, one per addition above: the annotated tag pinned as a
commit, the clang flag this line passes and the runner's clang rejects, the aligned-char uio
stack buffer, the `iig`-generated DriverKit dispatch, the omitted `osfmk/arm64/kpc.c`, the
missing compile records and the unpublished debug pmap hook. A failed run hands over
`out/<device>/logs/`: the step uploads it and greps for `error:` because the driver echoes
only the last thirty lines of a command.

## The reference image

`[ipsw]` pins iPhone X, iOS 16.7.16 (build 20H392), device class d221ap.

| Question | Answer |
| --- | --- |
| Why this release | iOS 16 is the requirement, and 16.7.16 is the last 16.x release and the one the community ports reached userland with |
| Why iPhone10,6 | the phone-shaped identity in a restore that serves iPhone10,3 and iPhone10,6; both use `kernelcache.release.iphone10b` |
| How it was checked | product, version, build, device class, chip `0x8015` and board `0x0e` were read from the image's own `BuildManifest.plist` over HTTP range requests |
| What is pinned | the arm64 slice of the `KernelCache` IM4P after LZFSE decoding: 50,937,856 bytes, sha256 `2ec297bac95bcba01046fd0148e97e7e5885c05a6c18827f39f534ba375c1221`; `[kernel.prelink]` refuses any other cache |

## Layout

```
lumia950/
  board.toml                        board description, incomplete by design
  configs/lumia950_defconfig        kernel configuration
  drivers/NativeLegacyDisplay/      probe-symbol archive; not a driver, and not a display
  drivers/NativeSdhci/              the eMMC driver
    BoardConstants.h                Lumia 950 addresses, each with its source
    SdhciRegs.h                     SDHCI register map (spec layout, not guessed)
    SdhciCore.{h,cpp}               clock, CSD, EXT_CSD, ADMA2 descriptors and the register program
    NativeSdhci.{h,cpp}             IOKit driver: warm handoff, PIO reads
    Info.plist                      personality for `qcom,msm8994-sdhci`
    Test/check-sdhci-core.cpp       host test for the core
  drivers/NativeAdreno418/          the GPU, bring-up rung 1
    BoardConstants.h                KGSL, MMSS, SMMU and a4xx registers, each with its source
    AdrenoCore.{h,cpp}              chipid and GDSCR decoding, the GDSC sequence, CP ring
                                    arithmetic, the ladder
    IommuCore.{h,cpp}               ARMv7 short-descriptor page tables for the GPU's SMMU
    CommandStream.{h,cpp}           PM4 packets, ring pacing, the fence and its wait,
                                    the mainline linear load and the A418 KGSL bootstrap plan
  drivers/NativeMdss/               the display, bring-up rung 1
    BoardConstants.h                MDP, both DSI controllers, both PHYs, MMSS and gdsc_mdss, each with its source
    MdssCore.{h,cpp}                power-domain decode, DSI link arithmetic, DSI mode bits
    NativeMdss.{h,cpp}              IOKit driver: firmware handover, no framebuffer published
    Info.plist                      personality for `qcom,mdss_mdp`
    Test/check-mdss-core.cpp        host test for the core
    NativeAdreno418.{h,cpp}         IOKit driver: power gate, revision read, no service published
    Info.plist                      personality for `qcom,kgsl-3d0`
    Test/check-adreno-core.cpp      host test for the core
  drivers/NativeRmi4/               the touch path, bring-up rung 1
    BoardConstants.h                QUP window, RMI4 address, reset GPIO 38, irq GPIO 77
    RmiCore.{h,cpp}                 QUP register decode; no transfer
    NativeRmi4.{h,cpp}              IOKit driver: read the QUP, do not read the chip
    Info.plist                      match string `qcom,i2c-msm-v2`; not a kernel-table row
    Test/check-rmi-core.cpp         host test for the core
  drivers/NativeSpmi/               the PMIC arbiter, bring-up rung 1
    BoardConstants.h                core 0xfc4cf000, intr, cnfg; fuel gauge not read
    SpmiCore.{h,cpp}                version decode; all ones is not v2
    NativeSpmi.{h,cpp}              IOKit driver: read the version, do not write a command
    Info.plist                      match string `qcom,spmi-pmic-arb`; not a kernel-table row
    Test/check-spmi-core.cpp        host test for the core
  drivers/NativeDwc3/               the USB controller, bring-up rung 1
    BoardConstants.h                window 0xf9200000/0xfc000; GSNPSID at 0xc120
    DwcCore.{h,cpp}                 ID decode; all ones is not a revision
    NativeDwc3.{h,cpp}              IOKit driver: read GSNPSID, do not reset the core
    Info.plist                      match string `synopsys,dwc3`; not a kernel-table row
    Test/check-dwc-core.cpp         host test for the core
  drivers/NativeQce/                the crypto engine, bring-up rung 1
    BoardConstants.h                core 0xfd440000/0x20000, BAM 0xfd444000/0x9000
    QceCore.{h,cpp}                 version decode; all ones is not crypto 5
    NativeQce.{h,cpp}               IOKit driver: read the version, do not write GOPROC
    Info.plist                      match string `qcom,qcrypto`; not a kernel-table row
    Test/check-qce-core.cpp         host test for the core
  drivers/NativeSlim/              the SLIMbus controller, bring-up rung 1
    BoardConstants.h                core 0xfe12f000/0x2c000, BAM 0xfe104000/0x20000
    SlimCore.{h,cpp}                version decode; all ones is not a generation
    NativeSlim.{h,cpp}              IOKit driver: read the version, do not write NGD_CFG
    Info.plist                      match string `qcom,slim-ngd`; not a kernel-table row
    Test/check-slim-core.cpp        host test for the core
  drivers/NativeCsid/              the CSI decoder, bring-up rung 1
    BoardConstants.h                CSID0 0xfda08000/0x400; version at offset 0
    CsidCore.{h,cpp}                version decode; all ones is not CSID 3.1
    NativeCsid.{h,cpp}              IOKit driver: read the version, do not write the reset
    Info.plist                      match string `qcom,csid-v3.1`; not a kernel-table row
    Test/check-csid-core.cpp        host test for the core
  drivers/NativeIpa/               the IPA, bring-up rung 1
    BoardConstants.h                ipa-base 0xfd4c0000/0x29000; version at 0x20034
    IpaCore.{h,cpp}                 access check; zero and all ones stop the read
    NativeIpa.{h,cpp}               IOKit driver: read the version, do not write the soft reset
    Info.plist                      match string `qcom,ipa`; not a kernel-table row
    Test/check-ipa-core.cpp         host test for the core
  drivers/NativeSpeakerBus/        the loudspeaker I2C controller, bring-up rung 1
    BoardConstants.h                QUP 0xf9924000/0x1000; TAS2552 at 0x40 is not read
    SpeakerCore.{h,cpp}             version and mini-core checks; all ones stops the read
    NativeSpeakerBus.{h,cpp}        IOKit driver: read the QUP, do not start a transfer
    Info.plist                      match string `i2c@f9924000`; not a kernel-table row
    Test/check-speaker-core.cpp     host test for the core
  drivers/NativeBlspBam/           the BLSP2 BAM, bring-up rung 1
    BoardConstants.h                window 0xf9944000/0x19000; NDP revision at offset 0x4
    BamCore.{h,cpp}                 revision range 2..0x2f; all ones and zero stop
    NativeBlspBam.{h,cpp}           IOKit driver: read the revision, do not write CTRL
    Info.plist                      match string `qcom,sps-dma@f9944000`; not a kernel-table row
    Test/check-bam-core.cpp         host test for the core
  drivers/NativeQgic2/             the GICv2 distributor, bring-up rung 1
    BoardConstants.h                distributor 0xf9000000/0x1000; GIC_DIST_CTR at offset 0x4
    GicCore.{h,cpp}                 line count from the low 5 bits; all ones stops
    NativeQgic2.{h,cpp}             IOKit driver: read the type word, do not write GIC_DIST_CTRL
    Info.plist                      match string `qcom,msm-qgic2`; not a kernel-table row
    Test/check-gic-core.cpp         host test for the core
  drivers/NativePrng/              the PRNG, bring-up rung 1
    BoardConstants.h                window 0xf9bff000/0x200; PRNG_CONFIG at offset 0x104
    PrngCore.{h,cpp}                enable bit is bit 1; all ones stops
    NativePrng.{h,cpp}              IOKit driver: read the config, do not write the LFSR
    Info.plist                      match string `qcom,msm-rng`; not a kernel-table row
    Test/check-prng-core.cpp        host test for the core
  drivers/NativeTmc/               the CoreSight ETF, bring-up rung 1
    BoardConstants.h                window 0xfc325000/0x1000; DEVID at offset 0xFC8
    TmcCore.{h,cpp}                 config type in bits 6-7; all ones stops
    NativeTmc.{h,cpp}               IOKit driver: read DEVID, do not write TMC_CTL
    Info.plist                      match string `tmc@fc325000`; not a kernel-table row
    Test/check-tmc-core.cpp         host test for the core
  drivers/NativeJtagFuse/          the JTAG fuse, bring-up rung 1
    BoardConstants.h                window 0xfc4be024/0x8; config words at 0 and 4
    FuseCore.{h,cpp}                v1 disable bits; all ones stops
    NativeJtagFuse.{h,cpp}          IOKit driver: read the fuse, do not write it
    Info.plist                      match string `qcom,jtag-fuse`; not a kernel-table row
    Test/check-fuse-core.cpp        host test for the core
  drivers/NativeMemTimer/          the memory-mapped timer, bring-up rung 1
    BoardConstants.h                control frame 0xf9020000/0x1000; CNTTIDR at offset 0x08
    TimerCore.{h,cpp}               frame nibbles; a reserved bit stops the read
    NativeMemTimer.{h,cpp}          IOKit driver: read CNTTIDR, do not write CNTCR
    Info.plist                      match string `arm,armv7-timer-mem`; not a kernel-table row
    Test/check-timer-core.cpp       host test for the core
  drivers/NativeTpdm/              the CoreSight TPDM, bring-up rung 1
    BoardConstants.h                window 0xfbb90000/0x1000; PIDR0 at offset 0xFE0
    TpdmCore.{h,cpp}                32 dataset flags; all ones stops
    NativeTpdm.{h,cpp}              IOKit driver: read PIDR0, do not write CMB_CR
    Info.plist                      match string `tpdm@fbb90000`; not a kernel-table row
    Test/check-tpdm-core.cpp        host test for the core
  drivers/NativeSaw/               the CCI power sequencer, bring-up rung 1
    BoardConstants.h                window 0xf9065000/0x1000; version at offset 0xFD0
    SawCore.{h,cpp}                 published pairs 2.1 and 3.0; all ones stops
    NativeSaw.{h,cpp}               IOKit driver: read the version, do not write SPM_CTL
    Info.plist                      match string `qcom,spm@f9065000`; not a kernel-table row
    Test/check-saw-core.cpp         host test for the core
  drivers/NativeJpeg/              the JPEG codec, bring-up rung 1
    BoardConstants.h                window 0xfda1c000/0x400; JPEG_HW_VERSION at offset 0
    JpegCore.{h,cpp}                published values 0x10000000, 0x10010000, 0x10020000; all ones stops
    NativeJpeg.{h,cpp}              IOKit driver: read the version, do not write JPEG_RESET
    Info.plist                      match string `qcom,jpeg@fda1c000`; not a kernel-table row
    Test/check-jpeg-core.cpp        host test for the core
  drivers/NativeCpp/               the camera post-processor, bring-up rung 1
    BoardConstants.h                cpp_hw 0xfda18000/0x8; version at offset 0
    CppCore.{h,cpp}                 seven published versions; all ones stops
    NativeCpp.{h,cpp}               IOKit driver: read the version, do not write VBIF
    Info.plist                      match string `qcom,cpp@fda04000`; not a kernel-table row
    Test/check-cpp-core.cpp         host test for the core
  drivers/NativeCci/               the camera I2C block, bring-up rung 1
    BoardConstants.h                window 0xfda0c000/0x1000; version at offset 0
    CciCore.{h,cpp}                 threshold 0x10020000; zero is the older generation; all ones stops
    NativeCci.{h,cpp}               IOKit driver: read the version, do not write CCI_RESET_CMD
    Info.plist                      match string `qcom,cci@fda0c000`; not a kernel-table row
    Test/check-cci-core.cpp         host test for the core
  drivers/NativeBlsp1Bam/          the first serial-bus DMA engine, bring-up rung 1
    BoardConstants.h                window 0xf9904000/0x19000; NDP revision at offset 0x4
    Bam1Core.{h,cpp}                revision 2..0x2f; all ones stops; zero is below the minimum
    NativeBlsp1Bam.{h,cpp}          IOKit driver: read the revision, do not write CTRL
    Info.plist                      match string `qcom,sps-dma@f9904000`; not a kernel-table row
    Test/check-bam1-core.cpp        host test for the core
  drivers/NativeUsbBam/            the USB DMA engine, bring-up rung 1
    BoardConstants.h                window 0xf9304000/0x9000; NDP revision at offset 0x4
    UsbBamCore.{h,cpp}              revision 2..0x2f; all ones stops; zero is below the minimum
    NativeUsbBam.{h,cpp}            IOKit driver: read the revision, do not write CTRL
    Info.plist                      match string `qcom,usbbam@f9304000`; not a kernel-table row
    Test/check-usb-bam-core.cpp     host test for the core
  payload/EFI/UniXNU/unixnu.toml    chainload config, in the layout it deploys as
  scripts/build-arm-driver.py       compile a driver against the recorded XNU ABI
  scripts/build-payload.sh          EDK II build and staging for the two EFI binaries
  scripts/check-payload.py          config and staged-tree check
  scripts/check-gpu-addon.py        the rung-6 addon blob: layout, bundle, iOS target
  scripts/check-screenshot.py       a screenshot is this panel or it is not evidence
  scripts/panel.py                  the panel size, shared by the two above
  scripts/test-core.bat             host test runner (Windows)
```

## The eMMC map

Everything below is from the mainline MSM8992 device tree (`msm8992.dtsi` is `msm8994.dtsi`
with two A57 cores deleted), node `sdhc1`, alias `mmc1`:

| Item | Value |
| --- | --- |
| compatible | `"qcom,msm8994-sdhci", "qcom,sdhci-msm-v4"` |
| SDHCI window (`hc`) | `0xf9824900`, length `0x1a0` |
| QSDCC window (`core`) | `0xf9824000`, length `0x800` |
| Interrupts | `GIC_SPI 123` (hc_irq), `GIC_SPI 138` (pwr_irq) |
| Clock source | XO `19.2 MHz`; `GCC_SDCC1_AHB_CLK`, `GCC_SDCC1_APPS_CLK` |
| Bus | 8-bit, non-removable |
| Interrupt controller | `qcom,msm-qgic2` at `0xf9000000` + `0xf9002000` — GICv2, no redistributors |
| Supporting windows | GCC `0xfc400000`, MMCC `0xfd8c0000`, TLMM `0xfd510000`, APCS `0xf900d000`, RPM msg RAM `0xfc428000` |
| microSD, for comparison | `0xf98a4900` / `0xf98a4000`, SPI 125 / 221, card detect GPIO 100 |

These are the SoC's addresses for the controller. They are not proof of what the Lumia
firmware programmed. Three ways to prove them, cheapest first:

1. **The open firmware is the oracle.** Lumia950XLPkg contains the SDCC DXE driver that
   actually brings this controller up on this board, in C, for this exact phone. Add
   register-level logging to it and photograph the framebuffer, or dump the same values
   from the driver here and compare.
2. **The ACPI tables.** Lumia950XLPkg copies its tables from the stock Windows Phone FFU,
   so the DSDT carries Qualcomm device entries with `_CRS` memory ranges and `_GSI`
   interrupt numbers.
3. **A UEFI shell.** Enumerate `EFI_BLOCK_IO_PROTOCOL`, print capacity and logical block
   size, read LBA 0 and LBA 1. That is the block map, with no new code.

### Vendor registers

The QSDCC `core` window holds the DLL and power-control registers required for HS200 and
HS400. Their offsets are **not** in this repository: they are absent rather than guessed,
because a wrong offset in a clock or DLL register is indistinguishable from dead hardware.
Collect them from `drivers/mmc/host/sdhci-msm.c` in mainline and confirm them against the
firmware's own writes before adding them.

## Driver design: a warm handoff

The firmware leaves the controller clocked, powered and the card selected. The driver
therefore does not run CMD0/CMD1/CMD2/CMD3, does not touch the clock or power registers, and
does not reset the controller — a full reset would discard the only state that makes the
handoff work. It resets the command and data state machines, then finds out which relative
card address the firmware used by trying CMD13 at RCA 1, 2 and 0.

Bring-up rungs, in order, each with a distinct failure signature:

| Rung | What it proves | State |
| --- | --- | --- |
| Register read at `0xf9824900` | the window is mapped and the controller is alive | written |
| CMD13 at the firmware's RCA | the command path works | written |
| CMD9 → CSD, CMD8 → EXT_CSD | capacity decoding | written, host-tested |
| CMD17 PIO read of LBA 1, `"EFI PART"` | end-to-end data path on real silicon | written |
| ADMA2 transfers | throughput | the descriptor builder and the standard-register program (`programAdma2Read`) are written and host-tested; the driver reads the firmware's ADMA state and still serves reads by PIO, because it has no DMA-visible descriptor buffer |
| Interrupt-driven completion | hc_irq; gated on ArmCpu's GICv2 path | not written |
| CMD24/CMD25 + cache flush | a writable medium | not written |
| HS200/HS400 | usable speed | not written |

Until the write path exists the driver reports the medium as write-protected and refuses
writes loudly, rather than accepting and dropping them.

### Linking it into the kernel

The archive is listed in `[kernel] archives`. A force-load and a personality row
would keep the class in the kernel. Neither is set. `IODTCompareNubName` matches
`IONameMatch` against `compatible`, so `qcom,msm8994-sdhci` would match the ADT
node. Kernel run 46154583470 reached that link and stopped.
`NativeSdhci` references `IOBlockStorageDevice`. That class is inside the kernelcache
kext `IOStorageFamily`. It is not a symbol of the kernel link. The defconfig does not
force-load `libNativeSdhci.a`, and `native-aes-personality.patch` has no storage row.
`libNativeAdreno418.a` and `libNativeMdss.a` stay on the force-load line. Kernel
run 46156069484 linked those two archives. `nm` of that run's unstripped image
shows `NativeAdreno418`, `NativeMdss`, `qcom,kgsl-3d0` and `qcom,mdss_mdp`.
`NativeSdhci` is absent. The validate job failed because the defconfig key
`CONFIG_XNU_NATIVE_SDHCI` was absent. The key is now `n`. That value does not
put the storage archive on the force-load line. Kernel run 46157359142
compiled revision `e81020f`. Validate passed. `nm` of that unstripped image
shows the same two drivers and does not show `NativeSdhci`. The image
sha256 starts with `d9a0fc0f`. It differs from `457afb6a` in the UUID, the
build time, and the prelink KCID. The image is not loaded.

## The ADT node

[scripts/make-lumia950-adt.py](scripts/make-lumia950-adt.py) emits the tree and
[scripts/check-adt.py](scripts/check-adt.py) parses it back before DarwinBoot ever sees it.
The driver matches an `/arm-io` child:

```
/arm-io/sdhci@f9824900 {
    name = "sdhci@f9824900";
    compatible = "qcom,msm8994-sdhci", "qcom,sdhci-msm-v4";
    reg = <0xf9824900 0x1a0 0xf9824000 0x800>;   # two windows, 64-bit values
    interrupts = <0 123 4 0 138 4>;
    clock-frequency = <19200000>;
};
```

The cell layout is the one in [scripts/qemu-entry/make-dt.py](../unixnu/scripts/qemu-entry/make-dt.py):
two address cells and two size cells, every address and size a 64-bit little-endian value.
That fixture is the only ADT this project has watched a real `ArmDTPlatform::configure`
accept, so it is the layout to follow. The earlier four-cell `reg` sketch in this file assumed
one-cell addressing and is superseded. The three-cell interrupt encoding is still Apple's,
confirmed only structurally: no driver here has consumed one yet.

The generator emits `/chosen` (random seed, CHRP NVRAM proxy, DRAM base and size,
`osenvironment`, and the `unique-chip-id`/`chip-id` pair), `/cpus` (six cores, boot CPU
first), `/psci`, `/defaults`, `/options`, `/product`, and `/arm-io` with the GICv2, SDHCI,
KGSL, MDSS, QUP, SPMI, USB and crypto windows. The NVRAM proxy follows the layout
`iokit/Kernel/IONVRAMCHRPHandler.cpp` parses, down to the Adler-32 it panics on, and the
checker recomputes that checksum rather than trusting the generator. `unique-chip-id` and
`chip-id` are required because anything calling `gethostuuid()` blocks forever without them;
the checker refuses a tree that omits them unless explicitly told to allow it.

What the tree does not solve: `intc` describes a real GICv2 while ArmCpu's interrupt path is
GICv3-only (blocker 2), and PSCI is the MSM8992 subset without SYSTEM_OFF/SYSTEM_RESET
(blocker 4). The MDSS node is emitted. Its `compatible` value is `qcom,mdss_mdp`. The
display driver still publishes no framebuffer. The QUP node is `i2c@f9923000`.
Its `compatible` value is `qcom,i2c-msm-v2`. The window is `0xf9923000` / `0x1000`, which
covers `QUP_I2C_STATUS` at `0x404`. The touch properties name `synaptics,rmi4` at address
`0x4b`, reset GPIO 38 and irq GPIO 77. The coordinate pair is 1439 and 2559. The driver
that reads this node does not start a transfer. The SPMI node is `spmi@fc4cf000`.
Its `compatible` value is `qcom,spmi-pmic-arb`. The Linux unit address `0xfc4c0000` is
not the core register. The three windows are core `0xfc4cf000`, intr `0xfc4cb000` and
cnfg `0xfc4ca000`, each `0x1000` bytes. The version is at offset 0 of the core window.
The USB node is `dwc3@f9200000`. Its `compatible` value is `synopsys,dwc3`. The
window is `0xf9200000` / `0xfc000`, which covers `GSNPSID` at `0xc120`. The
interrupt is GIC SPI 131 with Apple cell 4. `maximum-speed` is `high-speed`.
The crypto node is `qcrypto@fd440000`. Its `compatible` value is `qcom,qcrypto`.
The windows are crypto-base `0xfd440000` / `0x20000` and BAM `0xfd444000` /
`0x9000`. `CRYPTO_VERSION_REG` is at `0x1a000`. The interrupt is GIC SPI 236
with Apple cell 4. `ce-instance` is 1.

## The GPU (Adreno 418)

MSM8992's GPU is an **Adreno 418**, an a4xx part, and the generation decides everything here.
Upstream's [Adreno 740 driver](../unixnu/docs/drivers/native-adreno.md) drives a6xx/a7xx
silicon: a GMU that boots firmware and owns power, a shared 4 KiB SMMU through `ArmSmmu4K`,
and a command stream from `AdrenoPM4` whose state packets are the ones A6xx and later take.
a4xx has no GMU, its own IOMMU and a different command processor, so this driver is its own
thing rather than a configuration of that one — which is why the class and the personality are
`NativeAdreno418` and not a variant of `NativeAdreno`.

| Item | Value | Source |
| --- | --- | --- |
| KGSL window | `0xfdb00000`, `0x40000` | Qualcomm `msm8992-gpu.dtsi`, `reg` of `qcom,kgsl-3d0@fdb00000` |
| Interrupt | GIC SPI 33 | same node, `interrupts = <0 33 0>` |
| Chip id | `0x04010800`, generation 4 | same node, `qcom,chipid` |
| Clocks | `clk_oxili_gfx3d_clk`, `clk_oxilicx_ahb_clk`, `clk_oxili_rbbmtimer_clk` | same node, `clocks` |
| Power levels | 600, 490, 450, 367, 300, 180, 27 MHz; boots at level 4 (300 MHz) | same node, `qcom,gpu-pwrlevels` and `qcom,initial-pwrlevel` |
| Power domains | `gdsc_oxili_gx` at `0xfd8c4024`, `gdsc_oxili_cx` at `0xfd8c4034` | `msm-gdsc.dtsi`, four bytes each in the MMSS controller |
| GPU IOMMU | `qcom,iommu@fdb10000`, `0x10000`, PMON GIC SPI 38 | `msm-iommu-v1.dtsi`, label `kgsl_iommu` |
| "domain is on" | GDSCR bit 31 | `drivers/clk/qcom/gdsc.c`, `PWR_ON_MASK` |
| Registers | dword indices `RBBM_HW_VERSION` `0x0000`, `RBBM_STATUS` `0x0191`, `CP_RB_BASE` `0x0200`, `CP_ME_CNTL` `0x022d` | freedreno `a4xx.xml`; Qualcomm's `a4xx_reg.h` uses the same indices |

Mainline Linux does not help on this one: `msm8994.dtsi` in mainline has no kgsl node at all,
so the values come from Qualcomm's msm-3.10 device tree for the same SoC as published for the
LG G4 (`LineageOS/android_kernel_lge_msm8992`, branch `lineage-15.1`). Each is repeated, with
the comment that names its source, in
[drivers/NativeAdreno418/BoardConstants.h](drivers/NativeAdreno418/BoardConstants.h).

### Why the driver refuses to read the block first

An AHB access to a powered-down Qualcomm block does not fail politely; it can hang the
interconnect, and on a phone with no serial console that looks exactly like a dead board. So
the first act is not a register read: the driver maps the MMSS window, reads both GDSCRs and
applies `PWR_ON`.

| GDSCR state | What the driver does |
| --- | --- |
| gx on, cx on, no collapse request | reads `RBBM_HW_VERSION`, `RBBM_HW_CONFIGURATION`, `RBBM_STATUS` and the CP's `RB_*`/`ME_CNTL`, logs them, stops at rung 1 |
| either domain collapsed | logs which one is down and reads nothing in the GPU window |
| a collapse request pending | treats the domain as mid-transition and reads nothing |
| `0xffffffff` back from the version register | reports that nothing backs the address the ADT gives, instead of reporting it as a revision |

That is the same shape as the eMMC driver's warm handoff: take what the firmware left, prove
it, and do not reset what cannot be rebuilt.

### The ladder

| Rung | What it proves | State |
| --- | --- | --- |
| 1 identity | the windows map, the domains are on, the revision answers | written, host-tested, and the only rung a driver runs |
| 2 power | RPM vote, GDSC state machine, OxiLi clocks and the bus at a level | the GDSC half is wired: `start()` clears SW_COLLAPSE and polls PWR_ON on both domains before any read, refusing under hardware control; the RPM vote and the OxiLi clocks are not written, so a cold domain still stays cold and the log says so |
| 3 smmu | 4 KiB page tables and the contexts a buffer is reached through | page-table encoder written and host-tested (`IommuCore`); the SMMU window at `0xfdb10000` and its contexts are not wired |
| 4 ring | CP ring, write pointer, fences | `ringUsedDwords`, `ringFreeDwords`, `ringAdvance` written and host-tested; `CommandStream` builds the CP packets in the KGSL/mainline type-3 layout, paces the ring, and plans the A418 cold microcode load; unwired, and the firmware images are not in the tree |
| 5 blit | PM4 that clears or copies, confirmed by a fence | the confirming half is written and host-tested (`writeSubmissionTail`, `fenceWaitPoll`); the clear itself is not — see below |
| 6 metal | the Metal plugin over Metal, metal2vulkan, Turnip and IR3 | no plugin for this generation; the addon it travels in is checked on the host (`scripts/check-gpu-addon.py`) |

A written core is not a working rung: nothing in the driver programs the GDSC, the page tables
or the ring, because each needs the rung below it to have run on a phone first. The distinction
is a constant (`kCoreRung`) and a test, not a sentence.

Rung 6 is where upstream's work is thickest, but not as it stands: upstream's
`build-adreno-metal-plugin.py` builds for ARM64 iOS 17 while this board's userland is
16.7.16, and Turnip's a4xx support is the other half of the question. Both are recorded as
open, not assumed.

### The command stream (rungs 4 and 5)

The a4xx command processor reads **PM4 type-3** packets. The header
[CommandStream.h](drivers/NativeAdreno418/CommandStream.h) builds is the one both of the
drivers that actually run this generation write: mainline v5.15 `OUT_PKT3`
(`adreno_gpu.h`) and the talkman kernel's `cp_type3_packet` (`adreno_pm4types.h`). Bits
31:30 are `0b11`, bits 29:16 are the payload count minus one, and bits 15:8 are the opcode.
The opcodes are the shared numbers (`CP_WAIT_FOR_IDLE` is `0x26`, `CP_EVENT_WRITE` is
`0x46`). The submission order is `a4xx_submit`:

| Word | Meaning |
| --- | --- |
| `0xc0004600`, `7` | `CP_EVENT_WRITE` of `HLSQ_FLUSH`, one payload word |
| `0xc0002600`, `0` | `CP_WAIT_FOR_IDLE` with its one payload word |
| `0xc0024600`, `0x80000004`, address, value | `CP_EVENT_WRITE` of `CACHE_FLUSH_TS` with `BIT(31)`, three payload words, which raises the interrupt and writes `value` at `address` |

The third is the fence, and it is the only proof a submission finished. `a4xx_gpu.c` submits
the three in that order, and `writeSubmissionTail` is that order as one call: eight words,
flush then wait then fence, with the interrupt on the fence so the driver does not have to
poll. `fenceWaitPoll` is the poll for when it does: a signed comparison, because the counter
wraps — a fence asked for at `0xfffffff0` is reached by a counter that reads `0x00000004` —
and a budget of 1,000 reads, because on a phone with no console a wait that never ends is
indistinguishable from a dead board.

What is *not* here is the blit. On an a4xx a clear is not a copy engine command: freedreno
clears by drawing a rectangle with the binning and render stages programmed, so a clear means
a state block, a shader and a draw — a larger piece of work than the fence that confirms it,
and one that cannot be written honestly without the power and SMMU rungs running first. The
ladder's test asserts `kCoreRung == Ring` for that reason: rung 5's confirming half exists,
its drawing half does not.

### The Adreno 418 microcode load

Mainline's `a4xx_hw_init` linear-loads a blob: it logs word 0 as the version, writes words
`[1, length)` through `CP_ME_RAM_DATA` or `CP_PFP_UCODE_DATA` at address 0, then clears
`ME_HALT`. That function has no Adreno 418 case. `planUcodeLoad` is that linear plan, and it
is not the loader this phone's kernel runs.

`ADRENO_REV_A418` in the talkman kernel's `adreno-gpulist.h` (core 4, major 1, minor 8) sets
`ADRENO_USE_BOOTSTRAP` and names the images `a420_pm4.fw` and `a420_pfp.fw`.
`adreno_ringbuffer_cold_start` then does four things, and `planA418ColdLoad` plus
`writeA418MeInit` are those four with the image bytes left for the caller:

1. AHB-write PM4 words `[1, 7)` to ME RAM address 0 and PFP words `[1, 0x29)` to PFP RAM
   address 0. A PM4 blob is accepted only when its length is one dword past a multiple of
   three dwords, which is the check `adreno_ringbuffer_read_pm4_ucode` makes. The version
   KGSL records is PM4 word 1 and PFP word 5, not word 0.
2. Write `CP_PFP_UCODE_ADDR = 0x400`, `CP_PFP_UCODE_DATA = 0x6f0009`, and `CP_ME_CNTL = 0`.
3. Submit `CP_BOOTSTRAP_UCODE` (`0x6f`) carrying the rest of both images, PM4 first on a4xx,
   then `CP_REG_RMW` of `CP_RB_WPTR` and `CP_INTERRUPT`. The source subtracts two from the
   write pointer before that submit.
4. `a3xx_rb_init`, which a4xx's `gpudev` uses, submits `CP_ME_INIT` (`0x48`, seventeen
   payload words). The protected-mode slot is `0x20000000`. Mainline's `a4xx_me_init` leaves
   that slot zero; this plan uses the word the phone's kernel writes.

The jump-table indices (`0x901` / `0x300` for PM4, `0x401` / `0x400` for the PFP) are the
warm-start path and are recorded next to the cold-start sizes. None of this is a firmware
image. The driver logs the two filenames and does not program the ring.

### Rung 6: the addon, and the version that stops it

Upstream does not put the Metal driver in the kernel. It builds a plugin bundle outside it
and hands the phone one blob: `addons/NativeAdrenoMetal.bundle/*`, an optional `.publish`, a
`.clients` list, a `.primelist` of the system's `.metallib` files, `bin/adrenoprobed` and the
launchd jobs under `daemons/`, packed as
[`NGPUADD2`](scripts/check-gpu-addon.py) and mounted by the kernel from the boot payload.

This repository does not write that format — it is upstream's, and a second writer would be
a second guess at a parser the phone has. What it can do is check one, and
`scripts/check-gpu-addon.py` does: the container and its padding, the paths, the modes, the
bundle and its `Info.plist`, the sidecars, and then the two things a file listing cannot
show — that the bundle binary is thin ARM64, and that its `LC_BUILD_VERSION` (or its
`Info.plist`'s `MinimumOSVersion`) does not ask for more than iOS 16.7. The published plugin
asks for 17. That failure is silent on the phone: the loader says nothing, the render server
just never gets a device, and the screen stays as it was.

### Linking it into the kernel

Three things, the same three the eMMC driver needs:

1. The archive, from `scripts/build-arm-driver.py NativeAdreno418` (listed in
   `[kernel] archives`).
2. `CONFIG_XNU_NATIVE_ADRENO418=y` in the defconfig, which produces `XNU_NATIVE_ADRENO418`.
3. A personality in `iokit/KernelConfigTables.cpp`, applied as a patch:

```c
#if defined(XNU_NATIVE_ADRENO418) && XNU_NATIVE_ADRENO418
    ",{"
    " 'IOClass' = NativeAdreno418;"
    " 'IOProviderClass' = IOPlatformDevice;"
    " 'IONameMatch' = 'qcom,kgsl-3d0';"
    " 'IOProbeScore' = 1000:32;"
    "}"
#endif
```

and the archive through `-Wl,-force_load`. The defconfig force-loads `libNativeAdreno418.a`,
and the replaced `native-aes-personality.patch` adds the row above. `qcom,kgsl-3d0` is the ADT
`compatible` string. The driver still publishes no GPU service. The kernel job has not
compiled this link.

## The display path

Blocker 3 has been the display, and for a reason: no driver means nothing scans out after
`ExitBootServices`, which means no surface for iOS to composite into. This is the first
attempt at that driver, and it stops where the sources stop.

### What is sourced, and what is not

| Value | Source |
| --- | --- |
| MDP `0xfd900000` + `0x90000`, VBIF `0xfd9b0000`, IRQ 83 | `msm8992-mdss.dtsi`, `mdss_mdp@fd900000` |
| MDP register block at `+0x1000` | same node, `qcom,mdss-mdp-reg-offset` |
| DSI0 ctrl `0xfd994000` + `0x260`, PHY `0xfd994500` + `0x280`, PHY regulator `0xfd994780`, misc `0xfd828000` | same node, `qcom,mdss_dsi@fd994000` |
| DSI1 ctrl `0xfd996000` + `0x260`, PHY `0xfd996500` + `0x280` | same file, `qcom,mdss_dsi@fd996000`. Its regulator and misc entries repeat DSI0's, so they are not a second map |
| `gdsc_mdss` at `0xfd8c2304` | `msm-gdsc.dtsi` |
| PMIC rails L2, L12, L14, L28 | same DSI node, `vdda`/`vddio`/`vdd`/`vcca` |
| Duke link, 720×2560 command mode, 60 Hz, 24 bpp, 4 lanes, porches h 76/32/16 and v 4/2/2, two links | `dsi-panel-duke-wqhd-dualdsi-cmd.dtsi` in `archienz/android_kernel_mmo_msm8994` `lineage-18.1-talkman`, selected by `msm8992-chi.dtsi` |
| DSI revision at `+0`, enable word at `+4`, video words at `+0x24..+0x38`, command stream at `+0x58/+0x5c` and `+0x60/+0x64` | `mdss_dsi_host.c` `mdss_dsi_get_hw_revision`, `mdss_dsi_op_mode_config`, `mdss_dsi_mode_setup` in that same tree |
| `dsi_host_v2.h` offsets (`DSI_CTRL` at `0x0`, `DSI_VERSION` at `0x1f0`) | the MDP3 `dsi-v2` object, which `CONFIG_FB_MSM_MDSS` does not link. Kept so the two maps are not confused. The enable bits inside the word match. |

Not written: the **DSI PHY's PLL table** (VCO, post-dividers, LDO and calibration in
`mdss_dsi_phy`; the Duke file's 12-byte `qcom,mdss-dsi-panel-timings` blob is lane timing,
not that table, and it is not copied here) and the **panel's DCS init sequence** (exit
sleep, the unlock page, display on, in the same Duke file). The sequence is sourced. This
driver does not send it. A driver that invents either will drive a panel into an unknown
state and report success.

### The ladder

| Rung | What it proves | State |
| --- | --- | --- |
| 1 identity | the windows map, `gdsc_mdss` is on, the MDSS/MDP revisions and both DSI controllers answer | written, host-tested, and the only rung a driver runs |
| 2 power | the pm8994 rails, the GDSC write, and the byte/pixel/esc clocks | the GDSC decode is written and host-tested; the rails and clocks are not written |
| 3 timings | the DSI PHY's PLL and the panel's init sequence actually program the link | the link arithmetic and the Duke register decode are written and host-tested; the PHY table and the panel sequence are not sent |
| 4 scanout | MDP source → mixer → ping-pong → both DSI links, and the panel keeps scanning | not written |
| 5 framebuffer | an `IOFramebuffer` over that scanout | not written |
| 6 effects | QuartzCore's filters over the scanout — blur is this rung | not written |

Rung 1 is a warm-handoff read, the same shape as the GPU's. The firmware drew the logo and
the UniXNU menu through this block, so the interesting question is what it left behind: the
MDSS and MDP revisions, the revision at DSI offset 0, the enable word at offset 4 (a link
that is enabled but in neither video nor command mode is power with no mode — a
configuration this driver would not program and would report as it read it), and the
command-stream and video-timing words. Those words are decoded with the field layout
`mdss_dsi_mode_setup` writes, and compared with the Duke link. A word that does not match
that encoding is reported as not decoded. The driver still writes nothing.

Rung 3's arithmetic is worth having anyway, because it is the arithmetic every later rung
needs: `htotal × vtotal × refresh` is the pixel clock, `pixel clock × bytes per pixel` is the
byte clock, `byte clock × 8 / lanes` is the lane clock, and `clocksAgree` compares a clock
the hardware reports with the one that arithmetic asks for, inside a tolerance the caller
states rather than one this repository has invented. A 1440x2560 timing with 60 lines of
blanking and 60 Hz is 232.92 MHz of pixels, 698.76 MB/s of bytes and 1.39752 Gb/s per lane
on four lanes — numbers the host test checks exactly.

### The window that was too small

Writing this driver found a real bug in the GPU driver it mirrors: the KGSL node's second
window, the MMSS clock controller, was declared as 4 KiB, while the GDSCs it exists to read
sit at `0x4024` and `0x4034`. Those reads were past the end of the mapping — and on a kernel
mapping that is not an access fault, it is whatever the next page happens to be. Both nodes
now declare 64 KiB, and both core test suites assert that every register offset is inside
the window that carries it.

### Nothing is published

`NativeMdss` does not create an `IOFramebuffer` and does not publish a service. The defconfig
force-loads `libNativeMdss.a`, and the kernel personality matches `qcom,mdss_mdp`. The kernel
job has not compiled this link. A framebuffer
that half-drives a panel is a black screen that reads as a kernel panic to everyone who is
not looking at the log — and this board has no serial console to look at it on. The
`kWrittenRung` constant says rung 1; rung 5 is what changes that.

## The touch path

`msm8992-chi.dtsi` on the talkman line includes `common/touch.dtsi`. The 950 XL chi file
includes the same file. The node is `i2c@f9923000`, compatible `qcom,i2c-msm-v2`, window
`0xf9923000` / `0x1000`, interrupt GIC SPI 95, output clock 400 kHz. The child is
`synaptics,rmi4` at 7-bit address `0x4b`. Reset GPIO is 38. IRQ GPIO is 77.
`display-coords` is `<0 0 1439 2559>`. The supplies named in that file are `pm8994_lvs1`
and `pm8994_l22`. The pinctrl label `ts_active` is not in the pinctrl file read with this
node, so this driver names no pin pair.

`NativeRmi4` maps that window and reads `QUP_HW_VERSION` (`0x30`), `QUP_CONFIG` (`0x0`),
`QUP_STATE` (`0x4`) and `QUP_I2C_STATUS` (`0x404`). An all-ones version stops the read.
The driver writes no register and starts no transfer, so the RMI4 device is not read.
`kWrittenRung` is Identity. The archive is listed in `board.toml`. The force-load
line includes `libNativeRmi4.a`, and the kernel table matches `i2c@f9923000`.
Kernel run 46184420378 built revision `0b88612`. `nm` of that image shows
`NativeRmi4` 28. The string `i2c@f9923000` is present. `archive-08` built
`libNativeRmi4.a`. The image is not loaded. The reader does not read the touch
chip and does not start a transfer. `NativeUsbBam` and `NativeDwc3` are still
28 in that file. The older image from run 46183213574 shows `NativeRmi4` 0.
Host checks: 31.

## The PMIC arbiter

`msm8992.dtsi` names the controller `qcom,spmi@fc4c0000`, compatible
`qcom,spmi-pmic-arb`. The `reg` list is core `0xfc4cf000` / `0x1000`, intr
`0xfc4cb000` / `0x1000`, cnfg `0xfc4ca000` / `0x1000`. The interrupt is GIC SPI 190.
`spmi-pmic-arb.c` reads `PMIC_ARB_VERSION` at offset 0 of the core window.
`PMIC_ARB_V2_MIN` is `0x20010000`. All ones is an empty window and is not version 2.
This node's `reg` list does not name the `obsrvr` or `chnls` windows a command uses,
so those windows are not in the ADT.

`NativeSpmi` maps the core window and reads the version. It writes no command.
`msm-pmi8994.dtsi` puts the fuel gauge on SPMI slave 2. The soc peripheral is
`0x4000` and the battery peripheral is `0x4100`. Those addresses are not offsets in
the core window, and this driver does not read them. `msm8992-chi.dtsi` selects
`microsoft_bvt5e_3000mah` (3000 mAh). The 3340 mAh file in the same directory is
not that include. The archive is listed in `board.toml`. The force-load line
includes `libNativeSpmi.a`, and the kernel table matches `spmi@fc4cf000`.
Kernel run 46186693753 built revision `825038d`. `nm` of that image shows
`NativeSpmi` 28. The string `spmi@fc4cf000` is present. `archive-09` built
`libNativeSpmi.a`. The image is not loaded. The reader does not read the
fuel gauge and does not write a command. `NativeSpeakerBus`, `NativeRmi4`,
`NativeDwc3`, and `NativeUsbBam` are still 28 in that file. The older image
from run 46185346254 shows `NativeSpmi` 0. Host checks: 16.

## The USB controller

`msm8992.dtsi` names the parent `ssusb@f9200000`, compatible
`qcom,dwc-usb3-msm`. That node starts disabled. The child is `dwc3@f9200000`,
compatible `synopsys,dwc3`, window `0xf9200000` / `0xfc000`, interrupt GIC SPI
131. The parent also has a 4-byte window at `0xfd4ab000` and wrapper interrupts
133 and 180. This driver does not map that window and does not claim those
interrupts.

`msm8992-chi.dtsi` sets the parent `status` to `ok`. The child sets
`maximum-speed` to `high-speed` and `no-set-vbus-power`. The same file gives
`qcom,hsphy-init-host` as `0x00D191A4` and `qcom,hsphy-init` as `0x00D1D9A4`.
Those words program the PHY. This driver does not write them and does not set
VBUS.

`drivers/usb/dwc3/core.h` puts `GSNPSID` at `0xc120`. `dwc3_core_init` reads
that word and requires the high half to be `0x55330000`. The low half is the
revision only when that half matches. All ones is an empty window and is not
that ID. The next calls in that function are `dwc3_core_reset` and a `DCTL`
soft-reset write. `NativeDwc3` stops after the read.

`dwc3_readl` subtracts `0xc100` because `dwc3_probe` ioremaps from the
device-tree base plus `0xc100`. The addend for `GSNPSID` in that mapping is
`0x20`. This driver maps the device-tree window, so the read offset stays
`0xc120`.

The archive is listed in `board.toml`. The force-load line includes
`libNativeDwc3.a`, and the kernel table matches `dwc3@f9200000`.
Kernel run 46183213574 built revision `b0ad7ee`. `nm` of that image shows
`NativeDwc3` 28. The string `dwc3@f9200000` is present. `archive-10` built
`libNativeDwc3.a`. The image is not loaded. The reader does not reset the
controller and does not start USB. `NativeUsbBam` is still 28 in that file.
The older image from run 46181713871 shows `NativeDwc3` 0. Host checks: 30.

## The crypto engine

`msm8992.dtsi` names the controller `qcrypto@fd440000`, compatible
`qcom,qcrypto`. The windows are crypto-base `0xfd440000` / `0x20000` and BAM
`0xfd444000` / `0x9000`. The interrupt is GIC SPI 236. `qcom,ce-hw-instance`
is 1. `qcom,bam-pipe-pair` is 2. `qcedev@fd440000` names the same two windows,
so the device tree has one node. `qseecom` names a QSEE instance 0. That
instance has no register window in this file.

`drivers/crypto/msm/qcryptohw_50.h` puts `CRYPTO_VERSION_REG` at `0x1a000`.
The major revision is bits 31–24 and the probe accepts major 5. The minor is
bits 23–16. The step is bits 15–0. Those fields are a revision only when the
major is 5. All ones is an empty window and is not crypto 5. The probe then
reads `CRYPTO_ENGINES_AVAIL` at `0x1a108`. `qce_open` enables the clock before
that read and programs the BAM after it. `CRYPTO_GOPROC_REG` is `0x1a120`.
`NativeQce` reads the version and the engines word. It does not enable the
clock, write `GOPROC`, or program the BAM.

The archive is listed in `board.toml`. The force-load line includes
`libNativeQce.a`, and the kernel table matches `qcrypto@fd440000`.
Kernel run 46187933127 built revision `323001a`. `nm` of that image shows
`NativeQce` 28. The string `qcrypto@fd440000` is present. `archive-11` built
`libNativeQce.a`. The image is not loaded. The reader does not enable the
clock and does not write `GOPROC`. `NativeSpmi`, `NativeSpeakerBus`,
`NativeRmi4`, `NativeDwc3`, and `NativeUsbBam` are still 28 in that file.
The older image from run 46186693753 shows `NativeQce` 0. Host checks: 27.

## The SLIMbus controller

`msm8992.dtsi` names the controller `slim@fe12f000`, compatible
`qcom,slim-ngd`. The windows are `slimbus_physical` `0xfe12f000` / `0x2c000`
and BAM `0xfe104000` / `0x20000`. The core interrupt is GIC SPI 163. The BAM
interrupt is GIC SPI 164. `cell-index` is 1. `qcom,apps-ch-pipes` is
`0x60000000`. `qcom,ea-pc` is `0x110`. The child `tomtom_codec` is compatible
`qcom,tomtom-slim-pgd`, variant `WCD9330`, and its reset is TLMM GPIO 68.
This tree has one node for the controller. The codec is not a second node.

`drivers/slimbus/slim-msm-ngd.c` `ngd_slim_power_up` reads one word at the
base of `slimbus_physical`. The version is the high 16 bits. `COMP_CFG_V1`
is offset 0. `COMP_CFG_V2` is offset 4, and the read is not that register.
All ones is an empty window. A zero high half is not a generation. A
non-zero high half selects the V2 NGD block. For cell 1 that block is
`0x1000`, and the V1 block is `0x800`. The same function then reads
`NGD_STATUS` and writes `NGD_CFG`. `NativeSlim` stops after the version
word. It does not vote QMI power, read `NGD_STATUS`, write `NGD_CFG`, or
program the BAM. It does not toggle GPIO 68.

`common/audio.dtsi` on the talkman branch puts the loudspeaker on
`i2c@f9924000`. The compatible string is `ti,tas2552`. The address is
`0x40`. PM8994 GPIO 12 enables that amplifier. This driver does not open
that bus.

The archive is listed in `board.toml`. The force-load line includes
`libNativeSlim.a`, and the kernel table matches `slim@fe12f000`.
Kernel run 46188947104 built revision `fac9b37`. `nm` of that image shows
`NativeSlim` 28. The string `slim@fe12f000` is present. `archive-12` built
`libNativeSlim.a`. The image is not loaded. The reader does not write
`NGD_CFG`, does not start the codec, and does not play sound. `NativeQce`,
`NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`, `NativeDwc3`, and
`NativeUsbBam` are still 28 in that file. The older image from run
46187933127 shows `NativeSlim` 0. Host checks: 37.

## The CSI decoder

`msm8992-camera.dtsi` names CSID0 `qcom,csid@fda08000`, compatible
`qcom,csid-v3.1`. The window is `0xfda08000` / `0x400`. The interrupt is
GIC SPI 51. `cell-index` is 0. CSID1 is `0xfda08400` / `0x400`, CSID2 is
`0xfda08800` / `0x400`, and CSID3 is `0xfda08c00` / `0x100`. This tree has
one node, for CSID0.

`msm_csid_3_1_hwreg.h` puts the hardware version at offset 0. The reset
command is offset `0xc` and the table's reset value is `0x7fff`. The same
table's `csid_version` is `0x30010000`. `msm_csid.c` names that constant
`CSID_VERSION_V31` and selects it for `qcom,csid-v3.1`. All ones is an
empty window. `msm_csid_init` enables the regulator, the GDSC and the
clocks, reads the version, and then `msm_csid_reset` writes offset `0xc`.
`NativeCsid` reads the version. It does not enable those supplies and it
does not write the reset.

`talkman-camera.dtsi` names the rear sensor `mot_imx230`. Its CSIPHY index
is 0 and its CSID index is 0. `qcom,csi-lane-assign` on that sensor and on
CSID0 is `0x0423`. The front camera node and the iris camera node are
`status = "disabled"`. This driver does not write the lane assign and it
does not read the sensor.

The archive is listed in `board.toml`. The force-load line includes
`libNativeCsid.a`, and the kernel table matches `csid@fda08000`.
Kernel run 46190282169 built revision `1f02bf9`. `nm` of that image shows
`NativeCsid` 28. The string `csid@fda08000` is present. `archive-13` built
`libNativeCsid.a`. The image is not loaded. The reader does not write the
reset, does not enable the clock, and does not read the sensor. `NativeSlim`,
`NativeQce`, `NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`, `NativeDwc3`,
and `NativeUsbBam` are still 28 in that file. The older image from run
46188947104 shows `NativeCsid` 0. Host checks: 27.

## The IPA

`msm8992.dtsi` names the block `qcom,ipa@fd4c0000`, compatible `qcom,ipa`.
The `ipa-base` window is `0xfd4c0000` / `0x29000`. The `bam-base` window is
`0xfd4c4000` / `0x15820`. The core interrupt is GIC SPI 301. The BAM
interrupt is GIC SPI 300. `qcom,ipa-hw-ver` is 3. `msm_ipa.h` names 3
`IPA_HW_v2_0` and names 5 `IPA_HW_v2_5`. `qcom,ipa-hw-mode` is 0.
`qcom,ee` is 2. The clock name is `core_clk`.

`ipa_reg.h` puts `IPA_REG_BASE_OFST_v2_0` at `0x20000` and
`IPA_VERSION_OFST` at `0x34`. The word this rung reads is therefore offset
`0x20034` of `ipa-base`. `IPA_COMP_HW_VERSION_OFST` is `0x30` and is not
that read. `IPA_COMP_SW_RESET_OFST` is `0x3c`. `IPA_COMP_CFG_OFST` is
`0x38`. `IPA_REG_BASE_OFST_v2_5` is `0x40000`, and that base puts the
version word outside this window.

`ipa_init` enables the clock and maps `ipa-base` plus `0x20000`.
`ipa_init_hw` then writes 1 and 0 to the soft reset, writes 1 to
`COMP_CFG`, and reads the version. A version word of 0 returns `-EFAULT`.
The header does not publish a generation field in that word. All ones is
an empty window. `NativeIpa` maps the device-tree window and reads offset
`0x20034`. It does not map from base plus `0x20000`, because that map
extends past `0x29000`. It does not map `bam-base`. It does not enable
the clock. It does not write the soft reset or `COMP_CFG`.

The archive is listed in `board.toml`. The force-load line includes
`libNativeIpa.a`, and the kernel table matches `ipa@fd4c0000`.
Kernel run 46191473429 built revision `5977e68`. `nm` of that image shows
`NativeIpa` 28. The string `ipa@fd4c0000` is present. `archive-14` built
`libNativeIpa.a`. The image is not loaded. The reader does not enable the
clock, does not write the soft reset, and does not move network packets.
`NativeCsid`, `NativeSlim`, `NativeQce`, `NativeSpmi`, `NativeSpeakerBus`,
`NativeRmi4`, `NativeDwc3`, and `NativeUsbBam` are still 28 in that file.
The older image from run 46190282169 shows `NativeIpa` 0. Host checks: 30.

## The loudspeaker bus

`msm8992.dtsi` names the controller `i2c@f9924000`, compatible
`qcom,i2c-msm-v2`. The window is `0xf9924000` / `0x1000`. The interrupt is
GIC SPI 96. `qcom,clk-freq-out` is 100 kHz. This is BLSP1 QUP2. The touch
controller is the same compatible at `0xf9923000` and is a different window.

`include/linux/i2c/i2c-msm-v2.h` puts `QUP_HW_VERSION` at offset `0x30`,
`QUP_CONFIG` at 0, `QUP_STATE` at 4, and `QUP_I2C_STATUS` at `0x404`.
All ones is an empty window. `NativeSpeakerBus` reads those four words.
The match string is the node name `i2c@f9924000`.

`audio.dtsi` puts `ti,tas2552` at address `0x40` on this bus. The enable
is PM8994 GPIO 12, and that GPIO starts low. The schematic label TLMM
GPIO 144 is not the production enable. `ti,pga-gain` is `0x16`. This
driver does not start a transfer, does not raise the enable, and does
not write the PGA.

The archive is listed in `board.toml`. The force-load line includes
`libNativeSpeakerBus.a`, and the kernel table matches `i2c@f9924000`.
Kernel run 46185346254 built revision `a79ff5d`. `nm` of that image shows
`NativeSpeakerBus` 28. The string `i2c@f9924000` is present. `archive-15`
built `libNativeSpeakerBus.a`. The image is not loaded. The reader does not
address the amplifier and does not start a transfer. `NativeRmi4`,
`NativeDwc3`, and `NativeUsbBam` are still 28 in that file. The older image
from run 46184420378 shows `NativeSpeakerBus` 0. Host checks: 23.

## The BLSP2 BAM

`msm8992.dtsi` names the controller `qcom,sps-dma@f9944000`, compatible
`qcom,sps-dma`. The window is `0xf9944000` / `0x19000`. The interrupt is
GIC SPI 239. `qcom,summing-threshold` is 10. BLSP1 is the same compatible
at `0xf9904000` and is not this node.

`qcom,sps` is compatible `qcom,msm_sps` and has no register window.
`sps.c` selects the NDP map for that compatible. `bam.c` puts the NDP
`REVISION` at offset `0x4` and `CTRL` at offset 0. The revision field is
the low 8 bits. Values `2` through `0x2f` are the published range.
`DESC_CNT_TRSHLD` is offset `0x8`. `SW_REVISION` is offset `0x80`.

`bam_init` reads the revision first. It then writes `CTRL` reset and
enable, and writes the summing threshold. `NativeBlspBam` reads offset
`0x4` only. All ones is an empty window. A zero word is below the
minimum. The driver does not write `CTRL` and does not write offset
`0x8`. It does not read `SW_REVISION`. The match string is the node name
`qcom,sps-dma@f9944000`. The UART core at `0xf995e000` is not mapped.

The archive is listed in `board.toml`. The force-load line includes
`libNativeBlspBam.a`, and the kernel table matches `qcom,sps-dma@f9944000`.
Kernel run 46192514498 built revision `af1b9ad`. `nm` of that image shows
`NativeBlspBam` 28. The string `qcom,sps-dma@f9944000` is present. The BLSP1
node `qcom,sps-dma@f9904000` is absent. `archive-16` built `libNativeBlspBam.a`.
The image is not loaded. The reader does not write `CTRL` and does not write
the summing threshold. `NativeIpa`, `NativeCsid`, `NativeSlim`, `NativeQce`,
`NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`, `NativeDwc3`, and
`NativeUsbBam` are still 28 in that file. The older image from run
46191473429 shows `NativeBlspBam` 0. Host checks: 28.

## The GICv2 distributor

`msm8992.dtsi` names the controller `interrupt-controller@f9000000`,
compatible `qcom,msm-qgic2`. The distributor is `0xf9000000` / `0x1000`.
The CPU interface is `0xf9002000` / `0x1000`.

`include/linux/irqchip/arm-gic.h` puts `GIC_DIST_CTR` at offset `0x4` and
`GIC_DIST_CTRL` at offset 0. `gic_init_bases` reads `GIC_DIST_CTR` and
keeps the low 5 bits. The line count is `(field + 1) * 32`. A count above
1020 becomes 1020. A zero word is 32 lines. All ones is an empty window.
`gic_dist_init` then writes 0 to `GIC_DIST_CTRL`.

`NativeQgic2` maps the distributor and reads offset `0x4`. It does not
map the CPU interface. It does not write `GIC_DIST_CTRL` or
`GIC_CPU_CTRL`. This driver does not change ArmCpu.

The archive is listed in `board.toml`. The force-load line includes
`libNativeQgic2.a`, and the kernel table matches `intc`. Kernel run
46193538141 built revision `9ebc817`. `nm` of that image shows `NativeQgic2`
28. The device path `/arm-io/intc` is present. `interrupt-controller@f9000000`
and `qcom,msm-qgic2` are absent. `archive-17` built `libNativeQgic2.a`. The
image is not loaded. The reader does not write `GIC_DIST_CTRL`, does not map
the CPU interface, and does not change the CPU. `NativeBlspBam`, `NativeIpa`,
`NativeCsid`, `NativeSlim`, `NativeQce`, `NativeSpmi`, `NativeSpeakerBus`,
`NativeRmi4`, `NativeDwc3`, and `NativeUsbBam` are still 28 in that file. The
older image from run 46192514498 shows `NativeQgic2` 0. Host checks: 20.

## The PRNG

`msm8992.dtsi` names the block `qcom,msm-rng@f9bff000`, compatible
`qcom,msm-rng`. The window is `0xf9bff000` / `0x200`.

`PRNG_CONFIG` is offset `0x104`. Bit 1 is the hardware enable.
`PRNG_LFSR_CFG` is offset `0x100`. `NativePrng` reads offset `0x104`
only. All ones is an empty window. A zero word has bit 1 clear. The
driver does not enable the clock and does not write the LFSR.

The archive is listed in `board.toml`. The force-load line includes
`libNativePrng.a`, and the kernel table matches `rng@f9bff000`. Kernel run
46195246203 built revision `4d0c311`. `nm` of that image shows `NativePrng`
28. The string `rng@f9bff000` is present. `qcom,msm-rng` is absent.
`archive-18` built `libNativePrng.a`. The image is not loaded. The reader
does not enable the clock, does not write the LFSR, and does not produce
random numbers. `NativeQgic2`, `NativeBlspBam`, `NativeIpa`, `NativeCsid`,
`NativeSlim`, `NativeQce`, `NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`,
`NativeDwc3`, and `NativeUsbBam` are still 28 in that file. The older image
from run 46193538141 shows `NativePrng` 0. Host checks: 21.

## The CoreSight ETF

`msm8992-coresight.dtsi` names the block `tmc@fc325000`, compatible
`arm,coresight-tmc`. The window is `0xfc325000` / `0x1000`. The ETR at
`0xfc326000` shares that compatible and is not a second node.

`DEVID` is offset `0xFC8`. Bits 6–7 are the config type. 0 is ETB, 1 is
ETR, and 2 is ETF. `NativeTmc` reads offset `0xFC8` only. All ones is an
empty window. A zero word is ETB. The driver does not write `LAR` or
`TMC_CTL`. The match string is the node name `tmc@fc325000`.

The archive is listed in `board.toml`. The force-load line includes
`libNativeTmc.a`, and the kernel table matches `tmc@fc325000`. Kernel run
46196194368 built revision `85d1363`. `nm` of that image shows `NativeTmc`
28. The string `tmc@fc325000` is present. `arm,coresight-tmc` is absent.
`archive-19` built `libNativeTmc.a`. The image is not loaded. The reader
does not write `LAR`, does not write `TMC_CTL`, and does not record a trace.
`NativePrng`, `NativeQgic2`, `NativeBlspBam`, `NativeIpa`, `NativeCsid`,
`NativeSlim`, `NativeQce`, `NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`,
`NativeDwc3`, and `NativeUsbBam` are still 28 in that file. The older image
from run 46195246203 shows `NativeTmc` 0. Host checks: 28.

## The JTAG fuse

`msm8992.dtsi` names the fuse `jtagfuse@fc4be024`, compatible
`qcom,jtag-fuse`. The window is `0xfc4be024` / `0x8`.

`OEM_CONFIG0` is offset 0 and `OEM_CONFIG1` is offset 4. Bit 21 of the
first word is the all-debug disable. Bits 0, 1, 2, 3 and 8 of the second
word are the apps and DAP disable bits. `NativeJtagFuse` reads those two
words. All ones in either word stops the read. A zero pair has those bits
clear. The driver does not write the fuse. `arm,coresight-fuse` names the
same address and is not a second node.

The archive is listed in `board.toml`. The force-load line includes
`libNativeJtagFuse.a`, and the kernel table matches `jtagfuse@fc4be024`.
Kernel run 46197152469 built revision `fc09cc8`. `nm` of that image shows
`NativeJtagFuse` 28. The string `jtagfuse@fc4be024` is present.
`qcom,jtag-fuse` and `arm,coresight-fuse` are absent. `archive-20` built
`libNativeJtagFuse.a`. The image is not loaded. The reader does not write
the fuse and does not open the debug port. `NativeTmc`, `NativePrng`,
`NativeQgic2`, `NativeBlspBam`, `NativeIpa`, `NativeCsid`, `NativeSlim`,
`NativeQce`, `NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`, `NativeDwc3`,
and `NativeUsbBam` are still 28 in that file. The older image from run
46196194368 shows `NativeJtagFuse` 0. Host checks: 26.

## The memory-mapped timer

`msm8992.dtsi` names the timer `timer@f9020000`, compatible
`arm,armv7-timer-mem`. The control frame is `0xf9020000` / `0x1000`.
The device tree clock is 19,200,000 Hz. Frame 0 is `0xf9021000` /
`0x1000` with a second view at `0xf9022000`.

`arch_timer_mem_init` reads `CNTTIDR` at offset `0x08` and unmaps the
control frame before it maps a timer frame. Bit `4n` means frame `n` is
implemented. Bit `4n+1` means that frame has a virtual timer. Bits
`4n+2` and `4n+3` read as zero. `CNTCR` is offset 0. `NativeMemTimer`
reads offset `0x08` only. A reserved bit, including an all-ones word,
stops the decode. A zero word implements no frame. The driver does not
write `CNTCR` and does not map frame 0. The kernel-table match is the
node name `timer@f9020000`.

The archive is listed in `board.toml`. The force-load line includes
`libNativeMemTimer.a`, and the kernel table matches `timer@f9020000`.
Kernel run 46198382494 built revision `4799da0`. `nm` of that image shows
`NativeMemTimer` 28. The string `timer@f9020000` is present.
`arm,armv7-timer-mem` is absent. `archive-21` built `libNativeMemTimer.a`.
The image is not loaded. The reader does not write `CNTCR` and does not
map frame 0. `NativeJtagFuse`, `NativeTmc`, `NativePrng`, `NativeQgic2`,
`NativeBlspBam`, `NativeIpa`, `NativeCsid`, `NativeSlim`, `NativeQce`,
`NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`, `NativeDwc3`, and
`NativeUsbBam` are still 28 in that file. The older image from run
46197152469 shows `NativeMemTimer` 0. Host checks: 31.

## The CoreSight TPDM

`msm8992-coresight.dtsi` names the block `tpdm@fbb90000`, compatible
`qcom,coresight-tpdm`. The window is `0xfbb90000` / `0x1000`. The TPDA at
`0xfbb91000` is a different block and is not a second node.

`PIDR0` is offset `0xFE0`. `tpdm_probe` reads that word after it enables
the clock. Each of the 32 bits is a dataset flag. Bits 0–5 are named
IMPLDEF, DSB, CMB, TC, BC and GPR. `NativeTpdm` reads offset `0xFE0`
only. All ones is an empty window. A zero word has no datasets. The
driver does not enable the clock and does not write `LAR` or
`TPDM_CMB_CR`. The match string is the node name `tpdm@fbb90000`.

The archive is listed in `board.toml`. The force-load line includes
`libNativeTpdm.a`, and the kernel table matches `tpdm@fbb90000`.
Kernel run 46199233321 built revision `25006d1`. `nm` of that image shows
`NativeTpdm` 28. The string `tpdm@fbb90000` is present.
`qcom,coresight-tpdm` is absent. `archive-22` built `libNativeTpdm.a`.
The image is not loaded. The reader does not enable the clock, does not
write `LAR`, and does not write `TPDM_CMB_CR`. `NativeMemTimer`,
`NativeJtagFuse`, `NativeTmc`, `NativePrng`, `NativeQgic2`,
`NativeBlspBam`, `NativeIpa`, `NativeCsid`, `NativeSlim`, `NativeQce`,
`NativeSpmi`, `NativeSpeakerBus`, `NativeRmi4`, `NativeDwc3`, and
`NativeUsbBam` are still 28 in that file. The older image from run
46198382494 shows `NativeTpdm` 0. Host checks: 31.

## The JPEG codec

`msm8992-camera.dtsi` names the block `qcom,jpeg@fda1c000`, compatible
`qcom,jpeg`. The window is `0xfda1c000` / `0x400`. The DMA core at
`0xfdaa0000` uses `qcom,jpeg_dma` and is not a second node.

`JPEG_HW_VERSION` is offset 0. The published values are `0x10000000`
(8974 v1), `0x10010000` (8974 v2), and `0x10020000` (8994). `NativeJpeg`
reads offset 0 only. All ones is an empty window. A zero word is not a
published version. The driver does not write `JPEG_RESET` at offset `0x8`.
It does not map the VBIF window at `0xfda60000`. The match string is the
node name `qcom,jpeg@fda1c000`.

The archive is listed in `board.toml`. It is not on the force-load line, and
the kernel table has no row for it. Kernel run 46174539316 compiled the
archive. `nm` of that image shows `NativeJpeg` 0.

## The camera post-processor

`msm8992-camera.dtsi` names the block `qcom,cpp@fda04000`, compatible
`qcom,cpp`. The windows are the micro core `0xfda04000` / `0x100`, the VBIF
`0xfda80000` / `0x200`, and the version window `0xfda18000` / `0x8`. The
interrupt is SPI 49.

The hardware version is offset 0 of the version window. The published values
are `0x10010000`, `0x10010001`, `0x20000000`, `0x40000000`, `0x40010000`,
`0x50000000`, and `0x50010000`. `NativeCpp` maps the version window only and
reads offset 0. All ones is an empty window. A zero word is not one of those
values. The Linux init reads the VBIF window when the word is `0x40010000`
and may store `0x40000000` instead. This reader does not do that, so
`0x40010000` stays `0x40010000`. It does not write VBIF offset 4, and it
does not write the micro window. The match string is the node name
`qcom,cpp@fda04000`.

The archive is listed in `board.toml`. It is not on the force-load line, and
the kernel table has no row for it. Kernel run 46175606494 compiled the
archive. `nm` of that image shows `NativeCpp` 0.

## The camera I2C block

`msm8992-camera.dtsi` names the block `qcom,cci@fda0c000`, compatible
`qcom,cci`. The window is `0xfda0c000` / `0x1000`. The interrupt is SPI 50.
The cache node named `qcom,cci` is a frequency voter and is not this block.

The version word is offset 0. `msm_cci_init` reads it after the clocks, then
writes `CCI_RESET_CMD` at offset 4. A word at or above `0x10020000` is the
newer generation. That value is a split, not an exact chip id. A zero word
is the older generation. All ones is an empty window. `NativeCci` reads
offset 0 only. It does not enable the clocks, does not write the reset, and
does not toggle GPIO 17, 18, 19, or 20. The match string is the node name
`qcom,cci@fda0c000`.

The archive is listed in `board.toml`. It is not on the force-load line, and
the kernel table has no row for it. Kernel run 46177004746 compiled the
archive. `nm` of that image shows `NativeCci` 0.

## The first serial-bus DMA engine

`msm8992.dtsi` names the block `qcom,sps-dma@f9904000`, compatible
`qcom,sps-dma`. The window is `0xf9904000` / `0x19000`. The interrupt is
SPI 238. `qcom,msm_sps` selects the NDP map and has no window of its own.

The NDP revision is offset `0x4`. The low 8 bits must be in 2..`0x2f`.
`NativeBlsp1Bam` reads that word only. All ones is an empty window. A zero
field is below the minimum. The driver does not write `CTRL` at offset 0
and does not write the summing threshold at offset `0x8`. It does not read
`SW_REVISION` at offset `0x80` or the legacy revision at `0xf84`. The
window ends at `0xf991d000`, so the UART at `0xf991e000` and the touch QUP
at `0xf9923000` are outside it. BLSP2 at `0xf9944000` is a different node.
The match string is the node name `qcom,sps-dma@f9904000`.

The archive is listed in `board.toml`. It is not on the force-load line, and
the kernel table has no row for it. Kernel run 46178464937 compiled the
archive. `nm` of that image shows `NativeBlsp1Bam` 0.

## The USB DMA engine

`msm8992.dtsi` names the block `qcom,usbbam@f9304000`, compatible
`qcom,usb-bam-msm`. The window is `0xf9304000` / `0x9000`. The interrupt is
SPI 132. `qcom,msm_sps` selects the NDP map and has no window of its own.

The NDP revision is offset `0x4`. The low 8 bits must be in 2..`0x2f`.
`NativeUsbBam` reads that word only. All ones is an empty window. A zero
field is below the minimum. The driver does not write `CTRL` at offset 0
and does not write the override threshold `0x4001` at offset `0x8`. It does
not read `SW_REVISION` at offset `0x80` or the legacy revision at `0xf84`.
`qcom,disable-clk-gating` is a `CTRL` write after the revision read, and
this rung does not do that write. The node name `ssusb` is the DWC3 BAM, so
`qcom,ignore-core-reset-ack` is not applied here. The window ends at
`0xf930d000`. The DBM at `0xf92f8000` and the DWC3 window at `0xf9200000`
are outside it. BLSP1 at `0xf9904000` is a different node. The match string
is the node name `qcom,usbbam@f9304000`.

The archive is listed in `board.toml`. The force-load line includes
`libNativeUsbBam.a`, and the kernel table matches `qcom,usbbam@f9304000`.
Kernel run 46181713871 built revision `69653a9`. `nm` of that image shows
`NativeUsbBam` 28. The string `qcom,usbbam@f9304000` is present.
`archive-28` built `libNativeUsbBam.a`. The image is not loaded. The
reader does not move any data. Kernel run 46183213574 also shows
`NativeUsbBam` 28. The older image from run 46179988690 shows
`NativeUsbBam` 0.

## The CCI power sequencer

`msm8992-pm.dtsi` names the block `qcom,spm@f9065000`, compatible
`qcom,spm-v2`. The window is `0xf9065000` / `0x1000`. The version word is
offset `0xFD0`. Bits 31–28 are the major number. Bits 27–16 are the minor
number. The published pairs are 2.1 and 3.0. `NativeSaw` reads offset
`0xFD0` only. All ones is an empty window. A zero word is not a published
pair. The driver does not write `SPM_CTL` and does not map the cluster
window or the Q2S register at `0xf900d210`. The match string is the node
name `qcom,spm@f9065000`.

The archive is listed in `board.toml`. This revision puts `libNativeSaw.a`
on the force-load line and adds a kernel-table row whose match string is
`qcom,spm@f9065000`. Kernel run 46199233321 compiled the archive before that
selection. `nm` of that image shows `NativeSaw` 0. The selection has not
been measured. Host checks: 25.

## iOS visual effects (blur and the rest)

Blur, vibrancy and the material behind a sheet are not something UIKit draws. They are a render
pass over the content behind the layer, done by the render server while it composites; on iOS
16 that pass is a QuartzCore/RenderBox filter, and the GPU-backed paths for it go through
Metal. "Proper effects", then, is a statement about the compositor, not about a driver that
draws a blurred rectangle.

That gives an order, and this board is at the start of it:

| What an effect needs | State here |
| --- | --- |
| a panel the kernel still scans out after `ExitBootServices` | no driver: blocker 3 |
| the render server compositing into that surface | upstream userland, not started on this board |
| a Metal device (Metal, metal2vulkan, Turnip, NativeAdreno) | rung 1 of 6, and that rung publishes nothing |
| a client that draws | SpringBoard, from the staged iOS image |

Two consequences worth stating plainly. First, no effect of any kind can appear while there is
no display driver: nothing owns the panel after the firmware hands over, so there is no surface
for anything to composite into — blur is not the missing piece, the scanout is. Second, a port
can put an iOS UI on a panel before the GPU works: upstream's tb128fu notes have QuartzCore
drawing on the CPU and still reach the home screen with touch. Which filters that software path
runs, and what a backdrop looks like when it does, is not established here. The GPU ladder is
what makes the effects the ones iOS intends; the display driver is what lets any of them be
seen.

## The interrupt controller (GICv2)

The Lumia's controller is a GIC-400: GICv2, memory-mapped, with no redistributors. The
HackiOS kernel's driver (`osfmk/arm64/gic_v3_irq.c`) was GICv3-only — the CPU interface
through the `ICC_*_EL1` system registers and one redistributor frame per core — so a GICv2
machine had no timer, no inter-processor signal and no SPI. That is the change carried as
`ci/hackios-gic-v2.patch`:

| Part | What it does |
| --- | --- |
| Version | Reads the whole `compatible` list, not only its first name — `arm,gic-2`, `arm,gic-400` and `qcom,msm-qgic2` are a v2, `arm,gic-v3` a v3 — and checks it against `GICD_PIDR2`; the second `reg` window is the redistributor frames on a v3 and the CPU interface on a v2 |
| Per-CPU | GICv2: banked distributor registers for SGIs and the timer, `GICC_CTLR`/`PMR`/`BPR` for the interface. GICv3: redistributor frame and `ICC_*_EL1`, unchanged |
| Groups | A GICv2 with security extensions shows only Group 1 to a non-secure EL1, and only Group 0 to the secure side — which is what a machine with no EL3 is. A probe write to `GICD_IGROUPR` decides, and an interrupt marked with the other group is never delivered |
| SPIs | `GICD_IROUTER` on a v3, `GICD_ITARGETSR` on a v2; edge/level and priority the same on both |
| Firmware handover | The timers the firmware ran are stopped and their interrupts cleared before the CPU interface is enabled, because at that point of the start-up the stack an exception would land on is not the kernel's |
| Loader | A `gic_cpu` field per platform, `GIC2=1 xnuloader/build.sh` for a GICv2 machine, the Snapdragon's own list (`qcom,msm-qgic2`, `arm,gic-2`) and the GICC base in the device tree, the controller quieted just before the jump |
| QEMU | `QEMU_GIC_VERSION=2 qemu/run-ios.sh` selects `-M virt,gic-version=2` |

Verified on QEMU's `virt` machine with the same kernel and userland: with
`QEMU_GIC_VERSION=2` the kernel brings up the timer, takes the touch and display interrupts
and runs SpringBoard to the lock screen, and past it to the home screen; with
`QEMU_GIC_VERSION=3` the boot is the one this port already had. Both were run against the
images `userland/build.sh` makes and the kernel `xnu-build.sh` links.

The GICv2 machine's node is written the way the phone's ADT writes it, `qcom,msm-qgic2`
first and `arm,gic-2` after it, so that boot is also the test of the list path: the driver
took the v2 out of a list whose first name it does not look for (the earlier driver
compared only the first string, and would have called that node neither one). The kernel's
own line for it is `gic: compatible "qcom,msm-qgic2", PIDR2 revision 2, second region
10000/2000`; with the loader built for GICv3 the line says `arm,gic-v3` and the boot is
unchanged.

```sh
GIC2=1 xnuloader/build.sh           # the loader for a GICv2 machine (the default build is GICv3)
QEMU_GIC_VERSION=2 qemu/run-ios.sh  # -M virt,gic-version=2
```

A boot that takes its device tree from this repository's own ADT needs nothing more from
this driver. `scripts/make-lumia950-adt.py` writes the node as the phone's firmware does —
`qcom,msm-qgic2` then `arm,gic-2` in `compatible`, the distributor `0xf9000000` and the CPU
interface `0xf9002000` in `reg` — and `/arm-io`'s `ranges` is the identity window, so
`pe_arm_get_soc_base_phys()` is 0 and those two addresses are mapped as written. What is
left on that route is a display driver, blocker 3.

The HackiOS loader's own tree is the other case: it synthesizes a device tree and has no
MSM8992 platform entry, so a loader-built tree needs one (distributor `0xf9000000`, CPU
interface `0xf9002000`, six cores numbered in the second affinity field). The values are
already in the ADT generator above, so the entry is a table row, not a driver.

## Blockers

1. **The route is decided and the firmware environment is measured.** The phone boots its
   own Lumia950XLPkg UEFI and that firmware starts `UniXNU.efi` from EFIESP. Because this
   repository builds no firmware volume, `[firmware]` and `unixnu bootimg` stay unused. The
   chain ran on the phone on 2026-10-23 — BCD `bootsequence` → BootShim → `UEFI.elf` →
   `\EFI\BOOT\BOOTAA64.EFI` → the menu — with GOP drawing the cards and `ConIn` delivering
   volume-key input, and no `UniXNUDxe` entry: `SplashApp`'s `DiscoverAndBootApp` finds the
   removable-media name. `example = true` stays until the kernel route opens, not because
   the payload is unrun.
2. **The interrupt controller is GICv2** (`qcom,msm-qgic2`, no redistributors). The HackiOS
   kernel's interrupt driver now handles both: the version is read from the device tree and
   checked against `GICD_PIDR2`, the per-CPU bring-up uses the redistributor frames on a v3 and
   the memory-mapped GICC frame on a v2, and the SPI path targets by `GICD_IROUTER` or by
   `GICD_ITARGETSR` accordingly. It boots QEMU with `-M virt,gic-version=2` to the lock screen
   and still boots it with `gic-version=3`, and it reads the controller out of the whole
   `compatible` list, so the `qcom,msm-qgic2` node this repository's ADT generator writes is
   one it accepts; see "The interrupt controller (GICv2)". What is left is a display driver
   before anything can be seen, and — on the phone — the loader's EL1 requirement, which the
   first flash either satisfies or reports (see "Stage two: the kernel"). The HackiOS
   loader's own synthesized tree would still need an MSM8992 platform entry, but the phone
   does not use that loader.
3. **Display: rung 1 of 6, and the panel is still unowned.** `NativeMdss` maps the windows,
   proves the mdss domain is on and reads what the firmware left (MDSS/MDP revisions, the
   DSI enable word, the command stream, the video-timing words). It compares those with the
   Duke link and publishes no framebuffer. Both controllers are mapped and read.
   What is still missing is the part this driver does not send: the DSI PHY's PLL
   table and the panel's DCS init sequence, both of which are in the talkman kernel
   and neither of which is guessed. Lumia950XLPkg says its framebuffer depends on the stock
   Qualcomm UEFI and that MDP is not fully implemented, so after `ExitBootServices` there is
   no output until rung 4 scans something out. With no serial console either, this is the
   single most expensive missing piece, and it gates every visual effect on this board (see
   "iOS visual effects").
4. **PSCI is HVC and incomplete** on 8992/8994: no `SYSTEM_OFF`, no `SYSTEM_RESET`. The ADT
   tool takes a `psci_method`, so this is expressible, but SMP bring-up is unproven.
5. **No macOS here.** The kernel step needs Xcode; use the upstream macOS CI workflow or a
   Mac. `unixnu` on Windows can plan, not build.
6. **No hardware in this loop.** Every remaining rung needs the phone.
7. **The GPU stops at rung 1, and the rungs above it are arithmetic, not behavior.**
   `NativeAdreno418` maps the windows, brings a collapsed domain up through its GDSC if the
   hardware will let it, and reads the revision. Rung 3's page tables, rung 4's ring
   arithmetic and packet builders and rung 5's fence wait exist as host-tested cores; no
   driver programs any of them, and rung 5's clear is not written. Rung 2 still needs the RPM
   (SMD resource requests) and the OxiLi clocks, without which the GDSC write does not take
   effect and the log says so; rung 3 needs the SMMU contexts at `0xfdb10000`.
8. **Rung 4 needs firmware this repository does not carry.** An Adreno 418 command processor
   runs microcode. The phone's KGSL driver loads `a420_pm4.fw` and `a420_pfp.fw` by the
   bootstrap in "The Adreno 418 microcode load", and `CommandStream` has that plan, host-tested,
   including `CP_ME_INIT`. It does not have the two images, so a ring programmed now would be
   read by a CP that is not running. Mainline's linear load is a different plan and has no
   418 case. Two questions on the Metal side are named rather than assumed: upstream's plugin
   build targets iOS 17 while this board runs 16.7.16, and Turnip's a4xx support has to cover
   the AIR the 16.7.16 QuartzCore ships. Adreno 418's command stream is also its own — the
   `AdrenoPM4` kit upstream uses is A6xx-shaped, not a4xx, which is why the a4xx packets here
   follow `a4xx_submit` and the KGSL packet header.

## The CI jobs

> Before touching anything here, read
> [README_BEFORESTARTING!!!!!!!!!!!!!!.md](README_BEFORESTARTING!!!!!!!!!!!!!!.md). There is no
> macOS on this machine: the `kernel` job is the only thing that compiles a driver, and a
> green `validate` does not mean a driver built.

There is no Mac here, and the kernel step needs one — Xcode plus the iphoneos SDK. Upstream
solves that with a macOS runner, and the payload needs an EDK II toolchain that Windows does
not have either, so this repository carries
[.github/workflows/build.yml](.github/workflows/build.yml) with three jobs:

| Job | Runner | Trigger | What it does |
| --- | --- | --- | --- |
| `validate` | `ubuntu-latest` | every push and pull request | parses `board.toml` and the defconfig, compiles and runs both core tests, generates and checks the ADT, checks that the build driver accepts the board, and that the `example` guard still refuses to build |
| `payload` | `ubuntu-latest` | manual, `target=payload` (the default) | installs clang, lld and the EDK II host tools, clones Mu_Basecore, builds `UniXNU.efi` and `DarwinBoot.efi`, stages `out/payload` and checks it |
| `kernel` | `macos-latest` | manual, `target=kernel` | installs the Homebrew toolchain, fetches the Apple references, runs the XNU build, compiles `NativeSdhci`, links, and merges the image with the pinned kernelcache |

UniXNU's 16.x support travels as `ci/unixnu-16x.patch`: the overlay and the per-line patch
selection belong in UniXNU, but this account cannot push to `UniXNU/UniXNU`. Both CI jobs
apply the shim to their checkout and treat an already-applied shim as a no-op, so the moment
the change is upstream the shim can be deleted without touching the jobs. The build driver
still comes from UniXNU `main`; only the patch selection and its overlay are carried.

The `kernel` job compiles and links the 16.x source line, then merges the image with the
pinned 16.7.16 kernelcache through `[kernel.prelink]`. Every stop fails the job: there is no
gate left to tolerate. The job proves the merge rather than trusting its exit status — the
output is parsed as a Mach-O, and the report must name components, rebindings and sparse
index entries. The image, the prelinked candidate, the report and every log travel in the
`lumia950-kernel` artifact.

That job is the first real test of `NativeSdhci.cpp`: it compiles with `-Wall -Wextra
-Werror` against the recorded kernel ABI and asserts the object is an ARM64 `MH_OBJECT`.

Trigger a job from **Actions → build → Run workflow**, or with the CLI. The dispatch input
picks the job, so a payload build does not also start the six-hour macOS one:

```sh
gh workflow run build.yml -f target=payload
gh run watch

gh workflow run build.yml -f target=kernel
```

## Commands

```sh
# from the UniXNU checkout, with this directory beside it
py -3 unixnu defconfig lumia950_defconfig -D ../lumia950
py -3 unixnu status -D ../lumia950
py -3 unixnu build kernel --dry-run -D ../lumia950     # refuses: example = true

# host test of the driver cores (84 eMMC + 244 GPU + 114 display + 31 touch + 16 arbiter + 30 USB + 27 crypto checks)
# The GitHub validate step runs the first three. It does not run the touch, arbiter, USB, or crypto test.
cd lumia950 && scripts\test-core.bat

# the addon a rung-6 plugin would travel in: layout, bundle, iOS target
py -3 scripts/check-gpu-addon.py --self-test
py -3 scripts/check-gpu-addon.py build/gpu-addon.bin

# a screenshot is this panel's or it is not evidence
py -3 scripts/check-screenshot.py out/lockscreen.png
```

The hardware rung is the staged payload on EFIESP, not a boot image: `unixnu bootimg` packs a
firmware volume for an Android bootloader, and a Lumia has none. The kernel step stays
`unixnu build kernel` on macOS.
