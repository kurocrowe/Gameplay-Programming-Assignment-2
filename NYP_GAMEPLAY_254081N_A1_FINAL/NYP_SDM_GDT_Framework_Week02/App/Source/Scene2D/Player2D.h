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
#include "Primitives/SpriteAnimation.h"

// Include InventoryManager
#include "InventoryManager.h"
// Include the Map2D as we will use it to check the player's movements and actions
#include "Map2D.h"

// Include Keyboard controller
#include "Inputs\KeyboardController.h"
// Include Mouse controller
#include "Inputs\MouseController.h"

// Include Physics2D
#include "Physics2D.h"

class CPlayer2D : public CSingletonTemplate<CPlayer2D>, public CEntity2D
{
	friend CSingletonTemplate<CPlayer2D>;
public:

	// Init
	bool Init(void);

	// Reset
	bool Reset(void);

	// Update
	bool Update(const double dElapsedTime);
	void PlayPunch(void);

	// PreRender
	void PreRender(void);

	// Render
	void Render(void);
	int iDirection = 0;
	glm::vec2 vec2MovementVelocity;
	// PostRender
	void PostRender(void);
	bool bGrappling = false;

	glm::vec2 vec2GrappleTarget;
	float fKnockbackTimer = 0.0f;
	bool bPhantom = false;
	bool active = true;
	float fPhantomTimer = 0.0f;
	float fPunchTimer = 0.0f;
	CPhysics2D cPhysics2D;

protected:
	// Constructor
	CPlayer2D(void);
	MapSize mapsize;
	// Destructor
	virtual ~CPlayer2D(void);

	// Let player interact with the map
	void InteractWithMap(void);

	void UpdateHealthLives(void);



	// Constant variable for jump speed
	const glm::vec2 vec2JumpSpeed = glm::vec2(0.0f,300.0f);
	// Constant variable for walk speed
	glm::vec2 vec2WalkSpeed = glm::vec2(100.0f, 100.0f);
	bool bIsOnGround;
	// The vec2 which stores the halfsize of an Entity2D in the Map2D; with reference to the origin which is the centre.
	const glm::vec2 vec2HalfSize = glm::vec2(12.5f, 12.5f);

	float BlitzTimer= 5.0f;
	glm::vec2 vec2MultiplierSpeed= glm::vec2 (1.f);
	// Handler to the CMap2D instance
	CMap2D* pMap2D;

	// Keyboard Controller singleton instance
	CKeyboardController* pKeyboardController;
	// Mouse Controller singleton instance
	CMouseController* pMouseController;
	//CS: Animated Sprite
	CSpriteAnimation* fighter;
	bool bShowInventory = false;
	// InventoryManager
	CInventoryManager* pInventoryManager;
	// InventoryItem
	CInventoryItem* pInventoryItem;

};

