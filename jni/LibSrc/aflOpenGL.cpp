#ifndef __ANDROID__
	#include <windows.h>
	#include "aflWinTool.h"
#else
	#include "AndroidApp.h"
	#include <android/log.h>
#endif
#include <stdio.h>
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
//----------------------------------------------------

#ifdef __ANDROID__
GLDevice::GLDevice()
{
}

GLDevice::~GLDevice()
{
}
#endif

std::map<String,SP<GLShader> > GLDevice::m_shaders;

SP<GLShader> GLDevice::getShader(LPCSTR name)
{
	return m_shaders[name];
}
bool GLDevice::isShader(LPCSTR name)
{
	std::map<String,SP<GLShader> >::const_iterator it = m_shaders.find(name);
	return it != m_shaders.end();
}
bool GLDevice::addShader(LPCSTR name,GLenum type, const char* fileName)
{
	SP<GLShader> shader = new GLShader;
	if(!shader->loadShaderFile(type,fileName))
		return false;
	m_shaders[name] = shader;
	return true;
}
std::list<Object*> GLDevice::m_listObject;

void GLDevice::addObject(Object* object)
{
	m_listObject.push_back(object);
}
void GLDevice::delObject(Object* object)
{
	if(m_listObject.size())
		m_listObject.remove(object);
}
bool GLDevice::lost()
{
	//ロスト通知
	std::list<Object*>::iterator it;
	for(it=m_listObject.begin();it!=m_listObject.end();++it)
	{
		(*it)->setLost();
		(*it)->onDeviceLost();
	}
	//m_shaders.clear();
	return true;
}
bool GLDevice::restore()
{
	std::list<Object*>::iterator it;
	for(it=m_listObject.begin();it!=m_listObject.end();++it)
	{
		if((*it)->isLost())
			(*it)->onDeviceRestore();
	}
	return true;
}
void GLDevice::getInputMap(std::map<std::pair<String,UINT>,UINT>& map,const GLInputLayout* desc)
{
	int i;
	UINT size = 0;
	INT count = desc->getCount();
	const GLLayoutData* data = desc->getData();
	for(i=0;i<count;i++)
	{
		map[std::pair<String,UINT>(data[i].name,0)] = size;
		size += data[i].count * sizeof(float);
	}
}

#ifndef __ANDROID__
GLDevice::GLDevice()
{
	m_hRC = NULL;
}
GLDevice::~GLDevice()
{
	m_listObject.clear();
	if(m_hRC)
	{
		wglMakeCurrent(NULL,NULL);
		wglDeleteContext(m_hRC);
	}
}

bool GLDevice::init(HWND hwnd)
{
	PIXELFORMATDESCRIPTOR pfd;
	memset(&pfd, 0, sizeof(PIXELFORMATDESCRIPTOR));

	pfd.nSize      = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion   = 1;
	pfd.dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_SUPPORT_COMPOSITION | PFD_DOUBLEBUFFER;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = 32;
	pfd.cAlphaBits = 8;
	pfd.cStencilBits = 8;
	pfd.cDepthBits = 24;
	pfd.iLayerType = PFD_MAIN_PLANE;

	HDC hDC = GetDC(hwnd);
	GLuint iPixelFormat = ChoosePixelFormat( hDC, &pfd );

	PIXELFORMATDESCRIPTOR bestMatch_pfd;
	DescribePixelFormat( hDC, iPixelFormat, sizeof(pfd), &bestMatch_pfd );
	SetPixelFormat( hDC, iPixelFormat, &pfd);

	m_hRC = wglCreateContext( hDC );
	wglMakeCurrent( hDC,m_hRC );

	glewInit();
	const GLubyte* v = glGetString(GL_VERSION);


	return true;
}



#pragma comment (lib, "gdiplus.lib")

GDIP::GDIP()
{
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, NULL);
}
GDIP::~GDIP()
{
	Gdiplus::GdiplusShutdown(m_gdiplusToken);
}
GDIP GLImage::m_gdip;

GLImage::GLImage()
{
	m_bitmap = NULL;
}
GLImage::~GLImage()
{
	release();

}
Gdiplus::Graphics* GLImage::getGraphics()
{
	return m_graphics.get();
}
bool GLImage::createImage(INT width,INT height,LPVOID buff)
{
	release();
	m_bitmap = new Gdiplus::Bitmap(width,height,width*4,PixelFormat32bppARGB,(BYTE*)buff);
	if(!m_bitmap)
		return false;
	m_graphics = new Gdiplus::Graphics(m_bitmap);
	m_graphics->SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
	m_graphics->SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit);

	return true;
}

bool GLImage::openImage(LPCSTR fileName,bool filter)
{
	m_bitmap = Gdiplus::Bitmap::FromFile(UCS2(fileName),PixelFormat32bppARGB);
	if(!m_bitmap)
		return false;
	return true;
}
void GLImage::release()
{
	if(m_bitmap)
	{
		delete m_bitmap;
		m_bitmap = NULL;
	}
}
Gdiplus::BitmapData* GLImage::getBuffer()
{
	m_bitmap->LockBits(NULL,Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &m_data);
	return &m_data;
}
void GLImage::releaseBuffer()
{
	m_bitmap->UnlockBits(&m_data);
}
bool GLImage::resize(INT width,INT height)
{
	Gdiplus::Bitmap* bitmap = new Gdiplus::Bitmap( width, height,PixelFormat32bppPARGB );
	if(!bitmap)
		return false;
	Gdiplus::Graphics* g = Gdiplus::Graphics::FromImage(bitmap);

	g->DrawImage (m_bitmap,0, 0, width, height);
	delete g;
	releaseBuffer();

	m_bitmap = bitmap;

	return true;
}

#endif
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Object
// 3Dオブジェクト基本クラス
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
Object::Object()
{
	m_lost = false;;
	m_restore = false;;
	GLDevice::addObject(this);
}
Object::~Object()
{
	GLDevice::delObject(this);
}
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// GLShader
// シェーダリソース管理
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

GLShader::GLShader()
{
	m_shader = 0;
}
GLShader::~GLShader()
{
	release();
}
void GLShader::release()
{
	if(m_shader)
	{
		glDeleteShader(m_shader);
		m_shader = 0;
	}
}
void GLShader::setShader(GLint shader)
{
	release();
	m_shader = shader;
}
GLint GLShader::getShader() const
{
	return m_shader;
}

//シェーダーをロードする関数
bool GLShader::loadShader(GLenum type, const char* shaderSrc)
{
	m_backupSource = shaderSrc;
	m_backupType = type;
	m_lost = true;
	return true;
}
bool GLShader::loadShaderFile(GLenum type, const char* fileName)
{
#ifndef __ANDROID__
	FILE* pFile = fopen(fileName,"rb");
	if(!pFile)
		return NULL;

	int length;
	fseek(pFile,0,SEEK_END);
	length = ftell(pFile);
	fseek(pFile,0,SEEK_SET);

	LPBYTE fileData = new BYTE[length+1];
	fread(fileData,length,1,pFile);
	fclose(pFile);
	fileData[length] = 0;
#else
	char* fileData = AndroidApp::readFile(fileName);
#endif

	bool ret = loadShader(type,(const char*)fileData);

	delete[] fileData;
	if(!ret)
	{
		#ifndef __ANDROID__
			OutputDebugStringA(fileName);
		#endif
		return false;
	}
	return true;
}
bool GLShader::onDeviceLost()
{
	release();
	return true;
}
bool GLShader::onDeviceRestore()
{
	release();
	if(!m_backupSource.size())
		return false;

	//シェーダーオブジェクト
	GLuint shader = 0;
	//シェーダーオブジェクトを作成する
	shader = glCreateShader(m_backupType);
	if(shader == 0)
		return false;

	//シェーダーソースをロードする
	LPCSTR src = m_backupSource.c_str();
	glShaderSource(shader, 1, &src, (const int*)0);
	//シェーダーをコンパイルする
	glCompileShader(shader);


	GLint compiled;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
	if(compiled == GL_FALSE)
	{
		int length;
		//glGetShaderiv( shader, GL_INFO_LOG_LENGTH, &length );
		length = 512;
		// エラーログを取得
		char* log = new char[ length ];
		glGetShaderInfoLog( shader, length, NULL, log );
		#ifdef __ANDROID__
			__android_log_print( ANDROID_LOG_FATAL,"SHADER","%d %s\n",length,log);
		#else
			OutputDebugStringA(log);
		#endif
		delete[] log;
		glDeleteShader(shader);
		return false;
	}
	m_shader = shader;
	clearLost();
	return true;
}
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// GLShaderPrrogam
// シェーダ制御用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
GLShaderProgram::GLShaderProgram()
{
	m_program = 0;
}
GLShaderProgram::~GLShaderProgram()
{
	release();
}
void GLShaderProgram::release()
{
	if(m_program)
	{
		glDeleteProgram(m_program);
		m_program = 0;
	}
}
GLuint GLShaderProgram::getProgram()
{
	if(isLost())
	{
		release();
		clearLost();
	}
	if(!m_program)
	{
		m_program = glCreateProgram();
		std::list<GLShader*>::iterator it;
		for(it=m_shader.begin();it!=m_shader.end();++it)
		{
			glAttachShader(getProgram(),(*it)->getShader());
		}

		//GLint m_strideSize = m_inputLayout.getData()[0].stride;

		//m_program->attachShader(m_vertexShader.get());

		const GLLayoutData* layout = m_inputLayout.getData();
		int count = m_inputLayout.getCount();
		int i;
		for(i=0;i<count;i++)
		{
			bindAttribLocation(i,layout[i].name);
		}
		linkProgram();
	}
	return m_program;
}

void GLShaderProgram::attachShader(GLShader* shader)
{
	m_shader.push_back(shader);
	setLost();
}
void GLShaderProgram::detachShader(GLShader* shader)
{
	m_shader.remove(shader);
	setLost();
}
void GLShaderProgram::bindAttribLocation(GLuint index, const GLchar* name)
{
	glBindAttribLocation(getProgram(),index,name);
}
void GLShaderProgram::linkProgram()
{
	glLinkProgram(getProgram());
}
void GLShaderProgram::useProgram()
{
	glUseProgram(getProgram());
}
void GLShaderProgram::uniformMatrix(const GLchar* name,NMatrix* matrix,INT count)
{
	GLint nMtxLoc = glGetUniformLocation( getProgram(), name );
	if(nMtxLoc > -1)
		glUniformMatrix4fv(nMtxLoc, count, GL_FALSE, (FLOAT*)matrix);
}
void GLShaderProgram::uniformFloat(const GLchar* name,float* data,INT count)
{
	GLint nMtxLoc = glGetUniformLocation( getProgram(), name );
	if(nMtxLoc > -1)
		glUniform1fv(nMtxLoc, count, (FLOAT*)data);
}
bool GLShaderProgram::onDeviceLost()
{
	release();
	return true;
}
bool GLShaderProgram::onDeviceRestore()
{
	clearLost();
	return true;
}


//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Buffer
// バッファデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
Buffer::Buffer()
{
	m_backupData = NULL;
	m_buffer = 0;
}
Buffer::~Buffer()
{
	release();
	if(m_backupData)
		delete[] m_backupData;
}

LPVOID Buffer::lock() const
{
	if(!m_buffer)
		return NULL;
	return glMapBuffer(m_buffer,GL_WRITE_ONLY);
}
void Buffer::unlock() const
{
	glUnmapBuffer(m_buffer);
}

UINT Buffer::getSize() const
{
	if(!m_buffer)
		return 0;
	GLint size = 0;
	GLint backup;
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&backup);
	glBindBuffer(GL_ARRAY_BUFFER, m_buffer);
	glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);
	glBindBuffer(GL_ARRAY_BUFFER,backup);
	return size;
}

bool Buffer::create(LPCVOID data,UINT size,UINT usage)
{
	if(m_backupData)
	{
		delete[] m_backupData;
	}
	m_backupData = new BYTE[size];
	memcpy(m_backupData,data,size);
	m_backupSize = size;
	m_backupUsage = usage;

	setLost();
	return true;
}
bool Buffer::create(UINT size)
{
	//リソースの解放
	release();

	GLint backup;
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&backup);

	//バッファの確保
	glGenBuffers(1, &m_buffer);
	glBindBuffer(GL_ARRAY_BUFFER, m_buffer);
	glBufferData(GL_ARRAY_BUFFER, size, NULL, GL_STREAM_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER,backup);
	if(m_buffer)
		return true;
	return false;
}
void Buffer::release()
{
	if(m_buffer)
	{
		glDeleteBuffers(1,&m_buffer);
		m_buffer = 0;
	}
}
Buffer::operator GLuint()
{
	if(!m_buffer && m_backupData)
	{
		//バッファの確保
		glGenBuffers(1, &m_buffer);
		glBindBuffer(GL_ARRAY_BUFFER, m_buffer);
		glBufferData(GL_ARRAY_BUFFER, m_backupSize, m_backupData, GL_STATIC_DRAW);
	}
	return m_buffer;
}
bool Buffer::onDeviceLost()
{
	if(m_buffer)
	{
		release();
	}
	return true;
}
bool Buffer::onDeviceRestore()
{
	clearLost();
	return true;
}
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Vertex
// 頂点データ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
Vertex::Vertex()
{
}
Vertex::~Vertex()
{
}
void Vertex::addLayout(LPCSTR name,const GLLayout* layout,INT count)
{
	m_layout[name].setLayout(layout,count);
}
GLInputLayout* Vertex::getLayout(LPCSTR name)
{
	std::map<String,GLInputLayout>::iterator it = m_layout.find(name);
	if(it == m_layout.end())
		return NULL;
	return &it->second;
}
INT Vertex::getLayoutCount(LPCSTR name)
{
	return m_layout[name].getCount();
}
std::map<String,GLInputLayout> Vertex::m_layout;

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Index
// インデックスデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
Index::Index()
{
}
Index::~Index()
{
}
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Texture
// テクスチャデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
Texture::Texture()
{
	m_texture = 0;
	m_backupData = NULL;
}
Texture::~Texture()
{
	release();
	if(m_backupData)
		delete[] (char*)m_backupData;
}
void Texture::release()
{
	if(m_texture)
	{
		glDeleteTextures(1,&m_texture);
		m_texture = 0;
	}
}
INT getB2(INT value)
{
	int i;
	int c = 0;
	INT v = value;
	for(i=0;v;i++)
	{
		if(v&1)
			c++;
		v >>= 1;
	}
	return 1<<(i+(c>1?0:-1));
}
#ifdef __ANDROID__
bool Texture::openImage(LPCSTR fileName,bool filter)
{
	if(m_backupData)
	{
		delete[] (char*)m_backupData;
		m_backupData = NULL;
	}

	SIZE size;
	if(!AndroidApp::getImageSize(fileName,&size))
		return false;

	GLuint textureWidth = getB2(size.cx);
	GLuint textureHeight = getB2(size.cy);
	__android_log_print( ANDROID_LOG_FATAL,"Image","%d,%d\n",textureWidth,textureHeight);

	int length = textureWidth*textureHeight*4;
	char* data = new char[length];
	if(!AndroidApp::openImage(fileName,data,textureWidth,textureHeight,filter))
	{
		return false;
	}

	m_backupData = data;
	m_imageWidth = size.cx;
	m_imageHeight = size.cy;
	m_textureWidth = textureWidth;
	m_textureHeight = textureHeight;
	//リソースロスト通知
	setLost();

	return true;
}
#else
bool Texture::openImage(LPCSTR fileName,bool filter)
{
	GLImage image;
	if(!image.openImage(fileName))
		return false;

	Gdiplus::BitmapData* data = image.getBuffer();
	m_imageWidth = data->Width;
	m_imageHeight = data->Height;

	GLuint textureWidth = getB2(data->Width);
	GLuint textureHeight = getB2(data->Height);

	if(data->Width != textureWidth || data->Height != textureHeight)
	{
		image.releaseBuffer();
		image.resize(textureWidth,textureHeight);
		data = image.getBuffer();
	}

	LPBYTE p = (LPBYTE)data->Scan0;
	UINT i,j;
	for(j=0;j<textureHeight;j++)
	{
		for(i=0;i<textureWidth;i++)
		{
			BYTE b = p[i*4+0];
			p[i*4+0] = p[i*4+2];
			p[i*4+2] = b;
		}
		p += data->Stride;
	}

	//イメージデータの保存
	if(m_backupData)
		delete[] (char*)m_backupData;
	INT length = textureHeight*textureWidth*4;
	m_backupData = new BYTE[length];
	memcpy(m_backupData,data->Scan0,length);
	m_textureWidth = textureWidth;
	m_textureHeight = textureHeight;

	setLost();
	return true;
}
#endif
bool Texture::create(UINT width,UINT height)
{
	release();
	glGenTextures( 1, &m_texture );
	glBindTexture( GL_TEXTURE_2D, m_texture );

	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);

	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB,width,height, 0,GL_RGBA, GL_UNSIGNED_BYTE,NULL );

	m_textureWidth = width;
	m_textureHeight = height;
	return true;
}
Texture::operator GLuint()
{
	if(!m_texture && m_backupData)
	{
		glGenTextures( 1, &m_texture );
		glBindTexture( GL_TEXTURE_2D, m_texture );
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA,m_textureWidth,m_textureHeight, 0,GL_RGBA, GL_UNSIGNED_BYTE,m_backupData);
	}
	return m_texture;
}
bool Texture::createText(LPCSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth,bool mline)
{
	return createText(UCS2(string),size,color,bcolor,limitWidth,mline);
}
bool Texture::createText(LPCWSTR string,INT size,DWORD color,DWORD bcolor,INT limitWidth,bool mline)
{
	//フォントサイズの取得
	INT imageSize[2];
#ifdef __ANDROID__
	AndroidApp::getFontSize(imageSize,string,size,limitWidth,mline);
#else
	WINDOWS::Font font;
	font.setSize(size);
	font.getFontSize((LPSIZE)&imageSize,string,-1,limitWidth,mline);
#endif
	if(!imageSize[0] || !imageSize[1])
		return false;

	//テクスチャサイズを2のべき乗に
	GLuint textureWidth = getB2(imageSize[0]);
	GLuint textureHeight = getB2(imageSize[1]);

	//バッファサイズ
	int length = textureWidth*textureHeight*4;
	char* data = new char[length];
	ZeroMemory(data,length);
	//フォントイメージの取得
#ifdef __ANDROID__
	AndroidApp::getFontImage(data,textureWidth,textureHeight,string,size,color,bcolor,limitWidth,mline);
#else
	GLImage image;
	image.createImage(textureWidth,textureHeight,data);
	image.drawText(string,font,color);
#endif

	//サイズの保存
	m_imageWidth = imageSize[0];
	m_imageHeight = imageSize[1];
	m_textureWidth = textureWidth;
	m_textureHeight = textureHeight;


	//イメージデータの保存
	if(m_backupData)
		delete[] (char*)m_backupData;
	m_backupData = data;

	setLost();
	return true;
}

bool Texture::clear(DWORD color)
{
	return true;
}
INT Texture::getImageHeight() const
{
	return m_imageHeight;
}
INT Texture::getImageWidth() const
{
	return m_imageWidth;
}
INT Texture::getTextureWidth() const
{
	return m_textureWidth;
}
INT Texture::getTextureHeight() const
{
	return m_textureHeight;
}
bool Texture::onDeviceLost()
{
	if(m_texture)
	{
		release();
	}
	return true;
}
bool Texture::onDeviceRestore()
{
	release();

	clearLost();
	return true;
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// TextureDepth
// 深度テクスチャデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
TextureDepth::TextureDepth()
{
	m_texture = 0;
}
TextureDepth::~TextureDepth()
{
	release();
}
void TextureDepth::release()
{
	if(m_texture)
	{
		glDeleteTextures(1,&m_texture);
		m_texture = 0;
	}
}
bool TextureDepth::onDeviceLost()
{
	release();
	return true;
}
bool TextureDepth::onDeviceRestore()
{
	release();
	clearLost();
	return true;
}
TextureDepth::operator GLuint()
{
	if(!m_texture)
	{
		glGenTextures( 1, &m_texture );
		glBindTexture( GL_TEXTURE_2D, m_texture);
		//glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP );
		//glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	//	glTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, 1024, 1024,
	//				  0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, NULL);
	}
	return m_texture;
}

bool TextureDepth::getDepth(INT width,INT height)
{
	glBindTexture( GL_TEXTURE_2D, *this );
	glCopyTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,0, 0, width, height,0 );
	return true;
}
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Mesh
// Meshデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
Mesh::Mesh()
{
	m_blendMode = 0;
	m_strideSize = 0;
	m_shadow = false;
	m_program = new GLShaderProgram();
}
Mesh::~Mesh()
{
}
bool Mesh::createLayout(LPCSTR VName,LPCSTR layoutName)
{
	SP<GLShader> shader = GLDevice::getShader(VName);
	if(!shader.get())
		return false;


	if(m_vertexShader.get())
		m_program->detachShader(m_vertexShader.get());

	m_vertexShader = shader;
	m_program->attachShader(m_vertexShader.get());

	GLInputLayout* inputLayout = Vertex::getLayout(layoutName);
	if(!inputLayout)
		return false;

	m_program->setLayout(inputLayout);
	m_strideSize = inputLayout->getData()[0].stride;


	return true;
}
bool Mesh::createMesh(LPCVOID data,UINT size)
{
	INT i;
	INT count = size / m_strideSize;
	LPCBYTE adr = (LPCBYTE)data;

	std::vector<USHORT> convertIndex;
	convertIndex.reserve(count);
	std::map<VERTEXPT,USHORT>::iterator itMap;
	std::map<VERTEXPT,USHORT> dataMap;

	//頂点データから最適なインデックスを作成
	USHORT index = 0;
	for(i=0;i<count;i++)
	{
		VERTEXPT vpt(adr+m_strideSize*i,m_strideSize);
		itMap = dataMap.find(vpt);
		if(itMap != dataMap.end())
			index = (*itMap).second;
		else
		{
			index = dataMap.size();
			dataMap[vpt] = index;
		}
		convertIndex.push_back(index);
	}

	UINT vertexCount = dataMap.size();
	LPBYTE vertexNew = NEW BYTE[vertexCount*m_strideSize];
	for(itMap=dataMap.begin();itMap!=dataMap.end();++itMap)
	{
		INT index = itMap->second;
		const VERTEXPT* vpt = &itMap->first;
		memcpy(vertexNew+m_strideSize*index,vpt->data,vpt->size);
	}
	m_index = NEW Index;
	m_index->create(&convertIndex[0],convertIndex.size()*sizeof(USHORT));
	m_vertex = NEW Vertex;
	m_vertex->create(vertexNew,vertexCount*m_strideSize);
	//bindLayout();
	delete[] vertexNew;



	return true;
}
void Mesh::bindLayout()
{
	if(getVertex())
	{
		//レイアウトの取得
		const GLLayoutData* layout = getLayout();
		int count = getLayoutCount();
		int i;
		glBindBuffer(GL_ARRAY_BUFFER, *getVertex());
		for(i=0;i<count;i++)
		{
			glEnableVertexAttribArray(i);
			glVertexAttribPointer(i, layout[i].count, layout[i].type, GL_FALSE, layout[i].stride, (LPBYTE)layout[i].offset);
		}
		for(;i<16;i++)
			glDisableVertexAttribArray(i);
	}
}
bool Mesh::setFShader(LPCSTR name)
{
	if(m_fragmentShader.get())
		m_program->detachShader(m_fragmentShader.get());

	m_fragmentShader = GLDevice::getShader(name);
	m_program->attachShader(m_fragmentShader.get());
	return true;
}

GLint Mesh::getVertexShader() const
{
	return m_vertexShader->getShader();
}
GLint Mesh::getFragmentShader() const
{
	return m_fragmentShader->getShader();
}
Vertex* Mesh::getVertex() const
{
	return m_vertex.get();
}
Index* Mesh::getIndex() const
{
	return m_index.get();
}
Texture* Mesh::getTexture() const
{
	if(m_texture.size())
		return m_texture.front().get();
	return NULL;
}

bool Mesh::createVertex(LPCVOID data,UINT size)
{
	m_vertex = new Vertex;
	bool ret = m_vertex->create(data,size);
	return ret;
}
bool Mesh::createIndex(LPCVOID data,UINT size)
{
	m_index = new Index;
	return m_index->create(data,size);
}

bool Mesh::openTexture(LPCSTR fileName,bool filter)
{
	Texture* texture = new Texture();
	if(!texture->openImage(fileName,filter))
	{
		delete texture;
		return false;
	}
	setTexture(texture);
	_createFromTexture(m_texture.front());
	return true;
}
void Mesh::addTexture(Texture* texture)
{
	m_texture.push_back(texture);
}
void Mesh::addTexture(SP<Texture>& texture)
{
	m_texture.push_back(texture);
}
void Mesh::setTexture(Texture* texture)
{
	m_texture.clear();
	m_texture.push_back(texture);
}
void Mesh::setTexture(SP<Texture>& texture)
{
	m_texture.clear();
	m_texture.push_back(texture);
}

void Mesh::setMaterial(Material& material)
{
	m_material = material;
}
Material* Mesh::getMaterial()
{
	return &m_material;
}
void Mesh::setBoneMatrix(std::vector<BONEMATRIX>& matrices)
{
	m_boneMatrices = matrices;
}
std::vector<BONEMATRIX>*  Mesh::getBoneMatrix()
{
	return &m_boneMatrices;
}
UINT Mesh::getStrideSize() const
{
	return m_strideSize;
}
NVector* Mesh::getVertexRange()
{
	return m_range;
}
void Mesh::setVertexRange(NVector3* min,NVector3* max)
{
	m_range[0] = *min;
	m_range[1] = *max;
}

const GLLayoutData* Mesh::getLayout() const
{
	return m_program->getLayout()->getData();
}
INT Mesh::getLayoutCount()
{
	return m_program->getLayout()->getCount();  
}
void Mesh::useProgram()
{
	m_program->useProgram();
}
GLShaderProgram* Mesh::getProgram()
{
	return m_program.get();
}
INT Mesh::getTextureCount() const
{
	return m_texture.size();
}
void Mesh::setBlendMode(INT mode)
{
	m_blendMode = mode;
}
INT Mesh::getBlendMode() const
{
	return m_blendMode;
}
bool Mesh::_createFromTexture(SP<Texture>& texture)
{
	GETVERTEX vertex;
	if(!_getPointVertex(&vertex,texture.get()))
		return false;

	FLOAT vertexSprite[] =
	{
		 vertex.fX1,vertex.fY1, 0.0f, 0,0,-1, 1.0f,1.0f,1.0f,1.0f, vertex.fTX,             vertex.fTY,
		 vertex.fX2,vertex.fY1, 0.0f, 0,0,-1, 1.0f,1.0f,1.0f,1.0f, vertex.fTX+vertex.fTWidth,vertex.fTY,
		 vertex.fX1,vertex.fY2, 0.0f, 0,0,-1, 1.0f,1.0f,1.0f,1.0f, vertex.fTX,             vertex.fTY+vertex.fTHeight,
		 vertex.fX2,vertex.fY2, 0.0f, 0,0,-1, 1.0f,1.0f,1.0f,1.0f, vertex.fTX+vertex.fTWidth,vertex.fTY+vertex.fTHeight
	};

	GLushort index[]={0,1,2,3,2,1};

	//メッシュの作成
	createLayout("BILLBOARD","PLANE");
	setFShader("TCOLOR");
	createVertex(vertexSprite,sizeof(vertexSprite));
	createIndex(index,sizeof(index));

	return true;
}
bool Mesh::_getPointVertex(PGETVERTEX vertexSprite,Texture* textureSrc)
{
	if(!textureSrc)
		return false;

	//サイズの保存
	INT width = textureSrc->getImageWidth();
	INT height = textureSrc->getImageHeight();
	INT textureWidth = textureSrc->getTextureWidth();
	INT textureHeight = textureSrc->getTextureHeight();

	INT x=0;
	INT y=0;


	vertexSprite->fX1 = 0.0f;
	vertexSprite->fX2 = (FLOAT)width;
	vertexSprite->fY1 = 0.0f;
	vertexSprite->fY2 = (FLOAT)height;

	vertexSprite->fTX = x / (FLOAT)textureWidth;
	vertexSprite->fTY = y / (FLOAT)textureHeight;
	vertexSprite->fTWidth = (FLOAT)width/textureWidth;
	vertexSprite->fTHeight = (FLOAT)height/textureHeight;

	return true;
}
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Frame
// Frameデータ管理用
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
Frame::Frame()
{
	m_matrix.setIdentity();
}
NMatrix Frame::getMatrix() const
{
	return m_matrix;
}

void Frame::setName(LPCSTR name)
{
	m_frameName = name;
}
void Frame::add(Frame* frame)
{
	m_frameChilds.push_back(*frame);
}
void Frame::add(Mesh* mesh)
{
	m_meshes.push_back(*mesh);
}
void Frame::setMatrix(NMatrix* matrix)
{
	m_matrix = *matrix;
}
INT Frame::getFrameCount()
{
	return (INT)m_frameChilds.size();
}
INT Frame::getMeshCount()
{
	return (INT)m_meshes.size();
}
INT Frame::getAllFrameCount()
{
	INT iCount = 0;
	std::list<Frame>::iterator it;
	for(it=m_frameChilds.begin();it!=m_frameChilds.end();++it)
	{
		iCount += (*it).getAllFrameCount();
	}
	iCount += getFrameCount();
	return iCount;
}
INT Frame::getAllMeshCount()
{
	INT iCount = 0;
	std::list<Frame>::iterator it;
	for(it=m_frameChilds.begin();it!=m_frameChilds.end();++it)
	{
		iCount += (*it).getAllMeshCount();
	}
	iCount += getMeshCount();
	return iCount;
}

void Frame::createBoundingBox()
{

	std::list<Frame>::iterator itFrame;
	for(itFrame=m_frameChilds.begin();itFrame!=m_frameChilds.end();++itFrame)
	{
		itFrame->createBoundingBox();
	}

	if(m_meshes.size())
	{
		NVector vect[2];
		std::list<Mesh>::iterator itMesh;
		itMesh = m_meshes.begin();
		vect[0] = itMesh->getVertexRange()[0];
		vect[1] = itMesh->getVertexRange()[1];

		for(;itMesh!=m_meshes.end();++itMesh)
		{
			NVector v[2] = {itMesh->getVertexRange()[0],itMesh->getVertexRange()[1]};
			vect[0] = vect[0].minimum(v[0]);
			vect[1] = vect[1].maximum(v[1]);
		}

		m_bounding[0] = vect[0];
		m_bounding[1] = vect[1];
	}
	else
	{
		ZeroMemory(m_bounding,sizeof(m_bounding));
	}

	NVector vectBox[8] =
	{
		m_bounding[0].x,m_bounding[0].y,m_bounding[0].z,
		m_bounding[0].x,m_bounding[0].y,m_bounding[1].z,
		m_bounding[0].x,m_bounding[1].y,m_bounding[0].z,
		m_bounding[1].x,m_bounding[0].y,m_bounding[0].z,
		m_bounding[1].x,m_bounding[1].y,m_bounding[0].z,
		m_bounding[0].x,m_bounding[1].y,m_bounding[1].z,
		m_bounding[1].x,m_bounding[0].y,m_bounding[1].z,
		m_bounding[1].x,m_bounding[1].y,m_bounding[1].z,
	};
	memcpy(m_boundingBox,vectBox,sizeof(NVector)*8);
}

void Frame::getBoundingBox(Unit* unit,NMatrix* pTopMatrix,NMatrix* pMatrix,NVector* vect)
{
	NMatrix matrix,matAnimation;

	if(unit->getAnimationMatrix(getFrameName(),matAnimation))
		matrix = matAnimation * *pMatrix;
	else
		matrix = (NMatrix)m_matrix * *pMatrix;

	std::list<Frame>::iterator itFrame;
	for(itFrame=m_frameChilds.begin();itFrame!=m_frameChilds.end();++itFrame)
	{
		itFrame->getBoundingBox(unit,pTopMatrix,&matrix,vect);
	}

	if(m_meshes.size() == 0)
		return;

	//m_matrixCache = matrix * *pTopMatrix;
	NMatrix matrixCache = matrix * *pTopMatrix;

	INT i;
	for(i=0;i<8;i++)
	{
		NVector vectSrc;
		vectSrc = m_boundingBox[i].transformCoord(matrixCache);
		vect[0] = vect[0].minimum(vectSrc);
		vect[1] = vect[1].maximum(vectSrc);
	}

}

/*
void Frame::getBoundingBox(AFL::Vector* vect)
{
	std::list<Frame>::iterator itFrame;
	for(itFrame=m_frameChilds.begin();itFrame!=m_frameChilds.end();++itFrame)
	{
		itFrame->getBoundingBox(vect);
	}

	if(m_meshes.size() == 0)
		return;

	INT i;
	for(i=0;i<8;i++)
	{
		NMatrix matrix;//キャッシュ
		NVector vectSrc = NVector3TransformCoord(m_boundingBox[i],matrix);

		vect[0] = NVectorMin(vect[0],vectSrc);
		vect[1] = NVectorMax(vect[1],vectSrc);
	}

}
*/
std::list<Frame>& Frame::getFrameChilds()
{
	return m_frameChilds;
}
std::list<Mesh>& Frame::getMeshes()
{
	return m_meshes;
}
LPCSTR Frame::getFrameName() const
{
	return m_frameName.c_str();
}
