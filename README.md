# Smart-Home-System
Academic project for the "Programming" course.

# Features
- Management of virtual devices
- Sensor emulation
- Automated scenarios
- Energy consumption monitoring
- Web interface

# Technologies
- CMake
- C++20
- Visual Studio 2022 or newer
- vcpkg (manifest mode)
- GitHub

# Build on Windows

## Requirements

- Visual Studio 2022 or newer with the **Desktop development with C++** workload
- CMake 3.21 or newer and Ninja (Visual Studio installs these components)
- Git
- vcpkg

## One-time setup per computer

1. Clone vcpkg outside this repository and bootstrap it. For example, in PowerShell:

   ```powershell
   git clone https://github.com/microsoft/vcpkg.git C:\dev\vcpkg
   & C:\dev\vcpkg\bootstrap-vcpkg.bat
   ```

2. Set `VCPKG_ROOT` to that local vcpkg folder. For example:

   ```powershell
   setx VCPKG_ROOT "C:\dev\vcpkg" 
   ```

   The path is provided as an example. Specify the path to your vcpkg.

3. Restart Visual Studio after setting the environment variable.

## Build the project

Clone this repository and open its root folder in Visual Studio. Select the `x64-debug` CMake configure preset and start the build. On the first configure, vcpkg reads `vcpkg.json` and downloads/builds Crow and its dependencies automatically. The manifest pins the Crow version and registry baseline so team members resolve the same package versions.

From a command prompt where CMake and Ninja are available, the equivalent commands are:

```powershell
cmake --preset x64-debug
cmake --build out/build/x64-debug
```

Do not commit local vcpkg installations or generated build directories.
