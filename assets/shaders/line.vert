#version 330 core

layout (location = 0) in vec2 aPos;

uniform mat4 projView;

void main()
{
	gl_Position = projView * vec4(aPos, 0, 1);
}