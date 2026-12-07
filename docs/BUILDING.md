## Prerequisites

See [Dependencies][../docs/DEPENDENCIES.md] for the required tools and platform-specific dependencies.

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
shell\windows\build.bat
```

### List of commands
- dbuild (compiles debug build of Mint)
- build (compiles a release mode build of Mint)
- run (runs the currently compiled version of Mint)
- clean (cleans the build folder for Mint)
- test (runs unit tests for Mint)

## Setting up CLI

### Linux/macOS Setup
1. Create a python virtual environment (venv) within the Mint repository. This can be done via:
    ```
    python -m venv .venv
    ```
2. Install dependencies (pip may change depending on the machine, sometimes it is pip3, python3 pip, etc.)
    ```
    .venv/bin/python -m pip install pygame-ce
    ```
3. Make the `mint` launcher executable:
    ```
    chmod +x mint
    ```
4. Add the Mint launcher to your PATH using a symbolic link:
    ```
    mkdir -p ~/.local/bin
    ln -sfn "$(realpath mint)" ~/.local/bin/mint
    ```
5. You can now invoke the CLI using mint from any directory.

### Windows Setup
1. Create a python virtual environment (venv) within the Mint repository. This can be done via:
    ```
    python -m venv .venv
    ```
2. Install dependencies (pip may change depending on the machine, sometimes it is pip3, python3 pip, etc.)
    ```
    .venv\Scripts\python.exe -m pip install pygame-ce
    ```
3. The Windows CLI launcher (mint.bat) is ready to use. No additional permissions or setup are required.
4. To invoke mint from anywhere, add the Mint repository directory root to your Windows PATH.
5. You can now invoke the CLI using mint from any directory

**If this does not work, please open an issue detailing the steps you followed, and other useful information (e.g. Linux distro, the output, etc.)**

### Try it out!
**Run:** `mint debug`

