/**
 CPlayer2D
 @brief A class representing the player object
 By: Toh Da Jun
 Date: Mar 2020
 */
#pragma once

 // Include Singleton template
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

// Include CEntity2D
#include "Primitives/Entity2D.h"

// Include the Map2D as we will use it to check the player's movements and actions
#include "Map2D.h"

// Include Keyboard controller
#include "Inputs\KeyboardController.h"
// Include Mouse controller
#include "Inputs\MouseController.h"

// Include Physics2D
#include "Physics2D.h"

#include <vector>

class CEnemy2D : public CSingletonTemplate<CEnemy2D>, public CEntity2D
{
	friend CSingletonTemplate<CEnemy2D>;
public:

	// Init
	bool Init(glm::vec2 startPos);

	// Reset
	bool Reset(glm::vec2 startPos);

	bool Update(const double dElapsedTime, glm::vec2 playerPos, const std::vector<CEnemy2D*>& enemyList);

	

	// PreRender
	void PreRender(void);

	glm::vec2 vec2MovementVelocity;

	// Render
	void Render(void);
	int iDirection = 0;
	// PostRender
	void PostRender(void);
	bool bGrappling = false;

	glm::vec2 vec2GrappleTarget;

	

	
	CPhysics2D cPhysics2D;

	glm::vec2 GetPosition() const;
	CEnemy2D(void);
	virtual ~CEnemy2D(void);
	void SetActive(bool bActive);
	bool IsActive(void) const;
protected:
	// Constructor
	bool bActive;
	MapSize mapsize;
	// Destructor
	float fDamageCooldown;
	float fDamageTimer;

	// Let player interact with the map
	void InteractWithMap(void);

	// Constant variable for jump speed
	const glm::vec2 vec2JumpSpeed = glm::vec2(0.0f, 300.0f);
	// Constant variable for walk speed
	glm::vec2 vec2WalkSpeed = glm::vec2(100.0f, 100.0f);
	bool bIsOnGround;
	// The vec2 which stores the halfsize of an Entity2D in the Map2D; with reference to the origin which is the centre.
	const glm::vec2 vec2HalfSize = glm::vec2(12.5f, 12.5f);

	float BlitzTimer = 5.0f;
	glm::vec2 vec2MultiplierSpeed;
	// Handler to the CMap2D instance
	CMap2D* pMap2D;
	CSettings* pSettings;

	float fSpeed;
	bool bMoveRight;

	enum class FSMState
	{
		PATROL,
		CHASE,
		JUMP_OBSTACLE
	};

	FSMState eFSMState;
	std::vector<glm::ivec2> pathTiles;
	float fPathRefreshTimer;
	float fJumpCooldown;

	void UpdateFSM(glm::vec2 playerPos, const double dElapsedTime);
	void RefreshPath(glm::vec2 playerPos);
	bool FindPath(glm::ivec2 startTile, glm::ivec2 goalTile, std::vector<glm::ivec2>& outPath);
	bool IsTileBlocked(int row, int col) const;
	bool HasWallAhead(float direction) const;
	bool HasGroundAhead(float direction) const;
	void ApplyMapCollision(const double dElapsedTime);
	void Jump(void);

	// Keyboard Controller singleton instance
	CKeyboardController* pKeyboardController;
	// Mouse Controller singleton instance
	CMouseController* pMouseController;
	// =====================================================
// SKILLS
// =====================================================

	// Physics

	// Current colour

};

