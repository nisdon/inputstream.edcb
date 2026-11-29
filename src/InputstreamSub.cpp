/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "InputstreamSub.h"

CInputstreamSub::CInputstreamSub(std::string nw_addr)
{
	CCommands::InitForTcp(nw_addr);
	m_demux = std::make_unique<Demuxer>();
}
CInputstreamSub::~CInputstreamSub()
{
	Close();
}
bool CInputstreamSub::Open(std::string id)
{
	return false;
}
void CInputstreamSub::Close()
{
	if(m_demux)
	{
		m_demux->Close();
		m_demux = nullptr;
		m_reader = nullptr;
	}
}
DEMUX_PACKET* CInputstreamSub::DemuxRead(kodi::addon::CInstanceInputStream* client)
{
	return nullptr;
}
bool CInputstreamSub::GetStream(int streamid, kodi::addon::InputstreamInfo& stream)
{
	return m_demux->GetStream(streamid, stream);
}
bool CInputstreamSub::OpenStream(int streamid)
{
	return m_demux->OpenStream(streamid);
}
bool CInputstreamSub::GetStreamIds(std::vector<unsigned int>& ids)
{
	return m_demux->GetStreamIds(ids);
}
