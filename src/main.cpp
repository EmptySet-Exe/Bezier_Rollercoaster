// Include standard headers
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <array>
#include <sstream>
#include <cmath>
#include <string>

// Include GLEW
#define GLEW_STATIC // statically link GLEW
#include "GLEW/glew.h"

// Include GLFW
#include "GLFW/glfw3.h"

// Include GLM
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
using namespace glm;

// Include AntTweakBar
#include "AntTweakBar/AntTweakBar.h"

#include "common/shader.hpp"

// Debugger Callback function
void glDebugOutput(GLenum source,
				GLenum type,
				unsigned int id,
				GLenum severity,
				GLsizei length,
				const char* message,
				const void* userParam)
{
	std::cout << "Debug Callback\n";
	std::cout << "Debug message: " << id << ", " << message << "\n";

	std::cout << "Message source: ";
	switch(source)
	{
		case GL_DEBUG_SOURCE_API: std::cout << "API\n"; break;
		case GL_DEBUG_SOURCE_WINDOW_SYSTEM: std::cout << "Window System\n"; break;
		case GL_DEBUG_SOURCE_SHADER_COMPILER: std::cout << "Shader Compiler\n"; break;
		case GL_DEBUG_SOURCE_THIRD_PARTY: std::cout << "Third Party\n"; break;
		case GL_DEBUG_SOURCE_APPLICATION: std::cout << "Application\n"; break;
		case GL_DEBUG_SOURCE_OTHER: std::cout << "Other\n"; break;
	}

	std::cout << "Error type: ";
	switch(type)
	{
		case GL_DEBUG_TYPE_ERROR: std::cout << "Error\n"; break;
		case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: std::cout << "Deprecated Behaviour\n"; break;
		case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR: std::cout << "Undefined Behaviour\n"; break;
		case GL_DEBUG_TYPE_PORTABILITY: std::cout << "Portability\n"; break;
		case GL_DEBUG_TYPE_PERFORMANCE: std::cout << "Performance\n"; break;
		case GL_DEBUG_TYPE_MARKER: std::cout << "Marker\n"; break;
		case GL_DEBUG_TYPE_PUSH_GROUP: std::cout << "Push Group\n"; break;
		case GL_DEBUG_TYPE_POP_GROUP: std::cout << "Pop Group\n"; break;
		case GL_DEBUG_TYPE_OTHER: std::cout << "Other\n"; break;
	}

	std::cout << "Severity type: ";
	switch(severity)
	{
		// case GL_DEBUG_SEVERITY_HIGH: std::cout << "High\n"; exit(-1); break;
		case GL_DEBUG_SEVERITY_HIGH: std::cout << "High\n"; break;
		case GL_DEBUG_SEVERITY_MEDIUM: std::cout << "Medium\n"; break;
		case GL_DEBUG_SEVERITY_LOW: std::cout << "Low\n"; break;
		case GL_DEBUG_SEVERITY_NOTIFICATION: std::cout << "Notification\n"; break;
	}

} // end of glDebugOutput callback function

// ATTN 1A is the general place in the program where you have to change the code base to satisfy a Task of Project 1A.
// ATTN 1B for Project 1B. ATTN 1C for Project 1C. Focus on the ones relevant for the assignment you're working on.

typedef struct Vertex {
	float Position[4];
	float Color[4];
	void SetCoords(float *coords) {
		Position[0] = coords[0];
		Position[1] = coords[1];
		Position[2] = coords[2];
		Position[3] = coords[3];
	}
	void SetColor(float *color) {
		Color[0] = color[0];
		Color[1] = color[1];
		Color[2] = color[2];
		Color[3] = color[3];
	}
};

// ATTN: use POINT structs for cleaner code (POINT is a part of a vertex)
// allows for (1-t)*P_1+t*P_2  avoiding repeat for each coordinate (x,y,z)
typedef struct point {
	float x, y, z;
	float* array; // Added this
	// point(const float x = 0, const float y = 0, const float z = 0) : x(x), y(y), z(z){};
	point(const float x = 0, const float y = 0, const float z = 0, const float w = 0) : x(x), y(y), z(z){};
	point(float *coords) : x(coords[0]), y(coords[1]), z(coords[2]){};
	point operator -(const point& a) const {
		return point(x - a.x, y - a.y, z - a.z);
	}
	point operator +(const point& a) const {
		return point(x + a.x, y + a.y, z + a.z);
	}
	point operator *(const float& a) const {
		return point(x * a, y * a, z * a);
	}
	point operator /(const float& a) const {
		return point(x / a, y / a, z / a);
	}
	float* toArray() {
		float temp[] = { x, y, z, 1.0f }; 	// Added this
		array = temp;						// Added this
		return array;
	}
};

// Function prototypes
int initWindow(void);
void initOpenGL(void);
void createVAOs(Vertex[], GLushort[], int);
void createObjects(void);
void pickVertex(void);
void moveVertex(void);
void renderScene(void);
void cleanup(void);
static void mouseCallback(GLFWwindow*, int, int, int);
static void key_Callback(GLFWwindow*, int, int, int, int); // Added this

// Helper Function(s)
int JaggedSize(int);
void SubDivision(int);
void Bezier();
point linearBBasis(point, point, float);
void updateBuffer();
void moveTraveler();
void Tangent();
void Normal();
void Bi_Normal();

// GLOBAL VARIABLES
GLFWwindow* window;
const GLuint window_width = 1024, window_height = 768;

glm::mat4 gProjectionMatrix;
glm::mat4 gViewMatrix;
glm::mat4 gViewMatrixZ; // Added this

// Program IDs
GLuint programID;
GLuint pickingProgramID;

// Uniform IDs
GLuint MatrixID;
GLuint ViewMatrixID;
GLuint ModelMatrixID;
GLuint PickingMatrixID;
GLuint pickingColorArrayID;
GLuint pickingColorID;

GLuint gPickedIndex;
std::string gMessage = "";
// Custom Globals for TwBar
std::string gMouseX = "";
std::string gMouseY = "";
std::string gRed = "";
std::string gGreen = "";
std::string gBlue = "";
std::string gObjectX = "";
std::string gObjectY = "";

// ATTN: INCREASE THIS NUMBER AS YOU CREATE NEW OBJECTS
const GLuint NumObjects = 9; // Number of objects types in the scene

// Keeps track of IDs associated with each object
GLuint VertexArrayId[NumObjects];
GLuint VertexBufferId[NumObjects];
GLuint IndexBufferId[NumObjects];

size_t VertexBufferSize[NumObjects];
size_t IndexBufferSize[NumObjects];
size_t NumVerts[NumObjects];		// Useful for glDrawArrays command
size_t NumIdcs[NumObjects];			// Useful for glDrawElements command

// Initialize ---  global objects -- not elegant but ok for this project
const size_t IndexCount = 8;

// Green Dots
Vertex Vertices[IndexCount];
GLushort Indices[IndexCount];

std::vector<Vertex> origVertex; // Store the Original Vertices values

// White Lines
Vertex lineVertices[IndexCount];
GLushort lineIndices[IndexCount];

// Blue Lines
const int MAX_INDEX = 256;
const int MAX_JAGGED_ROWS = 6;
int subDivision = 8;
int subCount = 0;

std::vector<point*> subDPoints; 					// Jagged Array Storing position data

Vertex subDVertices[MAX_INDEX];
const int VERTEX_IN_MEM = sizeof(subDVertices[0]); 	// Size of a Vertex (in bytes)
GLushort subDIndices[MAX_INDEX];					
const int INDICE_IN_MEM = sizeof(subDIndices[0]);	// Size of Vertex Index (in bytes)

// Red Dots
Vertex bbControl[IndexCount];
GLushort bbCIndices[IndexCount];

// Yellow Curve
bool showBezier = true;
const int segments = 20;
Vertex curve[segments*IndexCount];
GLushort curveIndices[segments*IndexCount];

// Yellow Dot
bool showTraveler = true;
Vertex traveler[1];
GLushort travelerIndex[1];
int position = 0;

// Red Line
Vertex tangent[segments*IndexCount];

Vertex tangentLine[2];
GLushort tanLineIndices[2];

// Green Line
Vertex normal[segments*IndexCount];

Vertex normalLine[2];
GLushort normLineIndices[2];

// Blue Line
Vertex binormal[segments*IndexCount];

Vertex binormalLine[2];
GLushort binormLineIndices[2];


// ATTN: DON'T FORGET TO INCREASE THE ARRAY SIZE IN THE PICKING VERTEX SHADER WHEN YOU ADD MORE PICKING COLORS
float pickingColor[IndexCount];

enum Dimensions{X, Y, Z, W};
enum ColorChannels{R, G, B, A};
float red[4] = {255, 0.0f, 0.0f, 1.0f};
float green[4] = {0.0f, 255, 0.0f, 1.0f};
float blue[4] = {0.0f, 0.0f, 255, 1.0f};
float yellow[4] = {255, 255, 0.0f, 1.0f};
float white[4] = {255, 255, 255, 1.0f};
enum OBJECTS {
		CONTROL_POINTS,
		CONTROL_LINES,
		SUBDIVISION_LINES,
		BB_CONTROL_POINTS,
		CURVE,
		TRAVELER,
		TANGENT_LINE,
		NORMAL_LINE,
		BI_NORMAL_LINE,
	};

const int RGBChannels = 3;
bool showDoubleView = false;

float refreshRate = 1.0f/60;


int initWindow(void) {
	// Initialise GLFW
	if (!glfwInit()) {
		fprintf(stderr, "Failed to initialize GLFW\n");
		return -1;
	}
	else
	{
		std::cout << "GLFW Passed!\n";
	}

	glfwWindowHint(GLFW_SAMPLES, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	//glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // FOR MAC

	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);

	// ATTN: Project 1A, Task 0 == Change the name of the window
	// Open a window and create its OpenGL context
	window = glfwCreateWindow(window_width, window_height, "Mezardieu,Surpris(65745488)", NULL, NULL);
	if (window == NULL) {
		fprintf(stderr, "Failed to open GLFW window. If you have an Intel GPU, they are not 3.3 compatible. Try the 2.1 version of the tutorials.\n");
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	// Initialize GLEW
	glewExperimental = true; // Needed for core profile
	if (glewInit() != GLEW_OK) {
		fprintf(stderr, "Failed to initialize GLEW\n");
		return -1;
	}
	else
	{
		std::cout << "GLEW Passed!\n";
	}

	if(!GLEW_ARB_debug_output)
	{
		fprintf(stderr, "Debug context extension is not supported\n");
		return -1;
	}
	else
	{
		// Debugging stuff
		int context_flags = 0;
		glGetIntegerv(GL_CONTEXT_FLAGS, &context_flags);
		if(context_flags & GL_CONTEXT_FLAG_DEBUG_BIT)
		{
			std::cout << "Debug context created\n";
			glEnable(GL_DEBUG_OUTPUT);						// Enables debug output
			glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);			// Ensures the debug output is immediate
			glDebugMessageCallback(glDebugOutput, NULL); 	// Set Debug Callback
			glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, NULL, GL_FALSE); // Filters Out Notifications
		}
	}

	// Initialize the GUI display
	TwInit(TW_OPENGL_CORE, NULL);
	TwWindowSize(window_width, window_height);
	TwBar * GUI = TwNewBar("Picking");
	TwSetParam(GUI, NULL, "refresh", TW_PARAM_CSTRING, 1, "0.1");
	TwAddVarRW(GUI, "Last picked object", TW_TYPE_STDSTRING, &gMessage, NULL);

	// Custom Debug Fields
	TwAddVarRW(GUI, "mX Pos: ", TW_TYPE_STDSTRING, &gMouseX, NULL);
	TwAddVarRW(GUI, "mY Pos: ", TW_TYPE_STDSTRING, &gMouseY, NULL);
	TwAddVarRW(GUI, "R: ", TW_TYPE_STDSTRING, &gRed, NULL);
	TwAddVarRW(GUI, "G: ", TW_TYPE_STDSTRING, &gGreen, NULL);
	TwAddVarRW(GUI, "B: ", TW_TYPE_STDSTRING, &gBlue, NULL);
	TwAddVarRW(GUI, "Point X Pos: ", TW_TYPE_STDSTRING, &gObjectX, NULL);
	TwAddVarRW(GUI, "Point Y Pos: ", TW_TYPE_STDSTRING, &gObjectY, NULL);

	// Set up inputs
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_FALSE);
	glfwSetCursorPos(window, window_width / 2, window_height / 2);
	glfwSetMouseButtonCallback(window, mouseCallback);
	glfwSetKeyCallback(window, key_Callback);

	return 0;
}

void initOpenGL(void) {
	// Dark blue background
	glClearColor(0.0f, 0.0f, 0.4f, 0.0f);

	// Enable depth test
	glEnable(GL_DEPTH_TEST);
	// Accept fragment if it closer to the camera than the former one
	glDepthFunc(GL_LESS);
	// Cull triangles which normal is not towards the camera
	glEnable(GL_CULL_FACE);

	// Projection matrix : 45� Field of View, 4:3 ratio, display range : 0.1 unit <-> 100 units
	//glm::mat4 ProjectionMatrix = glm::perspective(45.0f, 4.0f / 3.0f, 0.1f, 100.0f);
	// Or, for Project 1, use an ortho camera :
	gProjectionMatrix = glm::ortho(-4.0f, 4.0f, -3.0f, 3.0f, 0.0f, 100.0f); // In world coordinates

	// Camera matrix
	gViewMatrix = glm::lookAt(
		glm::vec3(0, 0, 5), // Camera is at (0,0,-5) below the origin, in World Space
		glm::vec3(0, 0, 0), // and looks at the origin
		glm::vec3(0, 1, 0)  // Head is looking up at the origin (set to 0,-1,0 to look upside-down)
	);

	gViewMatrixZ = glm::lookAt(
		glm::vec3(5, 0, 0), // Camera is at (0,0,-5) below the origin, in World Space
		glm::vec3(0, 0, 0), // and looks at the origin
		glm::vec3(0, 1, 0)  // Head is looking up at the origin (set to 0,-1,0 to look upside-down)
	);

	// Create and compile our GLSL program from the shaders
	programID = LoadShaders("./shaders/p1_StandardShading.vert", "./shaders/p1_StandardShading.frag");
	pickingProgramID = LoadShaders("./shaders/p1_Picking.vert", "./shaders/p1_Picking.frag");

	// Get a handle for our "MVP" uniform
	MatrixID = glGetUniformLocation(programID, "MVP");
	ViewMatrixID = glGetUniformLocation(programID, "V");
	ModelMatrixID = glGetUniformLocation(programID, "M");
	PickingMatrixID = glGetUniformLocation(pickingProgramID, "MVP");
	
	// Get a handle for our "pickingColorID" uniform
	pickingColorArrayID = glGetUniformLocation(pickingProgramID, "PickingColorArray");
	pickingColorID = glGetUniformLocation(pickingProgramID, "PickingColor");

	// Define pickingColor array for picking program
	// use a for-loop here
	for(int i = 0; i < IndexCount; i++)
		pickingColor[i] = i / 255.0f;

	// Define objects
	createObjects();

	// ATTN: create VAOs for each of the newly created objects here:
	// for several objects of the same type use a for-loop


	for(int obj = 0; obj < NumObjects; obj++)
	{
		switch(obj)
		{
			case CONTROL_POINTS:
				VertexBufferSize[obj] = sizeof(Vertices);
				IndexBufferSize[obj] = sizeof(Indices);
				NumIdcs[obj] = IndexCount;

				createVAOs(Vertices, Indices, obj);
				break;
			case CONTROL_LINES:

				VertexBufferSize[obj] = sizeof(lineVertices);
				IndexBufferSize[obj] = sizeof(lineIndices);
				NumIdcs[obj] = IndexCount;

				createVAOs(lineVertices, lineIndices, obj);
				break;
			case SUBDIVISION_LINES:
				VertexBufferSize[obj] = sizeof(subDVertices);
				IndexBufferSize[obj] = sizeof(subDIndices);
				NumIdcs[obj] = JaggedSize(0);

				createVAOs(subDVertices, subDIndices, obj);
				break;
			case BB_CONTROL_POINTS:
				VertexBufferSize[obj] = sizeof(bbControl);
				IndexBufferSize[obj] = sizeof(bbCIndices);
				NumIdcs[obj] = IndexCount;

				createVAOs(bbControl, bbCIndices, obj);
				break;
			case CURVE:
				VertexBufferSize[obj] = sizeof(curve);
				IndexBufferSize[obj] = sizeof(curveIndices);
				NumIdcs[obj] = segments*IndexCount;

				createVAOs(curve, curveIndices, obj);
				break;
			case TRAVELER:
				VertexBufferSize[obj] = sizeof(traveler);
				IndexBufferSize[obj] = sizeof(travelerIndex);
				NumIdcs[obj] = 1;

				createVAOs(traveler, travelerIndex, obj);
				break;
			case TANGENT_LINE:
				VertexBufferSize[obj] = sizeof(tangentLine);
				IndexBufferSize[obj] = sizeof(tanLineIndices);
				NumIdcs[obj] = 2;

				createVAOs(tangent, tanLineIndices, obj);
				break;
			case NORMAL_LINE:
				VertexBufferSize[obj] = sizeof(normalLine);
				IndexBufferSize[obj] = sizeof(normLineIndices);
				NumIdcs[obj] = 2;

				createVAOs(normalLine, normLineIndices, obj);
				break;
			case BI_NORMAL_LINE:
				VertexBufferSize[obj] = sizeof(binormalLine);
				IndexBufferSize[obj] = sizeof(binormLineIndices);
				NumIdcs[obj] = 2;

				createVAOs(binormalLine, binormLineIndices, obj);
				break;
			default:
				std::cerr << "Not a supported object!\n";
				break;
		}

	}

} // end of initOpenGL function

// this actually creates the VAO (structure) and the VBO (vertex data buffer)
void createVAOs(Vertex Vertices[], GLushort Indices[], int ObjectId) {
	GLenum ErrorCheckValue = glGetError(); 					// Get an error message from the OpenGL driver
	const size_t VertexSize = sizeof(Vertices[0]);			// Should be 32 bytes
	const size_t RgbOffset = sizeof(Vertices[0].Position);	// Should be 16 (fit for a 0 index array)

	// Create Vertex Array Object
	glGenVertexArrays(1, &VertexArrayId[ObjectId]);	// Creates a single VAO and stores it in VA ID
	glBindVertexArray(VertexArrayId[ObjectId]);		// Set VAO as current for config.

	// Create buffer for vertex data
	// Is this being stored in the GPUU or CPU?
	glGenBuffers(1, &VertexBufferId[ObjectId]);												// Create a Single VBO and stores it in VB ID (for vertices)
	glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[ObjectId]);								// Set VBO as current for config. (as Vertex Attributes(?))
	glBufferData(GL_ARRAY_BUFFER, VertexBufferSize[ObjectId], Vertices, GL_STATIC_DRAW);	// Stores data to the "buffer" from a source [vertices]

	// Create buffer for indices
	if (Indices != NULL) {
		glGenBuffers(1, &IndexBufferId[ObjectId]);													// Create a single VBO and stores it in VB ID (for indices)
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IndexBufferId[ObjectId]);								// Set VBO as current for config (as Vertex Array Indices)
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, IndexBufferSize[ObjectId], Indices, GL_STATIC_DRAW);	// Stores data to the "buffer" from a source [indices]
	}

	// Assign vertex attributes
	glVertexAttribPointer(
		0,				// Index -- Index for the Vertex Attribute
		4,				// Size	-- Number of Elements in the Vertex Attribute
		GL_FLOAT,		// Type -- Datatype of each of the Attribute Elements
		GL_FALSE,		// Normalized -- Stored as values between [-1, 1] or as is
		VertexSize,		// Stride -- How big is a single Vertex (in bytes)
		0				// Pointer -- Offset of the attribute in the Vertex
	);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, VertexSize, (GLvoid*)RgbOffset);

	// Allow the vertex shader to access these attributes
	glEnableVertexAttribArray(0);	// position
	glEnableVertexAttribArray(1);	// color

	// Disable our Vertex Buffer Object 
	glBindVertexArray(0); // Unset the VAO

	ErrorCheckValue = glGetError();
	if (ErrorCheckValue != GL_NO_ERROR)
	{
		fprintf(
			stderr,
			"ERROR: Could not create a VBO: %s \n",
			gluErrorString(ErrorCheckValue)
		);
	}
}

void createObjects(void) {
	// ATTN: DERIVE YOUR NEW OBJECTS HERE:  each object has
	// an array of vertices {pos;color} and
	// an array of indices (no picking needed here) (no need for indices)

	float PI = glm::pi<float>();

	for(int ticks = 0; ticks < IndexCount; ticks++)
	{
		// ATTN: Project 1A, Task 1 == Add the points in your scene
		/// GREEN DOTS ///
		// 1.) Set the Initial Position(s) of the 8 Green Dots
		Vertices[ticks].Position[X] = sqrt(2)*glm::cos(ticks*PI/4);
		Vertices[ticks].Position[Y] = sqrt(2)*glm::sin(ticks*PI/4);
		Vertices[ticks].Position[Z] = 0.0f;
		Vertices[ticks].Position[W] = 1.0f;

		// 2.) Set the Color of the 8 Green Dots
		Vertices[ticks].SetColor(green);

		// 3.) Set the numerical value of the 8 Green Dots (starting from 0)
		Indices[ticks] = ticks;

		// 4.) Record the original state of the 8 Green Dots
		origVertex.push_back(Vertices[ticks]);


		// ATTN: Project 1B, Task 1 == create line segments to connect the control points
		/// WHITE LINES ///
		// 1.) Set the initial Position(s) of the 8 White Lines
		lineVertices[ticks].Position[X] = Vertices[ticks].Position[X];
		lineVertices[ticks].Position[Y] = Vertices[ticks].Position[Y];
		lineVertices[ticks].Position[Z] = 0.0f;
		lineVertices[ticks].Position[W] = 1.0f;

		// 2.) Set the color of the 8 White Lines
		lineVertices[ticks].SetColor(white);

		// 3.) Set the numerical value of the vertices that create the 8 White Lines
		lineIndices[ticks] = ticks;
	}

	// ATTN: Project 1B, Task 2 == create the vertices associated to the smoother curve generated by subdivision
	/// BLUE LINES ///
	// This init Blue Lines [Sub-Divisions]
	for (int i = 0; i < MAX_JAGGED_ROWS; i++)
	{
		subDivision = JaggedSize(i);
		subDPoints.push_back(new point[subDivision]);
	}

	for (int i = 0; i < IndexCount; i++)
	{
		// 1.) Set the position of the original sub division points
		subDPoints[0][i].x = Vertices[i].Position[X];
		subDPoints[0][i].y = Vertices[i].Position[Y];
		subDPoints[0][i].z = Vertices[i].Position[Z];
					

		subDVertices[i].Position[X] = subDPoints[0][i].x;
		subDVertices[i].Position[Y] = subDPoints[0][i].y;
		subDVertices[i].Position[Z] = subDPoints[0][i].z;
		subDVertices[i].Position[W] = 1.0f;
	}

	for(int i = 0; i < MAX_INDEX; i++)
	{
		// 2.) Set the color of the SubDivision Blue Lines
		subDVertices[i].SetColor(blue);

		// 3.) Set the numerical value of the SubDivision Blue Lines
		subDIndices[i] = i;
	}

	// ATTN: Project 1B, Task 4 == create the BB control points and apply De Casteljau's for their corresponding for each piece

	/// RED DOTS
	// Create BB Control Points
	for(int ticks = 0; ticks < IndexCount; ticks++)
	{
		int tickp = (ticks+1)%IndexCount;

		// 1.) Set the Initial Position(s) of the 8 Red Dots
		point c1 = linearBBasis(Vertices[ticks].Position, Vertices[tickp].Position, 0.5f).toArray();
		bbControl[ticks].SetCoords(c1.toArray());

		// 2.) Set the Color of the 8 Red Dots
		bbControl[ticks].SetColor(red);

		// 3.) Set the numerical value of the 8 Red Dots (starting from 0)
		bbCIndices[ticks] = ticks;
	}

	/// YELLOW LINES ///
	// Create Bernstein Bezier Curve
	Bezier();

	for(int i = 0; i < segments*IndexCount; i++)
	{
		// 2.) Set the color of the curve points
		curve[i].SetColor(yellow);

		// 3.) Set the numerical value of the curve points
		curveIndices[i] = i;
	}
	// ATTN: Project 1C, Task 3 == set coordinates of yellow point based on BB curve and perform calculations to find
	// the tangent, normal, and binormal

	/// YELLOW DOT ///
	// 1.) Set the traveler at the beginning of the yellow brick road
	traveler[0].SetCoords(curve[position].Position);

	// 2.) Set the color of the yellow dot
	traveler[0].SetColor(yellow);

	// 3.) Set the numerical value of the yellow dot
	travelerIndex[0] = 1;

	/// RED LINE ///
	Tangent();

	// 1.) Set the initial position for the red line
	point trav = traveler[0].Position;
	point tang = tangent[position].Position;

	tangentLine[0].SetCoords(trav.toArray());
	tangentLine[1].SetCoords((trav+tang).toArray());

	for(int i = 0; i < 2; i++)
	{
		// 2.) Set the color for the red line
		tangentLine[i].SetColor(red);

		// 3.) Set the numerical value of the red line
		tanLineIndices[i] = i;
	}

	/// GREEN LINE ///
	Normal();

	point norm = normal[position].Position;

	normalLine[0].SetCoords(trav.toArray());
	normalLine[1].SetCoords((trav+norm).toArray());

	for(int  i = 0; i < 2; i++)
	{
		// 2.) Set the color for the red line
		normalLine[i].SetColor(green);

		// 3.) Set the numerical value of the red line
		normLineIndices[i] = i;
	}

	/// BLUE LINE ///
	Bi_Normal();

	point binorm = binormal[position].Position;

	binormalLine[0].SetCoords(trav.toArray());
	binormalLine[1].SetCoords((trav+binorm).toArray());

	for(int  i = 0; i < 2; i++)
	{
		// 2.) Set the color for the red line
		binormalLine[i].SetColor(blue);

		// 3.) Set the numerical value of the red line
		binormLineIndices[i] = i;
	}
}

void pickVertex(void) {
	// Clear the screen in white
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// So this is a quick render when you are picking a vertex
	glUseProgram(pickingProgramID);
	{
		glm::mat4 ModelMatrix = glm::mat4(1.0); // initialization
		// ModelMatrix == TranslationMatrix * RotationMatrix;
		glm::mat4 MVP = gProjectionMatrix * gViewMatrix * ModelMatrix;
		// MVP should really be PVM...
		// Send the MVP to the shader (that is currently bound)
		// as data type uniform (shared by all shader instances)
		glUniformMatrix4fv(PickingMatrixID, 1, GL_FALSE, &MVP[0][0]);

		// pass in the picking color array to the shader
		glUniform1fv(pickingColorArrayID, IndexCount, pickingColor);

		// --- enter vertices into VBO and draw
		glEnable(GL_PROGRAM_POINT_SIZE);
		glBindVertexArray(VertexArrayId[0]);
		glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[0]);					// Added this
		glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[0], Vertices);	// update buffer data
		glDrawElements(GL_POINTS, NumIdcs[0], GL_UNSIGNED_SHORT, (void*)0);
		glBindVertexArray(0);
	}
	glUseProgram(0);
	glFlush();
	// --- Wait until all the pending drawing commands are really done.
	// Ultra-mega-over slow ! 
	// There are usually a long time between glDrawElements() and
	// all the fragments completely rasterized.
	glFinish();

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	// --- Read the pixel at the center of the screen.
	// You can also use glfwGetMousePos().
	// Ultra-mega-over slow too, even for 1 pixel, 
	// because the framebuffer is on the GPU.
	double xpos, ypos;
	glfwGetCursorPos(window, &xpos, &ypos);
	unsigned char data[4];  // 2x2 pixel region
	glReadPixels(xpos, window_height - ypos, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, data);
       	// window_height - ypos;  
	// OpenGL renders with (0,0) on bottom, mouse reports with (0,0) on top

	// Convert the color back to an integer ID
	gPickedIndex = int(data[0]);

	// Custom for Twbar
	gMouseX = std::to_string(xpos);
	gMouseY = std::to_string(ypos);
	gRed = std::to_string(Vertices[gPickedIndex].Color[R]);
	gGreen = std::to_string(Vertices[gPickedIndex].Color[G]);
	gBlue = std::to_string(Vertices[gPickedIndex].Color[B]);
	
	// ATTN: Project 1A, Task 2
	// Find a way to change color of selected vertex and
	// store original color

	// Uncomment these lines if you wan to see the picking shader in effect
	// glfwSwapBuffers(window);
	// continue; // skips the visible rendering
} // end of pickVertex function

// ATTN: Project 1A, Task 3 == Retrieve your cursor position, get corresponding world coordinate, and move the point accordingly

// ATTN: Project 1C, Task 1 == Keep track of z coordinate for selected point and adjust its value accordingly based on if certain
// buttons are being pressed
void moveVertex(void) {
	glm::mat4 ModelMatrix = glm::mat4(1.0);
	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	glm::vec4 vp = glm::vec4(viewport[0], viewport[1], viewport[2], viewport[3]);

	double xpos = 0, ypos = 0;
	glfwGetCursorPos(window, &xpos, &ypos);

	// if(gPickedIndex >= IndexCount)
	if(gPickedIndex == 255)
	{
		gMessage = "bg";
	}
	else
	{
		std::ostringstream oss;
		oss << "point " << gPickedIndex;
		gMessage = oss.str();
	}

	/// CONTROL POINTS (GREEN BB-CONTROL) ///

	// Points
	if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT))
	{
		Vertices[gPickedIndex].Position[Z] = glm::unProject(glm::vec3(xpos, ypos, 0.0f), ModelMatrix, gProjectionMatrix, vp).x;
		lineVertices[gPickedIndex].Position[Z] = Vertices[gPickedIndex].Position[Z];
		std::cout << "Z: " << Vertices[gPickedIndex].Position[Z]  << "\n";
	}
	else
	{
		Vertices[gPickedIndex].Position[X] = glm::unProject(glm::vec3(xpos, ypos, 0.0f), ModelMatrix, gProjectionMatrix, vp).x;
		lineVertices[gPickedIndex].Position[X] = Vertices[gPickedIndex].Position[X];
		std::cout << "X: " << Vertices[gPickedIndex].Position[X]  << "\n";
	}

	Vertices[gPickedIndex].Position[Y] = -1*glm::unProject(glm::vec3(xpos, ypos, 0.0f), ModelMatrix, gProjectionMatrix, vp).y;
	lineVertices[gPickedIndex].Position[Y] = Vertices[gPickedIndex].Position[Y];


	gObjectX = std::to_string(round(Vertices[gPickedIndex].Position[X]));
	gObjectY = std::to_string(round(Vertices[gPickedIndex].Position[Y]));



	/// SUB-DIVISION LINES ///

	subDPoints[0][gPickedIndex] = Vertices[gPickedIndex].Position;

	// Recalculate Each Level during Movement
	for(int i = 0; i <= subCount; i++)
	{
		SubDivision(i);

		for(int i = 0; i < JaggedSize(subCount); i++)
		{
			subDVertices[i].SetCoords(subDPoints[subCount][i].toArray());
		}
	}

	/// BB-CONTROL POINTS (RED) ///

	// Left (CCW) Point
	int pickedp = (gPickedIndex+1)%IndexCount;
	point cLeft = linearBBasis(Vertices[gPickedIndex].Position, Vertices[pickedp].Position, 0.5f).toArray();
	bbControl[gPickedIndex].SetCoords(cLeft.toArray());

	// Right (CW) Point
	int pickedm = (gPickedIndex-1)%IndexCount;
	point cRight = linearBBasis(Vertices[pickedm].Position, Vertices[gPickedIndex].Position, 0.5f).toArray();
	bbControl[pickedm].SetCoords(cRight.toArray());

	/// CURVE LINE ///
	Bezier();


	/// YELLOW DOT ///
	traveler[0] = curve[position];

	/// RED LINE ///
	// Update the tangent line
	Tangent();

	point trav = traveler[0].Position;
	point tang = tangent[position].Position;

	tangentLine[0].SetCoords(trav.toArray());
	tangentLine[1].SetCoords((trav+tang).toArray());
	
	/// GREEN LINE ///
	// Update the tangent line
	Normal();

	point norm = normal[position].Position;

	normalLine[0].SetCoords(trav.toArray());
	normalLine[1].SetCoords((trav+norm).toArray());

	/// BLUE LINE ///
	// Update the tangent line
	Bi_Normal();

	point binorm = binormal[position].Position;

	binormalLine[0].SetCoords(trav.toArray());
	binormalLine[1].SetCoords((trav+binorm).toArray());
}

void renderScene(void) {
	// Dark blue background
	glClearColor(0.0f, 0.0f, 0.4f, 0.0f);
	// Re-clear the screen for visible rendering
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(programID);
	{
		if(!showDoubleView)
		/// SINGLE VIEW ///
		{
			glViewport(0, 0, window_width, window_height);
			// see comments in pick
			glm::mat4 ModelMatrix = glm::mat4(1.0); 
			glm::mat4 MVP = gProjectionMatrix * gViewMatrix * ModelMatrix;
			glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);
			glUniformMatrix4fv(ModelMatrixID, 1, GL_FALSE, &ModelMatrix[0][0]);
			glUniformMatrix4fv(ViewMatrixID, 1, GL_FALSE, &gViewMatrix[0][0]);

			updateBuffer();
		}
		else
		/// DOUBLE VIEW ///
		{
			// ATTN: Project 1C, Task 2 == Refer to https://learnopengl.com/Getting-started/Transformations and
			// https://learnopengl.com/Getting-started/Coordinate-Systems - draw all the objects associated with the
			// curve twice in the displayed fashion using the appropriate transformations
			
			// TOP
			glViewport(0, window_height/2, window_width, window_height/2);

			glm::mat4 ModelMatrix = glm::mat4(1.0); 
			glm::mat4 MVP = gProjectionMatrix * gViewMatrix * ModelMatrix;
			glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);
			glUniformMatrix4fv(ModelMatrixID, 1, GL_FALSE, &ModelMatrix[0][0]);
			glUniformMatrix4fv(ViewMatrixID, 1, GL_FALSE, &gViewMatrix[0][0]);
			
			updateBuffer();

			// BOTTOM
			glViewport(0, window_height/10, window_width, window_height/2);

			glm::mat4 ModelMatrixZ = glm::mat4(1.0); 
			glm::mat4 MVPZ = gProjectionMatrix * gViewMatrixZ * ModelMatrixZ;
			glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVPZ[0][0]);
			glUniformMatrix4fv(ModelMatrixID, 1, GL_FALSE, &ModelMatrixZ[0][0]);
			glUniformMatrix4fv(ViewMatrixID, 1, GL_FALSE, &gViewMatrixZ[0][0]);

			updateBuffer();
		}

	}
	glUseProgram(0);
	// Draw GUI
	TwDraw();

	// Swap buffers
	glfwSwapBuffers(window);
	glfwPollEvents();
}

void cleanup(void) {
	// Cleanup VBO and shader
	for (int i = 0; i < NumObjects; i++) {
		glDeleteBuffers(1, &VertexBufferId[i]);
		glDeleteBuffers(1, &IndexBufferId[i]);
		glDeleteVertexArrays(1, &VertexArrayId[i]);
	}
	glDeleteProgram(programID);
	glDeleteProgram(pickingProgramID);

	for (int i = 0; i < MAX_JAGGED_ROWS; i++)
	{
		delete[] subDPoints[i];
		subDPoints[i] = nullptr;
	}

	// Close AntTweakBar
	TwTerminate(); // This needs to be terminated before the graphics API
	// Close OpenGL window and terminate GLFW
	glfwTerminate();
} // end of cleanup function

// Alternative way of triggering functions on mouse click and keyboard events
static void mouseCallback(GLFWwindow* window, int button, int action, int mods) {
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
		pickVertex();

		if(gPickedIndex < IndexCount)
		{
			float white[] = {1.0f, 1.0f, 1.0f, 1.0f};
			Vertices[gPickedIndex].SetColor(white);
		}
	}
	else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) 
	{
		std::cout << "Release " << gPickedIndex << std::endl;

		if(gPickedIndex < IndexCount)
		{
			for(int i = 0; i < IndexCount; i++)
				Vertices[i].SetColor(origVertex[i].Color);
		}
		else
		{
			gPickedIndex = 0;
		}
	}
	else
	{
		std::cerr << "ERROR: Invalid Mouse Callback Input!\n";
	}
} // end of mouseCallback function

static void key_Callback(GLFWwindow* window, int key ,int scancode, int action, int mods)
{
	if (action == GLFW_PRESS && (key == GLFW_KEY_1 || key == GLFW_KEY_KP_1))
	{
			subCount++;

			// // Reset
			if(subCount > 5)
			{
				subCount = 0;
			}

			// Sub-D Levels
			NumIdcs[2] = JaggedSize(subCount);
			SubDivision(subCount);

			for(int i = 0; i < JaggedSize(subCount); i++)
			{
				subDVertices[i].Position[X] = subDPoints[subCount][i].x;
				subDVertices[i].Position[Y] = subDPoints[subCount][i].y;
				subDVertices[i].Position[Z] = subDPoints[subCount][i].z;
				subDVertices[i].Position[W] = 1.0f;
			}
			std::cout << "Number of Indices for red dots is now: " << NumIdcs[2] << "\n";
			std::cout << "Sub-Count is now: " << subCount << "\n";
	}
	else if (action == GLFW_PRESS && (key == GLFW_KEY_2 || key == GLFW_KEY_KP_2))
	{
		showBezier = !showBezier;
	}
	else if (action == GLFW_PRESS && (key == GLFW_KEY_4 || key == GLFW_KEY_KP_4))
	{
		showDoubleView = !showDoubleView;
	}
	else if (action == GLFW_PRESS && (key == GLFW_KEY_5 || key == GLFW_KEY_KP_5))
	{
		showTraveler = !showTraveler;
	}
	else if (action == GLFW_PRESS && (key == GLFW_KEY_DOWN || key == GLFW_KEY_J))
	{
		refreshRate += 1.0f/60;
		if(refreshRate > .1)
			refreshRate = 0.1f;
	}
	else if (action == GLFW_PRESS && (key == GLFW_KEY_UP || key == GLFW_KEY_K))
	{
		refreshRate -= 1.0f/60;
		if(refreshRate <= 1.0f/60)
			refreshRate = 1.0f/60;
	}
} // end of key_Callback function

int JaggedSize(int index)
{
	return 8*pow(2,index%=MAX_JAGGED_ROWS);
} // end of JaggedSize function

void SubDivision(int lvl)
{
	// Reset To the First Level
	if(lvl == 0)
	{
				for(int i = 0; i < JaggedSize(lvl); i++)
				{
					subDPoints[0][i] = Vertices[i].Position;
				}
	}
	// Create Current Level Based on Previous (lower) Level
	else
	{
		// Fine Level = lvl (top level)
		// Coarse Level = prevLvl (lower level)

		int prevLvl = (lvl - 1);
		int  n = JaggedSize(prevLvl);

		// i walks on coarse level (prevLvl)
		for(int i = 0; i < n; i++)
		{
			int ip = (i+1) % n; // Leading iterator

			subDPoints[lvl][2*i] = (subDPoints[prevLvl][i]*3+subDPoints[prevLvl][ip]) / 4; 		// Left Value
			subDPoints[lvl][2*i+1] = (subDPoints[prevLvl][ip]*3+subDPoints[prevLvl][i]) / 4;	// Right Value
		}
	}
} // end of SubDivision function

void Bezier() 
{
	for(int i = 0, j = 0; i < IndexCount; i++)
	{
		int ip = (i+1)%IndexCount;
		for(float t = 0.0f; t < 1; t+=(1.0f/segments), j++)
		{
			// 1.) Set the Initial Position(s) for the curve
			point p0 = linearBBasis(bbControl[i].Position, Vertices[ip].Position, t);
			point p1 = linearBBasis(Vertices[ip].Position, bbControl[ip].Position, t);

			point b = linearBBasis(p0, p1, t);
			curve[j].SetCoords(b.toArray());
		}
	}
} // end of Bezier function

point linearBBasis(point c0, point c2, float t)
{
	point c1;

	c1 = c0*(1.0f-t) + c2*t;

	return c1;
} // end of linearBBasis function

void updateBuffer()
{
		glEnable(GL_PROGRAM_POINT_SIZE); // This just uses the point size defined in the current shader

		/// GREEN DOTS ///
		glBindVertexArray(VertexArrayId[CONTROL_POINTS]);									// Set the first VAO
		glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[CONTROL_POINTS]); 						// Set the first VBO
		glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[CONTROL_POINTS], Vertices);		// Update buffer data to the current config. (with the new values from the Vertex)
		glDrawElements(GL_POINTS, NumIdcs[CONTROL_POINTS], GL_UNSIGNED_SHORT, (void*)0);		// Draw the current number of vertices as points starting from offset (void*)0
		// // If don't use indices
		// glDrawArrays(GL_POINTS, 0, NumVerts[0]);	

		// ATTN: OTHER BINDING AND DRAWING COMMANDS GO HERE
		// one set per object:
		// glBindVertexArray(VertexArrayId[<x>]); etc etc

		/// WHITE LINES ///
		glBindVertexArray(VertexArrayId[CONTROL_LINES]);									// Draw Vertices
		glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[CONTROL_LINES]); 						// This binds changes to the buffer
		glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[CONTROL_LINES], lineVertices);	// Update buffer data for lines
		glDrawElements(GL_LINE_LOOP, NumIdcs[CONTROL_LINES], GL_UNSIGNED_SHORT, (void*)0);

		/// BLUE LINES ///
		if(subCount != 0)
		{
			glBindVertexArray(VertexArrayId[SUBDIVISION_LINES]);									// Draw Vertices
			glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[SUBDIVISION_LINES]); 						// This binds changes to the buffer
			glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[SUBDIVISION_LINES], subDVertices);	// Update buffer data for sub. div. lines
			glDrawElements(GL_LINE_LOOP, NumIdcs[SUBDIVISION_LINES], GL_UNSIGNED_SHORT, (void*)0);
		}

		/// RED DOTS ///
		glBindVertexArray(VertexArrayId[BB_CONTROL_POINTS]);									// Set the first VAO
		glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[BB_CONTROL_POINTS]); 						// Set the first VBO
		glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[BB_CONTROL_POINTS], bbControl);		// Update buffer data to the current config. (with the new values from the Vertex)
		glDrawElements(GL_POINTS, NumIdcs[BB_CONTROL_POINTS], GL_UNSIGNED_SHORT, (void*)0);		// Draw the current number of vertices as points starting from offset (void*)0

		if(showBezier)
		{
			/// YELLOW CURVE ///
			glBindVertexArray(VertexArrayId[CURVE]);									// Draw Vertices
			glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[CURVE]); 						// This binds changes to the buffer
			glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[CURVE], curve);		// Update buffer data for curve
			glDrawElements(GL_LINE_LOOP, NumIdcs[CURVE], GL_UNSIGNED_SHORT, (void*)0);
		}

		if(showTraveler)
		{
			/// YELLOW DOT ///
			glBindVertexArray(VertexArrayId[TRAVELER]);									// Draw Vertices
			glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[TRAVELER]); 						// This binds changes to the buffer
			glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[TRAVELER], traveler);		// Update buffer data for curve
			glDrawArrays(GL_POINTS, 0, 1);	

			/// RED LINE ///
			glBindVertexArray(VertexArrayId[TANGENT_LINE]);									// Draw Vertices
			glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[TANGENT_LINE]); 						// This binds changes to the buffer
			glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[TANGENT_LINE], tangentLine);		// Update buffer data for curve
			glDrawElements(GL_LINE_STRIP, NumIdcs[TANGENT_LINE], GL_UNSIGNED_SHORT, (void*)0);

			/// GREEN LINE ///
			glBindVertexArray(VertexArrayId[NORMAL_LINE]);									// Draw Vertices
			glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[NORMAL_LINE]); 						// This binds changes to the buffer
			glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[NORMAL_LINE], normalLine);		// Update buffer data for curve
			glDrawElements(GL_LINE_STRIP, NumIdcs[NORMAL_LINE], GL_UNSIGNED_SHORT, (void*)0);

			/// BLUE LINE ///
			glBindVertexArray(VertexArrayId[BI_NORMAL_LINE]);									// Draw Vertices
			glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId[BI_NORMAL_LINE]); 						// This binds changes to the buffer
			glBufferSubData(GL_ARRAY_BUFFER, 0, VertexBufferSize[BI_NORMAL_LINE], binormalLine);		// Update buffer data for curve
			glDrawElements(GL_LINE_STRIP, NumIdcs[BI_NORMAL_LINE], GL_UNSIGNED_SHORT, (void*)0);
		}

		glBindVertexArray(0);
} // end of updateBufferDate function

void moveTraveler()
{
	// Walk the Path
	position++;
	position%=(segments*IndexCount);

	// Update the traveler
	traveler[0] = curve[position];

	// Update the tangent line
	point trav = traveler[0].Position;
	point tang = tangent[position].Position;

	tangentLine[0].SetCoords(trav.toArray());
	tangentLine[1].SetCoords((trav+tang).toArray());

	point norm = normal[position].Position;

	normalLine[0].SetCoords(trav.toArray());
	normalLine[1].SetCoords((trav+norm).toArray());

	point binorm = binormal[position].Position;

	binormalLine[0].SetCoords(trav.toArray());
	binormalLine[1].SetCoords((trav+binorm).toArray());
} // end of moveTraveler function

void Tangent()
{
	for(int i = 0, j = 0; i < IndexCount; i++)
	{
		int ip = (i+1)%IndexCount;
		for(float t = 0.0f; t < 1; t+=(1.0f/segments), j++)
		{
			point p0 = bbControl[i].Position;
			point p1 = Vertices[ip].Position;
			point p2 = bbControl[ip].Position;
			// 1.) Set the Initial Position(s) for the tangent line
			point tang = linearBBasis(p1-p0, p2-p1, t)*2.0f;

			float n = sqrt(pow(tang.x, 2.0f) + pow(tang.y, 2.0f) + pow(tang.z, 2.0f));
			tang = tang/n;

			tangent[j].SetCoords(tang.toArray());
		}
	}
} // end of Tangent function

void Normal()
{
	for(int j = 0; j < segments*IndexCount; j++)
	{
		// 1.) Set the Initial Position(s) for the tangent line
		point tang = tangent[j].Position;
		point bezier = curve[j].Position;
		point norm;

		norm.x = (tang.y * bezier.z) - (tang.z * bezier.y);
		norm.y = (tang.z * bezier.x) - (tang.x * bezier.z);
		norm.z = (tang.x * bezier.y) - (tang.y * bezier.x);

		float n = sqrt(pow(norm.x, 2.0f) + pow(norm.y, 2.0f) + pow(norm.z, 2.0f));
		norm = norm/n;

		normal[j].SetCoords(norm.toArray());
	}
} // end of Normal function

void Bi_Normal()
{
	for(int j = 0; j < segments*IndexCount; j++)
	{
		// 1.) Set the Initial Position(s) for the tangent line
		point tang = tangent[j].Position;
		point norm = normal[j].Position;
		point binorm;

		float d1 = sqrt(abs(pow(norm.x, 2.0f) + pow(norm.y, 2.0f) + pow(norm.z, 2.0f)));
		float d2 = sqrt(abs(pow(tang.x, 2.0f) + pow(tang.y, 2.0f) + pow(tang.z, 2.0f)));

		float nx = norm.x/d1;
		float ny = norm.y/d1;
		float nz = norm.z/d1;

		float tx = tang.x/d2;
		float ty = tang.y/d2;
		float tz = tang.z/d2;

		binorm.x = ny*tz - nz*ty;
		binorm.y = nz*tx - nx*tz;
		binorm.z = nx*ty - ny*tx;

		float n = sqrt(pow(binorm.x, 2.0f) + pow(binorm.y, 2.0f) + pow(binorm.z, 2.0f));
		binorm = binorm/n;

		binormal[j].SetCoords(binorm.toArray());
	}
} // end of Bi_Normal function

int main(void) {
	// ATTN: REFER TO https://learnopengl.com/Getting-started/Creating-a-window
	// AND https://learnopengl.com/Getting-started/Hello-Window to familiarize yourself with the initialization of a window in OpenGL

	// Initialize window
	int errorCode = initWindow();
	if (errorCode != 0)
		return errorCode;

	// ATTN: REFER TO https://learnopengl.com/Getting-started/Hello-Triangle to familiarize yourself with the graphics pipeline
	// from setting up your vertex data in vertex shaders to rendering the data on screen (everything that follows)

	// Initialize OpenGL pipeline
	initOpenGL();

	double lastTime = glfwGetTime();
	int nbFrames = 0;

	do {
		// Timing 
		double currentTime = glfwGetTime();
		nbFrames++;
		if (currentTime - lastTime >= refreshRate){ // If last prinf() was more than 1sec ago
			nbFrames = 0;
			lastTime += refreshRate;
			// std::cout << "RefreshRate: " << refreshRate << "\n";

			moveTraveler();
		}

		// Callback -> main

		// PICKING: pick vertex with cursor
		// [See mouse_Callback] (pickVertex)

		// DRAGGING: move current (picked) vertex with cursor
		if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT)) {
			if(gPickedIndex < IndexCount)
				moveVertex();
		}

		// ATTN: Project 1B, Task 2 and 4 == account for key presses to activate subdivision and hiding/showing functionality
		// for respective tasks

		// DISPLAY OPTIONS: toggle display options with key presses
		// [See key_Callback] (for subdivision and hiding/showing)

		// DRAWING the SCENE
		renderScene();

	} // Check if the ESC key was pressed or the window was closed
	while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
	glfwWindowShouldClose(window) == 0);

	cleanup();

	return 0;
} // end of main