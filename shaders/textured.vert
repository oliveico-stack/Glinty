#version 120

varying vec2 vTexCoord;

void main()
{
    // TODO: Apply the MVP transform to the vertex position and output the
    // texture coordinate to the varying attribute.
    // Hint: The texture coordinates are stored in the built-in vec4 attribute
    // gl_MultiTexCoord0.
    vTexCoord = vec2(0.0);
    gl_Position = vec4(0.0);
}
