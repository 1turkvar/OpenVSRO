#include "SEFRenderData.h"

#include "IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// The EasyFx resource caches (unported).
extern void  ReleaseEFShape(DWORD hShape);                       // 0xCB7210
extern void  ReleaseEFStoredObject(DWORD hObject);               // 0xCB7180
extern DWORD AcquireEFStoredObjectByName(LString& name);         // 0xCB8770 (AcquireResourceByNameA)
extern DWORD AcquireEFShapeByName(LString& name);                // 0xCB87C0 (AcquireResourceByNameB)
extern void  GetEFShapeName(DWORD hShape, LString& name);        // 0xCB3A50 (GetMeshName)
extern void  GetEFStoredObjectName(DWORD hObject, LString& name);// 0xCB39E0 (GetStoredObjectName)

// 0xCBCC70
void SEFRenderData::SResource::ReleaseHandles()
{
    if (hShape)
    {
        ReleaseEFShape(hShape);
        hShape = 0;
    }
    for (size_t i = 0; i < hObjects.size(); ++i)
        ReleaseEFStoredObject(hObjects[i]);
    hObjects.clear();
}

// 0xCC2A90
SEFRenderData::~SEFRenderData()
{
    Reset();
}

// 0xCBCEB0
void SEFRenderData::Reset()
{
    states.SetDefaults();
    for (size_t i = 0; i < resources.size(); ++i)
    {
        delete resources[i];    // ~SResource 0xCBCDC0, then free
    }
    resources.clear();
}

// 0xCBF310
SEFRenderData::SResource* SEFRenderData::AddResource(LString& shapeName)
{
    SResource* pResource = new SResource;
    if (pResource->hShape)
        ReleaseEFShape(pResource->hShape);
    pResource->hShape = AcquireEFShapeByName(shapeName);
    resources.push_back(pResource);
    return pResource;
}

// 0xCC2380 (with 0xCC2270 / 0xCC21C0 inline)
IEESaveArchive& operator<<(IEESaveArchive& archive, SEFRenderData& data)
{
    archive.Write(&data.states, sizeof(data.states));
    int nCount = (int)data.resources.size();
    archive.Write(&nCount, 4);
    for (int i = 0; i < nCount; ++i)
    {
        SEFRenderData::SResource* pResource = data.resources[i];

        LString shapeName;
        if (pResource->hShape)
            GetEFShapeName(pResource->hShape, shapeName);
        archive.WriteString(shapeName);

        int nObjects = (int)pResource->hObjects.size();
        archive.Write(&nObjects, 4);
        for (int j = 0; j < nObjects; ++j)
        {
            LString objectName;
            GetEFStoredObjectName(pResource->hObjects[j], objectName);
            archive.WriteString(objectName);
        }
    }
    return archive;
}

// 0xCC3400 (with 0xCC32B0 / 0xCC2DE0 inline)
CJArchiveFm& operator>>(CJArchiveFm& archive, SEFRenderData& data)
{
    data.Reset();
    archive.Read(reinterpret_cast<char*>(&data.states), sizeof(data.states));
    if (data.states.dwCullMode == 2)
        data.states.dwCullMode = 3;     // old files: CULL_NONE becomes CULL_CCW

    int nCount;
    archive.ReadValue(nCount);
    data.resources.resize(nCount, NULL);
    for (int i = 0; i < nCount; ++i)
    {
        SEFRenderData::SResource* pResource = new SEFRenderData::SResource;
        data.resources[i] = pResource;

        LString shapeName;
        archive.ReadString(shapeName);
        pResource->hShape = AcquireEFShapeByName(shapeName);

        int nObjects;
        archive.ReadValue(nObjects);
        pResource->hObjects.resize(nObjects, 0);
        for (int j = 0; j < nObjects; ++j)
        {
            LString objectName;
            archive.ReadString(objectName);
            pResource->hObjects[j] = AcquireEFStoredObjectByName(objectName);
        }
    }
    return archive;
}
