#pragma once
#include "aflOpenGL.h"

class Unit
{
public:
	Unit();
	virtual ~Unit()
	{
	}
	NVector& getPos();
	NVector& getScale();
	NVector& getRot();
	
	bool openXFile(LPCWSTR fileName);
	bool openFile(LPCSTR fileName);

	INT getFrameCount();
	INT getMeshCount();
	INT getAllFrameCount();
	INT getAllUnitCount();
	INT getAllMeshCount();

	bool isFront() const
	{
		return m_front;
	}
	void setFront(bool flag)
	{
		m_front = flag;
	}
	bool isViewClip() const;
	void setViewClip(bool flag);
	void setPosX(FLOAT x);
	void setPosY(FLOAT y);
	void setPosZ(FLOAT y);
	void setPosW(FLOAT y);
	void setPos(FLOAT x,FLOAT y);
	void setPos(FLOAT x,FLOAT y,FLOAT z);
	virtual void setPos(FLOAT x,FLOAT y,FLOAT z,FLOAT w);
	FLOAT getPosX() const;
	FLOAT getPosY() const;
	FLOAT getPosZ() const;
	FLOAT getPosW() const;
	FLOAT getAbsX();
	FLOAT getAbsY();
	FLOAT getAbsZ();
	FLOAT getAbsW();
	void setScaleX(FLOAT fScale);
	void setScaleY(FLOAT fScale);
	void setScaleZ(FLOAT fScale);
	FLOAT getScaleX();
	FLOAT getScaleY();
	FLOAT getScaleZ();

	FLOAT getCenterX() const;
	FLOAT getCenterY() const;
	FLOAT getCenterZ() const;
	void setCenter(FLOAT x,FLOAT y,FLOAT z=0.0f);
	void setRotationX(FLOAT fAngle);
	void setRotationY(FLOAT fAngle);
	void setRotationZ(FLOAT fAngle);
	FLOAT getRotationX();
	FLOAT getRotationY();
	FLOAT getRotationZ();
	void setRelativityX(FLOAT fPoint);
	void setRelativityY(FLOAT fPoint);
	void setRelativityZ(FLOAT fPoint);
	FLOAT getRelativityX();
	FLOAT getRelativityY();
	FLOAT getRelativityZ();
	void setClipX(FLOAT fClip);
	void setClipY(FLOAT fClip);
	void setClipZ(FLOAT fClip);
	FLOAT getClipX();
	FLOAT getClipY();
	FLOAT getClipZ();
	void setClipWidth(FLOAT fClip);
	void setClipHeight(FLOAT fClip);
	void setClipDepth(FLOAT fClip);
	FLOAT getClipWidth();
	FLOAT getClipHeight();
	FLOAT getClipDepth();

	bool isAnimation()const;
	bool isShadow()const;
	void setShadow(bool bShadow);
	bool isLight()const;
	void setLight(bool bLight);
	bool isView2D()const;
	void setView2D(bool bView);
	bool isVisible()const;
	void setVisible(bool bVisible);
	bool isZBuffer()const;
	void setZBuffer(bool bZBuffer);
	INT getBlendMode()const;
	void setBlendMode(INT iMode);
	void setLimit(bool bFlag);
	bool isLimit()const;
	void setZSort(bool bFlag);
	bool isZSort()const;
	void setChainW(bool flag);
	bool isChainW() const;
	void setChainClip(bool flag);
	bool isChainClip() const;
	void setAlpha(DWORD alpha);
	DWORD getAlpha() const;

	void del(Unit* unit);
	void add(Unit* unit);
	bool getAnimationMatrix(LPCSTR frameName,NMatrix& matrix);
	void addAnimationTime(DWORD count);
	void setAnimation(LPCSTR name,DWORD count=0,bool loop=true);
	LPCSTR getAnimationName();

	void createBoundingBox();
	void getBoundingBox(NVector* vect);
	void getBoundingBox(Frame* frame,NVector* vect);

	void setShader(bool flag){m_frame->setShader(flag);}

	virtual void onAction(LPVOID value);
	virtual void onStart(LPVOID value);
	virtual void onIdel(LPVOID value);
	virtual void onEnd(LPVOID value);
	virtual bool onRender(LPVOID value,FLOAT& x,FLOAT& y,FLOAT& z);
	virtual void onRenderEnd();

	std::list<Unit*>* getChilds();
	Frame* getFrame();
	void setFrame(Frame* frame)
	{
		m_frame = frame;
	}
	RECT* getViewClip(RECT* rect=NULL);
	void setViewClip(const RECT* rect);
	NMatrix getMatrix(FLOAT x,FLOAT y,FLOAT z,FLOAT rx=0.0f,FLOAT ry=0.0f,FLOAT rz=0.0f);
	void resetRenderFlag(){m_renderFlag = true;}
	bool isRenderFlag()const{return m_renderFlag;}

	void setLimitMaring(FLOAT margin)
	{
		m_limitMargin = margin;
	}
	FLOAT getLimitMargin() const
	{
		return m_limitMargin;
	}
protected:
	SP<Frame> m_frame;
	std::list<Animation> m_anime;
	std::map<std::string,ANIMATIONSET> m_animationSet;
	Unit* m_unitParent;
	std::list<Unit*> m_unitChilds;

	bool createObject(FileObject* fileObject);
	Frame* readFrame(struct FrameData* frameData);
	void readMesh(Frame* frame,AFL::MeshData* meshData);
	void readMesh(Frame* frame,MESHOPTIMIZE* xfileMesh,bool shadow=false);
	bool optimizeMesh(MESHOPTIMIZE& meshOptimize,std::list<VERTEXBASE>& listVertex);

	static bool m_init;

	RECT m_viewClip;
	NVector m_pos;
	NVector m_scale;
	NVector m_center;
	NVector m_rotation;
	NVector m_relativity;
	NVector m_clipPoint;
	NVector m_clipSize;
	FLOAT m_limitMargin;
	bool m_front;
	bool m_shadow;
	bool m_zsort;
	bool m_zbuffer;
	bool m_view2D;
	bool m_visible;
	bool m_light;
	bool m_limit;
	bool m_clip;
	bool m_renderFlag;
	bool m_chainW;
	bool m_chainClip;
	INT m_blendMode;
	DWORD m_alpha;
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitSprite
// 2D用スプライトユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
enum POINT_VECTOR
{
	POINT_LEFT = 1,
	POINT_RIGHT = 2,
	POINT_TOP = 4,
	POINT_BOTTOM = 8
};

class UnitSprite : public Unit
{
	typedef struct tagGetVertex
	{
		FLOAT fX1,fY1,fX2,fY2;
		FLOAT fTX,fTY,fTWidth,fTHeight;
	}GETVERTEX,*PGETVERTEX,*LPGETVERTEX;

public:
	UnitSprite();
	bool createTarget(INT width,INT height);

	bool createImage(INT width,INT height);
	bool createText(LPCSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth=0,bool mline=true);
	bool createText(LPCWSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth=0,bool mline=true);
	bool openImage(LPCSTR fileName,bool filter=false);
	bool openImage(LPCWSTR fileName);

	Texture* getTexture() const;
	INT getImageWidth()const;
	INT getImageHeight()const;
	#ifndef __ANDROID__
		bool createImage(HWND hwnd);
		HDC getDC() const;
		void releaseDC(HDC hdc) const;
		void drawText(INT x,INT y,LPCWSTR text,HFONT font,DWORD color,DWORD bcolor);
	#endif
	void setTarget() const;

//	bool lock(D3DLOCKED_RECT* rect);
//	bool unlock();
//	D3DFORMAT getFormat() const;

	bool clear(DWORD color);
	void setPartSize(INT width,INT height);
	INT getPartWidth()const;
	INT getPartHeight()const;
	INT getPartIndex()const;
	void setPartIndex(INT index);
	Mesh* getMesh()
	{
		return m_spriteMesh;
	}
protected:
	bool _createFromTexture(Texture* texture);
	bool _createFromTexture(SP<Texture>& texture);
	bool _getPointVertex(PGETVERTEX vertexSprite,Texture* textureSrc);
	bool _resetVertex();

	INT m_pointStat;
	FLOAT m_centerX,m_centerY;
	Mesh* m_spriteMesh;
	INT m_partWidth;
	INT m_partHeight;
	INT m_partIndex;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitText
// テキスト表示用ユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class UnitText : public UnitSprite
{
public:
	UnitText();
	void setText(LPCSTR text);
	void setTextColor(DWORD color);
	void setBackColor(DWORD color);
	void setFontSize(INT size);
protected:
	virtual bool onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z);
	DWORD m_color;
	DWORD m_bcolor;
	String m_drawString;
	String m_drawedString;
	INT m_size;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitFPS
// DirectX - FPS表示用ユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class UnitFPS : public UnitText
{
public:
	UnitFPS();
protected:
	virtual bool onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z);
	INT m_count;
	INT m_time;
	INT m_fps;
};


//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitEffect
// エフェクト用ユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class UnitEffect : public Unit
{
public:
	UnitEffect();
	bool openImage(LPCSTR fileName,bool filter=false);
	void addPoint(FLOAT x,FLOAT y,FLOAT z);
protected:
	virtual bool onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z);
	Mesh* m_mesh;

	std::list<NVector3> m_vect;
};