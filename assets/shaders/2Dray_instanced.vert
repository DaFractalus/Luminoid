#version 330 core

layout (location = 0) in vec3 aPosA;
layout (location = 1) in vec4 aColor;
layout (location = 2) in vec4 aVecSrc;
layout (location = 3) in float Intensity;


uniform mat4 transform;
const float laserThickness = 0.25f;

out vec4 color;

void main()
{
	color = aColor * aPosA.z * min(1, pow(Intensity, 1/3.f));
	vec2 pos = aPosA.xy;

	vec2 ray = aVecSrc.xy;
	vec2 src = aVecSrc.zw;

	pos.y *= Intensity * laserThickness * 0.5f;

	float invRayLength = inversesqrt(dot(ray, ray));

	pos = vec2( pos.x * ray.x - pos.y * ray.y * invRayLength,
				pos.x * ray.y + pos.y * ray.x * invRayLength);

	pos += src;

	gl_Position = transform * vec4(pos, 0, 1);
}