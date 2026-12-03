#include <windows.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <stdio.h>

static const CLSID kEnum = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E,0x3D,0xC4,0x57,0x92,0x91,0x69,0x2E } };
static const IID kIIDEnum = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7,0x46,0xDE,0x8D,0xB6,0x36,0x17,0xE6 } };
static const PROPERTYKEY kFriendly = { { 0xa45c254e,0xdf1c,0x4efd,{0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0} }, 14 };

int wmain()
{
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	IMMDeviceEnumerator* en = nullptr;
	if (FAILED(CoCreateInstance(kEnum, nullptr, CLSCTX_ALL, kIIDEnum, (void**)&en)))
	{
		printf("e:no enumerator\n");
		return 1;
	}

	IMMDevice* dev = nullptr;
	if (FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev)))
	{
		printf("e:no default\n");
		en->Release();
		return 1;
	}

	LPWSTR id = nullptr;
	dev->GetId(&id);

	IPropertyStore* ps = nullptr;
	dev->OpenPropertyStore(STGM_READ, &ps);
	PROPVARIANT v;
	PropVariantInit(&v);
	ps->GetValue(kFriendly, &v);

	char name[512] = { 0 };
	if (v.vt == VT_LPWSTR && v.pwszVal)
	{
		WideCharToMultiByte(CP_UTF8, 0, v.pwszVal, -1, name, sizeof(name), nullptr, nullptr);
	}

	printf("default=%s\nid=%ls\n", name, id ? id : L"(null)");

	PropVariantClear(&v);
	if (id) CoTaskMemFree(id);
	ps->Release();
	dev->Release();
	en->Release();
	CoUninitialize();
	return 0;
}