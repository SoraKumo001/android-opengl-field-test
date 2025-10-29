#pragma once

#include "aflOpenGLUnit.h"

namespace AFL{

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// RenderFrame
// レンダリング整理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
struct RenderUnit
{
	Unit* unit;
	NMatrix matrix;
	FLOAT x,y,z,w;
	FLOAT limit;
	RECT clipRect;
	DWORD alpha;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// RenderFrame
// レンダリング整理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
struct RenderFrame
{
	RenderUnit* renderUnit;
	NMatrix matrix;
	Frame* frame;
	FLOAT z;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// RenderMesh
// レンダリング整理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
struct RenderMesh
{
	RenderFrame* renderFrame;
	Mesh* mesh;
	Material material;
	INT boneData[256];
	INT boneCount;
	bool shadow;
};


//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// World
// レンダリング総合
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class World
{
public:
	World();
	~World();
//	void setScreen(Screen* screen);
	bool clear(FLOAT r=0.0f,FLOAT g=0.0f,FLOAT b=0.0f,FLOAT a=1.0f);
	bool present();
	bool draw(Unit* unit);

	void setDrawLimit(FLOAT limit);
	FLOAT getDrawLimit()const;
	FLOAT getDrawCenterX()const;
	FLOAT getDrawCenterY()const;
	FLOAT getDrawCenterZ()const;
	Camera3D *getCamera()
	{
		return m_camera;
	}
	void setCamera(Camera3D* camera)
	{
	//	if(m_screen)
	//		m_screen->setCamera((Camera3D*)&m_camera);
		m_camera = camera;
	}
	void setScreenSize(INT width,INT height)
	{
		m_screenWidth = width;
		m_screenHeight = height;
	}

protected:
	bool _render(RenderFrame* pRenderFrame,RenderMesh* pRenderMesh);
	bool _render(RenderFrame* pRenderFrame,RenderMesh** ppRenderMesh,INT iMeshCount);
	void _setRenderUnit(Unit* unit,INT parentIndex,RenderUnit* renderUnit,INT& indexUnit);
	void _setRenderUnit(RenderUnit* renderUnit,RenderFrame* renderFrame,INT& indexFrame,RenderMesh* renderMesh,INT& indexMesh);
	void _setRenderUnit(RenderUnit* renderUnit,Frame* frame,RenderFrame* renderFrame,
		INT& indexFrame,RenderMesh* renderMesh,INT& indexMesh,NMatrix& matrix);

	TextureDepth m_depth;
	FLOAT m_drawLimit;
	NVector m_drawCenter;
	NVector m_pos;
//	Screen* m_screen;
	INT m_screenWidth;
	INT m_screenHeight;
	Camera3D* m_camera;
	Camera3D m_cameraWorld;
	Mesh m_shadow;
	//GLShaderProgram m_shader;

	NMatrix m_constantWorld;
	NMatrix m_constantView;
	NMatrix m_constantProj;
	NMatrix m_constantViewProj;

	NMatrix m_constantView2D;
	NMatrix m_constantProj2D;
	NMatrix m_constantViewProj2D;
	NMatrix m_constantBone;


	/*
	ConstantBuffer m_constantWorld;
	ConstantBuffer m_constantViewProj;
	ConstantBuffer m_constantViewProj2D;
	ConstantBuffer m_constantLight;
	ConstantBuffer m_constantBone;
	ID3D11DepthStencilState* m_stencilStateShadow;
	ID3D11DepthStencilState* m_stencilStateSDraw;
	ID3D11DepthStencilState* m_stencilState2D;
	ID3D11RasterizerState* m_rasterizerStateShadow;
	*/
};

}
