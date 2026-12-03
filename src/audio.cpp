#include "common.h"

using namespace as;

namespace {

std::wstring TakeString(IPropertyStore* store, const PROPERTYKEY& key)
{
	PROPVARIANT pv;
	PropVariantInit(&pv);
	std::wstring out;
	if (store && SUCCEEDED(store->GetValue(key, &pv)) && pv.vt == VT_LPWSTR && pv.pwszVal)
	{
		out = pv.pwszVal;
	}
	PropVariantClear(&pv);
	return out;
}

int TakeInt(IPropertyStore* store, const PROPERTYKEY& key, int fallback)
{
	PROPVARIANT pv;
	PropVariantInit(&pv);
	int out = fallback;
	if (store && SUCCEEDED(store->GetValue(key, &pv)) && pv.vt == VT_UI4)
	{
		out = (int)pv.ulVal;
	}
	PropVariantClear(&pv);
	return out;
}

std::wstring MakeShortName(const std::wstring& desc, const std::wstring& friendly)
{
	std::wstring text = desc;
	if (text.empty())
	{
		text = friendly;
		size_t pos = text.find(L" (");
		if (pos != std::wstring::npos && pos > 0)
		{
			text = text.substr(0, pos);
		}
	}

	// 去首尾空白
	size_t b = text.find_first_not_of(L" \t");
	size_t e = text.find_last_not_of(L" \t");
	text = (b == std::wstring::npos) ? L"" : text.substr(b, e - b + 1);

	if (text.empty())
	{
		text = L"输出设备";
	}
	if (text.size() > 24)
	{
		text = text.substr(0, 24);
	}
	return text;
}

} // namespace

void as::AudioLoadDevices()
{
	g_devices.clear();

	IMMDeviceEnumerator* enumerator = nullptr;
	HRESULT hr = CoCreateInstance(CLSID_MMDeviceEnumerator_, nullptr, CLSCTX_ALL,
		__uuidof(IMMDeviceEnumerator), (void**)&enumerator);
	if (FAILED(hr) || !enumerator)
	{
		return;
	}

	std::wstring defaultId;
	IMMDevice* defDevice = nullptr;
	if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &defDevice)) && defDevice)
	{
		LPWSTR id = nullptr;
		if (SUCCEEDED(defDevice->GetId(&id)) && id)
		{
			defaultId = id;
			CoTaskMemFree(id);
		}
		defDevice->Release();
	}

	IMMDeviceCollection* collection = nullptr;
	if (SUCCEEDED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &collection)) && collection)
	{
		UINT count = 0;
		collection->GetCount(&count);

		for (UINT i = 0; i < count; ++i)
		{
			IMMDevice* device = nullptr;
			if (FAILED(collection->Item(i, &device)) || !device)
			{
				continue;
			}

			Device item;
			LPWSTR id = nullptr;
			if (SUCCEEDED(device->GetId(&id)) && id)
			{
				item.id = id;
				CoTaskMemFree(id);
			}

			IPropertyStore* props = nullptr;
			if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props)) && props)
			{
				std::wstring friendly = TakeString(props, PKEY_FriendlyName);
				std::wstring desc = TakeString(props, PKEY_DeviceDesc);
				item.adapter = TakeString(props, PKEY_AdapterName);
				item.formFactor = TakeInt(props, PKEY_FormFactor, 0);
				item.name = friendly;
				item.shortName = MakeShortName(desc, friendly);
				props->Release();
			}
			else
			{
				item.name = L"输出设备";
				item.shortName = L"输出设备";
			}

			if (!item.adapter.empty() && item.adapter.size() > 18)
			{
				item.adapter = item.adapter.substr(0, 18);
			}
			item.adapterShort = item.adapter;

			item.isDefault = (!defaultId.empty() && _wcsicmp(item.id.c_str(), defaultId.c_str()) == 0);
			g_devices.push_back(item);
			device->Release();
		}
		collection->Release();
	}
	enumerator->Release();
}

bool as::AudioSetDefault(const std::wstring& id)
{
	IPolicyConfig* policy = nullptr;
	HRESULT hr = CoCreateInstance(CLSID_PolicyConfig_, nullptr, CLSCTX_ALL,
		IID_IPolicyConfig_, (void**)&policy);
	if (FAILED(hr) || !policy)
	{
		return false;
	}

	bool ok = true;
	const ERole roles[] = { eConsole, eMultimedia, eCommunications };
	for (ERole role : roles)
	{
		ok = SUCCEEDED(policy->SetDefaultEndpoint(id.c_str(), role)) && ok;
	}
	policy->Release();
	return ok;
}