#include "common.h"
#include <shlobj.h>

using namespace as;

namespace {

const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* kRunValue = L"AudioSwitcher";

std::wstring IniPath()
{
	wchar_t buf[MAX_PATH] = {};
	if (FAILED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf)))
	{
		return L"native.ini";
	}

	std::wstring dir = buf;
	dir += L"\\AudioSwitcher";
	CreateDirectoryW(dir.c_str(), nullptr);
	return dir + L"\\native.ini";
}

// ---- 轮询状态
bool s_leftWas = false;
bool s_rightWas = false;
bool s_upWas = false;
bool s_downWas = false;
bool s_tabWas = false;
bool s_enterWas = false;
bool s_escWas = false;
bool s_lbtnWas = false;
bool s_altWas = false;

bool Down(int vk)
{
	return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

bool Edge(int vk, bool& was)
{
	bool now = Down(vk);
	bool hit = now && !was;
	was = now;
	return hit;
}

} // namespace

void as::SettingsLoad()
{
	const std::wstring path = IniPath();
	wchar_t key[8] = {};

	GetPrivateProfileStringW(L"app", L"hotkey", L"V", key, ARRAYSIZE(key), path.c_str());
	wchar_t ch = key[0];
	if (ch >= L'a' && ch <= L'z')
	{
		ch = (wchar_t)(ch - L'a' + L'A');
	}
	if (ch == L'V' || ch == L'A' || ch == L'S' || ch == L'Q')
	{
		g_settings.hotkey = ch;
	}
	else
	{
		g_settings.hotkey = L'V';
	}

	g_settings.firstRunDone = GetPrivateProfileIntW(L"app", L"firstRun", 0, path.c_str()) != 0;
	g_settings.startWithWindows = AutoStartQuery();
}

void as::SettingsSave()
{
	const std::wstring path = IniPath();
	wchar_t key[2] = { g_settings.hotkey, 0 };
	WritePrivateProfileStringW(L"app", L"hotkey", key, path.c_str());
	WritePrivateProfileStringW(L"app", L"firstRun",
		g_settings.firstRunDone ? L"1" : L"0", path.c_str());
}

bool as::AutoStartQuery()
{
	HKEY key = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_READ, &key) != ERROR_SUCCESS)
	{
		return false;
	}

	wchar_t value[1024] = {};
	DWORD cb = sizeof(value);
	DWORD type = 0;
	bool exists = RegQueryValueExW(key, kRunValue, nullptr, &type, (BYTE*)value, &cb) == ERROR_SUCCESS && cb > 1;
	RegCloseKey(key);
	return exists;
}

void as::AutoStartSet(bool enable)
{
	HKEY key = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS)
	{
		return;
	}

	if (enable)
	{
		wchar_t exe[MAX_PATH * 2] = {};
		GetModuleFileNameW(nullptr, exe, ARRAYSIZE(exe));
		std::wstring value = L"\"";
		value += exe;
		value += L"\"";
		RegSetValueExW(key, kRunValue, 0, REG_SZ, (const BYTE*)value.c_str(),
			(DWORD)((value.size() + 1) * sizeof(wchar_t)));
	}
	else
	{
		RegDeleteValueW(key, kRunValue);
	}

	RegCloseKey(key);
}

void as::AutoStartRepairPath()
{
	HKEY key = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_READ | KEY_SET_VALUE, &key) != ERROR_SUCCESS)
	{
		return;
	}

	wchar_t current[1024] = {};
	DWORD cb = sizeof(current);
	DWORD type = 0;
	if (RegQueryValueExW(key, kRunValue, nullptr, &type, (BYTE*)current, &cb) == ERROR_SUCCESS && cb > 1)
	{
		wchar_t exe[MAX_PATH * 2] = {};
		GetModuleFileNameW(nullptr, exe, ARRAYSIZE(exe));
		std::wstring want = L"\"";
		want += exe;
		want += L"\"";

		if (_wcsicmp(current, want.c_str()) != 0)
		{
			RegSetValueExW(key, kRunValue, 0, REG_SZ, (const BYTE*)want.c_str(),
				(DWORD)((want.size() + 1) * sizeof(wchar_t)));
		}
	}

	RegCloseKey(key);
}

void as::PollKeysStart()
{
	// 用当前真实状态做基线，避免打开瞬间误判成"按下沿"
	s_leftWas = Down(VK_LEFT);
	s_rightWas = Down(VK_RIGHT);
	s_upWas = Down(VK_UP);
	s_downWas = Down(VK_DOWN);
	s_tabWas = Down(VK_TAB);
	s_enterWas = Down(VK_RETURN);
	s_escWas = Down(VK_ESCAPE);
	s_lbtnWas = Down(VK_LBUTTON);
	s_altWas = Down(VK_MENU);

	SetTimer(g_hMain, 1, 16, nullptr);
}

void as::PollKeysStop()
{
	KillTimer(g_hMain, 1);
}

void as::PollKeysTick()
{
	if (!PanelIsVisible())
	{
		PollKeysStop();
		return;
	}

	// 松开修饰键 = 提交（只对热键打开的面板生效）
	if (g_openedByHotkey)
	{
		bool altNow = Down(VK_MENU);
		if (s_altWas && !altNow)
		{
			PanelCommit();
			return;
		}
		s_altWas = altNow;
	}

	if (Edge(VK_RIGHT, s_rightWas) || Edge(VK_DOWN, s_downWas) || Edge(VK_TAB, s_tabWas))
	{
		PanelMoveSelection(1);
		return;
	}

	if (Edge(VK_LEFT, s_leftWas) || Edge(VK_UP, s_upWas))
	{
		PanelMoveSelection(-1);
		return;
	}

	if (Edge(VK_RETURN, s_enterWas))
	{
		PanelCommit();
		return;
	}

	if (Edge(VK_ESCAPE, s_escWas))
	{
		PanelCancel();
		return;
	}

	// 面板外点一下 = 取消
	bool lbtn = Down(VK_LBUTTON);
	if (lbtn && !s_lbtnWas)
	{
		POINT pt = {};
		GetCursorPos(&pt);
		if (PanelHitTest(pt.x, pt.y) < 0)
		{
			s_lbtnWas = lbtn;
			PanelCancel();
			return;
		}
	}
	s_lbtnWas = lbtn;
}