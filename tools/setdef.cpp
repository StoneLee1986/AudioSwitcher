#include <windows.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <stdio.h>
#include <stdlib.h>

static const CLSID kEnum = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E,0x3D,0xC4,0x57,0x92,0x91,0x69,0x2E } };
static const IID kIIDEnum = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7,0x46,0xDE,0x8D,0xB6,0x36,0x17,0xE6 } };
static const PROPERTYKEY kFriendly = { { 0xa45c254e,0xdf1c,0x4efd,{0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0} }, 14 };

static const CLSID kPolicy = { 0x870AF99C, 0x171D, 0x4F9E, { 0xAF,0x0D,0xE6,0x3D,0xF4,0x0C,0x2B,0xC9 } };
static const IID kIIDPolicy = { 0xF8679F50, 0x850A, 0x41CF, { 0x9C,0x72,0x43,0x0F,0x29,0x02,0x90,0xC8 } };

struct IPolicyConfigX : public IUnknown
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

static void PrintName(IMMDevice* d)
{
	IPropertyStore* ps = nullptr;
	d->OpenPropertyStore(STGM_READ, &ps);
	PROPVARIANT v;
	PropVariantInit(&v);
	ps->GetValue(kFriendly, &v);
	char name[512] = { 0 };
	if (v.vt == VT_LPWSTR && v.pwszVal)
	{
		WideCharToMultiByte(CP_UTF8, 0, v.pwszVal, -1, name, sizeof(name), nullptr, nullptr);
	}
	printf("%s", name);
	PropVariantClear(&v);
	ps->Release();
}

int wmain(int argc, wchar_t** argv)
{
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	IMMDeviceEnumerator* en = nullptr;
	CoCreateInstance(kEnum, nullptr, CLSCTX_ALL, kIIDEnum, (void**)&en);
	if (!en)
	{
		printf("no enumerator\n");
		return 1;
	}

	IMMDeviceCollection* col = nullptr;
	en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &col);
	UINT n = 0;
	col->GetCount(&n);

	if (argc < 2 || _wcsicmp(argv[1], L"list") == 0)
	{
		for (UINT i = 0; i < n; ++i)
		{
			IMMDevice* d = nullptr;
			col->Item(i, &d);
			printf("[%u] ", i);
			PrintName(d);
			printf("\n");
			d->Release();
		}
		col->Release();
		en->Release();
		CoUninitialize();
		return 0;
	}

	if (_wcsicmp(argv[1], L"set") == 0 && argc >= 3)
	{
		UINT idx = (UINT)_wtoi(argv[2]);
		IMMDevice* d = nullptr;
		col->Item(idx, &d);
		LPWSTR id = nullptr;
		d->GetId(&id);

		IPolicyConfigX* pc = nullptr;
		HRESULT hr = CoCreateInstance(kPolicy, nullptr, CLSCTX_ALL, kIIDPolicy, (void**)&pc);
		printf("CoCreateInstance(hresult=0x%08lX)\n", (unsigned long)hr);
		if (pc)
		{
			const ERole roles[] = { eConsole, eMultimedia, eCommunications };
			for (int i = 0; i < 3; ++i)
			{
				HRESULT r = pc->SetDefaultEndpoint(id, roles[i]);
				printf("SetDefaultEndpoint(role=%d) = 0x%08lX\n", (int)roles[i], (unsigned long)r);
			}
			pc->Release();
		}

		CoTaskMemFree(id);
		d->Release();
		col->Release();
		en->Release();
		CoUninitialize();
		return 0;
	}

	col->Release();
	en->Release();
	CoUninitialize();
	return 0;
}