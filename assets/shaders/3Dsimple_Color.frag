#version 330 core

in vec2 TexCoord;
in vec3 viewFragPos;
in vec3 viewNormal;

uniform vec4 color; 

out vec4 FragColor;

uniform vec4 tint;

void main()
{
	FragColor = color * tint;
}