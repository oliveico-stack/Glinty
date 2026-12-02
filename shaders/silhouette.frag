#version 120

varying vec3 vColor;

void main()
{
    // DONE: Output the correct color.
    gl_FragColor = vec4(vColor.xyz, 1.0);
}
