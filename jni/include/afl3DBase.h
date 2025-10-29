#pragma once

#include <string>
#include <list>
#include <vector>
#include <set>
#include <map>

#include "aflMath.h"

namespace AFL{


struct Rect2DF 
{
	FLOAT left,right;
	FLOAT top,bottom;
};
struct Rect3DF
{
	Rect3DF();
	Rect3DF(FLOAT Left,FLOAT Top,FLOAT High,FLOAT Right,FLOAT Bottom,FLOAT Low);
	Rect3DF(FLOAT Left,FLOAT Top,FLOAT Right,FLOAT Bottom);
	void setRect(FLOAT Left,FLOAT Top,FLOAT Right,FLOAT Bottom);
	void setRect(FLOAT Left,FLOAT Top,FLOAT High,FLOAT Right,FLOAT Bottom,FLOAT Low);
	void offsetRect(FLOAT X,FLOAT Y,FLOAT Z=0);
	bool isRectNull() const;
	FLOAT getWidth(){return right - left;}
	FLOAT getHeight(){return bottom - top;}

	FLOAT left,right;
	FLOAT top,bottom;
	FLOAT high,low;
};
struct Size2DF
{
	FLOAT cx,cy;
};
void decompMatrix(const NMatrix& m,NVector& p,NVector& s,NVector& q);
struct COLOR4
{
	union
	{
		struct
		{
			FLOAT r,g,b,a;
		};
	};
	COLOR4(){}
	COLOR4(FLOAT r,FLOAT g,FLOAT b,FLOAT a)
	{
		COLOR4::r = r;
		COLOR4::g = g;
		COLOR4::b = b;
		COLOR4::a = a;
	}
	bool operator < ( const COLOR4& color) const
	{
		if(r < color.r) return true;
		if(r == color.r)
		{
			if(g < color.g)
				return true;
			if(g == color.g)
			{
				if(b < color.b)
					return true;
				if(b == color.b && a < color.a)
					return true;
			}
		}
		return false;
	}
};

struct Material
{
	COLOR4 Diffuse;
	COLOR4 Ambient;
	COLOR4 Specular;
	COLOR4 Emissive;
	FLOAT Power;

};


//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// VERTEXBASE
// 基本頂点情報格納用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
struct VERTEXBASE
{
	//重複チェック用
	bool operator==(const VERTEXBASE& vt) const
	{
		return memcmp(this,&vt,sizeof(VERTEXBASE)) == 0;
	}
	bool operator<(const VERTEXBASE& vt) const
	{
		return memcmp(this,&vt,sizeof(VERTEXBASE)) < 0;
	}
	bool isOverride(const VERTEXBASE& v) const
	{
		NVector3 p = vectPosition - v.vectPosition;
				
		if(p.abs()  < 0.0001f)
			return vectNormal != v.vectNormal;
		else 
			return false;
	}

	NVector3 vectPosition;		// オブジェクト座標
	FLOAT fBlend[3];			//頂点ブレンドウエイト
	union
	{
		BYTE byBlendIndex[4];	//頂点ブレンドインデックス
		DWORD dwBlendIndex;
	};
	NVector3 vectNormal;		// オブジェクト法線
	COLOR4 color;				// 色情報
	FLOAT fTu,fTv;			// テクスチャ座標
};


//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// AnimationKey
// アニメーションキー
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
struct AnimationKey
{ 
	std::map<INT,NVector> position;
	std::map<INT,NVector> scale;
	std::map<INT,NVector> rotation;
	std::map<INT,NMatrix> matrix;

	DWORD getAllCount() const;
	bool getAnimationKey(DWORD dwTime,NMatrix* matrix,NVector* position,NVector* scale,NVector* rotation,bool loop);
	bool getAnimationKey2(DWORD dwTime,NMatrix* matrix,NVector* position,NVector* scale,NVector* rotation,bool loop);
	bool getAnimationMatrix(DWORD dwTime,NMatrix* pMatrix,bool loop);

	void getMatrix(DWORD dwTime,NMatrix* pMatrix,bool loop);
	void getPosition(DWORD dwTime,NVector* pVector,bool loop);
	void getScale(DWORD dwTime,NVector* pVector,bool loop);
	void getRotation(DWORD dwTime,NVector* pQuatenion,bool loop);
	void getMatrix2(DWORD dwTime,NMatrix* pMatrix,bool loop);
	void getPosition2(DWORD dwTime,NVector* pVector,bool loop);
	void getScale2(DWORD dwTime,NVector* pVector,bool loop);
	void getRotation2(DWORD dwTime,NVector* pQuatenion,bool loop);

	void optimize();

};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Animation
// アニメーションデータ管理
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Animation
{
public:
	Animation();
	bool getAnimationMatrix(LPCSTR pFrameName,NMatrix* pNMatrix);
	INT getAnimationKey(LPCSTR pFrameName,NMatrix*  NMatrix,NVector* position,NVector* scale,NVector* rotation);
	INT getAnimationKey2(LPCSTR pFrameName,NMatrix* NMatrix,NVector* position,NVector* scale,NVector* rotation);
	AnimationKey* getAnimationKey(LPCSTR pFrameName);
	INT getAnimationCount() const;
	void setAnimation(std::string name,std::map<std::string,AnimationKey>& animationKey);
	void setTimeCount(DWORD dwCount);
	void setTimeStart(DWORD dwCount);
	void setTimeLength(DWORD dwCount);
	DWORD getTimeCount()const;
	DWORD getTimeStart()const;
	DWORD getTimeLength()const;
	void setTimeChange(DWORD count);
	DWORD getTimeChange()const;
	void setTimeChangeWork(DWORD count);
	DWORD getTimeChangeWork()const;
	LPCSTR getName()const;
	void setLoop(bool loop);
	bool isAnimation() const;
	DWORD getLastTime() const;

protected:
	std::string m_name;
	std::map<std::string,AnimationKey> m_animationKey;
	DWORD m_animationTime;
	DWORD m_animationTimeStart;
	DWORD m_animationTimeLength;
	DWORD m_animationTimeChange;
	DWORD m_animationTimeChangeWork;
	DWORD m_animationTimeLast;
	bool m_loop;
};


struct INDEX4
{
	DWORD type;
	DWORD data[4];
};
struct TEXTUREUV
{
	bool operator < ( const TEXTUREUV& a) const
	{
		if(u < a.u) return true;
		else if(u == a.u && v < a.v) return true;
		return false;
	}

	FLOAT u,v;
};

struct BONEMATRIX
{
	std::string name;
	NMatrix matrix;
};
struct BoneData
{
	NMatrix matrix;
	std::string name;
	std::map<INT,FLOAT> weight;
};
struct MaterialData
{
	Material material;
	std::list<std::string> name;
};


struct MeshData
{
	std::vector<INDEX4> vertexIndex;
	std::vector<NVector3> vertexData;
	std::vector<INDEX4> normalIndex;
	std::vector<NVector3> normalData;
	std::vector<DWORD> materialIndex;
	std::vector<INDEX4> uvIndex;
	std::vector<TEXTUREUV> uvData;
	std::vector<INDEX4> colorIndex;
	std::vector<COLOR4> colorData;
	std::vector<BoneData> boneData;
	std::vector<MaterialData> materialData;
};
struct FrameData
{
	std::string name;
	NMatrix matrix;
	MeshData mesh;
	std::list<FrameData> frameChild;
	
};
struct ANIMATIONSET
{
	std::map<std::string,AnimationKey> keys;
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// MemoryFile
// ファイルデータメモリアクセス用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class MemoryFile
{
public:
	MemoryFile();
	~MemoryFile();
	void setData(LPVOID data,INT size);
	bool open(LPCSTR fileName);
#ifndef __ANDROID__
	bool open(LPCWSTR fileName);
#endif
	void release();
	INT getAllSize() const;
	INT getSize() const;
	LPCSTR getData();
	bool seek(INT seek);
protected:
	LPSTR m_data;
	INT m_size;
	INT m_seek;
	bool m_flag;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// FileObject
// ファイル入出力用モデル情報コンテナ
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
struct FileObject
{
	void optimize();
	void optimize(MeshData* meshData);
	void optimize(FrameData* frameData);
	void setRotation(FLOAT x,FLOAT y,FLOAT z);
	void setScale(FLOAT x,FLOAT y,FLOAT z);

	void changeCoordinate();
	void changeCoordinate(FrameData* frameData);
	void changeCoordinate(MeshData* meshData);
	void changeCoordinate(ANIMATIONSET* animeSet);

	void triConvert();
	void triConvert(FrameData* frameData);
	void triConvert(MeshData* meshData);

	void setNormal(NVector vector);
	void setNormal(FrameData* frameData,NVector vector);
	void setCull();
	void setCull(FrameData* frameData);
	
	void getBoneNameList(std::set<std::string>& listBone);
	void getBoneNameList(std::set<std::string>& listBone,FrameData* frameData);

	std::list<FrameData> frame;
	std::map<std::string,ANIMATIONSET> anime;

	bool save(LPCSTR fileName);
	bool save(LPCWSTR fileName);
	bool load(LPCSTR fileName);
	bool load(LPCWSTR fileName);
	bool loadMemory(MemoryFile& mf);

};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// MeshOptimize
// レンダリング用メッシュ展開用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

struct MeshOptimize
{
	MeshOptimize()
	{
		indexData = NULL;
		vertexData = NULL;
		material = NULL;
	}
	~MeshOptimize()
	{
		if(indexData)
			delete[] indexData;
		if(vertexData)
			delete[] vertexData;
		if(material)
			delete material;
	}
	std::string textureName;
	Material* material;
	LPWORD indexData;
	VERTEXBASE* vertexData;
	DWORD indexCount;
	DWORD vertexCount;
	std::vector<BONEMATRIX> boneMatrixs;
};

struct MESHOPTIMIZE
{
	std::list<std::string> textureName;
	Material material;
	std::map<VERTEXBASE,WORD> vertex;
	std::vector<WORD> index;
	std::vector<BONEMATRIX> boneMatrixs;
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Camera
// ビュー設定用基本クラス
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Camera
{
public:
	Camera()
	{
		m_matExt.setIdentity();
		m_cull = 3;
	}
	virtual bool setAngle(UINT uDeviceWidth,UINT uDeviceHeight) = 0;
	NMatrix& getView(){return m_matView;}
	NMatrix& getBaseView(){return m_matViewBase;}
	NMatrix& getProjection(){return m_matProjection;}
	NMatrix& getExt(){return m_matExt;}
	void setNMatrix(NMatrix* NMatrix)
	{
		m_matViewBase = *NMatrix;
	}
	INT getCull()const
	{
		return 	m_cull;
	}
protected:
	NMatrix m_matView;		//ビュー
	NMatrix m_matViewBase;	//基本位置
	NMatrix m_matProjection;	//投影
	NMatrix m_matExt;		//拡張
	INT m_cull;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Camera3D
// 3Dビュー設定用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Camera3D : public Camera
{
public:
	Camera3D();

	bool setAngle(UINT uDeviceWidth,UINT uDeviceHeight);

	void setPosX(float fPoint){m_x=fPoint;} 
	void setY(float fPoint){m_y=fPoint;} 
	void setZ(float fPoint){m_z=fPoint;} 
	float getX(){return m_x;} 
	float getY(){return m_y;} 
	float getZ(){return m_z;} 
	void setRotationX(float fRot){m_rotX=fRot;} 
	void setRotationY(float fRot){m_rotY=fRot;} 
	void setRotationZ(float fRot){m_rotZ=fRot;} 
	float getRotationX(){return m_rotX;} 
	float getRotationY(){return m_rotY;} 
	float getRotationZ(){return m_rotZ;} 
	FLOAT getBaseDepth()const{return m_depth;}

	void getVector(NVector* pVect,FLOAT fX,FLOAT fY);

	void resetPoint();
protected:
	NMatrix m_matBase3D;
	FLOAT m_depth;
	FLOAT m_x,m_y,m_z;
	FLOAT m_rotX,m_rotY,m_rotZ;
	UINT m_deviceWidth,m_deviceHeight;

};
}
