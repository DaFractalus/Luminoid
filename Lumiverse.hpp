#pragma once

#include "GameScope.hpp"
#include "Assets.hpp"
#include "Shapes.hpp"

using namespace TLB;
namespace Engine
{
	enum struct EditMode
	{
		Spectate, ShapeEdit, LaserEdit, EraseObject
	};

	class Lumiverse : public GameScope
	{
	public:
		std::size_t frameCounter = 0;
		float timeCounter = 0;

		AssetManager* assets;
		constexpr static float pxUnit = 64;

		SmartGLID gonVAO, gonVBO, gonEBO;
		SmartGLID lineVAO, lineVBO;
		SmartGLID ptVAO, ptVBO, ptEBO;
		uint ptIndsCount;
		SmartGLID laserVAO, laserVBO, laserEBO, laserMATS;
		uint laserIndsCount;
		SmartGLID rayVAO, rayVBO, rayEBO, rayVECSRC, rayCOLS, rayINTS;
		uint rayIndsCount;
		
		bool collapsed = true, windowHovered = false;
		EditMode mode = EditMode::Spectate;

		vector<Shape> shapes;

		int selectedShapeIndex = -1;
		bool draggingShape = false;
		glm::vec2 relDragPoint;

		int createPointCount = 3;
		glm::vec2 createPos;
		glm::vec2 ABconstants = glm::vec2(1.5, 5000); // B in nm^2
		float createRadius = 1;
		float createTriangleAngle = 60;
		float editAngle = 0;

		glm::vec3 backgroundC = glm::vec3(20, 20, 30) / 255.f;
		glm::vec4 lineC = glm::vec4(1, 1, 1, 0.05f);
		glm::vec4 polygonC = glm::vec4(178, 239, 255, 25)/ 255.f;

		vector<Laser> lasers;

		constexpr static float laserWidth = 0.75f, laserHeight = 0.125f;
		constexpr static float laserRad_sq = glm::max(laserWidth, laserHeight) * glm::max(laserWidth, laserHeight) * 0.25f;
		int selectedLaserIndex = -1;
		bool draggingLaser = false;
		float editLaserAngle = 0;
		float newDraftWL = 400;
		float newEditWL = 400;
		glm::vec2 createLaserPos;
		vector<float> draftWavelengths;
		int draftSpectrumSamples = 10;
		float minSpectrumWL = 400;
		float maxSpectrumWL = 700;
		int selectDraftWLIndex = -1;
		int selectEditWLIndex = -1;
		
		vector<RayPath> rayPaths;

		Lumiverse(GameEngine& engine);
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