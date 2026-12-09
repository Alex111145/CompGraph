/**
 * @file		list.cpp
 * @brief	List of the nodes to render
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

   // C/C++:
   #include <algorithm>
   #include <limits>



////////////////////////
// BODY OF CLASS List //
////////////////////////

// Const/dest:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Constructor.
 * @param name list name
 */
ENG_API Eng::List::List(const std::string &name) : Object(name)
{}


// Filling:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Visits a node and, recursively, its children (depth-first). The world matrix of each node is the world matrix
 * of its parent multiplied by its own matrix. Lights go to the front of the list, meshes to the back,
 * other nodes (root, cameras) are not added.
 * @param node node to visit (nullptr = nothing to do)
 * @param parentMatrix world matrix of the parent (identity for the root)
 */
void ENG_API Eng::List::pass(const Node *node, const glm::mat4 &parentMatrix)
{
   if (node == nullptr)
      return;

   glm::mat4 worldMatrix = parentMatrix * node->getMatrix();

   if (dynamic_cast<const Light *>(node) != nullptr)
      instances.insert(instances.begin(), Instance{ node, worldMatrix });
   else if (dynamic_cast<const Mesh *>(node) != nullptr)
      instances.push_back(Instance{ node, worldMatrix });

   for (unsigned int i = 0; i < node->getNumberOfChildren(); i++)
      pass(node->getChild(i), worldMatrix);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Removes all the nodes from the list (to be called at every frame, before pass()).
 */
void ENG_API Eng::List::clear()
{
   instances.clear();
}


// Rendering:
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Renders the nodes in the order of the list. The modelview matrix of each node is the inverse camera matrix
 * multiplied by the world matrix of the node.
 * @param cameraInverseMatrix inverse of the camera matrix in world coordinates
 */
void ENG_API Eng::List::render(const glm::mat4 &cameraInverseMatrix) const
{
   for (const Instance &instance : instances)
      instance.nodePtr->render(cameraInverseMatrix * instance.nodeWorldMatrix);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Renders the planar shadows of the meshes on the floor, lit by a point light (Superbible: projected planar shadows).
 * The floor is the plane y = h, where h is the height of the lowest flat (horizontal) mesh in world coordinates, or the
 * lowest y of all the meshes if no mesh is flat. Each mesh is drawn again,
 * flattened on the floor by the shadow matrix, in 70% opaque black. First the flat meshes lying on the floor are
 * drawn again only into the stencil buffer (value 1, no color): the shadows are then drawn only where the stencil is 1,
 * so they never go outside the floor, and each pixel gets darker only once (the stencil becomes 2), even where the
 * shadows of two meshes overlap. The polygon offset keeps the shadow in front of the floor in the depth buffer. A mesh casts no shadow if it is flat (the floor itself), if it is not completely
 * below the light or if it contains the light (e.g. the glowing sphere around it).
 * @param cameraInverseMatrix inverse of the camera matrix in world coordinates
 * @param light light that casts the shadows (no shadows if nullptr, switched off or not in the list)
 */
void ENG_API Eng::List::renderShadows(const glm::mat4 &cameraInverseMatrix, const Light *light) const
{
   if (light == nullptr || !light->isEnabled())
      return;

   bool lightFound = false;
   glm::vec3 lightPosition(0.0f);
   float floorHeight = std::numeric_limits<float>::max();
   float lowestHeight = std::numeric_limits<float>::max();
   std::vector<glm::vec3> boxMinimum(instances.size()), boxMaximum(instances.size());
   std::vector<bool> flat(instances.size(), false);
   for (size_t i = 0; i < instances.size(); i++)
   {
      if (instances[i].nodePtr == light)
      {
         lightPosition = glm::vec3(instances[i].nodeWorldMatrix[3]);
         lightFound = true;
      }

      const Mesh *mesh = dynamic_cast<const Mesh *>(instances[i].nodePtr);
      if (mesh == nullptr || mesh->getBoxMinimum().x > mesh->getBoxMaximum().x)
         continue;

      boxMinimum[i] = glm::vec3(std::numeric_limits<float>::max());
      boxMaximum[i] = glm::vec3(-std::numeric_limits<float>::max());
      for (int corner = 0; corner < 8; corner++)
      {
         glm::vec3 point((corner & 1) ? mesh->getBoxMaximum().x : mesh->getBoxMinimum().x,
                         (corner & 2) ? mesh->getBoxMaximum().y : mesh->getBoxMinimum().y,
                         (corner & 4) ? mesh->getBoxMaximum().z : mesh->getBoxMinimum().z);
         glm::vec3 worldPoint = glm::vec3(instances[i].nodeWorldMatrix * glm::vec4(point, 1.0f));
         boxMinimum[i] = glm::min(boxMinimum[i], worldPoint);
         boxMaximum[i] = glm::max(boxMaximum[i], worldPoint);
      }
      lowestHeight = std::min(lowestHeight, boxMinimum[i].y);
      flat[i] = boxMaximum[i].y - boxMinimum[i].y < 0.001f;
      if (flat[i])
         floorHeight = std::min(floorHeight, boxMinimum[i].y);
   }
   if (floorHeight == std::numeric_limits<float>::max())
      floorHeight = lowestHeight;

   if (!lightFound || floorHeight == std::numeric_limits<float>::max() || lightPosition.y <= floorHeight)
      return;

   glm::vec4 plane(0.0f, 1.0f, 0.0f, -floorHeight);
   glm::vec4 lightPoint(lightPosition, 1.0f);
   float dot = glm::dot(plane, lightPoint);
   glm::mat4 shadowMatrix;
   for (int column = 0; column < 4; column++)
      for (int row = 0; row < 4; row++)
         shadowMatrix[column][row] = (column == row ? dot : 0.0f) - lightPoint[row] * plane[column];

   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_ALPHA_TEST);
   glDisable(GL_CULL_FACE);
   glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
   glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
   glEnable(GL_POLYGON_OFFSET_FILL);
   glPolygonOffset(-1.0f, -1.0f);
   glDepthMask(GL_FALSE);
   glClear(GL_STENCIL_BUFFER_BIT);
   glEnable(GL_STENCIL_TEST);

   glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
   glDepthFunc(GL_LEQUAL);
   glStencilFunc(GL_ALWAYS, 1, 0xFF);
   glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
   for (size_t i = 0; i < instances.size(); i++)
   {
      const Mesh *mesh = dynamic_cast<const Mesh *>(instances[i].nodePtr);
      if (mesh == nullptr || mesh->getBoxMinimum().x > mesh->getBoxMaximum().x)
         continue;
      if (flat[i] && boxMaximum[i].y - floorHeight < 0.001f)
         mesh->renderGeometry(cameraInverseMatrix * instances[i].nodeWorldMatrix);
   }
   glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
   glDepthFunc(GL_LESS);

   glStencilFunc(GL_EQUAL, 1, 0xFF);
   glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);

   for (size_t i = 0; i < instances.size(); i++)
   {
      const Mesh *mesh = dynamic_cast<const Mesh *>(instances[i].nodePtr);
      if (mesh == nullptr || mesh->getBoxMinimum().x > mesh->getBoxMaximum().x)
         continue;
      bool belowLight = boxMaximum[i].y < lightPosition.y;
      bool containsLight = glm::all(glm::greaterThanEqual(lightPosition, boxMinimum[i])) &&
                           glm::all(glm::lessThanEqual(lightPosition, boxMaximum[i]));
      if (flat[i] || !belowLight || containsLight)
         continue;
      mesh->renderGeometry(cameraInverseMatrix * shadowMatrix * instances[i].nodeWorldMatrix);
   }

   glDisable(GL_STENCIL_TEST);
   glDepthMask(GL_TRUE);
   glDisable(GL_POLYGON_OFFSET_FILL);
   glDisable(GL_BLEND);
   glEnable(GL_CULL_FACE);
   glEnable(GL_LIGHTING);
}
