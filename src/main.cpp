#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "mesh.h"
#include "vertex.h"
#include "edge.h"
#include "triangle.h"
#include "camera.h"
#include "shader.h"
#include "builduv.h"

#include <learnply2_resources.h>
#include "stb_image.h"

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cstdio>
#include <stdexcept>
#include <vector>
#include <cassert>
#include <iostream>

#include <algorithm>
// Change this to the name of a resource of a texture you want to use
#define TEXTURE_NAME "res/bricks.png"

using namespace std;

enum DisplayMode
{
	DISPLAY_WIREFRAME,
	DISPLAY_SILHOUETTE,
	DISPLAY_VERTEX_LIT,
	DISPLAY_NORMAL_MAP,
	DISPLAY_TRIANGLE_ID,
	DISPLAY_BARYCENTRIC,
	DISPLAY_CHECKERBOARD,
	DISPLAY_TEXTURED
};

enum BuildUVMapMode
{
	BUILD_UV_NONE,
	BUILD_UV_SELECT_FIRST,
	BUILD_UV_SELECT_SECOND
};

static GLFWwindow *window;
static bool use_GL21 = false;
static bool needs_repaint = false;

static Mesh *mesh = nullptr;
static Camera camera;

static glm::vec2 mouse_pos;

static DisplayMode display_mode = DISPLAY_WIREFRAME;

static BuildUVMapMode build_uv_mode = BUILD_UV_NONE;
static BuildUV *build_uv = nullptr;
static GLuint texture;

static float L = 1.0f;
static bool use_shaders = false;

static ShaderProgram *basic_shader = nullptr;
static ShaderProgram *checkerboard_shader = nullptr;
static ShaderProgram *silhouette_shader = nullptr;
static ShaderProgram *solid_shader = nullptr;
static ShaderProgram *normal_shader = nullptr;
static ShaderProgram *textured_shader = nullptr;

static Vertex *hovered_vertex = nullptr;

static double last_frame_time;
static double repaint_timeout;

static float glint_density = 0.5f;

struct TrackballDragPlaneInfo
{
	bool enabled;
	glm::vec3 target;
	glm::vec3 right, up;
	glm::vec2 mouse_down_pos;
};

static TrackballDragPlaneInfo drag_plane_info = {
	false,
	glm::vec3(0.0f),
	glm::vec3(0.0f), glm::vec3(0.0f),
	glm::vec2(0.0f)
};

static void display_help();

static void create_window_and_context();
static void load_shaders();
static void load_texture();

static void display();
static void repaint();
static void setup_lighting();

static void on_resize(GLFWwindow *window, int width, int height);
static void on_key(GLFWwindow *window, int key, int scancode, int action, int mods);
static void on_mouse_button(GLFWwindow *window, int button, int action, int mods);
static void on_mouse_motion(GLFWwindow *window, double xpos, double ypos);
static void on_scroll(GLFWwindow *window, double xoffset, double yoffset);

static glm::vec3 hsv2rgb(float H, float S, float V);

int main(int argc, char *argv[])
{
	const char *path_to_load = nullptr;
	for (int i = 1; i < argc; ++i)
	{
		char *arg = argv[i];
		if (!strcmp(arg, "--help") || !strcmp(arg, "-h"))
		{
			display_help();
			return 0;
		}
		else if (i == argc - 1)
			path_to_load = arg;
		else
		{
			printf("Unknown switch `%s'\n", arg);
			return 1;
		}
	}

	if (!path_to_load)
	{
		display_help();
		return 1;
	}

	if (!glfwInit())
	{
		printf("glfwInit failed\n");
		return 1;
	}

	create_window_and_context();
	load_shaders();
	load_texture();

	glfwSetWindowSizeCallback(window, on_resize);
	glfwSetKeyCallback(window, on_key);
	glfwSetMouseButtonCallback(window, on_mouse_button);
	glfwSetCursorPosCallback(window, on_mouse_motion);
	glfwSetScrollCallback(window, on_scroll);

	mesh = new Mesh(path_to_load);

	build_uv = new BuildUV(mesh);

	camera.reset();

	int width, height;
	glfwGetFramebufferSize(window, &width, &height);
	camera.set_size(width, height);

	glfwShowWindow(window);

	GLFWmonitor *monitor = glfwGetWindowMonitor(window);
	if (!monitor)
		monitor = glfwGetPrimaryMonitor();

	if (monitor)
	{
		const GLFWvidmode *mode = glfwGetVideoMode(monitor);
		repaint_timeout = 1.0 / mode->refreshRate;
	}
	else
		repaint_timeout = 1.0 / 60.0;

	display_mode = DISPLAY_CHECKERBOARD;
	use_shaders = true;
	printf("use_shaders=%d\n", (int)use_shaders);

	display();
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		if (needs_repaint)
			display();
	}

	delete mesh;
	glfwTerminate();
	return 0;
}

static void display_help()
{
	printf("Usage: learnply2 [options...] <path>\n");
	printf("Where options include:\n");
	printf("  --help -h     Display this message and exit\n");
	printf("and path is a path to a PLY file to display.\n");
}

static void create_window_and_context()
{
	glfwWindowHint(GLFW_DEPTH_BITS, 24);
	glfwWindowHint(GLFW_STENCIL_BITS, 8);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

	printf("Creating window with OpenGL 3.2 compatability context...");
	window = glfwCreateWindow(640, 480, "learnply2", nullptr, nullptr);
	if (!window)
	{
		printf(" Failed.\nTrying 2.1 context...");
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);
		window = glfwCreateWindow(640, 480, "learnply2", nullptr, nullptr);
		if (!window)
		{
			const char *desc;
			glfwGetError(&desc);
			printf(" Failed (%s).\n", desc);
			exit(1);
		}
		printf(" OK.\n");

		glfwMakeContextCurrent(window);
		gladLoadGL((GLADloadfunc)glfwGetProcAddress);

		printf("Checking for GL_EXT_geometry_shader4...");

		const char *ext = (const char *)glGetString(GL_EXTENSIONS);	
		bool has_gs = ext && strstr(ext, "GL_EXT_geometry_shader4");
		if (!has_gs)
		{
			printf(" Failed.\n");
			exit(1);
		}

		printf(" OK.\n");

		use_GL21 = true;
	}
	else
	{
		printf(" OK.\n");

		glfwMakeContextCurrent(window);
		gladLoadGL((GLADloadfunc)glfwGetProcAddress);

		use_GL21 = false;
	}

	glfwSwapInterval(0);

	printf("OpenGL Vendor: %s\n", glGetString(GL_VENDOR));
	printf("OpenGL Renderer: %s\n", glGetString(GL_RENDERER));
	printf("OpenGL Version: %s\n", glGetString(GL_VERSION));
	printf("GLSL Version: %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION));
}

static void load_shaders()
{
	basic_shader = new ShaderProgram();
	basic_shader->compile_and_attach(GL_VERTEX_SHADER, "shaders/basic.vert");
	basic_shader->compile_and_attach(GL_FRAGMENT_SHADER, "shaders/basic.frag");
	basic_shader->link();

	checkerboard_shader = new ShaderProgram();
	checkerboard_shader->compile_and_attach(GL_VERTEX_SHADER, "shaders/checkerboard.vert");
	checkerboard_shader->compile_and_attach(GL_FRAGMENT_SHADER, "shaders/checkerboard.frag");
	checkerboard_shader->link();

	silhouette_shader = new ShaderProgram();
	silhouette_shader->compile_and_attach(GL_VERTEX_SHADER, "shaders/silhouette.vert");
	if (use_GL21)  // Use v1.2 shader if we are using a 2.1 context
		silhouette_shader->compile_and_attach(GL_GEOMETRY_SHADER, "shaders/silhouette_120.geom");
	else
		silhouette_shader->compile_and_attach(GL_GEOMETRY_SHADER, "shaders/silhouette.geom");
	silhouette_shader->compile_and_attach(GL_FRAGMENT_SHADER, "shaders/silhouette.frag");	
	
	if (use_GL21)
	{
		// Required for OpenGL 2.1, we set the input/output specifications from CPU code
		glProgramParameteriEXT(silhouette_shader->id(), GL_GEOMETRY_INPUT_TYPE_EXT, GL_TRIANGLES_ADJACENCY);
		glProgramParameteriEXT(silhouette_shader->id(), GL_GEOMETRY_OUTPUT_TYPE_EXT, GL_LINE_STRIP);
		glProgramParameteriEXT(silhouette_shader->id(), GL_GEOMETRY_VERTICES_OUT_EXT, 6);
	}

	silhouette_shader->link();

	solid_shader = new ShaderProgram();
	solid_shader->compile_and_attach(GL_VERTEX_SHADER, "shaders/solid.vert");
	solid_shader->compile_and_attach(GL_FRAGMENT_SHADER, "shaders/solid.frag");
	solid_shader->link();

	normal_shader = new ShaderProgram();
	normal_shader->compile_and_attach(GL_VERTEX_SHADER, "shaders/normals.vert");
	normal_shader->compile_and_attach(GL_FRAGMENT_SHADER, "shaders/normals.frag");
	normal_shader->link();

	textured_shader = new ShaderProgram();
	textured_shader->compile_and_attach(GL_VERTEX_SHADER, "shaders/textured.vert");
	textured_shader->compile_and_attach(GL_FRAGMENT_SHADER, "shaders/textured.frag");
	textured_shader->link();

}

static void load_texture()
{
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	
	uint32_t size;
	const uint8_t *file_data = learnply2_find_resource(TEXTURE_NAME, &size);
	if (!file_data)
	{
		printf("Could not find texture resource " TEXTURE_NAME "\n");
		exit(1);
	}

	stbi_set_flip_vertically_on_load(true);

	int width, height;
	stbi_uc *pixels = stbi_load_from_memory(file_data, size, &width, &height, nullptr, 4);
	if (!pixels)
	{
		printf("Could not load texture resource " TEXTURE_NAME "\n");
		exit(1);
	}

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

	stbi_image_free(pixels);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glBindTexture(GL_TEXTURE_2D, 0);
}

static void render_barycentric()
{
	const float colors[3][3] = { {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, { 0.0f, 0.0f, 1.0f } };

	glBegin(GL_TRIANGLES);
	for (Triangle *t : mesh->triangles)
	{
		for (size_t i = 0; i < 3; ++i)
		{
			glColor3fv(colors[i]);
			glVertex3fv(glm::value_ptr(t->vertices[i]->position));
		}
	}
	glEnd();
}

static void display()
{
	last_frame_time = glfwGetTime();
	needs_repaint = false;
	glViewport(0, 0, camera.width(), camera.height());

	glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);

	glEnable(GL_CULL_FACE);
	//glFrontFace(GL_FRONT);

	glPolygonMode(GL_BACK, GL_FILL);
	
	glShadeModel(GL_SMOOTH);
	glDisable(GL_LIGHTING);

	setup_lighting();

	const glm::mat4 &projection = camera.projection();
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(glm::value_ptr(projection));

	const glm::mat4 &view = camera.view();
	glm::mat4 modelview = view * mesh->model;
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(glm::value_ptr(modelview));

	switch (display_mode)
	{
	default:
		break;
	case DISPLAY_WIREFRAME: {
		glLineWidth(1.0f);

		if (use_shaders)
			basic_shader->use();

		glColor3f(0.0f, 0.0f, 0.0f);

		glBegin(GL_LINES);
		for (size_t i = 0; i < mesh->edges.size(); ++i)
		{
			Edge *e = mesh->edges[i];
			glVertex3fv(glm::value_ptr(e->vertices[0]->position));
			glVertex3fv(glm::value_ptr(e->vertices[1]->position));
		}
		glEnd();

		if (use_shaders)
			basic_shader->done();

		break;
	}
	case DISPLAY_SILHOUETTE: {
		if (use_shaders)
			basic_shader->use();

		glColor3f(1.0f, 1.0f, 1.0f);

		// Solid white rendering
		glBegin(GL_TRIANGLES);
		for (Triangle *t : mesh->triangles)
		{
			glVertex3fv(glm::value_ptr(t->vertices[0]->position));
			glVertex3fv(glm::value_ptr(t->vertices[1]->position));
			glVertex3fv(glm::value_ptr(t->vertices[2]->position));
		}
		glEnd();

		if (use_shaders)
			basic_shader->done();

		glLineWidth(2.0f);

		glColor3f(0.0f, 0.0f, 0.0f);

		if (use_shaders)
		{
			silhouette_shader->use();

			// t: A triangle
			// v_idx: Index of a vertex inside t.
			// Returns: a vertex in the triangle sharing the edge opposite t->vertices[v_idx]
			const auto opposite_vertex = [](Triangle *t, int v_idx) {
				Edge *e = t->edges[v_idx];  // edges[vidx] is the edge opposite the vertex
				Triangle *u = e->triangles[0] == t ? e->triangles[1] : e->triangles[0];
				for (int i = 0; i < u->vertices.size(); ++i)
				{
					if (u->vertices[i] != e->vertices[0] && u->vertices[i] != e->vertices[1])
						return u->vertices[i];
				}
				abort();  // unreachable
			};

			// DONE: Implement shader-based silhouette rendering by rendering
			// triangle adjacency primitives (GL_TRIANGLES_ADJACENCY).
			// Hint: Use the function opposite_vertex to help with gathering adjacency
			// data. Each primitive uses 6 vertices. The lecture slides give a layout
			// for them.
            glBegin(GL_TRIANGLES_ADJACENCY);
            for (Triangle *t : mesh->triangles)
            {
                glVertex3fv(glm::value_ptr(t->vertices[0]->position));
                glVertex3fv(glm::value_ptr(opposite_vertex(t, 2)->position));
                glVertex3fv(glm::value_ptr(t->vertices[1]->position));
                glVertex3fv(glm::value_ptr(opposite_vertex(t, 0)->position));
                glVertex3fv(glm::value_ptr(t->vertices[2]->position));
                glVertex3fv(glm::value_ptr(opposite_vertex(t, 1)->position));
            }
            glEnd();
            

            silhouette_shader->done();
		}
		else
		{
			glm::mat4 MVP = camera.projection() * modelview;
			glm::mat3 normal_matrix = glm::inverse(glm::transpose(glm::mat3(modelview)));

			glBegin(GL_LINES);
			for (Edge *e : mesh->edges)
			{
				Triangle *t1 = e->triangles[0];
				Triangle *t2 = e->triangles[1];

				glm::vec3 n1, n2;
				if (camera.type() == Camera::PERSPECTIVE)
				{
					// Transform to NDC to correctly account for perspective (slower)

					const auto compute_normal = [&MVP](Triangle *t) {
						auto vs = t->transform_vertices(MVP);
						return glm::normalize(glm::cross(vs[1] - vs[0], vs[2] - vs[0]));
					};

					n1 = compute_normal(t1);
					n2 = compute_normal(t2);
				}
				else
				{
					// No need to perform perspective division - okay to do in view space

					n1 = glm::normalize(normal_matrix * t1->normal);
					n2 = glm::normalize(normal_matrix * t2->normal);
				}

				if (glm::sign(n1.z) != glm::sign(n2.z))
				{
					glVertex3fv(glm::value_ptr(e->vertices[0]->position));
					glVertex3fv(glm::value_ptr(e->vertices[1]->position));
				}
			}
			glEnd();
		}

		break;
	}
	case DISPLAY_VERTEX_LIT: {
		glEnable(GL_LIGHTING);

		if (use_shaders)
			solid_shader->use();

		glBegin(GL_TRIANGLES);
		for (Triangle *t : mesh->triangles)
		{
			for (Vertex *v : t->vertices)
			{
				glNormal3fv(glm::value_ptr(v->normal));
				glVertex3fv(glm::value_ptr(v->position));
			}
		}
		glEnd();

		if (use_shaders)
			solid_shader->done();
		break;
	}
	case DISPLAY_NORMAL_MAP: {
		glDisable(GL_LIGHTING);

		if (use_shaders)
		{
			normal_shader->use();

			glBegin(GL_TRIANGLES);
			for (Triangle *t : mesh->triangles)
			{
				for (Vertex *v : t->vertices)
				{
					glNormal3fv(glm::value_ptr(v->normal));
					glVertex3fv(glm::value_ptr(v->position));
				}
			}
			glEnd();

			normal_shader->done();
		}
		else
		{
			glBegin(GL_TRIANGLES);
			for (Triangle *t : mesh->triangles)
			{
				for (Vertex *v : t->vertices)
				{
					glm::vec3 color = glm::abs(v->normal);
					glColor3fv(glm::value_ptr(color));
					glVertex3fv(glm::value_ptr(v->position));
				}
			}
			glEnd();
		}
		break;
	}
	case DISPLAY_TRIANGLE_ID: {
		glDisable(GL_LIGHTING);

		if (use_shaders)
			basic_shader->use();

		glBegin(GL_TRIANGLES);
		for (Triangle *t : mesh->triangles)
		{
			glm::vec3 color = hsv2rgb(static_cast<float>(t->index % 360), 1.0f, 1.0f);
			glColor3fv(glm::value_ptr(color));
			for (Vertex *v : t->vertices)
				glVertex3fv(glm::value_ptr(v->position));
		}
		glEnd();

		
		if (use_shaders)
			basic_shader->done();

		break;
	}
	case DISPLAY_BARYCENTRIC: {
		glDisable(GL_LIGHTING);

		if (use_shaders)
			basic_shader->use();

		render_barycentric();

		if (use_shaders)
			basic_shader->done();
		break;
	}
	case DISPLAY_CHECKERBOARD: {
		glDisable(GL_LIGHTING);

		if (use_shaders)
		{
			checkerboard_shader->use();

			// DONE: Implement shader-based checkerboard rendering, using the provided
			// shaders.
			// Hint: Be sure to set the uniform L value on the shader.
            GLint idx = glGetUniformLocation(checkerboard_shader->id(), "L");
			glUniform1f(idx, 1.0f / L);
			glUniform1f(glGetUniformLocation(checkerboard_shader->id(), "ctrl_density"), glint_density);   // added this line
            
            glBegin(GL_TRIANGLES);
            for (Triangle *t : mesh->triangles)
            {
                for (Vertex *v : t->vertices) {
					glNormal3fv(glm::value_ptr(v->normal));
                    glVertex3fv(glm::value_ptr(v->position));
				}
            }
            glEnd();

			checkerboard_shader->done();
		}
		else
		{
			// returns 1 if n is even, 0 if n is odd, per component
			const auto f = [](const glm::vec3 &v) {
				return 1.0f - glm::mod(v, glm::vec3(2.0f));
			};

			int width, height;
			glfwGetFramebufferSize(window, &width, &height);

			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glPixelStorei(GL_PACK_ALIGNMENT, 1);
			glReadBuffer(GL_BACK);
			glDrawBuffer(GL_BACK);

			// 4-component RGBA8 pixel
			struct color4
			{
				uint8_t r, g, b, a;
			};
			color4 *ids = new color4[width*height];
			color4 *barycentric_coords = new color4[width*height];
			color4 *out_buffer = new color4[width*height];

			glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

			// DONE: Render triangle IDs to the screen, then read them to the
			// CPU buffer ids.
			// Hint: You will need to decode the IDs later, choose a good
			// formula to use, one is laid out in the lecture slides. Use glReadPixels
			// to read from the screen
            glBegin(GL_TRIANGLES);
            
            for (size_t i = 0; i < mesh->triangles.size(); ++i)
            {
                Triangle *t = mesh->triangles[i];
                auto useIndex = t->index;
                glColor3f(float(useIndex % 256) / 255.0f,
                          float(useIndex / 256) / 255.0f,
                          255);
                glVertex3fv(glm::value_ptr(t->vertices[0]->position));
                glVertex3fv(glm::value_ptr(t->vertices[1]->position));
                glVertex3fv(glm::value_ptr(t->vertices[2]->position));
            }
            glEnd();
            glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, ids);
            
			
			// Render barycentric coordinates, done for you.
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			render_barycentric();

			// DONE: Read the results of the barycentric coordinate render into
			// the CPU buffer barycentric_coords.
			// Hint: Only one call to glReadPixels.
            glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, barycentric_coords);

			// Iterate over all pixels.
			for (size_t y = 0; y < height; ++y)
			{
				for (size_t x = 0; x < width; ++x)
                {
                    // Offset of the pixel (x,y) in each buffer.
                    
                    // DONE: Read the triangle ID buffer to fetch the triangle at the
                    // the pixel (x,y), if present.
                    // Hint: If no triangle is present, output (255,255,255,255) and exit
                    // the loop iteration early. This test depends on your triangle ID
                    // encoding.
                    size_t offset = y*width + x;
                    color4 index = ids[offset];
                    if (index.a == 0) {
                        out_buffer[offset] = {255, 255, 255, 255};
                        continue;
                    }
                    int numericalIndex = index.r + (index.g * 256);
                    Triangle* tri = mesh->triangles[numericalIndex];
                    
                    // DONE: Read the barycentric coordinates and use them to compute the
                    // position of the pixel.
                    color4 bary_coords = barycentric_coords[offset];
                    glm::vec3 pos(0, 0, 0);
                    //pos = tri->vertices[0]->position;
                    pos += tri->vertices[0]->position * (float(bary_coords.r)) / 256.0f;
                    pos += tri->vertices[1]->position * (float(bary_coords.g)) / 256.0f;
                    pos += tri->vertices[2]->position * (float(bary_coords.b)) / 256.0f;
                    
                    glm::vec3 workingPos = pos;
                    
                    workingPos /= L;
                    workingPos.x = fmod(workingPos.x, 2.0f);
                    workingPos.y = fmod(workingPos.y, 2.0f);
                    workingPos.z = fmod(workingPos.z, 2.0f);
                    if (workingPos.x < 0) workingPos.x += 2; // do this instead of abs() to ensure there isn't a square too wide over the 0 planes
                    if (workingPos.y < 0) workingPos.y += 2;
                    if (workingPos.z < 0) workingPos.z += 2;
                    
                    glm::vec3 useColor(
                                       workingPos.x > 1,
                                       workingPos.y > 1,
                                       workingPos.z > 1
                              );
                    
                    
                    // DONE: Store the final color in the output buffer out_buffer by applying
                    // the checkerboard function to the pixel position.
                    // Hint: Make sure to convert back to 8-bit RGBA, the alpha should always
                    // be 255.
                    out_buffer[offset] = {
                        uint8_t(useColor.x * 255.0f),
                        uint8_t(useColor.y * 255.0f),
                        uint8_t(useColor.z * 255.0f),
                        uint8_t(255)
                    };
                }
			}
			
			// DONE: Write the output buffer to the screen.
			// Hint: Use glWindowPos2i to set the draw location along with glDrawPixels
            glWindowPos2i(0, 0);
            glDrawPixels(width, height, GL_RGBA, GL_UNSIGNED_BYTE, out_buffer);

			delete[] ids;
			delete[] barycentric_coords;
			delete[] out_buffer;
		}

		break;
	}
	case DISPLAY_TEXTURED: {
		if (!use_shaders)
			break;  // Only support shader-based textured rendering.
        
		textured_shader->use();

		glDisable(GL_LIGHTING);

		// DONE: Render the mesh with the texture stored in texture.
		// Hint: Properly set the uniform in the shader by loading the texture in
		// the texture unit. The OpenGL call glTexCoord2fv sets the texture
		// coordinate for a vertex.
        glActiveTexture(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
        
        glBegin(GL_TRIANGLES);
        for (Triangle *t : mesh->triangles)
        {
            for (Vertex *v : t->vertices)
            {
                glTexCoord2fv(glm::value_ptr(v->texcoord));
                glVertex3fv(glm::value_ptr(v->position));
            }
        }
        glEnd();

		textured_shader->done();

		break;
	}
	}

	if (hovered_vertex)
	{
		glDisable(GL_LIGHTING);

		glDisable(GL_DEPTH_TEST);
		glColor3f(1.0f, 0.0f, 0.0f);
		glPointSize(8.0f);
		glBegin(GL_POINTS);
		glVertex3fv(glm::value_ptr(hovered_vertex->position));
		glEnd();
	}

	if (build_uv->vertex1())
	{
		glDisable(GL_LIGHTING);

		glEnable(GL_DEPTH_TEST);
		glColor3f(0.0f, 1.0f, 0.0f);
		glPointSize(8.0f);
		glBegin(GL_POINTS);
		glVertex3fv(glm::value_ptr(build_uv->vertex1()->position));
		glEnd();
	}

	if (build_uv->vertex2())
	{
		glDisable(GL_LIGHTING);

		glEnable(GL_DEPTH_TEST);
		glColor3f(0.0f, 0.0f, 1.0f);
		glPointSize(8.0f);
		glBegin(GL_POINTS);
		glVertex3fv(glm::value_ptr(build_uv->vertex2()->position));
		glEnd();
	}

	glfwSwapBuffers(window);
}

static void repaint()
{
	needs_repaint = true;

	// display immediately if been too long
	double time = glfwGetTime();
	double dt = time = last_frame_time;
	if (dt >= repaint_timeout)
		display();
}

static void setup_lighting()
{
	GLfloat light_ambient0[] = { 0.3f, 0.3f, 0.3f, 1.0f };
	GLfloat light_diffuse0[] = { 0.7f, 0.7f, 0.7f, 1.0f };
	GLfloat light_specular0[] = { 0.0f, 0.0f, 0.0f, 1.0f };
	GLfloat light_ambient1[] = { 0.0f, 0.0f, 0.0f, 1.0f };
	GLfloat light_diffuse1[] = { 0.5f, 0.5f, 0.5f, 1.0f };
	GLfloat light_specular1[] = { 0.0f, 0.0f, 0.0f, 1.0f };
	GLfloat light_ambient2[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	GLfloat light_diffuse2[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	GLfloat light_specular2[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	GLfloat light_position[] = { 0.0f, 0.0f, 0.0f, 1.0f };

	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHT1);

	glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient0);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse0);
	glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular0);
	glLightfv(GL_LIGHT1, GL_AMBIENT, light_ambient1);
	glLightfv(GL_LIGHT1, GL_DIFFUSE, light_diffuse1);
	glLightfv(GL_LIGHT1, GL_SPECULAR, light_specular1);

	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(glm::value_ptr(camera.view()));

	light_position[0] = 5.5f;
	light_position[1] = 0.0f;
	light_position[2] = 0.0f;
	glLightfv(GL_LIGHT0, GL_POSITION, light_position);
	light_position[0] = -0.1f;
	light_position[1] = 0.0f;
	light_position[2] = 0.0f;
	glLightfv(GL_LIGHT2, GL_POSITION, light_position);

	const GLfloat mat_diffuse[4] = {1.0f, 1.0f, 0.0f, 1.0f};
	glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
}

static void on_resize(GLFWwindow *window, int width, int height)
{
	int w, h;
	glfwGetFramebufferSize(window, &w, &h);
	
	camera.set_size(w, h);
	repaint();
}

static void on_key(GLFWwindow *window, int key, int scancode, int action, int mods)
{
	switch (key)
	{
	default:
		break;
	case GLFW_KEY_ESCAPE:
		if (action == GLFW_PRESS)
			glfwSetWindowShouldClose(window, 1);
		break;
	case GLFW_KEY_R:
		if (action == GLFW_PRESS)
		{
			camera.reset();
			repaint();
		}
		break;
	case GLFW_KEY_P:
		if (action == GLFW_PRESS)
		{
			camera.set_type(camera.type() == Camera::ORTHOGRAPHIC ? Camera::PERSPECTIVE : Camera::ORTHOGRAPHIC);
			repaint();
		}
		break;
	case GLFW_KEY_K:
		if (action == GLFW_PRESS)
		{
			L /= 2.0f;
			printf("L=%.4f\n", L);
			repaint();
		}
		break;
	case GLFW_KEY_L:
		if (action == GLFW_PRESS)
		{
			L *= 2.0f;
			printf("L=%.4f\n", L);
			repaint();
		}
		break;
	case GLFW_KEY_S:
		if (action == GLFW_PRESS)
		{
			use_shaders = !use_shaders;
			printf("use_shaders=%d\n", (int)use_shaders);
			repaint();
		}
		break;
	case GLFW_KEY_T:
		if (action == GLFW_PRESS)
		{
			if (build_uv_mode == BUILD_UV_NONE)
			{
				printf("Entered UV map build mode\n");
				build_uv_mode = BUILD_UV_SELECT_FIRST;
				repaint();
			}
		}
		break;
	case GLFW_KEY_1:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_WIREFRAME;
			repaint();
		}
		break;
	case GLFW_KEY_2:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_SILHOUETTE;
			repaint();
		}
		break;
	case GLFW_KEY_3:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_VERTEX_LIT;
			repaint();
		}
		break;
	case GLFW_KEY_4:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_NORMAL_MAP;
			repaint();
		}
		break;
	case GLFW_KEY_5:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_TRIANGLE_ID;
			repaint();
		}
		break;
	case GLFW_KEY_6:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_BARYCENTRIC;
			repaint();
		}
		break;
	case GLFW_KEY_7:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_CHECKERBOARD;
			repaint();
		}
		break;
	case GLFW_KEY_8:
		if (action == GLFW_PRESS)
		{
			display_mode = DISPLAY_TEXTURED;
			repaint();
		}
		break;
	case GLFW_KEY_M:  // more glints
		if (action == GLFW_PRESS || action == GLFW_REPEAT)
		{
			glint_density = std::min(glint_density + 0.05f, 1.0f);
			printf("glint_density=%.2f\n", glint_density);
			repaint();
		}
		break;
	case GLFW_KEY_N:  // fewer glints
		if (action == GLFW_PRESS || action == GLFW_REPEAT)
		{
			glint_density = std::max(glint_density - 0.05f, 0.0f);
			printf("glint_density=%.2f\n", glint_density);
			repaint();
		}
		break;
	}
}

static void on_mouse_button(GLFWwindow *window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_1)
	{
		if (action == GLFW_PRESS)
		{
			if (mods & GLFW_MOD_CONTROL)
			{
				drag_plane_info.enabled = true;
				drag_plane_info.target = camera.target();
				drag_plane_info.right = camera.right();
				drag_plane_info.up = camera.up();
				drag_plane_info.mouse_down_pos = mouse_pos;
			}
			else if (mods & GLFW_MOD_SHIFT)
			{
				if (build_uv_mode == BUILD_UV_SELECT_FIRST)
				{
					if (hovered_vertex)
					{
						printf("Selected vertex 1\n");
						build_uv->set_vertex1(hovered_vertex);
						build_uv_mode = BUILD_UV_SELECT_SECOND;

						repaint();
					}
				}
				else if (build_uv_mode == BUILD_UV_SELECT_SECOND)
				{
					if (hovered_vertex)
					{
						printf("Selected vertex 2\n");
						build_uv->set_vertex2(hovered_vertex);
						build_uv_mode = BUILD_UV_NONE;

						printf("Generating UV map...");
						build_uv->build_uv_map();
						printf(" OK.\n");

						repaint();
					}
				}
			}
		}
		else if (action == GLFW_RELEASE)
		{
			if (drag_plane_info.enabled)
				drag_plane_info.enabled = false;
		}
	}
}

static void on_mouse_motion(GLFWwindow *window, double xpos, double ypos)
{
	const glm::vec2 new_pos(static_cast<float>(xpos), static_cast<float>(ypos));
	const glm::vec2 old_pos = mouse_pos;
	mouse_pos = new_pos;

	hovered_vertex = nullptr;

	if (drag_plane_info.enabled)
	{
		glm::vec2 delta = mouse_pos - drag_plane_info.mouse_down_pos;
		glm::vec2 local = delta / glm::vec2(-camera.width(), camera.height());
		if (camera.type() == Camera::ORTHOGRAPHIC)
			local *= camera.orthographic_scale();
		else
			local *= camera.target_distance();
		glm::vec3 world = drag_plane_info.right*local.x + drag_plane_info.up*local.y;
		camera.set_target(drag_plane_info.target + world);
		repaint();
	}
	else
	{
		if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_1) == GLFW_PRESS)
		{
			camera.trackball(old_pos, new_pos);
			repaint();
		}
		else if (build_uv_mode != BUILD_UV_NONE)
		{
			// Mouse coords -> ndc
			int width, height;
			glfwGetWindowSize(window, &width, &height);
			glm::vec2 ndc = 2.0f * new_pos / glm::vec2(width, height);
			ndc = glm::vec2(ndc.x - 1.0f, 1.0f - ndc.y);
			
			// Pick vertex and display if different
			Vertex *v = camera.pick_vertex(mesh, ndc);
			if (v != hovered_vertex)
			{
				hovered_vertex = v;
				repaint();
			}
		}
	}
}

static void on_scroll(GLFWwindow *window, double xoffset, double yoffset)
{
	if (!std::isnormal(yoffset))
		return;

	if (camera.type() == Camera::ORTHOGRAPHIC)
	{
		if (yoffset > 0.0)
			camera.set_orthographic_scale(camera.orthographic_scale() / 1.125f);
		else
			camera.set_orthographic_scale(camera.orthographic_scale() * 1.125f);
	}

	float d = camera.target_distance();
	if (yoffset > 0.0)
		d /= 1.125f;
	else
		d *= 1.125f;
	camera.set_target_distance(d);

	repaint();
}

// Convert HSV color to RGB
static glm::vec3 hsv2rgb(float H, float S, float V)
{
	if (H >= 360.0f) H = fmodf(H, 360.0f);
	if (S > 1.0f) S = 1.0f;
	if (V > 1.0f) V = 1.0f;
	if (S < 0.0f) S = 0.0f;
	if (V < 0.0f) V = 0.0f;

	float C = V * S;
	float X = C * (1.0f - fabsf(fmodf(H / 60.0f, 2.0f) - 1.0f));
	float m = V - C;

	float r_prime = 0.0f, g_prime = 0.0f, b_prime = 0.0f;

	if (H >= 0.0f && H < 60.0f)
	{
		r_prime = C;
		g_prime = X;
		b_prime = 0.0f;
	}
	else if (H >= 60.0f && H < 120.0f)
	{
		r_prime = X;
		g_prime = C;
		b_prime = 0.0f;
	}
	else if (H >= 120.0f && H < 180.0f)
	{
		r_prime = 0.0f;
		g_prime = C;
		b_prime = X;
	}
	else if (H >= 180.0f && H < 240.0f)
	{
		r_prime = 0.0f;
		g_prime = X;
		b_prime = C;
	}
	else if (H >= 240.0f && H < 300.0f)
	{
		r_prime = X;
		g_prime = 0.0;
		b_prime = C;
	}
	else if (H >= 300.0f && H < 360.0f)
	{
		r_prime = C;
		g_prime = 0.0f;
		b_prime = X;
	}
	// If H is 360, it wraps around to 0, which is handled by the fmod at the top.

	return glm::vec3(r_prime + m, g_prime + m,b_prime + m);
}
