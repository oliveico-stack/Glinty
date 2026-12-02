#version 120

varying vec2 vTexCoord;

void main()
{
    // DONE: Apply the MVP transform to the vertex position and output the
    // texture coordinate to the varying attribute.
    // Hint: The texture coordinates are stored in the built-in vec4 attribute
    // gl_MultiTexCoord0.
    vTexCoord = gl_MultiTexCoord0.xy;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
