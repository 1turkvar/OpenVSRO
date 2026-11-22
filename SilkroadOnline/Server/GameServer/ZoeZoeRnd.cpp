#include "GameServer/ZoeZoeRnd.h"

// sub_599BE0
CZoeZoeRnd::CZoeZoeRnd()
{
}

// sub_599C40: the source clears the map in the destructor body before the member goes.
CZoeZoeRnd::~CZoeZoeRnd()
{
    m_mapBias.clear();
}
