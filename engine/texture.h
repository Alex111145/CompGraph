/**
 * @file		texture.h
 * @brief	2D texture (material painted with an image)
 *
 * @author	Alessio Gervasini (Master) SUPSI
 */
#pragma once



///////////////
// NAMESPACE //
///////////////

namespace Eng {



///////////////////
// CLASS Texture //
///////////////////

/**
 * @brief Material painted with a 2D image. The image is read from a file with FreeImage and loaded only once into the
 * memory of the graphics card, by load(); then each render() only binds it again. The image is released when the
 * texture is deleted. The transparent pixels of an RGBA image are not drawn (alpha test).
 */
class ENG_API Texture : public Material
{
//////////
public: //
//////////

   // Const/dest:
   explicit Texture(const std::string &name);
   ~Texture() override;

   // Image:
   bool load(const std::string &fileName);

   // Rendering:
   void render(const glm::mat4 &modelViewMatrix) const override;


///////////
private: //
///////////

   // Image:
   unsigned int texId;   ///< Name (identifier) of the OpenGL texture object
   bool transparent;     ///< True if the image has an alpha channel with at least one pixel that is not fully opaque
};

}; // end of namespace Eng::
