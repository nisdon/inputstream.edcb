/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "InputstreamMain.h"
#include "InputstreamSubTcp.h"
#include "InputstreamSubFile.h"

CInputstreamEDCB::CInputstreamEDCB(const kodi::addon::IInstanceInfo& instance)
	: kodi::addon::CInstanceInputStream(instance)
{
}
CInputstreamEDCB::~CInputstreamEDCB()
{
	if(!m_inputSub)
	{
		delete m_inputSub;
		m_inputSub = nullptr;
	}
}

void CInputstreamEDCB::GetCapabilities(kodi::addon::InputstreamCapabilities& capabilities)
{
	if(m_inputSub->IsRealTimeStream())
		capabilities.SetMask(INPUTSTREAM_SUPPORTS_IDEMUX);
	else
		capabilities.SetMask(INPUTSTREAM_SUPPORTS_IDEMUX | INPUTSTREAM_SUPPORTS_SEEK | INPUTSTREAM_SUPPORTS_ITIME |
							 INPUTSTREAM_SUPPORTS_PAUSE);
}

bool CInputstreamEDCB::Open(const kodi::addon::InputstreamProperty& props)
{
	std::map<std::string, std::string> prop_map = props.GetProperties();
	std::string id;
	std::string url = props.GetURL();
	for(const auto& pair : prop_map)
	{
		if(pair.first == "inputstream.edcb.sid")
		{
			id = pair.second;
			m_inputSub = new CInputstreamSubTcp(url);
			break;
		}
		else if(pair.first == "inputstream.edcb.recfile")
		{
			id = pair.second;
			m_inputSub = new CInputstreamSubFile(url);
			break;
		}
	}
	if(id.empty())
		return false;

	if(!m_inputSub->Open(id))
		return false;

	return true;
}
void CInputstreamEDCB::Close()
{
	if(m_inputSub)
		m_inputSub->Close();
}
DEMUX_PACKET* CInputstreamEDCB::DemuxRead()
{
	DEMUX_PACKET* p = m_inputSub->DemuxRead(this);
	return p;
}
bool CInputstreamEDCB::GetStream(int streamid, kodi::addon::InputstreamInfo& stream)
{
	return m_inputSub->GetStream(streamid, stream);
}
bool CInputstreamEDCB::GetStreamIds(std::vector<unsigned int>& ids)
{
	return m_inputSub->GetStreamIds(ids);
}
void CInputstreamEDCB::EnableStream(int streamid, bool enable)
{
}
bool CInputstreamEDCB::OpenStream(int streamid)
{
	return m_inputSub->OpenStream(streamid);
}
int64_t CInputstreamEDCB::LengthStream()
{
	return m_inputSub->LengthStream();
}
bool CInputstreamEDCB::IsRealTimeStream()
{
	return m_inputSub->IsRealTimeStream();
}
bool CInputstreamEDCB::GetTimes(kodi::addon::InputstreamTimes& times)
{
	return m_inputSub->GetTimes(times);
}
bool CInputstreamEDCB::DemuxSeekTime(double time, bool backwards, double& startpts)
{
	return m_inputSub->DemuxSeekTime(time, backwards, startpts);
}
//----------------------------------------------------------------------
class ATTR_DLL_LOCAL CMyAddon
	: public kodi::addon::CAddonBase
{
public:
	CMyAddon() = default;
	ADDON_STATUS CreateInstance(const kodi::addon::IInstanceInfo& instance,
								KODI_ADDON_INSTANCE_HDL& hdl) override
	{
		if (instance.IsType(ADDON_INSTANCE_INPUTSTREAM))
		{
			hdl = new CInputstreamEDCB(instance);
			return ADDON_STATUS_OK;
		}
		return ADDON_STATUS_NOT_IMPLEMENTED;
	}
};

ADDONCREATOR(CMyAddon)
