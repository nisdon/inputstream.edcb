/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "InputstreamSubTcp.h"
#include <thread>
#include <chrono>

CInputstreamSubTcp::CInputstreamSubTcp(std::string nw_addr) : CInputstreamSub(nw_addr)
{
	m_tunerId = -1;
}
CInputstreamSubTcp::~CInputstreamSubTcp()
{
}
bool CInputstreamSubTcp::Open(std::string id)
{
	unsigned long long sid = std::stoull(id);
	int proc;
	int tuner = SwitchNwChannel(sid, &proc);
	if(tuner < 0)
		return false;

	std::this_thread::sleep_for(std::chrono::milliseconds(500));
	if(OpenRelayView(proc) < 0)
		return false;

	if(kodi::addon::GetSettingBoolean("use_tsread"))
		m_reader = std::make_unique<CStreamReaderTcpEx>();
	else
		m_reader = std::make_unique<CStreamReaderTcp>();
	m_demux->m_streamReader = m_reader.get();
	if(!m_demux->Open())
	{
		m_demux = nullptr;
		m_reader = nullptr;
		return false;
	}
	return true;
}
void CInputstreamSubTcp::Close()
{
	CloseNwChannel();
//	EDCB close socket using relay view.Then DO NOT CLOSE it here.
//	CloseRelayView();
	CInputstreamSub::Close();
}
DEMUX_PACKET* CInputstreamSubTcp::DemuxRead(kodi::addon::CInstanceInputStream* client)
{
	DEMUX_PACKET* pPacket;
	if(m_demux->DemuxRead(pPacket, client) != DMXR_ERROR_NO_ERROR)
		return nullptr;

	return pPacket;
}
int CInputstreamSubTcp::SwitchNwChannel(unsigned long long ch_id, int* proc)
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
int CInputstreamSubTcp::OpenRelayView(int process)
{
	return CCommands::OpenRelayView(process);
}
void CInputstreamSubTcp::CloseNwChannel()
{
	CCommands::StopTvChannel(m_tunerId);
	m_tunerId = -1;
}
CStreamReaderTcpEx::CStreamReaderTcpEx()
{
	servicefilter.SetAudio1Mode(8);
	servicefilter.SetProgramNumberOrIndex(-1);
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
CStreamReaderTcp::CStreamReaderTcp()
{
}
int CStreamReaderTcp::ReadData(uint8_t* buf, int size)
{
	return CCommands::ReadRelayView((char*)buf, size);
}
