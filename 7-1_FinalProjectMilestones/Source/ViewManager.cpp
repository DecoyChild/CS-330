///////////////////////////////////////////////////////////////////////////////
// viewmanager.cpp
// ============
// manage the viewing of 3D objects within the viewport - camera, projection
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "ViewManager.h"

// GLM Math Header inclusions
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>    


// declaration of the global variables and defines
namespace
{
	// Variables for window width and height
	const int WINDOW_WIDTH = 1000;
	const int WINDOW_HEIGHT = 800;
	const char* g_ViewName = "view";
	const char* g_ProjectionName = "projection";

	// camera object used for viewing and interacting with
	// the 3D scene
	Camera* g_pCamera = nullptr;

	// these variables are used for mouse movement processing
	float gLastX = WINDOW_WIDTH / 2.0f;
	float gLastY = WINDOW_HEIGHT / 2.0f;
	bool gFirstMouse = true;

	// time between current frame and last frame
	float gDeltaTime = 0.0f; 
	float gLastFrame = 0.0f;

	// the following variable is false when orthographic projection
	// is off and true when it is on
	bool bOrthographicProjection = false;
	
	bool spotlight = false;
}

/***********************************************************
 *  ViewManager()
 *
 *  The constructor for the class
 ***********************************************************/
ViewManager::ViewManager(
	ShaderManager *pShaderManager)
{
	// initialize the member variables
	m_pShaderManager = pShaderManager;
	m_pWindow = NULL;
	g_pCamera = new Camera();
	// default camera view parameters
	g_pCamera->Position = glm::vec3(0.0f, 10.0f, 30.0f);
	g_pCamera->Front = glm::vec3(0.0f, -0.5f, -2.0f);
	g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
	g_pCamera->Zoom = 80;
	g_pCamera->MovementSpeed = 20;
}

/***********************************************************
 *  ~ViewManager()
 *
 *  The destructor for the class
 ***********************************************************/
ViewManager::~ViewManager()
{
	// free up allocated memory
	m_pShaderManager = NULL;
	m_pWindow = NULL;
	if (NULL != g_pCamera)
	{
		delete g_pCamera;
		g_pCamera = NULL;
	}
}

/***********************************************************
 *  CreateDisplayWindow()
 *
 *  This method is used to create the main display window.
 ***********************************************************/
GLFWwindow* ViewManager::CreateDisplayWindow(const char* windowTitle)
{
	GLFWwindow* window = nullptr;

	// try to create the displayed OpenGL window
	window = glfwCreateWindow(
		WINDOW_WIDTH,
		WINDOW_HEIGHT,
		windowTitle,
		NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return NULL;
	}
	glfwMakeContextCurrent(window);

	// tell GLFW to capture all mouse events
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	// this callback is used to receive mouse moving events
	glfwSetCursorPosCallback(window, &ViewManager::Mouse_Position_Callback);

	// Call back for the mouse scroll wheel
	glfwSetScrollCallback(window, scroll_callback);

	// enable blending for supporting tranparent rendering
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	m_pWindow = window;

	return(window);
}

/***********************************************************
 *  Mouse_Position_Callback()
 *
 *  This method is automatically called from GLFW whenever
 *  the mouse is moved within the active GLFW display window.
 ***********************************************************/
void ViewManager::Mouse_Position_Callback(GLFWwindow* window, double xMousePos, double yMousePos)
{
	// when the first mouse move event is received, this needs to be recorded so that
	// all subsequent mouse moves can correctly calculate the X position offset and Y
	// position offset for proper operation
	if (gFirstMouse)
	{
		gLastX = xMousePos;
		gLastY = yMousePos;
		gFirstMouse = false;
	}

	// calculate the X offset and Y offset values for moving the 3D camera accordingly
	float xOffset = xMousePos - gLastX;
	float yOffset = gLastY - yMousePos; // reversed since y-coordinates go from bottom to top

	// set the current positions into the last position variables
	gLastX = xMousePos;
	gLastY = yMousePos;

	// move the 3D camera according to the calculated offsets
	g_pCamera->ProcessMouseMovement(xOffset, yOffset);
}

/***********************************************************
 *  ProcessKeyboardEvents()
 *
 *  This method is called to process any keyboard events
 *  that may be waiting in the event queue.
 ***********************************************************/
void ViewManager::ProcessKeyboardEvents()
{
	// close the window if the escape key has been pressed
	if (glfwGetKey(m_pWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(m_pWindow, true);
	}

	// process camera zooming in and out
	if (glfwGetKey(m_pWindow, GLFW_KEY_W) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(FORWARD, gDeltaTime);
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_S) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(BACKWARD, gDeltaTime);
	}

	// process camera panning left and right
	if (glfwGetKey(m_pWindow, GLFW_KEY_A) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(LEFT, gDeltaTime);
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_D) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(RIGHT, gDeltaTime);
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_Q) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(UP, gDeltaTime);
	}
	if (glfwGetKey(m_pWindow, GLFW_KEY_E) == GLFW_PRESS)
	{
		g_pCamera->ProcessKeyboard(DOWN, gDeltaTime);
	}

	/********
	 *   Change between othro and perspective views
	 ********/
	// Front Ortho view
	if (glfwGetKey(m_pWindow, GLFW_KEY_1) == GLFW_PRESS)
	{
		// change to a multi-view orthographic projection
		bOrthographicProjection = true;
		
		// Set the camera settings for the front view
		g_pCamera->Position = glm::vec3(-25.0f, -2.0f, 30.0f);
		g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
		g_pCamera->Front = glm::vec3(0.0f, 0.0f, -1.0f);
	}

	// Side Ortho view
	if (glfwGetKey(m_pWindow, GLFW_KEY_2) == GLFW_PRESS)
	{
		// change to a multi-view orthographic projection
		bOrthographicProjection = true;

		// Set the camera settings for the side view
		g_pCamera->Position = glm::vec3(25.0f, -4.0f, 30.0f);
		g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
		g_pCamera->Front = glm::vec3(-1.0f, 0.0f, 0.0f);
	}

	// Top Ortho view
	if (glfwGetKey(m_pWindow, GLFW_KEY_3) == GLFW_PRESS)
	{
		// change to a multi-view orthographic projection
		bOrthographicProjection = true;

		// Set the camera settings for the top view 
		g_pCamera->Position = glm::vec3(-25.0f, 30.0f, 20.0f);
		g_pCamera->Up = glm::vec3(0.0f, 0.0f, -1.0f);
		g_pCamera->Front = glm::vec3(0.0f, -1.0f, 0.0f);
	}

	// Set the view to perspective 
	if (glfwGetKey(m_pWindow, GLFW_KEY_4) == GLFW_PRESS)
	{
		// change to perspective projection
		bOrthographicProjection = false;

		// Set the camera settings for perspective view
		g_pCamera->Position = glm::vec3(0.0f, 15.0f, 30.0f);
		g_pCamera->Front = glm::vec3(0.0f, -0.5f, -2.0f);
		g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
		
	}

	// Toggles the spotlight on and turns down the room lights for a 
	// flashlight effect
	if (glfwGetKey(m_pWindow, GLFW_KEY_F) == GLFW_PRESS) {
		// Turns on the spotlight by increasing the ambient light
		m_pShaderManager->setVec3Value("spotLight.ambient", 4.0f, 4.0f, 4.25f);

		// Bring down the pointlights and reduce the ambient light of the room light
		m_pShaderManager->setVec3Value("directionalLight.ambient", 0.05f, 0.05f, 0.05f);
		m_pShaderManager->setBoolValue("pointLights[0].bActive", false);
		m_pShaderManager->setBoolValue("pointLights[1].bActive", false);
	}

	// Toggles the spotlight off to bring the room back to standard lighting
	if (glfwGetKey(m_pWindow, GLFW_KEY_G) == GLFW_PRESS) {

		// Turns off the spotlight by reducing the ambient light to zero
		m_pShaderManager->setVec3Value("spotLight.ambient", 0.0f, 0.0f, 0.0f);

		// bring the room lighting back to the original state
		m_pShaderManager->setVec3Value("directionalLight.ambient", 0.3f, 0.3f, 0.3f);
		m_pShaderManager->setBoolValue("pointLights[0].bActive", true);
		m_pShaderManager->setBoolValue("pointLights[1].bActive", true);
	}

}

/***********************************************************
 *  scroll_callback()
 *
 *  This method is used to adjust the camera movement speed
 *  based on the mouse scroll wheel.
 *  Scroll UP	= Increase the mouse movement speed
 *  Scroll DOWN	= Decrease the camera movement speed
 ***********************************************************/
void ViewManager::scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {

	// Capture the current movement speed (dereference the pointer)
	double currentSpeed = (*g_pCamera).MovementSpeed;

	// adjust the speed based on the input.
	// Only adjusting based on Y Axis

	currentSpeed += yoffset;

	/* Preventing the camera movement speed to become negative
	 * which would move the camera in the opposite direction.
	 */
	if (currentSpeed <= 0) {
		currentSpeed = 0.1;
	}
	else if (currentSpeed > 50.0) {
		currentSpeed = 50.0;
	}

	// assign the movement speed to the camera opject.
	g_pCamera->MovementSpeed = currentSpeed;

}

/***********************************************************
 *  PrepareSceneView()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void ViewManager::PrepareSceneView()
{
	glm::mat4 view;
	glm::mat4 projection;

	// per-frame timing
	float currentFrame = glfwGetTime();
	gDeltaTime = currentFrame - gLastFrame;
	gLastFrame = currentFrame;

	// process any keyboard events that may be waiting in the 
	// event queue
	ProcessKeyboardEvents();

	// get the current view matrix from the camera
	view = g_pCamera->GetViewMatrix();

	// Copied from project sample 
	// Toggle between Orthographic and Perspective views based on bool 
	if (bOrthographicProjection == false) {
		// define the current projection matrix
		projection = glm::perspective(glm::radians(g_pCamera->Zoom), (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT, 0.1f, 100.0f);
	}
	else {

		// Orthographic view
		double scale = 0.0;
		if (WINDOW_WIDTH > WINDOW_HEIGHT)
		{
			scale = (double)WINDOW_HEIGHT / (double)WINDOW_WIDTH;
			projection = glm::ortho(0.0f, 50.0f, 0.0f * (float)scale, 50.0f * (float)scale, 0.1f, 100.0f);
		}
		else if (WINDOW_WIDTH < WINDOW_HEIGHT)
		{
			scale = (double)WINDOW_WIDTH / (double)WINDOW_HEIGHT;
			projection = glm::ortho(0.0f * (float)scale, 50.0f * (float)scale, 0.0f, 50.0f, 0.1f, 100.0f);
		}
		else
		{
			projection = glm::ortho(0.0f, 50.0f, 0.0f, 50.0f, 0.1f, 100.0f);
		}
	}
	// if the shader manager object is valid
	if (NULL != m_pShaderManager)
	{
		
		// set the view matrix into the shader for proper rendering
		m_pShaderManager->setMat4Value(g_ViewName, view);
		// set the view matrix into the shader for proper rendering
		m_pShaderManager->setMat4Value(g_ProjectionName, projection);
		// set the view position of the camera into the shader for proper rendering
		m_pShaderManager->setVec3Value("viewPosition", g_pCamera->Position);

		// Setting the spotlight position based on the camera posotion
		m_pShaderManager->setVec3Value("spotLight.position", g_pCamera->Position);
		m_pShaderManager->setVec3Value("spotLight.direction", g_pCamera->Front);

	}
}