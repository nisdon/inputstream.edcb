/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "Demuxer.h"
#include "servicefilter.hpp"
#include <memory>

#define SUB_ERROR_FAIL -1
#define SUB_ERROR_OK 0

class CInputstreamSub
{
public:
	CInputstreamSub(std::string nw_addr);
	~CInputstreamSub();
	bool Open(unsigned long long id);
	void Close();
	DEMUX_PACKET* DemuxRead(kodi::addon::CInstanceInputStream* client);
	bool GetStream(int streamid, kodi::addon::InputstreamInfo& stream);
	bool GetStreamIds(std::vector<unsigned int>& ids);
	bool OpenStream(int streamid);
	int SwitchNwChannel(unsigned long long ch_id, int* proc);
	int OpenRelayView(int process);
	void CloseNwChannel();
	friend class CStreamReaderTcp;
private:
	static constexpr int TUNER_COUNT_MAX = 8;
	int m_tunerId;
	std::unique_ptr<IMemoryStreamReader> m_reader = nullptr;
	std::unique_ptr<Demuxer> m_demux = nullptr;
};
class ATTR_DLL_LOCAL CStreamReaderTcp : public IMemoryStreamReader
{
public:
	CStreamReaderTcp(CInputstreamSub* client);
	int ReadData(uint8_t* buf, int size) override;
private:
	CInputstreamSub* m_client;
};
class ATTR_DLL_LOCAL CStreamReaderTcpEx : public IMemoryStreamReader
{
public:
	CStreamReaderTcpEx(CInputstreamSub* client);
	int ReadData(uint8_t* buf, int size) override;
private:
	const size_t m_readSize = 32712; // 188バイト * 174 (Buffer size = 188byte * 256)
	CInputstreamSub* m_client;
    CServiceFilter servicefilter;
};
