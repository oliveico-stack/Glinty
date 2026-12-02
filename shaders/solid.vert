#version 120

varying vec3 vFragPos;
varying vec3 vNormal;

void main()
{
    // TODO: Write the view-space position, view-space normal, and MVP transformed
    // vertex positions.
    vFragPos = vec3(0.0);
    vNormal = vec3(0.0);
    gl_Position = vec4(0.0);
}
