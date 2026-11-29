/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "InputStreamSub.h"
#include <kodi/Filesystem.h>

class ATTR_DLL_LOCAL CInputstreamSubFile : public CInputstreamSub
{
public:
	CInputstreamSubFile(std::string nw_addr);
	~CInputstreamSubFile() override;
	bool Open(std::string id) override;
	void Close() override;
	DEMUX_PACKET* DemuxRead(kodi::addon::CInstanceInputStream* client) override;
	int64_t LengthStream() override;
	bool IsRealTimeStream() override { return false; }
	bool GetTimes(kodi::addon::InputstreamTimes& times) override;
	bool DemuxSeekTime(double time, bool backwards, double& startpts) override;
private:
	kodi::vfs::CFile m_file;
	int m_currentPos;
};
class ATTR_DLL_LOCAL CStreamReaderFile : public IMemoryStreamReader
{
public:
	CStreamReaderFile(kodi::vfs::CFile* pfile);
	int ReadData(uint8_t* buf, int size) override;
	bool SeekBytePosition(int64_t offset, int whence) override;
	int64_t GetCurrentBytePosition() override;
	int64_t GetFileSize() override;
private:
	kodi::vfs::CFile* m_pfile;
};

class ATTR_DLL_LOCAL CStreamReaderFileEx : public IMemoryStreamReader
{
public:
	CStreamReaderFileEx(kodi::vfs::CFile* pfile);
	int ReadData(uint8_t* buf, int size) override;
	bool SeekBytePosition(int64_t offset, int whence) override;
	int64_t GetCurrentBytePosition() override;
	int64_t GetFileSize() override;
private:
	const size_t m_readSize = 32712; // 188バイト * 174 (Buffer size = 188byte * 256)
    CServiceFilter servicefilter;
	kodi::vfs::CFile* m_pfile;
};
