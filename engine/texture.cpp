/**
 * @file		texture.cpp
 * @brief	2D texture (material painted with an image read from a file)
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

   // FreeImage:
   #include <FreeImage.h>

   // C/C++:
   #include <iostream>



///////////////////////////
// BODY OF CLASS Texture //
///////////////////////////

// Const/dest:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Constructor: creates and configures the texture, without an image (load() puts the image into it). Texture
 * coordinates outside [0, 1] repeat the image. Filtering: linear when the image is enlarged, trilinear (mipmaps) when
 * it is reduced.
 * @param name texture name
 */
ENG_API Eng::Texture::Texture(const std::string &name) : Material(name),
   texId{ 0 }, transparent{ false }
{
   glGenTextures(1, &texId);
   glBindTexture(GL_TEXTURE_2D, texId);

   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Destructor: releases the image from the memory of the graphics card, when the texture is no longer needed.
 */
ENG_API Eng::Texture::~Texture()
{
   glDeleteTextures(1, &texId);
}


// Image:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Reads an image from a file with FreeImage (PNG, JPEG, TGA, BMP, DDS, ...) and loads it into the texture. This is done
 * only once: the image stays in the memory of the graphics card and render() only binds it again. 24-bit images are
 * loaded as RGB, 32-bit images as RGBA; images with another depth are converted to 32 bits first. FreeImage stores the
 * pixels in BGR(A) order. DDS images are stored upside down, so they are flipped vertically first. The mipmaps (the
 * same image at smaller and smaller sizes, used for the trilinear filtering) are built by gluBuild2DMipmaps().
 * An RGBA image with at least one pixel that is not fully opaque makes the texture transparent (see render()).
 * @param fileName name of the image file
 * @return TF (false if the image cannot be read or loaded into the texture)
 */
bool ENG_API Eng::Texture::load(const std::string &fileName)
{
   FREE_IMAGE_FORMAT format = FreeImage_GetFileType(fileName.c_str(), 0);
   if (format == FIF_UNKNOWN)
      format = FreeImage_GetFIFFromFilename(fileName.c_str());
   if (format == FIF_UNKNOWN)
   {
      std::cout << "ERROR: unable to read image " << fileName << std::endl;
      return false;
   }

   FIBITMAP *bitmap = FreeImage_Load(format, fileName.c_str());
   if (bitmap == nullptr)
   {
      std::cout << "ERROR: unable to read image " << fileName << std::endl;
      return false;
   }

   if (FreeImage_GetBPP(bitmap) != 24 && FreeImage_GetBPP(bitmap) != 32)
   {
      FIBITMAP *converted = FreeImage_ConvertTo32Bits(bitmap);
      FreeImage_Unload(bitmap);
      bitmap = converted;
      if (bitmap == nullptr)
      {
         std::cout << "ERROR: unable to convert image " << fileName << std::endl;
         return false;
      }
   }

   if (format == FIF_DDS)
      FreeImage_FlipVertical(bitmap);

   bool alpha = FreeImage_GetBPP(bitmap) == 32;
   unsigned int width = FreeImage_GetWidth(bitmap);
   unsigned int height = FreeImage_GetHeight(bitmap);
   transparent = false;
   for (unsigned int y = 0; alpha && y < height && !transparent; y++)
   {
      const BYTE *pixel = FreeImage_GetScanLine(bitmap, y);
      for (unsigned int x = 0; x < width && !transparent; x++, pixel += 4)
         transparent = pixel[FI_RGBA_ALPHA] < 255;
   }

   glBindTexture(GL_TEXTURE_2D, texId);
   if (gluBuild2DMipmaps(GL_TEXTURE_2D, alpha ? GL_RGBA : GL_RGB, width, height,
                         alpha ? GL_BGRA_EXT : GL_BGR_EXT, GL_UNSIGNED_BYTE, FreeImage_GetBits(bitmap)) != 0)
   {
      std::cout << "ERROR: unable to load image " << fileName << " into the texture" << std::endl;
      FreeImage_Unload(bitmap);
      return false;
   }

   std::cout << "[>] " << fileName << " loaded: " << width << " x " << height << ", " << FreeImage_GetBPP(bitmap) << " bit"
             << (transparent ? ", transparent" : "") << std::endl;
   FreeImage_Unload(bitmap);
   return true;
}


// Rendering:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Passes the material properties to OpenGL, then binds the texture and enables texture mapping, so that the faces
 * drawn next are painted with the image. If the texture is transparent, the alpha test is enabled too: the pixels whose
 * alpha is not greater than 0.5 are not drawn, so the faces show holes where the image is transparent.
 * @param modelViewMatrix not used: a texture has no position
 */
void ENG_API Eng::Texture::render(const glm::mat4 &modelViewMatrix) const
{
   Material::render(modelViewMatrix);

   glBindTexture(GL_TEXTURE_2D, texId);
   glEnable(GL_TEXTURE_2D);
   if (transparent)
   {
      glAlphaFunc(GL_GREATER, 0.5f);
      glEnable(GL_ALPHA_TEST);
   }
}
