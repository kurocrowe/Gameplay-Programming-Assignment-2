/**
 CScene2D
 @brief A class which manages the 2D game scene
 By: Toh Da Jun
 Date: Mar 2020
 */
#include "Scene2.h"
#include <iostream>
using namespace std;

// Include Shader Manager
#include "RenderControl\ShaderManager.h"

#include "System\filesystem.h"
#include "Primitives/MeshBuilder.h"

// Include ImageLoader
#include "System\ImageLoader.h"

#include "InventoryManager.h"
#include "InventoryItem.h"
#include "../Application.h"
#include "Scene2D.h"
/**
 @brief Constructor This constructor has protected access modifier as this class will be a Singleton
 */
CScene2::CScene2(void)
	: pMap2D(NULL)
	, pPlayer2D(NULL)
	, pKeyboardController(NULL)
	, pMouseController(NULL)
	, pGUI_Scene2D(NULL)
	, pBossMesh(NULL)
	, iBossTexture(0)
{
}

/**
 @brief Destructor
 */
CScene2::~CScene2(void)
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

	if (pPlayer2D)
	{
		pPlayer2D->Destroy();
		pPlayer2D = NULL;
	}

	if (pMap2D)
	{
		pMap2D->Destroy();
		pMap2D = NULL;
	}
	for (int i = 0; i < enemyList.size(); i++)
	{
		if (enemyList[i])
		{
			enemyList[i]->Destroy();
			delete enemyList[i];
			enemyList[i] = NULL;
		}
	}
	if (pGUI_Scene2D) {

		pGUI_Scene2D = NULL;
	}

	// Clear out all the shaders
	//CShaderManager::GetInstance()->Destroy();
}

/**
@brief Init Initialise this instance
*/
bool CScene2::Init(void)
{
	pLineTexture = CImageLoader::GetInstance()->LoadTextureGetID("Image/grapple.tga", true);

	pLineMesh =
		CMeshBuilder::GenerateQuad(
			glm::vec4(1, 1, 1, 1),
			1,
			1
		);
	pSettings = CSettings::GetInstance();
	// Create and initialise the Map 2D
	pMap2D = CMap2D::GetInstance();
	// Set a shader to this class
	pMap2D->SetShader("Shader2D");
	// Load Scene2DColour into ShaderManager
	CShaderManager::GetInstance()->Use("Shader2D");

	// Load the map into an array
	if (pMap2D->LoadMap("Maps/DX1227_Map_Level_01.csv", 0) == false)
	{
		// The loading of a map has failed. Return false
		return false;
	}
	pMap2D->SetMapInfo(5, 10, 50, true);
	std::cout << "Bomb at (5,10): " << pMap2D->GetMapInfo(5, 10) << std::endl;
	pMap2D->SetMapInfo(6, 12, 50, true);
	// Load the map into an array
	if (pMap2D->LoadMap("Maps/DX1227_Map_Level_02.csv", 1) == false)
	{
		// The loading of a map has failed. Return false
		return false;
	}
	pMap2D->SetCurrentLevel(1);
	// Create and initialise the CPlayer2D
	pPlayer2D = CPlayer2D::GetInstance();
	// Pass shader to pPlayer2D
	pPlayer2D->SetShader("Shader2D");
	// Initialise the instance
	if (pPlayer2D->Init() == false)
	{
		cout << "Failed to load CPlayer2D" << endl;
		return false;
	}

	// Store the keyboard controller singleton instance here
	pKeyboardController = CKeyboardController::GetInstance();
	// Store the mouse controller singleton instance here
	pMouseController = CMouseController::GetInstance();

	// Set up the projection matrix
	projection = glm::ortho(0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f),
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f),
		-1.0f, 1.0f);
	p2DMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	vec4ColourTint = glm::vec4(1, 1, 1, 1);
	iTextureID = CImageLoader::GetInstance()->LoadTextureGetID("Image/inv.tga", true);
	if (iTextureID == 0)
	{
		cout << "Unable to load Image/inv.tga" << endl;
		return false;
	}
	pYellowMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	iTextureIDY = CImageLoader::GetInstance()->LoadTextureGetID("Image/yellow.tga", true);
	if (iTextureIDY == 0)
	{
		cout << "Unable to load Image/yellow.tga" << endl;
		return false;
	}

	pSkillMesh1 = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	
	if (CScene2D::GetInstance()->bSwordEquipped) {
		iTextureID1 = CImageLoader::GetInstance()->LoadTextureGetID("Image/swordability.png", true);
	}
	else
	{
		iTextureID1 = CImageLoader::GetInstance()->LoadTextureGetID("Image/skill1.tga", true);
		if (iTextureID1 == 0)
		{
			cout << "Unable to load Image/skill1.tga" << endl;
			return false;
		}
	}
	pSkillMesh2 = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	iTextureID2 = CImageLoader::GetInstance()->LoadTextureGetID("Image/skill2.tga", true);
	if (iTextureID2 == 0)
	{
		cout << "Unable to load Image/skill2.tga" << endl;
		return false;
	}
	pSkillMesh3 = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	iTextureID3 = CImageLoader::GetInstance()->LoadTextureGetID("Image/skill3.tga", true);
	if (iTextureID3 == 0)
	{
		cout << "Unable to load Image/skill3.tga" << endl;
		return false;
	}
	pSkillMesh4 = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	iTextureID4 = CImageLoader::GetInstance()->LoadTextureGetID("Image/skill4.tga", true);
	if (iTextureID4 == 0)
	{
		cout << "Unable to load Image/skill4.tga" << endl;
		return false;
	}
	pSkillMesh5 = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	iTextureID5 = CImageLoader::GetInstance()->LoadTextureGetID("Image/skill5.tga", true);
	if (iTextureID5 == 0)
	{
		cout << "Unable to load Image/skill5.tga" << endl;
		return false;
	}
	pProjectileMesh =
		CMeshBuilder::GenerateQuad(
			glm::vec4(1, 1, 1, 1),
			1,
			1
		);

	iProjectileTexture =
		CImageLoader::GetInstance()
		->LoadTextureGetID(
			"Image/projectile.tga",
			true
		);
	pGlideMesh =
		CMeshBuilder::GenerateQuad(
			glm::vec4(1, 1, 1, 1),
			1,
			1
		);

	iGlideTexture =
		CImageLoader::GetInstance()
		->LoadTextureGetID(
			"Image/glide.tga",
			true
		);
	pArrowMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	iArrowTexture = CImageLoader::GetInstance()->LoadTextureGetID("Image/arrow.png", true);
	if (iArrowTexture == 0)
	{
		cout << "Unable to load Image/arrow.png" << endl;
		return false;
	}
	// ===============================
	// LEVEL 2 BOSS FIGHT SETUP
	// ===============================
	bLevel2BossFight = true;
	bBossActive = true;
	bBossDead = false;
	bYouWin = false;
	bGameOver = false;

	vec2BossPosition = glm::vec2(400.0f, 520.0f);
	vec2BossVelocity = glm::vec2(0.0f, -200.0f);

	fBossHealth = 100.0f;
	fBossAttackTimer = 1.5f;
	fBossDamageTimer = 0.0f;

	iBridgeBuilt = 0;
	fBridgeBuildTimer = 0.0f;

	pBossMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	iBossTexture = CImageLoader::GetInstance()->LoadTextureGetID("Image/boss.tga", true);

	if (iBossTexture == 0)
	{
		cout << "Unable to load Image/boss.tga" << endl;
		return false;
	}
	vec2KeyPosition = glm::vec2(
		30.0f * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x,
		5.0f * pMap2D->GetTileSize().y + pMap2D->GetTileHalfSize().y
	);

	bKeyActive = true;
	pKeyMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);

	iKeyTexture =
		CImageLoader::GetInstance()->LoadTextureGetID(
			"Image/key.tga",
			true
		);
	// Generate the VAO
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);
	pGUI_Scene2D = CGUI_Scene2D::GetInstance();
	pGUI_Scene2D->Init();
	return true;
}

/**
 @brief Update Update this instance
 @param dElapsedTime A const double variable containing the elapsed time since the last frame
 @return A bool variable to indicate this method successfully completed its tasks
 */
bool CScene2::Update(const double dElapsedTime)
{
	if (pKeyboardController->IsKeyPressed(GLFW_KEY_R))
	{
		bGameOver = false;
		bYouWin = false;
		CInventoryItem* pHealth =
			CInventoryManager::GetInstance()->GetItem("Health");

		if (pHealth)
			pHealth->iItemCount = pHealth->iItemMaxCount;
		CInventoryItem* pTree = CInventoryManager::GetInstance()->GetItem("Tree");
		pTree->iItemCount = 0;
		pPlayer2D->active = true;
		pPlayer2D->Reset();
		CScene2D::GetInstance()->Init();
		CScene2D::GetInstance()->ResetEquippedWeapon();
		Application::GetInstance()->start = true;
		Application::GetInstance()->start2 = false;
		CScene2D::GetInstance()->restarted = true;
		CScene2D::GetInstance()->enemyDied = 0;
		cout << "Restarting game..." << endl;
		return true;
	}
	// In Scene2D.cpp UPDATE()

	for (int i = 0; i < enemyList.size(); i++)
	{
		if (!enemyList[i]->IsActive())
			continue;
		enemyList[i]->Update(
			dElapsedTime,
			pPlayer2D->vec2Position,enemyList
		);
	}
	// =====================================================
	// UPDATE PLAYER + MAP
	// =====================================================
	pPlayer2D->Update(dElapsedTime);

	pMap2D->Update(dElapsedTime);

	CInventoryItem* pHealth =
		CInventoryManager::GetInstance()->GetItem("Health");

	if (pHealth && pHealth->GetCount() <= 0)
	{
		bGameOver = true;
	}
	if (bKeyActive &&
		glm::distance(pPlayer2D->vec2Position, vec2KeyPosition) < 25.0f)
	{
		bKeyActive = false;

		// Delete bridge
		for (int col = iBridgeStartCol; col <= iBridgeEndCol; col++)
		{
			pMap2D->SetMapInfo(iBridgeRow, col, 0, true);
		}

		bBossActive = false;
		bBossDead = true;
		vec2BossVelocity = glm::vec2(0.0f, 450.0f);

		cout << "Key hit. Bridge deleted. Boss defeated." << endl;
	}
	if (!bYouWin && !bGameOver)
	{
		fBridgeBuildTimer += (float)dElapsedTime;

		if (fBridgeBuildTimer >= 0.15f &&
			iBridgeBuilt <= iBridgeEndCol - iBridgeStartCol)
		{
			int col = iBridgeStartCol + iBridgeBuilt;

			pMap2D->SetMapInfo(iBridgeRow, col, 100, true);

			iBridgeBuilt++;
			fBridgeBuildTimer = 0.0f;
		}

		int bossMaxRows =
			pSettings->cSimpleIniA.GetIntValue(
				"NumTiles",
				"NUM_TILES_YAXIS",
				24
			);

		int bossMaxCols =
			pSettings->cSimpleIniA.GetIntValue(
				"NumTiles",
				"NUM_TILES_XAXIS",
				32
			);

		int playerTileX =
			(int)(pPlayer2D->vec2Position.x / pMap2D->GetTileSize().x);

		int playerTileY =
			(int)(pPlayer2D->vec2Position.y / pMap2D->GetTileSize().y);

		if (playerTileX >= 0 && playerTileX < bossMaxCols &&
			playerTileY >= 0 && playerTileY < bossMaxRows)
		{
			int playerMapY = bossMaxRows - 1 - playerTileY;

			if (pMap2D->GetMapInfo(playerMapY, playerTileX) == 105 && bBossActive)
			{
				pMap2D->SetMapInfo(playerMapY, playerTileX, 0, true);

				bBossActive = false;
				bBossDead = true;
				vec2BossVelocity = glm::vec2(0.0f, 450.0f);
			}
		}

		if (bBossActive)
		{
			glm::vec2 playerPos = pPlayer2D->vec2Position;

			if (fBossDamageTimer > 0.0f)
				fBossDamageTimer -= (float)dElapsedTime;

			vec2BossVelocity.y -= 981.0f * (float)dElapsedTime;

			fBossAttackTimer -= (float)dElapsedTime;

			if (fBossAttackTimer <= 0.0f)
			{
				float dir =
					(playerPos.x > vec2BossPosition.x)
					? 1.0f
					: -1.0f;

				vec2BossVelocity.x = dir * 350.0f;
				vec2BossVelocity.y = 500.0f;

				fBossAttackTimer = fBossAttackCooldown;
			}

			vec2BossPosition += vec2BossVelocity * (float)dElapsedTime;

			if (vec2BossPosition.y <= 160.0f)
			{
				vec2BossPosition.y = 160.0f;
				vec2BossVelocity.y = 0.0f;
				vec2BossVelocity.x *= 0.85f;
			}

			if (vec2BossPosition.x < 80.0f ||
				vec2BossPosition.x > 720.0f)
			{
				vec2BossVelocity.x *= -1.0f;
			}

			if (glm::distance(vec2BossPosition, playerPos) < 55.0f &&
				fBossDamageTimer <= 0.0f)
			{
				if (pHealth)
					pHealth->Remove(10);

				// Boss hit
				float knockDir = (playerPos.x >= vec2BossPosition.x) ? 1.0f : -1.0f;

				pPlayer2D->vec2MovementVelocity.x = knockDir * 450.0f;
				pPlayer2D->vec2MovementVelocity.y = 0.0f;
				pPlayer2D->cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::JUMP);
				pPlayer2D->cPhysics2D.SetInitialVelocity(glm::vec2(0.0f, 350.0f));
				pPlayer2D->cPhysics2D.SetNewJump(true);
				pPlayer2D->fKnockbackTimer = 0.6f;

				fBossDamageTimer = fBossDamageCooldown;
			}
		}

		if (bBossDead)
		{
			vec2BossVelocity.y -= 981.0f * (float)dElapsedTime;
			vec2BossPosition += vec2BossVelocity * (float)dElapsedTime;

			if (vec2BossPosition.y < -100.0f)
			{
				bBossDead = false;
				bYouWin = true;
			}
		}
	}

	// =====================================================
	//  MOUSE
	// =====================================================
	int mouseX =
		CMouseController::GetInstance()->GetMousePositionX();

	int mouseY =
		CMouseController::GetInstance()->GetMousePositionY();

	if (CMouseController::GetInstance()->IsButtonPressed(
		CMouseController::BUTTON_TYPE::LMB)) {
		cout << mouseX << ", " << mouseY << endl;
	}
	// =====================================================
	// SKILL ICON SELECT
	// =====================================================
	int startX = 200;
	int spacing = 100;

	for (int i = 0; i < 5; i++)
	{
		int posX = startX + (i * spacing);

		int minX = posX - 40;
		int maxX = posX + 40;

		// IMPORTANT:
		// mouse origin is top-left
		int minY = 480;
		int maxY = 560;

		if (mouseX > minX &&
			mouseX < maxX &&
			mouseY > minY &&
			mouseY < maxY &&
			CMouseController::GetInstance()->IsButtonPressed(
				CMouseController::BUTTON_TYPE::LMB))
		{
			// reset all
			showYellow = false;
			showYellow2 = false;
			showYellow3 = false;
			showYellow4 = false;
			showYellow5 = false;

			// activate selected
			switch (i)
			{
			case 0:
				showYellow = true;
				break;

			case 1:
				showYellow2 = true;
				break;

			case 2:
				showYellow3 = true;
				break;

			case 3:
				showYellow4 = true;
				break;

			case 4:
				showYellow5 = true;
				break;
			}

			iCurrentSkill = i;

			cout << "Selected Skill: "
				<< iCurrentSkill
				<< endl;

		}
	}

	if (fProjectileCooldown > 0.0f)
		fProjectileCooldown -= (float)dElapsedTime;
	// =====================================================
// USE SKILL
// =====================================================

// =========================================
// PROJECTILE
// =========================================
	glm::vec2 mousePos = { pMouseController->GetMousePositionX(), 600.0f - pMouseController->GetMousePositionY() };
	vec2ArrowPos = pPlayer2D->vec2Position;
	glm::vec2 arrowdir = glm::normalize(mousePos - vec2ArrowPos);
	arrowAngle = atan2(arrowdir.y, arrowdir.x);
	if (iCurrentSkill == 0)
	{
		bShowArrow = !CScene2D::GetInstance()->bSwordEquipped;
		if (pKeyboardController->IsKeyPressed(GLFW_KEY_E))
		{
			if (CScene2D::GetInstance()->bSwordEquipped)
			{
				CPlayer2D::GetInstance()->PlayPunch();

				glm::vec2 playerPos = CPlayer2D::GetInstance()->vec2Position;
				float dir =
					(CPlayer2D::GetInstance()->iDirection == 0)
					? 1.0f
					: -1.0f;

				for (auto& enemy : enemyList)
				{
					if (!enemy->IsActive())
						continue;

					glm::vec2 enemyPos = enemy->GetPosition();
					glm::vec2 toEnemy = enemyPos - playerPos;

					if (glm::length(toEnemy) < 65.0f &&
						toEnemy.x * dir >= 0.0f &&
						toEnemy.y > -45.0f &&
						toEnemy.y < 45.0f)
					{
						enemy->SetActive(false);
						break;
					}
				}

				if (bBossActive)
				{
					glm::vec2 toBoss = vec2BossPosition - playerPos;
					if (glm::length(toBoss) < 90.0f &&
						toBoss.x * dir >= 0.0f &&
						toBoss.y > -70.0f &&
						toBoss.y < 70.0f)
					{
						fBossHealth -= CScene2D::GetInstance()->GetEquippedSwordDamage();

						if (fBossHealth <= 0.0f)
						{
							bBossActive = false;
							bBossDead = true;
							vec2BossVelocity = glm::vec2(0.0f, 450.0f);
						}
					}
				}
			}
		}
			if (!CScene2D::GetInstance()->bSwordEquipped && fProjectileCooldown <= 0.0f && pMouseController->IsButtonPressed(0))
			{
				Projectile p;

				p.pos =
					CPlayer2D::GetInstance()
					->vec2Position;

				p.vel = arrowdir * 100.0f;

				p.active = true;
				p.lifetime = 3.0f;

				projectileList.push_back(p);
				fProjectileCooldown = 0.25f;
			}
		
	}

	// =========================================
	// GLIDE
	// =========================================
	else if (iCurrentSkill == 1)
	{
		bShowArrow = false;
		bGliding =
			pKeyboardController
			->IsKeyDown(GLFW_KEY_E);

		if (bGliding)
		{
			if (CPlayer2D::GetInstance()
				->cPhysics2D.GetVerticalStatus()
				!= CPhysics2D::VERTICALSTATUS::FALL)
			{
				bGliding = false;
			}
		}
	}

	// =========================================
	// BLITZ
	// =========================================
	else if (iCurrentSkill == 2)
	{
		bShowArrow = false;
		if (pKeyboardController->IsKeyPressed(GLFW_KEY_E))
		{
			bBlitz = true;

			fBlitzTimer = 0.15f;

			fBlitzSpeed =
				(CPlayer2D::GetInstance()->iDirection == 0)
				? 900.0f
				: -900.0f;
		}
	}

	// =========================================
	// PHANTOM
	// =========================================
	else if (iCurrentSkill == 4)
	{
		bShowArrow = false;
		if (pKeyboardController->IsKeyPressed(GLFW_KEY_E))
		{
			CPlayer2D::GetInstance()->bPhantom = true;

			CPlayer2D::GetInstance()->fPhantomTimer = 3.0f;
		}
	}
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

	int tileX =
		(int)(
			CPlayer2D::GetInstance()->vec2Position.x /
			pMap2D->GetTileSize().x
			);

	int tileY =
		(int)(
			CPlayer2D::GetInstance()->vec2Position.y /
			pMap2D->GetTileSize().y
			);

	// =========================================
	// HOLD Q
	// =========================================
	if (iCurrentSkill == 3) {
		bShowArrow = false;
		if (pKeyboardController->IsKeyDown(GLFW_KEY_Q))
		{
			for (int y = tileY + 1;
				y < tileY + 8;
				y++)
			{
				if (y < 0 || y >= maxRows)
					continue;

				if (tileX < 0 || tileX >= maxCols)
					continue;

				int mapY = maxRows - 1 - y;

				if (mapY < 0 || mapY >= maxRows)
					continue;

				if (pMap2D->GetMapInfo(mapY, tileX) > 0)
				{
					bPreparingGrapple = true;

					vec2PendingGrapple =
						glm::vec2(
							tileX * pMap2D->GetTileSize().x
							+ pMap2D->GetTileHalfSize().x,

							y * pMap2D->GetTileSize().y
							+ pMap2D->GetTileHalfSize().y
						);

					break;
				}
			}
		}

		// =========================================
		// RELEASE E
		// =========================================
		if (pKeyboardController->IsKeyReleased(GLFW_KEY_Q))
		{
			if (bPreparingGrapple)
			{
				bPreparingGrapple = false;

				CPlayer2D::GetInstance()->bGrappling =
					true;

				CPlayer2D::GetInstance()->vec2GrappleTarget =
					vec2PendingGrapple;
			}
		}
	}
	// =====================================================
	// 🧨 UPDATE PROJECTILES
	// =====================================================
	for (auto& p : projectileList)
	{
		if (!p.active)
			continue;

		p.pos += p.vel * (float)dElapsedTime;

		p.lifetime -= (float)dElapsedTime;

		if (p.lifetime <= 0.0f)
		{
			p.active = false;
		}

		if (p.pos.x < 0 || p.pos.x > 800)
		{
			p.active = false;
		}
		for (auto& enemy : enemyList)
		{
			if (!enemy->IsActive())
				continue;

			if (glm::distance(p.pos, enemy->GetPosition()) < 25.0f)
			{
				p.active = false;
				enemy->SetActive(false);
				break;
			}
		}

		if (bBossActive && p.active)
		{
			if (glm::distance(p.pos, vec2BossPosition) < 55.0f)
			{
				p.active = false;
				fBossHealth -= 25.0f;

				if (fBossHealth <= 0.0f)
				{
					bBossActive = false;
					bBossDead = true;
					vec2BossVelocity = glm::vec2(0.0f, 450.0f);
				}
			}
		}
	}


	// =====================================================
	// 🪽 GLIDE UPDATE
	// =====================================================
	if (bGliding)
	{
		if (CPlayer2D::GetInstance()
			->vec2MovementVelocity.y < -120.0f)
		{
			CPlayer2D::GetInstance()
				->vec2MovementVelocity.y =
				-120.0f;
		}

		// Light gravity while gliding
		CPlayer2D::GetInstance()
			->cPhysics2D
			.SetGravity(glm::vec2(0.0f, -200.0f));

		// Stop glide when grounded
		if (CPlayer2D::GetInstance()->cPhysics2D.GetVerticalStatus() ==
			CPhysics2D::VERTICALSTATUS::IDLE)
		{
			bGliding = false;
		}
	}
	else
	{
		// ALWAYS restore normal gravity
		CPlayer2D::GetInstance()
			->cPhysics2D
			.SetGravity(glm::vec2(0.0f, -981.0f));
	}


	// =====================================================
	// ⚡ BLITZ UPDATE
	// =====================================================
	if (bBlitz)
	{
		CPlayer2D::GetInstance()
			->vec2Position.x +=
			fBlitzSpeed * (float)dElapsedTime;

		fBlitzTimer -= (float)dElapsedTime;

		if (fBlitzTimer <= 0.0f)
		{
			bBlitz = false;
		}
	}



	pMouseController->PostUpdate();
	pGUI_Scene2D->Update(dElapsedTime);

	if (bBossActive || bBossDead)
	{
		float bossHealthPercent = fBossHealth / 100.0f;
		if (bossHealthPercent < 0.0f)
			bossHealthPercent = 0.0f;
		if (bossHealthPercent > 1.0f)
			bossHealthPercent = 1.0f;

		ImGuiWindowFlags bossFlags =
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_AlwaysAutoResize;

		ImGui::Begin("BossHealth", NULL, bossFlags);
		ImGui::SetWindowPos(ImVec2(250.0f, 20.0f));
		ImGui::Text("Boss");
		ImGui::ProgressBar(
			bossHealthPercent,
			ImVec2(300.0f, 24.0f)
		);
		ImGui::End();
	}

	if (bYouWin || bGameOver)
	{
		ImGuiWindowFlags endFlags =
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_AlwaysAutoResize;

		ImGui::Begin("EndMessage", NULL, endFlags);
		ImGui::SetWindowPos(ImVec2(300.0f, 250.0f));
		ImGui::SetWindowFontScale(3.0f);

		if (bYouWin)
			ImGui::TextColored(ImVec4(0, 1, 0, 1), "YOU WIN\n\n\n'Press R to \nRestart'");
		
		if (bGameOver) {
			ImGui::TextColored(ImVec4(1, 0, 0, 1), "GAME OVER\n\n\n'Press R to \nRestart'");
			CPlayer2D::GetInstance()->active = false;
		}
		ImGui::End();
	}

	return true;
}

/**
 @brief PreRender Set up the OpenGL display environment before rendering
 */
void CScene2::PreRender(void)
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
void CScene2::Render(void)
{
	pMap2D->PreRender();
	pMap2D->Render();
	pMap2D->PostRender();

	pPlayer2D->PreRender();
	pPlayer2D->Render();
	pPlayer2D->PostRender();

	// Skill 1
	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(200, 80, 0.0f));
	model = glm::scale(model, glm::vec3(80.0f, 80.0f, 1.0f));

	SetMesh(pSkillMesh1);
	SetTextureID(iTextureID1);
	SetModel(model);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();

	if (showYellow)
	{
		SetMesh(pYellowMesh);
		SetTextureID(iTextureIDY);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	// Skill 2
	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(300, 80, 0.0f));
	model = glm::scale(model, glm::vec3(80.0f, 80.0f, 1.0f));

	SetMesh(pSkillMesh2);
	SetTextureID(iTextureID2);
	SetModel(model);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();

	if (showYellow2)
	{
		SetMesh(pYellowMesh);
		SetTextureID(iTextureIDY);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	// Skill 3
	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(400, 80, 0.0f));
	model = glm::scale(model, glm::vec3(80.0f, 80.0f, 1.0f));

	SetMesh(pSkillMesh3);
	SetTextureID(iTextureID3);
	SetModel(model);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();

	if (showYellow3)
	{
		SetMesh(pYellowMesh);
		SetTextureID(iTextureIDY);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	// Skill 4
	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(500, 80, 0.0f));
	model = glm::scale(model, glm::vec3(80.0f, 80.0f, 1.0f));

	SetMesh(pSkillMesh4);
	SetTextureID(iTextureID4);
	SetModel(model);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();

	if (showYellow4)
	{
		SetMesh(pYellowMesh);
		SetTextureID(iTextureIDY);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	// Skill 5
	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(600, 80, 0.0f));
	model = glm::scale(model, glm::vec3(80.0f, 80.0f, 1.0f));

	SetMesh(pSkillMesh5);
	SetTextureID(iTextureID5);
	SetModel(model);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();

	if (showYellow5)
	{
		SetMesh(pYellowMesh);
		SetTextureID(iTextureIDY);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	// Grapple line
	if (bPreparingGrapple ||
		CPlayer2D::GetInstance()->bGrappling)
	{
		glm::vec2 playerPos =
			CPlayer2D::GetInstance()->vec2Position;

		glm::vec2 target =
			bPreparingGrapple
			? vec2PendingGrapple
			: CPlayer2D::GetInstance()->vec2GrappleTarget;

		glm::vec2 dir = target - playerPos;
		float length = glm::length(dir);
		float angle = atan2(dir.y, dir.x);
		glm::vec2 center = (playerPos + target) * 0.5f;

		model = glm::mat4(1.0f);
		model = glm::translate(model, glm::vec3(center, 0.0f));
		model = glm::rotate(model, angle, glm::vec3(0, 0, 1));
		model = glm::scale(model, glm::vec3(length, 10.0f, 1.0f));

		SetMesh(pLineMesh);
		SetTextureID(pLineTexture);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	// Projectiles
	for (auto& p : projectileList)
	{
		if (!p.active)
			continue;

		model = glm::mat4(1.0f);
		model = glm::translate(
			model,
			glm::vec3(p.pos.x, p.pos.y, 0.0f)
		);
		model = glm::scale(
			model,
			glm::vec3(20.0f, 20.0f, 1.0f)
		);

		SetMesh(pProjectileMesh);
		SetTextureID(iProjectileTexture);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	// Glide
	if (bGliding)
	{
		glm::vec2 playerPos =
			CPlayer2D::GetInstance()->vec2Position;

		float dir =
			(CPlayer2D::GetInstance()->iDirection == 0)
			? -1.0f
			: 1.0f;

		model = glm::mat4(1.0f);
		model = glm::translate(
			model,
			glm::vec3(
				playerPos.x + dir * 18.0f,
				playerPos.y - 12.0f,
				0.0f
			)
		);
		model = glm::scale(
			model,
			glm::vec3(20.0f, 12.0f, 1.0f)
		);

		SetMesh(pGlideMesh);
		SetTextureID(iGlideTexture);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}

	for (int i = 0; i < enemyList.size(); i++)
	{
		if (!enemyList[i]->IsActive())
			continue;

		enemyList[i]->PreRender();
		enemyList[i]->Render();
		enemyList[i]->PostRender();
	}

	if (bBossActive || bBossDead)
	{
		model = glm::mat4(1.0f);
		model = glm::translate(model, glm::vec3(vec2BossPosition, 0.0f));
		model = glm::scale(model, glm::vec3(80.0f, 80.0f, 1.0f));

		SetMesh(pBossMesh);
		SetTextureID(iBossTexture);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}
	if (bKeyActive)
	{
		model = glm::mat4(1.0f);
		model = glm::translate(model, glm::vec3(vec2KeyPosition, 0.0f));
		model = glm::scale(model, glm::vec3(25.0f, 25.0f, 1.0f));

		SetMesh(pKeyMesh);
		SetTextureID(iKeyTexture);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}
	if (bShowArrow)
	{
		model = glm::mat4(1.0f);
		model = glm::translate(model, glm::vec3(vec2ArrowPos, 0.0f));
		model = glm::rotate(model, arrowAngle, glm::vec3(0, 0, 1));
		model = glm::scale(model, glm::vec3(25.0f, 25.0f, 1.0f));

		SetMesh(pArrowMesh);
		SetTextureID(iArrowTexture);
		SetModel(model);

		CEntity2D::PreRender();
		CEntity2D::Render();
		CEntity2D::PostRender();
	}
	pGUI_Scene2D->Render();

}
/**
 @brief PostRender Set up the OpenGL display environment after rendering.
 */
void CScene2::PostRender(void)
{
}
