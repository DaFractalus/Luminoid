#pragma once

namespace Engine
{
	struct GonVert
	{
		glm::vec2 pos;
		glm::vec4 color;
	};

	class Shape
	{
		vector<glm::vec2> org_points;
		vector<glm::vec2> points;
		float sq_extend = 0.f;
		int farthestIndex = 0;
		float angle = 0;
	public:
		glm::vec2 ABconstants = glm::vec2(1.5, 5000); // B in nm^2
		glm::vec2 pos;

		Shape(vector<glm::vec2> points, glm::vec2 pos) : org_points(points), points(points), pos(pos) 
		{
			for (auto& point : points)
			{
				float sq_dist = glm::dot(point, point);
				if (sq_dist > sq_extend)
				{
					sq_extend = sq_dist;
					farthestIndex = &point - &points[0];
				}
			}
		}

		inline float GetSquaredExtend() { return sq_extend; }

		inline void SetPointPos(int index, glm::vec2 newPos) 
		{
			if (index >= 0 && index < points.size()) points[index] = newPos;
			if(index == farthestIndex)
			{
				sq_extend = 0.f;
				for (int i = 0; i < points.size(); i++)
				{
					float sq_dist = glm::dot(points[i], points[i]);
					if (sq_dist > sq_extend)
					{
						sq_extend = sq_dist;
						farthestIndex = i;
					}
				}
			} 
		}

		inline void AddPoint(glm::vec2 point) { points.push_back(point); }

		inline const std::vector<glm::vec2>& GetPoints() { return points; }

		void SetAngle(float applyAngle)
		{
			angle = glm::mod(applyAngle, 360.f);
			float radAngle = glm::radians(angle);
			float cs = glm::cos(radAngle);
			float sn = glm::sin(radAngle);
			int index = 0;
			for (auto& point : points)
			{
				const auto& orgPoint = org_points[index];
				point = glm::vec2(orgPoint.x * cs - orgPoint.y * sn, orgPoint.x * sn + orgPoint.y * cs);
				index++;
			}
		}

		float GetAngle() const { return angle; };

		inline static float Cross(glm::vec2 a, glm::vec2 b) { return a.x * b.y - a.y * b.x; }

		inline static bool IsConvex(glm::vec2 a, glm::vec2 b, glm::vec2 c) { return Cross(b - a, c - b) > 0.0f; }

		bool IsPointInsidePolygon(glm::vec2 p) const
		{
			float sq_dist = glm::dot(p, p);
			if (sq_dist > sq_extend) return false;

			bool inside = false;

			for (int i = 0, j = points.size() - 1; i < points.size(); j = i++)
			{
				glm::vec2 a = points[i];
				glm::vec2 b = points[j];
				if ((a.y > p.y) == (b.y > p.y)) continue;

				float x = (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x;
				if (p.x < x) inside = !inside;

			}

			return inside;

		}

		static bool PointInTriangle(glm::vec2 p, glm::vec2 a, glm::vec2 b, glm::vec2 c)
		{
			float d1 = Cross(b - a, p - a);
			float d2 = Cross(c - b, p - b);
			float d3 = Cross(a - c, p - c);

			return d1 >= 0 && d2 >= 0 && d3 >= 0;
		}

		std::vector<glm::uvec3> Triangulate()
		{
			std::vector<glm::uvec3> triangles;
			std::vector<int> indices(points.size());

			for (int i = 0; i < points.size(); i++)
				indices[i] = i;

			while (indices.size() > 3)
			{
				bool foundEar = false;

				for (int i = 0; i < indices.size(); i++)
				{
					int prev = indices[(i - 1 + indices.size()) % indices.size()];
					int curr = indices[i];
					int next = indices[(i + 1) % indices.size()];

					glm::vec2 a = points[prev];
					glm::vec2 b = points[curr];
					glm::vec2 c = points[next];

					if (!Shape::IsConvex(a, b, c)) continue;

					bool containsPoint = false;

					for (int j : indices)
					{
						if (j == prev || j == curr || j == next) continue;

						if (Shape::PointInTriangle(points[j], a, b, c))
						{
							containsPoint = true;
							break;
						}
					}

					if (containsPoint) continue;

					triangles.emplace_back(prev, curr, next);
					indices.erase(indices.begin() + i);

					foundEar = true;
					break;
				}

				if (!foundEar) return {}; // Invalid or unsupported polygon
			}

			triangles.emplace_back(indices[0], indices[1], indices[2]);

			return triangles;
		}
		
		static bool RaySegmentIntersection(glm::vec2 O, glm::vec2 D, glm::vec2 A, glm::vec2 B, glm::vec2& intersection)
		{
			glm::vec2 E = B - A;
			glm::vec2 AO = A - O;

			float denom = D.x * E.y - D.y * E.x;

			if (abs(denom) < 1e-6f)
				return false;

			float t = (AO.x * E.y - AO.y * E.x) / denom;
			float u = (AO.x * D.y - AO.y * D.x) / denom;

			if (t < 0.0f || u < 0.0f || u > 1.0f)
				return false;

			intersection = O + t * D;
			return true;
		}

		bool DoesRayIntersect(glm::vec2 O, glm::vec2 D, glm::vec2& closestIntersection, glm::vec2& normal) const
		{
			float closestT = FLT_MAX;
			bool hit = false;
			glm::vec2 a, b;

			for (int i = 0; i < points.size(); i++)
			{
				glm::vec2 intersection;

				if (RaySegmentIntersection(O, D, points[i] + pos, points[(i + 1) % points.size()] + pos, intersection))
				{
					float t = glm::dot(intersection - O, D) / glm::dot(D, D);
					if (t < closestT)
					{
						closestT = t;
						hit = true;
						a = points[i];
						b = points[(i + 1) % points.size()];
					}
				}
			}

			if (hit)
			{
				closestIntersection = O + D * closestT;
				auto ab = b - a;
				normal = glm::normalize(glm::vec2(ab.y, -ab.x));
			}
			return hit;
		}

	};

	class Laser
	{
		vector<float> colors; // wavelength in nm[400, 700]
	public:
		float angle;
		glm::vec2 pos;
		float intensity = 1; // 0 - 2

		Laser(vector<float> colors, glm::vec2 pos, float angle) : colors(colors), pos(pos), angle(glm::mod(angle, 360.f)) {}

		inline void SetColorWavelength(int index, float wavelength)
		{
			if (400 > wavelength || wavelength > 700) return;
			if (index >= 0 && index < colors.size()) colors[index] = wavelength;
		}

		inline void AddColorWavelength(float wavelength)
		{ 
			if (400 <= wavelength && wavelength <= 700) { colors.emplace_back(wavelength); }
		}

		inline void RemoveWavelengthIndex(int index)
		{
			if (0 > index || index >= colors.size()) return;
			colors.erase(colors.begin() + index);
		}

		inline const std::vector<float>& GetColorWavelengths() { return colors; }

		static glm::vec4 wavelengthToRGBA(double wavelength, double gamma = 0.8)
		{
			glm::vec4 col(0);

			if (wavelength >= 380.0 && wavelength < 440.0) {
				col.r = -(wavelength - 440.0) / (440.0 - 380.0);
				col.g = 0.0;
				col.b = 1.0;
			}
			else if (wavelength >= 440.0 && wavelength < 490.0) {
				col.r = 0.0;
				col.g = (wavelength - 440.0) / (490.0 - 440.0);
				col.b = 1.0;
			}
			else if (wavelength >= 490.0 && wavelength < 510.0) {
				col.r = 0.0;
				col.g = 1.0;
				col.b = -(wavelength - 510.0) / (510.0 - 490.0);
			}
			else if (wavelength >= 510.0 && wavelength < 580.0) {
				col.r = (wavelength - 510.0) / (580.0 - 510.0);
				col.g = 1.0;
				col.b = 0.0;
			}
			else if (wavelength >= 580.0 && wavelength < 645.0) {
				col.r = 1.0;
				col.g = -(wavelength - 645.0) / (645.0 - 580.0);
				col.b = 0.0;
			}
			else if (wavelength >= 645.0 && wavelength <= 780.0) {
				col.r = 1.0;
				col.g = 0.0;
				col.b = 0.0;
			}

			// Fade alpha smoothly at the UV (380-420 nm) and IR (700-780 nm) edges
			if (wavelength >= 380.0 && wavelength < 420.0) {
				col.a = (wavelength - 380.0) / (420.0 - 380.0);
			}
			else if (wavelength >= 420.0 && wavelength <= 700.0) {
				col.a = 1.0;
			}
			else if (wavelength > 700.0 && wavelength <= 780.0) {
				col.a = (780.0 - wavelength) / (780.0 - 700.0);
			}
			
			return col;
		}

		void SetAngle(float applyAngle)
		{
			angle = glm::mod(applyAngle, 360.f);
		}

		float GetAngle() const { return angle; };

	};

	struct RayPath
	{
		glm::vec2 src, vec;
		float wl, intensity;
	};

	struct LightRay
	{
		glm::vec2 src, dir;
		float wl, intensity;

		std::pair<LightRay, LightRay> Propagate(const vector<Shape>& shapes, RayPath& rayPath) const
		{
			glm::vec2 dir = glm::normalize(this->dir);

			int mediumCount = 0;
			int intersectedShapeIndex = -1;
			glm::vec2 intersect = glm::vec2(0);
			glm::vec2 normal = glm::vec2(0);
			bool hit = false;

			int index = -1;
			for (auto& shape : shapes) //iterate over all shapes
			{
				index++;
				glm::vec2 newIntersect;
				glm::vec2 newNormal;
				bool newHit = shape.DoesRayIntersect(src, dir, newIntersect, newNormal); //detect if the ray hits the shape
				if (!newHit) continue;

				//if the source is inside the shape, add the fact to a counter,
				//this is used later to take into consideration both case: overlapping shapes and source being inside a shape
				bool srcInside = shape.IsPointInsidePolygon(-shape.pos + src);
				if (srcInside) mediumCount++;

				// if it's the first hit or it's a closer intersection;
				if (!hit || glm::dot(newIntersect - src, newIntersect - src) < glm::dot(intersect - src, intersect - src))
				{
					//check wether stepping by a small amount towards dir guarentees us to be inside the shape
					//(false case used to guarentee outside he shape)
					auto smallStep = dir * 0.001f;
					bool smallStepInside = shape.IsPointInsidePolygon(-shape.pos + newIntersect + smallStep);
					//if the source is outside and the hit+step is inside, or viceversa, consider it as a crossing
					if (srcInside != smallStepInside)
					{
						intersect = newIntersect;
						normal = newNormal;
						intersectedShapeIndex = index;
						hit = true;
					}
				}
			}

			int prevMediumCount = mediumCount;

			LightRay refractRay = { src, dir, wl, 0 };
			LightRay reflectRay = { src, dir, wl, 0 };

			if (!hit) rayPath = RayPath(src, 100.f * dir, wl, intensity);
			else
			{
				const auto& intersectShape = shapes[intersectedShapeIndex];
				//if there has been a hit and it caused the ray to go outside the shape, decrement the medium count
				//(else it's going inside the shape, also a crossing but increment the medium count)
				if (intersectShape.IsPointInsidePolygon(-intersectShape.pos + src)) mediumCount--;
				else mediumCount++;
				rayPath = RayPath(src, intersect - src, wl, intensity); //returning the ray's trajectory until the intersection

				// Refraction & Reflection
				auto smallStep = dir * 0.001f;
				glm::vec2 refractStart = intersect + smallStep;
				glm::vec2 reflectStart = intersect - smallStep;
				if (prevMediumCount == 0) // crossed in
				{
					float N = intersectShape.ABconstants.x + intersectShape.ABconstants.y / (wl * wl);

					refractRay.src = refractStart;
					refractRay.dir = glm::refract(dir, normal, 1.f / N);
					refractRay.intensity = - glm::dot(normal, dir) * intensity;
					
					reflectRay.src = reflectStart;
					reflectRay.dir = glm::reflect(dir, normal);
					reflectRay.intensity = (intensity - refractRay.intensity) * 0.98f;
				}
				else if (mediumCount == 0) //crossed out
				{
					float N = intersectShape.ABconstants.x + intersectShape.ABconstants.y / (wl * wl);

					refractRay.src = refractStart;
					refractRay.dir = glm::refract(dir, -normal, N);
					refractRay.intensity = glm::dot(normal, refractRay.dir) * intensity;

					reflectRay.src = reflectStart;
					reflectRay.dir = glm::reflect(dir, normal);
					reflectRay.intensity = (intensity - refractRay.intensity) * 0.98f;
				}
				else
				{
					refractRay.intensity = intensity * 0.95f;
					refractRay.src = refractStart;
					reflectRay.intensity = 0;
				}
			}

			return { refractRay, reflectRay };
		}
	};
}