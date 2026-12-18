# Daz To Unreal - Daz Studio Plugin
This is the Daz Studio side plugin for the Daz To Unreal tool.
## Building the Plugin for Windows
To buid this plugin you need the Daz Studio SDK https://www.daz3d.com/daz-studio-4-5-sdk

1) This project requires cmake to build. You can download cmake at https://cmake.org/download/ or you can use Visual Studio 2017+ or other IDEs that support cmake.
2) If using Cmake-GUI instructions:
    a) Click "Browse Source" and browse to DazToRuntime folder location.
    b) Click "Browse Build" and select where you would like your output build location to be.
    c) Click "Configure" and choose what generation you would like. Then click "Finish". This should start the generation and eventually fail.
    d) Select "DAZ_SDK_DIR" and browse to the location that you install the Daz Studio 4.5 SDK. IE: "C:\Daz 3D\Applications\Data\DAZ 3D\My DAZ 3D Library\DAZStudio4.5+ SDK"
    e) Optional: Select "DAZ_STUDIO_EXE_DIR" to be the location that you install Daz Studio. IE: "C:\Daz 3D\Applications\64-bit\DAZ 3D\DAZStudio4". This will copy the .DLL output into the Daz Studio\plugins folder for you when you build.
    e) Select "Generate". You should now have your project setup for building. 
3) If using VS2019 instructions:
    a) Open VS2019 and click on File->Open->CMake and browse to DazToRuntime folder location.
    b) Right click CMakeList.txt and select "CMake settings for DazRuntimePlugins". 
    c) Select "DAZ_SDK_DIR" and browse to the location that you install the Daz Studio 4.5 SDK. IE: "C:\Daz 3D\Applications\Data\DAZ 3D\My DAZ 3D Library\DAZStudio4.5+ SDK"
    d) Optional: Select "DAZ_STUDIO_EXE_DIR" to be the location that you install Daz Studio. IE: "C:\Daz 3D\Applications\64-bit\DAZ 3D\DAZStudio4". This will copy the .DLL output into the Daz Studio\plugins folder for you when you build.
    e) In VS2019 Change build output from "Current Document" up at the top to be "dzunrealbridge.dll".

## Building for Daz Studio 6
Daz Studio 6.25 and 6.26 each load only a plugin built with their own SDK, so a release needs two builds. You need Visual Studio 2022 or its Build Tools, CMake 3.22 to 3.31 (CMake 4 rejects this project), the Daz Studio SDK for each version, and Qt 6.10 (msvc2022_64) with the Qt 5 Compatibility Module.

Visual Studio 2022 and its Build Tools include CMake when the "C++ CMake tools for Windows" component is installed. Run the commands below in a "Developer Command Prompt for VS 2022", and check the version there first with `cmake --version`.

After cloning, and again after every `git pull`, run `git submodule update --init` to get the matching dzbridge-common. Then, from the root of the repository, run these for each version, with a separate build folder for each:

```
cmake -S . -B out/build/ds6.25-cmake -G "Visual Studio 17 2022" -A x64 -DDAZ6=ON -DDAZ_SDK_DIR="<Daz Studio 6.25 SDK>" -DCMAKE_PREFIX_PATH="<Qt>/6.10.1/msvc2022_64" -DFBX_SDK_DIR="<FBX SDK>" -DALEMBIC_DIR="<Alembic>" -DIMATH_DIR="<Imath>" -DOPENSUBDIV_DIR="<OpenSubdiv>" -DOPENSUBDIV_INCLUDE="<OpenSubdiv>/include" -DOPENSUBDIV_LIB="<OpenSubdiv>/lib/osdCPU.lib"
cmake --build out/build/ds6.25-cmake --config Release
```

For 6.26, use `out/build/ds6.26-cmake` and the 6.26 SDK. `OPENSUBDIV_INCLUDE` and `OPENSUBDIV_LIB` above are for an installed copy of OpenSubdiv; leave them out if `OPENSUBDIV_DIR` is the OpenSubdiv source folder, built in its `build` folder.

Configure prints the Daz Studio and CMake versions, for example `Building for Daz Studio 6.25 with CMake 3.31.6`. The result is `bin/Release/dsp_daztounreal.dll` in the build folder. Both versions produce the same file name, because Daz Studio 6 only loads plugins named `dsp_*.dll`.

To ship them, copy each one to the Unreal plugin's matching folder:
* `UnrealPlugin/DazToUnreal/Resources/DazStudio6_25/dsp_daztounreal.dll`
* `UnrealPlugin/DazToUnreal/Resources/DazStudio6_26/dsp_daztounreal.dll`
