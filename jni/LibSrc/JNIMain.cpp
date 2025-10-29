#include <android/log.h>

#define FUNC(name) Java_to_pns_Grp_##name


#include "AndroidApp.h"
#include "aflOpenGL.h"
#include "aflInput.h"
#include "NMain.h"

//Main _g_main;
Main* g_main;
AFL::Input m_input;

extern "C" void FUNC(onNdkInit)(JNIEnv* env, jobject obj)
{
	__android_log_print( ANDROID_LOG_FATAL,"Surace","Init:%d\n",(int)pthread_self());
	AndroidApp::init(env,obj);
}


extern "C" void FUNC(onNdkSurfaceCreated)(JNIEnv* env, jobject obj)
{
	__android_log_print( ANDROID_LOG_FATAL,"Surace","Create:%d\n",(int)pthread_self());
	AndroidApp::init(env,obj);
	if(!g_main)
	{
		g_main = new Main();
		g_main->setInput(&m_input);
		g_main->init();
	}
	else
	{
		g_main->restore();
	}
}
extern "C" void FUNC(onNdkSurfaceRelease)(JNIEnv* env, jobject obj)
{
	AndroidApp::init(env,obj);
	if(g_main)
	{
		g_main->lost();
		//g_main->release();
		//delete g_main;
		//g_main = NULL;
	}
	__android_log_print( ANDROID_LOG_FATAL,"Surace","Release:%d\n",(int)pthread_self());
}

extern "C" void FUNC(onNdkSurfaceChanged)(JNIEnv* env, jobject obj, jint width, jint height)
{
	__android_log_print( ANDROID_LOG_FATAL,"Surace","Change:%d\n",(int)pthread_self());
	//__android_log_print( ANDROID_LOG_FATAL,"Surace","Change:%d,%d\n",width,height);
	AndroidApp::init(env,obj);
	if(g_main)
		g_main->size(width,height);
}
extern "C" void FUNC(onNdkTouchEvent)(JNIEnv* env, jobject obj,jint action,jfloat x,jfloat y,jfloat x2,jfloat y2)
{
	__android_log_print( ANDROID_LOG_FATAL,"Touch","%04x %f,%f %f,%f\n",action,x,y,x2,y2);

	m_input.sendEvent(action,x,y,x2,y2);
/*	AndroidApp::init(env,obj);
	if(g_main)
		g_main->size(width,height);
*/
}
AFL::Critical g_critical;
extern "C" void FUNC(onNdkDrawFrame)(JNIEnv* env, jobject obj)
{
	AndroidApp::init(env,obj);
	if(g_main)
	{
		g_critical.lock();
		g_main->render();
		g_critical.unlock();
	}
}
extern "C" void FUNC(onNdkAction)(JNIEnv* env, jobject obj)
{
	AndroidApp::init(env,obj);
	if(g_main)
	{
		g_critical.lock();
		g_main->action();
		g_critical.unlock();
	}


}
