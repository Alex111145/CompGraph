/**
 * @file		mesh.h
 * @brief	Mesh made of triangles (vertex list + face list)
 *
 * @author	Alessio Gervasini (Master) SUPSI
 */
#pragma once



///////////////
// NAMESPACE //
///////////////

namespace Eng {



////////////////
// CLASS Mesh //
////////////////

/**
 * @brief Scene graph node that draws a triangle mesh with a material. The geometry is stored as in most 3D file formats:
 * a list of vertices (each one defined once, with its position, normal and texture coordinates) and a list of faces,
 * where each face is a triangle given by the indices of its 3 vertices.
 */
class ENG_API Mesh : public Node
{
//////////
public: //
//////////

   // Const/dest:
   explicit Mesh(const std::string &name);

   // Geometry:
   void addVertex(const glm::vec3 &position, const glm::vec3 &normal, const glm::vec2 &texCoord);
   bool addFace(unsigned int vertex0, unsigned int vertex1, unsigned int vertex2);

   // Material:
   void setMaterial(const Material *material);
   const Material *getMaterial() const;

   // Geometry access:
   const std::vector<glm::vec3> &getPositions() const;
   const std::vector<glm::uvec3> &getFaces() const;

   // Bounding box:
   const glm::vec3 &getBoxMinimum() const;
   const glm::vec3 &getBoxMaximum() const;

   // Rendering:
   void render(const glm::mat4 &modelViewMatrix) const override;
   void renderFaces(const glm::mat4 &modelViewMatrix, const std::vector<unsigned int> &faceIndices) const;
   void renderFaceShapes(const glm::mat4 &modelViewMatrix, const std::vector<unsigned int> &faceIndices) const;


///////////
private: //
///////////

   // Geometry:
   std::vector<glm::vec3> positions;   ///< Vertex list: position of each vertex
   std::vector<glm::vec3> normals;     ///< Normal of each vertex (same index as in positions)
   std::vector<glm::vec2> texCoords;   ///< Texture coordinates (s, t) of each vertex (same index as in positions)
   std::vector<glm::uvec3> faces;      ///< Face list: each face is a triangle, given by the indices of its 3 vertices

   // Material:
   const Material *material;           ///< Material used, also a Texture (nullptr = default Material)

   // Bounding box:
   glm::vec3 boxMinimum;               ///< Smallest x, y and z of the vertices (bounding box), in object coordinates
   glm::vec3 boxMaximum;               ///< Largest x, y and z of the vertices (bounding box), in object coordinates
};

}; // end of namespace Eng::
