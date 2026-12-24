#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec4 aColor;

layout (location = 3) in mat4 aModel;
layout (location = 7) in mat3 aNormalModel;

out vec4 color;
out vec3 viewFragPos;
out vec3 viewNormal;
out vec4 fragPosLS;

uniform mat4 view;
uniform mat4 projView;
//uniform mat4 lightSpace;


void main()
{
	color = aColor;
	vec4 worldPos =  aModel * vec4(aPos, 1);

	viewFragPos = (view * vec4(worldPos.xyz, 1)).xyz;
	viewNormal = mat3(view) * aNormalModel * aNormal;
	//fragPosLS = lightSpace * worldPos;

	gl_Position = projView * worldPos;
 
}