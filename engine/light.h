/**
 * @file		light.h
 * @brief	Light source (directional, omnidirectional or spot)
 *
 * @author	Alessio Gervasini (Master) SUPSI
 */
#pragma once



///////////////
// NAMESPACE //
///////////////

namespace Eng {



/////////////////
// CLASS Light //
/////////////////

/**
 * @brief Scene graph node that emits light. Its position and direction come from its matrix:
 * the light sits at the origin of the node and points along its -Z axis.
 */
class ENG_API Light : public Node
{
//////////
public: //
//////////

   /**
    * @brief Main types of light.
    */
   enum class Type
   {
      DIRECTIONAL,   ///< Infinite light, all rays parallel (e.g. the sun)
      OMNI,          ///< Point light, same light in all directions (e.g. a candle)
      SPOT           ///< Light with a cone of effect (e.g. a flashlight)
   };

   // Const/dest:
   Light(const std::string &name, Type type);
   ~Light() override;

   // Properties:
   void setDiffuse(const glm::vec4 &diffuse);
   void setSpecular(const glm::vec4 &specular);
   bool setCutoff(float cutoff);
   void setAttenuation(float constant, float linear, float quadratic);
   void setEnabled(bool enabled);
   bool isEnabled() const;
   int getLightNumber() const;

   // Rendering:
   void render(const glm::mat4 &modelViewMatrix) const override;


///////////
private: //
///////////

   // Properties:
   Type type;                         ///< Type of light
   int lightNumber;                   ///< OpenGL light used, from 0 to 7 (-1 = no light left)
   glm::vec4 diffuse;                 ///< Diffuse color (RGBA)
   glm::vec4 specular;                ///< Specular color (RGBA)
   float cutoff;                      ///< Half angle of the cone, in degrees (spot light only)
   glm::vec3 attenuation;             ///< Constant, linear and quadratic attenuation factors (omni and spot lights only)
   bool enabled;                      ///< True when the light is switched on

   // OpenGL lights:
   static constexpr int MAX_LIGHTS = 8;       ///< OpenGL lights of the fixed pipeline (GL_LIGHT0 to GL_LIGHT7)
   static bool lightNumberUsed[MAX_LIGHTS];   ///< True for each OpenGL light taken by an existing light
};

}; // end of namespace Eng::
