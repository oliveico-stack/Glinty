#version 120

// L value for checkerboard function
uniform float L;

// DONE: Define needed varying attributes
varying vec3 position;

void main()
{
    vec3 workingPos = position;
    workingPos *= L;
    workingPos = mod(workingPos, vec3(2.0f));
    if (workingPos.x < 0) workingPos.x += 2; // do this instead of abs() to ensure there isn't a square too wide over the 0 planes
    if (workingPos.y < 0) workingPos.y += 2;
    if (workingPos.z < 0) workingPos.z += 2;
    
    gl_FragColor = vec4(workingPos.x > 1, workingPos.y > 1, workingPos.z > 1, 1.0);
}
