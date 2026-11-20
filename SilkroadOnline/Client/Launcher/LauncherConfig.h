#pragma once

// Configuration the launcher reads from Media.pk2 at start-up (CBSClientApp::InitInstance).
// Declared here for the application; defined by the configuration code (type.txt 0x444de0,
// launcher\refresources.txt 0x446cb0, launcher\reflinkurl.txt 0x4470f0).

class IGFXFileManager;

// Service of the client: the first quoted word of type.txt ("Korea", "Chinese", "Taiwan",
// "Japan", "Global", "Vietnam").
enum LAUNCHER_SERVICE
{
    SERVICE_KOREA       = 0,
    SERVICE_CHINESE     = 1,
    SERVICE_TAIWAN      = 2,    // shows CAgreement before the launcher starts
    SERVICE_JAPAN       = 3,
    SERVICE_GLOBAL      = 4,
    SERVICE_VIETNAM     = 5,
};

// 0x4b8f90
extern int g_nServiceType;

// 0x444de0: reads type.txt from pMedia and sets g_nServiceType.
void LoadServiceType(IGFXFileManager* pMedia);
// 0x446cb0: reads launcher\refresources.txt from pMedia.
bool LoadRefResources(IGFXFileManager* pMedia);
// 0x4470f0: reads launcher\reflinkurl.txt from pMedia.
bool LoadRefLinkUrl(IGFXFileManager* pMedia);
