#pragma once
#ifndef ASSETS_HPP
#define ASSETS_HPP

#include "Toolkit.hpp"
#include "Renderkit.hpp"
#include "Atlas.hpp"
#include "Font.hpp"
#include "Audio.hpp"
#include "Text.hpp"
//#include "AniModel.hpp"

namespace TLB
{
	// - UIVert -
	struct UIVert
	{
		glm::vec3 pos;
		float spriteIndex;
		glm::vec2 uvs;
		glm::vec4 color = glm::vec4(1);
	};

	class AssetManager
	{
	public:
		std::shared_mutex assetMutex;
		//---------------------
		Atlas uiatlas;
		Font uifont;
		Font bigfont;
		ImFont* imguifont = nullptr;
		//---------------------
		//CubeMap skybox;
		Shader EnginescreenVF;
		Shader uiShader;
		Shader textShader;
		Shader polygonShader;
		Shader polygonInstancedShader;
		Shader rayInstancedShader;
		Shader lineShader;
		//Shader lightPassShader;
		//Shader ssaoBlurShader;
		//Shader ssaoShader;
		//Shader lnDepthShader;
		//Shader gBufferShader;

		Texture temp_s;
		//--------------------
		//Atlas itematlas;
		AudioManager audio;
		Language lang;
		SmartGLID cursorVAO, cursorVBO;
		SmartGLID skyVAO, skyVBO;

		AssetManager();
		void LoadAssets();
	};
}

#endif