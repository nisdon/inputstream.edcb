/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "Commands.h"
#include "Demuxer.h"
#include "servicefilter.hpp"
#include <memory>

#define SUB_ERROR_FAIL -1
#define SUB_ERROR_OK 0

class ATTR_DLL_LOCAL CInputstreamSub
{
public:
	CInputstreamSub(std::string nw_addr);
	virtual ~CInputstreamSub();
	virtual bool Open(std::string id);
	virtual void Close();
	virtual DEMUX_PACKET* DemuxRead(kodi::addon::CInstanceInputStream* client);
	virtual bool GetStream(int streamid, kodi::addon::InputstreamInfo& stream);
	virtual bool GetStreamIds(std::vector<unsigned int>& ids);
	virtual bool OpenStream(int streamid);
	virtual int64_t LengthStream() { return -1; }
	virtual bool IsRealTimeStream() { return true; }
	virtual bool GetTimes(kodi::addon::InputstreamTimes& times) { return false; }
	virtual bool DemuxSeekTime(double time, bool backwards, double& startpts) { return false; }
protected:
	std::unique_ptr<IMemoryStreamReader> m_reader = nullptr;
	std::unique_ptr<Demuxer> m_demux = nullptr;
};
