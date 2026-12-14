/**
 * @file		engine.cpp
 * @brief	Graphics engine main file
 *
 * @author	Alessio Gervasini (Master) SUPSI
 */



//////////////
// #INCLUDE //
//////////////

   // Main include:
   #include "engine.h"

   // FreeGLUT:
   #include <GL/freeglut.h>

   // GLX (Linux, to switch V-Sync off):
   #ifndef _WIN32
      #include <GL/glx.h>
      #include <cstring>
   #endif

   // FreeImage:
   #include <FreeImage.h>

   // Assimp:
   #include <assimp/Importer.hpp>
   #include <assimp/scene.h>
   #include <assimp/postprocess.h>

   // GLM:
   #include <glm/gtc/matrix_transform.hpp>
   #include <glm/gtc/type_ptr.hpp>

   // C/C++:
   #include <algorithm>
   #include <filesystem>
   #include <iostream>
   #include <source_location>



/////////////////////////
// RESERVED STRUCTURES //
/////////////////////////

/**
 * @brief Base class reserved structure (using PIMPL/Bridge design pattern https://en.wikipedia.org/wiki/Opaque_pointer).
 */
struct Eng::Base::Reserved
{
   // Flags:
   bool initFlag;    ///< True between init() and free()
   bool running;     ///< True until the window is closed
   bool wireframe;   ///< True when polygons are drawn as lines
   bool smoothShading;   ///< True for Gouraud shading (GL_SMOOTH), false for flat shading (GL_FLAT)

   // Shadows:
   std::vector<List::ShadowLight> shadowLights;   ///< Lights that cast shadows (empty = no shadows)

   // Window:
   int width;        ///< Window width, in pixels
   int height;       ///< Window height, in pixels (never 0)

   // Loaded scenes:
   std::vector<std::unique_ptr<Object>> loadedObjects;   ///< Nodes, meshes, lights, materials and textures created by load(), released by free()


   // Const/dest:
   /**
    * Constructor.
    */
   Reserved() : initFlag{ false }, running{ false }, wireframe{ false }, smoothShading{ true },
      width{ 0 }, height{ 1 }
   {}

   // Loaded scenes:
   /**
    * Keeps an object created by load(), so that free() can release it.
    * @tparam T type of the object (Node, Mesh, Light, Material or Texture)
    * @param object new object
    * @return pointer to the object
    */
   template <typename T> T *keep(std::unique_ptr<T> object)
   {
      T *objectPtr = object.get();
      loadedObjects.push_back(std::move(object));
      return objectPtr;
   }

   // Loading:
   Material *loadMaterial(const aiMaterial *fileMaterial, const std::filesystem::path &folder);
   Light *loadLight(const aiLight *fileLight);
   Mesh *loadMesh(const aiMesh *fileMesh, const std::string &name, const std::vector<Material *> &materials);
   Node *loadNode(const aiScene *fileScene, const aiNode *fileNode, const std::vector<Material *> &materials);
};



///////////////////////////////////
// BODY OF STRUCT Base::Reserved //
///////////////////////////////////

// Loading:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Converts a material of the file into an engine material. If the material of the file has a diffuse (base color)
 * texture, a Texture is created instead, and its image is loaded once here from the image file named in the material
 * (path relative to the folder of the 3D file). If that file does not exist (e.g. the 3D file stores the absolute path of
 * the computer where it was exported), only the file name is kept and the image is looked for in the folder of the 3D
 * file. If the image cannot be read, a plain Material is used instead. Diffuse, specular and emission colors and
 * shininess are copied when the file has them (otherwise the default values of Material stay).
 * Ambient: the color of the file if there is one, otherwise 0.2 times the diffuse color (glTF has no ambient color).
 * @param fileMaterial material read by Assimp
 * @param folder folder of the 3D file (absolute path)
 * @return new material (a Texture if the material of the file has a diffuse texture)
 */
Eng::Material *Eng::Base::Reserved::loadMaterial(const aiMaterial *fileMaterial, const std::filesystem::path &folder)
{
   std::string name = fileMaterial->GetName().C_Str();
   Material *material = nullptr;
   aiString textureFileName;
   if (fileMaterial->GetTexture(aiTextureType_DIFFUSE, 0, &textureFileName) == AI_SUCCESS)
   {
      std::unique_ptr<Texture> texture = std::make_unique<Texture>(name);
      std::string textureName = textureFileName.C_Str();
      std::filesystem::path texturePath = folder / textureName;
      if (!std::filesystem::exists(texturePath))
         texturePath = folder / textureName.substr(textureName.find_last_of("/\\") + 1);
      if (texture->load(texturePath.string()))
         material = keep(std::move(texture));
   }
   if (material == nullptr)
      material = keep(std::make_unique<Material>(name));

   aiColor4D color;
   glm::vec4 diffuse(1.0f);
   if (fileMaterial->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
      diffuse = glm::vec4(color.r, color.g, color.b, color.a);
   material->setDiffuse(diffuse);

   if (fileMaterial->Get(AI_MATKEY_COLOR_AMBIENT, color) == AI_SUCCESS)
      material->setAmbient(glm::vec4(color.r, color.g, color.b, color.a));
   else
      material->setAmbient(glm::vec4(glm::vec3(diffuse) * 0.2f, diffuse.a));

   if (fileMaterial->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS)
      material->setSpecular(glm::vec4(color.r, color.g, color.b, color.a));

   if (fileMaterial->Get(AI_MATKEY_COLOR_EMISSIVE, color) == AI_SUCCESS)
      material->setEmission(glm::vec4(color.r, color.g, color.b, color.a));

   float shininess;
   if (fileMaterial->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS)
      material->setShininess(shininess);

   return material;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Converts a light of the file into an engine light. Directional, point and spot lights are supported; any other type
 * (ambient, area or unknown) is loaded as an omni light, the fallback type, with a warning. The file stores the colors
 * multiplied by the intensity: they are divided by their brightest component (scale, at least 1), so that they stay
 * between 0 and 1. For omni and spot lights the attenuation factors of the file (constant, linear, quadratic; no
 * attenuation if they are all 0) are divided by the same scale: color / (attenuation) does not change, so the intensity
 * of the file is kept. The cutoff of a spot light is the outer cone of the file; if it is wider than 90 degrees (the
 * largest cutoff of OpenGL, e.g. Collada spots with a soft edge), the inner cone is used instead.
 * No ambient color is set: glTF lights have no ambient term, so the OpenGL default (black) stays and the scene ambient
 * is the global one of OpenGL.
 * @param fileLight light read by Assimp
 * @return new light
 */
Eng::Light *Eng::Base::Reserved::loadLight(const aiLight *fileLight)
{
   Light::Type type;
   if (fileLight->mType == aiLightSource_DIRECTIONAL)
      type = Light::Type::DIRECTIONAL;
   else if (fileLight->mType == aiLightSource_POINT)
      type = Light::Type::OMNI;
   else if (fileLight->mType == aiLightSource_SPOT)
      type = Light::Type::SPOT;
   else
   {
      std::cout << "WARNING: light " << fileLight->mName.C_Str() << " has an unsupported type, loaded as omni (fallback)" << std::endl;
      type = Light::Type::OMNI;
   }

   Light *light = keep(std::make_unique<Light>(fileLight->mName.C_Str(), type));

   glm::vec3 diffuse(fileLight->mColorDiffuse.r, fileLight->mColorDiffuse.g, fileLight->mColorDiffuse.b);
   glm::vec3 specular(fileLight->mColorSpecular.r, fileLight->mColorSpecular.g, fileLight->mColorSpecular.b);
   float scale = std::max({ diffuse.r, diffuse.g, diffuse.b, specular.r, specular.g, specular.b, 1.0f });
   light->setDiffuse(glm::vec4(diffuse / scale, 1.0f));
   light->setSpecular(glm::vec4(specular / scale, 1.0f));

   if (type == Light::Type::SPOT)
   {
      float cutoff = glm::degrees(fileLight->mAngleOuterCone);
      if (cutoff > 90.0f)
         cutoff = std::min(glm::degrees(fileLight->mAngleInnerCone), 90.0f);
      light->setCutoff(cutoff);
   }

   glm::vec3 attenuation(fileLight->mAttenuationConstant, fileLight->mAttenuationLinear, fileLight->mAttenuationQuadratic);
   if (attenuation.x + attenuation.y + attenuation.z <= 0.0f)
      attenuation = glm::vec3(1.0f, 0.0f, 0.0f);
   if (type != Light::Type::DIRECTIONAL)
      light->setAttenuation(attenuation.x / scale, attenuation.y / scale, attenuation.z / scale);

   return light;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Converts a mesh of the file into an engine mesh: copies the vertex list (positions, normals and texture coordinates)
 * and the face list. Only faces with 3 indices (triangles) are copied. A mesh without texture coordinates gets (0, 0),
 * a mesh without normals (only possible if Assimp could not compute them) gets (0, 0, 1).
 * @param fileMesh mesh read by Assimp
 * @param name name of the new mesh
 * @param materials engine materials, in the same order as in the file
 * @return new mesh
 */
Eng::Mesh *Eng::Base::Reserved::loadMesh(const aiMesh *fileMesh, const std::string &name, const std::vector<Material *> &materials)
{
   Mesh *mesh = keep(std::make_unique<Mesh>(name));

   for (unsigned int i = 0; i < fileMesh->mNumVertices; i++)
   {
      glm::vec2 texCoord(0.0f);
      if (fileMesh->HasTextureCoords(0))
         texCoord = glm::vec2(fileMesh->mTextureCoords[0][i].x, fileMesh->mTextureCoords[0][i].y);
      glm::vec3 normal(0.0f, 0.0f, 1.0f);
      if (fileMesh->HasNormals())
         normal = glm::vec3(fileMesh->mNormals[i].x, fileMesh->mNormals[i].y, fileMesh->mNormals[i].z);
      mesh->addVertex(glm::vec3(fileMesh->mVertices[i].x, fileMesh->mVertices[i].y, fileMesh->mVertices[i].z), normal, texCoord);
   }

   for (unsigned int i = 0; i < fileMesh->mNumFaces; i++)
      if (fileMesh->mFaces[i].mNumIndices == 3)
         mesh->addFace(fileMesh->mFaces[i].mIndices[0], fileMesh->mFaces[i].mIndices[1], fileMesh->mFaces[i].mIndices[2]);

   mesh->setMaterial(materials[fileMesh->mMaterialIndex]);
   return mesh;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Converts a node of the file into an engine node and, recursively, its children. The node becomes a Light if a light
 * of the file has its name, a Mesh if it has one mesh, otherwise a Node (with one child Mesh for each of its meshes).
 * The matrix of the node, relative to its parent, is copied: Assimp stores it by rows, GLM by columns, so it is transposed.
 * @param fileScene scene read by Assimp
 * @param fileNode node to convert
 * @param materials engine materials, in the same order as in the file
 * @return new node
 */
Eng::Node *Eng::Base::Reserved::loadNode(const aiScene *fileScene, const aiNode *fileNode, const std::vector<Material *> &materials)
{
   std::string name = fileNode->mName.C_Str();
   glm::mat4 matrix = glm::transpose(glm::make_mat4(&fileNode->mTransformation.a1));
   Node *node = nullptr;

   for (unsigned int i = 0; i < fileScene->mNumLights && node == nullptr; i++)
      if (fileScene->mLights[i]->mName == fileNode->mName)
      {
         const aiLight *fileLight = fileScene->mLights[i];
         glm::vec3 position(fileLight->mPosition.x, fileLight->mPosition.y, fileLight->mPosition.z);
         glm::vec3 direction(fileLight->mDirection.x, fileLight->mDirection.y, fileLight->mDirection.z);
         glm::vec3 up(fileLight->mUp.x, fileLight->mUp.y, fileLight->mUp.z);
         node = loadLight(fileLight);
         if (glm::length(glm::cross(direction, up)) > 0.0f)
            matrix = matrix * glm::inverse(glm::lookAt(position, position + direction, up));
         else
            matrix = matrix * glm::translate(glm::mat4(1.0f), position);
      }

   if (node == nullptr && fileNode->mNumMeshes == 1)
      node = loadMesh(fileScene->mMeshes[fileNode->mMeshes[0]], name, materials);

   if (node == nullptr)
   {
      node = keep(std::make_unique<Node>(name));
      for (unsigned int i = 0; i < fileNode->mNumMeshes; i++)
      {
         const aiMesh *fileMesh = fileScene->mMeshes[fileNode->mMeshes[i]];
         node->addChild(loadMesh(fileMesh, fileMesh->mName.C_Str(), materials));
      }
   }

   node->setMatrix(matrix);
   for (unsigned int i = 0; i < fileNode->mNumChildren; i++)
      node->addChild(loadNode(fileScene, fileNode->mChildren[i], materials));

   return node;
}



////////////////////////
// BODY OF CLASS Base //
////////////////////////

// Const/dest:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Constructor.
 */
ENG_API Eng::Base::Base() : reserved(std::make_unique<Eng::Base::Reserved>())
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Destructor. If the client did not call free(), it is called here, so that the objects created by load() are deleted
 * and FreeImage and FreeGLUT are released anyway.
 */
ENG_API Eng::Base::~Base()
{
   if (reserved->initFlag)
      free();

#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}


// Singleton:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets a reference to the (unique) singleton instance.
 * @return reference to singleton instance
 */
Eng::Base ENG_API &Eng::Base::getInstance()
{
   static Base instance;
   return instance;
}


// Init/free:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Init internal components: creates the window and the OpenGL context (with a stencil buffer, used by the shadows),
 * registers the callbacks and enables depth test, face culling, lighting and normalization of normals. The lights are switched on by the Light class.
 * Switches V-Sync off (swap interval 0, through the WGL_EXT_swap_control extension on Windows and GLX_EXT_swap_control
 * on Linux), so the frame rate is not limited to the refresh rate of the monitor (e.g. 60 FPS): the driver settings can
 * still force it on.
 * Initializes FreeImage (static library): only once, here, because init() fails when the engine is already initialized.
 * @param title window title
 * @param width window width, in pixels
 * @param height window height, in pixels
 * @return TF
 */
bool ENG_API Eng::Base::init(const std::string &title, int width, int height)
{
   if (reserved->initFlag)
   {
      std::cout << "ERROR: engine already initialized" << std::endl;
      return false;
   }

   if (width <= 0 || height <= 0)
   {
      std::cout << "ERROR: invalid window size" << std::endl;
      return false;
   }

   int argc = 1;
   char programName[] = "engine";
   char *argv[] = { programName };
   glutInit(&argc, argv);
   glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL);
   glutInitWindowSize(width, height);
   glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);
   glutCreateWindow(title.c_str());

   glutDisplayFunc(displayCallback);
   glutReshapeFunc(reshapeCallback);
   glutCloseFunc(closeCallback);
   glutIgnoreKeyRepeat(1);

   glEnable(GL_DEPTH_TEST);
   glEnable(GL_CULL_FACE);
   glEnable(GL_LIGHTING);
   glEnable(GL_NORMALIZE);
   glLightModelf(GL_LIGHT_MODEL_LOCAL_VIEWER, 1.0f);

#ifdef _WIN32
   using SwapIntervalFunction = BOOL (WINAPI *)(int interval);
   SwapIntervalFunction swapInterval = reinterpret_cast<SwapIntervalFunction>(wglGetProcAddress("wglSwapIntervalEXT"));
   if (swapInterval != nullptr)
      swapInterval(0);
#else
   Display *display = glXGetCurrentDisplay();
   const char *extensions = display != nullptr ? glXQueryExtensionsString(display, DefaultScreen(display)) : nullptr;
   if (extensions != nullptr && std::strstr(extensions, "GLX_EXT_swap_control") != nullptr)
   {
      using SwapIntervalFunction = void (*)(Display *display, GLXDrawable drawable, int interval);
      SwapIntervalFunction swapInterval = reinterpret_cast<SwapIntervalFunction>(glXGetProcAddressARB(reinterpret_cast<const GLubyte *>("glXSwapIntervalEXT")));
      if (swapInterval != nullptr)
         swapInterval(display, glXGetCurrentDrawable(), 0);
   }
#endif

   FreeImage_Initialise();

   reserved->width = width;
   reserved->height = height;
   reserved->running = true;

   std::cout << "[>] " << LIB_NAME << " initialized" << std::endl;
   reserved->initFlag = true;
   return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Free internal components: deletes the objects created by load(), releases FreeImage, then closes the window and releases
 * FreeGLUT. If the window is still open, the textures release their images from the graphics card; if the user already
 * closed it, the OpenGL context is gone together with all its textures, and deleting them again does nothing.
 * @return TF
 */
bool ENG_API Eng::Base::free()
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return false;
   }

   reserved->loadedObjects.clear();
   reserved->shadowLights.clear();
   FreeImage_DeInitialise();
   glutExit();
   reserved->running = false;

   std::cout << "[<] " << LIB_NAME << " deinitialized" << std::endl;
   reserved->initFlag = false;
   return true;
}


// Callbacks:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the function called when a key is pressed. Using it is optional: the client decides.
 * @param callback function receiving the key and the mouse position, in pixels (nullptr = no keyboard callback)
 */
void ENG_API Eng::Base::setKeyboardCallback(void (*callback)(unsigned char key, int mouseX, int mouseY))
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   glutKeyboardFunc(callback);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the function called when a key is released. Together with setKeyboardCallback() it tells which keys are held
 * down (the key repeat of the system is ignored: a held key gives one press and one release). Using it is optional.
 * @param callback function receiving the key and the mouse position, in pixels (nullptr = no key release callback)
 */
void ENG_API Eng::Base::setKeyboardUpCallback(void (*callback)(unsigned char key, int mouseX, int mouseY))
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   glutKeyboardUpFunc(callback);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the function called when a special key (e.g. an arrow: KEY_LEFT, KEY_RIGHT) is pressed.
 * Using it is optional.
 * @param callback function receiving the key and the mouse position, in pixels (nullptr = no special key callback)
 */
void ENG_API Eng::Base::setSpecialKeyCallback(void (*callback)(int key, int mouseX, int mouseY))
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   static_assert(KEY_LEFT == GLUT_KEY_LEFT && KEY_RIGHT == GLUT_KEY_RIGHT);
   glutSpecialFunc(callback);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the function called when a special key (e.g. an arrow) is released. Using it is optional.
 * @param callback function receiving the key and the mouse position, in pixels (nullptr = no special key release callback)
 */
void ENG_API Eng::Base::setSpecialKeyUpCallback(void (*callback)(int key, int mouseX, int mouseY))
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   glutSpecialUpFunc(callback);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the function called when a mouse button is pressed or released. Using it is optional.
 * @param callback function receiving the button (e.g. MOUSE_LEFT), its state (e.g. MOUSE_DOWN)
 * and the mouse position, in pixels (nullptr = no mouse button callback)
 */
void ENG_API Eng::Base::setMouseButtonCallback(void (*callback)(int button, int state, int mouseX, int mouseY))
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   static_assert(MOUSE_LEFT == GLUT_LEFT_BUTTON && MOUSE_DOWN == GLUT_DOWN);
   glutMouseFunc(callback);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the function called when the mouse moves while a button is held down. Using it is optional.
 * @param callback function receiving the mouse position, in pixels (nullptr = no mouse motion callback)
 */
void ENG_API Eng::Base::setMouseMotionCallback(void (*callback)(int mouseX, int mouseY))
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   glutMotionFunc(callback);
}


// Window:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the color used by clearWindow().
 * @param color RGB color, each component between 0 and 1
 */
void ENG_API Eng::Base::setBackgroundColor(const glm::vec3 &color)
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   glClearColor(color.r, color.g, color.b, 1.0f);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Processes the pending window events and tells whether the window is still open.
 * @return TF (false once the window has been closed)
 */
bool ENG_API Eng::Base::isRunning()
{
   if (!reserved->running)
      return false;

   glutMainLoopEvent();
   return reserved->running;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Clears the color, depth and stencil buffers.
 */
void ENG_API Eng::Base::clearWindow()
{
   if (!reserved->running)
      return;

   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Shows the back buffer on the screen.
 */
void ENG_API Eng::Base::swapBuffers()
{
   if (!reserved->running)
      return;

   glutSwapBuffers();
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the aspect ratio of the window, needed by the client to build the projection matrix of a camera.
 * @return window width divided by window height
 */
float ENG_API Eng::Base::getAspectRatio() const
{
   return static_cast<float>(reserved->width) / static_cast<float>(reserved->height);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the current width of the window, e.g. to place a text on the right side.
 * @return window width, in pixels
 */
int ENG_API Eng::Base::getWindowWidth() const
{
   return reserved->width;
}


// Assets:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Loads a whole 3D scene from a file (glTF/GLB or any other format read by Assimp) and converts it into engine objects:
 * scene graph (nodes and their matrices), meshes, materials, textures (images read with FreeImage) and lights. Assimp turns every polygon into triangles,
 * removes points, lines and degenerate triangles (area 0) and computes the normals when the file has none.
 * The objects belong to the engine and are deleted by free().
 * A relative file name is turned into an absolute path (from the current folder) before loading, so the folder of the
 * file, where the textures are looked for, is always an absolute path too.
 * @param fileName name of the file (absolute path, or relative to the current folder)
 * @return root node of the loaded scene, or nullptr on error
 */
Eng::Node ENG_API *Eng::Base::load(const std::string &fileName)
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return nullptr;
   }

   std::filesystem::path filePath = std::filesystem::absolute(fileName).lexically_normal();
   std::string fullName = filePath.string();

   Assimp::Importer importer;
   importer.SetPropertyInteger(AI_CONFIG_PP_FD_REMOVE, 1);
   importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, aiPrimitiveType_POINT | aiPrimitiveType_LINE);
   const aiScene *fileScene = importer.ReadFile(fullName.c_str(), aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
      aiProcess_FindDegenerates | aiProcess_SortByPType | aiProcess_GenSmoothNormals);
   if (fileScene == nullptr || fileScene->mRootNode == nullptr)
   {
      std::cout << "ERROR: unable to load " << fullName << " (" << importer.GetErrorString() << ")" << std::endl;
      return nullptr;
   }

   std::filesystem::path folder = filePath.parent_path();
   std::vector<Material *> materials;
   for (unsigned int i = 0; i < fileScene->mNumMaterials; i++)
      materials.push_back(reserved->loadMaterial(fileScene->mMaterials[i], folder));

   Node *root = reserved->loadNode(fileScene, fileScene->mRootNode, materials);

   std::cout << "[>] " << fullName << " loaded: " << fileScene->mNumMeshes << " meshes, " << fileScene->mNumMaterials
             << " materials, " << fileScene->mNumLights << " lights" << std::endl;
   return root;
}


// Rendering:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Switches between wireframe and solid mode.
 * @param enabled true for wireframe, false for solid
 */
void ENG_API Eng::Base::setWireframe(bool enabled)
{
   if (!reserved->running)
      return;

   glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
   reserved->wireframe = enabled;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Tells whether wireframe mode is active.
 * @return TF
 */
bool ENG_API Eng::Base::isWireframe() const
{
   return reserved->wireframe;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Switches between Gouraud shading (the colors computed at the vertices are interpolated across each face) and flat
 * shading (each face has one color).
 * @param enabled true for Gouraud shading (GL_SMOOTH), false for flat shading (GL_FLAT)
 */
void ENG_API Eng::Base::setSmoothShading(bool enabled)
{
   if (!reserved->running)
      return;

   glShadeModel(enabled ? GL_SMOOTH : GL_FLAT);
   reserved->smoothShading = enabled;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Tells whether Gouraud shading is active.
 * @return TF (false = flat shading)
 */
bool ENG_API Eng::Base::isSmoothShading() const
{
   return reserved->smoothShading;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Adds a light that casts the shadows of the scene on the large horizontal surfaces, such as the floor and the
 * top of a table (see List::renderShadows()).
 * @param light light that casts the shadows (nullptr is ignored)
 * @param ignoredMeshes meshes that surround the light (bulb, shade, sphere): they cast no shadow of their own
 */
void ENG_API Eng::Base::addShadowLight(const Light *light, const std::vector<Mesh *> &ignoredMeshes)
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return;
   }

   if (light != nullptr)
      reserved->shadowLights.push_back({ light, std::vector<const Node *>(ignoredMeshes.begin(), ignoredMeshes.end()) });
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Renders a list seen from a camera: loads the projection matrix of the camera, then renders the list
 * with the inverse camera matrix and the shadows cast by the shadow lights (see addShadowLight()).
 * @param camera camera used to look at the scene
 * @param list list of the nodes to render, already filled with List::pass()
 */
void ENG_API Eng::Base::render(const Camera &camera, const List &list)
{
   if (!reserved->running)
      return;

   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(camera.getProjectionMatrix()));

   glMatrixMode(GL_MODELVIEW);
   glm::mat4 cameraInverseMatrix = camera.getInverseMatrix();
   list.render(cameraInverseMatrix);
   list.renderShadows(cameraInverseMatrix, reserved->shadowLights);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Draws a 2D text over the rendered scene (e.g. a legend of the keys), with the text function of FreeGLUT.
 * Call it after render() and before swapBuffers(). Lighting, depth test, texture mapping and alpha test are off while drawing the text.
 * @param text text to draw (a newline character starts a new line)
 * @param x distance from the left border of the window, in pixels
 * @param y distance from the top border of the window to the first line, in pixels
 * @param color RGB color, each component between 0 and 1
 */
void ENG_API Eng::Base::drawText(const std::string &text, int x, int y, const glm::vec3 &color)
{
   if (!reserved->running)
      return;

   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(glm::ortho(0.0f, static_cast<float>(reserved->width), 0.0f, static_cast<float>(reserved->height), -1.0f, 1.0f)));
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();

   glDisable(GL_LIGHTING);
   glDisable(GL_DEPTH_TEST);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_ALPHA_TEST);
   glColor3f(color.r, color.g, color.b);
   glRasterPos2i(x, reserved->height - y);
   glutBitmapString(GLUT_BITMAP_8_BY_13, reinterpret_cast<const unsigned char *>(text.c_str()));
   glEnable(GL_DEPTH_TEST);
   glEnable(GL_LIGHTING);
}


// FreeGLUT callbacks:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Display callback required by FreeGLUT. Empty: the client draws inside its own loop.
 */
void ENG_API Eng::Base::displayCallback()
{}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Reshape callback: updates the viewport and the size used for the aspect ratio. The size is kept at least 1 x 1
 * pixel (a minimized window has size 0), so the aspect ratio is never 0 or infinite.
 * @param width new window width, in pixels
 * @param height new window height, in pixels
 */
void ENG_API Eng::Base::reshapeCallback(int width, int height)
{
   Base &eng = getInstance();
   eng.reserved->width = width > 0 ? width : 1;
   eng.reserved->height = height > 0 ? height : 1;
   glViewport(0, 0, width, height);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Close callback: the window has been closed by the user.
 */
void ENG_API Eng::Base::closeCallback()
{
   getInstance().reserved->running = false;
}
