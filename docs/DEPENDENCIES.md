# Dependencies

**A list of required or recommended packages to use Mint.**

## Required
- CMake 3.20 (minimum)
- C17 Compiler (e.g. GCC/Clang)
- Ninja (optional, but recommended)
- Git (optional after cloning, but highly recommended)

## Linux specific
- pkg-config
- wayland-scanner
- wayland-client
- wayland-cursor
- wayland-egl
- xkbcommon
- X11 Development libraries
-   XRandR
-   Xinerama
-   XKB
-   Xcursor
-   XInput
-   Xext

## Windows-specific

**Development tool-chains should generally ship with most of these, but they are listed just in case.**

- Windows SDK
- Windows Multimedia Library (winmm)

## macOS-specific

**Note that some of these may be inaccurate, since macOS specific testing has not occurred in multiple months.**

- Xcode Command Line Tools
- Cocoa framework
- OpenGL framework
- IOKit framework
- QuartzCore framework

## Bundled Within Mint
- GLFW 3.6.0
- GLAD
- yyjson
- stb_image
- fast_obj

## CLI Dependencies

**These are not necessarily required to use Mint, but in order to use the CLI, these are required.**

- Python (3.14.4 used in development, older and newer versions are untested)
- pygame-ce (2.5.8 used in development)
