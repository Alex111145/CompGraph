/**
 * @file		mesh.cpp
 * @brief	Mesh made of triangles (vertex list + face list)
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
   #include <limits>



////////////////////////
// BODY OF CLASS Mesh //
////////////////////////

// Const/dest:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Constructor. The mesh starts empty: no vertices, no faces and no material.
 * @param name mesh name
 */
ENG_API Eng::Mesh::Mesh(const std::string &name) : Node(name), material{ nullptr },
   boxMinimum{ glm::vec3(std::numeric_limits<float>::max()) }, boxMaximum{ glm::vec3(-std::numeric_limits<float>::max()) }
{}


// Geometry:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Adds a vertex at the end of the vertex list. Its index is the number of vertices added before it. The bounding box
 * grows to contain the vertex.
 * @param position position of the vertex, in object coordinates
 * @param normal normal of the vertex
 * @param texCoord texture coordinates (s, t) of the vertex, usually between 0 and 1
 */
void ENG_API Eng::Mesh::addVertex(const glm::vec3 &position, const glm::vec3 &normal, const glm::vec2 &texCoord)
{
   positions.push_back(position);
   normals.push_back(normal);
   texCoords.push_back(texCoord);
   boxMinimum = glm::min(boxMinimum, position);
   boxMaximum = glm::max(boxMaximum, position);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Adds a face (a triangle) at the end of the face list. Its vertices are given in counterclockwise order, as seen from
 * the front side of the face.
 * @param vertex0 index of the first vertex
 * @param vertex1 index of the second vertex
 * @param vertex2 index of the third vertex
 * @return TF (false if an index is not in the vertex list)
 */
bool ENG_API Eng::Mesh::addFace(unsigned int vertex0, unsigned int vertex1, unsigned int vertex2)
{
   if (vertex0 >= positions.size() || vertex1 >= positions.size() || vertex2 >= positions.size())
   {
      std::cout << "ERROR: invalid face for mesh " << getName() << std::endl;
      return false;
   }

   faces.push_back(glm::uvec3(vertex0, vertex1, vertex2));
   return true;
}


// Material:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Sets the material.
 * @param material material used to draw the mesh, also a Texture (nullptr = default Material)
 */
void ENG_API Eng::Mesh::setMaterial(const Material *material)
{
   this->material = material;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the material.
 * @return material used to draw the mesh (nullptr = default Material)
 */
const Eng::Material ENG_API *Eng::Mesh::getMaterial() const
{
   return material;
}


// Geometry access:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the vertex list.
 * @return position of each vertex, in object coordinates
 */
const std::vector<glm::vec3> ENG_API &Eng::Mesh::getPositions() const
{
   return positions;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the face list.
 * @return the faces, each one given by the indices of its 3 vertices in the vertex list
 */
const std::vector<glm::uvec3> ENG_API &Eng::Mesh::getFaces() const
{
   return faces;
}


// Bounding box:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the corner of the bounding box with the smallest coordinates.
 * @return smallest x, y and z of the vertices, in object coordinates (largest float values if the mesh has no vertices)
 */
const glm::vec3 ENG_API &Eng::Mesh::getBoxMinimum() const
{
   return boxMinimum;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets the corner of the bounding box with the largest coordinates.
 * @return largest x, y and z of the vertices, in object coordinates (smallest float values if the mesh has no vertices)
 */
const glm::vec3 ENG_API &Eng::Mesh::getBoxMaximum() const
{
   return boxMaximum;
}


// Rendering:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Loads the modelview matrix, applies the material and draws the faces. Starting from the vertex list and the face list,
 * the coordinates of each face are rebuilt inside one glBegin(GL_TRIANGLES) / glEnd() block: for each corner of the face,
 * its normal, its texture coordinates and its position are taken from the vertex list through the index stored in the face.
 * Without a material, a default Material (the default values of the Material constructor) is applied, so the mesh does
 * not keep the material of the mesh drawn before it (OpenGL keeps the last material set).
 * @param modelViewMatrix matrix that brings the object coordinates into eye coordinates
 */
void ENG_API Eng::Mesh::render(const glm::mat4 &modelViewMatrix) const
{
   Node::render(modelViewMatrix);

   static const Material defaultMaterial("default material");
   if (material != nullptr)
      material->render(modelViewMatrix);
   else
      defaultMaterial.render(modelViewMatrix);

   glBegin(GL_TRIANGLES);
   for (const glm::uvec3 &face : faces)
      for (int corner = 0; corner < 3; corner++)
      {
         glNormal3fv(glm::value_ptr(normals[face[corner]]));
         glTexCoord2fv(glm::value_ptr(texCoords[face[corner]]));
         glVertex3fv(glm::value_ptr(positions[face[corner]]));
      }
   glEnd();
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Like render(), but draws only some faces, with their material, normals and texture coordinates.
 * Used for the shadows: the surfaces in shadow are drawn again with the lights that do not reach them switched off.
 * @param modelViewMatrix matrix that brings the object coordinates into eye coordinates
 * @param faceIndices indices of the faces to draw, in the face list
 */
void ENG_API Eng::Mesh::renderFaces(const glm::mat4 &modelViewMatrix, const std::vector<unsigned int> &faceIndices) const
{
   Node::render(modelViewMatrix);

   static const Material defaultMaterial("default material");
   if (material != nullptr)
      material->render(modelViewMatrix);
   else
      defaultMaterial.render(modelViewMatrix);

   glBegin(GL_TRIANGLES);
   for (unsigned int faceIndex : faceIndices)
      for (int corner = 0; corner < 3; corner++)
      {
         glNormal3fv(glm::value_ptr(normals[faces[faceIndex][corner]]));
         glTexCoord2fv(glm::value_ptr(texCoords[faces[faceIndex][corner]]));
         glVertex3fv(glm::value_ptr(positions[faces[faceIndex][corner]]));
      }
   glEnd();
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Loads the modelview matrix and draws only the shape of some faces, without normals, texture coordinates and material.
 * Used for the shadows, to mark pixels in the stencil buffer.
 * @param modelViewMatrix matrix that brings the object coordinates into eye coordinates
 * @param faceIndices indices of the faces to draw, in the face list
 */
void ENG_API Eng::Mesh::renderFaceShapes(const glm::mat4 &modelViewMatrix, const std::vector<unsigned int> &faceIndices) const
{
   Node::render(modelViewMatrix);

   glBegin(GL_TRIANGLES);
   for (unsigned int faceIndex : faceIndices)
      for (int corner = 0; corner < 3; corner++)
         glVertex3fv(glm::value_ptr(positions[faces[faceIndex][corner]]));
   glEnd();
}
