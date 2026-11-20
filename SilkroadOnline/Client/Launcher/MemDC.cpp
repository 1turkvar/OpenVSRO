#include "Launcher/StdAfx.h"

#include "Launcher/MemDC.h"

#include "Launcher/ImageResource.h"

CBitmap* CreateBufferDC(CDC& dc, HDC hRefDC, int nWidth, int nHeight)
{
    CBitmap bitmap;
    dc.Attach(CreateCompatibleDC(hRefDC));
    bitmap.Attach(CreateCompatibleBitmap(hRefDC, nWidth, nHeight));
    CBitmap* pOld = dc.SelectObject(&bitmap);
    bitmap.DeleteObject();
    return pOld;
}

CBitmap* CreateImageDC(CDC& dc, HDC hRefDC, const char* pszImage)
{
    CBitmap bitmap;
    dc.Attach(CreateCompatibleDC(hRefDC));
    GetImageBitmap(pszImage, &bitmap);
    CBitmap* pOld = dc.SelectObject(&bitmap);
    bitmap.DeleteObject();
    return pOld;
}
