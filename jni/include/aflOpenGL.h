#pragma once

#ifdef __ANDROID__
	#define GL_GLEXT_PROTOTYPES
	#include <GLES2/gl2.h>
	#include <GLES2/gl2ext.h>
	#define glMapBuffer glMapBufferOES
	#define glUnmapBuffer glUnmapBufferOES
	#define GL_WRITE_ONLY GL_WRITE_ONLY_OES
	#define GL_READ_ONLY GL_READ_ONLY_OES
#else
	#include <gdiplus.h>
	#include "GL/glew.h"
#endif
#include <list>
#include "afl3DBase.h"

using namespace AFL;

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

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Object
// 3Dオブジェクト基本クラス
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Object
{
	friend class GLDevice;
public:
	Object();
	virtual ~Object();
protected:
	void setLost(){m_lost = true;}
	void clearLost(){m_lost = false;}
	bool isLost(){return m_lost;}
	bool isRestore()const{return m_restore;}
	bool clearRestore(){m_restore = false;return true;}

	virtual bool onDeviceInit(){return true;}
	virtual bool onDeviceLost() = 0;
	virtual bool onDeviceRestore() = 0;
	bool m_lost;
	bool m_restore;
};
struct GLLayout
{
	String name;
	GLint count;
	GLenum type;
};
struct GLLayoutData
{
	String name;
	GLint count;
	GLenum type;
	GLint size;
	GLint stride;
	INT offset;
};

class GLInputLayout
{
public:
	void setLayout(const GLLayout* layout,INT count)
	{
		m_layoutData.resize(count);
		int i;
		
		//レイアウトサイズを計算
		int stride = 0;
		for(i=0;i<count;i++)
		{
			int size = 0;
			if(layout[i].type == GL_FLOAT || layout[i].type == GL_INT)
				size = sizeof(GLfloat);
			stride += size * layout[i].count;
		}	
		
		
		int offset = 0;
		for(i=0;i<count;i++)
		{
			GLLayoutData& data = m_layoutData[i];
			data.name = layout[i].name;
			data.count = layout[i].count;
			data.type = layout[i].type;
			data.stride = stride;
			data.size = data.count * sizeof(GLfloat);
			data.offset = offset; 
			offset += data.size;
		}		
	}
	INT getCount() const
	{
		return (INT)m_layoutData.size();
	}
	const GLLayoutData* getData() const
	{
		if(!m_layoutData.size())
			return NULL;
		return &m_layoutData[0];
	}
protected:
	std::vector<GLLayoutData> m_layoutData;
};

class GLShader;

class GLDevice
{
public:
	GLDevice();
	~GLDevice();
	#ifndef __ANDROID__
		bool init(HWND hwnd);
	#endif
	
	static SP<GLShader> getShader(LPCSTR name);
	static bool isShader(LPCSTR name);
	static bool addShader(LPCSTR name,GLenum type, const char* fileName);
	static void addObject(Object* object);
	static void delObject(Object* object);
	static bool lost();
	static bool restore();
	static void getInputMap(std::map<std::pair<String,UINT>,UINT>& map,const GLInputLayout* desc);

protected:
	#ifndef __ANDROID__
		HGLRC  m_hRC;
	#endif
	static std::map<String,SP<GLShader> > m_shaders;
	static std::list<Object*> m_listObject;
};


#ifndef __ANDROID__
class GDIP
{
public:
	GDIP();
	~GDIP();
protected:
	ULONG_PTR m_gdiplusToken;
};
class GLImage
{
public:
	GLImage();
	~GLImage();
	bool openImage(LPCSTR fileName,bool filter=true);
	bool createImage(INT width,INT height,LPVOID buff);
	void release();
	Gdiplus::BitmapData* getBuffer();
	void releaseBuffer();
	bool resize(INT width,INT height);
	Gdiplus::Graphics* GLImage::getGraphics();

	void drawText(LPCWSTR text,HFONT font,DWORD color)
	{
		Gdiplus::Graphics* g = getGraphics();
		if(!g)
			return;
	
		HDC hDC = CreateCompatibleDC(NULL);
		g->DrawString(text,(INT)wcslen(text),&Gdiplus::Font(hDC,font),
			Gdiplus::PointF(0,0),Gdiplus::StringFormat::GenericTypographic(),&Gdiplus::SolidBrush(Gdiplus::Color(color)));
		DeleteDC(hDC);
	}

protected:
	SP<Gdiplus::Graphics> m_graphics;
	Gdiplus::Bitmap* m_bitmap;
	Gdiplus::BitmapData m_data;
	static GDIP m_gdip;
};
#endif


//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// GLShader
// シェーダリソース管理
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class GLShader : public Object
{
	friend class GLShaderProgram;
public:
	GLShader();
	~GLShader();
	void release();
	void setShader(GLint shader);
	GLint getShader() const;
	bool loadShader(GLenum type, const char* shaderSrc);
	bool loadShaderFile(GLenum type, const char* fileName);

protected:
	virtual bool onDeviceLost();
	virtual bool onDeviceRestore();

	GLuint m_shader;
	String m_backupSource;
	INT m_backupType;
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// GLShaderProgram
// シェーダ制御用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class GLShaderProgram : public Object
{
public:
	GLShaderProgram();
	~GLShaderProgram();
	void release();
	GLuint getProgram();

	void attachShader(GLShader* shader);
	void detachShader(GLShader* shader);

	void bindAttribLocation(GLuint index, const GLchar* name);
	void linkProgram();
	void useProgram();
	void uniformMatrix(const GLchar* name,NMatrix* matrix,INT count=1);
	void uniformFloat(const GLchar* name,float* data,INT count=1);
	void setLayout(GLInputLayout* layout)
	{
		m_inputLayout = *layout;
	}
	GLInputLayout* getLayout()
	{
		return &m_inputLayout;
	}
protected:
	virtual bool onDeviceLost();
	virtual bool onDeviceRestore();
	GLuint m_program;
	std::list<GLShader*> m_shader;
	GLInputLayout m_inputLayout;
};



//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// RenderBuffer
// オフラインレンダリング用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class RenderBuffer
{
public:
	RenderBuffer()
	{
		m_renderBuffer = 0;
	}
	~RenderBuffer()
	{

	}
	void release()
	{
		if(m_renderBuffer)
		{
			glDeleteRenderbuffers(1,&m_renderBuffer);
			m_renderBuffer = 0;
		}
	}
	bool create(INT width,INT height)
	{
		glGenRenderbuffers( 1, &m_renderBuffer );
		glBindRenderbuffer( GL_RENDERBUFFER, m_renderBuffer );
		glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH_COMPONENT,width, height);
		return true;
	}
	operator GLuint() const
	{
		return m_renderBuffer;
	}
	INT getWidth() const
	{
		return m_width;
	}
	INT getHeight() const
	{
		return m_height;
	}
protected:
	GLuint m_renderBuffer;
	INT m_width;
	INT m_height;
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Screen
// オフラインバッファ
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
/*
class Screen
{
public:
	Screen()
	{
		m_frameBuffer = 0;
	}
	~Screen()
	{

	}
	void release()
	{
		if(m_frameBuffer)
		{
			m_renderBuffer.release();
			glDeleteFramebuffers(1,&m_frameBuffer);
			m_frameBuffer = 0;
		}
	}
	bool clear(FLOAT r=0.0f,FLOAT g=0.0f,FLOAT b=0.0f,FLOAT a=0.0f);
	bool present();
	bool createScreen(UINT width,UINT height)
	{
		release();
		glGenFramebuffers(1, &m_frameBuffer);
		glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuffer);


		glFramebufferTexture2D(GL_FRAMEBUFFER,
			GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);

		m_renderBuffer.create(width,height);

		glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_renderBuffer);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		return true;

	}
	bool setSize(UINT width,UINT height);
	//bool draw(Mesh* mesh);
	void setCamera(Camera* camera)
	{
		m_camera = camera;
	}
	INT getWidth() const
	{
		return m_renderBuffer.getWidth();
	}
	INT getHeight() const
	{
		return m_renderBuffer.getHeight();
	}
	

protected:
	Camera* m_camera;
	GLuint m_frameBuffer;
	RenderBuffer m_renderBuffer;
};
*/
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Buffer
// バッファデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Buffer : public Object
{
public:
	Buffer();
	~Buffer();
	UINT getSize() const;
	bool create(LPCVOID data,UINT size,UINT usage=GL_STATIC_DRAW);
	bool create(UINT size);
	void release();
	operator GLuint();
	LPVOID lock() const;
	void unlock() const;
protected:
	virtual bool onDeviceLost();
	virtual bool onDeviceRestore();

	GLuint m_buffer;
	LPBYTE m_backupData;
	GLint m_backupSize;
	GLint m_backupUsage;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Vertex
// 頂点データ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Vertex : public Buffer
{
public:
	Vertex();
	~Vertex();
	static void addLayout(LPCSTR name,const GLLayout* layout,INT count);
	static GLInputLayout* getLayout(LPCSTR name);
	static INT getLayoutCount(LPCSTR name);
protected:
	static std::map<String,GLInputLayout> m_layout;
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Index
// インデックスデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Index : public Buffer
{
public:
	Index();
	~Index();
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Texture
// テクスチャデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Texture : public Object
{
public:
	Texture();
	~Texture();
	void release();
	bool openImage(LPCSTR fileName,bool filter=true);
	bool create(UINT width,UINT height);
	bool createText(LPCSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth=0,bool mline=true);
	bool createText(LPCWSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth=0,bool mline=true);
	operator GLuint();
	bool clear(DWORD color);
	INT getImageHeight() const;
	INT getImageWidth() const;
	INT getTextureWidth() const;
	INT getTextureHeight() const;
	virtual bool onDeviceLost();
	virtual bool onDeviceRestore();
protected:
	GLuint m_texture;
	INT m_imageWidth;
	INT m_imageHeight;
	INT m_textureWidth;
	INT m_textureHeight;
	LPVOID m_backupData;
};

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// TextureDepth
// 深度テクスチャデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class TextureDepth : public Object
{
public:
	TextureDepth();
	~TextureDepth();
	void release();
	operator GLuint();
	bool getDepth(INT width,INT height);
protected:
	virtual bool onDeviceLost();
	virtual bool onDeviceRestore();
	GLuint m_texture;
};

typedef struct tagGetVertex
{
	FLOAT fX1,fY1,fX2,fY2;
	FLOAT fTX,fTY,fTWidth,fTHeight;
}GETVERTEX,*PGETVERTEX,*LPGETVERTEX;


struct VERTEXPT
{
	bool operator < ( const VERTEXPT& v) const
	{
		if(memcmp(data,v.data,size) < 0)
			return true;
		return false;
	}
	VERTEXPT(LPCVOID data,UINT size)
	{
		VERTEXPT::data = data;
		VERTEXPT::size = size;
	}
	LPCVOID data;
	UINT size;
};
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Mesh
// Meshデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Mesh
{
public:
	Mesh();
	~Mesh();
	bool createLayout(LPCSTR VName="PLANE",LPCSTR layoutName="PLANE");
	bool setFShader(LPCSTR name);

	GLint getVertexShader() const;
	GLint getFragmentShader() const;
	Vertex* getVertex() const;
	Index* getIndex() const;
	Texture* getTexture() const;
	UINT getStrideSize() const;
	void bindLayout();
	bool createMesh(LPCVOID data,UINT size);
	bool createVertex(LPCVOID data,UINT size);
	bool createIndex(LPCVOID data,UINT size);
	bool createVertex(UINT size);
	bool createIndex(UINT size);
	bool openTexture(LPCSTR fileName,bool filter);
	void addTexture(Texture* texture);
	void addTexture(SP<Texture>& texture);
	void setTexture(Texture* texture);
	void setTexture(SP<Texture>& texture);

	bool createText(LPCSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth=0,bool mline=true);
	

	void setMaterial(Material& material);
	Material* getMaterial();
	
	std::vector<BONEMATRIX>* getBoneMatrix();
	void setBoneMatrix(std::vector<BONEMATRIX>& matrices);
	
	NVector* getVertexRange();
	void setVertexRange(NVector3* min,NVector3* max);
	
	const GLLayoutData* getLayout() const;
	INT getLayoutCount();
	bool _createFromTexture(SP<Texture>& texture);
	bool _getPointVertex(PGETVERTEX vertexSprite,Texture* textureSrc);
	void useProgram();
	GLShaderProgram* getProgram();
	INT getTextureCount() const;
	void setBlendMode(INT mode);
	INT getBlendMode() const;
	bool isShadow()const{return m_shadow;}
	void setShadow(bool flag){m_shadow = flag;}
protected:
	SP<GLShaderProgram> m_program;
	SP<GLShader> m_vertexShader;
	SP<GLShader> m_fragmentShader;
	std::list<SP<Texture> > m_texture;
	SP<Vertex> m_vertex;
	SP<Index> m_index;
	UINT m_strideSize;
	Material m_material;
	std::vector<BONEMATRIX> m_boneMatrices;
	NVector m_range[2];
	INT m_blendMode;
	bool m_shadow;
};
class Unit;
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Frame
// Frameデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
class Frame
{
public:
	Frame();
	NMatrix getMatrix() const;
	void setName(LPCSTR name);
	void add(Frame* frame);
	void add(Mesh* mesh);
	void setMatrix(NMatrix* matrix);
	INT getFrameCount();
	INT getMeshCount();
	INT getAllFrameCount();
	INT getAllMeshCount();
	Mesh* getMesh(){return m_meshes.size()?&m_meshes.front():NULL;}
	bool createShadow();
	void createBoundingBox();
	void getBoundingBox(Unit* unit,NMatrix* pTopNMatrix,NMatrix* pNMatrix,NVector* vect);
	void getBoundingBox(NVector* vect);
	void setShader(bool flag);
	std::list<Frame>& getFrameChilds();
	std::list<Mesh>& getMeshes();
	LPCSTR getFrameName() const;
protected:
	NMatrix m_matrix;
	std::list<Mesh> m_meshes;
	std::list<Frame> m_frameChilds;
	std::string m_frameName;
	NVector m_bounding[2];
	NVector m_boundingBox[8];
};


