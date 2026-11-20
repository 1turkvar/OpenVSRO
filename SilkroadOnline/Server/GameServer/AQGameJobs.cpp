#include "GameServer/AQGameJobs.h"

AQ_JOB_POOL(AQ_COSManipulator);
AQ_JOB_POOL(AQ_TrainingCampQuery);
AQ_JOB_POOL(AQ_GuildQuery);
AQ_JOB_POOL(AQ_GameWorld);
AQ_JOB_POOL(AQ_BrutalQuery);

AQ_COSManipulator::AQ_COSManipulator()
{
    m_nType = AQ_TYPE_COS_MANIPULATOR;
    m_dw2C = 0;
    m_n28 = -1;
}

AQ_TrainingCampQuery::AQ_TrainingCampQuery()
{
    m_nType = AQ_TYPE_TRAINING_CAMP_QUERY;
    m_n28 = 3;
}

AQ_GuildQuery::AQ_GuildQuery()
{
    m_nType = AQ_TYPE_GUILD_QUERY;
    m_n28 = 1;
    m_dw2C = 0;
    m_dw30 = 0;
    m_dw38 = 0;
    m_dw3C = 0;
}

AQ_GameWorld::AQ_GameWorld()
{
    m_nType = AQ_TYPE_GAME_WORLD;
    m_n28 = 2;
    m_dw54 = 0;
    m_dw30 = 0;
    m_dw34 = 0;
}

AQ_BrutalQuery::AQ_BrutalQuery()
{
    m_nType = AQ_TYPE_BRUTAL_QUERY;
}
