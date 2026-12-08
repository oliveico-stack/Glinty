#version 330

// L value for checkerboard function
uniform float L;

// DONE: Define needed varying attributes
varying vec3 position;
varying vec3 glNormal;
varying mat4 vMatrix;

uniform float ctrl_density; // changed this
const float ctrl_roughness = 0.5;

// you can change the parameters by clicking on the output:
// x-axis maps to glint density (left: less particles, right: more particles)
// y-axis maps to roughness (up: rougher, bottom: smoother)

// the microfacet roughness and pixel filter size also have an effect on the appearance:
const float microfacet_roughness = 0.01; // good values are roughly in [0.001, 0.1]
const float pixel_filter_size = 0.7; // good values are roughly in [0.5, 1.2]


const float pi = 3.14159265358979;

vec2 lambert(vec3 v) {
    return v.xy / sqrt(1. + v.z);
}

vec3 ndf_to_disk_ggx(vec3 v, float alpha) {
    vec3 hemi = vec3(v.xy / alpha, v.z);
    float denom = dot(hemi, hemi);
    vec2 v_disk = lambert(normalize(hemi))*.5 + .5;
    float jacobian_determinant = 1. / (alpha * alpha * denom * denom);
    return vec3(v_disk, jacobian_determinant);
}

mat2 inv_quadratic(mat2 M) {
	float D = determinant(M);
	float A = dot(M[0] / D, M[0] / D);
	float B = -dot(M[0] / D, M[1] / D);
	float C = dot(M[1] / D, M[1] / D);
	return mat2(C, B, B, A);
}

mat2 uv_ellipsoid(mat2 uv_J) {
	mat2 Q = inv_quadratic(transpose(uv_J));
	float tr = .5 * (Q[0][0] + Q[1][1]);
	float  D = sqrt(max(.0, tr * tr - determinant(Q)));
	float l1 = tr - D;
	float l2 = tr + D;
	vec2 v1 = vec2(l1 - Q[1][1], Q[0][1]);
	vec2 v2 = vec2(Q[1][0], l2 - Q[0][0]);
	vec2 n = 1.f/sqrt(vec2(l1, l2));
	return mat2(normalize(v1)*n.x, normalize(v2)*n.y);
}

float QueryLod(mat2 uv_J, float filter_size) {
    float s0 = length(uv_J[0]), s1 = length(uv_J[1]);
    return log2(max(s0, s1) * filter_size) + pow(2., filter_size);
}

uvec2 shuffle(uvec2 v) {
    v = v * 1664525u + 1013904223u;
	v.x += v.y * 1664525u;
	v.y += v.x * 1664525u;
	
	v = v ^ (v>>uvec2(16u));

	v.x += v.y * 1664525u;
	v.y += v.x * 1664525u;
	v = v ^ (v>>uvec2(16u));
    return v;
}

vec2 rand(uvec2 v) {
	return vec2(shuffle(v)) * pow(.5, 32.);
}

float normal(mat2 cov, vec2 x) {
    return exp(-.5 * dot(x, inverse(cov) * x)) / (sqrt(determinant(cov)) * 2. * pi);
}

vec2 Rand2D(vec2 x, vec2 y, float l, uint i) {
    uvec2 ux = floatBitsToUint(x), uy = floatBitsToUint(y);
    uint ul = floatBitsToUint(l);
    return rand((ux>>16u|ux<<16u) ^ uy ^ ul ^ (i*0x124u));
}

float Rand1D(vec2 x, vec2 y, float l, uint i) {
    return Rand2D(x, y, l, i).x;
}

// Bürmann series, see https://en.wikipedia.org/wiki/Error_function
float erf(float x) {
    float e = exp(-x*x);
    return sign(x) * 2. * sqrt( (1. - e) / pi ) * ( sqrt(pi) * .5 + 31./200. * e - 341./8000. * e * e );
}

float cdf(float x, float mu, float sigma) {
	return .5 + .5 * erf((x-mu)/(sigma*sqrt(2.)));
}

float integrate_interval(float x, float size, float mu, float stdev, float lower_limit, float upper_limit) {
	return cdf(min(x+size, upper_limit), mu, stdev) - cdf(max(x-size, lower_limit), mu, stdev);
}

float integrate_box(vec2 x, vec2 size, vec2 mu, mat2 sigma, vec2 lower_limit, vec2 upper_limit) {
	return
		integrate_interval(x.x, size.x, mu.x, sqrt(sigma[0][0]), lower_limit.x, upper_limit.x) *
		integrate_interval(x.y, size.y, mu.y, sqrt(sigma[1][1]), lower_limit.y, upper_limit.y);
}


float compensation(vec2 x_a, mat2 sigma_a, float res_a) {
    float containing = integrate_box(vec2(.5), vec2(.5), x_a, sigma_a, vec2(.0), vec2(1.));
    float explicitly_evaluated = integrate_box(round(x_a*res_a)/res_a, vec2(1./res_a), x_a, sigma_a, vec2(.0), vec2(1.));
    return containing - explicitly_evaluated;
}

float ndf(vec3 h, float alpha, float glint_alpha, vec2 uv, mat2 uv_J, float N, float filter_size) {
    
    float res = sqrt(N);
    vec2 x_s = uv;
    vec3 x_a_and_d = ndf_to_disk_ggx(h, alpha);
    vec2 x_a = x_a_and_d.xy;
    float d = x_a_and_d.z;
    
    float lambda = QueryLod(res * uv_J, filter_size);
    
    float D_filter = .0;
    
    for(float m = .0; m<2.; m += 1.) {
        float l = floor(lambda) + m;
        
        float w_lambda = 1. - abs(lambda - l);
        float res_s = res * pow(2., -l);
        float res_a = pow(2., l);
        
        mat2 uv_J2 = filter_size * uv_J;
        mat2 sigma_s = uv_J2 * transpose(uv_J2);
        
        mat2 sigma_a = d * pow(glint_alpha, 2.) * mat2(1., .0, .0, 1.);
        
        vec2 base_i_a = clamp(round(x_a * res_a), 1., res_a-1.);
        for(int j_a = 0; j_a < 4; ++j_a) {
            vec2 i_a = base_i_a + vec2(ivec2(j_a, j_a/2)%2)-.5;
            
            vec2 base_i_s = round(x_s * res_s);
            for(int j_s = 0; j_s < 4; ++j_s) {
                vec2 i_s = base_i_s + vec2(ivec2(j_s, j_s/2)%2)-.5;
                
                vec2 g_s = (i_s + Rand2D(i_s, i_a, l, 1u) - .5) / res_s;
                vec2 g_a = (i_a + Rand2D(i_s, i_a, l, 2u) - .5) / res_a;
                
                float r = Rand1D(i_s, i_a, l, 4u);
                float roulette = smoothstep(max(.0, r-.1), min(1.0, r+.1), w_lambda);
                
                D_filter += roulette * normal(sigma_a, x_a - g_a) * normal(sigma_s, x_s - g_s) / N;
            }
        }
       D_filter += w_lambda * compensation(x_a, sigma_a, res_a);
    }
    
    return D_filter * d / pi;
}

float G1_GGX(vec3 n, vec3 h, vec3 v, float alpha) {
	float ndotv = dot(n, v);
	if(ndotv<.0) { return .0; }
	float ndotv_sq = ndotv * ndotv;
	float tan_theta_sq = (1. - ndotv_sq) / ndotv_sq;
	float Gamma = -.5 + .5 * sqrt(1. + alpha * alpha * tan_theta_sq);
	return 1. / (1. + Gamma);
}

float G_GGX(vec3 n, vec3 h, vec3 light_in, vec3 light_out, float alpha) {
	return G1_GGX(n, h, light_in, alpha) * G1_GGX(n, h, light_out, alpha);
}

float brdf(float alpha, vec3 view, vec3 light, mat3 base, vec2 uv, mat2 uv_J) {
    
    vec3 h_world = normalize(view+light);
    vec3 h_local = vec3(dot(h_world, base[0]), dot(h_world, base[1]), dot(h_world, base[2]));//transpose(vMatrix) * h_world;
    float D = ndf(h_local, alpha, microfacet_roughness, uv, uv_J, 8e5 * pow(10., ctrl_density * 6. - 2.), pixel_filter_size);
    float F = mix(pow(1.0 - dot(h_world, light), 5.0), 1.0, .96);
    float G = G_GGX(base[2], h_world, light, view, alpha);
    
    return D * F * G / (4. * dot(base[2], view) * dot(base[2], light));
}

mat3 normalBase(vec3 pos, vec3 normal) {

    vec3 n = normal;

    vec3 dpdx = dFdx(pos);
    //vec3 dpdy = dFdy(pos);

    vec3 t1 = normalize(dpdx - n * dot(n, dpdx));
    vec3 t2 = normalize(cross(n, t1));

    return mat3(t1, t2, n);
}

void main() {
    vec3 light = normalize(vec3(1.0, 1.0, 1.0));
    
    vec3 pos = position;
    vec2 texcoord = position.xy;
    vec2 uv = texcoord;
    mat2 uv_J = mat2(dFdx(uv), dFdy(uv));
    uv_J = uv_ellipsoid(uv_J);
    float alpha = .2 + ctrl_roughness * .8;
    vec3 lcolor = vec3(.9, .6, .4) * 5.;
    float ndotl = dot(glNormal, light);

    mat3 base = normalBase(pos, glNormal);

    if(ndotl < .0) { ndotl = -ndotl; light = -light; lcolor = vec3(.1, .15, .2) * 3.;}        
    vec3 col = vec3(brdf(alpha, -(mat3(transpose(vMatrix)) * vec3(0.0, 0.0, -1.0)), light, base, uv, uv_J)) * ndotl * lcolor;

    gl_FragColor = vec4(col, 1.0);
}