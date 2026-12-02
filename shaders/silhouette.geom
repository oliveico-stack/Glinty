#version 150

layout (triangles_adjacency) in;
layout (line_strip, max_vertices = 6) out;

void main()
{
    // TODO: Implement geometry-shader based silhouette rendering.
    // Hint: Emit a primitive if the edge is a silhouette edge. Input
    // positions are given in clip space, before perspective divide.
}
