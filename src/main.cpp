#include "common.h"

using namespace as;
namespace gd = Gdiplus;

namespace as {

HINSTANCE g_hInst = nullptr;
HWND g_hMain = nullptr;
HWND g_hPanel = nullptr;
ULONG_PTR g_gdiplusToken = 0;
std::vector<Device> g_devices;
int g_selected = 0;
bool g_panelOpen = false;
bool g_openedByHotkey = false;
AppSettings g_settings;
NOTIFYICONDATAW g_nid = {};

} // namespace as

using namespace as;
namespace gd = Gdiplus;

namespace {

const int kHotkeyId = 1;

const wchar_t* const kHotkeyLetters = L"VASQ";

void ApplyHotkey()
{
	UnregisterHotKey(g_hMain, kHotkeyId);
	if (!RegisterHotKey(g_hMain, kHotkeyId, MOD_ALT | MOD_NOREPEAT, (UINT)g_settings.hotkey))
	{
		ShowToast(L"快捷键注册失败", L"这个组合可能已被其它程序占用。", NIIF_WARNING);
	}
}

void OnCommand(int id)
{
	switch (id)
	{
	case 1:
		if (!PanelIsVisible())
		{
			PanelShow(false, false);
		}
		break;

	case 2:
		AudioLoadDevices();
		if (PanelIsVisible())
		{
			PanelShow(false, false);
		}
		else
		{
			ShowToast(L"设备列表已刷新", L"已重新扫描可用的输出设备。", NIIF_INFO);
		}
		break;

	case 3:
		AutoStartSet(!AutoStartQuery());
		break;

	case 4:
		DestroyWindow(g_hMain);
		break;

	default:
		if (id >= 100 && id < 100 + 4)
		{
			g_settings.hotkey = kHotkeyLetters[id - 100];
			SettingsSave();
			ApplyHotkey();
			if (PanelIsVisible())
			{
				PanelShow(false, false);
			}

			std::wstring msg = L"现在使用 Alt + ";
			msg += g_settings.hotkey;
			msg += L" 打开切换面板。";
			ShowToast(L"快捷键已更新", msg.c_str(), NIIF_INFO);
		}
		break;
	}
}

LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_HOTKEY:
		if (!PanelIsVisible())
		{
			PanelShow(true, true);
		}
		else
		{
			PanelMoveSelection(1);
		}
		return 0;

	case WM_TIMER:
		if (wp == 1)
		{
			PollKeysTick();
		}
		return 0;

	case WM_COMMAND:
		OnCommand(LOWORD(wp));
		return 0;

	case WM_APP + 5:	// 托盘回调
		TrayOnCallback(wp, lp);
		return 0;

	case WM_APP + 9:	// 另一个副本请求唤起
		if (!PanelIsVisible())
		{
			PanelShow(false, false);
		}
		return 0;

	case WM_DESTROY:
		PollKeysStop();
		UnregisterHotKey(hwnd, kHotkeyId);
		PanelHide();
		TrayDestroy();
		PostQuitMessage(0);
		return 0;
	}

	// explorer 重启后补图标
	if (msg != 0 && msg == RegisterWindowMessageW(L"TaskbarCreated"))
	{
		TrayNotify(msg, wp, lp);
		return 0;
	}

	return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int)
{
	g_hInst = hInst;

	// 每显示器 DPI 感知（动态取地址，兼容老系统）
	{
		HMODULE user32 = GetModuleHandleW(L"user32.dll");
		if (user32)
		{
			auto setCtx = (BOOL(WINAPI*)(HANDLE))GetProcAddress(user32, "SetProcessDpiAwarenessContext");
			if (setCtx)
			{
				setCtx((HANDLE)-4);	// PER_MONITOR_AWARE_V2
			}
		}
	}

	// 全局单实例：名字写死，与 exe 路径无关
	CreateMutexW(nullptr, TRUE, L"Global\\AudioSwitcher.Singleton.v1");
	if (GetLastError() == ERROR_ALREADY_EXISTS)
	{
		HWND running = FindWindowW(L"AudioSwitcherMain", nullptr);
		if (running)
		{
			PostMessageW(running, WM_APP + 9, 0, 0);
		}
		return 0;
	}

	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	gd::GdiplusStartupInput gdiInput;
	if (gd::GdiplusStartup(&g_gdiplusToken, &gdiInput, nullptr) != gd::Ok)
	{
		return 0;
	}

	SettingsLoad();

	WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
	wc.lpfnWndProc = MainProc;
	wc.hInstance = hInst;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.lpszClassName = L"AudioSwitcherMain";
	RegisterClassExW(&wc);

	g_hMain = CreateWindowExW(WS_EX_TOOLWINDOW, L"AudioSwitcherMain", L"音源切换",
		WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hInst, nullptr);
	if (!g_hMain)
	{
		return 0;
	}

	AutoStartRepairPath();
	g_settings.startWithWindows = AutoStartQuery();

	TrayInit();
	ApplyHotkey();

	if (!g_settings.firstRunDone)
	{
		g_settings.firstRunDone = true;
		SettingsSave();
		ShowToast(L"音源切换已启动", L"按住 Alt 按 V 打开面板，松开 Alt 即生效。右键托盘图标可改快捷键。", NIIF_INFO);
	}

	MSG msg;
	while (GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	CoUninitialize();
	gd::GdiplusShutdown(g_gdiplusToken);
	return 0;
}