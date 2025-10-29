#ifndef __ANDROID__
	#include <windows.h>
#else
	#include "AndroidApp.h"
	#include <android/log.h>
#endif


#include "aflOpenGLField.h" 
#include "aflOpenGLWorld.h" 

#if defined(_MSC_VER) && defined(_DEBUG)
	//メモリリークテスト
	#include <crtdbg.h>
	#define malloc(a) _malloc_dbg(a,_NORMAL_BLOCK,__FILE__,__LINE__)
	inline void*  operator new(size_t size, LPCSTR strFileName, INT iLine)
		{return _malloc_dbg(size, _NORMAL_BLOCK, strFileName, iLine);}
	inline void operator delete(void *pVoid, LPCSTR strFileName, INT iLine)
		{_free_dbg(pVoid, _NORMAL_BLOCK);}
	#define NEW new(__FILE__, __LINE__)
	#define CHECK_MEMORY_LEAK _CrtSetDbgFlag(_CRTDBG_LEAK_CHECK_DF|_CRTDBG_ALLOC_MEM_DF);
#else
	#define NEW new
	#define CHECK_MEMORY_LEAK
#endif 

namespace AFL{


FieldData::FieldData()
{
	m_outHeight = 0.0f;
	m_outIndex = 3;
	m_fieldSize.cx = 0;
	m_fieldSize.cy = 0;
}
bool FieldData::create(INT width,INT height)
{
	m_fieldSize.cx = width;
	m_fieldSize.cy = height;
	m_fieldHeight.resize(width*height);
	m_fieldIndex.resize(width*height);
	m_fieldFlag.resize(width*height);

	INT i,j;
	for(j=0;j<height;j++)
	{
		for(i=0;i<width;i++)
		{
			FLOAT height = getFieldHeight(i-1,j-1) + getFieldHeight(i,j-1) + getFieldHeight(i-1,j);
			height /= 3;
			m_fieldHeight[j*width+i] = height + (FLOAT)((INT)rand()%40) - 20.0f;
			m_fieldIndex[j*width+i] = (rand()%2)*2;
			//m_fieldHeight[j*width+i] = (FLOAT)((INT)rand()%200);
			//m_fieldHeight[j*width+i] = 0;
		}
	}
	return true;
}
FLOAT FieldData::getFieldHeight(INT x,INT y)
{
	if(x<1 || y<1 || y>=m_fieldSize.cy || x>=m_fieldSize.cx)
		return m_outHeight;
	return m_fieldHeight[y*m_fieldSize.cx+x];
}
void FieldData::setFieldHeight(INT x,INT y,FLOAT height)
{
	if(x>=0 && y>=0 && y<m_fieldSize.cy && x<m_fieldSize.cx)
	{
		m_fieldHeight[y*m_fieldSize.cx+x] = height;
	}
}


INT FieldData::getFieldIndex(INT x,INT y)
{
	if(x<0 || y<0 || y>=m_fieldSize.cy || x>=m_fieldSize.cx)
		return m_outIndex;
	return m_fieldIndex[y*m_fieldSize.cx+x];
}
DWORD FieldData::getFieldFlag(INT x,INT y)
{
	if(x<0 || y<0 || y>=m_fieldSize.cy || x>=m_fieldSize.cx)
		return 0;
	return m_fieldFlag[y*m_fieldSize.cx+x];
}
void FieldData::setFieldFlag(INT x,INT y,DWORD flag)
{
	if(x<0 || y<0 || y>=m_fieldSize.cy || x>=m_fieldSize.cx)
		return;
	m_fieldFlag[y*m_fieldSize.cx+x] = flag;
}



void FieldUnit::_init()
{
	static bool init = false;
	if(init)
		return;

	//頂点データの設定
	static const GLLayout layout[] = 
	{
		"POSITION",3,GL_FLOAT,
		"NORMAL",3,GL_FLOAT,
		"POINT",2,GL_FLOAT,
		"TEXCOORD",2,GL_FLOAT,
		"TEXCOORD2",2,GL_FLOAT,
		"TEXCOORD3",2,GL_FLOAT,
		"TEXCOORD4",2,GL_FLOAT,
		"TEXCOORD5",2,GL_FLOAT,
		"TEXCOORD6",2,GL_FLOAT,
		"TEXCOORD7",2,GL_FLOAT,
		"TEXCOORD8",2,GL_FLOAT,
		"TEXCOORD9",2,GL_FLOAT
	};
	Vertex::addLayout("FIELD",layout,sizeof(layout)/sizeof(GLLayout));

	//シェーダの読み出し
	if(!GLDevice::isShader("FIELD"))
	{
		GLDevice::addShader("FIELD",GL_VERTEX_SHADER,"fx/field.vs");
		GLDevice::addShader("FIELDF",GL_FRAGMENT_SHADER,"fx/field.ps");
	}
}

FieldUnit::FieldUnit()
{
	_init();

	m_frame = SP<Frame>(NEW Frame());
	Mesh mesh;
	m_frame->add(&mesh);
	m_mesh = m_frame->getMesh();

	m_startPoint.x = -100;
	m_startPoint.y = -100;
	m_tipsSize.cx = 32;
	m_tipsSize.cy = 32;
	m_drawSize.cx = 60;
	m_drawSize.cy = 60;
	m_unitSize.x = 256.0f;
	m_unitSize.y = 256.0f;
}
bool FieldUnit::openTexture(LPCSTR fileName)
{
	Texture* texture = NEW Texture();
	texture->openImage(fileName);
	m_mesh->setTexture(texture);
	m_mesh->createLayout("FIELD","FIELD");
	m_mesh->setFShader("FIELDF");

	return true;
}
VERTEXFIELD* FieldUnit::getVertexField(INT x,INT y)
{
	INT width = m_fieldData.getWidth()+2;
	INT height = m_fieldData.getHeight()+2;
	x++;
	y++;
	if(x >= 0 && y >= 0 && x < width && y < height)
	{
		return &m_vertexField[(width*y+x)*6];
	}
	return &m_vertexField[(width*height)*6];

}
struct UVData
{
	FLOAT u1,u2,v1,v2;
};

void FieldUnit::getUVData(UVData* data,INT x,INT y,FLOAT u,FLOAT v,FLOAT uu,FLOAT vv,INT imageWidthCount)
{
	//UV基本設定
	INT	tipsIndex = m_fieldData.getFieldIndex(x,y);
	INT tipsIndexX = tipsIndex % imageWidthCount;
	INT tipsIndexY = tipsIndex / imageWidthCount;
	const FLOAT texMargin = 0.002f;
	data->u1 = tipsIndexX * u + texMargin;
	data->u2 = (tipsIndexX+1) * uu - texMargin;
	data->v1 = tipsIndexY * v + texMargin;
	data->v2 = (tipsIndexY+1) * vv - texMargin;
}

void FieldUnit::setVertexField(INT x,INT y,FLOAT px,FLOAT py,FLOAT u,FLOAT v,FLOAT uu,FLOAT vv,INT imageWidthCount)
{
	INT i;

	VERTEXFIELD* vertexField = getVertexField(x,y);
	if(!vertexField || !imageWidthCount)
		return;
	FLOAT unitWidth = m_unitSize.x;
	FLOAT unitHeight = m_unitSize.y;

	UVData uvData[9];
	getUVData(uvData+0,x,y,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+1,x+1,y,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+2,x,y+1,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+3,x-1,y,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+4,x,y-1,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+5,x-1,y-1,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+6,x+1,y-1,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+7,x-1,y+1,u,v,uu,vv,imageWidthCount);
	getUVData(uvData+8,x+1,y+1,u,v,uu,vv,imageWidthCount);

	FLOAT h11 = m_fieldData.getFieldHeight(x-1,y-1);
	FLOAT h12 = m_fieldData.getFieldHeight(x+0,y-1);
	FLOAT h13 = m_fieldData.getFieldHeight(x+1,y-1);
	FLOAT h21 = m_fieldData.getFieldHeight(x-1,y+0);
	FLOAT h22 = m_fieldData.getFieldHeight(x+0,y+0);
	FLOAT h23 = m_fieldData.getFieldHeight(x+1,y+0);
	FLOAT h31 = m_fieldData.getFieldHeight(x-1,y+1);
	FLOAT h32 = m_fieldData.getFieldHeight(x+0,y+1);
	FLOAT h33 = m_fieldData.getFieldHeight(x+1,y+1);

	NVector n1 = {0,0,0,0};
	NVector n2 = {128.0f,128.0f,0,0};
	NVector n3 = {0,256.0f,0,0};

	vertexField[0].position.x = px;
	vertexField[0].position.y = py;
	vertexField[0].position.z =  m_fieldData.getFieldHeight(x+0,y+0);
	vertexField[0].x = 0.0f;
	vertexField[0].y = 0.0f;

	for(i=0;i<9;i++)
	{
		vertexField[0].uv[i].x = uvData[i].u1;
		vertexField[0].uv[i].y = uvData[i].v1;
	}
	
	n1.z = h11;
	n2.z = vertexField[0].position.z;
	n3.z = h21;
	vertexField[0].normal = (n2-n1).cross(n3-n1).normal3();


	vertexField[1].position.x = px+unitWidth;
	vertexField[1].position.y = py;
	vertexField[1].position.z = m_fieldData.getFieldHeight(x+1,y+0);
	vertexField[1].x = 1.0f;
	vertexField[1].y = 0.0f;
	for(i=0;i<9;i++)
	{
		vertexField[1].uv[i].x = uvData[i].u2;
		vertexField[1].uv[i].y = uvData[i].v1;
	}

	n1.z = h12;
	n2.z = vertexField[1].position.z;
	n3.z = h22;
	vertexField[1].normal = (n2-n1).cross(n3-n1).normal3();	

	vertexField[2].position.x = px;
	vertexField[2].position.y = py+unitHeight;
	vertexField[2].position.z = m_fieldData.getFieldHeight(x+0,y+1);
	vertexField[2].x = 0.0f;
	vertexField[2].y = 1.0f;
	for(i=0;i<9;i++)
	{
		vertexField[2].uv[i].x = uvData[i].u1;
		vertexField[2].uv[i].y = uvData[i].v2;
	}

	n1.z = h21;
	n2.z = vertexField[2].position.z;
	n3.z = h31;
	vertexField[2].normal = (n2-n1).cross(n3-n1).normal3();	


	vertexField[3].position.x = px+unitWidth;
	vertexField[3].position.y = py+unitHeight;
	vertexField[3].position.z = m_fieldData.getFieldHeight(x+1,y+1);
	vertexField[3].x = 1.0f;
	vertexField[3].y = 1.0f;
	for(i=0;i<9;i++)
	{
		vertexField[3].uv[i].x = uvData[i].u2;
		vertexField[3].uv[i].y = uvData[i].v2;
	}

	n1.z = h22;
	n2.z = vertexField[3].position.z;
	n3.z = h32;
	vertexField[3].normal = (n2-n1).cross(n3-n1).normal3();	

	vertexField[4] = vertexField[2];
	vertexField[5] = vertexField[1];
}
bool FieldUnit::create(INT width,INT height)
{
	INT indexCount = m_drawSize.cx * m_drawSize.cy;
	m_fieldData.create(width,height);
	return true;
}
bool FieldUnit::createVertex()
{
	Mesh* mesh = m_mesh;
	INT width = m_fieldData.getWidth();
	INT height = m_fieldData.getHeight();
	INT i,j;
	//頂点の作成
	m_vertexField.resize(((width+2)*(height+2)+1)*6);
	FLOAT unitWidth = m_unitSize.x;
	FLOAT unitHeight = m_unitSize.y;
	INT tipsWidth = m_tipsSize.cx;
	INT tipsHeight = m_tipsSize.cy;
	Material* material = m_mesh->getMaterial();
	INT imageWidth = mesh->getTexture()->getImageWidth();
	INT imageHeight = mesh->getTexture()->getImageHeight();
	INT imageWidthCount = (INT)(imageWidth / tipsWidth);
	FLOAT u = (FLOAT)(tipsWidth) / imageWidth;
	FLOAT v = (FLOAT)(tipsHeight) / imageHeight;
	FLOAT u2 = (FLOAT)(tipsWidth) / imageWidth;
	FLOAT v2 = (FLOAT)(tipsHeight) / imageHeight;



	for(j=-1;j<=height;j++)
	{
		FLOAT py = unitHeight*j;
		for(i=-1;i<=width;i++)
		{
			FLOAT px = unitWidth*i;
			setVertexField(i,j,px,py,u,v,u2,v2,imageWidthCount);
		}
	}
	setVertexField(-5,-5,0,0,u,v,u2,v2,imageWidthCount);

	m_init = true;
	return true;
}


bool FieldUnit::onRender(LPVOID data,FLOAT& x,FLOAT& y,FLOAT& z)
{
	INT i,j,k;

	World* world = (World*)data;

	FLOAT drawPointX = 0.0f;
	FLOAT drawPointY = 0.0f;
	INT drawWidth = m_drawSize.cx;
	INT drawHeight = m_drawSize.cy;
	FLOAT unitWidth = m_unitSize.x;
	FLOAT unitHeight = m_unitSize.y;

	Camera3D* camera = (Camera3D*)world->getCamera();
	if(camera)
	{
		NVector vect = {0.0f,1.0f,0.0f,0.0f};
		vect = vect.transformNormal(camera->getView());
		vect = vect.normal();

		float pointX = camera->getX();
		float pointY = camera->getY();
		drawPointX = pointX + vect.x * unitWidth * drawWidth*0.4f;
		drawPointY = pointY + vect.y * unitHeight * drawHeight*0.4f;
	}

	INT startX = (INT)(drawPointX/unitWidth) - drawWidth/2;
	INT startY = (INT)(drawPointY/unitHeight) - drawHeight/2;

	if(!m_init && m_startPoint.x == startX && m_startPoint.y == startY)
	{
		return true;
	}
	m_init = false;
	m_startPoint.x = startX;
	m_startPoint.y = startY;

	INT width = m_fieldData.getWidth();
	INT height = m_fieldData.getHeight();

	VERTEXFIELD vertexWork[6];
	//VERTEXFIELD* vertexField = (VERTEXFIELD*)m_mesh->lockVertex();

	char* dest = new char[m_drawSize.cx * m_drawSize.cy * 6 * sizeof(VERTEXFIELD)];
	VERTEXFIELD* vertexField = (VERTEXFIELD*)dest;

	for(j=0;j<drawHeight;j++)
	{
		INT py = startY+j;
		for(i=0;i<drawWidth;i++)
		{
			INT px = startX+i;
			VERTEXFIELD* vertexSrc = getVertexField(px,py);
			//memcpy(vertexWork,vertexSrc,sizeof(VERTEXFIELD)*6);
			if(px < -1 || py < -1 || px >= width+1 || py >= height+1)
			{
				for(k=0;k<6;k++)
				{
					vertexWork[k] = vertexSrc[k];
					vertexWork[k].position.x += px * unitWidth;
					vertexWork[k].position.y += py * unitHeight;
					memcpy(vertexField,vertexWork,sizeof(VERTEXFIELD)*6);
				}
			}
			else
			{
				for(k=0;k<6;k++)
				{
					memcpy(vertexField,vertexSrc,sizeof(VERTEXFIELD)*6);
				}
			}
			vertexField += 6;
		}
	}
	m_mesh->createVertex(dest,m_drawSize.cx * m_drawSize.cy * 6 * sizeof(VERTEXFIELD));
	delete[] dest;
	return true;
}
void FieldUnit::getPointVector(NVector2& vect,FLOAT x,FLOAT y)
{

	FLOAT unitWidth = m_unitSize.x;
	FLOAT unitHeight = m_unitSize.y;
	INT iX = (INT)(x / unitWidth);
	INT iY = (INT)(y / unitHeight);
	FLOAT fx = (x - iX * unitWidth) / unitWidth;
	FLOAT fy = (y - iY * unitHeight) / unitHeight;
	if(x < 0)
		--iX;
	if(y < 0)
		--iY;

	FLOAT baseHeight,xHeight,yHeight;
	if(fx <= (1.0-fy))
	{
		baseHeight = m_fieldData.getFieldHeight(iX,iY);
		xHeight = m_fieldData.getFieldHeight(iX+1,iY) - baseHeight;
		yHeight = m_fieldData.getFieldHeight(iX,iY+1) - baseHeight;
	}
	else
	{
		baseHeight =  m_fieldData.getFieldHeight(iX+1,iY+1);
		xHeight = baseHeight - m_fieldData.getFieldHeight(iX,iY+1);
		yHeight = baseHeight - m_fieldData.getFieldHeight(iX+1,iY);
	}
	vect.x = xHeight / unitWidth;
	vect.y = yHeight / unitHeight;
}

FLOAT FieldUnit::getPointHeight(FLOAT x,FLOAT y)
{
	FLOAT unitWidth = m_unitSize.x;
	FLOAT unitHeight = m_unitSize.y;
	INT iX = (INT)(x / unitWidth);
	INT iY = (INT)(y / unitHeight);
	FLOAT fx = (x - iX * unitWidth) / unitWidth;
	FLOAT fy = (y - iY * unitHeight) / unitHeight;
	if(x < 0)
		--iX;
	if(y < 0)
		--iY;

	FLOAT height;
	if(fx <= (1.0-fy))
	{
		FLOAT baseHeight,xHeight,yHeight;
		baseHeight = m_fieldData.getFieldHeight(iX,iY);
		xHeight = m_fieldData.getFieldHeight(iX+1,iY) - baseHeight;
		yHeight = m_fieldData.getFieldHeight(iX,iY+1) - baseHeight;
		height = baseHeight + xHeight * fx + yHeight * fy;
	}
	else
	{
		FLOAT baseHeight,xHeight,yHeight;
		baseHeight =  m_fieldData.getFieldHeight(iX+1,iY+1);
		xHeight = m_fieldData.getFieldHeight(iX,iY+1) - baseHeight;
		yHeight = m_fieldData.getFieldHeight(iX+1,iY) - baseHeight;
		height = baseHeight + xHeight * (1.0f - fx) + yHeight * (1.0f - fy);
	}
	return height;
}

}
