#include "GameEngine.hpp"
#include "GLFWCallbacks.hpp"
#include "StartMenu.hpp"
//#include "Terabox.hpp"

namespace Engine
{
	GameEngine::GameEngine(bool onMainThread) : window(nullptr), frameCount(0), deltaTime(0.0), limitProcessGlTasks(false),
		sglcontext(&IntializeSGLContext(onMainThread)), screenVAO(0), screenVBO(0),
		GMInput(*this), showDebugWin(false),
		dtBucket(0), frameBucket(0), measuredFPS(0)
	{
	}

	GameEngine::~GameEngine() { Shutdown(); }

	//
	int GameEngine::Run()
	{
		auto lastTime = glfwGetTime();
		if (!Initialize(1387, 795)) { return -1; }

		while (!glfwWindowShouldClose(window))
		{
			ProcessInput();
			Update();
			if (!glfwWindowShouldClose(window)) Render();
			ProcessQueueGLTasks(lastTime, video.targetFPS, limitProcessGlTasks);

			frameCount++;
			deltaTime = HandleClock(lastTime);
			dtBucket += deltaTime;
			if (dtBucket > 1)
			{
				dtBucket = 0;
				measuredFPS = frameCount - frameBucket;
				frameBucket = frameCount;
			}

		}

		return 0;
	}

	void GameEngine::Shutdown()
	{
		if (window)
		{
			Safe_GlDeleteVertexArrays(1, &screenVAO);
			Safe_GlDeleteBuffers(1, &screenVBO);
			glfwDestroyWindow(window);
			while (!scopeStack.empty()) { scopeStack.top()->Terminate(); scopeStack.pop(); }
			assets = nullptr;
			window = nullptr;
		}
		glfwTerminate();

		std::cout << "[GameEngine] Successful Shutdown.\n";

		std::cout << "\n[Exit Log]:\n";
		SGL::PrintoutActiveCounts();
		SGL::DestroySGLContext();
	}

	// Callback Notifications
	void GameEngine::KeyCallNotif(int key, int scancode, int action, int mods)
	{
		//auto topScope = scopeStack.top().get();
		if (GMInput.WasKeyClicked(KeyBind::ReturnBack, key, action))
		{
			if (showUIOverlay) { showUIOverlay = false; }
			else
			{
				showUIOverlay = true;
				PopScope();
			}
		}

		else if (GMInput.WasKeyClicked(KeyBind::Pause, key, action))
		{
			running = !running && !(scopeStack.size() < 2);
		}

		else if (GMInput.WasKeyClicked(KeyBind::ToggleUIOverlay, key, action))
		{
			showUIOverlay = !showUIOverlay;
		}

		else if (GMInput.WasKeyClicked(KeyBind::ToggleDebug, key, action))
		{
			showDebugWin = !showDebugWin;
		}

		else if (GMInput.WasKeyClicked(KeyBind::ToggleFullscreen, key, action))
		{
			ToggleFullscreen();
		}

		if (!scopeStack.top()->_template)
		{
			scopeStack.top()->KeyCallNotice(window, key, scancode, action, mods);
		}

	}

	void GameEngine::MouseButtonCallNotif(int button, int action, int mods)
	{
		//if (!scopeStack.top()->_template)
		//{
		//	scopeStack.top()->MouseButtonCallNotice(window, button, action, mods);
		//}
	}

	void GameEngine::ScrollCallNotif(double xoffset, double yoffset)
	{
		GMInput.mouseScroll = yoffset; (void)xoffset;
	}

	void GameEngine::CursorPosCallNotif(double xpos, double ypos)
	{
		//GMInput.UpdateCursorPos(xpos, ypos);
		if (!scopeStack.top()->_template)
		{
			scopeStack.top()->CursorPosCallNotice(window, xpos, ypos);
		}
	}

	void GameEngine::UserEditedWindowSize(int width, int height)
	{
		video.screenDims.x = width, video.screenDims.y = height;
		if (!video.fullscreen)
		{
			video.windowedDims.x = width, video.windowedDims.y = height;
			RefreshDisplayDims();
		}
	}

	void GameEngine::UserEditedWindowPos(int xpos, int ypos)
	{
		if (!video.fullscreen)
		{
			video.windowedPos.x = xpos, video.windowedPos.y = ypos;
		}
	}

	void GameEngine::UserFocusedWindow(bool state)
	{
		video.windowFocused = state;
	}

	//
	bool GameEngine::Initialize(int scr_width, int scr_height)
	{
		// Temporary VideoMode values:
		video.screenDims = { scr_width, scr_height };
		video.windowedDims = video.screenDims;
		video.targetFPS = 60;
		video.fillMonitorDims = true;
		video.fullscreen = false;
		video.screenRatio = glm::ivec2(16, 9);
		video.vSync = true;

		//Initializing GLFW
		glfwInit();
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

		//Create Window
		window = glfwCreateWindow(scr_width, scr_height, "Luminoid", NULL, NULL);
		if (window == NULL)
		{
			std::cout << "[GameEngine] Failed to create GLFW window" << std::endl;
			glfwTerminate();
			return false;
		}
		glfwMakeContextCurrent(window);
		glfwGetWindowPos(window, &video.windowedPos.x, &video.windowedPos.y);

		//Init GLAD
		if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
		{
			std::cout << "[GameEngine] Failed to initialize GLAD" << std::endl;
			return false;
		}

		//Viewport and Callbacks + Setting GLFW pointer to this core
		glViewport(0, 0, scr_width, scr_height);

		glfwSetErrorCallback(GLFWErrorCallback);
		glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
		glfwSetKeyCallback(window, KeyCallback);
		glfwSetMouseButtonCallback(window, MouseButtonCallback);
		glfwSetScrollCallback(window, ScrollCallback);
		glfwSetWindowFocusCallback(window, WindowFocusCallback);
		glfwSetCursorPosCallback(window, CursorPosCallback);
		glfwSetWindowPosCallback(window, WindowPosCallback);
		glfwSetWindowUserPointer(window, this);
		if (glfwRawMouseMotionSupported()) { glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE); }

		video.windowFocused = glfwGetWindowAttrib(window, GLFW_FOCUSED);
		RefreshDisplayDims();

		// Set up ImGui context
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		ImGui::StyleColorsDark();

		// Set up ImGui GLFW and OpenGL3 bindings
		ImGui_ImplGlfw_InitForOpenGL(window, true);
		ImGui_ImplOpenGL3_Init("#version 330");

		//Changing Window Style
		if(false)
		{
			auto& style = ImGui::GetStyle();
			style.Colors[ImGuiCol_WindowBg] = ImVec4(20 / 255.f, 30 / 255.f, 25 / 255.f, 0.75f);
			style.Colors[ImGuiCol_TitleBg] = ImVec4(50 / 255.f, 55 / 255.f, 52 / 255.f, 1);
			style.Colors[ImGuiCol_TitleBgActive] = ImVec4(50 / 255.f, 55 / 255.f, 52 / 255.f, 1);
			style.Colors[ImGuiCol_Border] = ImVec4(90 / 255.f, 100 / 255.f, 110 / 255.f, 0.7f);
			style.Colors[ImGuiCol_Button] = ImVec4(50 / 255.f, 55 / 255.f, 52 / 255.f, 1);
			style.Colors[ImGuiCol_ButtonActive] = ImVec4(1.f, 0.7f, 0, 1.f);
			style.Colors[ImGuiCol_ButtonHovered] = ImVec4(180 / 255.f, 120 / 255.f, 0.f, 1.f);
			style.Colors[ImGuiCol_FrameBg] = ImVec4(100 / 255.f, 50 / 255.f, 0.f, 1.f);
			style.Colors[ImGuiCol_ResizeGrip] = ImVec4(50 / 255.f, 55 / 255.f, 52 / 255.f, 1);
			style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(1.f, 0.7f, 0, 1.f);
			style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(180 / 255.f, 120 / 255.f, 0.f, 1.f);
			style.ScrollbarSize = 25.0f;
		}
		else
		{
			ImGuiStyle* style = &ImGui::GetStyle();
			ImVec4* colors = style->Colors;

			colors[ImGuiCol_Text] = ImVec4(0.92f, 0.92f, 0.92f, 1.00f);
			colors[ImGuiCol_TextDisabled] = ImVec4(0.44f, 0.44f, 0.44f, 1.00f);
			colors[ImGuiCol_WindowBg] = ImVec4(0.2f, 0.2f, 0.2f, 0.25f);
			colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
			colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);
			//colors[ImGuiCol_Border] = ImVec4(0.51f, 0.36f, 0.15f, 1.00f);
			colors[ImGuiCol_Border] = ImVec4(90 / 255.f, 100 / 255.f, 110 / 255.f, 0.7f);
			colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
			colors[ImGuiCol_FrameBg] = ImVec4(0.22f, 0.2f, 0.17f, 0.5f);
			colors[ImGuiCol_FrameBgHovered] = ImVec4(0.51f, 0.36f, 0.15f, 1.00f);
			colors[ImGuiCol_FrameBgActive] = ImVec4(0.78f, 0.55f, 0.21f, 1.00f);
			//colors[ImGuiCol_TitleBg] = ImVec4(0.51f, 0.36f, 0.15f, 1.00f);
			colors[ImGuiCol_TitleBg] = ImVec4(50 / 255.f, 55 / 255.f, 52 / 255.f, 1);
			colors[ImGuiCol_TitleBgActive] = ImVec4(50 / 255.f, 55 / 255.f, 52 / 255.f, 1);
			colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.00f, 0.00f, 0.00f, 0.51f);
			colors[ImGuiCol_MenuBarBg] = ImVec4(0.11f, 0.11f, 0.11f, 1.00f);
			colors[ImGuiCol_ScrollbarBg] = ImVec4(0.06f, 0.06f, 0.06f, 0.53f);
			colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.21f, 0.21f, 0.21f, 1.00f);
			colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.47f, 0.47f, 0.47f, 1.00f);
			colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.81f, 0.83f, 0.81f, 1.00f);
			colors[ImGuiCol_CheckMark] = ImVec4(0.78f, 0.55f, 0.21f, 1.00f);
			colors[ImGuiCol_SliderGrab] = ImVec4(0.91f, 0.64f, 0.13f, 1.00f);
			colors[ImGuiCol_SliderGrabActive] = ImVec4(0.91f, 0.64f, 0.13f, 1.00f);
			//colors[ImGuiCol_Button] = ImVec4(0.51f, 0.36f, 0.15f, 1.00f);
			colors[ImGuiCol_Button] = ImVec4(50 / 255.f, 55 / 255.f, 52 / 255.f, 1);
			colors[ImGuiCol_ButtonHovered] = ImVec4(0.91f, 0.64f, 0.13f, 1.00f);
			colors[ImGuiCol_ButtonActive] = ImVec4(0.78f, 0.55f, 0.21f, 1.00f);
			colors[ImGuiCol_Header] = ImVec4(0.51f, 0.36f, 0.15f, 1.00f);
			colors[ImGuiCol_HeaderHovered] = ImVec4(0.91f, 0.64f, 0.13f, 1.00f);
			colors[ImGuiCol_HeaderActive] = ImVec4(0.93f, 0.65f, 0.14f, 1.00f);
			//colors[ImGuiCol_Separator] = ImVec4(0.21f, 0.21f, 0.21f, 1.00f);
			colors[ImGuiCol_SeparatorHovered] = ImVec4(0.91f, 0.64f, 0.13f, 1.00f);
			colors[ImGuiCol_SeparatorActive] = ImVec4(0.78f, 0.55f, 0.21f, 1.00f);
			colors[ImGuiCol_ResizeGrip] = ImVec4(0.21f, 0.21f, 0.21f, 1.00f);
			colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.91f, 0.64f, 0.13f, 1.00f);
			colors[ImGuiCol_ResizeGripActive] = ImVec4(0.78f, 0.55f, 0.21f, 1.00f);
			colors[ImGuiCol_Tab] = ImVec4(0.51f, 0.36f, 0.15f, 1.00f);
			colors[ImGuiCol_TabHovered] = ImVec4(0.91f, 0.64f, 0.13f, 1.00f);
			colors[ImGuiCol_TabActive] = ImVec4(0.78f, 0.55f, 0.21f, 1.00f);
			colors[ImGuiCol_TabUnfocused] = ImVec4(0.07f, 0.10f, 0.15f, 0.97f);
			colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.14f, 0.26f, 0.42f, 1.00f);
			colors[ImGuiCol_PlotLines] = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
			colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
			colors[ImGuiCol_PlotHistogram] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
			colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
			colors[ImGuiCol_TextSelectedBg] = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);
			colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
			colors[ImGuiCol_NavHighlight] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
			colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
			colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
			colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);

			style->FramePadding = ImVec2(4, 2);
			style->ItemSpacing = ImVec2(10, 2);
			style->IndentSpacing = 12;
			style->ScrollbarSize = 10;

			style->WindowRounding = 4;
			style->FrameRounding = 4;
			style->PopupRounding = 4;
			style->ScrollbarRounding = 6;
			style->ScrollbarSize = 25.0f;
			style->GrabRounding = 4;
			style->TabRounding = 4;

			style->WindowTitleAlign = ImVec2(0.5f, 0.5f);
			//style->WindowMenuButtonPosition = ImGuiDir_Right;

			style->DisplaySafeAreaPadding = ImVec2(4, 4);
		}
		
		//Screen Polygon
		Safe_GlGenVertexArrays(1, &screenVAO);
		Safe_GlGenBuffers(1, &screenVBO);

		glBindVertexArray(screenVAO);
		glBindBuffer(GL_ARRAY_BUFFER, screenVBO);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

		std::vector<float> quad_verts
		{
		   -1.0f, 1.0f,		0,  1,
			1.0f, 1.0f,		1,  1,
			1.0f,-1.0f,		1,  0,
			1.0f,-1.0f,		1,  0,
		   -1.0f,-1.0f,		0,  0,
		   -1.0f, 1.0f,		0,  1
		};
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * quad_verts.size(), quad_verts.data(), GL_STATIC_DRAW);

		//Initializing Assets
		assets = std::make_unique<AssetManager>();
		LoadContent();

		//Initializing Scope Stack
		PushScope(std::make_unique<GameScope>());
		PushScope(std::make_unique<StartMenu>(*this));
		//cursorCanvas = std::make_unique<UICanvas>();

		return true;

	}

	void GameEngine::LoadContent()
	{
		assets->LoadAssets();
	}

	void GameEngine::PushScope(std::unique_ptr<GameScope> scope)
	{
		GameScope* burried = nullptr;
		if (!scopeStack.empty()) burried = scopeStack.top().get();
		scopeStack.push(std::move(scope));
		//SimulationRenewed() inlined here
		{
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
		}
		if (burried) burried->NotifyBurried();
	}

	void GameEngine::PopScope()
	{
		if (scopeStack.size() > 2)
		{
			scopeStack.top()->Terminate();	scopeStack.pop();
			scopeStack.top()->ResetRenderTarget();
			scopeStack.top()->NotifySurfaced();
			GMInput.SetShowCursor(true);
		}
		else
		{
			scopeStack.top()->Terminate();	scopeStack.pop();
			glfwSetWindowShouldClose(window, true);
		}
	}
	//
	void GameEngine::ProcessInput()
	{
		glfwPollEvents();

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		GMInput.UpdateInputStates();
		scopeStack.top()->ProcessInput();
	}

	void GameEngine::Update()
	{
		assets->audio.UpdateSourcesAndTracks(deltaTime);
		glfwSwapInterval(video.vSync);

		if (popTop) { PopScope(); popTop = false; }

		auto& topScope = scopeStack.top();
		glfwSetInputMode(window, GLFW_CURSOR, GMInput.showCursor ? GLFW_CURSOR_HIDDEN : GLFW_CURSOR_DISABLED);
		video.windowHovered = glfwGetWindowAttrib(window, GLFW_HOVERED) == GLFW_TRUE;
		if (!topScope->_template)
		{
			topScope->Update();
		}

		//Extra...
		GMInput.mouseScroll = 0;
	}

	void GameEngine::Render()
	{
		glPixelStorei(GL_PACK_ALIGNMENT, 1); //just a little thing 

		//Render Current Scope's Content
		auto& topScope = scopeStack.top();
		topScope->Render();

		//Draw on the Window
		
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glViewport(0, 0, video.screenDims.x, video.screenDims.y);
		
		glClearColor(0, 0, 0, 0);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glDisable(GL_CULL_FACE);
		glDisable(GL_DEPTH_TEST);

		auto& shader = assets->EnginescreenVF;
		if (shader.GlUseShader())
		{
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			shader.SetUniform("scrDisplaySize", glm::vec4(video.screenDims, video.displayDims));

			topScope->renderBfr.GlBindTexture(0);
			shader.SetUniform("aTexture", 0);

			topScope->renderBfr.GlBindDepthTexture(1);
			shader.SetUniform("aDepth", 1, true);

			RenderQuad();
			glBindTexture(GL_TEXTURE_2D, 0);
		}

		//main UI
		HandleGUI();
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		//cursor
		if (GMInput.showCursor)
		{
			auto& uiShader = assets->uiShader;
			if (uiShader.GlUseShader())
			{
				glm::mat4 model = glm::translate(glm::mat4(1), glm::vec3(GMInput.curMPos, 0));
				model = glm::scale(model, glm::vec3(1.5f));
				glm::mat4 transform = glm::ortho(0.f, (float)video.screenDims.x, (float)video.screenDims.y, 0.f, -100.f, 100.f);
				transform = transform * model;

				uiShader.SetSamplerUniform("atlas", assets->uiatlas, 0, false);
				uiShader.SetUniform("transform", transform);
				uiShader.SetUniform("uSpritesPerRow", assets->uiatlas.GetCapacity());
				uiShader.SetUniform("spriteUnit", assets->uiatlas.GetUnit());

				glBindVertexArray(assets->cursorVAO);
				glDrawArrays(GL_TRIANGLES, 0, 18);
				glBindVertexArray(0);
			}
		}

		glfwSwapBuffers(window);
	}

	void GameEngine::HandleGUI()
	{
		bool anItemActive = ImGui::IsAnyItemActive();

		ImGui::PushFont(assets->imguifont);
		//if (showSimList) { ImGui::ShowDemoWindow(); }
		if (showUIOverlay)
		{
			if(scopeStack.size() > 1) scopeStack.top()->PackUI();
			if (showDebugWin) { RenderDebugging(); }
			if (showSettingsWin) { ShowSettingsUI(); }
		}

		ImGui::PopFont();
	}

	void GameEngine::RenderDebugging()
	{
		ImGui::SetNextWindowPos(ImVec2(video.displayDims.x - 400, video.displayDims.y - 300));
		ImGui::SetNextWindowSize(ImVec2(400, 300));
		ImGui::Begin(" - Debug Window", &showDebugWin, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

		ImGui::Indent();    ImGui::Indent();    ImGui::Indent();

		int fps = measuredFPS;
		auto color = fps >= 100 ? ImVec4(0.2f, 0.8f, 1, 1) : (fps >= 50 ? ImVec4(0.1f, 1, 0.2f, 1) : (fps >= 30 ? ImVec4(1, 1, 0, 1) : ImVec4(1, 0.5f, 0, 1)));
		std::ostringstream oss; oss << "| FPS: " << fps;
		ImGui::TextColored(color, oss.str().c_str());
		ImGui::SameLine();

		if (running) { ImGui::TextColored(ImVec4(0.5f, 0.9f, 1, 1), " / RUNNING"); }
		else { ImGui::TextColored(ImVec4(0.4f, .4f, 0.4f, 1), " / PAUSED"); }

		if (ImGui::Button("Settings")) { showSettingsWin = !showSettingsWin; }
		ImGui::SameLine();
		if (ImGui::Button("Leave")) { popTop = true; }
		std::ostringstream oss1; oss1 << " | " << scopeStack.top()->name;
		ImGui::TextColored(ImVec4(0.75f, 0.75f, 0.5f, 1), oss1.str().c_str());

		ImGui::Unindent();  ImGui::Unindent();
		{
			std::lock_guard<std::mutex> lock(debugMutex);
			for (auto& oss : debugVector)
			{
				ImGui::Text("|");
				ImGui::SameLine();
				std::string text = oss.str();
				ImGui::Text("%s", text.c_str());
			}
			debugVector.clear();
		}
		ImGui::End();

	}

	void GameEngine::ShowSettingsUI()
	{
		int width = video.displayDims.x * 0.5f; int height = video.displayDims.y * 0.5f;
		ImGui::SetNextWindowPos(ImVec2(video.displayDims.x/2.f - width/2.f, video.displayDims.y/2.f - height/2.f));
		ImGui::SetNextWindowSize(ImVec2(width, height));
		ImGui::Begin(" - Settings Window", &showSettingsWin, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

		ImGui::Indent();    ImGui::Indent();
		ImGui::Separator();

		ImGui::BulletText("		-	Video:");
		if (ImGui::Button("Toggle Fullscreen")) ToggleFullscreen();
		ImGui::Checkbox("V-Sync", &video.vSync);
		ImGui::SliderInt("Maximum FPS", &video.targetFPS, 0, 500);
		ImGui::Separator();

		ImGui::Unindent();  ImGui::Unindent();
		
		ImGui::End();

	}
	//
	void GameEngine::SetDisplayDims(glm::ivec2 dims)
	{
		if (video.displayDims == dims) return;
		video.displayDims = dims;
		if (scopeStack.size() > 0)
		{
			if (scopeStack.top().get()) scopeStack.top()->ResetRenderTarget();
		}
	}

	void GameEngine::ToggleFullscreen()
	{
		video.fullscreen = !video.fullscreen;

		if (video.fullscreen) {
			// Save old windowed size/pos
			glfwGetWindowSize(window, &video.windowedDims.x, &video.windowedDims.y);
			glfwGetWindowPos(window, &video.windowedPos.x, &video.windowedPos.y);
		}
		RefreshDisplayDims();
	}

	void GameEngine::RefreshDisplayDims()
	{
		if (video.fullscreen)
		{
			GLFWmonitor* monitor = glfwGetPrimaryMonitor();
			const GLFWvidmode* mode = glfwGetVideoMode(monitor);
			video.IGNORE_WIN_SIZE_CHANGES = true;
			glfwSetWindowAttrib(window, GLFW_DECORATED, GLFW_FALSE);
			glfwSetWindowMonitor(window, nullptr, 0, 0, mode->width, mode->height, 0);
			video.IGNORE_WIN_SIZE_CHANGES = false;
			glfwGetWindowSize(window, &video.screenDims.x, &video.screenDims.y);
			if (video.fillMonitorDims)
			{
				SetDisplayDims(video.screenDims);// / t_windowDimsDivider);
			}
			else
			{
				float r = (float)video.screenRatio.x / (float)video.screenRatio.y;
				glm::vec2 scrDims = video.screenDims;
				SetDisplayDims(r > scrDims.x / scrDims.y ? glm::ivec2(scrDims.x, scrDims.x / r) : glm::ivec2(scrDims.y * r, scrDims.y));
			}
		}
		else
		{
			if (video.windowedDims == glm::ivec2(0)) return;
			glm::ivec2 scrPos = video.windowedPos;

			video.IGNORE_WIN_SIZE_CHANGES = true;
			glfwSetWindowAttrib(window, GLFW_DECORATED, GLFW_TRUE);
			glfwSetWindowMonitor(window, nullptr, scrPos.x, scrPos.y, video.windowedDims.x, video.windowedDims.y, 0);
			video.IGNORE_WIN_SIZE_CHANGES = false;
			glfwGetWindowSize(window, &video.screenDims.x, &video.screenDims.y);

			SetDisplayDims(video.windowedDims);
		}
	}

	//
	double GameEngine::HandleClock(double& lastTime) const
	{
		double currentTime = glfwGetTime();
		double elapsedTime = currentTime - lastTime;

		if (video.targetFPS > 0)
		{
			double frameTime = 1.0 / video.targetFPS;

			// 1. Sleep for the bulk of the remaining time to save CPU cycles
			// Leaving 0.0015 seconds (1.5ms) as a buffer for OS scheduling jitter
			double remainingTime = frameTime - elapsedTime;
			if (remainingTime > 0.0015)
			{
				std::this_thread::sleep_for(std::chrono::duration<double>(remainingTime - 0.0015));
			}

			// 2. Precise busy-wait (spin) for the final sub-millisecond precision
			while (currentTime = glfwGetTime(), elapsedTime = currentTime - lastTime, elapsedTime < frameTime)
			{
				std::this_thread::yield(); // Prevents 100% core starvation during the tiny spin window
			}
		}
		else
		{
			currentTime = glfwGetTime();
			elapsedTime = currentTime - lastTime;
		}

		lastTime = currentTime;
		return elapsedTime;
	}


}