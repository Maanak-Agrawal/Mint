## Prerequisites

See [Dependencies][DEPENDENCIES.md] for the required tools and platform-specific dependencies.

## Cloning Mint

```
git clone https://github.com/Maanak-Agrawal/Mint
cd Mint
```

## Quick Scripts

Mint provides convenience scripts for common development tasks. These are located in `shell/`, with separate directories for Unix and Windows.

### Unix

Run:

```
chmod +x shell/unix/*.sh
```

So that the scripts can be ran. This only needs to be done once.
Scripts can then be ran from the repository root:

```
./shell/unix/build.sh
```

### Windows

Windows batch scripts can be ran directly from the repository root, without any setup.
Run:

```
shell\Windows\build.bat
```

### List of commands
- dbuild (compiles debug build of Mint)
- build (compiles a release mode build of Mint)
- run (runs the currently compiled version of Mint)
- clean (cleans the build folder for Mint)
- test (runs unit tests for Mint)



