#ifndef __ANDROID__
	#include <windows.h>
#else
	#include <android/log.h>
#endif
#include "aflOpenGLWorld.h"
//----------------------------------------------------
//メモリリークテスト用
#if !defined(CHECK_MEMORY_LEAK)
	#if _MSC_VER && !defined(_WIN32_WCE) && _DEBUG
		#include <crtdbg.h>
		inline static void*  operator new(const size_t size, LPCSTR strFileName, INT iLine)
			{return _malloc_dbg(size,_NORMAL_BLOCK,  strFileName, iLine);}
		inline static void operator delete(void* adr, LPCSTR strFileName, INT iLine)
			{_free_dbg(adr,_NORMAL_BLOCK);}
		#define NEW new(__FILE__, __LINE__)
		#define CHECK_MEMORY_LEAK _CrtSetDbgFlag(_CRTDBG_LEAK_CHECK_DF|_CRTDBG_ALLOC_MEM_DF);
	#else
		#define NEW new
		#define CHECK_MEMORY_LEAK
	#endif
#endif
//----------------------------------------------------
namespace AFL{


World::World()
{
//	m_screen = NULL;
	m_camera = &m_cameraWorld;


	m_drawCenter.x = 0;
	m_drawCenter.y = 0;
	m_drawCenter.z = 0;
	m_drawLimit = 0.0f;

	//塗り潰し用の頂点設定
	const static GLLayout layout[] =
	{
		"POSITION", 3, GL_FLOAT,
		"TEXCOORD",2,GL_FLOAT
	};

	if(!Vertex::getLayout("FLAT"))
	{
		Vertex::addLayout("FLAT",layout,2);
	}

	GLDevice::addShader("FLAT",GL_VERTEX_SHADER, "fx/flat.vs");
	GLDevice::addShader("PFLAT",GL_FRAGMENT_SHADER, "fx/flat.ps");

	m_shadow.createLayout("FLAT","FLAT");
	m_shadow.setFShader("PFLAT");

	const static FLOAT vertex[] = 
	{
		-1.0f,-1.0f, 0.0f, 0,0,
		-1.0f, 1.0f ,0.0f, 0,1,
		1.0f, 1.0f,0.0f,   1,1,
		-1.0f,-1.0f, 0.0f, 0,0,
		1.0f, 1.0f,0.0f,   1,1,
		1.0f,-1.0f ,0.0f,  1,0
	};

	m_shadow.createMesh(vertex,sizeof(vertex));
	
}

World::~World()
{
}
/*
void World::setScreen(Screen* screen)
{
	m_screen = screen;
	m_screen->setCamera((Camera3D*)&m_camera);
}
*/
bool World::clear(FLOAT r,FLOAT g,FLOAT b,FLOAT a)
{
/*	if(!m_screen)
		return false;
	return m_screen->clear(r,g,b,a);
*/
	return true;
}
bool World::present()
{
/*
	if(!m_screen)
		return false;
	return m_screen->present();
*/
	return true;
}
}
void World::setDrawLimit(FLOAT limit)
{
	m_drawLimit = limit;
}
FLOAT World::getDrawLimit() const
{
	return m_drawLimit;
}
FLOAT World::getDrawCenterX() const
{
	return m_drawCenter.x;
}
FLOAT World::getDrawCenterY() const
{
	return m_drawCenter.y;
}
FLOAT World::getDrawCenterZ() const
{
	return m_drawCenter.z;
}

bool World::draw(Unit* unit)
{
	Camera3D* camera = (Camera3D*)getCamera();
	if(camera)
	{
		NVector vect = {0.0f,1.0f,0.0f,0.0f};
		vect = vect.transformNormal(camera->getView()).normal();

		float pointX = camera->getX();
		float pointY = camera->getY();
		float drawPointX = pointX - vect.x * m_drawLimit*0.1f;
		float drawPointY = pointY - vect.y * m_drawLimit*0.1f;
		m_drawCenter.x = drawPointX;
		m_drawCenter.y = drawPointY;
		m_drawCenter.z = camera->getZ();
	}


	//ユニットデータの展開
	INT unitCount = unit->getAllUnitCount();
	INT iIndexUnit = 0;
	RenderUnit* renderUnit = new RenderUnit[unitCount];
	_setRenderUnit(unit,-1,renderUnit,iIndexUnit);

	INT iFrameCount = unit->getAllFrameCount();
	INT iMeshCount = unit->getAllMeshCount();
	INT iIndexFrame = 0;
	INT iIndexMesh = 0;
	RenderFrame* renderFrame = new RenderFrame[iFrameCount];
	RenderMesh* renderMesh = new RenderMesh[iMeshCount];

	//ユニットからフレームとメッシュ情報を取り出す
	INT i;
	for(i=0;i<iIndexUnit;i++)
		_setRenderUnit(renderUnit+i,renderFrame,iIndexFrame,renderMesh,iIndexMesh);

	//ソート
	INT j;
	RenderMesh** ppMesh = NEW RenderMesh*[iMeshCount];
	for(i=0;i<iIndexMesh;i++)
	{
		ppMesh[i] = renderMesh + i;
	}
	for(j=0;j<iIndexMesh-1;j++)
	{
		for(i=j+1;i<iIndexMesh;i++)
		{
			bool bFlag = false;
			RenderMesh* pUnit1 = ppMesh[i];
			RenderMesh* pUnit2 = ppMesh[j];
			RenderUnit* renderUnit1 = pUnit1->renderFrame->renderUnit;
			RenderUnit* renderUnit2 = pUnit2->renderFrame->renderUnit;

			if(renderUnit1->unit->isView2D() < renderUnit2->unit->isView2D())
				bFlag = true;
			else if(renderUnit1->unit->isView2D() == renderUnit2->unit->isView2D())
			{
				if(renderUnit1->unit->isFront() < renderUnit2->unit->isFront())
					bFlag = true;
				else if(renderUnit1->unit->isFront() == renderUnit2->unit->isFront())
				{
					if(renderUnit1->w < renderUnit2->w)
						bFlag = true;
					else if(renderUnit1->w == renderUnit2->w)
					{
						if(pUnit1->shadow < pUnit2->shadow)
							bFlag = true;
						else if(pUnit1->shadow == pUnit2->shadow &&
								pUnit1->renderFrame->z > pUnit2->renderFrame->z)
							bFlag = true;
					}
				}
			}
			if(bFlag)
			{
				ppMesh[j] = pUnit1;
				ppMesh[i] = pUnit2;
			}
		}
	}

	//メッシュの描画
	_render(renderFrame,ppMesh,iIndexMesh);

	for(i=0;i<iIndexUnit;i++)
		renderUnit[i].unit->onRenderEnd();

	delete[] ppMesh;

	delete[] renderMesh;
	delete[] renderFrame;
	delete[] renderUnit;
	return true;
}
bool World::_render(RenderFrame* pRenderFrame,RenderMesh* pRenderMesh)
{
	Mesh* mesh = pRenderMesh->mesh;
	if(!mesh)
		return false;

	//シェーダの選択

	mesh->useProgram();
	RenderFrame* renderFrame = pRenderMesh->renderFrame;
	Frame* frame = renderFrame->frame;


	//ビューの設定
	if(renderFrame->renderUnit->unit->isView2D())
	{
		mesh->getProgram()->uniformMatrix("Projection",&m_constantProj);
		mesh->getProgram()->uniformMatrix("View",&m_constantView2D);
		mesh->getProgram()->uniformMatrix("ViewProj",&m_constantViewProj2D);
	}
	else
	{
		mesh->getProgram()->uniformMatrix("Projection",&m_constantProj);
		mesh->getProgram()->uniformMatrix("View",&m_constantView);
		mesh->getProgram()->uniformMatrix("ViewProj",&m_constantViewProj);
	}
	
	//ライトの設定
	float light = (float)renderFrame->renderUnit->unit->isLight();
	mesh->getProgram()->uniformFloat("Light",&light);


	//ワールド行列の設定
	NMatrix matrix = renderFrame->matrix;
	matrix.setTranspose();
	mesh->getProgram()->uniformMatrix("World",&matrix);


	//ボーンの設定
	if(pRenderMesh->boneCount > 0)
	{
		INT i;
		NMatrix matrix[24];
		BONEMATRIX* boneMatrixs = &(*mesh->getBoneMatrix())[0];
		for(i=0;i<pRenderMesh->boneCount;i++)
		{
			matrix[i] = boneMatrixs[i].matrix * pRenderFrame[pRenderMesh->boneData[i]].matrix;
			matrix[i].setTranspose();
		}
		mesh->getProgram()->uniformMatrix("WorldMatrixArray",matrix,pRenderMesh->boneCount);
	}

	mesh->bindLayout();


	if(mesh->getBlendMode() == 0)
	{
		glDepthMask(GL_TRUE);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}
	else
	{
		glDepthMask(GL_FALSE);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	}
	if(!pRenderMesh->shadow)
	{

		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT);
		//通常メッシュの描画
		if(renderFrame->renderUnit->unit->isZBuffer())
			glEnable(GL_DEPTH_TEST);
		else
			glDisable(GL_DEPTH_TEST);

		if(mesh->getTexture())
			glBindTexture( GL_TEXTURE_2D, *mesh->getTexture());
		else
			glBindTexture( GL_TEXTURE_2D, 0);


		if(mesh->getIndex())
		{
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *mesh->getIndex());
			glDrawElements(GL_TRIANGLES,mesh->getIndex()->getSize()/2, GL_UNSIGNED_SHORT, 0);
		}
		else
		{
			glDrawArrays(GL_TRIANGLES,0,mesh->getVertex()->getSize()/mesh->getStrideSize());
		}
	}
	else
	{
		glBindTexture( GL_TEXTURE_2D, 0);
		glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
		glDepthMask(GL_FALSE);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_STENCIL_TEST);


		//両面同時
		glDisable(GL_CULL_FACE);
		glStencilFuncSeparate(GL_FRONT_AND_BACK, GL_ALWAYS, 0, ~0); //両面の設定
		glStencilOpSeparate(GL_BACK, GL_KEEP, GL_INCR_WRAP, GL_KEEP); //裏面の設定
		glStencilOpSeparate(GL_FRONT, GL_KEEP, GL_DECR_WRAP, GL_KEEP); //表面の設定

		//シャドーボリュームの描画
		if(mesh->getIndex())
		{
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *mesh->getIndex());
			glDrawElements(GL_TRIANGLES,mesh->getIndex()->getSize()/2, GL_UNSIGNED_SHORT, 0);
		}
		else
		{
			glDrawArrays(GL_TRIANGLES,0,mesh->getVertex()->getSize()/mesh->getStrideSize());
		}

		glEnable(GL_CULL_FACE);
		glDepthMask(GL_TRUE);
		glDisable(GL_STENCIL_TEST);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);


	}
	return true;
}

bool World::_render(RenderFrame* pRenderFrame,RenderMesh** ppRenderMesh,INT iMeshCount)
{
	//カメラ位置設定
	m_camera->setAngle(m_screenWidth,m_screenHeight);

	//ビューと射影行列の設定
	m_constantView = m_camera->getView();
	m_constantProj = m_camera->getProjection();
	m_constantViewProj = m_camera->getView()*m_camera->getProjection();
	m_constantView.setTranspose();
	m_constantProj.setTranspose();
	m_constantViewProj.setTranspose();


	m_constantView2D = m_camera->getBaseView();
	m_constantViewProj2D = m_camera->getBaseView()*m_camera->getProjection();
	m_constantView2D.setTranspose();
	m_constantViewProj2D.setTranspose();


	INT i;
	if(ppRenderMesh)
	{
		for(i=0;i<iMeshCount;i++)
		{
			Unit* unit = ppRenderMesh[i]->renderFrame->renderUnit->unit;
			if(unit->isView2D() || unit->isFront())
				break;
			_render(pRenderFrame,ppRenderMesh[i]);
		}
	}

	//m_depth.getDepth(m_screenWidth,m_screenHeight);

	//影の描画
	m_shadow.useProgram();
	m_shadow.bindLayout();

	glEnable(GL_BLEND);
	glCullFace(GL_FRONT);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glDepthMask(GL_FALSE);
	glDisable(GL_DEPTH_TEST);
	
	glEnable(GL_STENCIL_TEST);
	glStencilOp( GL_KEEP, GL_KEEP, GL_KEEP );
	glStencilFunc(GL_LEQUAL, 1, ~0);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *m_shadow.getIndex());
	glDrawElements(GL_TRIANGLES,m_shadow.getIndex()->getSize()/2, GL_UNSIGNED_SHORT, 0);

	glEnable(GL_DEPTH_TEST);
	glDisable(GL_STENCIL_TEST);


	for(;i<iMeshCount;i++)
	{
		_render(pRenderFrame,ppRenderMesh[i]);
	}
	return true;
}

void World::_setRenderUnit(Unit* unit,INT parentIndex,RenderUnit* renderUnit,INT& indexUnit) 
{
	FLOAT fX = unit->getPosX();
	FLOAT fY = unit->getPosY();
	FLOAT fZ = unit->getPosZ();
	FLOAT fW = unit->getPosW();
	FLOAT px = 0;
	FLOAT py = 0;
	FLOAT pz = 0;
	DWORD alpha = 100;
	if(parentIndex >= 0)
	{
		alpha = renderUnit[parentIndex].alpha;
		px = renderUnit[parentIndex].matrix._41;
		py = renderUnit[parentIndex].matrix._42;
		pz = renderUnit[parentIndex].matrix._43;

		fX += px;
		fY += py;
		fZ += pz;
		if(unit->isChainW())
			fW += renderUnit[parentIndex].w;
	}
	
	//可視属性なら以降描画リストに
	if(unit->isVisible())
	{
		if(!unit->onRender(this,fX,fY,fZ))
			return;

		NMatrix matrix;
		if(unit->isFront())
			matrix = unit->getMatrix(fX-px,fY-py,fZ-pz,m_camera->getRotationX(),m_camera->getRotationY(),m_camera->getRotationZ());
		else
			matrix = unit->getMatrix(fX-px,fY-py,fZ-pz);
		if(parentIndex >= 0)
		{
			//親ユニット分移動
			matrix *= renderUnit[parentIndex].matrix;
		}

		renderUnit[indexUnit].alpha = unit->getAlpha() * alpha / 100;
		renderUnit[indexUnit].x = fX;
		renderUnit[indexUnit].y = fY;
		renderUnit[indexUnit].z = fZ;
		renderUnit[indexUnit].w = fW;

		//クリッピング領域の設定
		RECT& rectSrc = *unit->getViewClip();
		RECT& rectDest = renderUnit[indexUnit].clipRect;
		rectDest.top = rectSrc.top;
		rectDest.bottom = rectSrc.bottom;
		rectDest.left = rectSrc.left;
		rectDest.right = rectSrc.right;

		if(parentIndex >= 0 && renderUnit[parentIndex].unit->isViewClip())
		{
			//クリッピング領域の設定
			if(unit->isChainClip())
			{
				RECT rectParent = renderUnit[parentIndex].clipRect;
				rectParent.top -= (INT)unit->getPosY();
				rectParent.bottom -= (INT)unit->getPosY();
				rectParent.left -= (INT)unit->getPosX();
				rectParent.right -= (INT)unit->getPosX();
				if(rectParent.top > rectDest.top)
					rectDest.top = rectParent.top;
				if(rectParent.left > rectDest.left)
					rectDest.left = rectParent.left;
				if(rectParent.bottom < rectDest.bottom)
					rectDest.bottom = rectParent.bottom;
				if(rectParent.right < rectDest.right)
					rectDest.right = rectParent.right;

				if(rectDest.left >= rectDest.right || rectDest.top >= rectDest.bottom)
				{
					rectDest.left = 0;
					rectDest.right = 0;
					rectDest.top = 0;
					rectDest.bottom = 0;
				}
			}
		}
		renderUnit[indexUnit].unit = unit;
		renderUnit[indexUnit].matrix = matrix;

		INT myIndex = indexUnit;
		indexUnit++;

		//子クラスのメッシュリストの設定
		std::list<Unit*>::iterator itUnit;
		for(itUnit=unit->getChilds()->begin();itUnit!=unit->getChilds()->end();++itUnit)
		{
			_setRenderUnit(*itUnit,myIndex,renderUnit,indexUnit);
		}
	}
}
void World::_setRenderUnit(RenderUnit* renderUnit,RenderFrame* renderFrame,INT& indexFrame,RenderMesh* renderMesh,INT& indexMesh)
{
	//自クラスのメッシュリストの設定
	Unit* unit = renderUnit->unit;
	Frame* frame = unit->getFrame();
	float x = renderUnit->x;
	float y = renderUnit->y;
	float z = renderUnit->z;
	if(frame)
	{
		renderUnit->limit = 0;
		if(unit->isLimit() && !unit->isView2D())
		{
			Camera* camera = m_camera;
			NVector vect = {x,y,z,0};
			vect = vect.project(0.0f,0.0f,(FLOAT)m_screenWidth,(FLOAT)m_screenHeight,0.0f,1.0f,
				camera->getProjection(),camera->getView(),NMatrix().setIdentity());

			NVector vectLimit;
			vectLimit = 2.0f;
			if(vect.inBounds(vectLimit))
				return;

			if(getDrawLimit())
			{
				FLOAT fLimit;
				FLOAT fRX = getDrawCenterX() - x;
				FLOAT fRY = getDrawCenterY() - y;
				FLOAT fRZ = getDrawCenterZ() - z;
				fLimit = getDrawLimit();
				fLimit = fLimit * fLimit;
				fLimit -= fRX*fRX + fRY*fRY + fRZ*fRZ;
				if(fLimit < 0)
					return;
				renderUnit->limit = fLimit;
			}
		}


		//メッシュリストを再起的に取得
		INT iStartFrame = indexFrame;
		INT iStartMesh = indexMesh;


		_setRenderUnit(renderUnit,frame,renderFrame,indexFrame,renderMesh,indexMesh,renderUnit->matrix);

		//ボーンフレーム番号を設定
		INT i,j,k;
		for(j=iStartMesh;j<indexMesh;j++)
		{
			Mesh* mesh = renderMesh[j].mesh;
			std::vector<BONEMATRIX>* boneMatrixs = mesh->getBoneMatrix();
			for(k=0;k<(int)boneMatrixs->size();++k)
			{
				for(i=iStartFrame;i<indexFrame;i++)
				{
					if((*boneMatrixs)[k].name == renderFrame[i].frame->getFrameName())
					{
						renderMesh[j].boneData[k] = i;
					}
				}
			}
			renderMesh[j].boneCount = k;
		}
	}

}
void World::_setRenderUnit(RenderUnit* renderUnit,Frame* frame,RenderFrame* renderFrame,INT& indexFrame,
		RenderMesh* renderMesh,INT& indexMesh,NMatrix& matrix)
{
	NMatrix matrixWork,matAnimation;

	Unit* unit = renderUnit->unit;
	if(unit->getAnimationMatrix(frame->getFrameName(),matAnimation))
		matrixWork = matAnimation * matrix;
	else
		matrixWork = frame->getMatrix() * matrix;

	std::list<Frame>::iterator itFrame;
	for(itFrame=frame->getFrameChilds().begin();itFrame!=frame->getFrameChilds().end();++itFrame)
	{
		_setRenderUnit(renderUnit,&*itFrame,renderFrame,indexFrame,renderMesh,indexMesh,matrixWork);
	}

	FLOAT fSortZ=0;
	if(unit->isZSort())
	{
		NMatrix matrixSort = matrixWork * m_camera->getView();
		fSortZ = matrixSort._43;
	}

	RenderFrame* rFrame = &renderFrame[indexFrame];
	++indexFrame;
	rFrame->matrix = matrixWork;
	rFrame->z = fSortZ;
	rFrame->renderUnit = renderUnit;
	rFrame->frame = frame;

	std::list<Mesh>::iterator itMesh;
	RenderMesh* pUnit;
	if(!renderUnit->unit->isLimit() || renderUnit->limit - unit->getLimitMargin()*unit->getLimitMargin() > 0)
	{
		for(itMesh=frame->getMeshes().begin();itMesh!=frame->getMeshes().end();++itMesh)
		{
			pUnit = &renderMesh[indexMesh++];
			pUnit->renderFrame = rFrame;
			pUnit->mesh = &*itMesh;
			pUnit->shadow = itMesh->isShadow();
		}
	}
/*	if(renderUnit->limit - unit->getLimitMargin()*unit->getLimitMargin() > 0)
	{
		for(itMesh=frame->getShadows().begin();itMesh!=frame->getShadows().end();++itMesh)
		{
			pUnit = &renderMesh[indexMesh++];
			pUnit->renderFrame = rFrame;
			pUnit->mesh = &*itMesh;
			pUnit->shadow = true;
		}
	}
	*/
}


