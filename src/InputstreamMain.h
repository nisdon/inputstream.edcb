/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "InputstreamSub.h"
#include <kodi/addon-instance/InputStream.h>
class ATTR_DLL_LOCAL CInputstreamEDCB : public kodi::addon::CInstanceInputStream
{
public:
	CInputstreamEDCB(const kodi::addon::IInstanceInfo& instance);
	~CInputstreamEDCB();
	void GetCapabilities(kodi::addon::InputstreamCapabilities& capabilities) override;
	bool Open(const kodi::addon::InputstreamProperty& props) override;
	void Close() override;
	DEMUX_PACKET* DemuxRead();
	bool GetStream(int streamid, kodi::addon::InputstreamInfo& stream);
	bool GetStreamIds(std::vector<unsigned int>& ids);
	void EnableStream(int streamid, bool enable);
	bool OpenStream(int streamid);
	CInputstreamSub* m_inputSub = nullptr;
};
