#pragma once

#include "SafeGL.hpp"
#include "Assets.hpp"
#include "Controls.hpp"
#include "GameScope.hpp"
//#include "UIkit.hpp" -> ImGui

using namespace SGL;
using namespace TLB;
namespace Engine
{
	struct VideoMode
	{
		int targetFPS;
		bool vSync, fullscreen;
		glm::ivec2 screenDims; //stores the game's window dimension either fullscreen or windowed
		glm::ivec2 displayDims; //stores drawn game dimensions
		glm::ivec2 windowedDims, windowedPos; //stores windowed mode's dimensions
		bool fillMonitorDims;
		glm::ivec2 screenRatio;
		bool IGNORE_WIN_SIZE_CHANGES = false;
		bool windowFocused = false, windowHovered = false;
	};

	class SettingsMenu;
	class GameEngine
	{
	private:
		friend SettingsMenu;
		VideoMode video;
		GameInput GMInput;

	public:
		GLFWwindow* window;
		SafeGLContext* sglcontext;
		std::unique_ptr<AssetManager> assets;
		std::stack<std::unique_ptr<GameScope>> scopeStack;
		size_t frameCount;
		double deltaTime;
		bool running = false;
		bool limitProcessGlTasks;
		bool popTop = false;

		GLuint screenVBO, screenVAO;
		
		std::mutex debugMutex;
		std::vector<std::ostringstream> debugVector;
		bool showDebugWin;
		bool showSettingsWin = false;
		bool showUIOverlay = true;

		double dtBucket;
		size_t frameBucket;
		int measuredFPS;

		GameEngine(bool onMainThread);
		~GameEngine();

		int Run();
		void Shutdown();

		inline void RenderQuad() const
		{
			glBindVertexArray(screenVAO);
			glDrawArrays(GL_TRIANGLES, 0, 6);
			glBindVertexArray(0);
		}
		inline const VideoMode& Video() { return video; }
		inline GameInput& Input() { return GMInput; }

		// Callback Notifications
		void MouseButtonCallNotif(int button, int action, int mods);
		void ScrollCallNotif(double xoffset, double yoffset);
		void CursorPosCallNotif(double xpos, double ypos);
		void KeyCallNotif(int key, int scancode, int action, int mods);
		void UserEditedWindowSize(int width, int height);
		void UserFocusedWindow(bool state);
		void UserEditedWindowPos(int xpos, int ypos);

		template<typename T>
		void Debug(T& obj)
		{
			if (showDebugWin)
			{
				if constexpr (std::is_same_v<std::decay_t<T>, std::ostringstream>)
				{
					std::lock_guard<std::mutex> lock(debugMutex);
					debugVector.push_back(std::move(obj));
				}
				else
				{
					std::ostringstream oss; oss << obj;
					std::lock_guard<std::mutex> lock(debugMutex);
					debugVector.push_back(std::move(oss));
				}
			}
		}
		template<typename T, typename std::enable_if_t<!std::is_lvalue_reference<T>::values>* = nullptr>
		void Debug(T&& obj)
		{
			if (showDebugWin)
			{
				if constexpr (std::is_same_v<std::decay_t<T>, std::ostringstream>)
				{
					debugVector.push_back(std::move(obj));
				}
				else
				{
					std::ostringstream oss; oss << obj;
					debugVector.push_back(std::move(oss));
				}
			}
		}
		void PushScope(std::unique_ptr<GameScope> scope);

	private:
		bool Initialize(int scr_width, int scr_height);
		void LoadContent();
		void PopScope();

		void ProcessInput();
		void Update();
		void Render();
		void HandleGUI();
		void RenderDebugging();
		void ShowSettingsUI();

		void SetDisplayDims(glm::ivec2 dims);
		void ToggleFullscreen();
		void RefreshDisplayDims();

		double HandleClock(double& lastTime) const;

	};

}