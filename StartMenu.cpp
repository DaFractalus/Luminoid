#include "StartMenu.hpp"
#include "GameEngine.hpp"
//#include "SettingsMenu.hpp"
#include "Lumiverse.hpp"

namespace Engine
{
	StartMenu::StartMenu(GameEngine& engine) : GameScope(engine),
		frameCounter(0), timeCounter(0), menuTrack(assets->audio),
		ptVAO(GLObjectType::VertexArray), ptVBO(GLObjectType::Buffer), ptEBO(GLObjectType::Buffer)
	{
		name = "Start Menu";
		VRAMInits();
		//
		//menuTrack.SetTrack(3);
		//menuTrack.SetPitch(.9f);
		glm::vec2 halfScr = glm::vec2(engine.Video().displayDims) * 0.5f;
		glm::vec2 wldHalfScr = halfScr / Lumiverse::pxUnit + glm::vec2(0); //padding

		int massCount = 175;
		masses.reserve(massCount);
		for (int m = 0; m < massCount; m++)
		{
			glm::vec2 pos((rng.NextFloat() * 2 - 1) * wldHalfScr.x, (rng.NextFloat() * 2 - 1) * wldHalfScr.y);
			glm::vec2 vel(0.f, 0);
			masses.emplace_back(pos, pos + vel);
		}
	}

	void StartMenu::VRAMInits()
	{
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glm::ivec2 scrDims = engine->Video().displayDims;
		vector<RBFormatParam> formatParams = { { GL_RGBA8, GL_RGBA,  GL_UNSIGNED_BYTE} };
		renderBfr.Create(scrDims.x, scrDims.y, true, formatParams);

		// Point VAO
		{
			ptVAO.setVAOLayout([this]()
				{
					glBindVertexArray(ptVAO);
					glBindBuffer(GL_ARRAY_BUFFER, ptVBO);
					glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ptEBO);

					//Vertex Attribs
					glEnableVertexAttribArray(0);
					glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GonVert), (void*)0);
					glEnableVertexAttribArray(1);
					glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GonVert), (void*)offsetof(GonVert, color));

					glBindVertexArray(0);
				});
			int edges = 6;
			float centerRad = 4;
			float outerRad = 8;
			float outerThick = 2;
			vector<GonVert> verts;
			vector<uint> inds;

			verts.emplace_back(glm::vec2(0), glm::vec4(1));
			for (int i = 0; i < edges; i++)
			{
				float angle = i * 2.f * glm::pi<float>() / edges;
				verts.emplace_back(glm::vec2(glm::cos(angle), glm::sin(angle)) * centerRad, glm::vec4(1));

				inds.emplace_back(0);
				inds.emplace_back(i + 1);
				inds.emplace_back(i != edges - 1 ? i + 2 : 1);
			}

			uint indsOffs = verts.size();
			for (int i = 0; i < edges; i++)
			{
				float angle = i * 2.f * glm::pi<float>() / edges;
				glm::vec2 dir(glm::cos(angle), glm::sin(angle));
				verts.emplace_back(dir * outerRad, glm::vec4(1));
				verts.emplace_back(dir * (outerRad + outerThick), glm::vec4(1));

				uint I = indsOffs + i * 2;
				uint correctedI = i != edges - 1 ? I : indsOffs - 2;
				inds.emplace_back(I + 0); inds.emplace_back(I + 1); inds.emplace_back(correctedI + 2);
				inds.emplace_back(correctedI + 3); inds.emplace_back(correctedI + 2); inds.emplace_back(I + 1);
			}

			ptVBO.uploadBufferData(verts, GL_ARRAY_BUFFER, GL_STATIC_DRAW);
			ptEBO.uploadBufferData(inds, GL_ELEMENT_ARRAY_BUFFER, GL_STATIC_DRAW);
			ptIndsCount = inds.size();
		}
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
		auto& input = engine->Input();
		auto& video = engine->Video();
		glm::vec2 scrDims = video.displayDims;
		glm::vec2 halfScr = scrDims * 0.5f;
		constexpr float pxUnit = Lumiverse::pxUnit;
		glm::vec2 wldHalfScr = halfScr / pxUnit + glm::vec2(0); //padding

		if (engine->running)
		{
			float dt = 1.f/(video.targetFPS == 0 ? 1/engine->deltaTime : (video.vSync ? 60 : video.targetFPS));
			glm::vec2 scrMPos = input.curMPos;
			glm::vec2 mpos = (scrMPos - halfScr) / pxUnit;
			mpos.y *= -1.f;
			bool pressed = input.CurMouseButton(GLFW_MOUSE_BUTTON_LEFT);
			bool inversed = input.CurMouseButton(GLFW_MOUSE_BUTTON_RIGHT);
			int index = -1;
			for (auto& [pos, prevPos] : masses)
			{
				index++;
				glm::vec2 acc(0);
				for (int o = 0; o < masses.size(); o++)
				{
					if (o == index) continue;
					auto relPos = pos - masses[o].first;
					float dist_sq = glm::dot(relPos, relPos);

					dist_sq = glm::max(0.5f, dist_sq);
					if (dist_sq < 8.f)
					{
						acc += 300.f * relPos / dist_sq * glm::inversesqrt(dist_sq);
					}
				}
				if (pressed != inversed)
				{
					auto relPos = -pos + mpos;
					float dist_sq = glm::dot(relPos, relPos);

					dist_sq = glm::max(0.5f, dist_sq);
					acc += 1500.f * relPos / dist_sq * glm::inversesqrt(dist_sq) * (inversed ? -1.f : 1.f);
				}

				glm::vec2 oldPos = pos;
				pos += pos - prevPos + 0.2f * dt * dt * acc;
				prevPos = pos - (pos - oldPos) * (1 - dt * 0.98f);

				if (pos.x > wldHalfScr.x) { prevPos.x = wldHalfScr.x + (pos.x - prevPos.x);  pos.x = wldHalfScr.x;}
				if (pos.x < -wldHalfScr.x) { prevPos.x = -wldHalfScr.x + (pos.x - prevPos.x);  pos.x = -wldHalfScr.x; }
				if (pos.y > wldHalfScr.y) { prevPos.y = wldHalfScr.y + (pos.y - prevPos.y);  pos.y = wldHalfScr.y; }
				if (pos.y < -wldHalfScr.y) { prevPos.y = -wldHalfScr.y + (pos.y - prevPos.y);  pos.y = -wldHalfScr.y; }

			}
		}
	}

	void StartMenu::Render()
	{
		//Binding Render Target
		if (!renderBfr.StartRender()) return;

		glDrawBuffer(GL_COLOR_ATTACHMENT0);
		//glClearColor(0.2f, 0.4f, 0.1f, 1);
		glClearColor(0.08f, 0.11f, 0.12f, 1);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_BLEND);

		glm::vec2 scrDims = engine->Video().displayDims;
		glm::vec2 halfScr = scrDims * 0.5f;
		constexpr float pxUnit = Lumiverse::pxUnit;
		// Matrices
		glm::vec2 halfaxis = halfScr / pxUnit;
		glm::mat4 proj = glm::ortho(-halfaxis.x, halfaxis.x, -halfaxis.y, halfaxis.y, -1.f, 1.f);
		glm::mat4 view = glm::translate(glm::mat4(1), glm::vec3(0));
		glm::mat4 projView = proj * view;

		// Points
		auto& polygonShader = assets->polygonShader;
		if (polygonShader.GlUseShader())
		{
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
			glBindVertexArray(ptVAO);
			for (auto& [pos, prevPos] : masses)
			{
				glm::mat4 transform = glm::translate(projView, glm::vec3(pos, 0));
				transform = glm::scale(transform, glm::vec3(1.f / pxUnit));
				transform = glm::rotate(transform, timeCounter * glm::pi<float>() * 0.5f, glm::vec3(0, 0, 1));
				polygonShader.SetUniform("transform", transform);
				glm::vec3 col = glm::vec3(0.75f, 0.75f, 0.75f);
				polygonShader.SetUniform("tint", glm::vec4(col, 0.75f));

				glDrawElements(GL_TRIANGLES, ptIndsCount, GL_UNSIGNED_INT, 0);
				
			}
			glBindVertexArray(0);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		}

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