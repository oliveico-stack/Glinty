#version 120

// L value for checkerboard function
uniform float L;

// DONE: Define needed varying attributes
varying vec3 position;
varying vec3 vNormal;

void main()
{
    // DONE: Output correct vertex position and write to
    // any varying attributes as needed.
    position = gl_Vertex.xyz;
    vNormal = gl_Normal;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
