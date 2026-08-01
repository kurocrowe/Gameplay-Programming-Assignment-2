/**
 * CEnemy2D
 * Enemy entity with patrol, chase, collision and enemy-owned A* pathfinding.
 */
#pragma once


#include <GL/glew.h>

#include <includes/glm.hpp>
#include <includes/gtc/matrix_transform.hpp>
#include <includes/gtc/type_ptr.hpp>

#include "DesignPatterns/SingletonTemplate.h"
#include "Primitives/Entity2D.h"
#include "Map2D.h"
#include "Physics2D.h"

#include <functional>
#include <queue>
#include <vector>

using HeuristicFunction = std::function<unsigned int(
    const glm::vec2&,
    const glm::vec2&,
    int)>;

namespace heuristic
{
    unsigned int manhattan(const glm::vec2& v1, const glm::vec2& v2, int weight);
    unsigned int euclidean(const glm::vec2& v1, const glm::vec2& v2, int weight);
}

struct EnemyAStarNode
{
    glm::vec2 pos{ 0.0f };
    glm::vec2 parent{ 0.0f };
    unsigned int f = 0;
    unsigned int g = 0;
    unsigned int h = 0;
};

struct EnemyAStarGrid
{
    glm::vec2 pos{ 0.0f };
    unsigned int f = 0;

    EnemyAStarGrid() = default;
    EnemyAStarGrid(const glm::vec2& position, unsigned int cost)
        : pos(position), f(cost)
    {
    }

    // std::priority_queue puts the "largest" item first, so reverse the test.
    bool operator<(const EnemyAStarGrid& rhs) const
    {
        return f > rhs.f;
    }
};

class CEnemy2D final
    : public CSingletonTemplate<CEnemy2D>
    , public CEntity2D
{
    friend CSingletonTemplate<CEnemy2D>;

public:
    bool Init(glm::vec2 startPos);
    bool Reset(glm::vec2 startPos);

    bool Update(
        double dElapsedTime,
        glm::vec2 playerPos,
        const std::vector<CEnemy2D*>& enemyList);

    void PreRender();
    void Render();
    void PostRender();

    glm::vec2 GetPosition() const;
    void SetActive(bool active);
    bool IsActive() const;

    void SetDiagonalMovement(bool enable);
    void PrintSelf() const;

    glm::vec2 vec2MovementVelocity{ 0.0f };
    CPhysics2D cPhysics2D;


    CEnemy2D();
    ~CEnemy2D() override;

private:
    enum class FSMState
    {
        PATROL,
        CHASE,
        CLIMB
    };


    void UpdateFSM(glm::vec2 playerPos, double dElapsedTime);
    void RefreshPath(glm::vec2 playerPos);

    std::vector<glm::vec2> FindPathAStar(
        const glm::vec2& startPos,
        const glm::vec2& targetPos,
        HeuristicFunction heuristicFunc,
        int weight);

    std::vector<glm::vec2> BuildPath() const;
    bool isValid(const glm::vec2& pos) const;
    bool isBlocked(unsigned int row, unsigned int column, bool invert = false) const;
    int ConvertTo1D(const glm::vec2& pos) const;
    bool DeleteAStarLists();
    bool ResetAStarLists();
    bool IsLadderTile(int row, int col) const;
    bool IsOnLadder() const;
    bool IsTileBlocked(int row, int column) const;
    bool HasWallAhead(float direction) const;
    bool HasGroundAhead(float direction) const;
    void ApplyMapCollision(double dElapsedTime);
    void InteractWithMap();
    void Jump();

private:
    const glm::vec2 vec2HalfSize{ 12.5f, 12.5f };

    CMap2D* pMap2D = nullptr;
    CSettings* pSettings = nullptr;

    bool bActive = true;
    bool bMoveRight = true;

    float fSpeed = 100.0f;
    float fDamageCooldown = 1.0f;
    float fDamageTimer = 0.0f;
    float fPathRefreshTimer = 0.0f;
    float fJumpCooldown = 0.0f;

    FSMState eFSMState = FSMState::PATROL;
    std::vector<glm::ivec2> pathTiles;

    int iWeight = 1;
    unsigned int iNumDirections = 4;
    glm::vec2 vec2StartPos{ 0.0f };
    glm::vec2 vec2TargetPos{ 0.0f };
    HeuristicFunction m_heuristic;

    std::vector<glm::vec2> vDirections
    {
        { -1.0f,  0.0f },
        {  1.0f,  0.0f },
        {  0.0f,  1.0f },
        {  0.0f, -1.0f },
        { -1.0f, -1.0f },
        {  1.0f,  1.0f },
        { -1.0f,  1.0f },
        {  1.0f, -1.0f }
    };

    std::priority_queue<EnemyAStarGrid> pqOpenList;
    std::vector<EnemyAStarNode> vCameFromList;
    std::vector<bool> vClosedList;
};
