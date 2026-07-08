#pragma once

#include "DesignPatterns\SingletonTemplate.h"

#ifndef GLEW_STATIC
#include <GL/glew.h>
#define GLEW_STATIC
#endif

#include <includes/glm.hpp>
#include <includes/gtc/matrix_transform.hpp>
#include <includes/gtc/type_ptr.hpp>

#include "RenderControl\ShaderManager.h"
#include "Primitives/Entity2D.h"
#include "Map2D.h"
#include "Player2D.h"
#include "Inputs\KeyboardController.h"
#include "Inputs\MouseController.h"
#include "Enemy2D.h"
#include "GUI_Scene2D.h"

#include <vector>

class CScene2 : public CSingletonTemplate<CScene2>, public CEntity2D
{
	friend CSingletonTemplate<CScene2>;

public:
	bool Init(void);
	bool Update(const double dElapsedTime);
	void PreRender(void);
	void Render(void);
	void PostRender(void);
	bool bYouWin = false;
	bool bGameOver = false;
protected:
	CScene2(void);
	virtual ~CScene2(void);

	CMap2D* pMap2D;
	CPlayer2D* pPlayer2D;
	CKeyboardController* pKeyboardController;
	CMouseController* pMouseController;
	CGUI_Scene2D* pGUI_Scene2D;

	bool showYellow = false;
	bool showYellow2 = false;
	bool showYellow3 = false;
	bool showYellow4 = false;
	bool showYellow5 = false;

	CMesh* pYellowMesh;
	CMesh* pSkillMesh1;
	CMesh* pSkillMesh2;
	CMesh* pSkillMesh3;
	CMesh* pSkillMesh4;
	CMesh* pSkillMesh5;

	unsigned int iTextureIDY;
	unsigned int iTextureID1;
	unsigned int iTextureID2;
	unsigned int iTextureID3;
	unsigned int iTextureID4;
	unsigned int iTextureID5;

	struct Projectile
	{
		glm::vec2 pos;
		glm::vec2 vel;
		float lifetime = 3.0f;
		bool active = false;
	};

	std::vector<Projectile> projectileList;
	float fProjectileCooldown = 0.0f;

	CMesh* pProjectileMesh;
	unsigned int iProjectileTexture;

	bool bGliding = false;
	CMesh* pGlideMesh;
	unsigned int iGlideTexture;

	bool bBlitz = false;
	float fBlitzTimer = 0.0f;
	float fBlitzSpeed = 0.0f;

	bool bGrappling = false;
	bool bPreparingGrapple = false;
	glm::vec2 vec2GrappleTarget;
	glm::vec2 vec2PendingGrapple;
	CMesh* pLineMesh;
	unsigned int pLineTexture;

	bool bPhantom = false;
	float fPhantomTimer = 0.0f;

	std::vector<CEnemy2D*> enemyList;
	int iCurrentSkill = -1;

	CPhysics2D cPhysics2D;

	bool bLevel2BossFight = false;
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
	int iBridgeRow =4;
	int iBridgeStartCol = 4;
	int iBridgeEndCol = 26;

	CMesh* pBossMesh;
	unsigned int iBossTexture;
	glm::vec2 vec2KeyPosition;
	bool bKeyActive = true;
	CMesh* pKeyMesh;
	unsigned int iKeyTexture;
	glm::vec2 vec2ArrowPos;
	float arrowAngle;
	CMesh* pArrowMesh;
	unsigned int iArrowTexture;
	bool bShowArrow = false;
};