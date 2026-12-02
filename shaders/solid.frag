#version 120

varying vec3 vFragPos;
varying vec3 vNormal;

void main()
{
    vec3 N = normalize(vNormal);
    vec3 V = normalize(-vFragPos);

    // TODO: Implement solid (Blinn-Phong) rendering.
    // Hint: You can ignore directional + spotlights if you want. Be sure to multiply
    // by the material colors. See the lecture slides for a list of lighting/material
    // uniforms.
    vec3 color = vec3(0.0);

    // Loop over all lights
    for (int i = 0; i < gl_MaxLights; ++i)
    {
        vec3 L;
        float attenuation = 1.0;

        if (gl_LightSource[i].position.w == 0.0)
        {
            // Directional light, ignore
            continue;
        }
        else
        {
            // TODO: Positional light, compute L and attenuation.

            if (gl_LightSource[i].spotCutoff <= 90.0)
            {
                // Spotlight, ignore
                continue;
            }
        }

        // TODO: Compute contribution for point light source and add it to
        // the color accumulator.
    }

    gl_FragColor = vec4(color, 1.0);
}
