/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "InputStreamSub.h"

class ATTR_DLL_LOCAL CInputstreamSubTcp : public CInputstreamSub
{
public:
	CInputstreamSubTcp(std::string nw_addr);
	~CInputstreamSubTcp() override;
	bool Open(std::string id) override;
	void Close() override;
	DEMUX_PACKET* DemuxRead(kodi::addon::CInstanceInputStream* client) override;
	bool IsRealTimeStream() override { return true; }
	int SwitchNwChannel(unsigned long long ch_id, int* proc);
	int OpenRelayView(int process);
	void CloseNwChannel();
	friend class CStreamReaderTcp;
private:
	static constexpr int TUNER_COUNT_MAX = 8;
	int m_tunerId;
};
class ATTR_DLL_LOCAL CStreamReaderTcp : public IMemoryStreamReader
{
public:
	CStreamReaderTcp();
	int ReadData(uint8_t* buf, int size) override;
};
class ATTR_DLL_LOCAL CStreamReaderTcpEx : public IMemoryStreamReader
{
public:
	CStreamReaderTcpEx();
	int ReadData(uint8_t* buf, int size) override;
private:
	const size_t m_readSize = 32712; // 188バイト * 174 (Buffer size = 188byte * 256)
    CServiceFilter servicefilter;
};
