#version 120

#extension GL_EXT_geometry_shader4 : enable

varying vec3 vColor;

vec3 normal(vec4 v0, vec4 v1, vec4 v2) {
    vec3 u = (v1.xyz / v1.w) - (v0.xyz / v0.w);
    vec3 v = (v2.xyz / v2.w) - (v0.xyz / v0.w);

    vec3 uxv = cross(u, v);

    return uxv; // don't need to waste a sqrt on normalize we just need the sign
}

bool compareNormals(vec3 n0, vec3 n1) {
    return (sign(n0.z) < sign(n1.z));
}

void main()
{
    
    // DONE: Implement geometry-shader based silhouette rendering.
    // Hint: Emit a primitive if the edge is a silhouette edge. Input
    // positions are given in clip space, before perspective divide.
    for(int i = 0; i < gl_VerticesIn; i += 6) {
        vec3 t0Norm = normal(gl_PositionIn[i+0],gl_PositionIn[i+2],gl_PositionIn[i+4]);
        vec3 t1Norm = normal(gl_PositionIn[i+0],gl_PositionIn[i+3],gl_PositionIn[i+2]);
        vec3 t2Norm = normal(gl_PositionIn[i+2],gl_PositionIn[i+5],gl_PositionIn[i+4]);
        vec3 t3Norm = normal(gl_PositionIn[i+4],gl_PositionIn[i+1],gl_PositionIn[i+0]);
        vColor = vColor;
        
        
        if (t0Norm.z <= 0) {
            
            if(t1Norm.z > 0) {
              gl_Position = gl_PositionIn[i];
              EmitVertex();
              gl_Position = gl_PositionIn[i + 2];
              EmitVertex();
            }
            
            if(t2Norm.z > 0) {
              gl_Position = gl_PositionIn[i + 2];
              EmitVertex();
              gl_Position = gl_PositionIn[i + 4];
              EmitVertex();
            }
            
            if(t3Norm.z > 0) {
              gl_Position = gl_PositionIn[i + 4];
              EmitVertex();
              gl_Position = gl_PositionIn[i];
              EmitVertex();
            }
        }
    }
    
    EndPrimitive();
    
}
