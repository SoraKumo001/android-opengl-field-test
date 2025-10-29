#include "aflOpenGLUnit.h"
#include "aflInput.h"

class UnitChara : public Unit
{
public:
	enum COMMAND
	{
		moveFRONT=1,
		moveBACK=2,
		moveRIGHT=4,
		moveLEFT=8,
		moveJUMP=16,
		atackNormal=32
	};
	enum STAT
	{
		statStatic=1,
		statMove=2,
		statAtack=4,
		statJump=8,
		statDied=16
	};
	//virtual void onContact(Unit* unitObject);
	//virtual void onContactAtack(Unit* unitObject);

	UnitChara();
	virtual ~UnitChara();

	void setSpeed(FLOAT speed){m_speed = speed;}
	void setCommand(COMMAND command);
	void setBounding();
	bool isHit(UnitChara* unitChara);
	bool isHitWepon(UnitChara* unitChara);
	void setWeponFrame(LPCSTR frameName);

	int getStatus(){return m_stat;}
	void setStatus(int stat){m_stat = stat;}
	void setInput(AFL::Input* input){m_input = input;}

	FLOAT getMoveSpeed()
	{
		return sqrtf(m_moveVector.x*m_moveVector.x+m_moveVector.y*m_moveVector.y);
	}
	void setContactVector(FLOAT x,FLOAT y)
	{
		m_contactVector.x = x;
		m_contactVector.y = y;
	}
	virtual void onAction(LPVOID world,LPVOID value);
protected:
	virtual bool onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z);
	virtual void onStart(LPVOID world,LPVOID value);

	NVector* getBoundingVector(){return m_bounding;}
	NVector m_contactVector;
	NVector m_moveVector;
private:

	DWORD m_command;
	FLOAT m_speed;
	NVector m_bounding[2];
	NVector m_vectBoundingWepon[2];
	FLOAT m_weight,m_weightAtack;
	int m_stat;
	AFL::Input* m_input;
};
