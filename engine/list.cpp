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
   #include <cmath>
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
 * Renders the planar shadows cast by point lights (Superbible: projected planar shadows, with the stencil buffer) on the
 * large horizontal surfaces of the scene, such as the floor and the top of a table. A surface in the shadow of a light
 * is drawn again without that light, so it keeps the light of the others.
 * The receivers are found from the geometry, in world coordinates: the faces that are horizontal (their three vertices at
 * the same height) and turned upwards are grouped by height into planes y = h, and a plane receives shadows if its area
 * is at least 0.5% of the largest one (floor, top of the table, seat of the chair, top of the bed frame). Each bit of the stencil buffer has a meaning: bit 7 marks the pixels of the plane
 * being processed, bit k (k = 0 to 6) the pixels in the shadow of the k-th shadow light. For each light and each plane
 * below it, the faces of the plane are drawn into the stencil only (bit 7 set where they are visible); then the faces
 * between the plane and the light (all three vertices not below the plane and below the light) whose shadow can fall on
 * the plane (the rectangle in x and z around the flattened face meets the rectangle around the plane) are drawn flattened
 * on the plane by the shadow matrix, setting bit k only where bit 7 is set, so the shadow never goes outside the surface;
 * then bit 7 is cleared. Only these faces are projected, because the projection from a point light is valid only for
 * the points between the light and the plane; the polygon offset keeps the flattened faces in front of the surface in
 * the depth buffer. At the end, for each combination of shadow bits, the receiver faces are drawn again with their
 * material, with the lights of that combination switched off, only where the stencil holds exactly that combination.
 * The meshes that surround a light (bulb, shade, sphere) cast no shadow of that light; lights that are switched off
 * cast no shadow; at most 7 lights cast shadows.
 * @param cameraInverseMatrix inverse of the camera matrix in world coordinates
 * @param shadowLights lights that cast shadows, each one with the meshes around it
 */
void ENG_API Eng::List::renderShadows(const glm::mat4 &cameraInverseMatrix, const std::vector<ShadowLight> &shadowLights) const
{
   const float flatness = 0.001f;
   const float minimumAreaRatio = 0.005f;
   const size_t maximumShadowLights = 7;
   const GLuint receiverBit = 0x80;

   /**
    * @brief Shadow light switched on, with its position.
    */
   struct ActiveLight
   {
      const ShadowLight *shadowLight;   ///< Light with the meshes around it
      glm::vec3 position;               ///< Position of the light, in world coordinates
   };

   /**
    * @brief Horizontal plane y = height made of the horizontal faces turned upwards at that height.
    */
   struct ReceiverPlane
   {
      float height;                                   ///< Height of the plane, in world coordinates
      float area;                                     ///< Total area of its faces
      glm::vec2 minimum;                              ///< Smallest x and z of its faces, in world coordinates
      glm::vec2 maximum;                              ///< Largest x and z of its faces, in world coordinates
      std::vector<std::vector<unsigned int>> faces;   ///< Its faces, for each instance (same index as in instances)
   };

   std::vector<ActiveLight> lights;
   for (const ShadowLight &shadowLight : shadowLights)
   {
      if (shadowLight.light == nullptr || !shadowLight.light->isEnabled() || shadowLight.light->getLightNumber() < 0)
         continue;
      for (const Instance &instance : instances)
         if (instance.nodePtr == shadowLight.light && lights.size() < maximumShadowLights)
            lights.push_back({ &shadowLight, glm::vec3(instance.nodeWorldMatrix[3]) });
   }
   if (lights.empty())
      return;

   std::vector<std::vector<glm::vec3>> worldPositions(instances.size());
   std::vector<std::vector<float>> faceLowest(instances.size()), faceHighest(instances.size());
   std::vector<ReceiverPlane> planes;
   for (size_t i = 0; i < instances.size(); i++)
   {
      const Mesh *mesh = dynamic_cast<const Mesh *>(instances[i].nodePtr);
      if (mesh == nullptr)
         continue;

      worldPositions[i].reserve(mesh->getPositions().size());
      for (const glm::vec3 &position : mesh->getPositions())
         worldPositions[i].push_back(glm::vec3(instances[i].nodeWorldMatrix * glm::vec4(position, 1.0f)));

      const std::vector<glm::uvec3> &faces = mesh->getFaces();
      faceLowest[i].resize(faces.size());
      faceHighest[i].resize(faces.size());
      for (unsigned int f = 0; f < faces.size(); f++)
      {
         const glm::vec3 &a = worldPositions[i][faces[f][0]];
         const glm::vec3 &b = worldPositions[i][faces[f][1]];
         const glm::vec3 &c = worldPositions[i][faces[f][2]];
         faceLowest[i][f] = std::min({ a.y, b.y, c.y });
         faceHighest[i][f] = std::max({ a.y, b.y, c.y });

         glm::vec3 normal = glm::cross(b - a, c - a);
         if (faceHighest[i][f] - faceLowest[i][f] >= flatness || normal.y <= 0.0f)
            continue;
         float height = (a.y + b.y + c.y) / 3.0f;
         auto plane = std::find_if(planes.begin(), planes.end(),
                                   [height, flatness](const ReceiverPlane &receiver) { return std::abs(receiver.height - height) < flatness; });
         if (plane == planes.end())
         {
            planes.push_back({ height, 0.0f, glm::vec2(std::numeric_limits<float>::max()), glm::vec2(-std::numeric_limits<float>::max()),
                               std::vector<std::vector<unsigned int>>(instances.size()) });
            plane = planes.end() - 1;
         }
         plane->area += 0.5f * glm::length(normal);
         for (const glm::vec3 &corner : { a, b, c })
         {
            plane->minimum = glm::min(plane->minimum, glm::vec2(corner.x, corner.z));
            plane->maximum = glm::max(plane->maximum, glm::vec2(corner.x, corner.z));
         }
         plane->faces[i].push_back(f);
      }
   }

   float largestArea = 0.0f;
   for (const ReceiverPlane &plane : planes)
      largestArea = std::max(largestArea, plane.area);
   planes.erase(std::remove_if(planes.begin(), planes.end(),
                               [largestArea, minimumAreaRatio](const ReceiverPlane &plane) { return plane.area < minimumAreaRatio * largestArea; }),
                planes.end());
   if (planes.empty())
      return;

   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_ALPHA_TEST);
   glDisable(GL_CULL_FACE);
   glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
   glDepthMask(GL_FALSE);
   glPolygonOffset(-1.0f, -1.0f);
   glEnable(GL_STENCIL_TEST);
   glClearStencil(0);
   glStencilMask(0xFF);
   glClear(GL_STENCIL_BUFFER_BIT);
   glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

   for (size_t k = 0; k < lights.size(); k++)
   {
      const GLuint lightBit = 1u << k;
      glm::vec4 lightPoint(lights[k].position, 1.0f);
      for (const ReceiverPlane &plane : planes)
      {
         if (plane.height >= lights[k].position.y)
            continue;

         glm::vec4 planeEquation(0.0f, 1.0f, 0.0f, -plane.height);
         float dot = glm::dot(planeEquation, lightPoint);
         glm::mat4 shadowMatrix;
         for (int column = 0; column < 4; column++)
            for (int row = 0; row < 4; row++)
               shadowMatrix[column][row] = (column == row ? dot : 0.0f) - lightPoint[row] * planeEquation[column];

         glStencilMask(receiverBit);
         glStencilFunc(GL_ALWAYS, receiverBit, receiverBit);
         glDepthFunc(GL_LEQUAL);
         for (size_t i = 0; i < instances.size(); i++)
            if (!plane.faces[i].empty())
               static_cast<const Mesh *>(instances[i].nodePtr)->renderFaceShapes(cameraInverseMatrix * instances[i].nodeWorldMatrix, plane.faces[i]);

         glStencilMask(lightBit);
         glStencilFunc(GL_EQUAL, receiverBit | lightBit, receiverBit);
         glDepthFunc(GL_LESS);
         glEnable(GL_POLYGON_OFFSET_FILL);
         const std::vector<const Node *> &ignoredMeshes = lights[k].shadowLight->ignoredMeshes;
         for (size_t i = 0; i < instances.size(); i++)
         {
            const Mesh *mesh = dynamic_cast<const Mesh *>(instances[i].nodePtr);
            if (mesh == nullptr || std::find(ignoredMeshes.begin(), ignoredMeshes.end(), mesh) != ignoredMeshes.end())
               continue;

            const glm::vec3 &light = lights[k].position;
            const std::vector<glm::uvec3> &faces = mesh->getFaces();
            std::vector<unsigned int> casters;
            for (unsigned int f = 0; f < faces.size(); f++)
            {
               if (faceLowest[i][f] <= plane.height - flatness || faceHighest[i][f] < plane.height + flatness ||
                   faceHighest[i][f] >= light.y)
                  continue;
               glm::vec2 shadowMinimum(std::numeric_limits<float>::max()), shadowMaximum(-std::numeric_limits<float>::max());
               for (int corner = 0; corner < 3; corner++)
               {
                  const glm::vec3 &point = worldPositions[i][faces[f][corner]];
                  float scale = (light.y - plane.height) / (light.y - point.y);
                  glm::vec2 shadowPoint(light.x + (point.x - light.x) * scale, light.z + (point.z - light.z) * scale);
                  shadowMinimum = glm::min(shadowMinimum, shadowPoint);
                  shadowMaximum = glm::max(shadowMaximum, shadowPoint);
               }
               if (glm::all(glm::lessThanEqual(shadowMinimum, plane.maximum)) && glm::all(glm::greaterThanEqual(shadowMaximum, plane.minimum)))
                  casters.push_back(f);
            }
            if (!casters.empty())
               mesh->renderFaceShapes(cameraInverseMatrix * shadowMatrix * instances[i].nodeWorldMatrix, casters);
         }
         glDisable(GL_POLYGON_OFFSET_FILL);

         glStencilMask(receiverBit);
         glClear(GL_STENCIL_BUFFER_BIT);
      }
   }

   glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
   glEnable(GL_LIGHTING);
   glEnable(GL_CULL_FACE);
   glDepthFunc(GL_LEQUAL);
   glStencilMask(0x00);
   glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
   const GLuint allLightBits = (1u << lights.size()) - 1u;
   for (GLuint shadowed = 1; shadowed <= allLightBits; shadowed++)
   {
      for (size_t k = 0; k < lights.size(); k++)
         if (shadowed & (1u << k))
            glDisable(GL_LIGHT0 + lights[k].shadowLight->light->getLightNumber());
      glStencilFunc(GL_EQUAL, shadowed, allLightBits);
      for (const ReceiverPlane &plane : planes)
         for (size_t i = 0; i < instances.size(); i++)
            if (!plane.faces[i].empty())
               static_cast<const Mesh *>(instances[i].nodePtr)->renderFaces(cameraInverseMatrix * instances[i].nodeWorldMatrix, plane.faces[i]);
      for (size_t k = 0; k < lights.size(); k++)
         if (shadowed & (1u << k))
            glEnable(GL_LIGHT0 + lights[k].shadowLight->light->getLightNumber());
   }

   glDisable(GL_STENCIL_TEST);
   glStencilMask(0xFF);
   glDepthMask(GL_TRUE);
   glDepthFunc(GL_LESS);
}
