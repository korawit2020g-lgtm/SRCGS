#include "../pch.h"
#include "../../=DX_Include/dxfile.h"
#include "../../=DX_Include/d3dx9xof.h"

namespace
{
class DirectXFileDataAdapter;

class DirectXFileDataAdapter : public IDirectXFileData, public IDirectXFileDataReference
{
public:
    explicit DirectXFileDataAdapter(ID3DXFileData* data)
        : m_refCount(1), m_data(data), m_childIndex(0), m_locked(false), m_lockedSize(0), m_lockedData(NULL)
    {
        ZeroMemory(&m_type, sizeof(m_type));
        if (m_data)
            m_data->AddRef();
    }

    virtual ~DirectXFileDataAdapter()
    {
        if (m_locked && m_data)
            m_data->Unlock();
        if (m_data)
            m_data->Release();
    }

    STDMETHOD(QueryInterface)(REFIID iid, LPVOID* object)
    {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (iid == IID_IUnknown || iid == IID_IDirectXFileObject || iid == IID_IDirectXFileData)
            *object = static_cast<IDirectXFileData*>(this);
        else if (iid == IID_IDirectXFileDataReference && m_data && m_data->IsReference())
            *object = static_cast<IDirectXFileDataReference*>(this);
        else
            return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }

    STDMETHOD_(ULONG, AddRef)()
    {
        return static_cast<ULONG>(InterlockedIncrement(&m_refCount));
    }

    STDMETHOD_(ULONG, Release)()
    {
        const ULONG count = static_cast<ULONG>(InterlockedDecrement(&m_refCount));
        if (count == 0)
            delete this;
        return count;
    }

    STDMETHOD(GetName)(LPSTR name, LPDWORD size)
    {
        if (!size || !m_data)
            return E_POINTER;
        SIZE_T nativeSize = name ? static_cast<SIZE_T>(*size) : 0;
        const HRESULT hr = m_data->GetName(name, &nativeSize);
        if (nativeSize > MAXDWORD)
            return HRESULT_FROM_WIN32(ERROR_ARITHMETIC_OVERFLOW);
        *size = static_cast<DWORD>(nativeSize);
        return hr;
    }

    STDMETHOD(GetId)(LPGUID id)
    {
        return m_data ? m_data->GetId(id) : E_POINTER;
    }

    STDMETHOD(GetData)(LPCSTR member, DWORD* size, void** data)
    {
        if (member != NULL)
            return E_NOTIMPL;
        if (!size || !data || !m_data)
            return E_POINTER;
        if (!m_locked)
        {
            const HRESULT hr = m_data->Lock(&m_lockedSize, &m_lockedData);
            if (FAILED(hr))
                return hr;
            m_locked = true;
        }
        if (m_lockedSize > MAXDWORD)
            return HRESULT_FROM_WIN32(ERROR_ARITHMETIC_OVERFLOW);
        *size = static_cast<DWORD>(m_lockedSize);
        *data = const_cast<void*>(m_lockedData);
        return S_OK;
    }

    STDMETHOD(GetType)(const GUID** type)
    {
        if (!type || !m_data)
            return E_POINTER;
        const HRESULT hr = m_data->GetType(&m_type);
        if (SUCCEEDED(hr))
            *type = &m_type;
        return hr;
    }

    STDMETHOD(GetNextObject)(LPDIRECTXFILEOBJECT* object)
    {
        if (!object || !m_data)
            return E_POINTER;
        *object = NULL;
        SIZE_T count = 0;
        HRESULT hr = m_data->GetChildren(&count);
        if (FAILED(hr))
            return hr;
        if (m_childIndex >= count)
            return DXFILEERR_NOMOREOBJECTS;
        ID3DXFileData* child = NULL;
        hr = m_data->GetChild(m_childIndex++, &child);
        if (FAILED(hr))
            return hr;
        DirectXFileDataAdapter* adapter = new DirectXFileDataAdapter(child);
        child->Release();
        if (!adapter)
            return E_OUTOFMEMORY;
        *object = static_cast<IDirectXFileData*>(adapter);
        return S_OK;
    }

    STDMETHOD(AddDataObject)(LPDIRECTXFILEDATA)
    {
        return E_NOTIMPL;
    }

    STDMETHOD(AddDataReference)(LPCSTR, const GUID*)
    {
        return E_NOTIMPL;
    }

    STDMETHOD(AddBinaryObject)(LPCSTR, const GUID*, LPCSTR, LPVOID, DWORD)
    {
        return E_NOTIMPL;
    }

    STDMETHOD(Resolve)(LPDIRECTXFILEDATA* data)
    {
        if (!data || !m_data)
            return E_POINTER;
        *data = static_cast<IDirectXFileData*>(new DirectXFileDataAdapter(m_data));
        return *data ? S_OK : E_OUTOFMEMORY;
    }

private:
    LONG m_refCount;
    ID3DXFileData* m_data;
    SIZE_T m_childIndex;
    bool m_locked;
    SIZE_T m_lockedSize;
    LPCVOID m_lockedData;
    GUID m_type;
};

class DirectXFileEnumAdapter : public IDirectXFileEnumObject
{
public:
    explicit DirectXFileEnumAdapter(ID3DXFileEnumObject* enumerator)
        : m_refCount(1), m_enumerator(enumerator), m_childIndex(0)
    {
        if (m_enumerator)
            m_enumerator->AddRef();
    }

    virtual ~DirectXFileEnumAdapter()
    {
        if (m_enumerator)
            m_enumerator->Release();
    }

    STDMETHOD(QueryInterface)(REFIID iid, LPVOID* object)
    {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (iid != IID_IUnknown && iid != IID_IDirectXFileEnumObject)
            return E_NOINTERFACE;
        *object = static_cast<IDirectXFileEnumObject*>(this);
        AddRef();
        return S_OK;
    }

    STDMETHOD_(ULONG, AddRef)()
    {
        return static_cast<ULONG>(InterlockedIncrement(&m_refCount));
    }

    STDMETHOD_(ULONG, Release)()
    {
        const ULONG count = static_cast<ULONG>(InterlockedDecrement(&m_refCount));
        if (count == 0)
            delete this;
        return count;
    }

    STDMETHOD(GetNextDataObject)(LPDIRECTXFILEDATA* data)
    {
        if (!data || !m_enumerator)
            return E_POINTER;
        *data = NULL;
        SIZE_T count = 0;
        HRESULT hr = m_enumerator->GetChildren(&count);
        if (FAILED(hr))
            return hr;
        if (m_childIndex >= count)
            return DXFILEERR_NOMOREOBJECTS;
        ID3DXFileData* child = NULL;
        hr = m_enumerator->GetChild(m_childIndex++, &child);
        if (FAILED(hr))
            return hr;
        *data = static_cast<IDirectXFileData*>(new DirectXFileDataAdapter(child));
        child->Release();
        return *data ? S_OK : E_OUTOFMEMORY;
    }

    STDMETHOD(GetDataObjectById)(REFGUID id, LPDIRECTXFILEDATA* data)
    {
        if (!data || !m_enumerator)
            return E_POINTER;
        *data = NULL;
        ID3DXFileData* nativeData = NULL;
        const HRESULT hr = m_enumerator->GetDataObjectById(id, &nativeData);
        if (FAILED(hr))
            return hr;
        *data = static_cast<IDirectXFileData*>(new DirectXFileDataAdapter(nativeData));
        nativeData->Release();
        return *data ? S_OK : E_OUTOFMEMORY;
    }

    STDMETHOD(GetDataObjectByName)(LPCSTR name, LPDIRECTXFILEDATA* data)
    {
        if (!data || !m_enumerator)
            return E_POINTER;
        *data = NULL;
        ID3DXFileData* nativeData = NULL;
        const HRESULT hr = m_enumerator->GetDataObjectByName(name, &nativeData);
        if (FAILED(hr))
            return hr;
        *data = static_cast<IDirectXFileData*>(new DirectXFileDataAdapter(nativeData));
        nativeData->Release();
        return *data ? S_OK : E_OUTOFMEMORY;
    }

private:
    LONG m_refCount;
    ID3DXFileEnumObject* m_enumerator;
    SIZE_T m_childIndex;
};

class DirectXFileAdapter : public IDirectXFile
{
public:
    explicit DirectXFileAdapter(ID3DXFile* file) : m_refCount(1), m_file(file)
    {
        if (m_file)
            m_file->AddRef();
    }

    virtual ~DirectXFileAdapter()
    {
        if (m_file)
            m_file->Release();
    }

    STDMETHOD(QueryInterface)(REFIID iid, LPVOID* object)
    {
        if (!object)
            return E_POINTER;
        *object = NULL;
        if (iid != IID_IUnknown && iid != IID_IDirectXFile)
            return E_NOINTERFACE;
        *object = static_cast<IDirectXFile*>(this);
        AddRef();
        return S_OK;
    }

    STDMETHOD_(ULONG, AddRef)()
    {
        return static_cast<ULONG>(InterlockedIncrement(&m_refCount));
    }

    STDMETHOD_(ULONG, Release)()
    {
        const ULONG count = static_cast<ULONG>(InterlockedDecrement(&m_refCount));
        if (count == 0)
            delete this;
        return count;
    }

    STDMETHOD(CreateEnumObject)(LPVOID source, DXFILELOADOPTIONS options, LPDIRECTXFILEENUMOBJECT* enumerator)
    {
        if (!source || !enumerator || !m_file)
            return E_POINTER;
        *enumerator = NULL;
        ID3DXFileEnumObject* nativeEnumerator = NULL;
        HRESULT hr = E_NOTIMPL;
        if (options == DXFILELOAD_FROMFILE)
        {
            hr = m_file->CreateEnumObject(source, D3DXF_FILELOAD_FROMFILE, &nativeEnumerator);
        }
        else if (options == DXFILELOAD_FROMMEMORY)
        {
            const DXFILELOADMEMORY* oldMemory = static_cast<const DXFILELOADMEMORY*>(source);
            D3DXF_FILELOADMEMORY memory = { oldMemory->lpMemory, static_cast<SIZE_T>(oldMemory->dSize) };
            hr = m_file->CreateEnumObject(&memory, D3DXF_FILELOAD_FROMMEMORY, &nativeEnumerator);
        }
        if (FAILED(hr))
            return hr;
        *enumerator = static_cast<IDirectXFileEnumObject*>(new DirectXFileEnumAdapter(nativeEnumerator));
        nativeEnumerator->Release();
        return *enumerator ? S_OK : E_OUTOFMEMORY;
    }

    STDMETHOD(CreateSaveObject)(LPCSTR, DXFILEFORMAT, LPDIRECTXFILESAVEOBJECT*)
    {
        return E_NOTIMPL;
    }

    STDMETHOD(RegisterTemplates)(LPVOID templates, DWORD size)
    {
        return m_file ? m_file->RegisterTemplates(templates, static_cast<SIZE_T>(size)) : E_POINTER;
    }

private:
    LONG m_refCount;
    ID3DXFile* m_file;
};
}

extern "C" HRESULT WINAPI DirectXFileCreate(LPDIRECTXFILE* file)
{
    if (!file)
        return E_POINTER;
    *file = NULL;
    ID3DXFile* nativeFile = NULL;
    const HRESULT hr = D3DXFileCreate(&nativeFile);
    if (FAILED(hr))
        return hr;
    *file = static_cast<IDirectXFile*>(new DirectXFileAdapter(nativeFile));
    nativeFile->Release();
    return *file ? S_OK : E_OUTOFMEMORY;
}
