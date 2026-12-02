#include "builduv.h"

#include "mesh.h"
#include "vertex.h"
#include "edge.h"

#include <cstdio>

void BuildUV::set_vertex1(Vertex *vertex1)
{
    _vertex1 = vertex1;
}

void BuildUV::set_vertex2(Vertex *vertex2)
{
    _vertex2 = vertex2;
}

void BuildUV::build_uv_map()
{
    if (!_vertex1 || !_vertex2)
    {
        printf("[build_uv_map] Cannot build UV map, select two vertices.\n");
        return;
    }
    
    for (Vertex *v_i : _mesh->vertices)
        v_i->texcoord = glm::vec2(0.0f, 0.0f);
    _vertex1->texcoord = glm::vec2(0.0f, 0.0f);
    _vertex2->texcoord = glm::vec2(1.0f, 1.0f);

    // TODO: Implement Gauss-Seidel method to generate the UV map by updating
    // each vertex's texcoord according to its neighboring vertices.
    // Hint: Do not update the texture coordinates for _vertex1 or _vertex2. A
    // neighboring vertex can be iterated by the Vertex::edges member.
}

BuildUV::BuildUV(Mesh *mesh) :
    _mesh(mesh),
    _vertex1(nullptr), _vertex2(nullptr)
{

}

BuildUV::~BuildUV()
{

}
