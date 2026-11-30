# chipchapa
<div align="center">

![C++](https://img.shields.io/badge/Language-C%2B%2B17-00599C?logo=c%2B%2B) ![SDL3](https://img.shields.io/badge/Graphics-SDL3-blue?logo=sdl) ![CMake](https://img.shields.io/badge/Build-CMake-green?logo=cmake) ![Ninja](https://img.shields.io/badge/Build-Ninja-lightgrey) ![License](https://img.shields.io/badge/License-MIT-yellow) ![Emulator](https://img.shields.io/badge/Emulator-CHIP--8-purple) ![Status](https://img.shields.io/badge/Status-WIP-orange)

![Last commit](https://img.shields.io/github/last-commit/ayarana/chipchapa) ![Stars](https://img.shields.io/github/stars/ayarana/chipchapa) ![Issues](https://img.shields.io/github/issues/ayarana/chipchapa) ![Repo size](https://img.shields.io/github/repo-size/ayarana/chipchapa) ![Top language](https://img.shields.io/github/languages/top/ayarana/chipchapa)

<img src="./images/chipichapapink.jpg" width="400px" alt="Chipi Chapa cats" />

<span style="font-size:10px">chipi chipi chapa ~</span>
</div>

A CHIP-8 interpreter project I'm tinkering with when adulting isn't eating all my time.

***

The project is now working and can run CHIP-8 games. You can download the rom files from [chip8Archive](https://github.com/JohnEarnest/chip8Archive) and run them with the emulator. It’s written in C++ and uses SDL3 for graphics and controls.

Next step is to implement the sound system and a GUI.

## Dependencies
- A C++17 compiler (I used g++ 13.2 from MinGW-w64 on Windows)
- [CMake](https://cmake.org/) 3.20 or newer
- [Ninja](https://ninja-build.org/) (optional, but it's what I used)
- [SDL3](https://github.com/libsdl-org/SDL/releases) (I used 3.4.20)
- A CHIP-8 ROM. Only the ones marked as `chip8` in the chip8Archive work, the SCHIP and XO-CHIP ones don't.

**Windows:** download `SDL3-devel-<version>-mingw.tar.gz` from the SDL releases page and extract it somewhere. The `x86_64-w64-mingw32` folder inside it is the one you'll point CMake to.

**Linux (not tested yet, I only ran it on Win 11):** install the SDL3 dev package from your package manager, if your distro already has it:

```bash
# Debian/Ubuntu (newer releases)
sudo apt install build-essential cmake ninja-build libsdl3-dev
# Fedora
sudo dnf install gcc-c++ cmake ninja-build SDL3-devel
# Arch
sudo pacman -S base-devel cmake ninja sdl3
```

If your distro doesn't have SDL3 yet, you'll need to build it from source, see the SDL repository.

## How to Run
1. Clone the repository:

   ```bash
   git clone https://github.com/ayarana/chipchapa
   ```
2. Navigate to the project directory:

   ```bash
   cd chipchapa
   ```

3. Build the project using CMake:

   **Windows**, pointing `CMAKE_PREFIX_PATH` to the SDL3 folder you extracted (mine was `C:/Users/USERNAME/libs/SDL3/SDL3-3.4.20/x86_64-w64-mingw32`):

   ```bash
   cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=path/to/SDL3/x86_64-w64-mingw32 -DCMAKE_CXX_COMPILER=g++
   cmake --build build
   ```

   The build copies `SDL3.dll` next to the `.exe`, so you don't need to do it by hand.

   **Linux**, no need to set the prefix path if SDL3 was installed by the package manager (remove `-G Ninja` if you don't have Ninja):

   ```bash
   cmake -S . -B build -G Ninja
   cmake --build build
   ```
4. Run the emulator with a CHIP-8 ROM file:

   ```bash
   ./build/chipchapa path/to/your/rom.ch8
   ```

    Example of the game Cave Explorer running on the emulator on a Win 11 PC:
    <br>
    <div align="center">
        <img src="./images/chip8.gif" alt="CHIP-8 Emulator playing Cave Explorer" width="400px" />
    </div>
    <br>

    ```powershell
    .\build\chipchapa.exe C:\Users\USERNAME\roms\chip8Archive\caveexplorer.ch8 
    ```

## Credits & Acknowledgments
Huge thanks to these incredible resources that are helping me along the way:
- [Cowgod's CHIP-8 Technical Reference](http://devernay.free.fr/hacks/chip8/C8TECH10.HTM#0.0) for the documentation and resources.
- [Tobias V. Langhoff](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/) for the great guide on writing a CHIP-8 emulator.