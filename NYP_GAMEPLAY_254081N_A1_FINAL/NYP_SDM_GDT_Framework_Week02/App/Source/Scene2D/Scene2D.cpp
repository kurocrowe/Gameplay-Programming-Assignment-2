/**
 CScene2D
 @brief A class which manages the 2D game scene
 By: Toh Da Jun
 Date: Mar 2020
 */
#include "Scene2D.h"
#include <cmath>
#include <iostream>
#include <string>
using namespace std;

// Include Shader Manager
#include "RenderControl\ShaderManager.h"

#include "System\filesystem.h"
#include "Primitives/MeshBuilder.h"

// Include ImageLoader
#include "System\ImageLoader.h"
#include "../Application.h"
#include "Scene2.h"
/**
 @brief Constructor This constructor has protected access modifier as this class will be a Singleton
 */
CScene2D::CScene2D(void)
	: pMap2D(NULL)
	, pPlayer2D(NULL)
	, pKeyboardController(NULL)
	, pMouseController(NULL)
	
	, pKeyMesh(NULL)
	, iKeyTexture(0)
{
}

/**
 @brief Destructor
 */
CScene2D::~CScene2D(void)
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
bool CScene2D::Init(void)
{
	// In Scene2D.cpp INIT()
	const glm::vec2 enemySpawnPositions[] =
	{
		glm::vec2(135.0f, 415.0f),
		glm::vec2(255.0f, 455.0f),
		glm::vec2(385.0f, 385.0f),
		glm::vec2(520.0f, 455.0f),
		glm::vec2(665.0f, 415.0f),
		glm::vec2(720.0f, 520.0f)
	};
	const int enemySpawnCount = sizeof(enemySpawnPositions) / sizeof(enemySpawnPositions[0]);

	if (enemyList.empty())
	{
		for (int i = 0; i < enemySpawnCount; i++)
		{
			CEnemy2D* enemy = new CEnemy2D();
			enemy->Init(enemySpawnPositions[i]);
			enemyList.push_back(enemy);
		}
	}
	else
	{
		for (int i = 0; i < (int)enemyList.size(); i++)
			enemyList[i]->Reset(enemySpawnPositions[i % enemySpawnCount]);
	}
	restarted = true;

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

	// Initialise the instance
	if (pMap2D->Init(2, 24, 32) == false)
	{
		cout << "Failed to load CMap2D" << endl;
		return false;
	}
	// Load the map into an array
	if (pMap2D->LoadMap("Maps/DX1227_Map_Level_01.csv",0) == false)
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

	
	std::vector<glm::ivec3> mergedTiles;
	pMap2D->SetCurrentLevel(1);
	for (int row = 0; row < 24; ++row)
	{
		for (int col = 0; col < 32; ++col)
		{
			int tile = pMap2D->GetMapInfo(row, col, false);
			if (tile == 100 || tile == 101 || tile == 102 || tile == 105)
				mergedTiles.push_back(glm::ivec3(row, col, tile));
		}
	}
	pMap2D->SetCurrentLevel(0);
	for (const glm::ivec3& tile : mergedTiles)
	{
		if (pMap2D->GetMapInfo(tile.x, tile.y, false) == 0 || tile.z == 105)
			pMap2D->SetMapInfo(tile.x, tile.y, tile.z, false);
	}

	for (int col = 3; col <= 28; ++col)
		pMap2D->SetMapInfo(22, col, 100, false);
	for (int col = 5; col <= 12; ++col)
		pMap2D->SetMapInfo(15, col, 100, false);
	for (int col = 18; col <= 27; ++col)
		pMap2D->SetMapInfo(15, col, 100, false);
	for (int col = 2; col <= 8; ++col)
		pMap2D->SetMapInfo(10, col, 100, false);
	for (int col = 12; col <= 20; ++col)
		pMap2D->SetMapInfo(8, col, 100, false);
	for (int col = 23; col <= 30; ++col)
		pMap2D->SetMapInfo(10, col, 100, false);
	for (int row = 16; row <= 21; ++row)
	{
		pMap2D->SetMapInfo(row, 0, 100, false);
		pMap2D->SetMapInfo(row, 31, 100, false);
	}

	
	bGameOver = false;
	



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
	vec2GipsyPosition = glm::vec2(135.0f, 170.5f);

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
	iTextureID1 = CImageLoader::GetInstance()->LoadTextureGetID("Image/skill1.tga", true);
	iSkill1Texture = iTextureID1;
	iSwordAbilityTexture = CImageLoader::GetInstance()->LoadTextureGetID("Image/swordability.png", true);
	iStickTexture = CImageLoader::GetInstance()->LoadTextureGetID("Image/stick.png", true);
	iSwordTexture = CImageLoader::GetInstance()->LoadTextureGetID("Image/sword.png", true);
	iBowTexture = CImageLoader::GetInstance()->LoadTextureGetID("Image/bow.png", true);
	if (iTextureID1 == 0)
	{
		cout << "Unable to load Image/skill1.tga" << endl;
		return false;
	}
	if (iSwordAbilityTexture == 0 || iStickTexture == 0 ||
		iSwordTexture == 0 || iBowTexture == 0)
	{
		cout << "Unable to load crafting/equip textures" << endl;
		return false;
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

	pGipsyMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	if (pGipsyMesh == NULL)
		return false;

	iGipsyTexture = CImageLoader::GetInstance()->LoadTextureGetID(
		"Image/Gipsy/gipsy_npc.png",
		true
	);
	if (iGipsyTexture == 0)
	{
		cout << "Unable to load Image/Gipsy/gipsy_npc.png" << endl;
		return false;
	}

	for (int i = 0; i < 4; i++)
	{
		std::string frameIndex = std::to_string(i);
		iGipsyIdleTextures[i] = CImageLoader::GetInstance()->LoadTextureGetID(
			("Image/Gipsy/gipsy_idle_" + frameIndex + ".png").c_str(),
			true
		);
		iGipsyNearTextures[i] = CImageLoader::GetInstance()->LoadTextureGetID(
			("Image/Gipsy/gipsy_near_" + frameIndex + ".png").c_str(),
			true
		);
		iGipsyShopTextures[i] = CImageLoader::GetInstance()->LoadTextureGetID(
			("Image/Gipsy/gipsy_shop_" + frameIndex + ".png").c_str(),
			true
		);
		iGipsyChestOpenTextures[i] = CImageLoader::GetInstance()->LoadTextureGetID(
			("Image/Gipsy/gipsy_chestopen_" + frameIndex + ".png").c_str(),
			true
		);
	}

	// Generate the VAO
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);
	pGUI_Scene2D = CGUI_Scene2D::GetInstance();
	pGUI_Scene2D->Init();

	CInventoryManager* pInventoryManager = CInventoryManager::GetInstance();
	CInventoryItem* pItem = pInventoryManager->GetItem("Stick");
	if (pItem == NULL)
		pItem = pInventoryManager->Add("Stick", NULL, 99, 0);
	pItem->vec2Size = glm::vec2(32, 32);

	pItem = pInventoryManager->GetItem("WoodenSword");
	if (pItem == NULL)
		pItem = pInventoryManager->Add("WoodenSword", NULL, 1, 0);
	pItem->vec2Size = glm::vec2(32, 32);

	pItem = pInventoryManager->GetItem("Stone");
	if (pItem == NULL)
		pItem = pInventoryManager->Add("Stone", "Image/tile.png", 99, 0);
	pItem->vec2Size = glm::vec2(32, 32);

	pItem = pInventoryManager->GetItem("Gold");
	if (pItem == NULL)
		pItem = pInventoryManager->Add("Gold", "Image/yellow.tga", 99, 0);
	pItem->vec2Size = glm::vec2(32, 32);

	pItem = pInventoryManager->GetItem("StoneSword");
	if (pItem == NULL)
		pItem = pInventoryManager->Add("StoneSword", NULL, 1, 0);
	pItem->vec2Size = glm::vec2(32, 32);

	pItem = pInventoryManager->GetItem("GoldSword");
	if (pItem == NULL)
		pItem = pInventoryManager->Add("GoldSword", NULL, 1, 0);
	pItem->vec2Size = glm::vec2(32, 32);

	pItem = pInventoryManager->GetItem("Bow");
	if (pItem == NULL)
		pItem = pInventoryManager->Add("Bow", NULL, 1, 1);
	pItem->vec2Size = glm::vec2(32, 32);

	return true;
}

void CScene2D::UpdateGipsyNPC(const double dElapsedTime)
{
	fGipsyBobTimer += (float)dElapsedTime;

	float distanceToPlayer = glm::distance(
		pPlayer2D->vec2Position,
		vec2GipsyPosition
	);

	if (distanceToPlayer <= fGipsyInteractRange)
	{
		if (pKeyboardController->IsKeyPressed(GLFW_KEY_B))
			bShowShop = !bShowShop;

		eGipsyState = bShowShop ? GipsyFSMState::SHOP_OPEN : GipsyFSMState::PLAYER_NEAR;
	}
	else
	{
		bShowShop = false;
		eGipsyState = GipsyFSMState::IDLE;
	}

	if (fGipsyChestOpenTimer > 0.0f)
	{
		fGipsyChestOpenTimer -= (float)dElapsedTime;
		eGipsyState = GipsyFSMState::CHEST_OPEN;
	}

	float frameTime = 0.22f;
	if (eGipsyState == GipsyFSMState::PLAYER_NEAR)
		frameTime = 0.16f;
	else if (eGipsyState == GipsyFSMState::SHOP_OPEN)
		frameTime = 0.12f;
	else if (eGipsyState == GipsyFSMState::CHEST_OPEN)
		frameTime = 0.10f;

	fGipsyFrameTimer += (float)dElapsedTime;
	if (fGipsyFrameTimer >= frameTime)
	{
		fGipsyFrameTimer = 0.0f;
		iGipsyFrame = (iGipsyFrame + 1) % 4;
	}

}

void CScene2D::RenderGipsyNPC(void)
{
	if (pGipsyMesh == NULL || iGipsyTexture == 0)
		return;

	unsigned int currentTexture = iGipsyTexture;
	int frame = iGipsyFrame % 4;
	if (eGipsyState == GipsyFSMState::CHEST_OPEN && iGipsyChestOpenTextures[frame] != 0)
		currentTexture = iGipsyChestOpenTextures[frame];
	else if (eGipsyState == GipsyFSMState::SHOP_OPEN && iGipsyShopTextures[frame] != 0)
		currentTexture = iGipsyShopTextures[frame];
	else if (eGipsyState == GipsyFSMState::PLAYER_NEAR && iGipsyNearTextures[frame] != 0)
		currentTexture = iGipsyNearTextures[frame];
	else if (iGipsyIdleTextures[frame] != 0)
		currentTexture = iGipsyIdleTextures[frame];

	float bobOffset = 0.0f;
	float scaleY = 82.0f;

	if (eGipsyState == GipsyFSMState::PLAYER_NEAR)
	{
		bobOffset = sinf(fGipsyBobTimer * 5.0f) * 3.0f;
		scaleY = 88.0f;
	}
	else if (eGipsyState == GipsyFSMState::SHOP_OPEN || eGipsyState == GipsyFSMState::CHEST_OPEN)
	{
		bobOffset = sinf(fGipsyBobTimer * 7.0f) * 2.0f;
		scaleY = 92.0f;
	}

	model = glm::mat4(1.0f);
	model = glm::translate(
		model,
		glm::vec3(vec2GipsyPosition.x, vec2GipsyPosition.y + bobOffset, 0.0f)
	);
	model = glm::scale(model, glm::vec3(58.0f, scaleY, 1.0f));

	SetMesh(pGipsyMesh);
	SetTextureID(currentTexture);
	SetModel(model);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();
}

float CScene2D::GetEquippedSwordDamage(void) const
{
	switch (iEquippedSwordTier)
	{
	case 3:
		return 55.0f;
	case 2:
		return 35.0f;
	case 1:
		return 20.0f;
	default:
		return bSwordEquipped ? 20.0f : 0.0f;
	}
}

void CScene2D::ResetEquippedWeapon(void)
{
	bSwordEquipped = false;
	iEquippedSwordTier = 0;
}

void CScene2D::RenderShopScreen(void)
{
	CInventoryManager* pInventoryManager = CInventoryManager::GetInstance();
	CInventoryItem* pStone = pInventoryManager->GetItem("Stone");
	CInventoryItem* pGold = pInventoryManager->GetItem("Gold");
	CInventoryItem* pTree = pInventoryManager->GetItem("Tree");

	ImGui::SetNextWindowSize(ImVec2(360.0f, 260.0f), ImGuiCond_FirstUseEver);
	ImGui::Begin("Shop");
	ImGui::Text("Shop");
	ImGui::Separator();
	ImGui::Text("Trade trees for crafting materials");
	ImGui::Text("Trees: %d", pTree ? pTree->GetCount() : 0);
	ImGui::Spacing();

	auto DrawShopItem = [this](const char* name, CInventoryItem* item, CInventoryItem* currency, int price)
	{
		if (item == NULL || currency == NULL)
			return;

		ImGui::BeginGroup();
		if (item->GetTextureID() != 0)
		{
			ImGui::Image(
				(void*)(intptr_t)item->GetTextureID(),
				ImVec2(48.0f, 48.0f),
				ImVec2(0, 1),
				ImVec2(1, 0)
			);
		}
		else
		{
			ImGui::Button(name, ImVec2(48.0f, 48.0f));
		}
		ImGui::SameLine();
		ImGui::BeginGroup();
		ImGui::Text("%s x%d", name, item->GetCount());
		ImGui::Text("Cost: %d Trees", price);
		bool canBuy = currency->GetCount() >= price && item->GetCount() < item->GetMaxCount();
		if (ImGui::Button(("Buy " + std::string(name)).c_str()) && canBuy)
		{
			currency->Remove(price);
			item->Add(1);
			fGipsyChestOpenTimer = 0.75f;
			fGipsyFrameTimer = 0.0f;
			iGipsyFrame = 0;
		}
		if (!canBuy)
			ImGui::Text("Need more Trees");
		ImGui::EndGroup();
		ImGui::EndGroup();
	};

	DrawShopItem("Stone", pStone, pTree, 1);
	ImGui::Spacing();
	DrawShopItem("Gold", pGold, pTree, 2);

	ImGui::Spacing();
	ImGui::Text("Press B to close");
	ImGui::End();
}

void CScene2D::RenderCraftingScreen(void)
{
	CInventoryManager* pInventoryManager = CInventoryManager::GetInstance();
	CInventoryItem* pTree = pInventoryManager->GetItem("Tree");
	CInventoryItem* pStick = pInventoryManager->GetItem("Stick");
	CInventoryItem* pSword = pInventoryManager->GetItem("WoodenSword");
	CInventoryItem* pStone = pInventoryManager->GetItem("Stone");
	CInventoryItem* pGold = pInventoryManager->GetItem("Gold");
	CInventoryItem* pStoneSword = pInventoryManager->GetItem("StoneSword");
	CInventoryItem* pGoldSword = pInventoryManager->GetItem("GoldSword");
	CInventoryItem* pBow = pInventoryManager->GetItem("Bow");

	int* craftSlots[9] =
	{
		&iCraftSlots[0], &iCraftSlots[1], &iCraftSlots[2],
		&iCraftSlots[3], &iCraftSlots[4], &iCraftSlots[5],
		&iCraftSlots[6], &iCraftSlots[7], &iCraftSlots[8]
	};

	ImGui::SetNextWindowSize(ImVec2(500.0f, 520.0f), ImGuiCond_FirstUseEver);
	ImGui::Begin("Crafting");
	ImGui::Text("Inventory");
	ImGui::Separator();

	auto DrawInventorySlot = [](const char* name, CInventoryItem* item, int itemID, unsigned int textureOverride)
	{
		if (item == NULL)
			return;

		ImGui::BeginGroup();
		unsigned int textureID = textureOverride != 0 ? textureOverride : item->GetTextureID();
		ImGui::PushID(name);
		if (textureID != 0)
		{
			ImGui::ImageButton(
				(void*)(intptr_t)textureID,
				ImVec2(48.0f, 48.0f),
				ImVec2(0, 1),
				ImVec2(1, 0)
			);
		}
		else
		{
			ImGui::Button(name, ImVec2(48.0f, 48.0f));
		}

		if (item->GetCount() > 0 &&
			ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
		{
			ImGui::SetDragDropPayload("CRAFT_ITEM", &itemID, sizeof(int));
			ImGui::Text("%s", name);
			ImGui::EndDragDropSource();
		}
		ImGui::PopID();

		ImGui::Text("%s x%d", name, item->GetCount());
		ImGui::EndGroup();
	};

	DrawInventorySlot("Tree", pTree, 1, 0);
	ImGui::SameLine();
	DrawInventorySlot("Stick", pStick, 2, iStickTexture);
	ImGui::SameLine();
	DrawInventorySlot("Stone", pStone, 3, 0);
	ImGui::SameLine();
	DrawInventorySlot("Gold", pGold, 4, 0);

	ImGui::Spacing();
	ImGui::Text("Crafting Grid");
	ImGui::Separator();

	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1f, 0.25f, 0.85f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f, 0.4f, 1.0f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.05f, 0.15f, 0.65f, 1.0f));

	for (int i = 0; i < 9; i++)
	{
		ImGui::PushID(i);

		unsigned int textureID = 0;
		const char* label = "";

		if (*craftSlots[i] == 1)
		{
			textureID = pTree ? pTree->GetTextureID() : 0;
			label = "Tree";
		}
		else if (*craftSlots[i] == 2)
		{
			textureID = iStickTexture;
			label = "Stick";
		}
		else if (*craftSlots[i] == 3)
		{
			textureID = pStone ? pStone->GetTextureID() : 0;
			label = "Stone";
		}
		else if (*craftSlots[i] == 4)
		{
			textureID = pGold ? pGold->GetTextureID() : 0;
			label = "Gold";
		}

		ImGui::Button("##CraftSlot", ImVec2(64.0f, 64.0f));

		if (textureID != 0)
		{
			ImVec2 slotMin = ImGui::GetItemRectMin();
			ImDrawList* drawList = ImGui::GetWindowDrawList();
			drawList->AddImage(
				(void*)(intptr_t)textureID,
				ImVec2(slotMin.x + 8.0f, slotMin.y + 8.0f),
				ImVec2(slotMin.x + 56.0f, slotMin.y + 56.0f),
				ImVec2(0, 1),
				ImVec2(1, 0)
			);
		}

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CRAFT_ITEM"))
			{
				int droppedItem = *(const int*)payload->Data;
				if (droppedItem >= 1 && droppedItem <= 4)
					*craftSlots[i] = droppedItem;
			}
			ImGui::EndDragDropTarget();
		}

		if (ImGui::IsItemClicked(1))
			*craftSlots[i] = 0;

		if (i % 3 != 2)
			ImGui::SameLine();

		ImGui::PopID();
	}
	ImGui::PopStyleColor(3);

	int treeSlots = 0;
	int stickSlots = 0;
	int stoneSlots = 0;
	int goldSlots = 0;
	for (int i = 0; i < 9; i++)
	{
		if (*craftSlots[i] == 1)
			treeSlots++;
		else if (*craftSlots[i] == 2)
			stickSlots++;
		else if (*craftSlots[i] == 3)
			stoneSlots++;
		else if (*craftSlots[i] == 4)
			goldSlots++;
	}

	bool canCraftStick =
		treeSlots == 2 &&
		stickSlots == 0 &&
		pTree && pTree->GetCount() >= 2 &&
		pStick && pStick->GetCount() < pStick->GetMaxCount();

	bool canCraftSword =
		treeSlots == 2 &&
		stickSlots == 1 &&
		stoneSlots == 0 &&
		goldSlots == 0 &&
		pTree && pTree->GetCount() >= 2 &&
		pStick && pStick->GetCount() >= 1 &&
		pSword && pSword->GetCount() < pSword->GetMaxCount();

	bool canCraftStoneSword =
		stoneSlots == 2 &&
		stickSlots == 1 &&
		treeSlots == 0 &&
		goldSlots == 0 &&
		pStone && pStone->GetCount() >= 2 &&
		pStick && pStick->GetCount() >= 1 &&
		pStoneSword && pStoneSword->GetCount() < pStoneSword->GetMaxCount();

	bool canCraftGoldSword =
		goldSlots == 2 &&
		stickSlots == 1 &&
		treeSlots == 0 &&
		stoneSlots == 0 &&
		pGold && pGold->GetCount() >= 2 &&
		pStick && pStick->GetCount() >= 1 &&
		pGoldSword && pGoldSword->GetCount() < pGoldSword->GetMaxCount();

	ImGui::Spacing();
	if (canCraftGoldSword)
	{
		ImGui::Image(
			(void*)(intptr_t)iSwordTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Craft Gold Sword"))
		{
			pGold->Remove(2);
			pStick->Remove(1);
			pGoldSword->Add(1);
			for (int i = 0; i < 9; i++)
				iCraftSlots[i] = 0;
		}
	}
	else if (canCraftStoneSword)
	{
		ImGui::Image(
			(void*)(intptr_t)iSwordTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Craft Stone Sword"))
		{
			pStone->Remove(2);
			pStick->Remove(1);
			pStoneSword->Add(1);
			for (int i = 0; i < 9; i++)
				iCraftSlots[i] = 0;
		}
	}
	else if (canCraftSword)
	{
		ImGui::Image(
			(void*)(intptr_t)iSwordTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Craft Wooden Sword"))
		{
			pTree->Remove(2);
			pStick->Remove(1);
			pSword->Add(1);
			for (int i = 0; i < 9; i++)
				iCraftSlots[i] = 0;
		}
	}
	else if (canCraftStick)
	{
		ImGui::Image(
			(void*)(intptr_t)iStickTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Craft Stick"))
		{
			pTree->Remove(2);
			pStick->Add(1);
			for (int i = 0; i < 9; i++)
				iCraftSlots[i] = 0;
		}
	}
	else
	{
		ImGui::Text("Recipes:");
		ImGui::Text("2 Trees = 1 Stick");
		ImGui::Text("1 Stick + 2 Trees = Wooden Sword");
		ImGui::Text("1 Stick + 2 Stone = Stone Sword");
		ImGui::Text("1 Stick + 2 Gold = Gold Sword");
	}

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Text("Equip");

	if (pSword && pSword->GetCount() > 0)
	{
		ImGui::Image(
			(void*)(intptr_t)iSwordTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Equip Sword"))
		{
			bSwordEquipped = true;
			iEquippedSwordTier = 1;
			iTextureID1 = iSwordAbilityTexture;
		}
	}

	if (pStoneSword && pStoneSword->GetCount() > 0)
	{
		ImGui::Image(
			(void*)(intptr_t)iSwordTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Equip Stone Sword"))
		{
			bSwordEquipped = true;
			iEquippedSwordTier = 2;
			iTextureID1 = iSwordAbilityTexture;
		}
	}

	if (pGoldSword && pGoldSword->GetCount() > 0)
	{
		ImGui::Image(
			(void*)(intptr_t)iSwordTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Equip Gold Sword"))
		{
			bSwordEquipped = true;
			iEquippedSwordTier = 3;
			iTextureID1 = iSwordAbilityTexture;
		}
	}

	if (pBow && pBow->GetCount() > 0)
	{
		ImGui::Image(
			(void*)(intptr_t)iBowTexture,
			ImVec2(48.0f, 48.0f),
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
		ImGui::SameLine();
		if (ImGui::Button("Equip Bow"))
		{
			bSwordEquipped = false;
			iEquippedSwordTier = 0;
			iTextureID1 = iSkill1Texture;
		}
	}

	const char* equippedName = "Bow";
	if (iEquippedSwordTier == 1)
		equippedName = "Wooden Sword";
	else if (iEquippedSwordTier == 2)
		equippedName = "Stone Sword";
	else if (iEquippedSwordTier == 3)
		equippedName = "Gold Sword";

	ImGui::Text("Equipped: %s", equippedName);
	ImGui::Text("Press C to close");

	ImGui::End();
}

/**
 @brief Update Update this instance
 @param dElapsedTime A const double variable containing the elapsed time since the last frame
 @return A bool variable to indicate this method successfully completed its tasks
 */
bool CScene2D::Update(const double dElapsedTime)
{
	if (pKeyboardController->IsKeyPressed(GLFW_KEY_C))
	{
		bShowCrafting = !bShowCrafting;
	}

	if (pKeyboardController->IsKeyPressed(GLFW_KEY_R))
	{
		bGameOver = false;
		bYouWin = false;
		CInventoryItem* pHealth =
			CInventoryManager::GetInstance()->GetItem("Health");

		if (pHealth)
			pHealth->iItemCount = pHealth->iItemMaxCount;
		CInventoryItem* pTree = CInventoryManager::GetInstance()->GetItem("Tree");
		if (pTree)
			pTree->iItemCount = 0;
		pPlayer2D->active = true;
		pPlayer2D->Reset();
		Init();
		CScene2D::GetInstance()->ResetEquippedWeapon();
		Application::GetInstance()->start = true;
		Application::GetInstance()->start2 = false;
		restarted = true;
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
	CInventoryItem* pHealth =
		CInventoryManager::GetInstance()->GetItem("Health");

	if (pHealth && pHealth->GetCount() <= 0)
	{
		bGameOver = true;
	}
	// =====================================================
	// UPDATE PLAYER + MAP
	// =====================================================
	pPlayer2D->Update(dElapsedTime);
	UpdateGipsyNPC(dElapsedTime);

	pMap2D->Update(dElapsedTime);
	
	static double timer = 0.0;
	static int spawned = 0;

	timer += dElapsedTime;
	timer *= 1.3;
	CInventoryItem* pTree = CInventoryManager::GetInstance()->GetItem("Tree");
	if (enemyDied == 5) {
		if (timer >= 1.0 && spawned < 5)
		{
			pMap2D->SetMapInfo(
				2 + spawned + 3, // row
				25,          // column
				101,
				true
			);


			spawned++;
			timer = 0.0f;
			std::cout << "Spawned tile " << spawned << std::endl;
		}

		if (timer >= 3.0f && spawned < 8)
		{
			pMap2D->SetMapInfo(
				5, // row
				18 + spawned + 3,          // column
				101,
				true
			);
			pMap2D->SetMapInfo(
				9, // row
				18 + spawned + 3,          // column
				101,
				true
			);
			timer = 0.0f;
			spawned++;

			std::cout << "Spawned tile " << spawned << std::endl;
		}

		if (timer >= 5.0f && spawned < 13)
		{

			pMap2D->SetMapInfo(
				2 + spawned + 3 - 8, // row
				28,          // column
				101,
				true
			);
			timer = 0.0f;
			spawned++;
			std::cout << "Spawned tile " << spawned << std::endl;
		}
		glm::vec2 portalPos = glm::vec2(
			30.0f * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x,
			5.0f * pMap2D->GetTileSize().y + pMap2D->GetTileHalfSize().y
		);

		if (glm::distance(pPlayer2D->vec2Position, portalPos) < 30.0f)
		{


			pPlayer2D->active = true;

			CScene2::GetInstance()->Init();   // reset Scene 2 state

			Application::GetInstance()->start = false;
			Application::GetInstance()->start2 = true;

			cout << "Changing to Scene2" << endl;
			return true;
		}
	}
		glm::vec2 vec2ClimbSpeed = glm::vec2(0.0f, 100.0f);
		if (pPlayer2D->vec2Position == glm::vec2(0.0f, 0.0f))
		{
			if (pKeyboardController->IsKeyDown(GLFW_KEY_W))
			{
				pPlayer2D->vec2MovementVelocity.y += vec2ClimbSpeed.y;

				if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
					cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::WALK);
			}
			else if (pKeyboardController->IsKeyDown(GLFW_KEY_S))
			{
				pPlayer2D->vec2MovementVelocity.y -= vec2ClimbSpeed.y;

				if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
					cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::WALK);
			}
			else
			{
				if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::WALK)
					cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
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
	if (iCurrentSkill == 0)
	{
		if (pKeyboardController->IsKeyPressed(GLFW_KEY_E))
		{
			if (bSwordEquipped)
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
						enemyDied++;
						break;
					}
				}
					}
			else if (fProjectileCooldown <= 0.0f)
			{
				Projectile p;

				p.pos =
					CPlayer2D::GetInstance()
					->vec2Position;

				float dir =
					(CPlayer2D::GetInstance()->iDirection == 0)
					? 1.0f
					: -1.0f;

				p.vel = glm::vec2(
					dir * 100.0f,
					0.0f
				);

				p.active = true;

				projectileList.push_back(p);
				p.lifetime = 3.0f;
				fProjectileCooldown = 0.25f;
			}
		}
	}

	// =========================================
	// GLIDE
	// =========================================
	else if (iCurrentSkill == 1)
	{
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

				if (pMap2D->GetMapInfo(mapY, tileX) == 100)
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
		// RELEASE Q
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
	// UPDATE PROJECTILES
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
				enemyDied++;
				cout << "No of enemies died: " << enemyDied << endl;
				break;
			}
		}
		
	}


// =====================================================
// ?? GLIDE UPDATE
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
			.SetGravity(glm::vec2(0.0f, -10.0f));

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
	// ? BLITZ UPDATE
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
	if (bShowCrafting)
	{
		RenderCraftingScreen();
	}
	if (bShowShop)
	{
		RenderShopScreen();
	}
	else if (eGipsyState == GipsyFSMState::PLAYER_NEAR)
	{
		ImGuiWindowFlags promptFlags =
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_AlwaysAutoResize;

		ImGui::Begin("GipsyPrompt", NULL, promptFlags);
		ImGui::SetWindowPos(ImVec2(285.0f, 150.0f));
		ImGui::Text("Press B to shop");
		ImGui::End();
	}
	if (bGameOver)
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

	
		if (bGameOver)
			CPlayer2D::GetInstance()->active = false;
			ImGui::TextColored(ImVec4(1, 0, 0, 1), "GAME OVER\n\n\n'Press R to \nRestart'");

		ImGui::End();
		
	}
	
	return true;
}

/**
 @brief PreRender Set up the OpenGL display environment before rendering
 */
void CScene2D::PreRender(void)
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
void CScene2D::Render(void)
{
	pMap2D->PreRender();
	pMap2D->Render();
	pMap2D->PostRender();

	pPlayer2D->PreRender();
	pPlayer2D->Render();
	pPlayer2D->PostRender();

	RenderGipsyNPC();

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
	
	pGUI_Scene2D->Render();

}
/**
 @brief PostRender Set up the OpenGL display environment after rendering.
 */
void CScene2D::PostRender(void)
{
}
