/**
 * @file		engine.h
 * @brief	Graphics engine main include file
 *
 * @author	Alessio Gervasini (Master) SUPSI
 */
#pragma once



//////////////
// #INCLUDE //
//////////////

   // C/C++:
   #include <memory>
   #include <string>
   #include <vector>

   // GLM:
   #include <glm/glm.hpp>



/////////////
// VERSION //
/////////////

   // Generic info:
#ifdef _DEBUG
   #define LIB_NAME      "Gervasini Project v0.1a (debug)"   ///< Library credits
#else
   #define LIB_NAME      "Gervasini Project v0.1a"   ///< Library credits
#endif
   #define LIB_VERSION   10                           ///< Library version (divide by 10)

   // Export API:
#ifdef _WINDOWS
   // Specifies i/o linkage (VC++ spec):
   #ifdef GRAPHICS_ENGINE_EXPORTS
      #define ENG_API __declspec(dllexport)
   #else
      #define ENG_API __declspec(dllimport)
   #endif

   // Get rid of annoying warnings:
   #pragma warning(disable : 4251)
#else // Under linux
   #define ENG_API
#endif



//////////////
// #INCLUDE //
//////////////

   // Engine classes:
   #include "object.h"
   #include "node.h"
   #include "material.h"
   #include "texture.h"
   #include "mesh.h"
   #include "light.h"
   #include "camera.h"
   #include "list.h"



///////////////
// NAMESPACE //
///////////////

namespace Eng {



///////////////////////
// MAIN ENGINE CLASS //
///////////////////////

/**
 * @brief Base engine main class. This class is a singleton that wraps FreeGLUT and the OpenGL context,
 * and loads 3D scenes from files (with Assimp) and their texture images (with FreeImage).
 */
class ENG_API Base final
{
//////////
public: //
//////////

   // Const/dest:
   Base(Base const &) = delete;
   ~Base();

   // Operators:
   void operator=(Base const &) = delete;

   // Singleton:
   static Base &getInstance();

   // Special keys (values received by the special key callbacks):
   static constexpr int KEY_LEFT = 100;    ///< Left arrow
   static constexpr int KEY_UP = 101;      ///< Up arrow
   static constexpr int KEY_RIGHT = 102;   ///< Right arrow
   static constexpr int KEY_DOWN = 103;    ///< Down arrow

   // Mouse buttons and button states (values received by the mouse button callback):
   static constexpr int MOUSE_LEFT = 0;    ///< Left button
   static constexpr int MOUSE_RIGHT = 2;   ///< Right button
   static constexpr int MOUSE_DOWN = 0;    ///< Button pressed
   static constexpr int MOUSE_UP = 1;      ///< Button released

   // Init/free:
   bool init(const std::string &title, int width, int height);
   bool free();

   // Window:
   void setKeyboardCallback(void (*callback)(unsigned char key, int mouseX, int mouseY));
   void setKeyboardUpCallback(void (*callback)(unsigned char key, int mouseX, int mouseY));
   void setSpecialKeyCallback(void (*callback)(int key, int mouseX, int mouseY));
   void setSpecialKeyUpCallback(void (*callback)(int key, int mouseX, int mouseY));
   void setMouseButtonCallback(void (*callback)(int button, int state, int mouseX, int mouseY));
   void setMouseMotionCallback(void (*callback)(int mouseX, int mouseY));
   void setMouseWheelCallback(void (*callback)(int wheel, int direction, int mouseX, int mouseY));
   void setBackgroundColor(const glm::vec3 &color);
   bool isRunning();
   void clearWindow();
   void swapBuffers();
   float getAspectRatio() const;
   int getWindowWidth() const;

   // Assets:
   Node *load(const std::string &fileName);

   // Rendering:
   void setWireframe(bool enabled);
   bool isWireframe() const;
   void setSmoothShading(bool enabled);
   bool isSmoothShading() const;
   void setShadowLight(const Light *light);
   void render(const Camera &camera, const List &list);
   void drawText(const std::string &text, int x, int y, const glm::vec3 &color);


///////////
private: //
///////////

   // Reserved:
   struct Reserved;
   std::unique_ptr<Reserved> reserved;

   // Const/dest:
   Base();

   // FreeGLUT callbacks:
   static void displayCallback();
   static void reshapeCallback(int width, int height);
   static void closeCallback();
};

}; // end of namespace Eng::
