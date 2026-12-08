#version 120

// L value for checkerboard function
uniform float L;

// DONE: Define needed varying attributes
varying vec3 position;
varying vec3 vNormal;
varying vec3 glNormal;
varying mat4 vMatrix;

void main()
{
    // DONE: Output correct vertex position and write to
    // any varying attributes as needed.
    position = (gl_Vertex).xyz;
    vNormal = (gl_ModelViewProjectionMatrix * vec4(gl_Normal, -1.0)).xyz;
    glNormal = gl_Normal;
    vMatrix = gl_ModelViewMatrix;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
