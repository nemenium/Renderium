[![Discord](https://img.shields.io/discord/1457377750355808401?style=for-the-badge&logo=discord&logoColor=white&label=Discord&color=5865F2)](https://discord.gg/sGFbrSjJ8D)

# Renderium

<img align="right" width="20%" src="Renderium_logo.png">

`Renderium` is cross-platform, modern graphics API that can translate your gpu instructions to the optimal underlying graphics API. The library also has a modular structure which allows for custom shading languages and the customization of other parts. `Renderium` is extremely similar to the WebGPU standard making it effortless for WebGPU users or for people beginning with graphics. 

*!!!This project is currently in development!!!*
<br clear="right"/>

## Currently supported backend graphics API
> * Vulkan

This graphics API's main shading language is `slang`, which is great because `slang` is cross-platform and flexible, making it easy to learn and convert your old shaders to it.

## Build and run the triangle

To run the demo, you will need CMake 4.2 or newer, a C++23-capable compiler and the Vulkan SDK. CMake downloads GLFW and Slang during configuration, so an internet connection is required for the first time you configure the project.

From the repository root, configure and build the sandbox:

```sh
cmake -S . -B build
cmake --build build --target sandbox
```

On macOS or Linux, run it with:

```sh
./build/bin/sandbox
```

On Windows with the Visual Studio generator, run:

```powershell
cmake --build build --config Debug --target sandbox
.\build\bin\Debug\sandbox.exe
```

The demo opens a window and requires a working Vulkan driver and desktop session.

## Updates?

`Renderium` is getting updates regularly.

Right now, this project is a work in progress that will later work in hand with `Obsidium` to act as the graphical backend.
