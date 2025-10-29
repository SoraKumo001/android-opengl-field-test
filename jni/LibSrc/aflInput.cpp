//==============================================================
//【フ ァ イル】Input.h
//【  種  別  】ユーザー入力
//==============================================================
#ifndef __ANDROID__
	#include <windows.h>
#else
	#include <android/log.h>
#endif
#include "aflInput.h"

namespace AFL
{
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Input
// ユーザー入力取得
//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#ifndef __ANDROID__
//-----------------------------------------------
// ---  動作  ---
// コンストラクタ
// ---  引数  ---
// 無し
// --- 戻り値 ---
// 
//-----------------------------------------------
Input::Input()
{
	m_hwnd = NULL;
}

//-----------------------------------------------
// ---  動作  ---
// キー情報の取得
// ---  引数  ---
// 無し
// --- 戻り値 ---
// 
//-----------------------------------------------
bool Input::isDown(INT action)
{
	if(m_hwnd && m_hwnd != GetForegroundWindow())
		return false;
	std::multimap<INT,INT>::iterator itKey;
	std::pair<std::multimap<INT,INT>::iterator,std::multimap<INT,INT>::iterator> pair;
	pair = m_mapKeys.equal_range(action);

	for(itKey=pair.first;itKey!=pair.second;++itKey)
	{
		if(GetAsyncKeyState((*itKey).second)<0)
			return true;
	}
	return false;
}
#else
//-----------------------------------------------
// ---  動作  ---
// コンストラクタ
// ---  引数  ---
// 無し
// --- 戻り値 ---
//
//-----------------------------------------------
Input::Input()
{
	m_vkLeft = false;
	m_vkRight = false;
	m_vkUp = false;
	m_vkDown = false;
	m_vkZoomUp = false;
	m_vkZoomDown = false;
	m_vkJump = false;
	m_vkAttack = false;
	m_x = 0.0f;
	m_y = 0.0f;
}

//-----------------------------------------------
// ---  動作  ---
// キー情報の取得
// ---  引数  ---
// 無し
// --- 戻り値 ---
//
//-----------------------------------------------
bool Input::isDown(INT action)
{
	if(action == 0 && m_vkUp)
		return true;
	if(action == 1 && m_vkDown)
		return true;
	if(action == 2 && m_vkLeft)
		return true;
	if(action == 3 && m_vkRight)
		return true;
	if(action == 4 && m_vkAttack)
		return true;
	if(action == 5 && m_vkJump)
		return true;
	if(action == 6 && m_vkZoomUp)
		return true;
	if(action == 7 && m_vkZoomDown)
		return true;

	return false;
}
FLOAT Input::getDown(INT action)
{
	if(action == 2 && m_vkLeft)
		return m_mapKeyPowers[(INT)VK_LEFT];
	if(action == 3 && m_vkRight)
		return m_mapKeyPowers[(INT)VK_RIGHT];


	return 0.0f;
}
void Input::sendEvent(int action,float x1,float y1,float x2,float y2)
{
	m_mapKeyPowers[(INT)VK_UP] = 0;
	m_mapKeyPowers[(INT)VK_DOWN] = 0;
	m_mapKeyPowers[(INT)VK_LEFT] = 0;
	m_mapKeyPowers[(INT)VK_RIGHT] = 0;
	m_mapKeyPowers[(INT)VK_BUTTON1] = 0;
	m_mapKeyPowers[(INT)VK_BUTTON2] = 0;
	m_mapKeyPowers[(INT)VK_PAGEUP] = 0;
	m_mapKeyPowers[(INT)VK_PAGEDOWN] = 0;

	m_vkRight = false;
	m_vkLeft = false;
	m_vkUp = false;
	m_vkDown = false;
	m_vkJump = false;
	m_vkAttack = false;
	m_vkZoomUp = false;
	m_vkZoomDown = false;

	static int atackCount = 0;

	static bool flag = false;
	if(action == 0x1)
		flag = false;
	if(action == 0x105)
		flag = true;
	if(action == 0x106)
	{
		flag = false;
		atackCount = 0;
	}
	if(!flag)
		return;


	if(y1 - y2 > 0.35f)
	{
		FLOAT f = y1 - y2;
		m_mapKeyPowers[(INT)VK_LEFT] = f;
        m_vkLeft = true;
	}
	if(y1 - y2 < -0.35f)
	{
		FLOAT f = y1 - y2;
		m_mapKeyPowers[(INT)VK_RIGHT] = -f;
 		m_vkRight = true;
	}


	if(y1 < -0.0f)// && y2 < -0.07f)
		m_vkUp = true;


	if(y1 > 0.4f)// && y2 > 0.07f)
		m_vkDown = true;

	if(x1 > -0.3f)
		m_vkZoomUp = true;
	else if(x1 > -0.6f)
		m_vkJump = true;

	if(x2 < 0.3f)
		m_vkZoomDown = true;
	else if(x2 < 0.6f)
		m_vkAttack = true;
	/*
	if(x2 >= 0)
	{
		float zx1 = pow(m_x - m_x2,2) + pow(m_y - m_y2,2);
		float zx2 = pow(x - x2,2) + pow(y - y2,2);
		if(zx1 - zx2 > 12.0f)
			m_vkZoomUp = true;
		else
			m_vkZoomUp = false;

		if(zx1 - zx2 < -12.0f)
			m_vkZoomDown = true;
		else
			m_vkZoomDown = false;
	}
	else
	{
		if(action == 0)
			m_flag = true;
		else if(action == 1)
			m_flag = false;

		if(x - m_x > 2.0f)
			m_vkLeft = true;
		else
			m_vkLeft = false;

		if(x - m_x < -2.0f)
			m_vkRight = true;
		else
			m_vkRight = false;
	}

	m_x = x;
	m_y = y;
	m_x2 = x2;
	m_y2 = y2;
*/
}

#endif

//-----------------------------------------------
// ---  動作  ---
// キー情報の設定
// ---  引数  ---
// 無し
// --- 戻り値 ---
// 
//-----------------------------------------------
void Input::setKey(INT action,INT keyCode)
{
	m_mapKeys.insert(std::pair<int,int>(action,keyCode));
}

}
