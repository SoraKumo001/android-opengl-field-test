const vec3 LightDir = normalize(vec3(0.1,-0.5,-0.5));
vec4 MaterialDiffuse  = vec4(0.5, 0.5, 0.5, 1.0);
vec4 MaterialAmbient  = vec4(0.5, 0.5, 0.5, 1.0);

uniform mat4 View;
uniform mat4 Projection;
uniform mat4 ViewProj;
uniform mat4 World;

attribute vec3 POSITION;
attribute vec3 NORMAL;
attribute vec2 POINT;
attribute vec2 TEXCOORD;
attribute vec2 TEXCOORD2;
attribute vec2 TEXCOORD3;
attribute vec2 TEXCOORD4;
attribute vec2 TEXCOORD5;
attribute vec2 TEXCOORD6;
attribute vec2 TEXCOORD7;
attribute vec2 TEXCOORD8;
attribute vec2 TEXCOORD9;

varying vec2 v_texPoint;
varying vec2 v_texCoord[9];

varying vec4 v_color;

void main()
{
    vec3 Normal;
    vec3 Light = -LightDir;
    
	vec4 sPos;
	gl_Position = vec4(POSITION.xyz,1) * World;
	sPos = gl_Position * View;
	sPos *= sPos;
	gl_Position.z -= (sPos.x + sPos.y + sPos.z)/50000.0;
	gl_Position = gl_Position * ViewProj;
	
	Normal = normalize(vec3(NORMAL) * mat3(World));

	v_texPoint = POINT;
	v_texCoord[0] = TEXCOORD;
	v_texCoord[1] = TEXCOORD2;
	v_texCoord[2] = TEXCOORD3;
	v_texCoord[3] = TEXCOORD4;
	v_texCoord[4] = TEXCOORD5;
	v_texCoord[5] = TEXCOORD6;
	v_texCoord[6] = TEXCOORD7;
	v_texCoord[7] = TEXCOORD8;
	v_texCoord[8] = TEXCOORD9;

   
    v_color.xyz = MaterialAmbient.xyz + max(0.3,dot(vec3(NORMAL),Light)) * MaterialDiffuse.xyz;
    v_color.w = MaterialDiffuse.w;
}

