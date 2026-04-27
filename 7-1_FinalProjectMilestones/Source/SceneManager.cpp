///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_TextureOverlayValueName = "overlayTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
	const char* g_UseTextureOverlayName = "bUseTextureOverlay";
	
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
	
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "/0";
		m_textureIDs[i].ID = -1;
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;

	DestroyGLTextures();
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetShaderTextureOverlay()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTextureOverlay(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		if (textureTag.size() > 0)
		{
			m_pShaderManager->setIntValue(g_UseTextureOverlayName, true);

			int textureID = -1;
			textureID = FindTextureSlot(textureTag);
			m_pShaderManager->setSampler2DValue(g_TextureOverlayValueName, textureID);
		}
		else
		{
			m_pShaderManager->setIntValue(g_UseTextureOverlayName, false);
		}
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

 /***********************************************************
  *  LoadSceneTextures()
  *
  *  This method is used for preparing the 3D scene by loading
  *  the shapes, textures in memory to support the 3D scene
  *  rendering
  ***********************************************************/
void SceneManager::LoadSceneTextures()
{
	/*** STUDENTS - add the code BELOW for loading the textures that ***/
	/*** will be used for mapping to objects in the 3D scene. Up to  ***/
	/*** 16 textures can be loaded per scene. Refer to the code in   ***/
	/*** the OpenGL Sample for help.                                 ***/

	bool bReturn = false;

	// Texture for the center area rug 
	bReturn = CreateGLTexture(
		"textures/center_carpet.jpg",
		"carpet");

	// Texture for wood floor
	bReturn = CreateGLTexture(
		"textures/wood_floor_worn_diff_4k.jpg",
		"wood_floor");
	
	// Texture that can be used for both mattresses
	bReturn = CreateGLTexture(
		"textures/curly_teddy_natural_diff_4k.jpg",
		"matress");

	// texture for the matress sides
	bReturn = CreateGLTexture(
		"textures/matress_side.jpg",
		"matress_side");
	
	// Texture for Bingos blanket
	bReturn = CreateGLTexture(
		"textures/blanket_texture_7_8.jpg",
		"left_blanket");

	// Texture for bed post toppers
	bReturn = CreateGLTexture(
		"textures/brass.jpg",
		"brass");

	// Texture for bed post texture
	bReturn = CreateGLTexture(
		"textures/post.jpg",
		"bed_post");

	// Texture for the back wall
	bReturn = CreateGLTexture(
		"textures/room_back_wall.png",
		"room_back_wall");

	// Texture for wool blanket
	bReturn = CreateGLTexture(
		"textures/wool_boucle_diff_4k.jpg",
		"wool_blanket");
	
	// Texture for side of the blanket
	bReturn = CreateGLTexture(
		"textures/bluey_blanket_side.jpg",
		"wool_blanket_side");

	// Texture for head and foot boards
	bReturn = CreateGLTexture(
		"textures/rosewood_veneer.jpg",
		"head_foot_boards");

	// Texture for head and foot boards
	bReturn = CreateGLTexture(
		"textures/sky.jpg",
		"sky");


	// Texture for head and foot boards
	bReturn = CreateGLTexture(
		"textures/moon_2k.jpg",
		"moon");

	bReturn = CreateGLTexture(
		"textures/bandit_body.jpg",
		"bandit_body");
	
	// after the texture image data is loaded into memory, the
	// loaded textures need to be bound to texture slots - there
	// are a total of 16 available slots for scene textures
	BindGLTextures();
}

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method is used for configuring the various material
 *  settings for all of the objects within the 3D scene.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// Material for metal objects
	OBJECT_MATERIAL metalMaterial;
	metalMaterial.diffuseColor = glm::vec3(0.2f, 0.2f, 0.2f);
	metalMaterial.specularColor = glm::vec3(0.9f, 0.9f, 0.9f);
	metalMaterial.shininess = 80.0;
	metalMaterial.tag = "metal";

	m_objectMaterials.push_back(metalMaterial);

	// Material used for the wood floor and bed posts
	OBJECT_MATERIAL woodMaterial;
	woodMaterial.diffuseColor = glm::vec3(0.1f, 0.1f, 0.1f);
	woodMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);
	woodMaterial.shininess = 10.0;
	woodMaterial.tag = "wood";

	m_objectMaterials.push_back(woodMaterial);

	// Material used for the carpet and other material not meant to have a glare
	OBJECT_MATERIAL backdropMaterial;
	backdropMaterial.diffuseColor = glm::vec3(0.05f, 0.05f, 0.05f);
	backdropMaterial.specularColor = glm::vec3(0.0f, 0.0f, 0.0f);
	backdropMaterial.shininess = .02;
	backdropMaterial.tag = "backdrop";

	m_objectMaterials.push_back(backdropMaterial);

	// Material used for blankets
	OBJECT_MATERIAL blanketMaterial;
	blanketMaterial.diffuseColor = glm::vec3(0.2f, 0.2f, 0.2f);
	blanketMaterial.specularColor = glm::vec3(0.0f, 0.0f, 0.0f);
	blanketMaterial.shininess = 0.02;
	blanketMaterial.tag = "blanket";

	m_objectMaterials.push_back(blanketMaterial);
	
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is called to add and configure the light
 *  sources for the 3D scene.  There are up to 4 light sources.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{

	// this line of code is NEEDED for telling the shaders to render 
	// the 3D scene with custom lighting - to use the default rendered 
	// lighting then comment out the following line
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// directional light to emulate room light coming into scene
	m_pShaderManager->setVec3Value("directionalLight.direction", 0.0f, 10.0f, 20.0f);
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.3f, 0.3f, 0.3f);
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setVec3Value("directionalLight.specular", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setBoolValue("directionalLight.bActive", true);
	
	// first point light over bed
	m_pShaderManager->setVec3Value("pointLights[0].position", -7.0f, 10.0f, -5.0f);
	m_pShaderManager->setVec3Value("pointLights[0].ambient", 0.05f, 0.05f, 0.05f);
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", 4.0f, 4.0f, 4.0f);
	m_pShaderManager->setVec3Value("pointLights[0].specular", 4.0f, 4.0f, 4.0f);
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);

	// Second point light over bed
	m_pShaderManager->setVec3Value("pointLights[1].position", 18.0f, 10.0f, -5.0f);
	m_pShaderManager->setVec3Value("pointLights[1].ambient", 0.05f, 0.05f, 0.05f);
	m_pShaderManager->setVec3Value("pointLights[1].diffuse", 4.0f, 4.0f, 4.0f);
	m_pShaderManager->setVec3Value("pointLights[1].specular", 4.0f, 4.0f, 4.0f);
	m_pShaderManager->setBoolValue("pointLights[1].bActive", true);

	// Spotlight - this can be toggled by pressing F and G 
	m_pShaderManager->setVec3Value("spotLight.ambient", 1.0f, 1.0f, 1.0f);
	m_pShaderManager->setVec3Value("spotLight.diffuse", 1.5f, 1.5f, 1.5f);
	m_pShaderManager->setVec3Value("spotLight.specular", 1.0f, 1.0f, 1.0f);
	m_pShaderManager->setFloatValue("spotLight.constant", 1.0f);
	m_pShaderManager->setFloatValue("spotLight.linear", 0.09f);
	m_pShaderManager->setFloatValue("spotLight.quadratic", 0.032f);
	m_pShaderManager->setFloatValue("spotLight.cutOff", glm::cos(glm::radians(22.5f)));
	m_pShaderManager->setFloatValue("spotLight.outerCutOff",glm::cos(glm::radians(28.0f)));
	m_pShaderManager->setBoolValue("spotLight.bActive", true);
	
}


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// load the texture image files for the textures applied
	// to objects in the 3D scene
	std::cout << "Loading Textures....\n";
	LoadSceneTextures();
	
	// define the materials that will be used for the objects
	// in the 3D scene
	DefineObjectMaterials();

	// add and defile the light sources for the 3D scene
	SetupSceneLights();
	
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D 
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// Rendering the objects to the scene
	RenderStarPlane();
	RenderMoon();
	RenderBingoBed();
	RenderBlueyBed();
	RenderFloor();
	RenderCarpet();
	RenderPatrialLeftWall();
	RenderBackWall();
	RenderShelf();
	//RenderBandit();

}

/************************************************************
*	RenderStarPlane()
*	
*	This method is called to render the bottom plane.
 ***********************************************************/
void SceneManager::RenderStarPlane() {
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/

	/********************************/
	// The star canvas back
	/********************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(60.0f, 1.0f, 60.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 30.0f, -25.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("backdrop");

	// Setting the material for lighting
	SetShaderTexture("sky");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();

	/********************************/
	// The star canvas on right
	/********************************/
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(60.0f, 30.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	
	/********************************/
	// The star canvas on left
	/********************************/
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-60.0f, 30.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();

	/********************************/
	// The star canvas on bottom
	/********************************/
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, -30.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();

	/********************************/
	// The star canvas on top
	/********************************/
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 60.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
}

/************************************************************
*	RenderMoon()
*	This is an extra bit that I added for some ambiance
*	This method is called to render the shape for the moon 
*	object.
 ***********************************************************/
void SceneManager::RenderMoon() {
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(8.0f, 8.0f, 8.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(40.0f, 50.0f, -10.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	
	// Setting the material for lighting
	SetShaderTexture("moon");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

}

/************************************************************
*	RenderBingoBed()
* 
*	This method is called to render the shapes for Bingos bed
*	object.
 ***********************************************************/
void SceneManager::RenderBingoBed() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/****************************************************************
	/ Draw Bed Post - Head Left -
	/****************************************************************/
	scaleXYZ = glm::vec3(1.0f, 6.0f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 3.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	
	// Setting the material for lighting
	SetShaderMaterial("wood");
	
	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();


	/****************************************************************
	/ Draw Bed Post Topper - Head Left -
	/****************************************************************/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 6.8f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");
	
	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");
	
	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Bed Post - Head Right -
	/****************************************************************/
	// set the XYZ rotation for the mesh
	scaleXYZ = glm::vec3(1.0f, 6.0f, 1.0f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 3.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");
	
	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Bed Post Topper - Head Left -
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 6.8f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");
	
	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");
	
	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Bed Post - Foot Right -
	/****************************************************************/
	scaleXYZ = glm::vec3(1.0f, 4.0f, 1.0f);
	
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 2.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");
	
	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Post Topper - Foot Right -
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 4.8f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");
	
	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 4.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.0f, 4.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Bed Post - Foot Left -
	/****************************************************************/
	scaleXYZ = glm::vec3(1.0f, 4.0f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 2.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	// Draw Post Topper - Foot Left -
	/****************************************************************/
	
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 4.8f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");
	
	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 4.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, 
		XrotationDegrees, 
		YrotationDegrees, 
		ZrotationDegrees, 
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-12.0f, 4.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ, 
		XrotationDegrees, 
		YrotationDegrees, 
		ZrotationDegrees, 
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Matress
	/****************************************************************/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(7.0f, 2.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-9.0f, 3.0f, 0.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the texture to the mesh
	SetShaderTexture("matress");
	
	// Set top and bottom of the matress
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_bottom);
	
	// Set the texture scale for the matress side
	SetTextureUVScale(3.0, 1.5);
	
	// set the texture for the matress sides
	SetShaderTexture("matress_side");

	// Drawing the meshes for the sides
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_right);
	
	// resetting the texture scale
	SetTextureUVScale(1.0, 1.0);
	
	/****************************************************************
	/ Draw Blanket
	/****************************************************************/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(7.0f, 0.1f, 8.0f);
	
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-9.0f, 4.05f, 1.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("blanket");
	
	// Setting the texture to the 
	SetShaderTexture("left_blanket");
	
	// draw the mesh top and bottom
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_bottom);

	// Set up texture and scale for the mesh sides
	SetTextureUVScale(1.0, 1.0);
	SetShaderTexture("wool_blanket_side");

	// draw the mesh sides
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_right);

	/****************************************************************
	/ Draw Head Board
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(5.0f, 3.0f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-9.0f, 3.50f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("head_foot_boards");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Foot Board
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(5.0f, 1.5f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-9.0f, 3.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("head_foot_boards");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
}

/************************************************************
*	RenderBedTwo()
*
*	This method is called to render the shapes for Blueys
*	bed object.
 ***********************************************************/
void SceneManager::RenderBlueyBed() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/****************************************************************
	/ Draw Bed Post  - Head Left -
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.0f, 6.0f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 3.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Bed Post  - Head Right -
	/****************************************************************/

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(18.0f, 3.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Bed Post  - Foot Right -
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.0f, 4.0f, 1.0f);

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 2.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");


	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Bed Post  - Foot Right -
	/****************************************************************/

	positionXYZ = glm::vec3(18.0f, 2.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Bed Post Topper - Foot Left -
	/****************************************************************/
	
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 4.8f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");

	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 4.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 4.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Bed Post Topper - Foot Right -
	/****************************************************************/
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(18.0f, 4.8f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
		SetTransformations(scaleXYZ, 
		XrotationDegrees, 
		YrotationDegrees, 
		ZrotationDegrees, 
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");

	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(18.0f, 4.0f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	
	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(18.0f, 4.5f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Bed Post Topper - Head Left -
	/****************************************************************/
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 6.8f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");

	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Bed Post Topper - Head Right -
	/****************************************************************/
	scaleXYZ = glm::vec3(0.6f, 0.6f, 0.6f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(18.0f, 6.8f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("metal");

	// setting the object texture
	SetShaderTexture("brass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawSphereMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.375f, 0.5f, 0.375f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(18.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 0.25f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(18.0f, 6.0f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();

	/****************************************************************
	/ Draw Bed Mattress
	/****************************************************************/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(7.0f, 2.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(15.0f, 3.0f, 0.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Draw the matress sides 
	SetShaderTexture("matress_side");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_right);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Bed Blanket
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(7.0f, 0.1f, 8.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(15.0f, 4.05f, 1.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderMaterial("blanket");
	
	SetShaderTexture("wool_blanket");

	// draw the mesh with transformation values
	SetTextureUVScale(1.5, 2.0);

	// Draw the sides of the blanket
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_top);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_bottom);
	
	// Resetting the texture scale 
	SetTextureUVScale(1.0, 1.0);

	// Setup and draw the blanket sides
	SetShaderTexture("wool_blanket_side");
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_back);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_front);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_left);
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_right);

	/****************************************************************
	/ Draw Head Board
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(5.0f, 3.0f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(15.0f, 3.50f, -5.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("head_foot_boards");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************
	/ Draw Foot Board
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(5.0f, 1.75f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(15.0f, 2.75f, 6.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("head_foot_boards");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
}

/************************************************************
*	RenderFloor()
*
*	This method is called to render the shapes for the floor
*	object.
 ***********************************************************/
void SceneManager::RenderFloor() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/****************************************************************
	/ Draw Bed Post  - Head Left -
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(40.0f, 0.5f, 20.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, -0.25f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the texture to the mesh
	SetShaderTexture("wood_floor");

	// Setting the material for lighting
	SetShaderMaterial("wood");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
}

/************************************************************
*	RenderPatrialLeftWall()
*
*	This method is called to render the shapes for the left  
*	wall object.
 ***********************************************************/
void SceneManager::RenderPatrialLeftWall() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;


	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.5f, 30.0f, 12.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-20.0f, 14.5f, -4.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	
	// Setting the material for lighting
	SetShaderMaterial("backdrop");

	SetShaderTexture("room_back_wall");

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
	
}

/************************************************************
*	RenderBackWall()
*
*	This method is called to render the shapes for the back
*	wall object. 
 ***********************************************************/
void SceneManager::RenderBackWall() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(40.0f, 30.0f, 0.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 14.5f, -10.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("backdrop");

	SetShaderTexture("room_back_wall");
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
}

/************************************************************
*	RenderBandit() 
*
*	This method is called to render the shapes for the 
*	Bandit object. 
*	!! This object was not complete so rendereing was 
	commented out !!
 ***********************************************************/
void SceneManager::RenderBandit() {
	// Render on future build
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/****************************************************************
	/ Draw main Body
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(2.0f, 10.0f, 3.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-9.0f, 4.5f, 3.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bandit_body");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
}

/************************************************************
*	RenderChilli() 
*
*	This method is called to render the shapes for the Chilli
*	object. 
 ***********************************************************/
void SceneManager::RenderChilli() {
	// Render on future build
}

/************************************************************
*	RenderShelf()
*
*	This method is called to render the shapes for the 
*	right wall object. 
 ***********************************************************/
void SceneManager::RenderShelf() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;


	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(40.0f, 0.5f, 2.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 12.0f, -8.75f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	
	// Setting the material for lighting
	SetShaderMaterial("wood");

	SetShaderTexture("bed_post");
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(40.0f, 1.25f, 1.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 11.5f, -9.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	
	// Setting the material for lighting
	SetShaderMaterial("wood");

	// Setting the material for lighting
	SetShaderTexture("bed_post");
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
}

/************************************************************
*	RenderCeiling()
*
*	This method is called to render the shapes for the ceiling
*	object. 
 ***********************************************************/
void SceneManager::RenderCeiling() {
	// Render on future build
}

/************************************************************
*	RenderCarpet()
*
*	This method is called to render the shapes needed for the 
*	carpet object. 
 ***********************************************************/
void SceneManager::RenderCarpet() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/****************************************************************
	/ Main Larger Center Rug 
	/****************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(5.0f, .10f, 5.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(2.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Setting the texture to the mesh
	SetShaderTexture("carpet");

	// Setting the material for lighting
	SetShaderMaterial("backdrop");
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
}