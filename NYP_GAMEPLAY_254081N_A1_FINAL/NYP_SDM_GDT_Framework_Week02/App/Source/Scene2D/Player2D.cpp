/**
 Player2D
 @brief A class representing the player object
 By: Toh Da Jun
 Date: Mar 2020
 */

#include "Player2D.h"

#include <iostream>
using namespace std;

// Include Shader Manager
#include "RenderControl\ShaderManager.h"

// Include ImageLoader
#include "System\ImageLoader.h"

// Include MeshBuilder and CollisionManager
#include "Primitives/MeshBuilder.h"
#include "Primitives/CollisionManager.h"

// Include ImGui for inventory window
#include "GUI/imgui.h"
#include "../Application.h"



/**
 @brief Constructor This constructor has protected access modifier as this class will be a Singleton
 */
CPlayer2D::CPlayer2D(void)
	: pMap2D(NULL)
	, pKeyboardController(NULL)
	, pMouseController(NULL)
	, pInventoryManager(NULL)
	, pInventoryItem(NULL)
{
	vec2Position = glm::vec2(0);
}

/**
 @brief Destructor This destructor has protected access modifier as this class will be a Singleton
 */
CPlayer2D::~CPlayer2D(void)
{
	pInventoryItem = NULL;
	pInventoryManager = NULL;

	pMouseController = NULL;
	pKeyboardController = NULL;
	pMap2D = NULL;

	glDeleteVertexArrays(1, &VAO);
}

/**
 @brief Initialise this instance
 */
bool CPlayer2D::Init(void)
{
	pKeyboardController = CKeyboardController::GetInstance();
	pKeyboardController->Reset();

	pMouseController = CMouseController::GetInstance();

	pSettings = CSettings::GetInstance();

	pMap2D = CMap2D::GetInstance();

	unsigned int uiRow = -1;
	unsigned int uiCol = -1;

	if (pMap2D->FindValue(200, uiRow, uiCol) == false)
		return false;

	pMap2D->SetMapInfo(uiRow, uiCol, 0);

	int maxRows =
		pSettings->cSimpleIniA.GetIntValue(
			"NumTiles",
			"NUM_TILES_YAXIS",
			24
		);

	vec2Position = glm::vec2(
		uiCol * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x,
		(maxRows - 1 - uiRow) * pMap2D->GetTileSize().y + pMap2D->GetTileHalfSize().y
	);

	vec2MovementVelocity = glm::vec2(1, 1);

	projection = glm::ortho(
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f),
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f),
		-1.0f,
		1.0f
	);

	// Generate the VAO
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	// Load the player texture 
	iTextureID = CImageLoader::GetInstance()->LoadTextureGetID("Image/fighter.png", true);
	if (iTextureID == 0)
	{
		cout << "Unable to load Image/fighter.png" << endl;
		return false;
	}
	fighter = CMeshBuilder::GenerateSpriteAnimation(
		10,    // rows
		10,    // columns
		1.0f,  // tile width
		1.0f   // tile height
	);


	fighter = CMeshBuilder::GenerateSpriteAnimation(
		10,  // rows
		12,  // columns
		1.0f,
		1.0f
	);

	if (fighter == nullptr)
		return false;

	fighter->AddSequeneAnimation(
		"idle", 6,
		0, 1, 2, 3, 4, 5
	);

	fighter->AddSequeneAnimation(
		"walk", 8,
		12, 13, 14, 15, 16, 17, 18, 19
	);
	fighter->AddSequeneAnimation(
		"jump", 10,
		36, 37, 38, 39, 40, 41, 42, 43, 44, 45
	);
	fighter->AddSequeneAnimation(
		"punch", 6,
		48, 49, 50, 51, 52, 53
	);

	fighter->PlayAnimation("idle", -1, 0.8f);
	
	//CS: Init the colour to white
	vec4ColourTint = glm::vec4(1.0, 1.0, 1.0, 1.0);

	// Get the handler to the CInventoryManager instance
	pInventoryManager = CInventoryManager::GetInstance();
	
	cPhysics2D.Init();
	cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::IDLE);
	cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);

	return true;
}

/**
 @brief Reset this instance
 */
bool CPlayer2D::Reset()
{
	unsigned int uiRow = -1;
	unsigned int uiCol = -1;

	if (pMap2D->FindValue(200, uiRow, uiCol) == false)
		return false;

	pMap2D->SetMapInfo(uiRow, uiCol, 0);

	vec2Position = glm::vec2(
		uiCol * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x,
		uiRow * pMap2D->GetTileSize().y + pMap2D->GetTileHalfSize().y
	);

	cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::IDLE);
	cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);
	fighter->PlayAnimation("idle", -1, 0.8f);
	vec4ColourTint = glm::vec4(1.0, 1.0, 1.0, 1.0);

	return true;
}

void CPlayer2D::PlayPunch(void)
{
	fPunchTimer = 0.25f;
	fighter->PlayAnimation("punch", 1, 0.12f);
}

/**
 @brief Update this instance
 */
bool CPlayer2D::Update(const double dElapsedTime)
{
	if (!active)
		return false;
	if (fKnockbackTimer <= 0.0f)
		vec2MovementVelocity = glm::vec2(0.0f);
	else
		vec2MovementVelocity.y = 0.0f;

	if (pKeyboardController->IsKeyPressed(GLFW_KEY_I))
	{
		bShowInventory = !bShowInventory;
	}

	if (bPhantom)
	{
		fPhantomTimer -= (float)dElapsedTime;
		vec4ColourTint = glm::vec4(1, 1, 1, 0.3f);

		if (fPhantomTimer <= 0.0f)
		{
			bPhantom = false;
			vec4ColourTint = glm::vec4(1.0f);
		}
	}
	else
	{
		vec4ColourTint = glm::vec4(1.0f);
	}

	if (bGrappling)
	{
		cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::IDLE);
		cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);

		glm::vec2 dir = vec2GrappleTarget - vec2Position;
		float dist = glm::length(dir);

		if (dist < 20.0f)
		{
			bGrappling = false;
			vec2MovementVelocity = glm::vec2(0.0f);

			cPhysics2D.SetVerticalStatus(
				CPhysics2D::VERTICALSTATUS::FALL
			);
		}
		else
		{
			dir = glm::normalize(dir);

			// Move through tile 100 while grappling
			vec2Position += dir * 700.0f * (float)dElapsedTime;
			vec2MovementVelocity = glm::vec2(0.0f);
		}

		

	
	}

		cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::IDLE);

	bool bOnLadder = false;
	int ladderX = 0;
	int ladderY = 0;
	if (pMap2D->GetTileIndexAtPosition(vec2Position, ladderX, ladderY))
	{
		bOnLadder =
			pMap2D->GetMapInfo(ladderY, ladderX, true) == 105 ||
			pMap2D->GetMapInfo(ladderY + 1, ladderX, true) == 105 ||
			pMap2D->GetMapInfo(ladderY - 1, ladderX, true) == 105;
	}

	if (!bOnLadder && cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::WALK)
		cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
	if (fKnockbackTimer > 0.0f)
	{
		fKnockbackTimer -= (float)dElapsedTime;
	}
	else
	{
		if (pKeyboardController->IsKeyDown(GLFW_KEY_A) &&
			pKeyboardController->IsKeyDown(GLFW_KEY_D))
		{
			vec2MovementVelocity.x = 0.0f;
		}
		else if (pKeyboardController->IsKeyDown(GLFW_KEY_A))
		{
			vec2MovementVelocity.x = -vec2WalkSpeed.x * vec2MultiplierSpeed.x;
			iDirection = 1;

			if (cPhysics2D.GetHorizontalStatus() == CPhysics2D::HORIZONTALSTATUS::IDLE)
				cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::WALK);
		}
		else if (pKeyboardController->IsKeyDown(GLFW_KEY_D))
		{
			vec2MovementVelocity.x = vec2WalkSpeed.x * vec2MultiplierSpeed.x;
			iDirection = 0;

			if (cPhysics2D.GetHorizontalStatus() == CPhysics2D::HORIZONTALSTATUS::IDLE)
				cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::WALK);
		}
		else
		{
			vec2MovementVelocity.x = 0.0f;
		}
	}
	/*if (fKnockbackTimer <= 0.0f)
	{
		if (pKeyboardController->IsKeyDown(GLFW_KEY_W) &&
			pKeyboardController->IsKeyDown(GLFW_KEY_S))
		{
			vec2MovementVelocity.y = 0.0f;
		}
		else if (pKeyboardController->IsKeyDown(GLFW_KEY_W))
		{
			vec2MovementVelocity.y += vec2WalkSpeed.y;

			if (!bOnLadder && cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
				cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::WALK);
		}
		else if (pKeyboardController->IsKeyDown(GLFW_KEY_S))
		{
			vec2MovementVelocity.y -= vec2WalkSpeed.y;

			if (!bOnLadder && cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
				cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::WALK);
		}
	}*/

		if (fKnockbackTimer <= 0.0f && bOnLadder)
	{
		cPhysics2D.SetInitialVelocity(glm::vec2(0.0f));
		cPhysics2D.SetFinalVelocity(glm::vec2(0.0f));

		if (pKeyboardController->IsKeyDown(GLFW_KEY_W) &&
			!pKeyboardController->IsKeyDown(GLFW_KEY_S))
		{
			vec2MovementVelocity.y = vec2WalkSpeed.y;
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::WALK);
		}
		else if (pKeyboardController->IsKeyDown(GLFW_KEY_S) &&
			!pKeyboardController->IsKeyDown(GLFW_KEY_W))
		{
			vec2MovementVelocity.y = -vec2WalkSpeed.y;
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::WALK);
		}
		else if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::WALK)
		{
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
		}
	}

	if (fKnockbackTimer <= 0.0f && !bOnLadder &&
		pKeyboardController->IsKeyPressed(GLFW_KEY_SPACE))
	{
		if (cPhysics2D.GetVerticalStatus() <= CPhysics2D::VERTICALSTATUS::IDLE)
		{
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::JUMP);
			cPhysics2D.SetInitialVelocity(vec2JumpSpeed);
			cPhysics2D.SetNewJump(true);
		}
		else if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::JUMP)
		{
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::DOUBLEJUMP);
			cPhysics2D.SetInitialVelocity(vec2JumpSpeed);
			cPhysics2D.SetNewJump(true);
		}
	}

	if (cPhysics2D.GetVerticalStatus() >= CPhysics2D::VERTICALSTATUS::JUMP &&
		cPhysics2D.GetVerticalStatus() <= CPhysics2D::VERTICALSTATUS::FALL)
	{
		cPhysics2D.AddElapsedTime((float)dElapsedTime);
		cPhysics2D.Update(dElapsedTime);
		vec2MovementVelocity += cPhysics2D.GetFinalVelocity();

		if (cPhysics2D.GetVerticalStatus() >= CPhysics2D::VERTICALSTATUS::JUMP &&
			cPhysics2D.GetVerticalStatus() <= CPhysics2D::VERTICALSTATUS::DOUBLEJUMP)
		{
			if (cPhysics2D.GetFinalVelocity().y < 0.0f)
				cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL, false);
		}
	}

	glm::vec2 prevPos = vec2Position;

	int maxRows =
		pSettings->cSimpleIniA.GetIntValue(
			"NumTiles",
			"NUM_TILES_YAXIS",
			24
		);

	int maxCols =
		pSettings->cSimpleIniA.GetIntValue(
			"NumTiles",
			"NUM_TILES_XAXIS",
			32
		);

	

	// Update vec2Position
	glm::vec2 vec2NewPosition = vec2Position + vec2MovementVelocity * (float)dElapsedTime;
	// For calculating the collision point's x-coordinate
	float fCollisionCoordX = 0;
	// For calculating the collision point's y-coordinate
	float fCollisionCoordY = 0;
	if (!bGrappling) {
		// Check for collision with the Tile Maps horizontally
		if (cPhysics2D.GetHorizontalStatus() == CPhysics2D::HORIZONTALSTATUS::WALK)
		{
			// Check if the player walks into an obstacle
			if (pMap2D->CheckHorizontalCollision(vec2Position, vec2HalfSize, vec2NewPosition, fCollisionCoordX) == CSettings::RESULTS::POSITIVE)
			{
				//cout << "Horizontal collision!" << endl;
				cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::IDLE);
			}

			if (!bOnLadder && cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
			{
				// Check if he is walking on air; let him fall down
				glm::vec2 vec2InAirPosition = vec2Position - glm::vec2(0.0f, vec2HalfSize.y);
				if (pMap2D->CheckVerticalCollision(vec2Position, vec2HalfSize, vec2InAirPosition, fCollisionCoordY) == CSettings::RESULTS::NEGATIVE)
				{
					cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);
					//cout << "*** Walked off a platform. Set to Fall ***" << endl;
				}
			}
		}

		// Check for collision with the Tile Maps vertically
		if ((cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::WALK) &&
			(pMap2D->CheckVerticalCollision(vec2Position, vec2HalfSize, vec2NewPosition, fCollisionCoordY) == CSettings::RESULTS::POSITIVE))
		{
			//cout << "Vertical collision when walking!" << endl;
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
			//cout << "*** Hit a platform at the top/bottom: Set to Idle ***" << endl;
		}
		// Check for collision with the Tile Maps vertically
		else if ((cPhysics2D.GetVerticalStatus() >= CPhysics2D::VERTICALSTATUS::JUMP) &&
			(cPhysics2D.GetVerticalStatus() <= CPhysics2D::VERTICALSTATUS::DOUBLEJUMP) &&
			(pMap2D->CheckVerticalCollision(vec2Position, vec2HalfSize, vec2NewPosition, fCollisionCoordY) == CSettings::RESULTS::POSITIVE))
		{
			//cout << "Vertical collision when jumping!" << endl;
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);
			//cout << "*** Hit a platform on top: Set to Fall ***" << endl;
		}
		// Check for collision with the Tile Maps vertically
		else if ((cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::FALL) &&
			(pMap2D->CheckVerticalCollision(vec2Position, vec2HalfSize, vec2NewPosition, fCollisionCoordY) == CSettings::RESULTS::POSITIVE))
		{
			//cout << "Vertical collision when falling!" << endl;
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
			//cout << "*** Hit a platform at the bottom: Set to Idle ***" << endl;
		}
	}
	
	// Update the vec2Position with the new position
	vec2Position = vec2NewPosition;


	if (pMap2D->Constraint(vec2Position) == true)
	{
		if (vec2MovementVelocity.y > 0.0f)
			vec2MovementVelocity.y = 0.0f;

		if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::JUMP ||
			cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::DOUBLEJUMP)
		{
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);
		}
		else if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::FALL)
		{
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
		}
	}

	InteractWithMap();
	UpdateHealthLives();
	bool bWalking =
		pKeyboardController->IsKeyDown(GLFW_KEY_A) ||
		pKeyboardController->IsKeyDown(GLFW_KEY_D) ||
		pKeyboardController->IsKeyDown(GLFW_KEY_W) ||
		pKeyboardController->IsKeyDown(GLFW_KEY_S);

	bool bInAir =
		cPhysics2D.GetVerticalStatus() ==
		CPhysics2D::VERTICALSTATUS::JUMP ||
		cPhysics2D.GetVerticalStatus() ==
		CPhysics2D::VERTICALSTATUS::DOUBLEJUMP ||
		cPhysics2D.GetVerticalStatus() ==
		CPhysics2D::VERTICALSTATUS::FALL;

	if (fPunchTimer > 0.0f)
	{
		fPunchTimer -= (float)dElapsedTime;
	}
	else if (bInAir)
	{
		fighter->PlayAnimation("jump", -1, 0.7f);
	}
	else if (bWalking && !bGrappling)
	{
		fighter->PlayAnimation("walk", -1, 0.8f);
	}
	else
	{
		fighter->PlayAnimation("idle", -1, 0.8f);
	}

	fighter->Update(dElapsedTime);

	pMap2D->UpdateBombs(vec2Position, vec2HalfSize);

	return true;
}

/**
 @brief Set up OpenGL display environment before rendering
 */
void CPlayer2D::PreRender(void)
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	CShaderManager::GetInstance()->Use(sShaderName);
}

/**
 @brief Render this instance
 */
void CPlayer2D::Render(void)
{
	if (!active)
		return;
	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(vec2Position, 0.0f));

	//model = glm::translate(model, glm::vec3(0.5f * pSettings->TILE_WIDTH, 0.5f * pSettings->TILE_HEIGHT, 0.0f));
	//model = glm::rotate(model, glm::radians(rotate), glm::vec3(0.0f, 0.0f, 1.0f));
	//model = glm::translate(model, glm::vec3(-0.5f * pSettings->TILE_WIDTH, -0.5f * pSettings->TILE_HEIGHT, 0.0f));

	const float fighterScale = 25.0f;

	if (iDirection == 1)
	{
		// Face left
		model = glm::scale(
			model,
			glm::vec3(-fighterScale, fighterScale, 1.0f)
		);
	}
	else
	{
		// Face right
		model = glm::scale(
			model,
			glm::vec3(fighterScale, fighterScale, 1.0f)
		);
	}

	// note: currently we set the projection matrix each frame, but since the projection 
	// matrix rarely changes it's often best practice to set it outside the main loop only once.
	CShaderManager::GetInstance()->pActiveShader->setMat4("Model", model);
	CShaderManager::GetInstance()->pActiveShader->setMat4("Projection", projection);
	unsigned int colourLoc = glGetUniformLocation(CShaderManager::GetInstance()->pActiveShader->ID, "ColourTint");
	glUniform4fv(colourLoc, 1, glm::value_ptr(vec4ColourTint));

	// bind textures on corresponding texture units
	glActiveTexture(GL_TEXTURE0);
	// Get the texture to be rendered
	glBindTexture(GL_TEXTURE_2D, iTextureID);
	//CS: Render the animated sprite
	glBindVertexArray(VAO);
	fighter->Render();
	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
	return;

	
}

/**
 @brief PostRender Set up OpenGL display environment after rendering
 */
void CPlayer2D::PostRender(void)
{
	glDisable(GL_BLEND);
}

/**
 @brief Let player interact with the map
 */
void CPlayer2D::InteractWithMap(void)
{
	int iPositionX = 0;
	int iPositionY = 0;

	if (pMap2D->GetTileIndexAtPosition(vec2Position, iPositionX, iPositionY) == false)
		return;

	switch (pMap2D->GetMapInfo(iPositionY, iPositionX))
	{
	case 2:
		pMap2D->SetMapInfo(iPositionY, iPositionX, 0);

		pInventoryItem = pInventoryManager->GetItem("Tree");

		if (pInventoryItem)
			pInventoryItem->Add(1);
		break;

	case 10:
		pMap2D->SetMapInfo(iPositionY, iPositionX, 0);

		pInventoryItem = pInventoryManager->GetItem("Lives");

		if (pInventoryItem)
			pInventoryItem->Add(1);
		break;

	case 20:
		pInventoryItem = pInventoryManager->GetItem("Health");

		if (pInventoryItem&&!bPhantom)
			pInventoryItem->Remove(1);
		break;

	case 21:
		pMap2D->SetMapInfo(iPositionY, iPositionX, 0);

		pInventoryItem = pInventoryManager->GetItem("Health");

		if (pInventoryItem)
			pInventoryItem->Add(1);
		break;
	
	case 102:
		pInventoryItem = pInventoryManager->GetItem("Health");

		if (pInventoryItem&&!bPhantom)
			pInventoryItem->Remove(10);

		break;
	default:
		break;
	}
}

/**
 @brief Update the health and lives
 */
void CPlayer2D::UpdateHealthLives(void)
{
	pInventoryItem = pInventoryManager->GetItem("Health");

	if (pInventoryItem && pInventoryItem->GetCount() <= 0)
	{
		pInventoryItem->iItemCount = 0;

		pInventoryItem = pInventoryManager->GetItem("Lives");

		if (pInventoryItem)
			pInventoryItem->Remove(1);
	}
}

