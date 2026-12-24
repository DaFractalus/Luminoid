#version 330 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec4 aColor;
layout (location = 2) in mat4 model;

uniform mat4 transform;

out vec4 color;

void main()
{
	color = aColor;
	gl_Position = transform * model * vec4(aPos.x, aPos.y, 0.f, 1);
}