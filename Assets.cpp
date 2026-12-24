#include "Assets.hpp"
#include "ModelImport.hpp"
#include "Audio.hpp"
#include "Text.hpp"

namespace TLB
{
    AssetManager::AssetManager() :
        uiatlas(16, 128, false), uifont(10),// atlas(16, 64, true),
        //itematlas(16, 64, false), audio(), lang(),
        skyVAO(GLObjectType::VertexArray), skyVBO(GLObjectType::Buffer),
        cursorVAO(GLObjectType::VertexArray), cursorVBO(GLObjectType::Buffer)
    {

    }

    void AssetManager::LoadAssets()
    {
        //Preventing other threads from accessing assets while loading.
        std::unique_lock lock(assetMutex);

        //Cursor
        {
            cursorVAO.setVAOLayout([this]()
                {
                    glBindVertexArray(cursorVAO);
                    glBindBuffer(GL_ARRAY_BUFFER, cursorVBO);

                    glEnableVertexAttribArray(0);
                    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(UIVert), (void*)0);
                    glEnableVertexAttribArray(1);
                    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(UIVert), (void*)offsetof(UIVert, uvs));
                    glEnableVertexAttribArray(2);
                    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(UIVert), (void*)offsetof(UIVert, color));

                    glBindVertexArray(0);
                });

            auto& rect = uiatlas.GetWhite();
            float tileIndex = (float)(rect.X + uiatlas.GetCapacity() * rect.Y);

            glm::vec4 outlineCol(0, 0.1f, 0.2f, 1);
            glm::vec4 highlightCol(1, 0.8f, 0.f, 1);
            glm::vec4 aboveCol(0.9f, 0.95f, 1, 1);
            glm::vec4 belowCol = aboveCol * 0.75f;

            int size = 24;
            int hfsize = size * .5f;
            int outlineW = 2;
            vector<UIVert> verts = {
                //Outline
                {glm::vec3(0, 0, 0), tileIndex, glm::vec2(0), outlineCol},
                {glm::vec3(hfsize , hfsize , 0), tileIndex, glm::vec2(0), outlineCol},
                {glm::vec3(hfsize - outlineW, size, 0), tileIndex, glm::vec2(0), outlineCol},

                {glm::vec3(0, 0, 0), tileIndex, glm::vec2(0), outlineCol},
                {glm::vec3(hfsize , hfsize , 0), tileIndex, glm::vec2(0), outlineCol},
                {glm::vec3(size, hfsize - outlineW, 0), tileIndex, glm::vec2(0), outlineCol},
                //highlight
                {glm::vec3(hfsize * (1 + 0.25f), hfsize * (1 + 0.25f), 0), tileIndex, glm::vec2(0), highlightCol},
                {glm::vec3(size - hfsize * 0.25f, size - hfsize * 0.25f, 0), tileIndex, glm::vec2(0), highlightCol},
                {glm::vec3(hfsize * (1.5f + 0.2f), hfsize * (1.5f - 0.2f), 0), tileIndex, glm::vec2(0), highlightCol},
                {glm::vec3(hfsize * (1 + 0.25f), hfsize * (1 + 0.25f), 0), tileIndex, glm::vec2(0), highlightCol},
                {glm::vec3(size - hfsize * 0.25f, size - hfsize * 0.25f, 0), tileIndex, glm::vec2(0), highlightCol},
                {glm::vec3(hfsize * (1.5f - 0.2f), hfsize * (1.5f + 0.2f), 0), tileIndex, glm::vec2(0), highlightCol},
                //above
                {glm::vec3(outlineW, outlineW, 0), tileIndex, glm::vec2(0), aboveCol},
                {glm::vec3(hfsize - outlineW / 2.f, hfsize - outlineW / 2.f, 0), tileIndex, glm::vec2(0), aboveCol},
                {glm::vec3(size - outlineW, hfsize - outlineW, 0), tileIndex, glm::vec2(0), aboveCol},
                //below
                {glm::vec3(outlineW, outlineW, 0), tileIndex, glm::vec2(0), belowCol},
                {glm::vec3(hfsize - outlineW / 2.f, hfsize - outlineW / 2.f, 0), tileIndex, glm::vec2(0), belowCol},
                {glm::vec3(hfsize - outlineW, size - outlineW, 0), tileIndex, glm::vec2(0), belowCol},
            };

            cursorVBO.uploadBufferData(verts, GL_ARRAY_BUFFER, GL_STATIC_DRAW);
        }

        //Fonts
        //auto fontPath = "assets/Atkinson-Hyperlegible-Bold-102.otf";
        auto fontPath = "assets/Bender-Bold.otf";
        //auto fontPath = "assets/math.ttf";
        ImGuiIO& io = ImGui::GetIO();
        imguifont = io.Fonts->AddFontFromFileTTF(fontPath, 24.f);
        if (imguifont) { io.Fonts->Build(); }
        else { std::cout << "[AssetManager] | WARNING: ImGui unable to load font\n"; }
        uifont.Load(fontPath, 48);
        bigfont.Load("assets/ka1.ttf", 64);

        //UI
        //uiatlas.PackTexture(1, "assets/logo/strikezone_logo_quarter.png");

        //Shaders
        EnginescreenVF.Load("assets/shaders/Enginescreen.vert", "assets/shaders/screen.frag");
        uiShader.Load("assets/shaders/ui.vert", "assets/shaders/ui.frag");
        textShader.Load("assets/shaders/text.vert", "assets/shaders/text.frag");
        polygonShader.Load("assets/shaders/2Dpolygon_color.vert", "assets/shaders/2Dpolygon_color.frag");
        polygonInstancedShader.Load("assets/shaders/2Dpolygon_color_instanced.vert", "assets/shaders/2Dpolygon_color.frag");
        rayInstancedShader.Load("assets/shaders/2Dray_instanced.vert", "assets/shaders/2Dpolygon_color.frag");
        lineShader.Load("assets/shaders/line.vert", "assets/shaders/line.frag");
        //lightPassShader.Load("assets/shaders/simple.vert", "assets/shaders/lightPass.frag");
        //ssaoBlurShader.Load("assets/shaders/screenSimple.vert", "assets/shaders/ssaoBlur.frag");
        //ssaoShader.Load("assets/shaders/screenSimple.vert", "assets/shaders/ssao.frag");
        //lnDepthShader.Load("assets/shaders/simple.vert", "assets/shaders/lnDepth.frag");
        //gBufferShader.Load("assets/shaders/gBuffer.vert", "assets/shaders/gBuffer.frag");

        //
        temp_s.Load("assets/default.png");
        temp_s.type = "specular";

        uiatlas.PackTexture(1, "assets/lense.png");
        uiatlas.PackTexture(2, "assets/prism.png");
        uiatlas.PackTexture(3, "assets/laser.png");
        uiatlas.PackTexture(4, "assets/eraser.png");
        uiatlas.PackTexture(5, "assets/pause.png");
        uiatlas.PackTexture(6, "assets/play.png");

        //sky
        vector<std::string> faces
        { "assets/sbs/sb1/sb_right.png",
          "assets/sbs/sb1/sb_left.png",
          "assets/sbs/sb1/sb_top.png",
          "assets/sbs/sb1/sb_bottom.png",
          "assets/sbs/sb1/sb_front.png",
          "assets/sbs/sb1/sb_back.png" };
        //skybox.Load(faces);

        static const std::vector<float> skyboxVertices = {
            // positions          
        -1.0f, 1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,

        -1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,

        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f, 1.0f,
        -1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,

        -1.0f, 1.0f, -1.0f,
        1.0f, 1.0f, -1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        -1.0f, 1.0f, 1.0f,
        -1.0f, 1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, 1.0f
        };

        glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
        skyVBO.uploadBufferData(skyboxVertices, GL_ARRAY_BUFFER, GL_STATIC_DRAW);

        skyVAO.setVAOLayout([this]()
            {
                glBindVertexArray(skyVAO);
                glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
                glEnableVertexAttribArray(0);
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 3, (void*)0);
            });
        glBindVertexArray(0);

    }

}