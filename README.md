# MyRayMarching

A simple CPU ray-marching / ray-tracing renderer with live scene reloading and an interactive preview.

This project builds a desktop renderer (executable `raytracer`) that reads a scene description file, renders it to the screen, and writes high-quality outputs (`output.png` and `output.ppm`) when rendering completes.

**Features**
- Scene file format (see `scenes/example.scene`) with primitives, lights, camera, textures and OBJ support
- Interactive preview while rendering, then a full high-quality render
- Live reloading: editing the scene file triggers an automatic reload and re-render
- Camera movement and mouse-look for exploring the scene during preview
- Outputs saved as `output.png` and `output.ppm` when finished

**Requirements**
- A C++17-capable compiler (g++ / clang++)
- CMake (>= 3.14 recommended)
- `make` (or other build tool for generated Makefiles)
- SFML 2.5 development libraries (graphics, window, system)

On Debian/Ubuntu you can install the dependencies with:

```bash
sudo apt update
sudo apt install build-essential cmake libsfml-dev git
```

On other distributions, install the equivalent packages (SFML, CMake, a C++ toolchain).

Getting the code
----------------

Clone the repository:

```bash
git clone https://github.com/shirosaaki/MyRayMarching.git
cd MyRayMarching
```

Building
--------

This project uses CMake. From the project root:

```bash
mkdir -p build
cd build
cmake ..
make -j$(nproc)
```

If CMake config fails, ensure SFML development libraries are installed and visible to CMake (package `libsfml-dev` on Debian/Ubuntu).

Running
-------

From the project root (or `build` directory) run the built binary. The program accepts an optional scene file path. If not provided it uses `scenes/example.scene`.

```bash
# from project root (after building)
./raytracer [path/to/scene.scene]
```

Examples:

```bash
# run the default example scene
./raytracer

# run a specific scene file
./raytracer ../scenes/example.scene
```

What to expect
--------------
- A window will open showing a fast interactive preview of the scene.
- The window title shows progress as a percentage. The renderer first produces a preview, then continues for a full render.
- When rendering completes the program will save `output.png` and `output.ppm` in the current working directory and print messages to stdout.
- If you modify the scene file while the program is running, it will detect the change and reload the scene automatically.

Scene files
-----------

Scene files are plain text files (see `scenes/example.scene`) describing the camera, primitives (spheres, planes, triangles, meshes, SDF primitives, etc.), lights and key bindings. The example file demonstrates most features: textures, OBJ imports (`scenes/simple.obj`), normal maps and per-primitive material properties.

Controls
--------
- Movement keys are configurable per-scene in the `keys` block. The example uses AZERTY-friendly bindings (`z`, `s`, `q`, `d`) for up/down/left/right.
- Mouse: click and drag (left button) inside the window to rotate the camera (mouse-look).
- Closing the window will stop the renderer and exit.

Output files
------------
- `output.png` — PNG image written when the final render finishes.
- `output.ppm` — PPM image written as an alternative raw format.

Troubleshooting
---------------
- CMake can't find SFML: make sure `libsfml-dev` (or equivalent) is installed and CMake can locate it. You can pass `-DSFML_DIR=/path/to/SFML` to `cmake` if you built SFML manually.
- Headless systems / no X server: the renderer uses SFML to open a window. It requires a display server (X11/Wayland). Use an environment with a display or run inside a desktop session.
- Build errors with C++ flags: ensure your compiler supports C++17 and your CMake version is recent enough (CMake >= 3.14 is used in the project).

Development notes
-----------------
- Sources are under `src/` and public headers under `include/`.
- The program links against `sfml-graphics`, `sfml-window` and `sfml-system` as specified in `CMakeLists.txt`.

Contributing
------------
Contributions are welcome. Please open issues for bugs or feature requests and submit pull requests for fixes or enhancements.

License
-------
See the `LICENSE` file in the project root for license details.

Contact
-------
If you have questions or want help building/running, open an issue or contact the repository owner.
