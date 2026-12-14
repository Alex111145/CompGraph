Gervasini Project - Computer Graphics M-I5203, SUPSI
Author: Alessio Gervasini (Master)
=====================================================

Graphics engine (engine.dll / libengine.so) and client application that loads a 3D scene
from a file and renders it with OpenGL 1.1 (fixed pipeline) through FreeGLUT.

Dependencies
------------
- FreeGLUT   window, OpenGL context, keyboard and text
- GLU        mipmaps of the textures (gluBuild2DMipmaps), part of every OpenGL installation
- GLM        math (dependencies/glm, header only)
- Assimp     3D scene file (glTF): nodes, meshes, materials, lights
- FreeImage  texture images (PNG, JPEG, TGA, BMP, DDS, ...), 24 and 32 bit
             Windows: static library from iCorsi (dependencies/freeimage, FREEIMAGE_LIB)
             Linux:   libfreeimage-dev

Scene
-----
models/bedroom_furniture_set_-_game_ready.gltf (+ .bin and the .png textures)
Model "Bedroom Furniture Set - Game Ready" by General of Thailand (CC BY 4.0),
https://sketchfab.com/, with a desk lamp, a glowing sphere and their two lights added.
Another 3D file can be given on the command line: client <file>

Window
------
1280 x 900 pixels (resizable). The key legend is drawn top left, the frame rate (FPS) top right.
The frame rate is not limited: V-Sync is switched off (unless the graphics driver settings force it on).

Keys and mouse
--------------
F                 wireframe / solid
G                 smooth (Gouraud) / flat shading
C                 next camera: free (perspective), top, front, left (orthographic)
R                 reset the view (free camera position and the zoom of all the cameras)
W A S D           move the free camera forward, left, back, right
E Q               move the free camera up, down
LEFT RIGHT        turn the free camera left, right
left mouse drag   look around with the free camera
8 9               zoom in (8) / out (9) (free camera: field of view; fixed cameras: size of the view)
I J K L U O       move the dynamic light (the glowing sphere): I K forward / back,
                  J L left / right, U O up / down
1 2               lamp light, sphere light on / off

Lights and textures
-------------------
Directional, point (omni) and spot lights are read from the file, with their colors, intensity and attenuation.
Any other type of light (e.g. ambient or area) is loaded as an omni light (fallback type), with a warning.
At most 8 lights can exist at the same time (the OpenGL lights GL_LIGHT0 to GL_LIGHT7); the scene has 2. A deleted light
gives its OpenGL light back.
Textures: RGB and RGBA images through FreeImage, linear filtering when enlarged and trilinear filtering
(mipmaps) when reduced. The transparent pixels of RGBA images are not drawn (alpha test).

Shadows
-------
The sphere light and the desk lamp light cast planar shadows (projected shadow matrix and stencil
buffer) on the large horizontal surfaces of the scene: the floor, the top of the desk, the seat of the
chair and the top of the bed frame. These surfaces are found from the geometry (horizontal faces turned
upwards, grouped by height). Each bit of the stencil tells which lights are blocked at a pixel, and the
surface is drawn again there with only those lights switched off, so it keeps the light of the others.
The meshes around a light (bulb, shade, sphere) cast no shadow of it; a light switched off casts none.

Build on Windows (Visual Studio 2022, x64)
------------------------------------------
Open cg_Gervasini_Alessio.sln, choose Debug or Release x64, build and run (client is the startup project).
The output goes to x64/Debug or x64/Release, with the DLLs and the scene next to client.exe.
The include, library and copy paths of the projects are absolute, built from $(ProjectDir), so the solution
builds from any folder. In Release the linker writes only the file name of the .pdb (client.pdb, engine.pdb)
into client.exe and engine.dll (/PDBALTPATH:%_PDB%), never the folder where they were built.

Build on Linux (Ubuntu)
-----------------------
sudo apt install g++ make freeglut3-dev libglu1-mesa-dev libassimp-dev libfreeimage-dev
make
LD_LIBRARY_PATH="$PWD/engine/bin/Release" "$PWD/client/bin/Release/client"
The Makefiles use absolute paths (from the folder of each Makefile), so make -f <folder>/Makefile works from any folder.
The Release build defines NDEBUG (as the Release of Visual Studio does): the GLM asserts are off, so no source path is
written into client and libengine.so.
(Code::Blocks: open cg_Gervasini_Alessio.workspace; the include and library folders use $(PROJECT_DIR))

Ready-made executables
----------------------
executable/windows/client.exe   (all DLLs included, Visual C++ runtime too)
sh executable/linux/run.sh      (Ubuntu 24.04: sudo apt install libglut3.12 libglu1-mesa libassimp5 libfreeimage3)

Both can be started from any folder, e.g. by double-clicking client.exe or from the command line:
  executable\windows\client.exe                        the scene next to the executable
  executable\windows\client.exe C:\scenes\room.gltf     any 3D file: absolute path, or relative to the current folder
  sh executable/linux/run.sh models/bedroom_furniture_set_-_game_ready.gltf
A relative path is turned into an absolute one (from the current folder) before loading: the messages show the
absolute path of the 3D file and of each texture. The textures are looked for in the folder of the 3D file. The cameras, their speed and the default light adapt to the
size of the loaded scene.

Folders
-------
engine/        graphics engine (dynamic library): sources, .vcxproj, .cbp, Makefile, Doxyfile
client/        client application (executable): main.cpp, .vcxproj, .cbp, Makefile
dependencies/  FreeGLUT, GLM, Assimp, FreeImage (headers and Windows libraries/DLLs)
models/        3D scene and its textures
doc/           Doxygen documentation (html) and UML class diagram (uml)
executable/    pre-built executables for Windows and Linux

Documentation
-------------
doc/html/index.html   Doxygen documentation of the engine and the client
doc/uml/uml_classi.png  UML class diagram
