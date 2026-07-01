/******************************************************************************/
/*!
\file	SpriteAnimation.cpp
\author Lim Chian Song
\par	email:
\brief
Sprite Animation
*/
/******************************************************************************/
#include "SpriteAnimation.h"
#include "GL\glew.h"

/**
 @brief Constructor This constructor has protected access modifier as this class will be a Singleton
 */
CSpriteAnimation::CSpriteAnimation(int row, int col)
	: CMesh()
	, row(row)
	, col(col)
	, currentTime(0)
	, currentFrame(0)
	, playCount(0)
	, currentAnimation("")
{
}

/**
 @brief Destructor This destructor has protected access modifier as this class will be a Singleton
 */
CSpriteAnimation::~CSpriteAnimation()
{
	//Loop through the animation list
	for (auto iter = animationList.begin(); iter != animationList.end(); ++iter)
	{
		if (iter->second != NULL)
		{
			//delete the animation
			delete iter->second;
		}
	}
	//Remove everything
	animationList.clear();

	glDisableVertexAttribArray(3);
	glDisableVertexAttribArray(2);
	glDisableVertexAttribArray(1);
	glDisableVertexAttribArray(0);
}

/**
 @brief Init this class instance by configuring the shaders
 */
void CSpriteAnimation::Init(void)
{
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	glEnableVertexAttribArray(3);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)sizeof(glm::vec3));
	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(sizeof(glm::vec3) + sizeof(glm::vec3)));
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(sizeof(glm::vec3) + sizeof(glm::vec3) + sizeof(glm::vec4)));

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
}

/**
 @brief Update this instance
 @param dElapsedTime A const double variable contains the time since the last frame
 @return A bool variable to indicate this method successfully completed its tasks
 */
bool CSpriteAnimation::Update(const double dElapsedTime)
{
	auto iter = animationList.find(currentAnimation);

	if (iter == animationList.end() ||
		iter->second == nullptr ||
		iter->second->frames.empty() ||
		!iter->second->animActive)
	{
		return false;
	}

	CAnimation* anim = iter->second;

	if (anim->animTime <= 0.0f)
		return false;

	currentTime += static_cast<float>(dElapsedTime);

	const int numFrames = static_cast<int>(anim->frames.size());
	const float frameTime = anim->animTime / numFrames;

	while (currentTime >= anim->animTime)
	{
		if (anim->repeatCount == -1)
		{
			// Preserve extra elapsed time for smooth looping.
			currentTime -= anim->animTime;
		}
		else if (playCount < anim->repeatCount)
		{
			++playCount;
			currentTime -= anim->animTime;
		}
		else
		{
			currentTime = anim->animTime;
			currentFrame = anim->frames.back();
			anim->animActive = false;
			anim->ended = true;
			return true;
		}
	}

	const int frameIndex = static_cast<int>(currentTime / frameTime);
	currentFrame = anim->frames[frameIndex];

	return true;
}

/**
 @brief Render this instance
 */
void CSpriteAnimation::Render(void)
{
	if (currentFrame < 0 || currentFrame >= row * col)
		return;

	glBindBuffer(GL_ARRAY_BUFFER, VBO);

	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	glEnableVertexAttribArray(3);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
		sizeof(Vertex), (void*)0);

	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
		sizeof(Vertex), (void*)sizeof(glm::vec3));

	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE,
		sizeof(Vertex),
		(void*)(sizeof(glm::vec3) + sizeof(glm::vec3)));

	glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE,
		sizeof(Vertex),
		(void*)(sizeof(glm::vec3) + sizeof(glm::vec3) +
			sizeof(glm::vec4)));

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);

	glDrawElements(
		GL_TRIANGLES,
		6,
		GL_UNSIGNED_INT,
		(void*)(currentFrame * 6 * sizeof(GLuint))
	);
}

/**
 @brief Add an animation to the Sprite Animation by defining the start and the end
 @param anim_name A const int variable which contains the name of the animation
 @param start A const int variable which contains the starting frame based on the sprite sheet
 @param end A const int variable which contains the ending frame based on the sprite sheet
 */
void CSpriteAnimation::AddAnimation(std::string anim_name, int start, int end)
{
	CAnimation* anim = new CAnimation();

	//Check if start is more than end
	//Swap over if it is
	if(start > end)
		std::swap(start, end);

	//Add in all the frames in the range
	for (int i = start; i < end; ++i)
	{
		anim->AddFrame(i);
	}

	//Link the animation to the animation list
	animationList[anim_name] = anim;
	//Set the current animation if it does not exisit
	if (currentAnimation == "")
	{
		currentAnimation = anim_name;
	}
	animationList[anim_name]->animActive = false;
}

/**
 @brief Add an animation to the Sprite Animation by defining the frame values
 @param anim_name The name of the animation
 @param count An int variable which contains the number of frame in the animation
 @param ... - the frames
 */
void CSpriteAnimation::AddSequeneAnimation(std::string anim_name, int count ...)
{
	CAnimation* anim = new CAnimation();

	va_list args;
	va_start(args, count);
	//Add the frames based on the input
	for (int i = 0; i < count; ++i)
	{
		int value = va_arg(args, int);
		anim->AddFrame(value);
	}
	va_end(args);

	//Link the animation to the animation list
	animationList[anim_name] = anim;
	//Set the current animation if it does not exisit
	if (currentAnimation == "")
	{
		currentAnimation = anim_name;
	}
	animationList[anim_name]->animActive = false;
}

/**
 @brief Play the animation based on the given name
 @param anim_name The name of the animation
 @param repeat A const int variable which contains the number of repeats (-1 for infinite looping)
 @param time A const int variable which contains the total time of the animation
 */
void CSpriteAnimation::PlayAnimation(
	std::string anim_name,
	const int repeat,
	const float time)
{
	auto iter = animationList.find(anim_name);

	if (iter == animationList.end() ||
		iter->second == nullptr ||
		iter->second->frames.empty())
	{
		return;
	}

	if (currentAnimation == anim_name && iter->second->animActive)
		return;

	currentAnimation = anim_name;
	currentTime = 0.0f;
	playCount = 0;
	currentFrame = iter->second->frames[0];

	iter->second->Set(repeat, time, true);
}

/**
 @brief Resume the current animation if it is Paused
 */
void CSpriteAnimation::Resume(void)
{
	animationList[currentAnimation]->animActive = true;
}

/**
 @brief Pause the current animation
 */
void CSpriteAnimation::Pause(void)
{
	animationList[currentAnimation]->animActive = false;
}

/**
 @brief Reset the current animation
 */
void CSpriteAnimation::Reset(void)
{
	currentFrame = animationList[currentAnimation]->frames[0];
	playCount = 0;
}