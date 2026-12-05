#include "Animation.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (ReadString / ReadValue / Read)

// 0xC00D90: the name, both vectors and the tracks construct empty (the original assigns the name a
// zero-length copy of an empty literal).
Animation::Animation()
    : m_dwHeader20(0)
    , m_dwHeader24(0)
    , m_dwHeader28(1)
{
}

// 0xC01550: the original erases the tracks, frees the handle vector, tidies the track vector and frees
// the name; the members' own destructors do the same.
Animation::~Animation()
{
}

// 0xC014E0
void Animation::ClearTracks()
{
    m_tracks.erase(m_tracks.begin(), m_tracks.end());
}

// 0xC00E20
int Animation::GetTrackCount() const
{
    return static_cast<int>(m_tracks.size());
}

// 0xC01CA0
void Animation::ReadFromArchive(CJArchiveFm& ar)
{
    ar.ReadString(m_strName);
    ar.ReadValue(m_dwHeader20);
    ar.ReadValue(m_dwHeader24);
    ar.ReadValue(m_dwHeader28);

    int nBones;
    ar.ReadValue(nBones);
    m_vecBoneHandles.reserve(nBones);
    m_vecBoneHandles.resize(nBones, 0);
    if (nBones > 0)
        ar.Read(reinterpret_cast<char*>(&m_vecBoneHandles[0]), 4 * nBones);

    int nTracks;
    ar.ReadValue(nTracks);
    m_tracks.resize(nTracks);
    for (int i = 0; i < nTracks; ++i)
        m_tracks[i].ReadFromArchive(ar);
}
