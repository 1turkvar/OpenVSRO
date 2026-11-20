#pragma once

// Helpers shared by the launcher's image windows and controls: every one of them draws through
// memory DCs that hold a back buffer or one of the launcher's images (Launcher/ImageResource.h).

// A memory DC compatible with hRefDC is attached to dc and a bitmap of nWidth x nHeight
// compatible with hRefDC is selected into it. Returns the DC's previous bitmap.
// BUG(LD-100): the bitmap's CBitmap calls DeleteObject while the bitmap is selected; GDI refuses
// and the handle is detached, so the bitmap is only freed when the process ends.
CBitmap* CreateBufferDC(CDC& dc, HDC hRefDC, int nWidth, int nHeight);

// As CreateBufferDC, with the launcher image pszImage selected (nothing selected when the image
// is not loaded). BUG(LD-100) as above.
CBitmap* CreateImageDC(CDC& dc, HDC hRefDC, const char* pszImage);

// Deletes a child window object the launcher created with new and clears the pointer.
template <class T>
void DeleteWindowObject(T*& pWnd)
{
    if (pWnd)
    {
        delete pWnd;
        pWnd = NULL;
    }
}
