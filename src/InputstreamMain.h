/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "InputstreamSub.h"
class ATTR_DLL_LOCAL CInputstreamEDCB : public kodi::addon::CInstanceInputStream
{
public:
	CInputstreamEDCB(const kodi::addon::IInstanceInfo& instance);
	~CInputstreamEDCB();
	void GetCapabilities(kodi::addon::InputstreamCapabilities& capabilities) override;
	bool Open(const kodi::addon::InputstreamProperty& props) override;
	void Close() override;
	DEMUX_PACKET* DemuxRead() override;
	bool GetStream(int streamid, kodi::addon::InputstreamInfo& stream) override;
	bool GetStreamIds(std::vector<unsigned int>& ids) override;
	void EnableStream(int streamid, bool enable) override;
	bool OpenStream(int streamid) override;
	int64_t LengthStream() override;
	bool IsRealTimeStream() override;
	bool DemuxSeekTime(double time, bool backwards, double& startpts) override;
	bool GetTimes(kodi::addon::InputstreamTimes& times) override;
	CInputstreamSub* m_inputSub = nullptr;
};
