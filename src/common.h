#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00

#include <windows.h>
#include <windowsx.h>
#include <mmreg.h>
#include <mmdeviceapi.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <algorithm>

namespace as {

// ---------------------------------------------------------------- 音频

// IPolicyConfig 不在公开头文件里，vtable 顺序必须与系统实现严格一致。
struct IPolicyConfig : public IUnknown
{
	virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, WAVEFORMATEX**) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, WAVEFORMATEX**) = 0;
	virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, WAVEFORMATEX*, WAVEFORMATEX*) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, PINT64, PINT64) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, PINT64) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, void*) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, void*) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR, ERole) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, INT) = 0;
};

const CLSID CLSID_MMDeviceEnumerator_ =
	{ 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
const CLSID CLSID_PolicyConfig_ =
	{ 0x870AF99C, 0x171D, 0x4F9E, { 0xAF, 0x0D, 0xE6, 0x3D, 0xF4, 0x0C, 0x2B, 0xC9 } };
const IID IID_IPolicyConfig_ =
	{ 0xF8679F50, 0x850A, 0x41CF, { 0x9C, 0x72, 0x43, 0x0F, 0x29, 0x02, 0x90, 0xC8 } };

const PROPERTYKEY PKEY_FriendlyName =
	{ { 0xA45C254E, 0xDF1C, 0x4EFD, { 0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0 } }, 14 };
const PROPERTYKEY PKEY_DeviceDesc =
	{ { 0xA45C254E, 0xDF1C, 0x4EFD, { 0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0 } }, 2 };
const PROPERTYKEY PKEY_FormFactor =
	{ { 0x1DA5D803, 0xD492, 0x4EDD, { 0x8C, 0x23, 0xE0, 0xC0, 0xFF, 0xEE, 0x7F, 0x0E } }, 0 };
const PROPERTYKEY PKEY_AdapterName =
	{ { 0x026E516E, 0xB814, 0x414B, { 0x83, 0xCD, 0x85, 0x6D, 0x6F, 0xEF, 0x48, 0x22 } }, 2 };

struct Device
{
	std::wstring id;
	std::wstring name;			// FriendlyName，用于气泡提示
	std::wstring shortName;		// 卡片上的主标签
	std::wstring adapter;		// 声卡名
	std::wstring adapterShort;	// 卡片上的副标签
	int formFactor = 0;
	bool isDefault = false;
};

// ---------------------------------------------------------------- 设置

struct AppSettings
{
	std::wstring modifiers = L"Alt";	// 目前只用 Alt
	wchar_t hotkey = L'V';
	bool startWithWindows = false;
	bool firstRunDone = false;
};

// ---------------------------------------------------------------- 全局状态

extern HINSTANCE g_hInst;
extern HWND g_hMain;			// 隐藏的消息窗口
extern HWND g_hPanel;			// 自绘面板
extern ULONG_PTR g_gdiplusToken;

extern std::vector<Device> g_devices;
extern int g_selected;
extern bool g_panelOpen;
extern bool g_openedByHotkey;

extern AppSettings g_settings;
extern NOTIFYICONDATAW g_nid;

// ---------------------------------------------------------------- 音频

void AudioLoadDevices();
bool AudioSetDefault(const std::wstring& id);

// ---------------------------------------------------------------- 面板

void PanelEnsure();
void PanelShow(bool advanceToNext, bool fromHotkey);
void PanelHide();
void PanelRepaint();
void PanelMoveSelection(int delta);
void PanelCommit();
void PanelCancel();
int  PanelHitTest(int x, int y);
RECT PanelScreenRect();
bool PanelIsVisible();

// ---------------------------------------------------------------- 托盘 / 设置

void TrayInit();
void TrayDestroy();
void TrayNotify(UINT msg, WPARAM wp, LPARAM lp);
void TrayOnCallback(WPARAM wp, LPARAM lp);
void ShowToast(const wchar_t* title, const wchar_t* text, DWORD iconFlags);

void SettingsLoad();
void SettingsSave();
void AutoStartSet(bool enable);
bool AutoStartQuery();
void AutoStartRepairPath();

// 键盘轮询（面板打开期间）
void PollKeysStart();
void PollKeysStop();
void PollKeysTick();

// 单实例
bool AcquireSingleInstance();

} // namespace as