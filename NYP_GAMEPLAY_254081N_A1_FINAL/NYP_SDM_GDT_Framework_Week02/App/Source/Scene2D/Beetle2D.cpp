#include "Beetle2D.h"

#include "InventoryItem.h"
#include "InventoryManager.h"
#include "Player2D.h"
#include "Primitives/MeshBuilder.h"
#include "RenderControl/ShaderManager.h"
#include "System/ImageLoader.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

CBeetle2D::CBeetle2D(void)
	: pMap2D(NULL)
	, pBeetleMesh(NULL)
	, bActive(true)
	, eFSMState(FSMState::IDLE)
	, vec2StartPosition(0.0f)
	, vec2PatrolHalfExtents(90.0f, 45.0f)
	, vec2MovementVelocity(0.0f)
	, vec2PatrolDirection(1.0f, 0.35f)
	, fIdleTimer(0.0f)
	, fDamageTimer(0.0f)
	, fDamageCooldown(1.0f)
	, fFrameTimer(0.0f)
	, iFrame(0)
{
	for (int i = 0; i < 4; i++)
		iMoveTextures[i] = 0;
	for (int i = 0; i < 6; i++)
		iAttackTextures[i] = 0;
}

CBeetle2D::~CBeetle2D(void)
{
	if (pBeetleMesh)
	{
		delete pBeetleMesh;
		pBeetleMesh = NULL;
	}

	p2DMesh = NULL;
	glDeleteVertexArrays(1, &VAO);
}

bool CBeetle2D::Init(glm::vec2 startPos, glm::vec2 patrolHalfExtents)
{
	pSettings = CSettings::GetInstance();
	pMap2D = CMap2D::GetInstance();
	sShaderName = "Shader2D";

	projection = glm::ortho(
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f),
		0.0f,
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f),
		-1.0f,
		1.0f);

	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	pBeetleMesh = CMeshBuilder::GenerateQuad(glm::vec4(1, 1, 1, 1), 1, 1);
	if (pBeetleMesh == NULL)
		return false;

	for (int i = 0; i < 4; i++)
	{
		std::string path = "Image/insect/BeetleMove_" + std::to_string(i) + ".png";
		iMoveTextures[i] = CImageLoader::GetInstance()->LoadTextureGetID(path.c_str(), true);
		if (iMoveTextures[i] == 0)
			std::cout << "Unable to load " << path << std::endl;
	}

	for (int i = 0; i < 6; i++)
	{
		std::string path = "Image/insect/BeetleAttack_" + std::to_string(i) + ".png";
		iAttackTextures[i] = CImageLoader::GetInstance()->LoadTextureGetID(path.c_str(), true);
		if (iAttackTextures[i] == 0)
			std::cout << "Unable to load " << path << std::endl;
	}

	if (iMoveTextures[0] == 0)
	{
		iMoveTextures[0] = CImageLoader::GetInstance()->LoadTextureGetID("Image/insect/Beetle.png", true);
		if (iMoveTextures[0] == 0)
			return false;
	}

	vec4ColourTint = glm::vec4(1.0f);
	p2DMesh = pBeetleMesh;
	iTextureID = iMoveTextures[0];
	return Reset(startPos, patrolHalfExtents);
}

bool CBeetle2D::Reset(glm::vec2 startPos, glm::vec2 patrolHalfExtents)
{
	bActive = true;
	vec2Position = startPos;
	vec2StartPosition = startPos;
	vec2PatrolHalfExtents = patrolHalfExtents;
	vec2MovementVelocity = glm::vec2(0.0f);
	vec2PatrolDirection = glm::vec2(1.0f, 0.35f);
	fIdleTimer = 0.45f;
	fDamageTimer = 0.0f;
	fFrameTimer = 0.0f;
	iFrame = 0;
	ChangeState(FSMState::IDLE);
	return true;
}

bool CBeetle2D::Update(const double dElapsedTime, glm::vec2 playerPos)
{
	if (!bActive)
		return false;

	if (fDamageTimer > 0.0f)
		fDamageTimer -= (float)dElapsedTime;

	float distanceToPlayer = glm::distance(playerPos, vec2Position);
	bool playerInsideTerritory =
		playerPos.x >= GetPatrolMin().x - 35.0f &&
		playerPos.x <= GetPatrolMax().x + 35.0f &&
		playerPos.y >= GetPatrolMin().y - 35.0f &&
		playerPos.y <= GetPatrolMax().y + 35.0f;

	if (distanceToPlayer < 145.0f && playerInsideTerritory)
		ChangeState(FSMState::ATTACK);
	else if (eFSMState == FSMState::ATTACK)
		ChangeState(FSMState::PATROL);

	if (eFSMState == FSMState::IDLE)
	{
		vec2MovementVelocity = glm::vec2(0.0f);
		fIdleTimer -= (float)dElapsedTime;
		if (fIdleTimer <= 0.0f)
			ChangeState(FSMState::PATROL);
	}
	else if (eFSMState == FSMState::PATROL)
	{
		vec2MovementVelocity = glm::normalize(vec2PatrolDirection) * 65.0f;
		glm::vec2 nextPos = vec2Position + vec2MovementVelocity * (float)dElapsedTime;

		if (nextPos.x <= GetPatrolMin().x || nextPos.x >= GetPatrolMax().x)
			vec2PatrolDirection.x *= -1.0f;
		if (nextPos.y <= GetPatrolMin().y || nextPos.y >= GetPatrolMax().y)
			vec2PatrolDirection.y *= -1.0f;

		vec2MovementVelocity = glm::normalize(vec2PatrolDirection) * 65.0f;
	}
	else if (eFSMState == FSMState::ATTACK)
	{
		glm::vec2 toPlayer = playerPos - vec2Position;
		if (glm::length(toPlayer) > 0.01f)
			vec2MovementVelocity = glm::normalize(toPlayer) * 125.0f;
		else
			vec2MovementVelocity = glm::vec2(0.0f);
	}

	vec2Position += vec2MovementVelocity * (float)dElapsedTime;
	ClampToPatrolBounds();

	if (distanceToPlayer < 26.0f && fDamageTimer <= 0.0f)
	{
		CInventoryItem* pHealth = CInventoryManager::GetInstance()->GetItem("Health");
		if (pHealth && !CPlayer2D::GetInstance()->bPhantom)
			pHealth->Remove(8);
		fDamageTimer = fDamageCooldown;
	}

	float frameTime = 0.18f;
	int frameCount = 4;
	if (eFSMState == FSMState::ATTACK)
	{
		frameTime = 0.11f;
		frameCount = 6;
	}
	else if (eFSMState == FSMState::IDLE)
	{
		frameTime = 0.26f;
		frameCount = 4;
	}

	fFrameTimer += (float)dElapsedTime;
	if (fFrameTimer >= frameTime)
	{
		fFrameTimer = 0.0f;
		iFrame = (iFrame + 1) % frameCount;
	}

	iTextureID = GetCurrentTexture();
	return true;
}

void CBeetle2D::ChangeState(FSMState newState)
{
	if (eFSMState == newState)
		return;

	eFSMState = newState;
	fFrameTimer = 0.0f;
	iFrame = 0;
	iTextureID = GetCurrentTexture();
}

unsigned int CBeetle2D::GetCurrentTexture(void) const
{
	if (eFSMState == FSMState::ATTACK)
	{
		unsigned int texture = iAttackTextures[iFrame % 6];
		return texture != 0 ? texture : iMoveTextures[0];
	}

	unsigned int texture = iMoveTextures[iFrame % 4];
	return texture != 0 ? texture : iMoveTextures[0];
}

glm::vec2 CBeetle2D::GetPatrolMin(void) const
{
	return vec2StartPosition - vec2PatrolHalfExtents;
}

glm::vec2 CBeetle2D::GetPatrolMax(void) const
{
	return vec2StartPosition + vec2PatrolHalfExtents;
}

void CBeetle2D::ClampToPatrolBounds(void)
{
	glm::vec2 minBounds = GetPatrolMin();
	glm::vec2 maxBounds = GetPatrolMax();
	if (vec2Position.x < minBounds.x)
		vec2Position.x = minBounds.x;
	else if (vec2Position.x > maxBounds.x)
		vec2Position.x = maxBounds.x;

	if (vec2Position.y < minBounds.y)
		vec2Position.y = minBounds.y;
	else if (vec2Position.y > maxBounds.y)
		vec2Position.y = maxBounds.y;
}

void CBeetle2D::PreRender(void)
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	CShaderManager::GetInstance()->Use(sShaderName);
}

void CBeetle2D::Render(void)
{
	if (!bActive || pBeetleMesh == NULL || iTextureID == 0)
		return;

	model = glm::mat4(1.0f);
	model = glm::translate(model, glm::vec3(vec2Position, 0.0f));

	float directionScale = vec2MovementVelocity.x < -0.01f ? -1.0f : 1.0f;
	float bobOffset = sinf((float)glfwGetTime() * 6.0f + vec2StartPosition.x * 0.03f) * 2.0f;
	model = glm::translate(model, glm::vec3(0.0f, bobOffset, 0.0f));
	model = glm::scale(model, glm::vec3(70.0f * directionScale, 70.0f, 1.0f));

	SetMesh(pBeetleMesh);
	SetTextureID(iTextureID);
	SetModel(model);

	CEntity2D::PreRender();
	CEntity2D::Render();
	CEntity2D::PostRender();
}

void CBeetle2D::PostRender(void)
{
	glDisable(GL_BLEND);
}

glm::vec2 CBeetle2D::GetPosition(void) const
{
	return vec2Position;
}

void CBeetle2D::SetActive(bool bActive)
{
	this->bActive = bActive;
}

bool CBeetle2D::IsActive(void) const
{
	return bActive;
}