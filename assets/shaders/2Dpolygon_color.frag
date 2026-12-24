#version 330 core

in vec4 color;
uniform vec4 tint;

out vec4 FragColor;

void main()
{
	FragColor = color * tint;
}
