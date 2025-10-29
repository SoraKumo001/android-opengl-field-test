//#include "aflOpenGLUnit.h"
#include "aflOpenGLField.h"
#include "aflOpenGLWorld.h"

#include "Unit.h"
#include "Share.h"

class  CameraTracking : public Camera3D
{
public:
	CameraTracking()
	{
		m_cameraRotationX = 20.0f;
		m_cameraRange = 1000.0f;
		m_zoomNear = 300.0f;
		m_zoomFar = 2000.0f;
		m_unit = NULL;
	}
	void setCamera()
	{
		if(!m_unit)
			return;
		Unit* unit = m_unit;
		float fRange = m_cameraRange;
		float fRX = getRotationX()*3.14f / 180;
		float fRZ = unit->getRotationZ()*3.14f / 180;
		FLOAT fX,fY,fZ;
		fX = -(float)sin(fRZ)*fRange * (float)cos(fRX);
		fY = (float)cos(fRZ)*fRange * (float)cos(fRX);
		fZ = (float)sin(fRX)*fRange;

		fX += -getX() + unit->getPosX();
		fY += -getY() + unit->getPosY();
		fZ += -getZ() + unit->getPosZ()+100;

		setRotationZ(getRotationZ()+(unit->getRotationZ()-getRotationZ())*0.3f);
		setRotationX(getRotationX()+(m_cameraRotationX-getRotationX())*0.3f);
		fX *= 0.3f;
		fY *= 0.3f;
		fZ *= 0.3f;

		setPosX(getX() + fX);
		setY(getY() + fY);
		setZ(getZ() + fZ);
	}
	void setCameraRange(INT wheel)
	{
		m_cameraRange += (FLOAT)wheel;
		if(m_cameraRange > m_zoomFar)
			m_cameraRange = m_zoomFar;
		else if(m_cameraRange < m_zoomNear)
			m_cameraRange = m_zoomNear;
	}
	void setMousePoint(POINT point)
	{
		m_mousePoint = point;
	}
	void moveRotationX(FLOAT value)
	{
		m_cameraRotationX += value;
		if(m_cameraRotationX > 100.0f)
		{
			m_cameraRotationX = 100.0f;
		}
		else if(m_cameraRotationX < -50.0f)
		{
			m_cameraRotationX = -50.0f;
		}
	}
	void setUnit(Unit* unit)
	{
		m_unit = unit;
	}
	Unit* getUnit()const{return m_unit;}
protected:
	Unit* m_unit;
	FLOAT m_cameraRotationX;
	FLOAT m_cameraRange;
	POINT m_mousePoint;
	FLOAT m_zoomFar;
	FLOAT m_zoomNear;
};

class Main
{
	bool m_init;
public:
	Main();
	~Main();
	void release();
	void init();

	void size(int width,int height);
	DWORD action(LPVOID data=NULL);
	DWORD render(LPVOID data=NULL);
	void render(Mesh* mesh);
	void setInput(AFL::Input* input)
	{
		m_input = input;
	}
	UnitChara* createUnit(LPCSTR name);
	void restore()
	{
		GLDevice::restore();
	}
	void lost()
	{
		GLDevice::lost();
	}
protected:
	GLShaderProgram m_glShader;
	CameraTracking m_camera;

	INT m_angle;
	Unit m_unit;
	UnitChara m_unitMain;
	AFL::FieldUnit m_unitField;
	UnitFPS m_unitFps;
	World m_world;
	SystemData m_systemData;
	Unit* m_sky;
	UnitSprite m_unitSprite;
	UnitEffect m_unitEffect;
	AFL::Input* m_input;

	std::map<String,SP<Unit> > m_unitMap;
	std::list<SP<Unit> > m_unitList;

};

