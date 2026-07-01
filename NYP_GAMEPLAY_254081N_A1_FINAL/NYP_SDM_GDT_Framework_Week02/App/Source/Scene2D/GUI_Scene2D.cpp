/**
 CGUI_Scene2D
 @brief A class which manages the GUI for Scene2D
 By: Toh Da Jun
 Date: May 2021
 */

#include "GUI_Scene2D.h"

#include <iostream>
using namespace std;

CGUI_Scene2D::CGUI_Scene2D(void)
	: pSettings(NULL)
	, fProgressBar(0.0f)
	, pInventoryManager(NULL)
	, pInventoryItem(NULL)
	, pFPSCounter(NULL)
	, bImGuiInitialised(false)
	, bFrameStarted(false)
{
}

CGUI_Scene2D::~CGUI_Scene2D(void)
{
	pInventoryItem = NULL;
	pInventoryManager = NULL;
	pSettings = NULL;
	pFPSCounter = NULL;
}

bool CGUI_Scene2D::Init(void)
{
	pSettings = CSettings::GetInstance();
	pFPSCounter = CFPSCounter::GetInstance();

	if (!bImGuiInitialised)
	{
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();

		ImGuiIO& io = ImGui::GetIO();
		(void)io;

		ImGui::StyleColorsDark();

		ImGui_ImplGlfw_InitForOpenGL(
			CSettings::GetInstance()->pWindow,
			true
		);

		const char* glsl_version = "#version 330";
		ImGui_ImplOpenGL3_Init(glsl_version);

		bImGuiInitialised = true;
	}

	window_flags = 0;
	window_flags |= ImGuiWindowFlags_NoBackground;
	window_flags |= ImGuiWindowFlags_NoTitleBar;
	window_flags |= ImGuiWindowFlags_NoMove;
	window_flags |= ImGuiWindowFlags_NoResize;
	window_flags |= ImGuiWindowFlags_NoCollapse;

	glfwSetInputMode(
		CSettings::GetInstance()->pWindow,
		GLFW_CURSOR,
		GLFW_CURSOR_NORMAL
	);

	pInventoryManager = CInventoryManager::GetInstance();

	pInventoryItem = pInventoryManager->GetItem("Tree");
	if (pInventoryItem == NULL)
	{
		pInventoryItem = pInventoryManager->Add(
			"Tree",
			"Image/Scene2D_TreeTile.tga",
			8,
			0
		);
	}
	pInventoryItem->vec2Size = glm::vec2(25, 25);

	pInventoryItem = pInventoryManager->GetItem("Lives");
	if (pInventoryItem == NULL)
	{
		pInventoryItem = pInventoryManager->Add(
			"Lives",
			"Image/Scene2D_Lives.tga",
			3,
			0
		);
	}
	pInventoryItem->vec2Size = glm::vec2(25, 25);

	pInventoryItem = pInventoryManager->GetItem("Health");
	if (pInventoryItem == NULL)
	{
		pInventoryItem = pInventoryManager->Add(
			"Health",
			"Image/Scene2D_Health.tga",
			100,
			100
		);
	}
	pInventoryItem->vec2Size = glm::vec2(25, 25);

	return true;
}

bool CGUI_Scene2D::Update(const double dElapsedTime)
{
	const float relativeScale_x =
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue(
			"Size",
			"iWindowWidth",
			800.0f
		) / 800.0f;

	const float relativeScale_y =
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue(
			"Size",
			"iWindowHeight",
			600.0f
		) / 600.0f;

	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	bFrameStarted = true;

	if ((relativeScale_x == 0.0f) || (relativeScale_y == 0.0f))
	{
		return true;
	}

	ImGui::Begin("Invisible window", NULL, window_flags);
	ImGui::SetWindowPos(ImVec2(0.0f, 0.0f));
	ImGui::SetWindowSize(ImVec2(
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f),
		CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f)
	));
	ImGui::SetWindowFontScale(1.5f * relativeScale_y);

	ImGui::TextColored(
		ImVec4(1, 1, 0, 1),
		"FPS: %d",
		pFPSCounter->GetFrameRate()
	);

	ImGui::End();

	pInventoryItem = pInventoryManager->GetItem("Health");
	if (pInventoryItem)
	{
		ImGuiWindowFlags healthWindowFlags =
			ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoScrollbar;

		ImGui::Begin("Health", NULL, healthWindowFlags);
		ImGui::SetWindowPos(ImVec2(
			CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f) * 0.03f,
			CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f) * 0.03f
		));
		ImGui::SetWindowSize(ImVec2(180.0f * relativeScale_x, 30.0f * relativeScale_y));
		ImGui::SetWindowFontScale(1.5f * relativeScale_y);

		if (pInventoryItem->GetTextureID() != 0)
		{
			ImGui::Image(
				(void*)(intptr_t)pInventoryItem->GetTextureID(),
				ImVec2(
					pInventoryItem->vec2Size.x * relativeScale_x,
					pInventoryItem->vec2Size.y * relativeScale_y
				),
				ImVec2(0, 1),
				ImVec2(1, 0)
			);

			ImGui::SameLine();
		}

		ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.0f, 0.0f, 1.0f, 1.0f));
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));

		ImGui::ProgressBar(
			pInventoryItem->GetCount() / (float)pInventoryItem->GetMaxCount(),
			ImVec2(100.0f * relativeScale_x, 20.0f * relativeScale_y)
		);

		ImGui::PopStyleColor(2);
		ImGui::End();
	}

	pInventoryItem = pInventoryManager->GetItem("Lives");
	if (pInventoryItem)
	{
		ImGuiWindowFlags livesWindowFlags =
			ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoScrollbar;

		ImGui::Begin("Lives", NULL, livesWindowFlags);
		ImGui::SetWindowPos(ImVec2(
			CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f) * 0.85f,
			CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f) * 0.03f
		));
		ImGui::SetWindowFontScale(1.5f * relativeScale_y);

		if (pInventoryItem->GetTextureID() != 0)
		{
			ImGui::Image(
				(void*)(intptr_t)pInventoryItem->GetTextureID(),
				ImVec2(
					pInventoryItem->vec2Size.x * relativeScale_x,
					pInventoryItem->vec2Size.y * relativeScale_y
				),
				ImVec2(0, 1),
				ImVec2(1, 0)
			);

			ImGui::SameLine();
		}

		ImGui::TextColored(
			ImVec4(1, 1, 0, 1),
			"Lives: %d",
			pInventoryItem->GetCount()
		);

		ImGui::End();
	}

	pInventoryItem = pInventoryManager->GetItem("Tree");
	if (pInventoryItem)
	{
		ImGui::PushStyleColor(
			ImGuiCol_WindowBg,
			ImVec4(0.0f, 0.0f, 1.0f, 1.0f)
		);

		ImGuiWindowFlags inventoryWindowFlags =
			ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoScrollbar;

		ImGui::Begin("Inventory", NULL, inventoryWindowFlags);
		ImGui::SetWindowPos(ImVec2(
			CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowWidth", 800.0f) * 0.03f,
			CSettings::GetInstance()->cSimpleIniA.GetFloatValue("Size", "iWindowHeight", 600.0f) * 0.9f
		));
		ImGui::SetWindowFontScale(1.5f * relativeScale_y);

		if (pInventoryItem->GetTextureID() != 0)
		{
			ImGui::Image(
				(void*)(intptr_t)pInventoryItem->GetTextureID(),
				ImVec2(
					pInventoryItem->vec2Size.x * relativeScale_x,
					pInventoryItem->vec2Size.y * relativeScale_y
				),
				ImVec2(0, 1),
				ImVec2(1, 0)
			);

			ImGui::SameLine();
		}

		ImGui::TextColored(
			ImVec4(1, 1, 0, 1),
			"Tree: %d",
			pInventoryItem->GetCount()
		);

		ImGui::End();
		ImGui::PopStyleColor();
	}

	return true;
}

void CGUI_Scene2D::DisplayColourPicker(void)
{
}

void CGUI_Scene2D::PreRender(void)
{
}

void CGUI_Scene2D::Render(void)
{
	if (!bFrameStarted)
	{
		return;
	}

	ImGui::Render();

	ImDrawData* drawData = ImGui::GetDrawData();

	if (drawData != NULL)
	{
		ImGui_ImplOpenGL3_RenderDrawData(drawData);
	}

	bFrameStarted = false;
}

void CGUI_Scene2D::PostRender(void)
{
}

void CGUI_Scene2D::Destroy(void)
{
	pInventoryItem = NULL;
	pInventoryManager = NULL;
	pSettings = NULL;
	pFPSCounter = NULL;
}