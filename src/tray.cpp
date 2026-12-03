#include "common.h"

using namespace as;
namespace gd = Gdiplus;

namespace {

const UINT kTrayMsg = WM_APP + 5;

UINT g_taskbarMsg = 0;
HICON g_icon = nullptr;

HICON MakeTrayIcon()
{
	HDC dc = CreateCompatibleDC(nullptr);
	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = 32;
	bmi.bmiHeader.biHeight = -32;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	void* bits = nullptr;
	HBITMAP color = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
	SelectObject(dc, color);

	{
		gd::Bitmap bmp(32, 32, 32 * 4, PixelFormat32bppPARGB, (BYTE*)bits);
		gd::Graphics g(&bmp);
		g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
		g.Clear(gd::Color(0, 0, 0, 0));

		gd::SolidBrush left(gd::Color(255, 138, 180, 255));
		gd::SolidBrush right(gd::Color(255, 236, 236, 242));
		gd::GraphicsPath p1;
		gd::GraphicsPath p2;
		// 两个圆角小方块
		p1.AddArc(4.0f, 9.0f, 4.0f, 4.0f, 180.0f, 90.0f);
		p1.AddArc(9.0f, 9.0f, 4.0f, 4.0f, 270.0f, 90.0f);
		p1.AddArc(9.0f, 20.0f, 4.0f, 4.0f, 0.0f, 90.0f);
		p1.AddArc(4.0f, 20.0f, 4.0f, 4.0f, 90.0f, 90.0f);
		p1.CloseFigure();
		p2.AddArc(19.0f, 9.0f, 4.0f, 4.0f, 180.0f, 90.0f);
		p2.AddArc(24.0f, 9.0f, 4.0f, 4.0f, 270.0f, 90.0f);
		p2.AddArc(24.0f, 20.0f, 4.0f, 4.0f, 0.0f, 90.0f);
		p2.AddArc(19.0f, 20.0f, 4.0f, 4.0f, 90.0f, 90.0f);
		p2.CloseFigure();
		g.FillPath(&left, &p1);
		g.FillPath(&right, &p2);

		gd::Pen link(gd::Color(255, 236, 236, 242), 2.4f);
		link.SetStartCap(gd::LineCapRound);
		link.SetEndCap(gd::LineCapRound);
		g.DrawLine(&link, 12.5f, 16.5f, 19.5f, 16.5f);
		g.Flush(gd::FlushIntentionSync);
	}

	HBITMAP mask = CreateBitmap(32, 32, 1, 1, nullptr);
	ICONINFO ii = {};
	ii.fIcon = TRUE;
	ii.hbmMask = mask;
	ii.hbmColor = color;
	HICON icon = CreateIconIndirect(&ii);

	DeleteObject(mask);
	DeleteObject(color);
	DeleteDC(dc);
	return icon;
}

} // namespace

void as::TrayInit()
{
	g_taskbarMsg = RegisterWindowMessageW(L"TaskbarCreated");
	g_icon = MakeTrayIcon();

	ZeroMemory(&g_nid, sizeof(g_nid));
	g_nid.cbSize = sizeof(NOTIFYICONDATAW);
	g_nid.hWnd = g_hMain;
	g_nid.uID = 1;
	g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	g_nid.uCallbackMessage = kTrayMsg;
	g_nid.hIcon = g_icon;
	lstrcpynW(g_nid.szTip, L"音源切换 - 快速切换输出设备", ARRAYSIZE(g_nid.szTip));
	Shell_NotifyIconW(NIM_ADD, &g_nid);

	g_nid.uVersion = NOTIFYICON_VERSION_4;
	Shell_NotifyIconW(NIM_SETVERSION, &g_nid);
}

void as::TrayDestroy()
{
	if (g_icon)
	{
		g_nid.uFlags = 0;
		Shell_NotifyIconW(NIM_DELETE, &g_nid);
		DestroyIcon(g_icon);
		g_icon = nullptr;
	}
}

void as::ShowToast(const wchar_t* title, const wchar_t* text, DWORD iconFlags)
{
	if (!g_icon)
	{
		return;
	}

	g_nid.uFlags = NIF_INFO;
	lstrcpynW(g_nid.szInfoTitle, title, ARRAYSIZE(g_nid.szInfoTitle));
	lstrcpynW(g_nid.szInfo, text, ARRAYSIZE(g_nid.szInfo));
	g_nid.dwInfoFlags = iconFlags;
	g_nid.uTimeout = 3000;
	Shell_NotifyIconW(NIM_MODIFY, &g_nid);
	g_nid.uFlags = 0;
}

void as::TrayNotify(UINT msg, WPARAM wp, LPARAM lp)
{
	if (msg == g_taskbarMsg && msg != 0)
	{
		// explorer 重启后补回图标
		Shell_NotifyIconW(NIM_ADD, &g_nid);
		return;
	}
}

void as::TrayOnCallback(WPARAM wp, LPARAM lp)
{
	UINT event = LOWORD(lp);
	if (event == NIN_SELECT || event == NIN_KEYSELECT || event == WM_LBUTTONUP || event == WM_LBUTTONDBLCLK)
	{
		if (!PanelIsVisible())
		{
			PanelShow(false, false);
		}
		return;
	}

	if (event == WM_CONTEXTMENU || event == WM_RBUTTONUP)
	{
		HMENU menu = CreatePopupMenu();

		std::wstring openLabel = L"打开切换面板";
		AppendMenuW(menu, MF_STRING, 1, openLabel.c_str());
		AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

		HMENU hotkeys = CreatePopupMenu();
		const wchar_t* keys[] = { L"Alt + V", L"Alt + A", L"Alt + S", L"Alt + Q" };
		const wchar_t letters[] = { L'V', L'A', L'S', L'Q' };
		for (int i = 0; i < 4; ++i)
		{
			UINT flags = MF_STRING | ((g_settings.hotkey == letters[i]) ? MF_CHECKED : 0);
			AppendMenuW(hotkeys, flags, 100 + i, keys[i]);
		}
		AppendMenuW(menu, MF_POPUP, (UINT_PTR)hotkeys, L"快捷键");
		AppendMenuW(menu, MF_STRING, 2, L"刷新设备列表");
		AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

		UINT autoFlags = MF_STRING | (AutoStartQuery() ? MF_CHECKED : 0);
		AppendMenuW(menu, autoFlags, 3, L"开机自动启动");
		AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
		AppendMenuW(menu, MF_STRING, 4, L"退出");

		POINT pt = {};
		GetCursorPos(&pt);
		SetForegroundWindow(g_hMain);
		TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, g_hMain, nullptr);
		DestroyMenu(menu);
	}
}