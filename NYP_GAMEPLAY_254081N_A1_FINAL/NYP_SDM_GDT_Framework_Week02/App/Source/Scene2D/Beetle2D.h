#pragma once

#include "Primitives/Entity2D.h"
#include "Map2D.h"
#include "Physics2D.h"
#include <includes/glm.hpp>

class CBeetle2D : public CEntity2D
{
public:
	CBeetle2D(void);
	virtual ~CBeetle2D(void);

	bool Init(glm::vec2 startPos, glm::vec2 patrolHalfExtents);
	bool Reset(glm::vec2 startPos, glm::vec2 patrolHalfExtents);
	bool Update(const double dElapsedTime, glm::vec2 playerPos);

	void PreRender(void);
	void Render(void);
	void PostRender(void);

	glm::vec2 GetPosition(void) const;
	void SetActive(bool bActive);
	bool IsActive(void) const;

protected:
	enum class FSMState
	{
		IDLE,
		PATROL,
		ATTACK
	};

	void ChangeState(FSMState newState);
	void ClampToPatrolBounds(void);
	glm::vec2 GetPatrolMin(void) const;
	glm::vec2 GetPatrolMax(void) const;
	unsigned int GetCurrentTexture(void) const;

	CMap2D* pMap2D;
	CMesh* pBeetleMesh;
	unsigned int iMoveTextures[4];
	unsigned int iAttackTextures[6];
	bool bActive;
	FSMState eFSMState;
	glm::vec2 vec2StartPosition;
	glm::vec2 vec2PatrolHalfExtents;
	glm::vec2 vec2MovementVelocity;
	glm::vec2 vec2PatrolDirection;
	float fIdleTimer;
	float fDamageTimer;
	float fDamageCooldown;
	float fFrameTimer;
	int iFrame;
};