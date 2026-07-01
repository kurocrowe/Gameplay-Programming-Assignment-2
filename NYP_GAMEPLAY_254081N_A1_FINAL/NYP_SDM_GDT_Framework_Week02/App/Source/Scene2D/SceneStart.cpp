/**
 CScene2D
 @brief A class which manages the 2D game scene
 By: Toh Da Jun
 Date: Mar 2020
 */
#include "SceneStart.h"
#include <iostream>
using namespace std;

// Include Shader Manager
#include "RenderControl\ShaderManager.h"
// Include ImageLoader
#include "System\ImageLoader.h"

// Include the MeshBuilder so we can create 2D Quad Mesh for rendering
#include "Primitives/MeshBuilder.h"
#include "System\filesystem.h"
#include "../Application.h"
#include "Scene2D.h"
/**
 @brief Constructor This constructor has protected access modifier as this class will be a Singleton
 */
SceneStart::SceneStart(void)
	:
	pKeyboardController(NULL)
	, pMouseController(NULL)
{
	vec2Position = glm::vec2(400,400);
}

/**
 @brief Destructor
 */
SceneStart::~SceneStart(void)
{
	if (pMouseController)
	{
		// We won't delete this since it was created elsewhere
		pMouseController = NULL;
	}

	if (pKeyboardController)
	{
		// We won't delete this since it was created elsewhere
		pKeyboardController = NULL;
	}



	// Clear out all the shaders
	//CShaderManager::GetInstance()->Destroy();
}

/**
@brief Init Initialise this instance
*/
bool SceneStart::Init(void)
{



	// Store the keyboard controller singleton instance here
	pKeyboardController = CKeyboardController::GetInstance();
	// Store the mouse controller singleton instance here
	pMouseController = CMouseController::GetInstance();

	// Store the keyboard controller singleton instance here
	pKeyboardController = CKeyboardController::GetInstance();
	// Reset all keys since we are starting a new game
	pKeyboardController->Reset();
	// Store the mouse controller singleton instance here
	pMouseController = CMouseController::GetInstance();

	// Get the handler to the CSettings instance
	pSettings = CSettings::GetInstance();

	

	// Set up the projection matrix
	projection = glm::ortho(0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f),
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f),
		-1.0f, 1.0f);

	// Generate the VAO
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	// Load the player texture 
	iTextureID = CImageLoader::GetInstance()->LoadTextureGetID("Image/start.tga", true);
	if (iTextureID == 0)
	{
		cout << "Unable to load Image/start.tga" << endl;
		return false;
	}

	//CS: Create the Quad Mesh using the mesh builder
	p2DMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);

	//CS: Init the colour to white
	vec4ColourTint = glm::vec4(1.0, 1.0, 1.0, 1.0);


	return true;
}

/**
 @brief Update Update this instance
 @param dElapsedTime A const double variable containing the elapsed time since the last frame
 @return A bool variable to indicate this method successfully completed its tasks
 */
bool SceneStart::Update(const double dElapsedTime)
{

	if (CMouseController::GetInstance()->GetMousePositionX()<500&& CMouseController::GetInstance()->GetMousePositionY() < 500&& CMouseController::GetInstance()->IsButtonPressed(CMouseController::BUTTON_TYPE::LMB)==true){
		Application::GetInstance()->start= true;
		
		cout << "Started\n";
		cout << CMouseController::GetInstance()->GetMousePositionX() << " " << CMouseController::GetInstance()->GetMousePositionY() << endl;

	}
	return true;
}

/**
 @brief PreRender Set up the OpenGL display environment before rendering
 */
void SceneStart::PreRender(void)
{
	// Reset the OpenGL rendering environment
	glLoadIdentity();

	// Clear the screen and buffer
	glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	// Enable 2D texture rendering
	glEnable(GL_TEXTURE_2D);
}

/**
 @brief Render Render this instance
 */
void SceneStart::Render(void)
{
	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(vec2Position, 0.0f));

	model = glm::scale(model, glm::vec3(200.0f, 200.0f, 1.0f));

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();
}

/**
 @brief PostRender Set up the OpenGL display environment after rendering.
 */
void SceneStart::PostRender(void)
{
}