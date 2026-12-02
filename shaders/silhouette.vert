#version 120

varying vec3 vColor;

void main()
{
    // DONE: Replace the below lines to output the per-vertex color and
    // the MVP-transformed vertex position.
    vColor = gl_Color.xyz;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
