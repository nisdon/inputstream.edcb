/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "InputstreamMain.h"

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
	capabilities.SetMask(INPUTSTREAM_SUPPORTS_IDEMUX);
}

bool CInputstreamEDCB::Open(const kodi::addon::InputstreamProperty& props)
{
	std::map<std::string, std::string> prop_map = props.GetProperties();
	unsigned long long sid = std::stoull(prop_map["inputstream.edcb.sid"]);
	std::string url = props.GetURL();
	m_inputSub = new CInputstreamSub(url);
	if(!m_inputSub->Open(sid))
		return false;

	return true;
}
void CInputstreamEDCB::Close()
{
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
//	return false;
	return m_inputSub->OpenStream(streamid);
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
