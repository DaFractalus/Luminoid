#include "Lumiverse.hpp"
#include "GameEngine.hpp"
#include "Shapes.hpp"

namespace Engine
{
	Lumiverse::Lumiverse(GameEngine& engine) : GameScope(engine), assets(engine.assets.get()),
		frameCounter(0), timeCounter(0),
		gonVAO(GLObjectType::VertexArray), gonVBO(GLObjectType::Buffer), gonEBO(GLObjectType::Buffer),
		lineVAO(GLObjectType::VertexArray), lineVBO(GLObjectType::Buffer),
		ptVAO(GLObjectType::VertexArray), ptVBO(GLObjectType::Buffer), ptEBO(GLObjectType::Buffer),
		laserVAO(GLObjectType::VertexArray), laserVBO(GLObjectType::Buffer), laserEBO(GLObjectType::Buffer), laserMATS(GLObjectType::Buffer),
		rayVAO(GLObjectType::VertexArray), rayVBO(GLObjectType::Buffer), rayEBO(GLObjectType::Buffer), rayVECSRC(GLObjectType::Buffer), rayCOLS(GLObjectType::Buffer), rayINTS(GLObjectType::Buffer)
	{
		name = "Lumiverse";
		VRAMInits();

		{
			int shapeCount = 3;
			for (int s = 0; s < shapeCount; s++)
			{
				int edges = 3 + s;
				float shapeAngle = s * 2.f * glm::pi<float>() / shapeCount;
				vector<glm::vec2> points;
				for (int i = 0; i < edges; i++)
				{
					float angle = i * 2.f * glm::pi<float>() / edges;
					points.emplace_back(-glm::sin(angle), glm::cos(angle));
				}
				shapes.emplace_back(points, 3.f * glm::vec2(-glm::sin(shapeAngle), glm::cos(shapeAngle)));
				shapes[s].SetAngle(30);
			}

			float c = 3;
			vector<float> colors{700, 510, 440};
			for (int s = 0; s < c; s++)
			{
				//vector<float> color{ glm::mix(400.f, 700.f, (float)s / c) };
				vector<float>color = {colors[s]};
				float shapeAngle = s * 2.f * glm::pi<float>() / c;
				float laserAngle = 270.f + s * 360.f / c;
				lasers.emplace_back(color, 5.f * glm::vec2(-glm::sin(shapeAngle), glm::cos(shapeAngle)), laserAngle);
			}
		}
	}

	void Lumiverse::VRAMInits()
	{
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glm::ivec2 scrDims = engine->Video().displayDims;
		vector<RBFormatParam> formatParams = { { GL_RGBA8, GL_RGBA,  GL_UNSIGNED_BYTE} };
		renderBfr.Create(scrDims.x, scrDims.y, true, formatParams);

		// Shapes VAO
		gonVAO.setVAOLayout([this]()
			{
				glBindVertexArray(gonVAO);
				glBindBuffer(GL_ARRAY_BUFFER, gonVBO);
				glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gonEBO);

				//Vertex Attribs
				glEnableVertexAttribArray(0);
				glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GonVert), (void*)0);
				glEnableVertexAttribArray(1);
				glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GonVert), (void*)offsetof(GonVert, color));

				glBindVertexArray(0);
			});

		// Line VAO
		{
			lineVAO.setVAOLayout([this]()
				{
					glBindVertexArray(lineVAO);
					glBindBuffer(GL_ARRAY_BUFFER, lineVBO);

					//Vertex Attribs
					glEnableVertexAttribArray(0);
					glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2* sizeof(float), (void*)0);

				});
			glBindVertexArray(0);
		}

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
				inds.emplace_back(i+1);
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

		// Laser VAO
		{
			laserVAO.setVAOLayout([this]()
				{
					glBindVertexArray(laserVAO);
					glBindBuffer(GL_ARRAY_BUFFER, laserVBO);
					glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, laserEBO);

					//Vertex Attribs
					glEnableVertexAttribArray(0);
					glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GonVert), (void*)0);
					glEnableVertexAttribArray(1);
					glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GonVert), (void*)offsetof(GonVert, color));
					
					//Instance Attribs
					glBindBuffer(GL_ARRAY_BUFFER, laserMATS);
					GLsizei vec4Size = sizeof(glm::vec4);
					glEnableVertexAttribArray(2);
					glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)0);
					glEnableVertexAttribArray(3);
					glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(1 * vec4Size));
					glEnableVertexAttribArray(4);
					glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(2 * vec4Size));
					glEnableVertexAttribArray(5);
					glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(3 * vec4Size));

					glVertexAttribDivisor(2, 1);
					glVertexAttribDivisor(3, 1);
					glVertexAttribDivisor(4, 1);
					glVertexAttribDivisor(5, 1);

					glBindVertexArray(0);
				});

			vector<GonVert> verts;
			vector<uint> inds;
			float w = laserWidth, hlfH = laserHeight/2.f;
			glm::vec4 col = glm::vec4(100, 100, 100, 255) / 255.f;
			glm::vec4 darkCol = glm::vec4(60, 60, 60, 255) / 255.f;
			glm::vec4 altCol = glm::vec4(220, 220, 220, 255) / 255.f;
			verts = {
				{glm::vec2(-w, -hlfH), col},
				{glm::vec2(0, -hlfH), darkCol},
				{glm::vec2(0,  hlfH), darkCol},
				{glm::vec2(-w,  hlfH), col},

				{glm::vec2(-2 * hlfH, -hlfH), altCol },
				{glm::vec2(-hlfH, -hlfH), altCol},
				{glm::vec2(-hlfH,  hlfH), altCol},
				{glm::vec2(-2 * hlfH,  hlfH), altCol}
			};
			inds = { 0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7 };
			laserIndsCount = inds.size();
			laserVBO.uploadBufferData(verts, GL_ARRAY_BUFFER, GL_STATIC_DRAW);
			laserEBO.uploadBufferData(inds, GL_ELEMENT_ARRAY_BUFFER, GL_STATIC_DRAW);

		}

		// Ray VAO
		{
			rayVAO.setVAOLayout([this]()
				{
					/*
					layout (location = 0) in vec3 aPosA;
					layout (location = 1) in vec4 aColor;
					layout (location = 2) in vec4 aVecSrc;
					layout (location = 3) in float Intensity;
					*/
					glBindVertexArray(rayVAO);
					glBindBuffer(GL_ARRAY_BUFFER, rayVBO);
					glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, rayEBO);

					//Vertex Attribs
					glEnableVertexAttribArray(0);
					glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
					
					//Instance Attribs
					GLsizei vec4Size = sizeof(glm::vec4);
					glBindBuffer(GL_ARRAY_BUFFER, rayCOLS);
					glEnableVertexAttribArray(1);
					glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, vec4Size, (void*)0);
					glBindBuffer(GL_ARRAY_BUFFER, rayVECSRC);
					glEnableVertexAttribArray(2);
					glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, vec4Size, (void*)0);
					glBindBuffer(GL_ARRAY_BUFFER, rayINTS);
					glEnableVertexAttribArray(3);
					glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(float), (void*)0);

					glVertexAttribDivisor(1, 1);
					glVertexAttribDivisor(2, 1);
					glVertexAttribDivisor(3, 1);

					glBindVertexArray(0);
				});

			vector<glm::vec3> verts; vector<uint> inds;
			verts = {
				{0, -.5f, 0},
				{1, -.5f, 0},
				{0,  0  , 1},
				{1,  0  , 1},
				{0,  .5f, 0},
				{1,  .5f, 0}
			};
			inds = {0, 1, 2, 3, 2, 1, 2, 3, 4, 5, 4, 3};
			rayIndsCount = inds.size();
			rayVBO.uploadBufferData(verts, GL_ARRAY_BUFFER, GL_STATIC_DRAW);
			rayEBO.uploadBufferData(inds, GL_ELEMENT_ARRAY_BUFFER, GL_STATIC_DRAW);

		}
	}

	void Lumiverse::KeyCallNotice(const GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		auto& input = engine->Input();

		if (action == GLFW_PRESS)
		{
			switch (key)
			{
			case GLFW_KEY_DELETE:
			{
				if (selectedLaserIndex > -1)
				{
					lasers.erase(lasers.begin() + selectedLaserIndex);
					selectedLaserIndex = -1;
				}
				if (selectedShapeIndex > -1)
				{
					shapes.erase(shapes.begin() + selectedShapeIndex);
					selectedShapeIndex = -1;
				}
			}
			break;

			default: break;
			}
		}
	}

	void Lumiverse::MouseButtonCallNotice(const GLFWwindow* window, int button, int action, int mods)
	{

	}

	void Lumiverse::ProcessInput()
	{
		auto& input = engine->Input();
		auto& video = engine->Video();
		glm::vec2 scrDims = engine->Video().displayDims;
		glm::vec2 halfScr = scrDims * 0.5f;
	}

	void Lumiverse::Update()
	{
		auto& input = engine->Input();
		auto& video = engine->Video();
		glm::vec2 scrDims = engine->Video().displayDims;
		glm::vec2 halfScr = scrDims * 0.5f;
		// Checks
		if (-1 >= selectedShapeIndex || selectedShapeIndex >= shapes.size())
		{
			selectedShapeIndex = -1;
			draggingShape = false;
		}
		if (-1 >= selectedLaserIndex || selectedLaserIndex >= lasers.size())
		{
			selectedLaserIndex = -1;
			draggingLaser = false;
		}

		// Edit Updates
		glm::vec2 scrMPos = input.curMPos;
		glm::vec2 mpos = (scrMPos - halfScr) / pxUnit;
		mpos.y *= -1.f;
		bool mousePressed = !windowHovered && input.CurMouseButton(GLFW_MOUSE_BUTTON_LEFT);
		bool mouseClicked = mousePressed && !input.PrevMouseButton(GLFW_MOUSE_BUTTON_LEFT);
		if (mode != EditMode::EraseObject)
		{
			if (mouseClicked)
			{
				// Shapes
				{
					bool selectNew = mode != EditMode::ShapeEdit || selectedShapeIndex < 0;
					if (!selectNew)
					{
						auto& selectShape = shapes[selectedShapeIndex];
						if (selectShape.IsPointInsidePolygon(mpos - selectShape.pos))
						{
							draggingShape = true;
							relDragPoint = mpos - selectShape.pos;
						}
						else selectNew = true;
					}
					if (selectNew)
					{
						draggingShape = false;
						selectedShapeIndex = -1;
						for (auto& shape : shapes)
						{
							float sq_extend = shape.GetSquaredExtend();
							if (sq_extend > 0.f)
							{
								if (!shape.IsPointInsidePolygon(mpos - shape.pos)) continue;

								selectedShapeIndex = &shape - &shapes[0];
								mode = EditMode::ShapeEdit;
								break;
							}
						}
					}
				}

				// Lasers
				{
					bool selectNewLaser = mode != EditMode::LaserEdit || selectedLaserIndex < 0;
					if (!selectNewLaser)
					{
						auto& selectLaser = lasers[selectedLaserIndex];
						glm::vec2 relMPos = mpos - selectLaser.pos;
						if (glm::dot(relMPos, relMPos) < laserRad_sq)
						{
							draggingLaser = true;
							relDragPoint = mpos - selectLaser.pos;
						}
						else selectNewLaser = true;
					}
					if (selectNewLaser)
					{
						selectedLaserIndex = -1;
						for (auto& laser : lasers)
						{
							glm::vec2 relMPos = mpos - laser.pos;
							if (glm::dot(relMPos, relMPos) >= laserRad_sq) continue;

							selectedLaserIndex = &laser - &lasers[0];
							mode = EditMode::LaserEdit;
							break;
						}
					}
				}
			}
			else if (mousePressed)
			{
				if (draggingShape)
				{
					auto& selectShape = shapes[selectedShapeIndex];
					selectShape.pos = mpos - relDragPoint;
				}

				if (draggingLaser)
				{
					auto& selectLaser = lasers[selectedLaserIndex];
					selectLaser.pos = mpos - relDragPoint;
				}
			}
			else { draggingShape = false; draggingLaser = false; }
		}
		else
		{
			if (mouseClicked)
			{
				// Shapes
				bool selectNewShape = selectedShapeIndex < 0;
				if (!selectNewShape)
				{
					auto& selectShape = shapes[selectedShapeIndex];
					if (selectShape.IsPointInsidePolygon(mpos - selectShape.pos))
					{
						shapes.erase(shapes.begin() + selectedShapeIndex);
						selectedShapeIndex = -1;
					}
					else selectNewShape = true;
				}
				if (selectNewShape)
				{
					selectedShapeIndex = -1;
					for (auto& shape : shapes)
					{
						float sq_extend = shape.GetSquaredExtend();
						if (sq_extend > 0.f)
						{
							if (!shape.IsPointInsidePolygon(mpos - shape.pos)) continue;

							selectedShapeIndex = &shape - &shapes[0];
							break;
						}
					}
				}

				// Lasers
				bool selectNewLaser = selectedLaserIndex < 0;
				if (!selectNewLaser)
				{
					auto& selectLaser = lasers[selectedLaserIndex];
					glm::vec2 relMPos = mpos - selectLaser.pos;
					if (glm::dot(relMPos, relMPos) < laserRad_sq)
					{
						lasers.erase(lasers.begin() + selectedLaserIndex);
						selectedLaserIndex = -1;
					}
					else selectNewLaser = true;
				}

				if (selectNewLaser)
				{
					selectedLaserIndex = -1;
					for (auto& laser : lasers)
					{
						glm::vec2 relMPos = mpos - laser.pos;
						if (glm::dot(relMPos, relMPos) >= laserRad_sq) continue;

						selectedLaserIndex = &laser - &lasers[0];
						break;
					}
				}
			}
		}

		//Updates
		if (engine->running)
		{
			std::queue<LightRay> rays;
			for (auto& laser : lasers)
			{
				for (auto& wl : laser.GetColorWavelengths())
				{
					float angle = glm::radians(laser.angle);
					glm::vec2 dir = glm::vec2(glm::cos(angle), glm::sin(angle));
					rays.emplace(laser.pos, dir, wl, laser.intensity);
				}
			}

			while (!rays.empty())
			{
				auto ray = rays.front(); rays.pop();

				RayPath rayPath;
				auto [refract, reflect] = ray.Propagate(shapes, rayPath);
				rayPaths.push_back(rayPath);

				if (refract.intensity > 0.1f) rays.push(refract);
				if (reflect.intensity > 0.1f) rays.push(reflect);

			}
		}

		timeCounter += (float)engine->deltaTime;
		frameCounter++;
	}

	void Lumiverse::Render()
	{
		//Binding Render Target
		if (!renderBfr.StartRender()) return;

		glDrawBuffer(GL_COLOR_ATTACHMENT0);
		glClearColor(backgroundC.r, backgroundC.g, backgroundC.b, 1);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glEnable(GL_BLEND);
		glDisable(GL_DEPTH_TEST);
		glm::vec2 scrDims = engine->Video().displayDims;
		glm::vec2 halfScr = scrDims * 0.5f;

		// Matrices
		glm::vec2 halfaxis = halfScr / pxUnit;
		glm::mat4 proj = glm::ortho(-halfaxis.x, halfaxis.x, -halfaxis.y, halfaxis.y, -1.f, 1.f);
		glm::mat4 view = glm::translate(glm::mat4(1), glm::vec3(0));
		glm::mat4 projView = proj * view;

		// Grid
		auto& lineShader = assets->lineShader;
		if (lineShader.GlUseShader())
		{
			vector<glm::vec2> gridVerts;

			for (int l = 1; l < halfaxis.x + 1; l++)
			{
				gridVerts.emplace_back(glm::vec2(l, halfaxis.y));
				gridVerts.emplace_back(glm::vec2(l, -halfaxis.y));
				gridVerts.emplace_back(glm::vec2(-l, halfaxis.y));
				gridVerts.emplace_back(glm::vec2(-l, -halfaxis.y));
			}
			for (int l = 1; l < halfaxis.y + 1; l++)
			{
				gridVerts.emplace_back(glm::vec2(halfaxis.x, l));
				gridVerts.emplace_back(glm::vec2(-halfaxis.x, l));
				gridVerts.emplace_back(glm::vec2(-halfaxis.x, -l));
				gridVerts.emplace_back(glm::vec2(halfaxis.x, -l));
			}

			lineVBO.uploadBufferData(gridVerts, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
			lineShader.SetUniform("projView", projView);
			lineShader.SetUniform("color", lineC);

			glBindVertexArray(lineVAO);
			glLineWidth(2);
			glDrawArrays(GL_LINES, 0, gridVerts.size());

			// Axis Lines
			gridVerts.clear();
			gridVerts.emplace_back(glm::vec2(0, halfaxis.y));
			gridVerts.emplace_back(glm::vec2(0, -halfaxis.y));
			gridVerts.emplace_back(glm::vec2(-halfaxis.x, 0));
			gridVerts.emplace_back(glm::vec2(halfaxis.x, 0));


			lineVBO.uploadBufferData(gridVerts, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
			lineShader.SetUniform("projView", projView);
			lineShader.SetUniform("color", lineC);
			glLineWidth(4);
			glDrawArrays(GL_LINES, 0, gridVerts.size());
			glBindVertexArray(0);
		}

		// Shapes
		auto& polygonShader = assets->polygonShader;
		if (polygonShader.GlUseShader())
		{
			// Main Shapes
			{
			vector<GonVert> shapeVerts;
			vector<uint> shapeInds;

			for (auto& shape : shapes)
			{
				uint vertsStart = shapeVerts.size();
				for (auto& vert : shape.GetPoints())
				{
					shapeVerts.emplace_back(vert + shape.pos, glm::vec4(1));
				}

				auto indices = shape.Triangulate();
				for (int I = 0; I < indices.size(); I++)
				{
					shapeInds.emplace_back(indices[I].x + vertsStart);
					shapeInds.emplace_back(indices[I].y + vertsStart);
					shapeInds.emplace_back(indices[I].z + vertsStart);
				}
			}

			gonVBO.uploadBufferData(shapeVerts, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
			gonEBO.uploadBufferData(shapeInds, GL_ELEMENT_ARRAY_BUFFER, GL_DYNAMIC_DRAW);

			polygonShader.SetUniform("transform", projView);
			polygonShader.SetUniform("tint", polygonC);

			glBindVertexArray(gonVAO);
			glDrawElements(GL_TRIANGLES, shapeInds.size(), GL_UNSIGNED_INT, 0);
		}
			
			// Create Shape Phantom
			if(mode == EditMode::ShapeEdit && selectedShapeIndex <= -1)
			{
				vector <glm::vec2> points;
				for (int i = 0; i < createPointCount; i++)
				{
					float angle = i * 2.f * glm::pi<float>() / createPointCount;
					points.emplace_back(-glm::sin(angle) * createRadius, glm::cos(angle) * createRadius);
				}
				if (createPointCount == 3)
				{
					//formula determined analytically
					points[0].y = points[1].y +
						(points[2].x - points[1].x) * 0.5f *
						glm::tan((glm::pi<float>() - glm::radians(createTriangleAngle)) * 0.5f);
				}
				Shape createShape(points, createPos);
				vector<GonVert> shapeVerts;
				vector<uint> shapeInds;

				for (auto& vert : createShape.GetPoints())
				{
					shapeVerts.emplace_back(vert + createShape.pos, glm::vec4(1));
				}

				auto indices = createShape.Triangulate();
				for (int I = 0; I < indices.size(); I++)
				{
					shapeInds.emplace_back(indices[I].x);
					shapeInds.emplace_back(indices[I].y);
					shapeInds.emplace_back(indices[I].z);
				}

				gonVBO.uploadBufferData(shapeVerts, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
				gonEBO.uploadBufferData(shapeInds, GL_ELEMENT_ARRAY_BUFFER, GL_DYNAMIC_DRAW);

				polygonShader.SetUniform("transform", projView);
				polygonShader.SetUniform("tint", glm::vec4(0.4f, 0.9f, 0.2f, 0.2f));

				glBindVertexArray(gonVAO);
				glDrawElements(GL_TRIANGLES, shapeInds.size(), GL_UNSIGNED_INT, 0);
			}

			//Selected Shape
			if (selectedShapeIndex >= 0 && (mode == EditMode::ShapeEdit || mode == EditMode::EraseObject))
			{
				auto& selectedShape = shapes[selectedShapeIndex];
				vector<GonVert> selectedVerts;
				vector<uint> selectedInds; selectedInds.resize(selectedShape.GetPoints().size(), 0);
				int index = 0;
				for (auto& vert : selectedShape.GetPoints())
				{
					selectedVerts.emplace_back(vert + selectedShape.pos, glm::vec4(1, 1, 1, 1));
					selectedInds[index] = index;
					index++;
				}
				gonVBO.uploadBufferData(selectedVerts, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
				gonEBO.uploadBufferData(selectedInds, GL_ELEMENT_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
				glm::vec3 col = mode == EditMode::ShapeEdit ? glm::vec3(1, 1, 0) : glm::vec3(0.9f, 0.1f, 0.1f);
				polygonShader.SetUniform("transform", projView);
				glBindVertexArray(gonVAO);
				polygonShader.SetUniform("tint", glm::vec4(col, 0.25f)); glLineWidth(5);
				glDrawArrays(GL_LINE_LOOP, 0, selectedVerts.size());
				polygonShader.SetUniform("tint", glm::vec4(col, 1)); glLineWidth(1);
				glDrawArrays(GL_LINE_LOOP, 0, selectedVerts.size());
			}
			glBindVertexArray(0);
		}

		// Lasers
		//Selected Laser
		if (selectedLaserIndex >= 0 && (mode == EditMode::LaserEdit || mode == EditMode::EraseObject))
		{
			if (polygonShader.GlUseShader())
			{
				auto& laser = lasers[selectedLaserIndex];
				glm::mat4 transform = glm::translate(projView, glm::vec3(laser.pos, 0));
				transform = glm::scale(transform, glm::vec3(3.f / pxUnit));
				transform = glm::rotate(transform, timeCounter * glm::pi<float>() * 0.25f, glm::vec3(0, 0, 1));
				polygonShader.SetUniform("transform", transform);
				glm::vec3 col = mode == EditMode::LaserEdit ? glm::vec3(1, 1, 0) : glm::vec3(0.9f, 0.1f, 0.1f);
				polygonShader.SetUniform("tint", glm::vec4(col, 0.75f));

				glBindVertexArray(ptVAO);
				glDrawElements(GL_TRIANGLES, ptIndsCount, GL_UNSIGNED_INT, 0);
				glBindVertexArray(0);
			}
		}

		auto& polygonInstShader = assets->polygonInstancedShader;
		if(polygonInstShader.GlUseShader())
		{
			// Main Lasers
			{
				vector<glm::mat4> mats; mats.reserve(lasers.size());
				for (auto& laser : lasers)
				{
					glm::mat4 mat = glm::translate(glm::mat4(1), glm::vec3(laser.pos, 0));
					mat = glm::rotate(mat, glm::radians(laser.GetAngle()), glm::vec3(0, 0, 1));
					mats.emplace_back(mat);
				}

				laserMATS.uploadBufferData(mats, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
				polygonInstShader.SetUniform("transform", projView);
				polygonInstShader.SetUniform("tint", glm::vec4(1));

				glBindVertexArray(laserVAO);
				glDrawElementsInstanced(GL_TRIANGLES, laserIndsCount, GL_UNSIGNED_INT, 0, mats.size());
			}

			// Create Laser Phantom
			if (mode == EditMode::LaserEdit && selectedLaserIndex <= -1)
			{
				vector<glm::mat4> mats;

				glm::mat4 mat = glm::translate(glm::mat4(1), glm::vec3(createLaserPos, 0));
				mat = glm::scale(mat, glm::vec3(1.25f));
				mats.emplace_back(mat);

				laserMATS.uploadBufferData(mats, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
				polygonInstShader.SetUniform("transform", projView);
				polygonInstShader.SetUniform("tint", glm::vec4(0.3f, 0.9f, 1, 0.75f));

				glBindVertexArray(laserVAO);
				glDrawElementsInstanced(GL_TRIANGLES, laserIndsCount, GL_UNSIGNED_INT, 0, mats.size());
			}
		}

		// Ray Paths
		if(rayPaths.size() > 0)
		{
			auto& rayShader = assets->rayInstancedShader;
			if (rayShader.GlUseShader())
			{
				vector<glm::vec4> cols; vector<glm::vec4> vecsrc; vector<float> intens;
				cols.reserve(rayPaths.size()); vecsrc.reserve(rayPaths.size()); intens.reserve(rayPaths.size());
				for (auto& ray : rayPaths)
				{
					glm::vec4 color = Laser::wavelengthToRGBA(ray.wl);
					color = glm::vec4(glm::vec3(color) * color.a, 1);
					cols.emplace_back(color);
					vecsrc.emplace_back(ray.vec, ray.src);
					intens.emplace_back(ray.intensity);
				}

				rayCOLS.uploadBufferData(cols, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
				rayVECSRC.uploadBufferData(vecsrc, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);
				rayINTS.uploadBufferData(intens, GL_ARRAY_BUFFER, GL_DYNAMIC_DRAW);

				rayShader.SetUniform("transform", projView);
				rayShader.SetUniform("tint", glm::vec4(1));
				glBindVertexArray(rayVAO);
				glBlendFunc(GL_SRC_ALPHA, GL_ONE);
				glDrawElementsInstanced(GL_TRIANGLES, rayIndsCount, GL_UNSIGNED_INT, 0, rayPaths.size());
				glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			}
			rayPaths.clear();
		}
		glBindVertexArray(0);

		// Points
		if (false && polygonShader.GlUseShader())
		{
			glm::mat4 transform = glm::translate(projView, glm::vec3(1, 2, 0));
			transform = glm::scale(transform, glm::vec3(1.f/pxUnit));
			polygonShader.SetUniform("transform", transform);
			polygonShader.SetUniform("tint", glm::vec4(1));

			glBindVertexArray(ptVAO);
			glDrawElements(GL_TRIANGLES, ptIndsCount, GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}
	}

	void Lumiverse::PackUI()
	{
		windowHovered = false;
		auto& video = engine->Video();
		bool newCollapsed = collapsed;
		ImVec2 windowSize(collapsed ? 580 : video.displayDims.x * 0.75f, collapsed ?  120 : video.displayDims.y * 0.75f);
		ImGui::SetNextWindowPos(ImVec2((video.displayDims.x - windowSize.x)/2, 0));
		ImGui::SetNextWindowSize(windowSize);
		if (!ImGui::Begin(" - Lumiverse Editor", nullptr, ImGuiWindowFlags_NoMove)) { ImGui::End(); return; }
		windowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

		if (ImGui::Button(">>", { 64, 70 })) newCollapsed = !newCollapsed;

		ImGui::SameLine();
		
		{
			float unit = assets->uiatlas.GetUnit();
			float capacity = assets->uiatlas.GetCapacity();

			//Spectate
			auto sprite = assets->uiatlas.GetSprite(1);
			glm::vec2 size(sprite.getOriginW(unit) / (capacity * unit), sprite.getOriginW(unit) / (capacity * unit));
			glm::vec2 uv = glm::vec2(sprite.X + size.x, sprite.Y) / capacity;
			auto tluv = ImVec2(uv.x, uv.y + size.y);
			auto bruv = ImVec2(uv.x + size.x, uv.y);
			if (ImGui::ImageButton("spectate", (ImTextureID)(intptr_t)assets->uiatlas, ImVec2(64, 64), tluv, bruv, ImVec4(0, 0, 0, 0), ImVec4(1, 1, 1, 1)))
			{
				mode = EditMode::Spectate;
			}
			ImGui::SameLine();
			//Shape
			sprite = assets->uiatlas.GetSprite(2);
			size = glm::vec2(sprite.getOriginW(unit) / (capacity * unit), sprite.getOriginW(unit) / (capacity * unit));
			uv = glm::vec2(sprite.X + size.x, sprite.Y) / capacity;
			tluv = ImVec2(uv.x, uv.y + size.y);
			bruv = ImVec2(uv.x + size.x, uv.y);
			if (ImGui::ImageButton("shape", (ImTextureID)(intptr_t)assets->uiatlas, ImVec2(64, 64), tluv, bruv, ImVec4(0, 0, 0, 0), ImVec4(1, 1, 1, 1)))
			{
				mode = EditMode::ShapeEdit;
			}
			ImGui::SameLine();
			//Laser
			sprite = assets->uiatlas.GetSprite(3);
			size = glm::vec2(sprite.getOriginW(unit) / (capacity * unit), sprite.getOriginW(unit) / (capacity * unit));
			uv = glm::vec2(sprite.X + size.x, sprite.Y) / capacity;
			tluv = ImVec2(uv.x, uv.y + size.y);
			bruv = ImVec2(uv.x + size.x, uv.y);
			if (ImGui::ImageButton("laser", (ImTextureID)(intptr_t)assets->uiatlas, ImVec2(64, 64), tluv, bruv, ImVec4(0, 0, 0, 0), ImVec4(1, 1, 1, 1)))
			{
				mode = EditMode::LaserEdit;
			}
			ImGui::SameLine();
			//Erase
			sprite = assets->uiatlas.GetSprite(4);
			size = glm::vec2(sprite.getOriginW(unit) / (capacity * unit), sprite.getOriginW(unit) / (capacity * unit));
			uv = glm::vec2(sprite.X + size.x, sprite.Y) / capacity;
			tluv = ImVec2(uv.x, uv.y + size.y);
			bruv = ImVec2(uv.x + size.x, uv.y);
			if (ImGui::ImageButton("erase", (ImTextureID)(intptr_t)assets->uiatlas, ImVec2(64, 64), tluv, bruv, ImVec4(0, 0, 0, 0), ImVec4(1, 1, 1, 1)))
			{
				mode = EditMode::EraseObject;
			}
			ImGui::SameLine();
			//Play/Pause
			sprite = assets->uiatlas.GetSprite(engine->running ? 5 : 6);
			size = glm::vec2(sprite.getOriginW(unit) / (capacity * unit), sprite.getOriginW(unit) / (capacity * unit));
			uv = glm::vec2(sprite.X + size.x, sprite.Y) / capacity;
			tluv = ImVec2(uv.x, uv.y + size.y);
			bruv = ImVec2(uv.x + size.x, uv.y);
			if (ImGui::ImageButton("playpause", (ImTextureID)(intptr_t)assets->uiatlas, ImVec2(64, 64), tluv, bruv, ImVec4(0, 0, 0, 0), ImVec4(1, 1, 1, 1)))
			{
				engine->running = !engine->running;
			}
			ImGui::SameLine();
			//Debug
			if (ImGui::Button("Info", { 70, 70 }))
			{
				engine->showDebugWin = !engine->showDebugWin;
			}

		}
		if (!collapsed)
		{
			if (mode == EditMode::Spectate)
			{
				ImGui::Text("Spectating");
				ImGui::PushItemWidth(256);
				ImGui::ColorEdit3("Background", glm::value_ptr(backgroundC));
				ImGui::ColorEdit4("Grid", glm::value_ptr(lineC));
				ImGui::ColorEdit4("Glass", glm::value_ptr(polygonC));
				ImGui::PopItemWidth();
			}
			else if (mode == EditMode::ShapeEdit)
			{
				float width = ImGui::GetContentRegionAvail().x;
				ImGui::Text("Shape Edit");
				ImGui::BeginChild("Left", ImVec2(width * 0.5f, 0), true);
				{
					// Shape making params
					float childwidth = ImGui::GetContentRegionAvail().x;
					ImGui::SeparatorText("Making Shapes:");

					ImGui::BulletText("Point Count:");
					ImGui::InputInt("gons## point count", &createPointCount);
					createPointCount = glm::clamp(createPointCount, 3, 128);

					ImGui::BulletText("Shape radius:");
					ImGui::InputFloat("unit## shape radius", &createRadius);
					createRadius = glm::clamp(createRadius, 0.25f, 10.f);

					if (createPointCount == 3)
					{
						ImGui::BulletText("Triangle Top Angle:");
						ImGui::InputFloat("degrees## create tri angle", &createTriangleAngle);
						createTriangleAngle = glm::clamp(createTriangleAngle, 10.f, 180.f);
					}

					ImGui::BulletText("Shape center position:");
					ImGui::InputFloat2("pos## create center", glm::value_ptr(createPos));

					ImGui::BulletText("Material Constants: n = A + B/l^2");
					ImGui::PushItemWidth(childwidth/3.f);
					ImGui::InputFloat("A ## a mat const", &ABconstants.x); ImGui::SameLine();
					ImGui::InputFloat("B ## b mat const", &ABconstants.y);
					ImGui::PopItemWidth();

					if (ImGui::Button("CreateShape"))
					{
						vector<glm::vec2> points;
						for (int i = 0; i < createPointCount; i++)
						{
							float angle = i * 2.f * glm::pi<float>() / createPointCount;
							points.emplace_back(-glm::sin(angle) * createRadius, glm::cos(angle) * createRadius);
						}
						if (createPointCount == 3)
						{
							//formula determined analytically
							points[0].y = points[1].y + 
								(points[2].x - points[1].x) * 0.5f *
								glm::tan((glm::pi<float>() - glm::radians(createTriangleAngle)) * 0.5f);
						}
						selectedShapeIndex = shapes.size();
						shapes.emplace_back(points, createPos);
					}

					//Shape editing params
					if (selectedShapeIndex > -1)
					{
						ImGui::SeparatorText("Editing Shapes:");
						auto& shape = shapes[selectedShapeIndex];
						ImGui::BulletText("Set Angle:");
						ImGui::InputFloat("degrees ## edit angle", &editAngle);
						if (ImGui::Button("Apply Angle"))
						{
							shape.SetAngle(editAngle);
						}
						ImGui::SameLine();
						ImGui::BulletText("Current Angle: %.2f", shape.GetAngle());
						ImGui::BulletText("Shape center position:");
						ImGui::InputFloat2("pos## edit center", glm::value_ptr(shape.pos));
					}

				}
				ImGui::EndChild();

				ImGui::SameLine();

				ImGui::BeginChild("Right", ImVec2(0, 0), true);
				{
					ImGui::Text("Present Objects:");

					if (ImGui::BeginTable("Objects", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY))
					{
						ImGui::TableSetupColumn("ID");
						ImGui::TableSetupColumn("A B");
						ImGui::TableSetupColumn("Location");
						ImGui::TableHeadersRow();

						int index = 0;
						for (auto& obj : shapes)
						{
							ImGui::TableNextRow();

							ImGui::TableSetColumnIndex(1);
							OSS oss_ab;
							oss_ab << std::setprecision(3) << "(" << obj.ABconstants.x << ", " << obj.ABconstants.y << ")";
							ImGui::Text(oss_ab.str().c_str());

							ImGui::TableSetColumnIndex(2);
							OSS oss_pos;
							oss_pos << std::setprecision(2) << "(" << obj.pos.x << ", " << obj.pos.y << ")";
							ImGui::Text(oss_pos.str().c_str());

							ImGui::TableSetColumnIndex(0);

							OSS oss_id;
							oss_id << index << ", " << obj.GetPoints().size() << "-gon";
							if (ImGui::Selectable(oss_id.str().c_str(), selectedShapeIndex == index, ImGuiSelectableFlags_SpanAllColumns))
							{
								selectedShapeIndex = index;
							}
							index++;
						}

						ImGui::EndTable();
					}

				}
				ImGui::EndChild();
			}
			else if (mode == EditMode::LaserEdit)
			{
				float width = ImGui::GetContentRegionAvail().x;
				ImGui::Text("Laser Edit");
				ImGui::BeginChild("Left", ImVec2(width * 0.5f, 0), true);
				{
					//Laser making params
					float childwidth = ImGui::GetContentRegionAvail().x;
					ImGui::SeparatorText("Making Lasers:");

					ImGui::BulletText("Wavelengths:");
					//Draft Wavelengths editing
					{
						ImGui::PushItemWidth(childwidth / 3.f);
						ImGui::InputFloat("nm Wavelength##new draft wl", &newDraftWL);
						newDraftWL = glm::clamp(newDraftWL, 400.f, 700.f);
						glm::vec4 rgba = Laser::wavelengthToRGBA(newDraftWL);
						ImGui::ColorButton("color## new draft wl", ImVec4(rgba.r, rgba.g, rgba.b, 1));
						ImGui::SameLine();
						if (ImGui::Button("Add Wavelength## new draft wl"))
						{
							draftWavelengths.emplace_back(newDraftWL);
						}

						// Spectrum edit
						ImGui::BulletText("Make Spectrum :");
						ImGui::PushItemWidth(120);
						
						ImGui::Text("From "); ImGui::SameLine();
						ImGui::InputFloat("nm##min spectrum wl", &minSpectrumWL); ImGui::SameLine();
						minSpectrumWL = glm::clamp(minSpectrumWL, 400.f, 700.f);
						glm::vec4 rgbaMin = Laser::wavelengthToRGBA(minSpectrumWL);
						ImGui::ColorButton("color## min spectrum wl", ImVec4(rgbaMin.r, rgbaMin.g, rgbaMin.b, 1));
						ImGui::SameLine();
						ImGui::Text(" To "); ImGui::SameLine();
						ImGui::InputFloat("nm##max spectrum wl", &maxSpectrumWL); ImGui::SameLine();
						maxSpectrumWL = glm::clamp(maxSpectrumWL, minSpectrumWL, 700.f);
						glm::vec4 rgbaMax = Laser::wavelengthToRGBA(maxSpectrumWL);
						ImGui::ColorButton("color## max spectrum wl", ImVec4(rgbaMax.r, rgbaMax.g, rgbaMax.b, 1));
						
						ImGui::PopItemWidth();
						ImGui::InputInt("Samples", &draftSpectrumSamples);
						draftSpectrumSamples = glm::clamp(draftSpectrumSamples, 0, 64);
						ImGui::SameLine();
						if (ImGui::Button("Set Spectrum"))
						{
							draftWavelengths.clear();
							for (int i = 0; i < draftSpectrumSamples; i++)
							{
								draftWavelengths.emplace_back(glm::mix(minSpectrumWL, maxSpectrumWL, (float)i/(draftSpectrumSamples - 1.f)));
							}
						}


						if (selectDraftWLIndex > -1)
						{
							ImGui::SameLine();
							if (ImGui::Button(("Remove Wavelength " + std::to_string(selectDraftWLIndex) + "## new draft wl").c_str()))
							{
								draftWavelengths.erase(draftWavelengths.begin() + selectDraftWLIndex);
								selectDraftWLIndex = -1;
							}
						}
						ImGui::PopItemWidth();

						if (ImGui::BeginTable("## draft colors", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 5)))
						{
							ImGui::TableSetupColumn("Index");
							ImGui::TableSetupColumn("Wavelength");
							ImGui::TableSetupColumn("Color");
							ImGui::TableHeadersRow();

							int index = 0;
							for (auto& col : draftWavelengths)
							{
								ImGui::TableNextRow();
								ImGui::TableSetColumnIndex(1);
								OSS oss_wl;
								oss_wl << std::setprecision(3) << col << " nm";
								ImGui::Text(oss_wl.str().c_str());

								ImGui::TableSetColumnIndex(2);
								glm::vec4 rgba = Laser::wavelengthToRGBA(col);
								OSS oss_col;
								oss_col << "##Color " << index;
								ImGui::ColorButton(oss_col.str().c_str(), ImVec4(rgba.r, rgba.g, rgba.b, 1));

								ImGui::TableSetColumnIndex(0);

								OSS oss_id;
								oss_id << index;
								if (ImGui::Selectable(oss_id.str().c_str(), selectDraftWLIndex == index, ImGuiSelectableFlags_SpanAllColumns))
								{
									selectDraftWLIndex = index;
								}
								index++;
							}

							ImGui::EndTable();
						}
					}
					ImGui::BulletText("Laser center position:");
					ImGui::InputFloat2("pos## create center", glm::value_ptr(createLaserPos));

					if (ImGui::Button("CreateLaser"))
					{
						selectedLaserIndex = lasers.size();
						lasers.emplace_back(draftWavelengths, createLaserPos, 0);
					}

					//Laser editing params
					if (selectedLaserIndex > -1)
					{
						ImGui::SeparatorText("Editing Lasers:");
						auto& laser = lasers[selectedLaserIndex];
						ImGui::BulletText("Set Angle:");
						ImGui::InputFloat("degrees ## edit laser angle", &editLaserAngle);
						if (ImGui::Button("Apply Angle"))
						{
							laser.SetAngle(editLaserAngle);
						}
						ImGui::SameLine();
						ImGui::BulletText("Current Angle: %.2f", laser.GetAngle());
						ImGui::BulletText("Laser center position:");
						ImGui::InputFloat2("pos## edit center", glm::value_ptr(laser.pos));
						ImGui::BulletText("Laser Intensity:");
						ImGui::SliderFloat("intensity## edit intensity", &laser.intensity, 0, 2);

						// Selected laser Wavelengths editing
						{
							ImGui::PushItemWidth(childwidth / 3.f);
							ImGui::InputFloat("nm Wavelength##new edit wl", &newEditWL);
							newEditWL = glm::clamp(newEditWL, 400.f, 700.f);
							glm::vec4 rgba = Laser::wavelengthToRGBA(newEditWL);
							ImGui::ColorButton("color## new select wl", ImVec4(rgba.r, rgba.g, rgba.b, 1));
							ImGui::SameLine();
							if (ImGui::Button("Add Wavelength## new edit wl"))
							{
								laser.AddColorWavelength(newEditWL);
							}
							if (selectEditWLIndex > -1)
							{
								ImGui::SameLine();
								if (ImGui::Button(("Remove Wavelength " + std::to_string(selectEditWLIndex) + "## new edit wl").c_str()))
								{
									laser.RemoveWavelengthIndex(selectEditWLIndex);
									selectEditWLIndex = -1;
								}
							}
							ImGui::PopItemWidth();

							if (ImGui::BeginTable("##edit colors", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 5)))
							{
								ImGui::TableSetupColumn("Index");
								ImGui::TableSetupColumn("Wavelength");
								ImGui::TableSetupColumn("Color");
								ImGui::TableHeadersRow();

								int index = 0;
								for (auto& col : laser.GetColorWavelengths())
								{
									ImGui::TableNextRow();
									ImGui::TableSetColumnIndex(1);
									OSS oss_wl;
									oss_wl << std::setprecision(3) << col << " nm";
									ImGui::Text(oss_wl.str().c_str());

									ImGui::TableSetColumnIndex(2);
									glm::vec4 rgba = Laser::wavelengthToRGBA(col);
									OSS oss_col;
									oss_col << "##Color " << index;
									ImGui::ColorButton(oss_col.str().c_str(), ImVec4(rgba.r, rgba.g, rgba.b, 1));

									ImGui::TableSetColumnIndex(0);

									OSS oss_id;
									oss_id << index;
									if (ImGui::Selectable(oss_id.str().c_str(), selectEditWLIndex == index, ImGuiSelectableFlags_SpanAllColumns))
									{
										selectEditWLIndex = index;
									}
									index++;
								}

								ImGui::EndTable();
							}
						}
					}

				}
				ImGui::EndChild();

				ImGui::SameLine();

				ImGui::BeginChild("Right", ImVec2(0, 0), true);
				{
					ImGui::Text("Present Lasers:");

					if (ImGui::BeginTable("##present lasers", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY))
					{
						ImGui::TableSetupColumn("ID");
						ImGui::TableSetupColumn("WL count");
						ImGui::TableSetupColumn("Location");
						ImGui::TableHeadersRow();

						int index = 0;
						for (auto& obj : lasers)
						{
							ImGui::TableNextRow();

							ImGui::TableSetColumnIndex(1);
							OSS oss_wl;
							oss_wl << obj.GetColorWavelengths().size();
							ImGui::Text(oss_wl.str().c_str());
							if (obj.GetColorWavelengths().size() == 1)
							{
								ImGui::SameLine();
								glm::vec4 rgba = Laser::wavelengthToRGBA(obj.GetColorWavelengths()[0]);
								ImGui::ColorButton(("color## only wl" + std::to_string(index)).c_str(), ImVec4(rgba.r, rgba.g, rgba.b, 1));
							}

							ImGui::TableSetColumnIndex(2);
							OSS oss_pos;
							oss_pos << std::setprecision(2) << "(" << obj.pos.x << ", " << obj.pos.y << ")";
							ImGui::Text(oss_pos.str().c_str());

							ImGui::TableSetColumnIndex(0);

							OSS oss_id;
							oss_id << index;
							if (ImGui::Selectable(oss_id.str().c_str(), selectedLaserIndex == index, ImGuiSelectableFlags_SpanAllColumns))
							{
								selectedLaserIndex = index;
							}
							index++;
						}

						ImGui::EndTable();
					}

				}
				ImGui::EndChild();
			}
			else if (mode == EditMode::EraseObject)
			{
				ImGui::Text("Erasing Objects");
				float width = ImGui::GetContentRegionAvail().x;

				ImGui::BeginChild("Left", ImVec2(width * 0.5f, 0), true);
				{
					if(-1 < selectedShapeIndex && selectedShapeIndex < shapes.size() && ImGui::Button("Erase Selected Shape"))
					{
						shapes.erase(shapes.begin() + selectedShapeIndex);
						selectedShapeIndex = -1;
					}
					if (ImGui::BeginTable("##present shapes", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY))
					{
						ImGui::TableSetupColumn("ID");
						ImGui::TableSetupColumn("A B");
						ImGui::TableSetupColumn("Location");
						ImGui::TableHeadersRow();

						int index = 0;
						for (auto& obj : shapes)
						{
							ImGui::TableNextRow();

							ImGui::TableSetColumnIndex(1);
							OSS oss_ab;
							oss_ab << std::setprecision(3) << "(" << obj.ABconstants.x << ", " << obj.ABconstants.y << ")";
							ImGui::Text(oss_ab.str().c_str());

							ImGui::TableSetColumnIndex(2);
							OSS oss_pos;
							oss_pos << std::setprecision(2) << "(" << obj.pos.x << ", " << obj.pos.y << ")";
							ImGui::Text(oss_pos.str().c_str());

							ImGui::TableSetColumnIndex(0);

							OSS oss_id;
							oss_id << index << ", " << obj.GetPoints().size() << "-gon";
							if (ImGui::Selectable(oss_id.str().c_str(), selectedShapeIndex == index, ImGuiSelectableFlags_SpanAllColumns))
							{
								selectedShapeIndex = index;
							}
							index++;
						}

						ImGui::EndTable();
					}

				}
				ImGui::EndChild();

				ImGui::SameLine();

				ImGui::BeginChild("Right", ImVec2(0, 0), true);
				{
					if (-1 < selectedLaserIndex && selectedLaserIndex < lasers.size() && ImGui::Button("Erase Selected Laser"))
					{
						lasers.erase(lasers.begin() + selectedLaserIndex);
						selectedLaserIndex = -1;
					}
					if (ImGui::BeginTable("##present lasers", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY))
					{
						ImGui::TableSetupColumn("ID");
						ImGui::TableSetupColumn("WL count");
						ImGui::TableSetupColumn("Location");
						ImGui::TableHeadersRow();

						int index = 0;
						for (auto& obj : lasers)
						{
							ImGui::TableNextRow();

							ImGui::TableSetColumnIndex(1);
							OSS oss_wl;
							oss_wl << obj.GetColorWavelengths().size();
							ImGui::Text(oss_wl.str().c_str());
							if (obj.GetColorWavelengths().size() == 1)
							{
								ImGui::SameLine();
								glm::vec4 rgba = Laser::wavelengthToRGBA(obj.GetColorWavelengths()[0]);
								ImGui::ColorButton(("color## only wl" + std::to_string(index)).c_str(), ImVec4(rgba.r, rgba.g, rgba.b, 1));
							}

							ImGui::TableSetColumnIndex(2);
							OSS oss_pos;
							oss_pos << std::setprecision(2) << "(" << obj.pos.x << ", " << obj.pos.y << ")";
							ImGui::Text(oss_pos.str().c_str());

							ImGui::TableSetColumnIndex(0);

							OSS oss_id;
							oss_id << index;
							if (ImGui::Selectable(oss_id.str().c_str(), selectedLaserIndex == index, ImGuiSelectableFlags_SpanAllColumns))
							{
								selectedLaserIndex = index;
							}
							index++;
						}

						ImGui::EndTable();
					}

				}
				ImGui::EndChild();
			}
		}

		collapsed = newCollapsed;
		ImGui::End();

		// Editing Window
		if (mode == EditMode::LaserEdit && selectedLaserIndex > -1)
		{
			auto& laser = lasers[selectedLaserIndex];
			ImVec2 windowSize(video.displayDims.x * 0.5f, 40 + 2 * 40 + (laser.GetColorWavelengths().size() == 1 ? 40 : 0));
			ImGui::SetNextWindowPos(ImVec2((video.displayDims.x - windowSize.x) / 2, video.displayDims.y - windowSize.y));
			ImGui::SetNextWindowSize(windowSize);
			if (!ImGui::Begin("Quick Edit ##laser", nullptr, ImGuiWindowFlags_NoMove)) { ImGui::End(); return; }
			windowHovered |= ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

			if (laser.GetColorWavelengths().size() == 1)
			{
				float wl = laser.GetColorWavelengths()[0];
				ImGui::SliderFloat("Wavelength", &wl, 400, 700); ImGui::Separator();
				laser.SetColorWavelength(0, wl);
			}
			ImGui::SliderFloat("Angle", &laser.angle, 0, 360); ImGui::Separator();
			ImGui::SliderFloat("Intensity", &laser.intensity, 0, 2); ImGui::Separator();

			ImGui::End();
		}
		else if (mode == EditMode::ShapeEdit && selectedShapeIndex > -1)
		{
			auto& shape = shapes[selectedShapeIndex];
			ImVec2 windowSize(video.displayDims.x * 0.5f, 40 + 3 * 40);
			ImGui::SetNextWindowPos(ImVec2((video.displayDims.x - windowSize.x) / 2, video.displayDims.y - windowSize.y));
			ImGui::SetNextWindowSize(windowSize);
			if (!ImGui::Begin("Quick Edit ##shape", nullptr, ImGuiWindowFlags_NoMove)) { ImGui::End(); return; }
			windowHovered |= ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

			float angle = shape.GetAngle();
			ImGui::SliderFloat("Angle", &angle, 0, 360); ImGui::Separator();
			shape.SetAngle(angle);
			ImGui::SliderFloat("A const", &shape.ABconstants.x, 1, 2); ImGui::Separator();
			float Bconst = shape.ABconstants.y * 0.001f;
			ImGui::SliderFloat("x10^3 nm^2 B const", &Bconst, 0, 15); ImGui::Separator();
			shape.ABconstants.y = Bconst * 1000.f;

			ImGui::End();
		}
	}

	void Lumiverse::NotifyBurried()
	{
	}

	void Lumiverse::NotifySurfaced()
	{
	}

	void Lumiverse::Terminate()
	{

	}
}