#pragma once

#include <glm/glm.hpp>

class Vertex;
class Mesh;

class BuildUV
{
public:
    void set_vertex1(Vertex *vertex1);
    void set_vertex2(Vertex *vertex2);

    inline Vertex *vertex1() const { return _vertex1; }
    inline Vertex *vertex2() const { return _vertex2; }

    void build_uv_map();

    BuildUV(Mesh *mesh);
    ~BuildUV();
private:
    Mesh *_mesh;
    Vertex *_vertex1, *_vertex2;
    
    bool doXComponent = true;
};

