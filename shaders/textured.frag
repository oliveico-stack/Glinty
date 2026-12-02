#version 120

uniform sampler2D uTexture;

varying vec2 vTexCoord;

void main()
{
    // DONE: Sample the texture uTexture using the texture coordinates.
    vec3 color = texture2D(uTexture, vTexCoord).xyz; // using texture2D() not texture() since that doesn't exist in glsl 1.2

    gl_FragColor = vec4(color.xyz, 1.0);
}
