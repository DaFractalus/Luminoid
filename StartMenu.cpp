#include "StartMenu.hpp"
#include "GameEngine.hpp"
//#include "SettingsMenu.hpp"
#include "Lumiverse.hpp"

namespace Engine
{
	StartMenu::StartMenu(GameEngine& engine) : GameScope(engine),
		frameCounter(0), timeCounter(0), menuTrack(assets->audio)
	{
		name = "Start Menu";
		VRAMInits();
		//
		//menuTrack.SetTrack(3);
		//menuTrack.SetPitch(.9f);
	}

	void StartMenu::VRAMInits()
	{
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glm::ivec2 scrDims = engine->Video().displayDims;
		vector<RBFormatParam> formatParams = { { GL_RGBA8, GL_RGBA,  GL_UNSIGNED_BYTE} };
		renderBfr.Create(scrDims.x, scrDims.y, true, formatParams);
	}

	void StartMenu::KeyCallNotice(const GLFWwindow* window, int key, int scancode, int action, int mods)
	{

	}

	void StartMenu::MouseButtonCallNotice(const GLFWwindow* window, int button, int action, int mods)
	{

	}

	void StartMenu::ProcessInput()
	{
	}

	void StartMenu::Update()
	{
		//Updates
		timeCounter += (float)engine->deltaTime;
		frameCounter++;
	}

	void StartMenu::Render()
	{
		//Binding Render Target
		if (!renderBfr.StartRender()) return;

		glDrawBuffer(GL_COLOR_ATTACHMENT0);
		//glClearColor(0.2f, 0.4f, 0.1f, 1);
		glClearColor(0.08f, 0.11f, 0.12f, 1);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	}

	void StartMenu::PackUI()
	{
		auto& video = engine->Video();
		ImGui::SetNextWindowPos(ImVec2(video.displayDims.x/2 - 250, video.displayDims.y/2 - 150));
		ImGui::SetNextWindowSize(ImVec2(500, 300));
		bool showMenu = true;
		ImGui::Begin(" - Start Menu", &showMenu, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoCollapse);

		auto btnWidth = ImVec2(ImGui::GetWindowWidth() * 0.75f, 40);
		ImGui::Dummy(btnWidth);

		ImGui::Separator();
		ImGui::SetCursorPosX((ImGui::GetWindowWidth() - btnWidth.x) * 0.5f);
		if (ImGui::Button("Simulation", btnWidth)) 
		{
			engine->PushScope(std::make_unique<Lumiverse>(*engine));
		}
		ImGui::SetCursorPosX((ImGui::GetWindowWidth() - btnWidth.x) * 0.5f);
		if(ImGui::Button("Settings", btnWidth))
		{
			engine->showSettingsWin = true;
		}
		ImGui::SetCursorPosX((ImGui::GetWindowWidth() - btnWidth.x) * 0.5f);
		if (ImGui::Button("Exit", btnWidth))
		{
			engine->popTop = true;
		}
		ImGui::Separator();
		
		ImGui::End();

	}

	void StartMenu::NotifyBurried()
	{
		menuTrack.SetTrack(-1);
	}

	void StartMenu::NotifySurfaced()
	{
		//menuTrack.SetTrack(3);
	}

	void StartMenu::Terminate()
	{

	}
}