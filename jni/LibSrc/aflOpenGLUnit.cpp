#ifndef __ANDROID__
	#include <windows.h>
	//#include "aflD3DXFile.h"
#else
	#include "AndroidApp.h"
	#include <android/log.h>
#endif
#include "aflOpenGLUnit.h"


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

using namespace AFL;

bool Unit::m_init = false;

Unit::Unit()
{
	const NVector sca =  {1.0f,1.0f,1.0f,0.0f};
	const NVector zero = {0.0f,0.0f,0.0f,0.0f};
	m_unitParent = NULL;
	m_pos  = zero;
	m_scale = sca;
	m_rotation = zero;
	m_center = zero;
	m_relativity = zero;

	m_front = false;
	m_shadow = false;;
	m_zsort = true;
	m_zbuffer = true;
	m_view2D = false;
	m_visible = true;
	m_light = true;
	m_limit = false;
	m_clip = false;
	m_chainW = true;
	m_blendMode = 0;
	m_renderFlag = true;
	m_chainClip = false;
	m_viewClip.top = 0;
	m_viewClip.bottom = 0;
	m_viewClip.left = 0;
	m_viewClip.right = 0;
	m_limitMargin = 8000;

	if(!m_init)
	{
		m_init = true;
		//頂点データの設定
		GLLayout layout[] = 
		{
			"POSITION",3,GL_FLOAT,
			"NORMAL",3,GL_FLOAT,
			"COLOR",4,GL_FLOAT,
			"TEXCOORD",2,GL_FLOAT
		};
		GLLayout layoutBillbord[] = 
		{
			"POSITION",3,GL_FLOAT,
			"COLOR",4,GL_FLOAT,
			"TEXCOORD",2,GL_FLOAT
		};
		GLLayout layoutSkin4[] = 
		{
			"POSITION",3,GL_FLOAT,
			"NORMAL",3,GL_FLOAT,
			"COLOR",4,GL_FLOAT,
			"TEXCOORD",2,GL_FLOAT,
			"BLENDWEIGHT0",1,GL_FLOAT,
			"BLENDWEIGHT1",1,GL_FLOAT,
			"BLENDWEIGHT2",1,GL_FLOAT,
			"BLENDINDICES0",1,GL_FLOAT,
			"BLENDINDICES1",1,GL_FLOAT,
			"BLENDINDICES2",1,GL_FLOAT,
			"BLENDINDICES3",1,GL_FLOAT
		};
		Vertex::addLayout("PLANE",layout,sizeof(layout)/sizeof(GLLayout));
		Vertex::addLayout("BILLBOARD",layoutBillbord,sizeof(layoutBillbord)/sizeof(GLLayout));
		Vertex::addLayout("SKIN4",layoutSkin4,sizeof(layoutSkin4)/sizeof(GLLayout));
	}
	if(!GLDevice::isShader("PLANE"))
	{
		GLDevice::addShader("PLANE",GL_VERTEX_SHADER,"fx/plane.vs");
		GLDevice::addShader("PLANE_SHADOW",GL_VERTEX_SHADER,"fx/plane_shadow.vs");
		GLDevice::addShader("SKIN4",GL_VERTEX_SHADER,"fx/skin4.vs");
		GLDevice::addShader("SKIN4_SHADOW",GL_VERTEX_SHADER,"fx/skin4_shadow.vs");
		GLDevice::addShader("BILLBOARD",GL_VERTEX_SHADER,"fx/billboard.vs");
		GLDevice::addShader("BILLBOARD2",GL_VERTEX_SHADER,"fx/billboard2.vs");
		GLDevice::addShader("TCOLOR",GL_FRAGMENT_SHADER,"fx/tcolor.ps");
		GLDevice::addShader("VCOLOR",GL_FRAGMENT_SHADER,"fx/vcolor.ps");		
	}
}


NVector& Unit::getPos()
{
	return m_pos;
}
NVector& Unit::getScale()
{
	return m_scale;
}
NVector& Unit::getRot()
{
	return m_rotation;
}
Frame* Unit::getFrame()
{
	return m_frame.get();
}
#ifndef __ANDROID__
/*
bool Unit::openXFile(LPCWSTR fileName)
{
	XFile file;
	FileObject* fileObject = file.load(fileName);
	if(!fileObject)
		return false;
	fileObject->optimize();
	fileObject->save("a.mdo");
	createObject(fileObject);

	delete fileObject;
	return true;
}
*/
#endif
bool Unit::openFile(LPCSTR fileName)
{
	FileObject fileObject;
	if(!fileObject.load(fileName))
		return false;
	createObject(&fileObject);
	return true;
}

bool Unit::createObject(FileObject* fileObject)
{
	if(!fileObject)
		return false;

	Frame* frameParent = NEW Frame();

	std::list<FrameData>::iterator itFrame;
	for(itFrame=fileObject->frame.begin();itFrame!=fileObject->frame.end();++itFrame)
	{
		Frame* frame = readFrame(&*itFrame);
		if(frame)
		{
			frameParent->add(frame);
			delete frame;
		}
	}
	m_frame = SP<Frame>(frameParent);


	//アニメーション
	if(fileObject->anime.size())
	{
		m_animationSet = fileObject->anime;
		setAnimation(m_animationSet.begin()->first.c_str());
	}
	return true;
}
bool Unit::optimizeMesh(MESHOPTIMIZE& meshOptimize,std::list<VERTEXBASE>& listVertex)
{
	INT i;
	INT dataCount = (INT)listVertex.size();
	if(dataCount == 0)
		return false;
	std::map<VERTEXBASE,WORD>::iterator itMap;
	std::list<VERTEXBASE>::iterator itVertex;
	INT indexSize = 0;
	INT index;
	meshOptimize.index.resize(dataCount);
	for(itVertex=listVertex.begin(),i=0;i<dataCount;i++,++itVertex)
	{
		itMap = meshOptimize.vertex.find(*itVertex);
		if(itMap != meshOptimize.vertex.end())
		{
			index = (*itMap).second;
		}
		else
		{
			index = indexSize;
			meshOptimize.vertex[*itVertex] = index;
			indexSize++;
		}
		meshOptimize.index[i] = index;
	}

	return true;
}

Frame* Unit::readFrame(struct FrameData* frameData)
{
	//AFL::Debug::out("X-File FRAME: %s\n",pXFrame->stringName.c_str());

	Frame* frame = NEW Frame;
	frame->setName(frameData->name.c_str());

	std::list<FrameData>::iterator it;
	for(it=frameData->frameChild.begin();it!=frameData->frameChild.end();++it)
	{
		Frame* frameChild = readFrame(&*it);
		frame->add(frameChild);
		delete frameChild;
	}
	frame->setMatrix(&frameData->matrix);

	readMesh(frame,&frameData->mesh);

	return frame;
}
void Unit::readMesh(Frame* frame,AFL::MeshData* meshData)
{
	//三角形フェイスの算出
	INT i,j,k;
	
	//必用三角形フェイス数
	INT indexCount = (INT)meshData->vertexIndex.size();


	//ボーンデータの展開作業用
	const INT BONEMAX = 4;
	INT boneCount = (INT)meshData->boneData.size();
	//スキンデータを頂点ごとに再配置 <頂点INDEX<BONEINDEX,WEIGHT>>
	std::vector<std::map<INT,FLOAT> > vertexSkin(meshData->vertexData.size());

	for(i=0;i<boneCount;++i)
	{
		std::map<INT,FLOAT>::iterator itWeight;
		for(itWeight=meshData->boneData[i].weight.begin();itWeight!=meshData->boneData[i].weight.end();++itWeight)
		{
			if(itWeight->second)
			{
				DWORD index = itWeight->first;
				vertexSkin[index][i] = itWeight->second;
			}
		}
	}


	//最大マテリアルの抽出
	INT materialMax = 0;
	for(i=0;i<(INT)meshData->materialIndex.size();i++)
		if((INT)meshData->materialIndex[i] > materialMax)
			materialMax = (INT)meshData->materialIndex[i];
	materialMax++;


	//頂点データ展開作業領域の確保
	std::vector<std::list<VERTEXBASE> >listVertex(materialMax);

	for(i=0;i<(INT)meshData->vertexIndex.size();i++)
	{
		//マテリアルごとに分類
		DWORD materialIndex = 0;
		if(meshData->materialIndex.size())
		{
			materialIndex = meshData->materialIndex[i];
		}
		VERTEXBASE vertex;
		for(j=0;j<3;j++)
		{
			//頂点データの展開
			DWORD dwIndex = meshData->vertexIndex[i].data[j];
			vertex.vectPosition = meshData->vertexData[dwIndex];
			//ボーンの展開
			std::map<INT,FLOAT>::iterator itSkin;
			FLOAT fWeight = 0.0f;
			for(itSkin=vertexSkin[dwIndex].begin(),k=0;itSkin!=vertexSkin[dwIndex].end() && k<BONEMAX;++itSkin,k++)
			{
				vertex.byBlendIndex[k] = (BYTE)itSkin->first;
				if(k<BONEMAX-1)
					vertex.fBlend[k] = itSkin->second;
				fWeight += itSkin->second;
			}
			if(k && fWeight < 0.999f)
			{
				vertex.fBlend[0] += 1.0f-fWeight;
			}
			if(k<BONEMAX && vertexSkin[dwIndex].size()>4)
			{
				vertex.byBlendIndex[k] = 255;
			}
			for(;k<BONEMAX;k++)
			{
				if(k<BONEMAX-1)
					vertex.fBlend[k] = 1.0f;
				vertex.byBlendIndex[k] = 255;
			}

			//法線データの展開
			if(meshData->normalIndex.size())
			{
				DWORD index = meshData->normalIndex[i].data[j];
				vertex.vectNormal = meshData->normalData[index];
				//D3DXVec3Normalize((NVector*)&vertexWork->vectNormal,
				//	(NVector*)&paflNormal[pdwNIndex[j]*3+0]);
			}

			//UV座標の展開
			if(meshData->uvIndex.size())
			{
				DWORD dwIndex = meshData->uvIndex[i].data[j];
				vertex.fTu = meshData->uvData[dwIndex].u;
				vertex.fTv = meshData->uvData[dwIndex].v;
			}
			//頂点カラー
			if(meshData->colorData.size())
			{
				DWORD dwIndex = meshData->colorIndex[i].data[j];
				vertex.color = meshData->colorData[dwIndex];
			}
			else if(meshData->materialIndex.size())
			{
				vertex.color = meshData->materialData[materialIndex].material.Diffuse;
			}
			else
			{
				vertex.color = COLOR4(1.0f,1.0f,1.0f,1.0f);
			}
			listVertex[materialIndex].push_back(vertex);
		}
	}

	//メッシュ分解と最適化
	for(k=0;k<materialMax;k++)
	{

		MESHOPTIMIZE meshOptimize;
		if(optimizeMesh(meshOptimize,listVertex[k]))
		{
			//マテリアルの展開
			if(meshData->materialIndex.size())
			{
				meshOptimize.material = meshData->materialData[k].material;
				meshOptimize.textureName = meshData->materialData[k].name;
			}

			meshOptimize.boneMatrixs.resize(boneCount);
			for(i=0;i<boneCount;i++)
			{
				meshOptimize.boneMatrixs[i].name = meshData->boneData[i].name;
				meshOptimize.boneMatrixs[i].matrix = meshData->boneData[i].matrix;
			}
			//最適化済みデータを保存
			readMesh(frame,&meshOptimize);
		}

		//シャドウボリュームの作成
		if(isShadow())
		{
			std::list<VERTEXBASE>::iterator it1,it2;
			int vertexCount = (INT)listVertex[k].size();
			for(j=0,it1=listVertex[k].begin();j<vertexCount-3;j+=3)
			{
				VERTEXBASE* point1[3] =
				{
					&*it1++,&*it1++,&*it1++
				};
				for(i=j+3,it2=it1;i<vertexCount;i+=3)
				{
					VERTEXBASE* point2[3] =
					{
						&*it2++,&*it2++,&*it2++
					};
					int l,m;
					bool flag[3][3];
					for(m=0;m<3;m++)
					{
						for(l=0;l<3;l++)
						{
							flag[m][l] = point1[m]->isOverride(*point2[l]);
						}
					}

					static INT index[] = {0,1,1,2,2,0};
					for(m=0;m<6;m+=2)
					{
						for(l=0;l<6;l+=2)
						{
							if(flag[index[m]][index[l+1]] && flag[index[m+1]][index[l]])
							{
								VERTEXBASE v;

								v = *point1[index[m]];
								listVertex[k].push_back(v);
								v = *point2[index[l]];
								listVertex[k].push_back(v);
								v = *point1[index[m+1]];
								listVertex[k].push_back(v);
								
								v = *point2[index[l]];
								listVertex[k].push_back(v);
								v = *point1[index[m]];
								listVertex[k].push_back(v);
								v = *point2[index[l+1]];
								listVertex[k].push_back(v);
								break;
							}
						}
					}
				}
			}
			MESHOPTIMIZE meshOptimize;
			if(optimizeMesh(meshOptimize,listVertex[k]))
			{
				//マテリアルの展開
				if(meshData->materialIndex.size())
				{
					meshOptimize.material = meshData->materialData[k].material;
					meshOptimize.textureName = meshData->materialData[k].name;
				}

				meshOptimize.boneMatrixs.resize(boneCount);
				for(i=0;i<boneCount;i++)
				{
					meshOptimize.boneMatrixs[i].name = meshData->boneData[i].name;
					meshOptimize.boneMatrixs[i].matrix = meshData->boneData[i].matrix;
				}
				//最適化済みデータを保存
				readMesh(frame,&meshOptimize,true);
			}

		}
	}

}
void Unit::readMesh(Frame* frame,MESHOPTIMIZE* xfileMesh,bool shadow)
{
	INT i;
	Mesh* mesh = NEW Mesh();
	INT indexCount = (INT)xfileMesh->index.size();
	INT vertexCount = (INT)xfileMesh->vertex.size();
	//頂点インデックスの設定
	mesh->createIndex(&xfileMesh->index[0],indexCount*sizeof(WORD));
	
	INT boneCount = 0;
	std::map<VERTEXBASE,WORD>::iterator itVertex;
	for(itVertex=xfileMesh->vertex.begin();itVertex!=xfileMesh->vertex.end();++itVertex)
	{
		for(i=0;i<4;i++)
			if(itVertex->first.byBlendIndex[i] == 255)
				break;
		if(i>boneCount)
			boneCount = i;
	}

	INT elementCount;
	GLInputLayout* elementDesc;
	if(boneCount)
	{
		elementDesc = Vertex::getLayout("SKIN4");
		elementCount = Vertex::getLayoutCount("SKIN4");
	}
	else
	{
		elementDesc = Vertex::getLayout("PLANE");
		elementCount = Vertex::getLayoutCount("PLANE");
	}

	//頂点配置の調整
	std::map<std::pair<String,UINT>,UINT> map;
	std::map<std::pair<String,UINT>,UINT>::iterator it;
	GLDevice::getInputMap(map,elementDesc);

	struct
	{
		INT Pos;
		INT Nor;
		INT Col;
		INT Tex;
		INT Wei;
		INT Bin;
	}offset[16];

	for(i=0;i<16;i++)
	{
		offset[i].Pos = -1;
		offset[i].Nor = -1;
		offset[i].Col = -1;
		offset[i].Tex = -1;
		offset[i].Wei = -1;
		offset[i].Bin = -1;
	}
	for(i=0;i<16;i++)
	{
		it = map.find(std::pair<String,UINT>("POSITION",i));
		if(it != map.end())
			offset[i].Pos = it->second;

		it = map.find(std::pair<String,UINT>("NORMAL",i));
		if(it != map.end())
			offset[i].Nor = it->second;

		it = map.find(std::pair<String,UINT>("COLOR",i));
		if(it != map.end())
			offset[i].Col = it->second;

		it = map.find(std::pair<String,UINT>("TEXCOORD",i));
		if(it != map.end())
			offset[i].Tex = it->second;

		String s;
		s.printf("BLENDWEIGHT%d",i);
		it = map.find(std::pair<String,UINT>(s,0));
		if(it != map.end())
			offset[i].Wei = it->second;

		s.printf("BLENDINDICES%d",i);
		it = map.find(std::pair<String,UINT>(s,0));
		if(it != map.end())
			offset[i].Bin = it->second;
	}

	if(boneCount)
	{
		if(!shadow)
			mesh->createLayout("SKIN4","SKIN4");
		else
			mesh->createLayout("SKIN4_SHADOW","SKIN4");
	}
	else
	{
		if(!shadow)
			mesh->createLayout("PLANE","PLANE");
		else
			mesh->createLayout("PLANE_SHADOW","PLANE");
	}
	size_t size = mesh->getStrideSize()*vertexCount;
	LPBYTE data = NEW BYTE[size];
	LPBYTE back = data;

	itVertex=xfileMesh->vertex.begin();
	NVector3 max = itVertex->first.vectPosition;
	NVector3 min = itVertex->first.vectPosition;
	INT j;
	for(j=0;j<vertexCount;j++)
	{
		const VERTEXBASE& vertex = itVertex->first;
		const WORD vertexIndex = itVertex->second;
		data = back + mesh->getStrideSize()*vertexIndex;
		for(i=0;i<16;i++)
		{
			if(offset[i].Pos == -1)
				break;
			*(NVector3*)(data+offset[i].Pos) = *(NVector3*)&vertex.vectPosition;
			min = vertex.vectPosition.minimum(min);
			max = vertex.vectPosition.maximum(max);
		}
		for(i=0;i<16;i++)
		{
			if(offset[i].Nor == -1)
				break;
			*(NVector3*)(data+offset[i].Nor) = *(NVector3*)&vertex.vectNormal;
		}
		for(i=0;i<16;i++)
		{
			if(offset[i].Col == -1)
				break;
			*(COLOR4*)(data+offset[i].Col) = vertex.color;
		}
		for(i=0;i<16;i++)
		{
			if(offset[i].Tex == -1)
				break;
			*(NVector2*)(data+offset[i].Tex) = *(NVector2*)&vertex.fTu;
		}
		for(i=0;i<16;i++)
		{
			if(offset[i].Wei == -1)
				break;
			*(FLOAT*)(data+offset[i].Wei) = vertex.fBlend[i];
		}
		for(i=0;i<16;i++)
		{
			if(offset[i].Bin == -1)
				break;
			*(FLOAT*)(data+offset[i].Bin) = (FLOAT)vertex.byBlendIndex[i];
		}
		++itVertex;
	
	}
	mesh->setVertexRange(&min,&max);
	mesh->createVertex(back,size);
	delete[] back;
		
	mesh->setBoneMatrix(xfileMesh->boneMatrixs);
	Material material  = xfileMesh->material;
	
	std::list<std::string>::iterator itTex;
	for(itTex=xfileMesh->textureName.begin();itTex!=xfileMesh->textureName.end();++itTex)
	{
		if(*itTex != "")	
		{
			Texture* texture = NEW Texture();
			if(itTex->c_str()[0] && texture->openImage(itTex->c_str()))
			{
				mesh->addTexture(texture);
			}
			else
			{
				delete texture;
			}
		}
	}
	//テクスチャの有無でシェーダの切り替え
	if(mesh->getTextureCount() && !shadow)
	{
		mesh->setFShader("TCOLOR");
	}
	else
	{
		mesh->setFShader("VCOLOR");
	}
	
	mesh->setMaterial(material);
	mesh->setShadow(shadow);
	frame->add(mesh);
	delete mesh;
}
NMatrix Unit::getMatrix(FLOAT x,FLOAT y,FLOAT z,FLOAT rx,FLOAT ry,FLOAT rz)
{
	NMatrix matrix;
	//回転行列作成
	if(getRotationX()+rx || getRotationY()+ry || getRotationZ()+rz)
	{
		FLOAT RX = NPI / 180.0f * (getRotationX()+rx);
		FLOAT RY = NPI / 180.0f * (getRotationY()+ry);
		FLOAT RZ = NPI / 180.0f * (getRotationZ()+rz);
		//相対移動行列作成
		if(getRelativityX() || getRelativityY() || getRelativityZ() || getCenterX()|| getCenterY()|| getCenterZ())
		{
			matrix.setTranslation(
				getRelativityX()-getCenterX(),
				getRelativityY()-getCenterY(),
				getRelativityZ()-getCenterZ());
			matrix *= NMatrix().setRotationX(RX);		
		}
		else
			matrix.setRotationX(RX);	
		matrix *= NMatrix().setRotationY(RY);		
		matrix *= NMatrix().setRotationZ(RZ);		
	}
	else//移動行列作成
		matrix.setTranslation(getRelativityX()-getCenterX(),getRelativityY()-getCenterY(),getRelativityZ()-getCenterZ());

	//スケーリング
	if(getScaleX()!=1 || getScaleY()!=1 || getScaleZ()!=1)
	{
		matrix = NMatrix().setScaling(getScaleX(),getScaleY(),getScaleZ()) * matrix;
	}

	//位置を戻す
	matrix._41 += getCenterX() + x;
	matrix._42 += getCenterY() + y;
	matrix._43 += getCenterZ() + z;
	return matrix;
}
/*
//-----------------------------------------------
// void Unit::setTextureFilter(D3DTEXTUREFILTERTYPE filter)
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setTextureFilter(D3DTEXTUREFILTERTYPE filter)
{
	m_textureFilter = filter;
}
//-----------------------------------------------
// D3DTEXTUREFILTERTYPE Unit::getTextureFilter() const
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
D3DTEXTUREFILTERTYPE Unit::getTextureFilter() const
{
	return m_textureFilter;
}
*/
//-----------------------------------------------
// bool Unit::isViewClip() const
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isViewClip() const
{
	return m_clip;
}
//-----------------------------------------------
// void Unit::setViewClip(bool flag)
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setViewClip(bool flag)
{
	m_clip = flag;
}
//-----------------------------------------------
// void Unit::setPosX(FLOAT x)
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setPosX(FLOAT x)
{
	setPos(x,getPosY(),getPosZ(),getPosW());
}
//-----------------------------------------------
// void Unit::setPosY(FLOAT y)
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setPosY(FLOAT y)
{
	setPos(getPosX(),y,getPosZ(),getPosW());
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setPosZ(FLOAT z)
{
	setPos(getPosX(),getPosY(),z,getPosW());
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setPosW(FLOAT w)
{
	setPos(getPosX(),getPosY(),getPosZ(),w);
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setPos(FLOAT x,FLOAT y)
{
	setPos(x,y,getPosZ(),getPosW());
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setPos(FLOAT x,FLOAT y,FLOAT z)
{
	setPos(x,y,z,getPosW());
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setPos(FLOAT x,FLOAT y,FLOAT z,FLOAT w)
{
	m_pos.x = x;
	m_pos.y = y;
	m_pos.z = z;
	m_pos.w = w;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getPosX() const
{
	return m_pos.x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getPosY() const
{
	return m_pos.y;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getPosZ() const
{
	return m_pos.z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getPosW() const
{
	return m_pos.w;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getAbsX()
{
	FLOAT x = getPosX();
	if(m_unitParent)
		x += m_unitParent->getAbsX();
	return x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getAbsY()
{
	FLOAT y = getPosY();
	if(m_unitParent)
		y += m_unitParent->getAbsY();
	return y;
}

//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getAbsZ()
{
	FLOAT z = getPosZ();
	if(m_unitParent)
		z += m_unitParent->getAbsZ();
	return z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getAbsW()
{
	FLOAT w = getPosW();
	if(m_unitParent)
		w += m_unitParent->getAbsW();
	return w;
}

//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setScaleX(FLOAT fScale)
{
	m_scale.x = fScale;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setScaleY(FLOAT fScale)
{
	m_scale.y = fScale;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setScaleZ(FLOAT fScale)
{
	m_scale.z = fScale;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getScaleX()
{
	return m_scale.x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getScaleY()
{
	return m_scale.y;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getScaleZ()
{
	return m_scale.z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getCenterX() const
{
	return m_center.x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getCenterY() const
{
	return m_center.y;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getCenterZ() const
{
	return m_center.z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setCenter(FLOAT x,FLOAT y,FLOAT z)
{
	m_center.x = x;
	m_center.y = y;
	m_center.z = z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setChainW(bool flag)
{
	m_chainW = flag;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isChainW() const
{
	return m_chainW;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setChainClip(bool flag)
{
	m_chainClip = flag;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isChainClip() const
{
	return m_chainClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setAlpha(DWORD alpha)
{
	m_alpha = alpha;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
DWORD Unit::getAlpha() const
{
	return m_alpha;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setRotationX(FLOAT fAngle)
{
	m_rotation.x = fAngle;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setRotationY(FLOAT fAngle)
{
	m_rotation.y = fAngle;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setRotationZ(FLOAT fAngle)
{
	m_rotation.z = fAngle;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getRotationX()
{
	return m_rotation.x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getRotationY()
{
	return m_rotation.y;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getRotationZ()
{
	return m_rotation.z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setRelativityX(FLOAT fPoint)
{
	m_relativity.x=fPoint;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setRelativityY(FLOAT fPoint)
{
	m_relativity.y=fPoint;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setRelativityZ(FLOAT fPoint)
{
	m_relativity.z=fPoint;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getRelativityX()
{
	return m_relativity.x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getRelativityY()
{
	return m_relativity.y;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getRelativityZ()
{
	return m_relativity.z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setClipX(FLOAT fClip)
{
	m_clipPoint.x=fClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setClipY(FLOAT fClip)
{
	m_clipPoint.y=fClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setClipZ(FLOAT fClip)
{
	m_clipPoint.z=fClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getClipX()
{
	return m_clipPoint.x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getClipY()
{
	return m_clipPoint.y;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getClipZ()
{
	return m_clipPoint.z;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setClipWidth(FLOAT fClip)
{
	m_clipSize.x=fClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setClipHeight(FLOAT fClip)
{
	m_clipSize.y=fClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setClipDepth(FLOAT fClip)
{
	m_clipSize.z=fClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getClipWidth()
{
	return m_clipSize.x;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getClipHeight()
{
	return m_clipSize.y;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
FLOAT Unit::getClipDepth()
{
	return m_clipSize.z;
}

//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isShadow() const
{
	return m_shadow;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setShadow(bool bShadow)
{
	m_shadow=bShadow;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isLight() const
{
	return m_light;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setLight(bool bLight)
{
	m_light=bLight;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isView2D() const
{
	return m_view2D;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setView2D(bool bView)
{
	m_view2D=bView;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isVisible() const
{
	return m_visible;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setVisible(bool bVisible)
{
	if(m_visible != bVisible)
	{
		m_visible=bVisible;
		resetRenderFlag();
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isZBuffer() const
{
	return m_zbuffer;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setZBuffer(bool bZBuffer)
{
	m_zbuffer=bZBuffer;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
INT Unit::getBlendMode() const
{
	return m_blendMode;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setBlendMode(INT iMode)
{
	m_blendMode=iMode;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setLimit(bool bFlag)
{
	m_limit=bFlag;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isLimit() const
{
	return m_limit;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setZSort(bool bFlag)
{
	m_zsort=bFlag;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isZSort() const
{
	return m_zsort;
}

//-----------------------------------------------
// void Unit::add(Unit* unit)
// -----  動作  -----
// 子ユニットを追加する
// -----  引数  -----
// unit  子ユニット
// ----- 戻り値 -----
// 無し
//-----------------------------------------------
void Unit::add(Unit* unit)
{
	unit->m_unitParent = this;
	m_unitChilds.push_back(unit);
}
//-----------------------------------------------
// void Unit::del(Unit* unit)
// -----  動作  -----
// 子ユニットを削除する
// -----  引数  -----
// unit  子ユニット
// ----- 戻り値 -----
// 無し
//-----------------------------------------------
void Unit::del(Unit* unit)
{
	unit->m_unitParent = NULL;
	m_unitChilds.remove(unit);
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
INT Unit::getAllFrameCount()
{
	INT count = getFrameCount();
	std::list<Unit*>::iterator it;
	for(it=m_unitChilds.begin();it!=m_unitChilds.end();++it)
	{
		count += (*it)->getAllFrameCount();
	}
	return count;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
INT Unit::getAllUnitCount()
{
	INT count = 1;
	std::list<Unit*>::iterator it;
	for(it=m_unitChilds.begin();it!=m_unitChilds.end();++it)
	{
		count += (*it)->getAllUnitCount();
	}
	return count;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
INT Unit::getAllMeshCount()
{
	INT count = getMeshCount();
	if(isShadow())
		count += count;
	std::list<Unit*>::iterator it;
	for(it=m_unitChilds.begin();it!=m_unitChilds.end();++it)
	{
		count += (*it)->getAllMeshCount();
	}
	return count;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
INT Unit::getFrameCount()
{
	if(m_frame.get())
		return m_frame->getAllFrameCount()+1;
	else 
		return 0;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
INT Unit::getMeshCount()
{
	if(m_frame.get())
		return m_frame->getAllMeshCount();
	else
		return 0;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::createBoundingBox()
{
	Frame* frame = m_frame.get();
	if(frame)
	{
		frame->createBoundingBox();
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::getBoundingBox(NVector* vect)
{
	Frame* frame = m_frame.get();
	if(frame)
	{
		NVector vectSrc[2] = {1000000,1000000,1000000,0,-1000000,-1000000,-1000000,0};

		NMatrix matrix = getMatrix(getPosX(),getPosY(),getPosZ());
		NMatrix matrixTop;
		matrixTop.setIdentity();
		frame->getBoundingBox(this,&matrixTop,&matrix,vectSrc);
		vect[0] = vectSrc[0];
		vect[1] = vectSrc[1];
	}
}

//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::addAnimationTime(DWORD count)
{
	std::list<Animation>::iterator it;
	for(it=m_anime.begin();it!=m_anime.end();++it)
	{
		if(it==m_anime.begin())
			it->setTimeCount(it->getTimeCount()+count);
		else
			it->setTimeChangeWork(it->getTimeChangeWork()+count);
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setAnimation(LPCSTR name,DWORD count,bool loop)
{
	std::map<std::string,ANIMATIONSET>::iterator it;
	it = m_animationSet.find(name);
	if(it != m_animationSet.end())
	{
		Animation anime;
		anime.setTimeChange(count);
		anime.setTimeChangeWork(1);
		anime.setLoop(loop);
		m_anime.push_back(anime);
		m_anime.back().setAnimation(name,it->second.keys);
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
LPCSTR Unit::getAnimationName()
{
	std::list<Animation>::reverse_iterator it;
	it = m_anime.rbegin();
	if(it == m_anime.rend())
		return NULL;
	return it->getName();

}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::isAnimation() const
{
	if(m_anime.size() > 1)
		return true;
	std::list<Animation>::const_iterator it;
	for(it=m_anime.begin();it!=m_anime.end();++it)
	{
		if(it->isAnimation())
			return true;
	}
	return false;	
}

//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::onAction(LPVOID value)
{
	std::list<Unit*>::iterator it;
	for(it=m_unitChilds.begin();it!=m_unitChilds.end();++it)
	{
		(*it)->onAction(value);
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::onStart(LPVOID value)
{
	std::list<Unit*>::iterator it;
	for(it=m_unitChilds.begin();it!=m_unitChilds.end();++it)
	{
		(*it)->onStart(value);
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::onIdel(LPVOID value)
{
	std::list<Unit*>::iterator it;
	for(it=m_unitChilds.begin();it!=m_unitChilds.end();++it)
	{
		(*it)->onIdel(value);
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::onEnd(LPVOID value)
{
	std::list<Unit*>::iterator it;
	for(it=m_unitChilds.begin();it!=m_unitChilds.end();++it)
	{
		(*it)->onEnd(value);
	}
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::onRender(LPVOID value,FLOAT& x,FLOAT& y,FLOAT& z)
{
	return true;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::onRenderEnd()
{
	m_renderFlag = false;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
RECT* Unit::getViewClip(RECT* rect)
{
	if(rect)
		*rect = m_viewClip;
	return &m_viewClip;
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
void Unit::setViewClip(const RECT* rect)
{
	m_viewClip = *rect;
/*	if(m_viewClip.top < 0)
		m_viewClip.top = 0;
	if(m_viewClip.left < 0)
		m_viewClip.left = 0;
	if(m_viewClip.top >  m_viewClip.bottom)
		m_viewClip.bottom = m_viewClip.top;
	if(m_viewClip.left >  m_viewClip.right)
		m_viewClip.right = m_viewClip.left;
*/
}
//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
std::list<Unit*>* Unit::getChilds()
{
	return &m_unitChilds;
}

//-----------------------------------------------
// 
// -----  動作  -----
// 
// -----  引数  -----
// 
// ----- 戻り値 -----
// 
//-----------------------------------------------
bool Unit::getAnimationMatrix(LPCSTR frameName,NMatrix& matrix)
{
	INT flag = 0;
	NVector position,scale;
	NVector rotation;
	
	NVector position2,scale2;
	NVector rotation2;

	position.setZero();
	scale.setZero();
	rotation.setZero();

	ZeroMemory(&matrix,sizeof(NMatrix));
	std::list<Animation>::iterator it;
	std::list<Animation>::iterator it2;
	
	INT i,j,k;
	std::vector<FLOAT> weightList(m_anime.size());
	std::vector<std::list<Animation>::iterator> weightIt(m_anime.size());
	for(i=0,it=m_anime.begin();it!=m_anime.end();++it,++i)
	{
		FLOAT weight = 1.0f;
		if(it->getTimeChange())
		{
			weight = (FLOAT)it->getTimeChangeWork() / it->getTimeChange();
			if(weight > 1.0f)
				weight = 1.0f;
		}
		weightList[i] = weight;
		weightIt[i] = it;
	}
	//ブレンドウエイトの算出
	for(j=1;j<i;j++)
	{
		for(k=0;k<j;k++)
		{
			weightList[k] *= 1.0f - weightList[j]; 
		}
	}

	
	for(i=0,it=m_anime.begin();it!=m_anime.end();++it,++i)
	{
		NMatrix matirixAnime;
		Animation* anime = &*it;
		FLOAT fWeight = weightList[i];
		if(fWeight)
		{
			INT ret = anime->getAnimationKey(frameName,&matirixAnime,&position2,&scale2,&rotation2);
			if(ret == 1)
			{
				flag |= 1;
				if(fWeight == 1.0f)
				{
					matrix += matirixAnime;
					break;
				}
				else if(fWeight != 0)
					matrix += matirixAnime * fWeight;
			}
			else if(ret == 2)
			{
				flag |= 2;
				if(fWeight == 1.0f)
				{
					position += position2;
					scale += scale2;
					rotation += rotation2;
					break;
				}
				else if(fWeight != 0)
				{
					position += position2 * fWeight;
					scale += scale2 * fWeight;
					rotation += rotation2 * fWeight;
				}
			}
		}
	}
	//不要データの削除
	for(i=0;i<(INT)weightList.size();i++)
	{
		if(weightList[i] == 0)
		{
			m_anime.erase(weightIt[i]);
		}
	}
	if(flag & 2)
	{
		NMatrix matrixKey =
		{
			scale.x,0,0,0,
			0,scale.y,0,0,
			0,0,scale.x,0,
			position.x,position.y,position.z,1.0f
		};
		rotation.w *= -1;
		NMatrix rot;
		rot.setRotationQuaternion(rotation);
		matrix += rot * matrixKey;
	}
	return flag != 0;
}



//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitSprite
// 2D用スプライトユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
UnitSprite::UnitSprite()
{
	m_spriteMesh = NULL;
	setView2D(true);
	setZBuffer(false);
	setLight(false);
	m_pointStat = POINT_LEFT|POINT_TOP;
	m_centerX = 0.0f;
	m_centerY = 0.0f;
	m_partWidth = 0;
	m_partHeight = 0;
	m_partIndex = 0;
}
Texture* UnitSprite::getTexture() const
{
	if(m_spriteMesh && m_spriteMesh->getMaterial())
		return m_spriteMesh->getTexture();
	else
		return NULL;
}
INT UnitSprite::getImageWidth() const
{
	if(!getTexture())
		return 0;
	return getTexture()->getImageWidth();
}
INT UnitSprite::getImageHeight() const
{
	if(!getTexture())
		return 0;
	return getTexture()->getImageHeight();
}

bool UnitSprite::clear(DWORD color)
{
	if(!getTexture())
		return false;
	getTexture()->clear(color);
	return true;
}
bool UnitSprite::createImage(INT width,INT height)
{
	//テクスチャの作成
	Texture* texture = NEW Texture();
	if(!texture->create(width,height))
	{
		delete texture;
		return false;
	}
	//頂点の作成
	SP<Texture> t(texture);
	_createFromTexture(t);
	return true;
}

bool UnitSprite::openImage(LPCSTR fileName,bool filter)
{
	//テクスチャの作成
	Texture* texture = NEW Texture();
	if(!texture->openImage(fileName,filter))
	{
		delete texture;
		return false;
	}
	//頂点の作成
	_createFromTexture(texture);
	return true;
}
bool UnitSprite::createText(LPCSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth,bool mline)
{
	//テクスチャの作成
	Texture* texture = NEW Texture();
	if(!texture->createText(string,size,color,bcolor,limitWidth,mline))
	{
		delete texture;
		return false;
	}
	//頂点の作成
	_createFromTexture(texture);
	return true;
}
bool UnitSprite::createText(LPCWSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth,bool mline)
{
	//テクスチャの作成
	Texture* texture = NEW Texture();
	if(!texture->createText(string,size,color,bcolor,limitWidth,mline))
	{
		delete texture;
		return false;
	}
	//頂点の作成
	_createFromTexture(texture);
	return true;
}
bool UnitSprite::_createFromTexture(Texture* texture)
{
	SP<Texture> t(texture);
	return _createFromTexture(t);
}
bool UnitSprite::_createFromTexture(SP<Texture>& texture)
{
	GETVERTEX vertex;
	if(!_getPointVertex(&vertex,texture.get()))
		return false;

	FLOAT vertexSprite[] =
	{
		 vertex.fX1,vertex.fY1, 0.0f, 1.0f,1.0f,1.0f,1.0f, vertex.fTX,             vertex.fTY,
		 vertex.fX2,vertex.fY1, 0.0f, 1.0f,1.0f,1.0f,1.0f, vertex.fTX+vertex.fTWidth,vertex.fTY,
		 vertex.fX1,vertex.fY2, 0.0f, 1.0f,1.0f,1.0f,1.0f, vertex.fTX,             vertex.fTY+vertex.fTHeight,
		 vertex.fX2,vertex.fY2, 0.0f, 1.0f,1.0f,1.0f,1.0f, vertex.fTX+vertex.fTWidth,vertex.fTY+vertex.fTHeight
	};

	WORD wIndex[]={0,1,2,3,2,1};

	//メッシュの作成
	Mesh mesh;
	mesh.createLayout("BILLBOARD","BILLBOARD");
	mesh.setFShader("TCOLOR");
	mesh.setTexture(texture);
	mesh.createVertex(vertexSprite,sizeof(vertexSprite));
	mesh.createIndex(wIndex,sizeof(wIndex));

	//フレームの作成
	m_frame = SP<Frame>(NEW Frame());
	m_frame->add(&mesh);
	m_spriteMesh = m_frame->getMesh();


	RECT clipRect = {0,0,texture->getImageWidth(),texture->getImageHeight()};
	setViewClip(&clipRect);
	resetRenderFlag();
	return true;
}
bool UnitSprite::_getPointVertex(PGETVERTEX vertexSprite,Texture* textureSrc)
{
	if(!textureSrc)
		return false;

	//サイズの保存
	INT width = textureSrc->getImageWidth();
	INT height = textureSrc->getImageHeight();
	INT textureWidth = textureSrc->getTextureWidth();
	INT textureHeight = textureSrc->getTextureHeight();

	INT widthCount;
	if(m_partWidth)
		widthCount = width / m_partWidth;
	else
		widthCount = 1;

	if(m_partWidth)
		width = m_partWidth; 
	if(m_partHeight)
		height = m_partHeight; 

	INT x,y;
	x = m_partWidth * (m_partIndex%widthCount);
	y = m_partHeight * (m_partIndex/widthCount);


	INT pointStat = m_pointStat;
	FLOAT centerX = m_centerX;
	FLOAT centerY = m_centerY;

	if(m_pointStat & POINT_LEFT)
	{
		vertexSprite->fX1 = centerX;
		vertexSprite->fX2 = centerX + width;
	}
	else if(m_pointStat == POINT_RIGHT)
	{
		vertexSprite->fX1 = centerX + width;
		vertexSprite->fX2 = centerX + width*2;
	}
	else //Center
	{
		vertexSprite->fX1 = centerX - width/2;
		vertexSprite->fX2 = centerX + width/2;
	}
	if(m_pointStat & POINT_TOP)
	{
		vertexSprite->fY1 = centerY;
		vertexSprite->fY2 = centerY + height;
	}
	else if(m_pointStat & POINT_BOTTOM)
	{
		vertexSprite->fY1 = centerY;
		vertexSprite->fY2 = centerY + height;
	}
	else //Center
	{
		vertexSprite->fY1 = centerY - height/2;
		vertexSprite->fY2 = centerY + height/2;
	}
	vertexSprite->fTX = x / (FLOAT)textureWidth;
	vertexSprite->fTY = y / (FLOAT)textureHeight;
	vertexSprite->fTWidth = (FLOAT)width/textureWidth;
	vertexSprite->fTHeight = (FLOAT)height/textureHeight;

	return true;
}
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitText
// TEXTスプライトユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
UnitText::UnitText()
{
	m_color = 0xffffffff;
	m_bcolor = 0x80000000;
	m_size = 16;
}
void UnitText::setText(LPCSTR text)
{
	if(m_drawString != text)
	{
		resetRenderFlag();
		m_drawString = text;
	}
}

bool UnitText::onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z)
{
	if(isRenderFlag())
	{
		//if(getTexture())
		{
			createText(m_drawString.c_str(),m_size,m_color,m_bcolor);
			//getTexture()->clear(0);
			//getTexture()->drawOutlineText(0,0,m_drawString.c_str(),m_font,m_color,m_bcolor);
		}
	}
	return true;
}
void UnitText::setTextColor(DWORD color)
{
	resetRenderFlag();
	m_color = color;
}
void UnitText::setBackColor(DWORD color)
{
	resetRenderFlag();
	m_bcolor = color;
}
void UnitText::setFontSize(INT size)
{
	m_size = size;
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitFPS
// DirectX - FPS表示用ユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
UnitFPS::UnitFPS()
{
	//setTextureFilter(D3DTEXF_LINEAR);
	setZBuffer(false);
	//setPosW(2000);
	m_count = 0;
	m_time = 0;
	m_fps = 0;
	setFontSize(64);
	setTextColor(0xffffffff);
	setBackColor(0x80000000);
	//m_font.setBold(1000);
}
#ifdef __ANDROID__
DWORD GetTickCount()
{
	return clock() / 1000;
}
#endif

bool UnitFPS::onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z)
{
	DWORD timeCount;
	m_count++;
	timeCount = GetTickCount() - m_time;
	//setScaleX(1.0f-abs(timeCount-500)/800.0f);
	//setScaleY(1.0f-abs(timeCount-500)/800.0f);
	//setCenter(getImageWidth()/2.0f,getImageHeight()/2.0f,0);

	if(timeCount >= 1000)
	{
		INT fps;
		CHAR buff[100];
		fps = m_count*1000 / timeCount;
		if(m_fps != fps)
		{
			m_fps = fps;
			sprintf(buff,"%3d FPS",fps);
			setText(buff);
		}
		m_count = 0;
		m_time = GetTickCount();
	}
	return UnitText::onRender(world,x,y,z);
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// UnitEffect
// エフェクト用ユニット
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
UnitEffect::UnitEffect()
{
	setView2D(true);
	setZBuffer(false);
	setLight(false);
	//メッシュの作成
	Mesh mesh;
	//フレームの作成
	m_frame = SP<Frame>(NEW Frame());
	m_frame->add(&mesh);
	m_mesh = m_frame->getMesh();
}
bool UnitEffect::onRender(LPVOID world,FLOAT& x,FLOAT& y,FLOAT& z)
{
	if(isRenderFlag())
	{
		INT count = m_vect.size();
		if(count == 0)
			return true;
		FLOAT* vertex = new FLOAT[count*9*4];
		USHORT* index = new USHORT[count*6];

		std::list<NVector3>::iterator it;

		INT i;
		for(i=0,it=m_vect.begin();it!=m_vect.end();++it,++i)
		{
			NVector2 size = {(FLOAT)(rand()%2+120*3),(FLOAT)(rand()%2+120*3)}; 
			FLOAT sx = size.x * 0.5f;
			FLOAT sy = size.y * 0.5f;
			FLOAT x1 = it->x-sx;
			FLOAT y1 = it->y-sy;
			FLOAT x2 = it->x+sx;
			FLOAT y2 = it->y+sy;
			FLOAT z = it->z;//+rand()%50-50;

			FLOAT b = 0.8f;
			FLOAT r = 0.08f;
			FLOAT g = 0.08f;
			FLOAT a = 1.0f;
			FLOAT fv[] = 
			{
				x1,y1,z, r,g,b,a, 0.0f,0.0f,
				x2,y1,z, r,g,b,a, 1.0f,0.0f,
				x1,y2,z, r,g,b,a, 0.0f,1.0f,
				x2,y2,z, r,g,b,a, 1.0f,1.0f,
			};
			memcpy(&vertex[i*9*4],fv,sizeof(fv));
			index[i*6+0] = i*3;
			index[i*6+1] = i*3+1;
			index[i*6+2] = i*3+2;
			index[i*6+3] = i*3+2;
			index[i*6+4] = i*3+1;
			index[i*6+5] = i*3+3;
		}

		m_mesh->createIndex(index,count*6*sizeof(USHORT));
		m_mesh->createVertex(vertex,count*9*4*sizeof(FLOAT));
		delete[] vertex;
		delete[] index;
	}

	return true;
}
bool UnitEffect::openImage(LPCSTR fileName,bool filter)
{
	//テクスチャの作成
	Texture* texture = NEW Texture();
	if(!texture->openImage(fileName,filter))
	{
		delete texture;
		return false;
	}

	m_mesh->createLayout("BILLBOARD2","BILLBOARD");
	m_mesh->setFShader("TCOLOR");
	m_mesh->setTexture(texture);
	m_mesh->setBlendMode(1);



	return true;
}

void UnitEffect::addPoint(FLOAT x,FLOAT y,FLOAT z)
{
	NVector3 v={x,y,z};
	m_vect.push_back(v);
	if(m_vect.size()>10)
		m_vect.pop_front();
	resetRenderFlag();
}