/**
 CScene2D
 @brief A class which manages the 2D game scene
 By: Toh Da Jun
 Date: Mar 2020
 */
#pragma once

 // Include SingletonTemplate
#include "DesignPatterns\SingletonTemplate.h"

// Include GLEW
#ifndef GLEW_STATIC
#include <GL/glew.h>
#define GLEW_STATIC
#endif

// Include GLM
#include <includes/glm.hpp>
#include <includes/gtc/matrix_transform.hpp>
#include <includes/gtc/type_ptr.hpp>

// Include Shader Manager
#include "RenderControl\ShaderManager.h"
#include "Primitives/Entity2D.h"
// Include the Map2D as we will use it to check the player's movements and actions
#include "Map2D.h"
// Include CPlayer2D
#include "Player2D.h"

// Include vector
#include <vector>

// Include Keyboard controller
#include "Inputs\KeyboardController.h"
// Include Mouse controller
#include "Inputs\MouseController.h"
#include "Enemy2D.h"
#include "GUI_Scene2D.h"


class CScene2D : public CSingletonTemplate<CScene2D>, public CEntity2D
{
	friend CSingletonTemplate<CScene2D>;
public:
	// Init
	bool Init(void);

	// Update
	bool Update(const double dElapsedTime);

	// PreRender
	void PreRender(void);

	// Render
	void Render(void);

	// PostRender

	void PostRender(void);

	bool restarted = false;
	bool bShowCrafting = false;
	bool bSwordEquipped = false;
	float GetEquippedSwordDamage(void) const;
	void ResetEquippedWeapon(void);

protected:
	// Constructor
	CScene2D(void);
	void RenderCraftingScreen(void);
	void RenderShopScreen(void);
	void UpdateGipsyNPC(const double dElapsedTime);
	void RenderGipsyNPC(void);
	bool showYellow = false;
	bool showYellow2 = false;
	bool showYellow3 = false;
	bool showYellow4 = false;
	bool showYellow5 = false;
	// Destructor
	virtual ~CScene2D(void);

	// The handler containing the instance of the 2D Map
	CMap2D* pMap2D;
	// The handler containing the instance of CPlayer2Ds
	CPlayer2D* pPlayer2D;
	CMesh* pYellowMesh;
	CMesh* pSkillMesh1;
	CMesh* pSkillMesh2;
	CMesh* pSkillMesh3;
	CMesh* pSkillMesh4;
	CMesh* pSkillMesh5;
	unsigned int iTextureIDY;
	unsigned int iTextureID1;
	unsigned int iSkill1Texture;
	unsigned int iSwordAbilityTexture;
	unsigned int iStickTexture;
	unsigned int iSwordTexture;
	unsigned int iBowTexture;
	unsigned int iTextureID2;
	unsigned int iTextureID3;
	unsigned int iTextureID4;
	unsigned int iTextureID5;
	// =====================================================
// ⚔️ MOVESET VARIABLES
// Put inside Player2D.h
// =====================================================

// =========================================
// 🧨 PROJECTILES
// =========================================
	struct Projectile
	{
		glm::vec2 pos;
		glm::vec2 vel;
		float lifetime = 3.0f;
		bool active;
	};

	std::vector<Projectile> projectileList;
	float fProjectileCooldown = 0.0f;
	float fBlitzSpeed;
	// =========================================
	// 🪽 GLIDE
	// =========================================
	bool bGliding = false;


	// =========================================
	// ⚡ BLITZ
	// =========================================
	bool bBlitz = false;

	float fBlitzTimer = 0.0f;


	// =========================================
	// 🪝 GRAPPLE
	// =========================================
	bool bGrappling = false;

	glm::vec2 vec2GrappleTarget;
	unsigned int pLineTexture;
	bool bPreparingGrapple = false;

	glm::vec2 vec2PendingGrapple;
	// =========================================
	// 👻 PHANTOM
	// =========================================
	bool bPhantom = false;

	float fPhantomTimer = 0.0f;
	unsigned int iProjectileTexture;
	CMesh* pProjectileMesh;
	unsigned int iGlideTexture;
	CMesh* pGlideMesh;
	// =========================================
	// ⚔️ SKILL ICONS
	// =========================================
	bool bEnemyVisible = true;
	CPhysics2D cPhysics2D;
	CMesh* pLineMesh;
	int enemyDied = 0;
	std::vector<CEnemy2D*> enemyList;
	int iCurrentSkill = -1;
	int iCraftSlots[9] = { 0 };
	bool bShowShop = false;
	int iEquippedSwordTier = 0;

	enum class GipsyFSMState
	{
		IDLE,
		PLAYER_NEAR,
		SHOP_OPEN,
		CHEST_OPEN
	};

	GipsyFSMState eGipsyState = GipsyFSMState::IDLE;
	glm::vec2 vec2GipsyPosition = glm::vec2(0.0f);
	float fGipsyBobTimer = 0.0f;
	float fGipsyInteractRange = 95.0f;
	CMesh* pGipsyMesh = NULL;
	unsigned int iGipsyTexture = 0;
	unsigned int iGipsyIdleTextures[4] = { 0 };
	unsigned int iGipsyNearTextures[4] = { 0 };
	unsigned int iGipsyShopTextures[4] = { 0 };
	unsigned int iGipsyChestOpenTextures[4] = { 0 };
	int iGipsyFrame = 0;
	float fGipsyFrameTimer = 0.0f;
	float fGipsyChestOpenTimer = 0.0f;
	// Keyboard Controller singleton instance
	CKeyboardController* pKeyboardController;
	// Mouse Controller singleton instance
	CMouseController* pMouseController;
	CGUI_Scene2D* pGUI_Scene2D;
	bool bGameOver = false;
	bool bYouWin = false;

	bool bBossActive = false;
	bool bBossDead = false;
	glm::vec2 vec2BossPosition;
	glm::vec2 vec2BossVelocity;
	float fBossHealth = 100.0f;
	float fBossAttackCooldown = 2.0f;
	float fBossAttackTimer = 1.5f;
	float fBossDamageCooldown = 1.0f;
	float fBossDamageTimer = 0.0f;

	float fBridgeBuildTimer = 0.0f;
	int iBridgeBuilt = 0;
	int iBridgeRow = 4;
	int iBridgeStartCol = 4;
	int iBridgeEndCol = 26;

	CMesh* pBossMesh;
	unsigned int iBossTexture;
	glm::vec2 vec2KeyPosition;
	bool bKeyActive = true;
	CMesh* pKeyMesh;
	unsigned int iKeyTexture;
};

