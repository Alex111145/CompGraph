/**
 * @file		light.cpp
 * @brief	Light source (directional, omnidirectional or spot)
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

   // GLM:
   #include <glm/gtc/type_ptr.hpp>

   // C/C++:
   #include <iostream>



/////////////////////////
// BODY OF CLASS Light //
/////////////////////////

bool Eng::Light::lightNumberUsed[Eng::Light::MAX_LIGHTS] = {};


// Const/dest:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Constructor. Takes the first free OpenGL light: the fixed pipeline has 8 of them (GL_LIGHT0 to GL_LIGHT7), so at most
 * 8 lights can exist at the same time (the scene of the viewer has 2). The destructor gives the OpenGL light back, so a
 * light created later can use it again. If all 8 are taken, the light is created but not used.
 * Default colors: diffuse and specular white (the ambient color is the OpenGL default, black); spot cutoff 30 degrees;
 * no attenuation (constant 1, linear 0, quadratic 0, as in OpenGL); switched on.
 * @param name light name
 * @param type type of light
 */
ENG_API Eng::Light::Light(const std::string &name, Type type) : Node(name), type{ type }, lightNumber{ -1 },
   diffuse{ glm::vec4(1.0f) }, specular{ glm::vec4(1.0f) }, cutoff{ 30.0f },
   attenuation{ glm::vec3(1.0f, 0.0f, 0.0f) }, enabled{ true }
{
   for (int number = 0; number < MAX_LIGHTS && lightNumber < 0; number++)
      if (!lightNumberUsed[number])
      {
         lightNumberUsed[number] = true;
         lightNumber = number;
      }

   if (lightNumber < 0)
      std::cout << "ERROR: too many lights (at most " << MAX_LIGHTS << " at the same time), light " << name << " will not be used" << std::endl;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Destructor: switches the OpenGL light off and gives it back, so that a light created later can use it.
 */
ENG_API Eng::Light::~Light()
{
   if (lightNumber < 0)
      return;

   glDisable(GL_LIGHT0 + lightNumber);
   lightNumberUsed[lightNumber] = false;
}


// Properties:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the diffuse color.
 * @param diffuse RGBA color, each component between 0 and 1
 */
void ENG_API Eng::Light::setDiffuse(const glm::vec4 &diffuse)
{
   this->diffuse = glm::clamp(diffuse, 0.0f, 1.0f);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the specular color.
 * @param specular RGBA color, each component between 0 and 1
 */
void ENG_API Eng::Light::setSpecular(const glm::vec4 &specular)
{
   this->specular = glm::clamp(specular, 0.0f, 1.0f);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the half angle of the cone of a spot light.
 * @param cutoff angle in degrees, between 0 and 90
 * @return TF (false if the light is not a spot light or the angle is not valid)
 */
bool ENG_API Eng::Light::setCutoff(float cutoff)
{
   if (type != Type::SPOT || cutoff < 0.0f || cutoff > 90.0f)
   {
      std::cout << "ERROR: invalid cutoff for light " << getName() << std::endl;
      return false;
   }

   this->cutoff = cutoff;
   return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets how the light gets weaker with the distance d from the light: the light is divided by
 * constant + linear * d + quadratic * d^2 (OpenGL ignores it for a directional light).
 * @param constant constant factor (default 1)
 * @param linear linear factor (default 0)
 * @param quadratic quadratic factor (default 0)
 */
void ENG_API Eng::Light::setAttenuation(float constant, float linear, float quadratic)
{
   attenuation = glm::vec3(constant, linear, quadratic);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Switches the light on or off. The change is applied by render(), at the next frame.
 * @param enabled true to switch the light on, false to switch it off
 */
void ENG_API Eng::Light::setEnabled(bool enabled)
{
   this->enabled = enabled;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Tells if the light is switched on.
 * @return TF (true if the light is on)
 */
bool ENG_API Eng::Light::isEnabled() const
{
   return enabled;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the OpenGL light used by this light.
 * @return number of the OpenGL light, from 0 to 7 (the light is GL_LIGHT0 + number), or -1 if no OpenGL light was left
 */
int ENG_API Eng::Light::getLightNumber() const
{
   return lightNumber;
}


// Rendering:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Loads the modelview matrix and passes the light settings to OpenGL, then switches the light on.
 * Directional: position with w = 0. Omni: position with w = 1 and cutoff 180 (special value). Spot: w = 1 and its cutoff.
 * If the light is switched off, the OpenGL light is only disabled (glDisable) and nothing else is passed.
 * @param modelViewMatrix matrix that brings the light coordinates into eye coordinates
 */
void ENG_API Eng::Light::render(const glm::mat4 &modelViewMatrix) const
{
   if (lightNumber < 0)
      return;

   GLenum light = GL_LIGHT0 + lightNumber;
   if (!enabled)
   {
      glDisable(light);
      return;
   }

   Node::render(modelViewMatrix);

   glm::vec4 position = type == Type::DIRECTIONAL ? glm::vec4(0.0f, 0.0f, 1.0f, 0.0f) : glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
   glm::vec3 direction(0.0f, 0.0f, -1.0f);
   float lightCutoff = type == Type::SPOT ? cutoff : 180.0f;

   glLightfv(light, GL_DIFFUSE, glm::value_ptr(diffuse));
   glLightfv(light, GL_SPECULAR, glm::value_ptr(specular));
   glLightfv(light, GL_POSITION, glm::value_ptr(position));
   glLightfv(light, GL_SPOT_DIRECTION, glm::value_ptr(direction));
   glLightf(light, GL_SPOT_CUTOFF, lightCutoff);
   glLightf(light, GL_CONSTANT_ATTENUATION, attenuation.x);
   glLightf(light, GL_LINEAR_ATTENUATION, attenuation.y);
   glLightf(light, GL_QUADRATIC_ATTENUATION, attenuation.z);
   glEnable(light);
}
