#if _MSC_VER >= 1100
#pragma once
#endif // _MSC_VER >= 1100
#ifndef __INC_AFLDIRECT3DFIELD

#include "aflOpenGLUnit.h"

namespace AFL{


struct VERTEXFIELD
{
	NVector3 position;	// オブジェクト座標
	NVector3 normal;	// 法線
	FLOAT x,y;		// テクスチャ座標
	NVector2 uv[9];


};

class FieldData
{
public:
	FieldData();
	bool create(INT width,INT height);
	FLOAT getFieldHeight(INT x,INT y);
	void setFieldHeight(INT x,INT y,FLOAT height);
	INT getFieldIndex(INT x,INT y);
	INT getWidth()const{return m_fieldSize.cx;}
	INT getHeight()const{return m_fieldSize.cy;}
	DWORD getFieldFlag(INT x,INT y);
	void setFieldFlag(INT x,INT y,DWORD flag);

protected:
	SIZE m_fieldSize;
	INT m_outIndex;
	FLOAT m_outHeight;
	std::vector<FLOAT> m_fieldHeight;
	std::vector<INT> m_fieldIndex;
	std::vector<INT> m_fieldFlag;
};

class FieldUnit : public Unit
{
public:
	FieldUnit();
	bool create(INT width,INT height);
	bool createVertex();

	bool openTexture(LPCSTR fileName);
	void getPointVector(NVector2& vect,FLOAT x,FLOAT y);
	FLOAT getPointHeight(FLOAT x,FLOAT y);
	FLOAT getPartsWidth()const{return m_unitSize.x;}
	FLOAT getPartsHeight()const{return m_unitSize.y;}
	INT getDataWidth(){return m_fieldData.getWidth();}
	INT getDataHeight(){return m_fieldData.getHeight();}
	void setFieldHeight(INT x,INT y,FLOAT height)
	{
		m_fieldData.setFieldHeight(x,y,height);
	}

	FLOAT getFieldWidth()
	{
		return (FLOAT)m_fieldData.getWidth() * m_unitSize.x;
	}
	FLOAT getFieldHeight()
	{
		return (FLOAT)m_fieldData.getHeight() * m_unitSize.y;
	}
	DWORD getFieldPointFlag(FLOAT x,FLOAT y)
	{
		INT px = (INT)(x / m_unitSize.x);
		INT py = (INT)(y / m_unitSize.y);
		return m_fieldData.getFieldFlag(px,py);
	}
	void setFieldPointFlag(FLOAT x,FLOAT y,DWORD flag)
	{
		INT px = (INT)(x / m_unitSize.x);
		INT py = (INT)(y / m_unitSize.y);
		m_fieldData.setFieldFlag(px,py,flag);
	}
	void setFieldSide(PFLOAT dx,PFLOAT dy,FLOAT sx,FLOAT sy)
	{
		FLOAT x1,x2,y1,y2;
		FLOAT fx1,fx2,fy1,fy2;
		fx1 = (FLOAT)m_unitSize.x * (INT)(*dx / m_unitSize.x);
		fy1 = (FLOAT)m_unitSize.y * (INT)(*dy / m_unitSize.y);
		fx2 = fx1 + m_unitSize.x;
		fy2 = fy1 + m_unitSize.y;
		if(*dx > sx)
		{
			x1 = sx;
			x2 = *dx;
		}
		else
		{
			x1 = *dx;
			x2= sx;
		}
		if(*dy > sy)
		{
			y1 = sy;
			y2 = *dy;
		}
		else
		{
			y1 = *dy;
			y2= sy;
		}

		if(x2 > fx1 && x1 < fx2)
		{
			if(fy1 > y1 && fy1 < y2)
			{
				*dy = fy1-1;
			}
			else if(fy2 > y1 && fy2 < y2)
			{
				*dy = fy2+1;
			}
		}
		if(y2 > fy1 && y1 < fy2)
		{
			if(fx1 > x1 && fx1 < x2)
			{
				*dx = fx1-1;
			}
			else if(fx2 > x1 && fx2 < x2)
			{
				*dx = fx2+1;
			}
		}
	}
protected:
	bool onDeviceRestore()
	{
		m_init = true;
		return true;
	}
	void _init();


	struct UVData
	{
		FLOAT u1,u2,v1,v2;
	};

	void getUVData(UVData* data,INT x,INT y,FLOAT u,FLOAT v,FLOAT uu,FLOAT vv,INT imageWidthCount);

	VERTEXFIELD* getVertexField(INT x,INT y);
	NVector getNormal(INT x,INT y);
	void setVertexField(INT x,INT y,FLOAT px,FLOAT py,FLOAT u,FLOAT v,FLOAT u2,FLOAT v2,INT imageWidthCount);
	bool onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z);

	bool m_init;
	POINT m_startPoint;
	SIZE m_tipsSize;
	SIZE m_drawSize;
	NVector m_unitSize;
	Mesh* m_mesh;
	FieldData m_fieldData;
	std::vector<VERTEXFIELD> m_vertexField;
};

}

#define __INC_AFLDIRECT3DFIELD
#endif
