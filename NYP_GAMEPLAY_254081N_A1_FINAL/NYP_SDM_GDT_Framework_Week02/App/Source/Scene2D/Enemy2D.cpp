// Enemy2D.cpp
#include "Enemy2D.h"

#include "RenderControl/ShaderManager.h"
#include "System/ImageLoader.h"
#include "Primitives/MeshBuilder.h"
#include "InventoryManager.h"
#include "InventoryItem.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <queue>
#include "Player2D.h"
using namespace std;

CEnemy2D::CEnemy2D()
	: pMap2D(NULL)
	, pSettings(NULL)
{
	
	fSpeed = 100.0f;
	bMoveRight = true;
	fDamageCooldown = 1.0f; // 1 second
	fDamageTimer = 0.0f;
	bActive = true;
	eFSMState = FSMState::PATROL;
	fPathRefreshTimer = 0.0f;
	fJumpCooldown = 0.0f;
}

CEnemy2D::~CEnemy2D()
{
	glDeleteVertexArrays(1, &VAO);
}

// Enemy2D.cpp

bool CEnemy2D::Init(glm::vec2 startPos)
{
	pSettings = CSettings::GetInstance();
	pMap2D = CMap2D::GetInstance();

	sShaderName = "Shader2D";

	this->vec2Position = startPos;

	// REMOVE gravity at spawn
	vec2MovementVelocity = glm::vec2(0.0f);

	// REMOVE THIS
	// cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);

	// REPLACE WITH
	cPhysics2D.SetVerticalStatus(
		CPhysics2D::VERTICALSTATUS::IDLE
	);

	// projection
	projection = glm::ortho(
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue(
			"Size",
			"iWindowWidth",
			800.0f
		),
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue(
			"Size",
			"iWindowHeight",
			600.0f
		),
		-1.0f,
		1.0f
	);

	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	iTextureID =
		CImageLoader::GetInstance()->LoadTextureGetID(
			"Image/goomba.tga",
			true
		);
	
	p2DMesh =
		CMeshBuilder::GenerateQuad(
			glm::vec4(1, 1, 1, 1),
			1,
			1
		);

	vec4ColourTint = glm::vec4(1, 1, 1, 1);

	return true;
}
// Enemy2D.cpp

bool CEnemy2D::Reset(glm::vec2 startPos)
{
	bActive = true;

	// Reset position
	vec2Position = startPos;

	// Reset velocity
	vec2MovementVelocity = glm::vec2(0.0f);

	// Reset AI state
	bMoveRight = true;
	eFSMState = FSMState::PATROL;
	pathTiles.clear();
	fPathRefreshTimer = 0.0f;
	fJumpCooldown = 0.0f;

	// Reset colour
	vec4ColourTint = glm::vec4(1, 1, 1, 1);

	// Reset physics
	cPhysics2D.SetHorizontalStatus(
		CPhysics2D::HORIZONTALSTATUS::IDLE
	);

	cPhysics2D.SetVerticalStatus(
		CPhysics2D::VERTICALSTATUS::IDLE
	);
	cPhysics2D.SetInitialVelocity(glm::vec2(0.0f));
	cPhysics2D.SetFinalVelocity(glm::vec2(0.0f));
	fDamageTimer = 0.0f;
	return true;
}
bool CEnemy2D::Update(const double dElapsedTime, glm::vec2 playerPos, const std::vector<CEnemy2D*>& enemyList)
{
	vec2MovementVelocity.x = 0.0f;

	if (fDamageTimer > 0.0f)
		fDamageTimer -= (float)dElapsedTime;
	if (fJumpCooldown > 0.0f)
		fJumpCooldown -= (float)dElapsedTime;

	UpdateFSM(playerPos, dElapsedTime);

	const float separationDistance = 80.0f;
	const float pushStrength = 140.0f;
	for (CEnemy2D* otherEnemy : enemyList)
	{
		if (otherEnemy == this || otherEnemy == NULL || !otherEnemy->IsActive())
			continue;

		glm::vec2 offset = vec2Position - otherEnemy->vec2Position;
		float d = glm::length(offset);
		if (d > 0.0f && d < separationDistance)
		{
			float pushAmount = (separationDistance - d) / separationDistance;
			vec2MovementVelocity.x += (offset.x < 0.0f ? -1.0f : 1.0f) * pushStrength * pushAmount;
		}
	}

	ApplyMapCollision(dElapsedTime);

	if (glm::distance(vec2Position, playerPos) < 25.0f &&
		fDamageTimer <= 0.0f)
	{
		CInventoryItem* pInventoryItem =
			CInventoryManager::GetInstance()->GetItem("Health");

		if (pInventoryItem && !CPlayer2D::GetInstance()->bPhantom)
			pInventoryItem->Remove(10);

		fDamageTimer = fDamageCooldown;
	}

	InteractWithMap();
	return true;
}

void CEnemy2D::UpdateFSM(glm::vec2 playerPos, const double dElapsedTime)
{
	float distance = glm::distance(playerPos, vec2Position);

	if (distance < 220.0f && std::abs(playerPos.y - vec2Position.y) < 90.0f)
		eFSMState = FSMState::CHASE;
	else if (eFSMState != FSMState::JUMP_OBSTACLE)
		eFSMState = FSMState::PATROL;

	fPathRefreshTimer -= (float)dElapsedTime;
	if (eFSMState == FSMState::CHASE && fPathRefreshTimer <= 0.0f)
	{
		RefreshPath(playerPos);
		fPathRefreshTimer = 0.45f;
	}

	float direction = bMoveRight ? 1.0f : -1.0f;

	if (eFSMState == FSMState::CHASE && !pathTiles.empty())
	{
		glm::ivec2 nextTile = pathTiles.front();
		glm::vec2 nextPos(
			nextTile.x * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x,
			nextTile.y * pMap2D->GetTileSize().y + pMap2D->GetTileHalfSize().y);

		if (glm::distance(nextPos, vec2Position) < 18.0f)
			pathTiles.erase(pathTiles.begin());

		if (!pathTiles.empty())
			direction = (nextPos.x >= vec2Position.x) ? 1.0f : -1.0f;
		else
			direction = (playerPos.x >= vec2Position.x) ? 1.0f : -1.0f;
	}
	else if (eFSMState == FSMState::CHASE)
	{
		direction = (playerPos.x >= vec2Position.x) ? 1.0f : -1.0f;
	}

	if (eFSMState == FSMState::PATROL)
	{
		if (HasWallAhead(direction) || !HasGroundAhead(direction))
		{
			bMoveRight = !bMoveRight;
			direction = bMoveRight ? 1.0f : -1.0f;
		}
		vec2MovementVelocity.x = direction * fSpeed * 0.55f;
	}
	else
	{
		bMoveRight = direction > 0.0f;
		vec2MovementVelocity.x = direction * fSpeed * 1.15f;

		if (HasWallAhead(direction) &&
			fJumpCooldown <= 0.0f &&
			cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
		{
			eFSMState = FSMState::JUMP_OBSTACLE;
			Jump();
		}
	}

	if (eFSMState == FSMState::JUMP_OBSTACLE &&
		cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
	{
		eFSMState = (distance < 220.0f && std::abs(playerPos.y - vec2Position.y) < 90.0f) ? FSMState::CHASE : FSMState::PATROL;
	}
}

void CEnemy2D::RefreshPath(glm::vec2 playerPos)
{
	int enemyX = 0;
	int enemyY = 0;
	int playerX = 0;
	int playerY = 0;

	if (!pMap2D->GetTileIndexAtPosition(vec2Position, enemyX, enemyY) ||
		!pMap2D->GetTileIndexAtPosition(playerPos, playerX, playerY))
		return;

	std::vector<glm::ivec2> newPath;
	if (FindPath(glm::ivec2(enemyX, enemyY), glm::ivec2(playerX, playerY), newPath))
		pathTiles = newPath;
}

bool CEnemy2D::FindPath(glm::ivec2 startTile, glm::ivec2 goalTile, std::vector<glm::ivec2>& outPath)
{
	const int maxCols = pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_XAXIS", 32);
	const int maxRows = pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_YAXIS", 24);
	const int maxSearchDistance = 12;

	struct Node
	{
		glm::ivec2 pos;
		int parent;
		int g;
		int h;
	};

	std::vector<Node> nodes;
	std::vector<int> open;
	bool closed[24][32] = {};

	nodes.push_back({ startTile, -1, 0, std::abs(goalTile.x - startTile.x) + std::abs(goalTile.y - startTile.y) });
	open.push_back(0);

	const glm::ivec2 dirs[4] = {
		glm::ivec2(1, 0),
		glm::ivec2(-1, 0),
		glm::ivec2(0, 1),
		glm::ivec2(0, -1)
	};

	while (!open.empty())
	{
		int bestOpen = 0;
		for (int i = 1; i < (int)open.size(); ++i)
		{
			Node& a = nodes[open[i]];
			Node& b = nodes[open[bestOpen]];
			if (a.g + a.h < b.g + b.h)
				bestOpen = i;
		}

		int currentIndex = open[bestOpen];
		open.erase(open.begin() + bestOpen);
		Node current = nodes[currentIndex];

		if (current.pos.x < 0 || current.pos.x >= maxCols ||
			current.pos.y < 0 || current.pos.y >= maxRows)
			continue;

		if (closed[current.pos.y][current.pos.x])
			continue;
		closed[current.pos.y][current.pos.x] = true;

		if (current.pos == goalTile || current.g >= maxSearchDistance)
		{
			outPath.clear();
			int trace = currentIndex;
			while (trace >= 0)
			{
				outPath.insert(outPath.begin(), nodes[trace].pos);
				trace = nodes[trace].parent;
			}
			if (!outPath.empty())
				outPath.erase(outPath.begin());
			return true;
		}

		for (int i = 0; i < 4; ++i)
		{
			glm::ivec2 next = current.pos + dirs[i];
			if (next.x < 0 || next.x >= maxCols || next.y < 0 || next.y >= maxRows)
				continue;
			if (closed[next.y][next.x] || IsTileBlocked(next.y, next.x))
				continue;

			int h = std::abs(goalTile.x - next.x) + std::abs(goalTile.y - next.y);
			nodes.push_back({ next, currentIndex, current.g + 1, h });
			open.push_back((int)nodes.size() - 1);
		}
	}

	return false;
}

bool CEnemy2D::IsTileBlocked(int row, int col) const
{
	int tile = pMap2D->GetMapInfo(row, col, true);
	return tile == 100 || tile == 102;
}

bool CEnemy2D::HasWallAhead(float direction) const
{
	glm::vec2 probe = vec2Position + glm::vec2(direction * (vec2HalfSize.x + 6.0f), 0.0f);
	int x = 0;
	int y = 0;
	if (!pMap2D->GetTileIndexAtPosition(probe, x, y))
		return true;
	return IsTileBlocked(y, x);
}

bool CEnemy2D::HasGroundAhead(float direction) const
{
	glm::vec2 probe = vec2Position + glm::vec2(direction * (vec2HalfSize.x + 8.0f), -(vec2HalfSize.y + 8.0f));
	int x = 0;
	int y = 0;
	if (!pMap2D->GetTileIndexAtPosition(probe, x, y))
		return false;
	return IsTileBlocked(y, x);
}

void CEnemy2D::Jump(void)
{
	cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::JUMP);
	cPhysics2D.SetInitialVelocity(glm::vec2(0.0f, 360.0f));
	cPhysics2D.SetNewJump(true);
	fJumpCooldown = 0.7f;
}

void CEnemy2D::ApplyMapCollision(const double dElapsedTime)
{
	cPhysics2D.SetHorizontalStatus(
		(std::abs(vec2MovementVelocity.x) > 0.01f)
		? CPhysics2D::HORIZONTALSTATUS::WALK
		: CPhysics2D::HORIZONTALSTATUS::IDLE);

	if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::IDLE)
	{
		glm::vec2 vec2InAirPosition = vec2Position - glm::vec2(0.0f, vec2HalfSize.y + 2.0f);
		float fGroundCollisionY = 0.0f;
		if (pMap2D->CheckVerticalCollision(vec2Position, vec2HalfSize, vec2InAirPosition, fGroundCollisionY) == CSettings::RESULTS::NEGATIVE)
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);
	}

	if (cPhysics2D.GetVerticalStatus() >= CPhysics2D::VERTICALSTATUS::JUMP &&
		cPhysics2D.GetVerticalStatus() <= CPhysics2D::VERTICALSTATUS::FALL)
	{
		cPhysics2D.AddElapsedTime((float)dElapsedTime);
		cPhysics2D.Update(dElapsedTime);
		vec2MovementVelocity += cPhysics2D.GetFinalVelocity();

		if (cPhysics2D.GetVerticalStatus() >= CPhysics2D::VERTICALSTATUS::JUMP &&
			cPhysics2D.GetVerticalStatus() <= CPhysics2D::VERTICALSTATUS::DOUBLEJUMP &&
			cPhysics2D.GetFinalVelocity().y < 0.0f)
		{
			cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL, false);
		}
	}

	glm::vec2 vec2NewPosition = vec2Position + vec2MovementVelocity * (float)dElapsedTime;
	float fCollisionCoordX = 0.0f;
	float fCollisionCoordY = 0.0f;

	if (cPhysics2D.GetHorizontalStatus() == CPhysics2D::HORIZONTALSTATUS::WALK &&
		pMap2D->CheckHorizontalCollision(vec2Position, vec2HalfSize, vec2NewPosition, fCollisionCoordX) == CSettings::RESULTS::POSITIVE)
	{
		cPhysics2D.SetHorizontalStatus(CPhysics2D::HORIZONTALSTATUS::IDLE);
		bMoveRight = !bMoveRight;
	}

	if ((cPhysics2D.GetVerticalStatus() >= CPhysics2D::VERTICALSTATUS::JUMP) &&
		(cPhysics2D.GetVerticalStatus() <= CPhysics2D::VERTICALSTATUS::DOUBLEJUMP) &&
		pMap2D->CheckVerticalCollision(vec2Position, vec2HalfSize, vec2NewPosition, fCollisionCoordY) == CSettings::RESULTS::POSITIVE)
	{
		cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::FALL);
	}
	else if (cPhysics2D.GetVerticalStatus() == CPhysics2D::VERTICALSTATUS::FALL &&
		pMap2D->CheckVerticalCollision(vec2Position, vec2HalfSize, vec2NewPosition, fCollisionCoordY) == CSettings::RESULTS::POSITIVE)
	{
		cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
		vec2MovementVelocity.y = 0.0f;
	}

	vec2Position = vec2NewPosition;
	pMap2D->Constraint(vec2Position);
}
void CEnemy2D::PreRender()
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	CShaderManager::GetInstance()->Use(sShaderName);
}

void CEnemy2D::Render()
{
	model = glm::mat4(1.0f);

	model = glm::translate(
		model,
		glm::vec3(vec2Position, 0.0f)
	);

	model = glm::scale(
		model,
		glm::vec3(25.0f, 25.0f, 1.0f)
	);

	CShaderManager::GetInstance()->Use(sShaderName);

	CShaderManager::GetInstance()->pActiveShader->setMat4("model", model);
	CShaderManager::GetInstance()->pActiveShader->setMat4("projection", projection);

	CShaderManager::GetInstance()->pActiveShader->setVec4(
		"colourTint",
		vec4ColourTint
	);

	CShaderManager::GetInstance()->pActiveShader->setInt("image", 0);

	glActiveTexture(GL_TEXTURE0);

	glBindTexture(
		GL_TEXTURE_2D,
		iTextureID
	);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();
}

void CEnemy2D::PostRender()
{
	glDisable(GL_BLEND);
}


glm::vec2 CEnemy2D::GetPosition() const
{
	return vec2Position;
}

void CEnemy2D::InteractWithMap()
{
	int x = 0;
	int y = 0;

	pMap2D->GetTileIndexAtPosition(vec2Position, x, y);
}
void CEnemy2D::SetActive(bool bActive)
{
	this->bActive = bActive;
}

bool CEnemy2D::IsActive(void) const
{
	return bActive;
}
