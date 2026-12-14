/**
 * @file		main.cpp
 * @brief	Client application (that uses the graphics engine)
 *
 * @author	Alessio Gervasini (Master) SUPSI
 */



//////////////
// #INCLUDE //
//////////////

   // Library header:
   #include "engine.h"

   // GLM:
   #include <glm/gtc/matrix_transform.hpp>

   // C/C++:
   #include <algorithm>
   #include <cctype>
   #include <chrono>
   #include <filesystem>
   #include <iostream>
   #include <limits>
   #include <memory>
   #include <string>
   #include <vector>



///////////
// TYPES //
///////////

   /**
    * @brief Light of the 3D file that the user switches on and off, with the meshes that glow around it
    * (bulb and shade of the desk lamp, sphere in front of the bed): while the light is off they lose their glow.
    */
   struct SwitchableLight
   {
      Eng::Light *light = nullptr;                         ///< Light of the file (nullptr if the file has no such light)
      std::vector<Eng::Mesh *> glowMeshes;                 ///< Meshes that glow while the light is on
      std::vector<const Eng::Material *> glowMaterials;    ///< Own material (with emission) of each glowing mesh, same order
   };

   /**
    * @brief Camera that the user can select with key C: the free camera or one of the view-aligned fixed cameras.
    */
   struct ViewCamera
   {
      Eng::Camera *camera = nullptr;   ///< Camera of the scene graph
      std::string name;                ///< Name shown in the legend
      bool free = false;               ///< True for the free camera (perspective, moves), false for a fixed one (orthographic, zoom only)
      float zoom = 1.0f;               ///< Zoom of the camera (1 = default, larger = closer): field of view of the free camera, size of the view of a fixed one
   };



/////////////
// GLOBALS //
/////////////

   // Scene:
   const std::string defaultFileName = "bedroom_furniture_set_-_game_ready.gltf";   ///< 3D file loaded when none is given on the command line, looked for in the folder of the executable (absolute path) (glTF with the texture images in separate files, read with FreeImage): model "Bedroom Furniture Set - Game Ready" by General of Thailand (CC BY 4.0), taken from https://sketchfab.com/, with a desk lamp, a glowing sphere in front of the bed and their two lights added
   glm::vec3 sceneCenter(0.0f);   ///< Center of the bounding box of the loaded scene, in world coordinates
   float sceneRadius = 1.0f;   ///< Half the diagonal of the bounding box of the loaded scene: distances and speeds are proportional to it, so any scene size fits the window

   // Lights:
   SwitchableLight lampLight;   ///< Light inside the desk lamp (LampLight in the file) with its bulb and shade, switched on and off with key 1
   SwitchableLight ceilingLight;   ///< Light inside the sphere in front of the bed (CeilingLight in the file) with the sphere, switched on and off with key 2
   Eng::Material offMaterial("switched off");   ///< Material without emission given to the glowing meshes while their light is off
   Eng::Node *dynamicLightNode = nullptr;   ///< Node moved by the user to move the dynamic light: the sphere with its light, or the default light
   const float lightSpeed = 0.45f;   ///< Speed of the dynamic light while a key I, J, K, L, U, O is held down, in scene radii per second

   // Cameras:
   std::vector<ViewCamera> viewCameras;   ///< Cameras selected in turn with key C: the free camera first, then the fixed ones
   size_t currentCamera = 0;   ///< Index in viewCameras of the camera in use
   glm::mat4 freeCameraStartMatrix(1.0f);   ///< Starting matrix of the free camera, restored with key R
   float freeCameraPitch = 0.0f;   ///< Current up/down angle of the free camera, in degrees
   const float maxPitch = 89.0f;   ///< Largest up/down angle of the free camera, in degrees (it never turns upside down)
   const float cameraSpeed = 0.6f;   ///< Camera speed while a movement key is held down, in scene radii per second
   const float turnSpeed = 45.0f;   ///< Camera turning speed while an arrow key is held down, in degrees per second
   const float zoomStep = 1.25f;   ///< Zoom factor of one step (key 8 or 9)
   const float maxFrameSeconds = 0.1f;   ///< Longest frame time used for the movement, so the camera does not jump after the window was blocked

   // Keyboard and mouse:
   bool heldKeys[256] = {};   ///< True for each key held down (index = lowercase key)
   bool heldSpecialKeys[256] = {};   ///< True for each special key held down (index = Eng::Base::KEY_LEFT, KEY_RIGHT)
   bool mouseLooking = false;   ///< True while the left mouse button is held down (the free camera looks around)
   int lastMouseX = 0;   ///< Mouse x position at the previous mouse event, in pixels
   int lastMouseY = 0;   ///< Mouse y position at the previous mouse event, in pixels
   const float mouseSensitivity = 0.25f;   ///< Rotation of the free camera for each pixel moved by the mouse, in degrees

   // Legend:
   const std::string legend = "F = wireframe / solid\nG = smooth / flat shading\nC = next camera (free, top, front, left)\nR = reset the view\nW, A, S, D, E, Q = move the free camera\nLEFT, RIGHT arrows or mouse drag = look around\n8, 9 = zoom in / out\nI, J, K, L, U, O = move the dynamic light (sphere)\n1, 2 = lamp light, sphere light on / off";   ///< Mini legend of the keys, drawn in the window



///////////////
// FUNCTIONS //
///////////////

// Lights:

/**
 * Looks up in the scene a light of the file and the meshes that glow around it, and remembers their own materials.
 * @param scene root of the loaded scene
 * @param lightName name of the light in the file
 * @param glowMeshNames names of the meshes that glow while the light is on
 * @return the light with its glowing meshes (light = nullptr if the file has no light with that name)
 */
SwitchableLight findSwitchableLight(Eng::Node *scene, const std::string &lightName, const std::vector<std::string> &glowMeshNames)
{
   SwitchableLight switchable;
   switchable.light = dynamic_cast<Eng::Light *>(scene->find(lightName));
   for (const std::string &name : glowMeshNames)
   {
      Eng::Mesh *mesh = dynamic_cast<Eng::Mesh *>(scene->find(name));
      if (mesh != nullptr)
      {
         switchable.glowMeshes.push_back(mesh);
         switchable.glowMaterials.push_back(mesh->getMaterial());
      }
   }
   return switchable;
}


/**
 * Switches a light on or off. Switched on, its glowing meshes get back their own material; switched off, they get
 * offMaterial (no emission), so they do not look lit any more.
 * @param switchable light to switch, with its glowing meshes
 */
void switchLight(SwitchableLight &switchable)
{
   if (switchable.light == nullptr)
      return;

   bool on = !switchable.light->isEnabled();
   switchable.light->setEnabled(on);
   for (size_t i = 0; i < switchable.glowMeshes.size(); i++)
      switchable.glowMeshes[i]->setMaterial(on ? switchable.glowMaterials[i] : &offMaterial);
}


// Cameras:

/**
 * Grows a box, in world coordinates, until it contains the bounding boxes of all the meshes under a node (the node itself
 * included). The 8 corners of the bounding box of each mesh are brought into world coordinates with its world matrix.
 * @param node node where the search starts
 * @param boxMinimum smallest x, y and z found so far, updated
 * @param boxMaximum largest x, y and z found so far, updated
 */
void growSceneBox(const Eng::Node *node, glm::vec3 &boxMinimum, glm::vec3 &boxMaximum)
{
   const Eng::Mesh *mesh = dynamic_cast<const Eng::Mesh *>(node);
   if (mesh != nullptr && mesh->getBoxMinimum().x <= mesh->getBoxMaximum().x)
   {
      glm::mat4 worldMatrix = mesh->getWorldMatrix();
      for (int corner = 0; corner < 8; corner++)
      {
         glm::vec3 point((corner & 1) ? mesh->getBoxMaximum().x : mesh->getBoxMinimum().x,
                         (corner & 2) ? mesh->getBoxMaximum().y : mesh->getBoxMinimum().y,
                         (corner & 4) ? mesh->getBoxMaximum().z : mesh->getBoxMinimum().z);
         glm::vec3 worldPoint = glm::vec3(worldMatrix * glm::vec4(point, 1.0f));
         boxMinimum = glm::min(boxMinimum, worldPoint);
         boxMaximum = glm::max(boxMaximum, worldPoint);
      }
   }
   for (unsigned int i = 0; i < node->getNumberOfChildren(); i++)
      growSceneBox(node->getChild(i), boxMinimum, boxMaximum);
}


/**
 * Places the cameras around the loaded scene, using the center and the size of its bounding box: the free camera looks at
 * the middle of the floor from above and in front, the fixed cameras look at the center from the top, the front and the
 * left. A scene without meshes gets a box of radius 1 around the origin.
 * @param scene root of the loaded scene
 */
void placeCameras(const Eng::Node *scene)
{
   glm::vec3 boxMinimum(std::numeric_limits<float>::max());
   glm::vec3 boxMaximum(-std::numeric_limits<float>::max());
   growSceneBox(scene, boxMinimum, boxMaximum);
   if (boxMinimum.x > boxMaximum.x)
   {
      boxMinimum = glm::vec3(-1.0f);
      boxMaximum = glm::vec3(1.0f);
   }
   sceneCenter = (boxMinimum + boxMaximum) * 0.5f;
   sceneRadius = std::max(glm::length(boxMaximum - boxMinimum) * 0.5f, 0.001f);

   glm::vec3 floorCenter(sceneCenter.x, boxMinimum.y, sceneCenter.z);
   freeCameraStartMatrix = glm::inverse(glm::lookAt(floorCenter + glm::vec3(-1.0f, 1.12f, 1.71f) * sceneRadius, floorCenter, glm::vec3(0.0f, 1.0f, 0.0f)));
   viewCameras[0].camera->setMatrix(freeCameraStartMatrix);
   viewCameras[1].camera->setMatrix(glm::inverse(glm::lookAt(sceneCenter + glm::vec3(0.0f, 3.0f * sceneRadius, 0.0f), sceneCenter, glm::vec3(0.0f, 0.0f, -1.0f))));
   viewCameras[2].camera->setMatrix(glm::inverse(glm::lookAt(sceneCenter + glm::vec3(0.0f, 0.0f, 3.0f * sceneRadius), sceneCenter, glm::vec3(0.0f, 1.0f, 0.0f))));
   viewCameras[3].camera->setMatrix(glm::inverse(glm::lookAt(sceneCenter + glm::vec3(-3.0f * sceneRadius, 0.0f, 0.0f), sceneCenter, glm::vec3(0.0f, 1.0f, 0.0f))));
}


/**
 * Zooms the camera in use: the free camera narrows or widens its field of view (from 90 to 10 degrees), a fixed camera
 * shows a smaller or larger part of the scene.
 * @param factor zoom factor (greater than 1 = closer, smaller than 1 = farther)
 */
void zoomCamera(float factor)
{
   ViewCamera &view = viewCameras[currentCamera];
   if (view.free)
      view.zoom = std::clamp(view.zoom * factor, 0.5f, 4.5f);
   else
      view.zoom = std::clamp(view.zoom * factor, 0.25f, 20.0f);
}


/**
 * Brings the view back to the start: the free camera goes back to its starting position and orientation and
 * all the cameras lose their zoom.
 */
void resetView()
{
   for (ViewCamera &view : viewCameras)
   {
      view.zoom = 1.0f;
      if (view.free)
         view.camera->setMatrix(freeCameraStartMatrix);
   }
   freeCameraPitch = 0.0f;
}


// Keyboard and mouse callbacks:

/**
 * Keyboard callback: F switches between wireframe and solid mode, G between smooth and flat shading, C selects the next
 * camera, R resets the view, 8 zooms in and 9 zooms out, 1 and 2 switch the lamp light and the sphere light on and off.
 * W, A, S, D, E, Q (free camera) and I, J, K, L, U, O (dynamic light) start a movement that lasts while the key is held down.
 * @param key pressed key
 * The two int parameters (mouse position) are required by the FreeGLUT callback type and not used.
 */
void keyboardCallback(unsigned char key, int, int)
{
   Eng::Base &eng = Eng::Base::getInstance();
   int lowerKey = std::tolower(key);
   if (lowerKey == 'f')
      eng.setWireframe(!eng.isWireframe());
   if (lowerKey == 'g')
      eng.setSmoothShading(!eng.isSmoothShading());
   if (lowerKey == 'c')
      currentCamera = (currentCamera + 1) % viewCameras.size();
   if (lowerKey == 'r')
      resetView();
   if (key == '8')
      zoomCamera(zoomStep);
   if (key == '9')
      zoomCamera(1.0f / zoomStep);
   if (key == '1')
      switchLight(lampLight);
   if (key == '2')
      switchLight(ceilingLight);
   heldKeys[lowerKey] = true;
}


/**
 * Key release callback: releasing a movement key stops that movement.
 * @param key released key
 * The two int parameters (mouse position) are required by the FreeGLUT callback type and not used.
 */
void keyboardUpCallback(unsigned char key, int, int)
{
   heldKeys[std::tolower(key)] = false;
}


/**
 * Special key callback: the left and right arrows start turning the free camera (it keeps turning while the key is held down).
 * @param key pressed special key
 * The two int parameters (mouse position) are required by the FreeGLUT callback type and not used.
 */
void specialKeyCallback(int key, int, int)
{
   if (key >= 0 && key < 256)
      heldSpecialKeys[key] = true;
}


/**
 * Special key release callback: releasing an arrow stops the camera turning.
 * @param key released special key
 * The two int parameters (mouse position) are required by the FreeGLUT callback type and not used.
 */
void specialKeyUpCallback(int key, int, int)
{
   if (key >= 0 && key < 256)
      heldSpecialKeys[key] = false;
}


/**
 * Mouse button callback: while the left button is held down, moving the mouse makes the free camera look around.
 * @param button mouse button (Eng::Base::MOUSE_LEFT for the left one)
 * @param state Eng::Base::MOUSE_DOWN when pressed
 * @param mouseX mouse x position, in pixels
 * @param mouseY mouse y position, in pixels
 */
void mouseButtonCallback(int button, int state, int mouseX, int mouseY)
{
   if (button == Eng::Base::MOUSE_LEFT)
      mouseLooking = state == Eng::Base::MOUSE_DOWN;
   lastMouseX = mouseX;
   lastMouseY = mouseY;
}


/**
 * Mouse motion callback (a button is held down): with the left button, the free camera turns left/right with the
 * horizontal movement and up/down with the vertical movement, never beyond maxPitch.
 * @param mouseX mouse x position, in pixels
 * @param mouseY mouse y position, in pixels
 */
void mouseMotionCallback(int mouseX, int mouseY)
{
   int deltaX = mouseX - lastMouseX;
   int deltaY = mouseY - lastMouseY;
   lastMouseX = mouseX;
   lastMouseY = mouseY;

   ViewCamera &view = viewCameras[currentCamera];
   if (!mouseLooking || !view.free)
      return;

   view.camera->turn(-deltaX * mouseSensitivity);
   float newPitch = std::clamp(freeCameraPitch - deltaY * mouseSensitivity, -maxPitch, maxPitch);
   view.camera->pitch(newPitch - freeCameraPitch);
   freeCameraPitch = newPitch;
}



//////////
// MAIN //
//////////

/**
 * Application entry point: loads a 3D scene from a file (defaultFileName from the folder of the executable, or the file
 * given on the command line; a relative path is turned into an absolute one, from the current folder), puts it in a scene graph with a free camera and three fixed cameras (top, front, left) placed
 * around the scene from its bounding box, and renders it through a list until the window is closed. The lights come from the file: the light of the desk lamp and the light of the sphere in front of the
 * bed are looked up by name, with the meshes that glow around them, to switch them on and off. The sphere with its light is
 * the dynamic light (Series 5: omni light moved with the keyboard, with a little sphere at the same place): the user moves
 * it. The sphere light and the lamp light cast the shadows of the scene on the large horizontal surfaces (floor, top of
 * the desk, seat of the chair). If the file has no such light, a default omni light is created
 * instead, so the viewer always has a dynamic light.
 * @param argc number of command-line arguments passed
 * @param argv array containing up to argc passed arguments
 * @return error code (0 on success, error code otherwise)
 */
int main(int argc, char *argv[])
{
   std::cout << "3D scene loaded from file, Alessio Gervasini (Master) SUPSI" << std::endl;
   std::cout << legend << std::endl;
   std::cout << std::endl;

   std::filesystem::path filePath = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::absolute(argv[0]).parent_path() / defaultFileName;
   std::string fileName = std::filesystem::absolute(filePath).lexically_normal().string();

   Eng::Base &eng = Eng::Base::getInstance();
   if (!eng.init("3D scene loaded from file", 1280, 900))
      return 1;
   eng.setKeyboardCallback(keyboardCallback);
   eng.setKeyboardUpCallback(keyboardUpCallback);
   eng.setSpecialKeyCallback(specialKeyCallback);
   eng.setSpecialKeyUpCallback(specialKeyUpCallback);
   eng.setMouseButtonCallback(mouseButtonCallback);
   eng.setMouseMotionCallback(mouseMotionCallback);
   eng.setBackgroundColor(glm::vec3(0.2f, 0.2f, 0.7f));

   Eng::Node root("root");
   Eng::Camera freeCamera("free camera");
   Eng::Camera topCamera("top camera");
   Eng::Camera frontCamera("front camera");
   Eng::Camera leftCamera("left camera");
   root.addChild(&freeCamera);
   root.addChild(&topCamera);
   root.addChild(&frontCamera);
   root.addChild(&leftCamera);
   viewCameras = { { &freeCamera, "free", true }, { &topCamera, "top", false }, { &frontCamera, "front", false }, { &leftCamera, "left", false } };

   Eng::Node *scene = eng.load(fileName);
   if (scene == nullptr)
   {
      eng.free();
      return 1;
   }
   root.addChild(scene);
   placeCameras(scene);
   lampLight = findSwitchableLight(scene, "LampLight", { "LampBulb", "LampShade" });
   ceilingLight = findSwitchableLight(scene, "CeilingLight", { "CeilingSphere" });

   std::unique_ptr<Eng::Light> defaultLight;
   Eng::Light *dynamicLight = ceilingLight.light;
   if (dynamicLight != nullptr)
      dynamicLightNode = dynamicLight->getParent() != scene ? dynamicLight->getParent() : dynamicLight;
   else
   {
      defaultLight = std::make_unique<Eng::Light>("default light", Eng::Light::Type::OMNI);
      defaultLight->setMatrix(glm::translate(glm::mat4(1.0f), sceneCenter + glm::vec3(0.0f, 1.0f, 0.5f) * sceneRadius));
      root.addChild(defaultLight.get());
      dynamicLight = defaultLight.get();
      dynamicLightNode = dynamicLight;
   }
   eng.addShadowLight(dynamicLight, ceilingLight.glowMeshes);
   eng.addShadowLight(lampLight.light, lampLight.glowMeshes);

   Eng::List list("list");
   std::chrono::steady_clock::time_point previousTime = std::chrono::steady_clock::now();
   std::chrono::steady_clock::time_point fpsStartTime = previousTime;
   int fpsFrames = 0;
   std::string fpsText = "FPS: -";
   while (eng.isRunning())
   {
      std::chrono::steady_clock::time_point currentTime = std::chrono::steady_clock::now();
      float elapsedSeconds = std::min(std::chrono::duration<float>(currentTime - previousTime).count(), maxFrameSeconds);
      previousTime = currentTime;

      fpsFrames++;
      float fpsSeconds = std::chrono::duration<float>(currentTime - fpsStartTime).count();
      if (fpsSeconds >= 0.5f)
      {
         fpsText = "FPS: " + std::to_string(static_cast<int>(fpsFrames / fpsSeconds + 0.5f));
         fpsFrames = 0;
         fpsStartTime = currentTime;
      }

      ViewCamera &view = viewCameras[currentCamera];
      if (view.free)
      {
         glm::vec3 direction = glm::vec3(float(heldKeys['d']) - float(heldKeys['a']), float(heldKeys['e']) - float(heldKeys['q']), float(heldKeys['s']) - float(heldKeys['w']));
         if (glm::length(direction) > 0.0f)
            view.camera->move(glm::normalize(direction) * cameraSpeed * sceneRadius * elapsedSeconds);
         float turning = float(heldSpecialKeys[Eng::Base::KEY_LEFT]) - float(heldSpecialKeys[Eng::Base::KEY_RIGHT]);
         if (turning != 0.0f)
            view.camera->turn(turning * turnSpeed * elapsedSeconds);
      }

      glm::vec3 lightDirection = glm::vec3(float(heldKeys['l']) - float(heldKeys['j']), float(heldKeys['u']) - float(heldKeys['o']), float(heldKeys['k']) - float(heldKeys['i']));
      if (glm::length(lightDirection) > 0.0f)
         dynamicLightNode->setMatrix(glm::translate(glm::mat4(1.0f), glm::normalize(lightDirection) * lightSpeed * sceneRadius * elapsedSeconds) * dynamicLightNode->getMatrix());

      float aspectRatio = eng.getAspectRatio();
      if (view.free)
         view.camera->setProjectionMatrix(glm::perspective(glm::radians(45.0f / view.zoom), aspectRatio, 0.03f * sceneRadius, 30.0f * sceneRadius));
      else
      {
         float halfHeight = 0.81f * sceneRadius / view.zoom;
         view.camera->setProjectionMatrix(glm::ortho(-halfHeight * aspectRatio, halfHeight * aspectRatio, -halfHeight, halfHeight, 0.03f * sceneRadius, 30.0f * sceneRadius));
      }

      list.clear();
      list.pass(&root);

      eng.clearWindow();
      eng.render(*view.camera, list);
      eng.drawText(legend + "\n\ncamera: " + view.name + (eng.isSmoothShading() ? "   shading: smooth" : "   shading: flat"), 10, 20, glm::vec3(1.0f, 1.0f, 1.0f));
      eng.drawText(fpsText, eng.getWindowWidth() - 10 - 8 * static_cast<int>(fpsText.size()), 20, glm::vec3(1.0f, 1.0f, 0.0f));
      eng.swapBuffers();
   }

   defaultLight.reset();
   eng.free();

   std::cout << "\n[application terminated]" << std::endl;
   return 0;
}
