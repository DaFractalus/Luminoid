#pragma once

#include "GameScope.hpp"

namespace Engine
{
	class StartMenu : public GameScope
	{
	public:
		std::size_t frameCounter;
		float timeCounter;
		TrackInstance menuTrack;

		SmartGLID ptVAO, ptVBO, ptEBO;
		uint ptIndsCount;
		RNG rng;
		vector<std::pair<glm::vec2, glm::vec2>> masses;

		StartMenu(GameEngine& engine);
		void VRAMInits() override;
		void ProcessInput() override;
		void KeyCallNotice(const GLFWwindow* window, int key, int scancode, int action, int mods) override;
		void MouseButtonCallNotice(const GLFWwindow* window, int button, int action, int mods) override;
		void Update() override;
		void Render() override;
		void PackUI() override;
		void NotifyBurried() override;
		void NotifySurfaced() override;
		void Terminate() override;
	};
}