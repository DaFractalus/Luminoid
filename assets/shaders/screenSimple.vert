#version 330 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

uniform sampler2D Input;

out vec2 TexCoord;
flat out vec2 texelSize;

void main()
{
	TexCoord = aTexCoord;
	texelSize = 1. / textureSize(Input, 0);
	gl_Position = vec4(aPos.x, aPos.y, 0, 1);
}