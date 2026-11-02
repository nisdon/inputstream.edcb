/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "InputstreamSub.h"
#include "Commands.h"
#include <thread>
#include <chrono>

CInputstreamSub::CInputstreamSub(std::string nw_addr)
{
	CCommands::InitForTcp(nw_addr);
	m_tunerId = -1;
}
CInputstreamSub::~CInputstreamSub()
{
}
bool CInputstreamSub::Open(unsigned long long id)
{
	int proc;
	int tuner = SwitchNwChannel(id, &proc);
	if(tuner < 0)
		return false;

	std::this_thread::sleep_for(std::chrono::milliseconds(500));
	if(OpenRelayView(proc) < 0)
		return false;

	if(kodi::addon::GetSettingBoolean("use_tsread"))
		m_reader = std::make_unique<CStreamReaderTcpEx>(this);
	else
		m_reader = std::make_unique<CStreamReaderTcp>(this);
	m_demux = std::make_unique<Demuxer>(m_reader.get());
	if(!m_demux->Open())
	{
		m_demux = nullptr;
		m_reader = nullptr;
		return false;
	}
	return true;
}
void CInputstreamSub::Close()
{
	CloseNwChannel();
//	EDCB close socket using relay view.Then DO NOT CLOSE it here.
//	CloseRelayView();
	if(m_demux)
	{
		m_demux->Close();
		m_demux = nullptr;
		m_reader = nullptr;
	}
}
DEMUX_PACKET* CInputstreamSub::DemuxRead(kodi::addon::CInstanceInputStream* client)
{
	DEMUX_PACKET* pPacket;
	if(m_demux->DemuxRead(pPacket, client) != DMXR_ERROR_NO_ERROR)
		return nullptr;

	return pPacket;
}
bool CInputstreamSub::GetStream(int streamid, kodi::addon::InputstreamInfo& stream)
{
	return m_demux->GetStream(streamid, stream);
}
bool CInputstreamSub::OpenStream(int streamid)
{
	return m_demux->OpenStream(streamid);
}
int CInputstreamSub::SwitchNwChannel(unsigned long long ch_id, int* proc)
{
	int tuner = 0;
	for(; tuner < TUNER_COUNT_MAX; tuner++)
	{
		if(CCommands::PlayTvChannel(ch_id, tuner, CCommands::TVMODE_TCP, false) < 0)
			break;
	}
	if(TUNER_COUNT_MAX <= tuner)
		return SUB_ERROR_FAIL;

	int process = CCommands::PlayTvChannel(ch_id, tuner, CCommands::TVMODE_TCP);
	if(process < 0)
		return SUB_ERROR_FAIL;

	if(proc != NULL)
		*proc = process;

	m_tunerId = tuner;
	return tuner;
}
int CInputstreamSub::OpenRelayView(int process)
{
	return CCommands::OpenRelayView(process);
}
void CInputstreamSub::CloseNwChannel()
{
	CCommands::StopTvChannel(m_tunerId);
	m_tunerId = -1;
}
bool CInputstreamSub::GetStreamIds(std::vector<unsigned int>& ids)
{
	return m_demux->GetStreamIds(ids);
}

CStreamReaderTcpEx::CStreamReaderTcpEx(CInputstreamSub* client)
{
	servicefilter.SetAudio1Mode(8);
	servicefilter.SetProgramNumberOrIndex(-1);
	m_client = client;
}
int CStreamReaderTcpEx::ReadData(uint8_t* buf, int size)
{
	int filter_count;
	int retry = 10;
	while(retry)
	{
		int read_count = CCommands::ReadRelayView((char*)buf, m_readSize);
		for (int i = 0; i + 188 <= read_count; i += 188)
			servicefilter.AddPacket(buf + i);
		filter_count = servicefilter.GetPackets().size();
		if(filter_count || read_count <= 0)
			break;
		else
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
			servicefilter.ClearPackets();
		}
		--retry;
	}
	std::copy(servicefilter.GetPackets().begin(), servicefilter.GetPackets().end(), buf);
	servicefilter.ClearPackets();
	return filter_count;
}
CStreamReaderTcp::CStreamReaderTcp(CInputstreamSub* client)
{
	m_client = client;
}
int CStreamReaderTcp::ReadData(uint8_t* buf, int size)
{
	return CCommands::ReadRelayView((char*)buf, size);
}
