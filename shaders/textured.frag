#version 120

uniform sampler2D uTexture;

varying vec2 vTexCoord;

void main()
{
    // TODO: Sample the texture uTexture using the texture coordinates.
    vec3 color = vec3(0.0);

    gl_FragColor = vec4(color, 1.0);
}
