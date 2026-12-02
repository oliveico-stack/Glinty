#include "builduv.h"

#include "mesh.h"
#include "vertex.h"
#include "edge.h"

#include <cstdio>
#include <iostream>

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
    
    if (doXComponent) {
        for (Vertex *v_i : _mesh->vertices)
            v_i->texcoord.x = 0.5; // changed to be initalized to be in the middle so it starts out a tiny bit closer to the goal and goes a bit faster
        _vertex1->texcoord.x = 0;
        _vertex2->texcoord.x = 1;
    }
    else {
        for (Vertex *v_i : _mesh->vertices)
            v_i->texcoord.y = 0.5; // changed to be initalized to be in the middle so it starts out a tiny bit closer to the goal and goes a bit faster
        _vertex1->texcoord.y = 0;
        _vertex2->texcoord.y = 1;
    }

    // DONE: Implement Gauss-Seidel method to generate the UV map by updating
    // each vertex's texcoord according to its neighboring vertices.
    // Hint: Do not update the texture coordinates for _vertex1 or _vertex2. A
    // neighboring vertex can be iterated by the Vertex::edges member.
    
    float total_wrongness = 0.0;
    do {
        total_wrongness = 0.0;
        for (Vertex *v_i : _mesh->vertices) {
            if (v_i == _vertex1) continue;
            if (v_i == _vertex2) continue;
        
            float average_uv = doXComponent ? v_i->texcoord.x : v_i->texcoord.y;
            for (Edge *e_i : v_i->edges) {
                if (e_i->vertices[0] != v_i) average_uv += doXComponent ? e_i->vertices[0]->texcoord.x : e_i->vertices[0]->texcoord.y;
                else average_uv += doXComponent ? e_i->vertices[1]->texcoord.x : e_i->vertices[1]->texcoord.y;
            }
            average_uv /= float(v_i->edges.size()) + 1.0f;
            
            total_wrongness += abs(average_uv - (doXComponent ? v_i->texcoord.x : v_i->texcoord.y));
            
            if (doXComponent) v_i->texcoord.x = average_uv;
            else v_i->texcoord.y = average_uv;
        }
    }
    while (total_wrongness > 0.01);
    
    doXComponent = !doXComponent;
    /*
    if (!_vertex1 || !_vertex2)
    {
        printf("[build_uv_map] Cannot build UV map, select two vertices.\n");
        return;
    }
    
    for (Vertex *v_i : _mesh->vertices)
        v_i->texcoord = glm::vec2(0.5f, 0.5f); // changed to be initalized to be in the middle so it starts out a tiny bit closer to the goal and goes a bit faster
    _vertex1->texcoord = glm::vec2(0.0f, 0.0f);
    _vertex2->texcoord = glm::vec2(1.0f, 1.0f);

    // DONE: Implement Gauss-Seidel method to generate the UV map by updating
    // each vertex's texcoord according to its neighboring vertices.
    // Hint: Do not update the texture coordinates for _vertex1 or _vertex2. A
    // neighboring vertex can be iterated by the Vertex::edges member.
    
    float total_wrongness = 0.0;
    do {
        total_wrongness = 0.0;
        for (Vertex *v_i : _mesh->vertices) {
            if (v_i == _vertex1) continue;
            if (v_i == _vertex2) continue;
        
            glm::vec2 average_uv = v_i->texcoord;
            for (Edge *e_i : v_i->edges) {
                if (e_i->vertices[0] != v_i) average_uv += e_i->vertices[0]->texcoord;
                else average_uv += e_i->vertices[1]->texcoord;
            }
            average_uv /= float(v_i->edges.size()) + 1.0f;
            
            total_wrongness += glm::length(average_uv - v_i->texcoord);
            
            v_i->texcoord = average_uv;
        }
    }
    while (total_wrongness > 0.01);
     */
}

BuildUV::BuildUV(Mesh *mesh) :
    _mesh(mesh),
    _vertex1(nullptr), _vertex2(nullptr)
{

}

BuildUV::~BuildUV()
{

}
