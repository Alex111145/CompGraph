/**
 * @file		object.h
 * @brief	Base class of every engine object
 *
 * @author	Alessio Gervasini (Master) SUPSI
 */
#pragma once



///////////////
// NAMESPACE //
///////////////

namespace Eng {



//////////////////
// CLASS Object //
//////////////////

/**
 * @brief Abstract base class: gives every object a name, and declares the render method.
 */
class ENG_API Object
{
//////////
public: //
//////////

   // Const/dest:
   Object(const Object &) = delete;
   virtual ~Object();

   // Operators:
   Object &operator=(const Object &) = delete;

   // Get:
   const std::string &getName() const;

   // Rendering:
   /**
    * Renders the object.
    * @param modelViewMatrix matrix that brings the object coordinates into eye coordinates
    */
   virtual void render(const glm::mat4 &modelViewMatrix) const = 0;


/////////////
protected: //
/////////////

   // Const/dest:
   explicit Object(const std::string &name);


///////////
private: //
///////////

   std::string name;             ///< Name
};

}; // end of namespace Eng::
