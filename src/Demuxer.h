/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <kodi/addon-instance/Inputstream.h>
#include <kodi/tools/EndTime.h>
#include <vector>
#include <memory>
#include <cstdint>
#include <queue>
#include <mutex>
extern "C" {
#include <libavformat/avformat.h>
#include <libavformat/avio.h>
#include <libavcodec/avcodec.h>
}
// DVD_TIME_BASE のフォールバック定義 (Kodi API のタイムベース単位: マイクロ秒1,000,000)
#ifndef DVD_TIME_BASE
#define DVD_TIME_BASE 1000000
#endif

#ifndef PVR_STREAM_TIME_BASE_NOPTS
#define PVR_STREAM_TIME_BASE_NOPTS (int64_t)0xFFF0000000000000L
#endif

enum DMXR_ERROR
{
	DMXR_ERROR_NO_ERROR = 0,
	DMXR_ERROR_FAILED = -1
};
	
// 抽象入力インターフェース（メモリやソケットからの TS データ供給用）
class IMemoryStreamReader
{
public:
	virtual ~IMemoryStreamReader() = default;
	// buf に最大 size バイト読み込み、実際に読めたバイト数を返す (EOF時は0,エラー時は負値)
	virtual int ReadData(uint8_t* buf, int size) = 0;
	virtual bool SeekBytePosition(int64_t offset, int whence) {return false;}
	virtual int64_t GetCurrentBytePosition() {return 0;}
	virtual int64_t GetFileSize() {return 0;}
};
class Demuxer
{
public:
	~Demuxer();
	bool Open();
	void Close();
	void Reset();
// Kodi PVR APIから呼び出される主要メソッド
	DMXR_ERROR DemuxRead(DEMUX_PACKET*& pPacket, kodi::addon::CInstanceInputStream* client);
	bool GetStream(int streamid, kodi::addon::InputstreamInfo& stream);
	bool SeekTime(double timeMs, bool backwards, double& startpts);
	bool GetStreamIds(std::vector<unsigned int>& ids);
	bool OpenStream(int streamid);

	// 時間を取得するヘルパー関数
	int64_t GetPtsStart() const { return m_firstPts; }
	int64_t GetPtsEnd() const { return m_firstPts + m_durationUs; }
	int64_t GetPtsCurrent() const { return m_currentPts; }
	void SetResumeTime(int64_t resume_time) { m_targetResumeTimeMs = resume_time; }
	bool IsOpen() const { return m_opened; }
	bool Aborted();
	IMemoryStreamReader* m_streamReader = nullptr;
private:
	static constexpr int SUBTITLE_DEFAULT_DURATION = 2800;
	int64_t ConvertPts(int64_t pts, const AVRational& time_base) const;
	AVFormatContext* m_fmtCtx = nullptr;
	AVIOContext* m_avioCtx = nullptr;
	uint8_t* m_avioBuffer = nullptr;
	const size_t m_avioBufferSize = 48128; // 188バイト * 256 (約47KB)
	bool m_opened = false;
	bool m_streamChanged = false;
	unsigned int m_lastStreamCount = 0;
	int64_t m_firstPts = PVR_STREAM_TIME_BASE_NOPTS;
	int64_t m_currentPts = PVR_STREAM_TIME_BASE_NOPTS;
	int64_t m_durationUs = 0; // マイクロ秒単位の総再生時間
	bool m_waitingForKeyframe = false;
	kodi::tools::CEndTime m_timeout;
	AVCodecContext* codec_ctx = nullptr;
	bool m_ResumePending = true;
	int64_t m_targetResumeTimeMs = 0;
};
