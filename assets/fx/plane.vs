const vec3 LightDir = normalize(vec3(0.1,-0.5,-0.5));
uniform float Light;
uniform mat4 View;
uniform mat4 Projection;
uniform mat4 ViewProj;
uniform mat4 World;

attribute vec4 POSITION;
attribute vec3 NORMAL;
attribute vec4 COLOR;
attribute vec2 TEXCOORD;

varying vec2 v_texCoord;
varying vec4 v_color;

const float PDN = 1000.0;
const float PDF = 5000.0;

void main()
{
	gl_Position = POSITION*World;
	gl_Position = gl_Position*ViewProj;
	v_texCoord = TEXCOORD;

	if(Light != 0.0)
	{
		mat3 nw = mat3(World);
		vec3 Nor = normalize(NORMAL*nw);
		if(gl_Position.z < PDN)
			v_color.w = COLOR.w * (1.0-(PDN-gl_Position.z)/PDN*0.7);
		else if(gl_Position.z > PDF)
			v_color.w = COLOR.w * (1.0-(gl_Position.z-PDF)/PDF*2.0);
		else
			v_color.w = COLOR.w;
	
	
		v_color.xyz = vec3(COLOR) * max(0.25,dot(Nor,-LightDir));
	}
	else
	{
		v_color = COLOR;
	}
}
