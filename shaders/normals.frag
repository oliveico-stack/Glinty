#version 120

varying vec3 vNormal;

void main()
{
    // DONE: Write the correct color for the normal map rendering.
    gl_FragColor = vec4(abs(vNormal), 1.0);
}
