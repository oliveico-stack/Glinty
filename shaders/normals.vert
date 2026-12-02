#version 120

varying vec3 vNormal;

void main()
{
    // DONE: Output the object-space normal to vNormal and write the
    // MVP-transformed position to gl_Position
    vNormal = gl_Normal;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
