/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "InputstreamSubFile.h"
#include <thread>
#include <chrono>

CInputstreamSubFile::CInputstreamSubFile(std::string nw_addr) : CInputstreamSub(nw_addr)
{
}
CInputstreamSubFile::~CInputstreamSubFile()
{
}
bool CInputstreamSubFile::Open(std::string id)
{
	if(!m_file.OpenFile(id, ADDON_READ_AUDIO_VIDEO | ADDON_READ_NO_CACHE))
		return false;

	if(kodi::addon::GetSettingBoolean("use_tsread"))
		m_reader = std::make_unique<CStreamReaderFileEx>(&m_file);
	else
		m_reader = std::make_unique<CStreamReaderFile>(&m_file);
	m_demux->m_streamReader = m_reader.get();
	if(!m_demux->Open())
	{
		m_demux = nullptr;
		m_reader = nullptr;
		return false;
	}
	return true;
}
void CInputstreamSubFile::Close()
{
	CCommands::SendResumePotition(m_currentPos, (int)(LengthStream() / 1000000));
	
	m_file.Close();
	CInputstreamSub::Close();
}
DEMUX_PACKET* CInputstreamSubFile::DemuxRead(kodi::addon::CInstanceInputStream* client)
{
	DEMUX_PACKET* pPacket;
	if(m_demux->DemuxRead(pPacket, client) != DMXR_ERROR_NO_ERROR)
		return nullptr;

	return pPacket;
}
int64_t CInputstreamSubFile::LengthStream()
{
	int64_t length = -1;
	if (m_demux->GetPtsEnd() >= m_demux->GetPtsStart())
		length = static_cast<int64_t>(m_demux->GetPtsEnd() - m_demux->GetPtsStart());

	return length;
}
bool CInputstreamSubFile::GetTimes(kodi::addon::InputstreamTimes& times)
{
	times.SetStartTime((m_demux->GetPtsCurrent() - m_demux->GetPtsStart())  / 1000);
	times.SetPtsStart(0);
	times.SetPtsBegin(0);
	times.SetPtsEnd(m_demux->GetPtsEnd() - m_demux->GetPtsStart());

	m_currentPos = (m_demux->GetPtsCurrent() - m_demux->GetPtsStart())  / 1000000;
	return true;
}
bool CInputstreamSubFile::DemuxSeekTime(double time, bool backwards, double& startpts)
{
	if(m_demux->GetPtsStart() == PVR_STREAM_TIME_BASE_NOPTS)
	{	// set resume time
		m_demux->SetResumeTime(time);
		return false;
	}
	return m_demux->SeekTime(time, backwards, startpts);
}

CStreamReaderFile::CStreamReaderFile(kodi::vfs::CFile* pfile) : m_pfile(pfile)
{
}
int CStreamReaderFile::ReadData(uint8_t* buf, int size)
{
	return m_pfile->Read(buf, size);
}
bool CStreamReaderFile::SeekBytePosition(int64_t offset, int whence)
{
	return m_pfile->Seek(offset, whence);
}
int64_t CStreamReaderFile::GetCurrentBytePosition()
{
	int64_t ret = m_pfile->GetPosition();
	return ret;
//	return m_pfile->GetPosition();
}
int64_t CStreamReaderFile::GetFileSize()
{
	return m_pfile->GetLength();
}

CStreamReaderFileEx::CStreamReaderFileEx(kodi::vfs::CFile* pfile) : m_pfile(pfile)
{
	servicefilter.SetAudio1Mode(8);
	servicefilter.SetProgramNumberOrIndex(-1);
}
int CStreamReaderFileEx::ReadData(uint8_t* buf, int size)
{
	int filter_count;
	int retry = 10;
	while(retry)
	{
		int read_count = m_pfile->Read(buf, m_readSize);
		for (int i = 0; i + 188 <= read_count; i += 188)
			servicefilter.AddPacket(buf + i);
		filter_count = servicefilter.GetPackets().size();
		if(filter_count || read_count <= 0)
			break;
		else
			servicefilter.ClearPackets();
		--retry;
	}
	std::copy(servicefilter.GetPackets().begin(), servicefilter.GetPackets().end(), buf);
	servicefilter.ClearPackets();
	return filter_count;
}
bool CStreamReaderFileEx::SeekBytePosition(int64_t offset, int whence)
{
	return m_pfile->Seek(offset, whence);
}
int64_t CStreamReaderFileEx::GetCurrentBytePosition()
{
	return m_pfile->GetPosition();
}
int64_t CStreamReaderFileEx::GetFileSize()
{
	return m_pfile->GetLength();
}
