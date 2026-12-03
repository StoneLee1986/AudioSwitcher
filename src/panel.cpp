#include "common.h"

using namespace as;
namespace gd = Gdiplus;

namespace {

const int kCardW = 108;
const int kCardH = 104;
const int kCellW = 114;		// 卡片宽 + 左右各 3 外边距
const int kCellH = 110;
const int kPerRow = 5;
const int kPad = 14;
const int kTitleH = 22;
const int kHintH = 16;
const int kRadius = 10;

int s_w = 0;
int s_h = 0;
int s_lw = 0;				// 逻辑尺寸
int s_lh = 0;
float s_scale = 1.0f;
int s_rows = 0;
int s_perRow = 0;
int s_hover = -1;

// 面板所在显示器的 DPI 缩放
float MonitorScale()
{
	POINT cursor = {};
	GetCursorPos(&cursor);
	HMONITOR mon = MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST);

	using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
	UINT dpiX = 96;
	HMODULE shcore = LoadLibraryW(L"shcore.dll");
	if (shcore)
	{
		auto fn = (GetDpiForMonitorFn)GetProcAddress(shcore, "GetDpiForMonitor");
		if (fn)
		{
			UINT dpiY = 96;
			if (SUCCEEDED(fn(mon, 0 /*MDT_EFFECTIVE_DPI*/, &dpiX, &dpiY)) && dpiX == 0)
			{
				dpiX = 96;
			}
		}
		FreeLibrary(shcore);
	}

	float s = dpiX / 96.0f;
	if (s < 1.0f)
	{
		s = 1.0f;
	}
	if (s > 4.0f)
	{
		s = 4.0f;
	}
	return s;
}

HBITMAP s_dib = 0;
HDC s_memDC = 0;
void* s_bits = nullptr;

void EnsureBackbuffer(int w, int h)
{
	if (s_dib && s_w == w && s_h == h)
	{
		return;
	}

	if (s_dib)
	{
		DeleteObject(s_dib);
		s_dib = 0;
	}
	if (s_memDC)
	{
		DeleteDC(s_memDC);
		s_memDC = 0;
	}

	s_memDC = CreateCompatibleDC(nullptr);

	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = w;
	bmi.bmiHeader.biHeight = -h;	// 自上而下
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	s_dib = CreateDIBSection(s_memDC, &bmi, DIB_RGB_COLORS, &s_bits, nullptr, 0);
	if (s_dib)
	{
		SelectObject(s_memDC, s_dib);
	}
	s_w = w;
	s_h = h;
}

void AddRoundRect(gd::GraphicsPath& path, float x, float y, float w, float h, float r)
{
	if (r * 2 > w) r = w / 2;
	if (r * 2 > h) r = h / 2;
	float d = r * 2;
	path.AddArc(x, y, d, d, 180.0f, 90.0f);
	path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
	path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
	path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
	path.CloseFigure();
}

// 按设备形态画线稿图标，26x26 区域内
void DrawDeviceIcon(gd::Graphics& g, int formFactor, const gd::RectF& box, const gd::Color& color)
{
	gd::Pen pen(color, 1.7f);
	pen.SetLineJoin(gd::LineJoinRound);
	pen.SetStartCap(gd::LineCapRound);
	pen.SetEndCap(gd::LineCapRound);

	const float x = box.X;
	const float y = box.Y;
	const float w = box.Width;
	const float h = box.Height;

	switch (formFactor)
	{
	case 3:		// Headphones
	case 5:		// Headset
	{
		gd::RectF head(x + 3.0f, y + 4.0f, w - 6.0f, h - 8.0f);
		g.DrawArc(&pen, head, 180.0f, 180.0f);
		gd::SolidBrush bar(color);
		g.FillRectangle(&bar, x + 2.0f, y + h * 0.52f, 3.0f, h * 0.30f);
		g.FillRectangle(&bar, x + w - 5.0f, y + h * 0.52f, 3.0f, h * 0.30f);
		break;
	}
	case 1:		// Speakers
	case 2:		// LineLevel
	{
		gd::GraphicsPath p;
		AddRoundRect(p, x + 5.0f, y + 1.5f, w - 10.0f, h - 3.0f, 3.0f);
		g.DrawPath(&pen, &p);
		g.DrawEllipse(&pen, x + 8.0f, y + 4.5f, 5.6f, 5.6f);
		g.DrawEllipse(&pen, x + 8.0f, y + h - 11.0f, 5.6f, 5.6f);
		break;
	}
	case 9:		// DigitalAudioDisplayDevice
	case 7:		// Digital passthrough
	{
		gd::GraphicsPath p;
		AddRoundRect(p, x + 1.5f, y + 4.0f, w - 3.0f, h - 11.0f, 2.5f);
		g.DrawPath(&pen, &p);
		g.DrawLine(&pen, x + w * 0.5f, y + h - 6.0f, x + w * 0.5f, y + h - 2.5f);
		g.DrawLine(&pen, x + w * 0.30f, y + h - 2.5f, x + w * 0.70f, y + h - 2.5f);
		break;
	}
	default:	// 通用喇叭
	{
		gd::GraphicsPath p;
		p.AddPolygon(new gd::PointF[4]{
			gd::PointF(x + 2.0f, y + h * 0.36f),
			gd::PointF(x + 7.5f, y + h * 0.36f),
			gd::PointF(x + 13.0f, y + h * 0.16f),
			gd::PointF(x + 13.0f, y + h * 0.84f) }, 4);
		g.DrawPath(&pen, &p);
		g.DrawLine(&pen, x + 2.0f, y + h * 0.64f, x + 7.5f, y + h * 0.64f);
		g.DrawArc(&pen, x + 13.0f, y + h * 0.30f, w * 0.38f, h * 0.40f, -70.0f, 140.0f);
		break;
	}
	}
}

std::wstring HotkeyLabel()
{
	std::wstring s = g_settings.modifiers;
	s += L" + ";
	s += g_settings.hotkey;
	return s;
}

std::wstring HintLabel()
{
	std::wstring s = L"继续按 ";
	s += g_settings.hotkey;
	s += L" 或方向键切换，松开 ";
	s += g_settings.modifiers;
	s += L" 即切换并关闭";
	return s;
}

// 由面板左上角推卡片索引
int HitTestClient(int cx, int cy)
{
	if (s_scale != 1.0f)
	{
		cx = (int)(cx / s_scale);
		cy = (int)(cy / s_scale);
	}
	int contentTop = kPad + kTitleH + 6;
	for (int i = 0; i < (int)g_devices.size(); ++i)
	{
		int row = i / s_perRow;
		int col = i % s_perRow;
		int x = kPad + col * kCellW;
		int y = contentTop + row * kCellH;
		if (cx >= x && cx < x + kCellW && cy >= y && cy < y + kCellH)
		{
			return i;
		}
	}
	return -1;
}

void Layout()
{
	int count = (int)g_devices.size();
	s_perRow = (count <= 0) ? 1 : (count < kPerRow ? count : kPerRow);
	s_rows = (count <= 0) ? 1 : ((count + kPerRow - 1) / kPerRow);

	int gridW = s_perRow * kCellW;
	int gridH = s_rows * kCellH;
	int minW = 232;

	int w = (gridW > minW ? gridW : minW) + kPad * 2;
	int h = kPad + kTitleH + 6 + gridH + (count > 1 ? 8 + kHintH : 0) + kPad;

	// 上限，避免设备特别多时面板超出屏幕
	if (h > 700)
	{
		h = 700;
	}

	s_lw = w;
	s_lh = h;
	s_w = (int)(w * s_scale + 0.5f);
	s_h = (int)(h * s_scale + 0.5f);
}

void Render()
{
	if (!s_bits || s_w <= 0 || s_h <= 0)
	{
		return;
	}

	{
		gd::Bitmap bmp(s_w, s_h, s_w * 4, PixelFormat32bppPARGB, (BYTE*)s_bits);
		gd::Graphics g(&bmp);
		g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(gd::PixelOffsetModeHalf);
		g.SetTextRenderingHint(gd::TextRenderingHintClearTypeGridFit);
		if (s_scale != 1.0f)
		{
			g.ScaleTransform(s_scale, s_scale);
		}
		g.Clear(gd::Color(0, 0, 0, 0));

		// 背板
		gd::GraphicsPath bg;
		AddRoundRect(bg, 0.5f, 0.5f, (float)s_lw - 1.0f, (float)s_lh - 1.0f, (float)kRadius);
		gd::LinearGradientBrush back(gd::PointF(0.0f, 0.0f), gd::PointF(0.0f, (float)s_lh),
			gd::Color(245, 50, 50, 55), gd::Color(245, 43, 43, 48));
		g.FillPath(&back, &bg);
		gd::Pen edge(gd::Color(31, 255, 255, 255), 1.0f);
		g.DrawPath(&edge, &bg);

		gd::FontFamily family(L"Microsoft YaHei UI");
		gd::Font titleFont(&family, 12.0f, gd::FontStyleRegular, gd::UnitPixel);
		gd::Font smallFont(&family, 11.0f, gd::FontStyleRegular, gd::UnitPixel);
		gd::Font nameFont(&family, 11.0f, gd::FontStyleRegular, gd::UnitPixel);
		gd::Font nameBold(&family, 11.0f, gd::FontStyleBold, gd::UnitPixel);
		gd::Font tinyFont(&family, 9.0f, gd::FontStyleRegular, gd::UnitPixel);

		gd::SolidBrush titleBrush(gd::Color(179, 255, 255, 255));
		gd::SolidBrush faintBrush(gd::Color(92, 255, 255, 255));
		gd::SolidBrush hintBrush(gd::Color(77, 255, 255, 255));
		gd::SolidBrush nameBrush(gd::Color(200, 200, 210));
		gd::SolidBrush whiteBrush(gd::Color(255, 255, 255, 255));
		gd::SolidBrush adapterBrush(gd::Color(115, 255, 255, 255));

		gd::StringFormat left;
		left.SetAlignment(gd::StringAlignmentNear);
		left.SetLineAlignment(gd::StringAlignmentCenter);
		left.SetTrimming(gd::StringTrimmingEllipsisCharacter);

		gd::StringFormat right;
		right.SetAlignment(gd::StringAlignmentFar);
		right.SetLineAlignment(gd::StringAlignmentCenter);
		right.SetTrimming(gd::StringTrimmingEllipsisCharacter);

		gd::StringFormat center;
		center.SetAlignment(gd::StringAlignmentCenter);
		center.SetLineAlignment(gd::StringAlignmentNear);
		center.SetTrimming(gd::StringTrimmingEllipsisCharacter);

		// 标题
		gd::RectF titleRect((float)kPad + 4.0f, (float)kPad - 2.0f, (float)s_lw - kPad * 2 - 8.0f, (float)kTitleH);
		g.DrawString(L"选择输出设备", -1, &titleFont, titleRect, &left, &titleBrush);

		std::wstring hotkey = HotkeyLabel();
		g.DrawString(hotkey.c_str(), -1, &smallFont, titleRect, &right, &faintBrush);

		// 卡片
		int contentTop = kPad + kTitleH + 6;
		if (g_devices.empty())
		{
			gd::RectF emptyRect((float)kPad, (float)contentTop, (float)s_lw - kPad * 2, 56.0f);
			gd::StringFormat mid;
			mid.SetAlignment(gd::StringAlignmentCenter);
			mid.SetLineAlignment(gd::StringAlignmentCenter);
			g.DrawString(L"未检测到可用的输出设备", -1, &smallFont, emptyRect, &mid, &nameBrush);
		}

		for (int i = 0; i < (int)g_devices.size(); ++i)
		{
			const Device& dev = g_devices[i];
			int row = i / s_perRow;
			int col = i % s_perRow;
			float x = (float)(kPad + col * kCellW + 3);
			float y = (float)(contentTop + row * kCellH + 3);
			bool selected = (i == g_selected);
			bool hovered = (i == s_hover) && !selected;

			gd::GraphicsPath card;
			AddRoundRect(card, x, y, (float)kCardW, (float)kCardH, 8.0f);

			if (selected)
			{
				gd::SolidBrush fill(gd::Color(28, 255, 255, 255));
				g.FillPath(&fill, &card);
				gd::Pen outline(gd::Color(242, 255, 255, 255), 1.4f);
				g.DrawPath(&outline, &card);
			}
			else
			{
				gd::SolidBrush fill(gd::Color(hovered ? 20 : 8, 255, 255, 255));
				g.FillPath(&fill, &card);
			}

			// 图标框
			float iconBoxX = x + (kCardW - 42.0f) / 2.0f;
			float iconBoxY = y + 12.0f;
			gd::GraphicsPath iconBg;
			AddRoundRect(iconBg, iconBoxX, iconBoxY, 42.0f, 42.0f, 10.0f);
			gd::SolidBrush iconFill(gd::Color(selected ? 40 : 18, 255, 255, 255));
			g.FillPath(&iconFill, &iconBg);

			DrawDeviceIcon(g, dev.formFactor,
				gd::RectF(iconBoxX + 8.0f, iconBoxY + 8.0f, 26.0f, 26.0f),
				gd::Color(255, 255, 255, 255));

			// 名称（两行）
			gd::RectF nameRect(x + 6.0f, iconBoxY + 46.0f, (float)kCardW - 12.0f, 30.0f);
			gd::StringFormat wrap;
			wrap.SetAlignment(gd::StringAlignmentCenter);
			wrap.SetLineAlignment(gd::StringAlignmentNear);
			wrap.SetTrimming(gd::StringTrimmingEllipsisCharacter);
			wrap.SetFormatFlags(gd::StringFormatFlagsLineLimit);
			g.DrawString(dev.shortName.c_str(), -1, selected ? &nameBold : &nameFont,
				nameRect, &wrap, selected ? (gd::Brush*)&whiteBrush : (gd::Brush*)&nameBrush);

			// 声卡名
			if (!dev.adapterShort.empty() &&
				dev.shortName.find(dev.adapterShort) == std::wstring::npos &&
				dev.adapterShort.find(dev.shortName) == std::wstring::npos)
			{
				gd::RectF adapterRect(x + 6.0f, iconBoxY + 76.0f, (float)kCardW - 12.0f, 12.0f);
				gd::StringFormat oneLine;
				oneLine.SetAlignment(gd::StringAlignmentCenter);
				oneLine.SetLineAlignment(gd::StringAlignmentNear);
				oneLine.SetTrimming(gd::StringTrimmingEllipsisCharacter);
				oneLine.SetFormatFlags(gd::StringFormatFlagsNoWrap);
				g.DrawString(dev.adapterShort.c_str(), -1, &tinyFont, adapterRect, &oneLine, &adapterBrush);
			}

			// 默认设备右上角蓝点
			if (dev.isDefault)
			{
				gd::SolidBrush dot(gd::Color(255, 108, 166, 255));
				g.FillEllipse(&dot, x + kCardW - 13.0f, y + 7.0f, 6.0f, 6.0f);
			}
		}

		// 底部提示
		if (g_devices.size() > 1)
		{
			gd::RectF hintRect((float)kPad, (float)(s_lh - kPad - kHintH + 2), (float)s_lw - kPad * 2, (float)kHintH);
			g.DrawString(HintLabel().c_str(), -1, &smallFont, hintRect, &left, &hintBrush);
		}

		g.Flush(gd::FlushIntentionSync);
	}

	// 屏幕位置：光标所在显示器，底部居中，离任务栏 88px
	POINT cursor = {};
	GetCursorPos(&cursor);
	HMONITOR mon = MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST);
	MONITORINFO mi = { sizeof(MONITORINFO) };
	RECT work = { 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
	if (GetMonitorInfoW(mon, &mi))
	{
		work = mi.rcWork;
	}

	int x = work.left + ((work.right - work.left) - s_w) / 2;
	int y = work.bottom - s_h - 88;

	POINT dst = { x, y };
	SIZE size = { s_w, s_h };
	POINT src = { 0, 0 };
	BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
	UpdateLayeredWindow(g_hPanel, nullptr, &dst, &size, s_memDC, &src, 0, &blend, ULW_ALPHA);
}

LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_MOUSEMOVE:
	{
		TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, hwnd, 0 };
		TrackMouseEvent(&tme);

		int idx = HitTestClient(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
		if (idx != s_hover)
		{
			s_hover = idx;
			PanelRepaint();
		}
		return 0;
	}

	case WM_MOUSELEAVE:
		if (s_hover != -1)
		{
			s_hover = -1;
			PanelRepaint();
		}
		return 0;

	case WM_LBUTTONUP:
	{
		int idx = HitTestClient(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
		if (idx >= 0)
		{
			g_selected = idx;
			PanelCommit();
		}
		return 0;
	}

	case WM_RBUTTONUP:
		PanelCancel();
		return 0;

	case WM_MOUSEACTIVATE:
		return MA_NOACTIVATE;

	case WM_NCHITTEST:
		return HTCLIENT;
	}

	return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

void as::PanelEnsure()
{
	if (g_hPanel && IsWindow(g_hPanel))
	{
		return;
	}

	WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = PanelProc;
	wc.hInstance = g_hInst;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.lpszClassName = L"AudioSwitcherPanel";
	RegisterClassExW(&wc);

	g_hPanel = CreateWindowExW(
		WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST,
		L"AudioSwitcherPanel", L"选择输出设备",
		WS_POPUP,
		0, 0, 10, 10,
		nullptr, nullptr, g_hInst, nullptr);

	// 让 WM_MOUSELEAVE 生效
	TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, g_hPanel, 0 };
	TrackMouseEvent(&tme);
}

void as::PanelShow(bool advanceToNext, bool fromHotkey)
{
	PanelEnsure();
	s_hover = -1;

	// 重新枚举，保证卡片和真实设备一致
	AudioLoadDevices();

	int count = (int)g_devices.size();
	g_selected = 0;
	if (count > 1)
	{
		int defIndex = -1;
		for (int i = 0; i < count; ++i)
		{
			if (g_devices[i].isDefault)
			{
				defIndex = i;
				break;
			}
		}
		if (defIndex < 0)
		{
			defIndex = 0;
		}
		g_selected = advanceToNext ? ((defIndex + 1) % count) : defIndex;
	}

	s_scale = MonitorScale();
	Layout();
	EnsureBackbuffer(s_w, s_h);
	Render();

	ShowWindow(g_hPanel, SW_SHOWNOACTIVATE);
	g_panelOpen = true;
	g_openedByHotkey = fromHotkey;
	PollKeysStart();
}

void as::PanelRepaint()
{
	if (!g_panelOpen)
	{
		return;
	}
	Render();
}

void as::PanelHide()
{
	if (!g_panelOpen && !g_hPanel)
	{
		return;
	}

	g_panelOpen = false;
	s_hover = -1;
	PollKeysStop();

	if (g_hPanel && IsWindow(g_hPanel))
	{
		ShowWindow(g_hPanel, SW_HIDE);
	}
}

bool as::PanelIsVisible()
{
	return g_panelOpen && g_hPanel && IsWindowVisible(g_hPanel);
}

RECT as::PanelScreenRect()
{
	RECT rc = {};
	if (g_hPanel && IsWindow(g_hPanel))
	{
		GetWindowRect(g_hPanel, &rc);
	}
	return rc;
}

int as::PanelHitTest(int x, int y)
{
	RECT rc = PanelScreenRect();
	if (x < rc.left || x >= rc.right || y < rc.top || y >= rc.bottom)
	{
		return -1;
	}
	return HitTestClient(x - rc.left, y - rc.top);
}

void as::PanelMoveSelection(int delta)
{
	int count = (int)g_devices.size();
	if (count <= 0)
	{
		return;
	}
	g_selected = (g_selected + delta + count) % count;
	s_hover = -1;
	Render();
}

void as::PanelCommit()
{
	if (!g_panelOpen)
	{
		return;
	}

	int idx = g_selected;
	bool hasDevice = (idx >= 0 && idx < (int)g_devices.size());
	std::wstring id;
	std::wstring name;
	if (hasDevice)
	{
		id = g_devices[idx].id;
		name = g_devices[idx].name;
	}

	PanelHide();

	if (!hasDevice)
	{
		return;
	}

	if (AudioSetDefault(id))
	{
		ShowToast(L"已切换输出设备", name.c_str(), NIIF_INFO);
	}
	else
	{
		ShowToast(L"切换失败", L"无法设为默认输出设备，请稍后重试。", NIIF_WARNING);
	}
}

void as::PanelCancel()
{
	PanelHide();
}