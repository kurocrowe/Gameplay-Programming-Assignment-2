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
#include <limits>
#include <vector>
#include "Player2D.h"
using namespace std;
using namespace std::placeholders;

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
	// Clear both axes so ladder velocity does not remain after climbing.
	vec2MovementVelocity = glm::vec2(0.0f);

	if (fDamageTimer > 0.0f)
		fDamageTimer -= (float)dElapsedTime;
	if (fJumpCooldown > 0.0f)
		fJumpCooldown -= (float)dElapsedTime;

	UpdateFSM(playerPos, dElapsedTime);

	// Separation is disabled while climbing so nearby enemies cannot push this
	// enemy away from the centre of the ladder.
	if (eFSMState != FSMState::CLIMB)
	{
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
	const float distance = glm::distance(playerPos, vec2Position);
	const bool playerDetected = distance < 300.0f;

	eFSMState = playerDetected ? FSMState::CHASE : FSMState::PATROL;

	fPathRefreshTimer -= static_cast<float>(dElapsedTime);
	if (playerDetected && fPathRefreshTimer <= 0.0f)
	{
		RefreshPath(playerPos);
		fPathRefreshTimer = 0.35f;
	}

	// Discard every path node already reached by the enemy.
	while (!pathTiles.empty())
	{
		const glm::ivec2 tile = pathTiles.front();
		const glm::vec2 tilePosition(
			tile.x * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x,
			tile.y * pMap2D->GetTileSize().y + pMap2D->GetTileHalfSize().y);

		if (glm::distance(tilePosition, vec2Position) >= 12.0f)
			break;

		pathTiles.erase(pathTiles.begin());
	}

	if (playerDetected && !pathTiles.empty())
	{
		const glm::ivec2 nextTile = pathTiles.front();
		const glm::vec2 nextPosition(
			nextTile.x * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x,
			nextTile.y * pMap2D->GetTileSize().y + pMap2D->GetTileHalfSize().y);
		const glm::vec2 difference = nextPosition - vec2Position;

		// A vertical A* step is followed as a CLIMB action.
		if (std::abs(difference.y) > 6.0f &&
			(IsOnLadder() || IsLadderTile(nextTile.y, nextTile.x)))
		{
			eFSMState = FSMState::CLIMB;

			const float ladderCentreX =
				nextTile.x * pMap2D->GetTileSize().x + pMap2D->GetTileHalfSize().x;
			const float horizontalDifference = ladderCentreX - vec2Position.x;

			if (std::abs(horizontalDifference) > 2.0f)
			{
				vec2MovementVelocity.x =
					(horizontalDifference > 0.0f ? 1.0f : -1.0f) * fSpeed * 0.65f;
			}
			else
			{
				vec2Position.x = ladderCentreX;
				vec2MovementVelocity.x = 0.0f;
			}

			vec2MovementVelocity.y =
				(difference.y > 0.0f ? 1.0f : -1.0f) * fSpeed * 0.75f;
			return;
		}

		const float direction = difference.x >= 0.0f ? 1.0f : -1.0f;
		bMoveRight = direction > 0.0f;
		vec2MovementVelocity.x = direction * fSpeed * 1.15f;
		return;
	}

	if (eFSMState == FSMState::CHASE)
	{
		const float direction = playerPos.x >= vec2Position.x ? 1.0f : -1.0f;
		bMoveRight = direction > 0.0f;
		vec2MovementVelocity.x = direction * fSpeed * 1.15f;
		return;
	}

	float direction = bMoveRight ? 1.0f : -1.0f;
	if (HasWallAhead(direction) || !HasGroundAhead(direction))
	{
		bMoveRight = !bMoveRight;
		direction = bMoveRight ? 1.0f : -1.0f;
	}
	vec2MovementVelocity.x = direction * fSpeed * 0.55f;
}

void CEnemy2D::RefreshPath(glm::vec2 playerPos)
{
	int startX = 0;
	int startY = 0;
	int goalX = 0;
	int goalY = 0;

	if (!pMap2D->GetTileIndexAtPosition(vec2Position, startX, startY) ||
		!pMap2D->GetTileIndexAtPosition(playerPos, goalX, goalY))
	{
		pathTiles.clear();
		return;
	}

	const std::vector<glm::vec2> path = FindPathAStar(
		glm::vec2(startX, startY),
		glm::vec2(goalX, goalY),
		heuristic::manhattan,
		1);

	pathTiles.clear();
	pathTiles.reserve(path.size());
	for (const glm::vec2& tile : path)
		pathTiles.emplace_back((int)tile.x, (int)tile.y);
}



std::vector<glm::vec2> CEnemy2D::FindPathAStar(const glm::vec2& startPos,
	const glm::vec2& targetPos,
	HeuristicFunction heuristicFunc,
	const int weight)
{
	// Check if the startPos and targetPost are blocked
	if (isBlocked((unsigned int)startPos.y, (unsigned int)startPos.x) ||
		(isBlocked((unsigned int)targetPos.y, (unsigned int)targetPos.x)))
	{
		cout << "Invalid start or target position." << endl;
		// Return an empty path
		std::vector<glm::vec2> path;
		return path;
	}

	// Set up the variables and lists
	vec2StartPos = startPos;
	vec2TargetPos = targetPos;
	iWeight = weight;
	m_heuristic = std::bind(heuristicFunc, _1, _2, _3);

	// Reset AStar lists
	ResetAStarLists();

	// Add the start pos to 2 lists
	vCameFromList[ConvertTo1D(vec2StartPos)].parent = vec2StartPos;
	pqOpenList.push(EnemyAStarGrid(vec2StartPos, 0));

	unsigned int fNew, gNew, hNew;
	glm::vec2 currentPos;

	// Start the path finding...
	bool pathFound = false;
	while (!pqOpenList.empty())
	{
		// Get the node with the least f value
		currentPos = pqOpenList.top().pos;
		//cout << endl << "*** New position to check: " << currentPos.x << ", " << currentPos.y << endl;
		//cout << "*** targetPos: " << vec2TargetPos.x << ", " << vec2TargetPos.y << endl;

		// If the targetPos was reached, then quit this loop
		if (currentPos == vec2TargetPos)
		{
			pathFound = true;
			//cout << "=== Found the targetPos: " << vec2TargetPos.x << ", " << vec2TargetPos.y << endl;
			while (pqOpenList.size() != 0)
				pqOpenList.pop();
			break;
		}

		pqOpenList.pop();
		vClosedList[ConvertTo1D(currentPos)] = true;

		// Check the neighbors of the current node
		for (unsigned int i = 0; i < iNumDirections; ++i)
		{
			const auto neighborPos = currentPos + vDirections[i];

			// Enemies may change grid rows only when the current or destination
			// tile is a ladder. This prevents A* from routing vertically through air.
			const bool verticalMovement =
				static_cast<int>(neighborPos.x) == static_cast<int>(currentPos.x) &&
				static_cast<int>(neighborPos.y) != static_cast<int>(currentPos.y);
			if (verticalMovement)
			{
				const bool currentIsLadder = IsLadderTile(
					static_cast<int>(currentPos.y), static_cast<int>(currentPos.x));
				const bool neighbourIsLadder = IsLadderTile(
					static_cast<int>(neighborPos.y), static_cast<int>(neighborPos.x));

				if (!currentIsLadder && !neighbourIsLadder)
					continue;
			}

			if (!isValid(neighborPos) ||
				isBlocked((unsigned int)neighborPos.y, (unsigned int)neighborPos.x))
			{
				continue;
			}

			const int neighborIndex = ConvertTo1D(neighborPos);
			if (vClosedList[neighborIndex])
				continue;

			gNew = vCameFromList[ConvertTo1D(currentPos)].g + 1;
			hNew = m_heuristic(neighborPos, vec2TargetPos, iWeight);
			fNew = gNew + hNew;

			if (vCameFromList[neighborIndex].f == 0 || fNew < vCameFromList[neighborIndex].f)
			{
				//cout << "Adding to Open List: " << neighborPos.x << ", " << neighborPos.y;
				//cout << ". [ f : " << fNew << ", g : " << gNew << ", h : " << hNew << "]" << endl;
				pqOpenList.push(EnemyAStarGrid(neighborPos, fNew));
				vCameFromList[neighborIndex] = { neighborPos, currentPos, fNew, gNew, hNew };
			}
			else
			{
				//cout << "Not adding this" << endl;
			}
		}
		//system("pause");
	}

	return pathFound ? BuildPath() : std::vector<glm::vec2>{};
}

/**
 @brief Build a path
 */
std::vector<glm::vec2> CEnemy2D::BuildPath() const
{
	std::vector<glm::vec2> path;
	auto currentPos = vec2TargetPos;
	auto currentIndex = ConvertTo1D(currentPos);

	while (!(vCameFromList[currentIndex].parent == currentPos))
	{
		path.push_back(currentPos);
		currentPos = vCameFromList[currentIndex].parent;
		currentIndex = ConvertTo1D(currentPos);
	}

	// If the path has only 1 entry, then it is the the target position
	if (path.size() == 1)
	{
		// if vec2StartPos is next to vec2TargetPos, then having 1 path point is OK
		if (iNumDirections == 4)
		{
			if (abs(vec2TargetPos.y - vec2StartPos.y) + abs(vec2TargetPos.x - vec2StartPos.x) > 1)
				path.clear();
		}
		else
		{
			if (abs(vec2TargetPos.y - vec2StartPos.y) + abs(vec2TargetPos.x - vec2StartPos.x) > 2)
				path.clear();
			else if (abs(vec2TargetPos.y - vec2StartPos.y) + abs(vec2TargetPos.x - vec2StartPos.x) > 1)
				path.clear();
		}
	}
	else
		std::reverse(path.begin(), path.end());

	return path;
}

/**
 @brief Toggle the checks for diagonal movements
 */
void CEnemy2D::SetDiagonalMovement(const bool bEnable)
{
	iNumDirections = (bEnable) ? 8 : 4;
}

/**
 @brief Print out the details about this class instance in the console
 */
void CEnemy2D::PrintSelf(void) const
{
	cout << endl << "CEnemy2D AStar" << endl;
	cout << "pqOpenList: " << pqOpenList.size() << endl;
	cout << "vCameFromList: " << vCameFromList.size() << endl;
	cout << "vClosedList: " << vClosedList.size() << endl;
}


/**
 @brief Check if a position is valid
 */
bool CEnemy2D::isValid(const glm::vec2& pos) const
{
	return (pos.x >= 0) && (pos.x < pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_XAXIS", 32)) &&
		(pos.y >= 0) && (pos.y < pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_YAXIS", 24));
}

/**
 @brief Check if a grid is blocked
 */
bool CEnemy2D::isBlocked(const unsigned int uiRow, const unsigned int uiCol, const bool bInvert) const
{
	const int rows = (int)pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_YAXIS", 24);
	const int cols = (int)pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_XAXIS", 32);
	if (uiRow >= (unsigned int)rows || uiCol >= (unsigned int)cols)
		return true;

	const int value = pMap2D->GetMapInfo((int)uiRow, (int)uiCol, true);

	// Tile 105 is a ladder and must remain traversable for A*.
	if (value == 105)
		return false;

	return value >= 100 && value < 200;
}

/**
 @brief Returns a 1D index based on a 2D coordinate using row-major layout
 @param pos A const glm::vec2& variable containing the position to convert to 1D
 @return The int value containing the 1D value
 */
int CEnemy2D::ConvertTo1D(const glm::vec2& pos) const
{
	//return (pos.y * m_dimensions.x) + pos.x;
	return (int)((pos.y * pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_XAXIS", 32)) + pos.x);
}

/**
 @brief Delete AStar lists
 @return true is successfully delete the AStar Lists, otherwise false.
 */
bool CEnemy2D::DeleteAStarLists(void)
{
	// Delete pqOpenList
	while (pqOpenList.size() != 0)
		pqOpenList.pop();
	// Delete vCameFromList
	vCameFromList.clear();
	// Delete vClosedList
	vClosedList.clear();

	return true;
}

/**
 @brief Reset AStar lists
 @return true is successfully reset the AStar Lists, otherwise false.
 */
bool CEnemy2D::ResetAStarLists(void)
{
	// Delete pqOpenList
	while (pqOpenList.size() != 0)
		pqOpenList.pop();
	const int rows = (int)pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_YAXIS", 24);
	const int cols = (int)pSettings->cSimpleIniA.GetIntValue("NumTiles", "NUM_TILES_XAXIS", 32);
	const size_t tileCount = (size_t)rows * (size_t)cols;
	vCameFromList.assign(tileCount, EnemyAStarNode{});
	vClosedList.assign(tileCount, false);

	return true;
}

/**
 @brief manhattan calculation method for calculation of h
 @return An unsigned int of the value of h
 */
unsigned int heuristic::manhattan(const glm::vec2& v1, const glm::vec2& v2, int weight)
{
	glm::vec2 delta = v2 - v1;
	return static_cast<unsigned int>(weight * (std::abs(delta.x) + std::abs(delta.y)));
}

/**
 @brief euclidean calculation method for calculation of h
 @return An unsigned int of the value of h
 */
unsigned int heuristic::euclidean(const glm::vec2& v1, const glm::vec2& v2, int weight)
{
	glm::vec2 delta = v2 - v1;
	return static_cast<unsigned int>(weight * sqrt((delta.x * delta.x) + (delta.y * delta.y)));
}

bool CEnemy2D::IsLadderTile(int row, int col) const
{
	const int rows = (int)pSettings->cSimpleIniA.GetIntValue(
		"NumTiles", "NUM_TILES_YAXIS", 24);
	const int cols = (int)pSettings->cSimpleIniA.GetIntValue(
		"NumTiles", "NUM_TILES_XAXIS", 32);

	if (row < 0 || row >= rows || col < 0 || col >= cols)
		return false;

	return pMap2D->GetMapInfo(row, col, true) == 105;
}

bool CEnemy2D::IsOnLadder() const
{
	int col = 0;
	int row = 0;
	if (pMap2D->GetTileIndexAtPosition(vec2Position, col, row) &&
		IsLadderTile(row, col))
	{
		return true;
	}

	// Checking the feet lets the FSM enter a ladder cleanly from a platform.
	const glm::vec2 feetPosition =
		vec2Position - glm::vec2(0.0f, vec2HalfSize.y * 0.75f);
	if (pMap2D->GetTileIndexAtPosition(feetPosition, col, row))
		return IsLadderTile(row, col);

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
	// Goombas stay grounded in the platformer maze; beetles are the flying enemy.
	fJumpCooldown = 0.0f;
}

void CEnemy2D::ApplyMapCollision(const double dElapsedTime)
{
	if (eFSMState == FSMState::CLIMB)
	{
		// Gravity is disabled during a ladder action.
		cPhysics2D.SetHorizontalStatus(
			(std::abs(vec2MovementVelocity.x) > 0.01f)
			? CPhysics2D::HORIZONTALSTATUS::WALK
			: CPhysics2D::HORIZONTALSTATUS::IDLE);
		cPhysics2D.SetVerticalStatus(CPhysics2D::VERTICALSTATUS::IDLE);
		cPhysics2D.SetInitialVelocity(glm::vec2(0.0f));
		cPhysics2D.SetFinalVelocity(glm::vec2(0.0f));

		vec2Position += vec2MovementVelocity * static_cast<float>(dElapsedTime);
		pMap2D->Constraint(vec2Position);
		return;
	}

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
