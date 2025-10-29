#ifndef __ANDROID__
	#include <windows.h>
#else
	#include <android/log.h>
#endif

#include "NMain.h"

//----------------------------------------------------
//メモリリークテスト用
#if _MSC_VER && !defined(_WIN32_WCE) && _DEBUG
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

Main::Main()
{
	m_init = false;
	m_angle = 0;
}

Main::~Main()
{
	release();
}

void Main::release()
{
	GLDevice::lost();
}

void Main::init()
{
	m_unit.add(&m_unitMain);
	m_unit.add(&m_unitField);
	m_unit.add(&m_unitFps);
	m_unit.add(&m_unitEffect);

	//m_unitSprite.getMesh()->createLayout("BILLBOARD2");

	//m_unitEffect.setFront(true);
	m_unitEffect.openImage("ef02.png");
	m_unitEffect.setView2D(false);
	m_unitEffect.setZBuffer(true);
	m_unitEffect.setFront(true);
	m_unitEffect.setPos(1000,500,100);
	m_unitEffect.setRotationX(-90);

	//フィールドマップの作成
	m_unitField.openTexture("map01.png");
	m_unitField.create(64,64);
	m_unitField.setPosW(-1);
	m_unitField.setLimit(false);


	FLOAT height = 100.0f;
	INT i,j,k;
	FLOAT f = 10/2;
	for(k=0;k<50;k++)
	{
		int x = rand()%m_unitField.getDataWidth();
		INT y = rand()%m_unitField.getDataHeight();
		for(j=0;j<=10;j++)
		{
			for(i=0;i<=10;i++)
			{
				FLOAT height = sqrt((FLOAT)((i-f)*(i-f) + (j-f)*(j-f)));
				m_unitField.setFieldHeight(x-j,y+i,200.0f-height*50.0f);
			}
		}
	}
	m_unitField.createVertex();


	Unit* unit;
	unit = new Unit;
	unit->setShadow(true);
	//unit->openXFile(L"木3.X");
	unit->openFile("tree.mdo");

	m_unitMap["木"] = unit;

	INT fieldDataWidth = m_unitField.getDataWidth();
	INT fieldDataHeight = m_unitField.getDataHeight();
	FLOAT fieldPartsWidth = m_unitField.getPartsWidth();
	FLOAT fieldPartsHeight = m_unitField.getPartsHeight();

	UnitChara* unitChara;
	//木の配置
	//INT i;
	for(i=1;i<25;i++)
	{
		unitChara = createUnit("木");
		unitChara->setLimit(true);
		unitChara->setStatus(UnitChara::statStatic);
		unitChara->setPosX(((float)(rand()%fieldDataWidth)+0.5f)*fieldPartsWidth);
		unitChara->setPosY(((float)(rand()%fieldDataHeight)+0.5f)*fieldPartsHeight);
		m_unitField.setFieldPointFlag(unitChara->getPosX(),unitChara->getPosY(),1);
		unitChara->setPosZ(m_unitField.getPointHeight(unitChara->getPosX(),unitChara->getPosY())-20.0f);
	}

	m_unitMain.setShadow(true);
	//m_unitMain.openXFile(L"a.x");
	m_unitMain.openFile("test.mdo");
	//m_unitMain.openFile("a.mdo");
	m_unitMain.setInput(m_input);
	m_unitMain.setRotationZ(120);
	m_unitMain.setAnimation("Walk");


	//空用オブジェクトの読み出し
	unit = new Unit;
	unit->setZBuffer(false);
	unit->setShadow(false);
	unit->setLight(false);
	unit->setScaleX(4);
	unit->setScaleY(4);
	unit->setScaleZ(4);
	unit->openFile("sky.mdo");
	//unit->setShader(false);
	unit->setPosW(-10);
	m_unitMap["空"] = unit;
	m_sky = createUnit("空");
	//m_sky->setRotationZ(90.0f);
	m_sky->setRotationX(90.0f);

	m_init = true;
	m_world.setCamera(&m_camera);

	m_camera.setUnit(&m_unitMain);

	m_systemData.field = &m_unitField;
	m_systemData.unitChara.push_back(&m_unitMain);
	m_systemData.unitMain = &m_unitMain;
	m_systemData.interval = 20;

	m_world.setDrawLimit(10000);



//	INT i;
	for(i=0;i<100;i++)
	{
		FLOAT r = (FLOAT)(rand()%360);
		FLOAT l = (FLOAT)(rand()%10);
		FLOAT x = sin(r*3.14f/180.0f)*l;
		FLOAT y = -cos(r*3.14f/180.0f)*l;

		m_unitEffect.addPoint(x,y,0.0f);
	}

}
UnitChara* Main::createUnit(LPCSTR name)
{
	UnitChara* unitChara = new UnitChara;
	*(Unit*)unitChara = *m_unitMap[name].get();
	m_unitList.push_back(unitChara);
	m_unit.add(unitChara);
//	m_world.add(unitChara);

	unitChara->createBoundingBox();
	return unitChara;
}
void Main::size(int width,int height)
{
	glViewport(0,0,width,height);
	m_world.setScreenSize(width,height);
	m_camera.setAngle(width,height);
	m_camera.resetPoint();
}

DWORD Main::action(LPVOID data)
{
	m_sky->setPosX(m_camera.getX());
	m_sky->setPosY(m_camera.getY());
	m_sky->setPosZ(m_camera.getZ());
	if(m_input->isDown(ZOOMUP))
		m_camera.setCameraRange(30);
	if(m_input->isDown(ZOOMDOWN))
		m_camera.setCameraRange(-30);

	m_unitMain.onAction(&m_world,&m_systemData);


	m_unitEffect.setPos(m_unitEffect.getPosX()+1,m_unitEffect.getPosY()+1);
	return 0;
}


void Main::render(Mesh* mesh)
{
	//シェーダの選択
	mesh->useProgram();
	//プログラムオブジェクトを使用する
	NMatrix view = m_camera.getBaseView();
	NMatrix projection = m_camera.getProjection();
	NMatrix viewProj = view*projection;

	//カメラ設定
	mesh->getProgram()->uniformMatrix("View",&view.setTranspose());
	mesh->getProgram()->uniformMatrix("Projection",&projection.setTranspose());
	mesh->getProgram()->uniformMatrix("ViewProj",&viewProj.setTranspose());

	//オブジェクトの座標を設定
	NMatrix world = NMatrix().setRotationZ(m_angle*NPI/180.0f) * NMatrix().setRotationX(m_angle*NPI/180.0f) * NMatrix().setTranslation(200,200,0);
	mesh->getProgram()->uniformMatrix("World",&world.setTranspose());

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *mesh->getIndex());
	if(mesh->getTexture())
		glBindTexture( GL_TEXTURE_2D, *mesh->getTexture() );
	else
		glBindTexture( GL_TEXTURE_2D, 0);

	mesh->bindLayout();

	//描画
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
}

DWORD Main::render(LPVOID data)
{
	GLDevice::restore();

	m_camera.setCamera();

	glDepthMask(GL_TRUE);
	glClearStencil(0);
	glClearColor( 0.0f, 1.0f, 1.0f, 1.0f );
	//glEnable(GL_DEPTH_TEST);
	glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT |GL_STENCIL_BUFFER_BIT);

	m_world.draw(&m_unit);
//	m_world.draw(&m_unitFps);
	//まだ実行されていない OpenGL の命令を全部実行する
	glFlush();
	return 0;
}

