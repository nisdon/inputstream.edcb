/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "Demuxer.h"
#include <cstring>
#include <thread>
#include <chrono>



std::string FormatAssTime(int64_t ms)
{
	if(ms < 0) ms = 0;
	int64_t total_seconds = ms / 1000;
	int centiseconds = (ms % 1000) / 10;
	int hours = total_seconds / 3600;
	int minutes = (total_seconds % 3600) / 60;
	int seconds = total_seconds % 60;

	std::ostringstream oss;
	oss << std::setw(2) << std::setfill('0') << hours << ":"
		<< std::setw(2) << std::setfill('0') << minutes << ":"
		<< std::setw(2) << std::setfill('0') << seconds << ":"
		<< std::setw(2) << std::setfill('0') << centiseconds;
	return oss.str();
}

Demuxer::~Demuxer()
{
	Close();
}
static int interrupt_cb(void* opaque)
{
	Demuxer* demuxer = static_cast<Demuxer*>(opaque);
	if (demuxer && demuxer->Aborted())
		return 1;
	return 0;
}
// FFmpegからのシークコールバック
int64_t static SeekCallback(void* opaque, int64_t offset, int whence)
{
	if (interrupt_cb(opaque))
		return AVERROR_EXIT;

	auto* self = static_cast<Demuxer*>(opaque);
	auto* reader = self->m_streamReader;
	// FFmpegからファイルサイズを問合せされた場合
	if(whence == AVSEEK_SIZE)
		return reader->GetFileSize();
	else
		return reader->SeekBytePosition(offset, whence & ~AVSEEK_FORCE);
//	return reader->GetCurrentBytePosition();
}
// FFmpegからの読み込みコールバック
int static ReadCallback(void* opaque, uint8_t* buf, int buf_size)
{
	if (interrupt_cb(opaque))
		return AVERROR_EXIT;

	auto* self = static_cast<Demuxer*>(opaque);
	int bytesRead = self->m_streamReader->ReadData(buf, buf_size);
	if (bytesRead == 0) {
		return AVERROR_EOF;
	}
	return bytesRead;
}

bool Demuxer::Aborted()
{
	if (m_timeout.IsTimePast())
		return true;

	return false;
}
bool Demuxer::Open()
{
	Close();
	if (!m_streamReader) return false;
	// 1. FFmpeg 内部 IO バッファの確保 (av_malloc必須)
	m_avioBuffer = static_cast<uint8_t*>(av_malloc(m_avioBufferSize));
	if (!m_avioBuffer) return false;
	// 2. AVIOContext の生成
	m_timeout.Set(30000);
	m_avioCtx = avio_alloc_context(
		m_avioBuffer,
		static_cast<int>(m_avioBufferSize),
		0, // 読み込み専用
		this, // opaque (thisポインタ)
		&ReadCallback,
		nullptr, // write_packet
		&SeekCallback // seek
//		nullptr // seek
		);
	if (!m_avioCtx) {
		av_freep(&m_avioBuffer);
		return false;
	}
	// 3. AVFormatContext の割り当て
	m_fmtCtx = avformat_alloc_context();
	if (!m_fmtCtx) {
		Close();
		return false;
	}
	// シーク不可ストリームとして指定
//	m_avioCtx->seekable = 1;
//	m_fmtCtx->flags |= AVFMT_FLAG_CUSTOM_IO;
	m_fmtCtx->pb = m_avioCtx;
	m_avioCtx->seekable = AVIO_SEEKABLE_NORMAL;
	// MPEG-2 TS フォーマットを明示的に指定して解析処理を高速化
	const AVInputFormat* mpegtsFmt = av_find_input_format("mpegts");

	// 解析用のデータの探索上限（probesize / max_analyze_duration）の調整
	// TSストリームのAT/PMTやESヘッダーが見つかるまで十分にデータを読むように設定します
	m_fmtCtx->probesize = 2000000;				// デフォルト（8MB）より少し絞るか必要に応じて調整
	m_fmtCtx->max_analyze_duration = 2000000;	// 2秒分（マイクロ秒単位）

	// 入力ストリームオープン（カスタムIOの場合はファイル名に nullptr）
	if (avformat_open_input(&m_fmtCtx, nullptr, mpegtsFmt, nullptr) < 0) {
		Close();
		return false;
	}
	// PAT/PMT 等の解析
	if (avformat_find_stream_info(m_fmtCtx, nullptr) < 0) {
		Close();
		return false;
	}
	avformat_flush(m_fmtCtx);
	m_timeout.SetInfinite();

	// FFmpegからDuration（AV_TIME_BASE: マイクロ秒）を取得
	if (m_fmtCtx->duration != AV_NOPTS_VALUE) {
		m_durationUs = m_fmtCtx->duration; // 1000000マイクロ秒単位
	} else {
		m_durationUs = 0;
	}
	m_firstPts = PVR_STREAM_TIME_BASE_NOPTS;
	
	m_lastStreamCount = m_fmtCtx->nb_streams;
	m_opened = true;
	m_streamChanged = false;
//	m_streamChanged = true;

	if(kodi::addon::GetSettingBoolean("use_aribb24"))
	{
		const AVCodec* codec = avcodec_find_decoder(AV_CODEC_ID_ARIB_CAPTION);
		codec_ctx = avcodec_alloc_context3(codec);
		// 必要に応じてオプション（ASS出力や全角英数置換など）を辞書で渡せる
		AVDictionary* opts = nullptr;
		av_dict_set(&opts, "sub_type", "ass", 0); // ASS形式を指定 (デフォルトでもass)
		av_dict_set_int(&opts, "ass_single_rect", 1, 0);
		av_dict_set_int(&opts, "ignore_ruby", 1, 0);
		av_dict_set_int(&opts, "ignore_background", 1, 0);
		if (avcodec_open2(codec_ctx, codec, &opts) < 0) {
			// エラー処理
			avcodec_free_context(&codec_ctx);
			codec_ctx = nullptr;
		}
		av_dict_free(&opts);
	}
	return true;
}
void Demuxer::Close()
{
	if (m_fmtCtx) {
		avformat_close_input(&m_fmtCtx);
		m_fmtCtx = nullptr;
	}
	if (m_avioCtx) {
		// avio_context_free により内部の m_avioBuffer も自動解放される
		avio_context_free(&m_avioCtx);
		m_avioCtx = nullptr;
		m_avioBuffer = nullptr;
	}
	if (codec_ctx) {
		avcodec_free_context(&codec_ctx);
		codec_ctx = nullptr;
	}
	m_opened = false;
	m_streamChanged = false;
	m_lastStreamCount = 0;
}
void Demuxer::Reset()
{
	if (m_fmtCtx) {
		av_seek_frame(m_fmtCtx, -1, 0, AVSEEK_FLAG_ANY);
		avformat_flush(m_fmtCtx);
	}
}
// タイムスタンプを FFmpeg TimeBase から Kodi DVD_TIME_BASE (マイクロ秒) へスケーリング
int64_t Demuxer::ConvertPts(int64_t pts, const AVRational& time_base) const
{
	if (pts == AV_NOPTS_VALUE) {
		return STREAM_NOPTS_VALUE; // KodiのNOPTS扱い
	}
	return av_rescale_q(pts, time_base, {1, DVD_TIME_BASE});
}
DMXR_ERROR Demuxer::DemuxRead(DEMUX_PACKET*& pPacket, kodi::addon::CInstanceInputStream* client)
{
	pPacket = nullptr;
	if (!m_opened || !m_fmtCtx) {
		return DMXR_ERROR_FAILED;
	}
	// ストリーム構成変更の通知要求がある場合
	if (m_streamChanged) {
		m_streamChanged = false;
		pPacket = client->AllocateDemuxPacket(0);
		if (!pPacket) return DMXR_ERROR_FAILED;
		pPacket->iStreamId = DEMUX_SPECIALID_STREAMCHANGE;
		return DMXR_ERROR_NO_ERROR;
	}

	AVPacket* avPacket = av_packet_alloc();
	if (!avPacket) return DMXR_ERROR_FAILED;
	// timeout reads after 100ms
	m_timeout.Set(20000);
	int ret = av_read_frame(m_fmtCtx, avPacket);
	m_timeout.SetInfinite();

	if (ret < 0) {
		av_packet_free(&avPacket);
#if 1
		// タイムシフトで追記待ちが発生した場合
		if(m_fmtCtx->pb) {
			m_fmtCtx->pb->eof_reached = 0;
			m_fmtCtx->pb->error = 0;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		return DMXR_ERROR_FAILED;
#else
		// 通常ファイル
		if (ret == AVERROR_EOF) {
			return DMXR_ERROR_NO_ERROR; // 正常なEOF
		}
#endif
		return DMXR_ERROR_FAILED;
	}
	// 非再生ストリームは破棄
	AVStream* stream = m_fmtCtx->streams[avPacket->stream_index];
	if(stream->codecpar->codec_type == AVMEDIA_TYPE_DATA ||
	   stream->codecpar->codec_type == AVMEDIA_TYPE_ATTACHMENT ||
	   stream->codecpar->codec_type == AVMEDIA_TYPE_UNKNOWN)
	{
		av_packet_free(&avPacket);
		pPacket = client->AllocateDemuxPacket(0);
		if (!pPacket) return DMXR_ERROR_FAILED;
		return DMXR_ERROR_NO_ERROR;
	}

	// 新しい PMT によるストリーム増加の検知
	if (m_fmtCtx->nb_streams != m_lastStreamCount) {
		m_lastStreamCount = m_fmtCtx->nb_streams;
		m_streamChanged = true; // 次回の DemuxRead で SPECIALID を返却させる
	}

	if(stream->codecpar->codec_type == AVMEDIA_TYPE_SUBTITLE && codec_ctx)
	{
		AVSubtitle sub;
		int got_subtitle = 0;
		// パケットをデコード
		int ret = avcodec_decode_subtitle2(codec_ctx, &sub, &got_subtitle, avPacket);
		if (ret >= 0 && got_subtitle)
		{
			AVSubtitleRect* rect = sub.rects[0];
			// ASS形式の文字列が格納されている場合
			if (rect->type == SUBTITLE_ASS && rect->ass) {
				std::string ass_text(rect->ass); // 例: "Dialogue:0,0:01:20.00,0:01:25.00,..."
				std::string layer_text = "0";
//				int pos = ass_text.find_first_of(',');
//				if(0 < pos)
//					layer_text = ass_text.substr(0, pos);
				int pos = ass_text.find_first_of('{');
				std::string row_text;
				if(0 < pos)
					row_text = ass_text.substr(pos);
				int64_t start_ms_ = ConvertPts(avPacket->pts, stream->time_base);
				int64_t start_ms = (start_ms_ - m_firstPts) / 1000; // または sub.pts から算出
				int64_t duration_ms = (sub.end_display_time == 0xffffffff)?
					SUBTITLE_DEFAULT_DURATION :
					sub.end_display_time - sub.start_display_time; // ミリ秒
				if(duration_ms < 0)	duration_ms = 0;
				int64_t end_ms = start_ms + duration_ms;
	
				// タイムスタンプをASS形式に変換
				std::string start_str = FormatAssTime(start_ms);
				std::string end_str = FormatAssTime(end_ms);
				std::string dialogue_line = "Dialogue:" + layer_text +"," + start_str + "," + end_str + ",Default,,0,0,0,," + row_text;
				int data_size = dialogue_line.size() + 1;
				pPacket = client->AllocateDemuxPacket(data_size);
				if (!pPacket) {
					av_packet_free(&avPacket);
					return DMXR_ERROR_FAILED;
				}
				// ペイロード領域にASS文字列をコピー
				pPacket->iSize = data_size; // データサイズ
				std::memcpy(pPacket->pData, dialogue_line.c_str(), data_size);
			}
			avsubtitle_free(&sub);
		}
		if(!pPacket)
		{
			avsubtitle_free(&sub);
			av_packet_free(&avPacket);
			pPacket = client->AllocateDemuxPacket(0);
			if (!pPacket) return DMXR_ERROR_FAILED;
			return DMXR_ERROR_NO_ERROR;
		}
	}
	else
	{	
		pPacket = client->AllocateDemuxPacket(avPacket->size);
		if (!pPacket) {
			av_packet_free(&avPacket);
			return DMXR_ERROR_FAILED;
		}
		// ペイロードコピーとメタデータ設定
		std::memcpy(pPacket->pData, avPacket->data, avPacket->size);
		pPacket->iSize = avPacket->size;
	}
	pPacket->iStreamId = avPacket->stream_index; // AVStream のインデックスを StreamID とする
	// PTS / DTS / Duration 変換
	int64_t rowPts = ConvertPts(avPacket->pts, stream->time_base);
	int64_t rowDts = ConvertPts(avPacket->dts, stream->time_base);
	// 最初の有効なPTSを保持する
	if(m_firstPts == PVR_STREAM_TIME_BASE_NOPTS && rowPts != PVR_STREAM_TIME_BASE_NOPTS) {
		// 安定して取得できるようVIDEOストリームに絞る
		if(stream->codecpar->codec_type == AVMEDIA_TYPE_VIDEO)
			m_firstPts = rowPts;
	}
	if (rowPts != PVR_STREAM_TIME_BASE_NOPTS && m_firstPts != PVR_STREAM_TIME_BASE_NOPTS) {
		pPacket->pts = rowPts - m_firstPts;
//		m_currentPts = pPacket->pts;
		m_currentPts = rowPts;
	} else {
		pPacket->pts = PVR_STREAM_TIME_BASE_NOPTS;
	}
	if (rowDts != PVR_STREAM_TIME_BASE_NOPTS && pPacket->pts != PVR_STREAM_TIME_BASE_NOPTS) {
		pPacket->dts = rowDts - m_firstPts;
	} else {
		pPacket->dts = PVR_STREAM_TIME_BASE_NOPTS;
	}
	if (avPacket->duration > 0) {
		pPacket->duration = av_rescale_q(avPacket->duration, stream->time_base, {1, DVD_TIME_BASE});
	} else {
		pPacket->duration = 0;
	}
	av_packet_free(&avPacket);

	if(m_firstPts != PVR_STREAM_TIME_BASE_NOPTS && m_ResumePending)
	{
		m_ResumePending = false;
		if(m_targetResumeTimeMs > 0)
		{
			client->FreeDemuxPacket(pPacket);
			double dummyPts = 0;
			SeekTime(m_targetResumeTimeMs, true, dummyPts);
			return DemuxRead(pPacket, client);
		}
	}

	return DMXR_ERROR_NO_ERROR;
}
bool Demuxer::GetStream(int streamid, kodi::addon::InputstreamInfo& stream)
{
	if (!m_opened || !m_fmtCtx)
		return false;

	AVStream* st = m_fmtCtx->streams[streamid];
	AVCodecParameters* codecpar = st->codecpar;
	if (codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
		stream.SetStreamType(INPUTSTREAM_TYPE_VIDEO);
//		stream.SetFeatures(INPUTSTREAM_FEATURE_NONE);
//		stream.SetFlags(INPUTSTREAM_FLAG_NONE);
		stream.SetCodecName("mpeg2video");
		stream.SetPhysicalIndex(st->id);
		stream.SetWidth(codecpar->width);
		stream.SetHeight(codecpar->height);
	} else if (codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
		stream.SetStreamType(INPUTSTREAM_TYPE_AUDIO);
//		stream.SetFeatures(INPUTSTREAM_FEATURE_NONE);
//		stream.SetFlags(INPUTSTREAM_FLAG_NONE);
		stream.SetCodecName("aac");
		stream.SetPhysicalIndex(st->id);
//				stream.SetLanguage("ja");
		stream.SetChannels(codecpar->ch_layout.nb_channels);
		stream.SetSampleRate(codecpar->sample_rate);
//		stream.SetBitRate(0);
//		stream.SetBitsPerSample(16);
	} else if (codecpar->codec_type == AVMEDIA_TYPE_SUBTITLE) {
		stream.SetStreamType(INPUTSTREAM_TYPE_SUBTITLE);
//		stream.SetFeatures(INPUTSTREAM_FEATURE_NONE);
//		stream.SetFlags(INPUTSTREAM_FLAG_NONE);
		if(codec_ctx)
		{
			stream.SetCodecName("ass");
			if(codec_ctx->subtitle_header && codec_ctx->subtitle_header_size > 0)
				stream.SetExtraData(codec_ctx->subtitle_header, codec_ctx->subtitle_header_size);
		}
		else
			stream.SetCodecName("libaribcaption");
		stream.SetPhysicalIndex(st->id);
		stream.SetLanguage("jpn");
//	} else if (codecpar->codec_type == AVMEDIA_TYPE_DATA) {
//		stream.SetStreamType(INPUTSTREAM_TYPE_NONE);
//		stream.SetPhysicalIndex(st->id);
	} else {
		return false;
	}
	return true;
}
bool Demuxer::GetStreamIds(std::vector<unsigned int>& ids)
{
	if (!m_opened || !m_fmtCtx) return false;
	for (unsigned int i = 0; i < m_fmtCtx->nb_streams; ++i) {
		AVStream* st = m_fmtCtx->streams[i];
		AVCodecParameters* codecpar = st->codecpar;
			// DemuxRead の iStreamId と一致するようにインデックス(i)またはPID(st->id)をセット
//			stream.SetPID(st->id);
		if (codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
			ids.emplace_back(i);
		} else if (codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
			ids.emplace_back(i);
		} else if (codecpar->codec_type == AVMEDIA_TYPE_SUBTITLE) {
			ids.emplace_back(i);
//		} else if (codecpar->codec_type == AVMEDIA_TYPE_DATA) {
//			ids.emplace_back(i);
//		} else {
//			ids.emplace_back(i);
//			m_streamIds[i] = 0;
		}
	}
	return true;
}
bool Demuxer::OpenStream(int streamid)
{
	// true: プロファイル変更
	// false: プロファイル変更
	if(m_streamChanged)	{
		// Stream変更のためプロファイル更新
		kodi::Log(ADDON_LOG_DEBUG, "Changed stream id %d", streamid);
		return true;
	}
	else {
		// Stream Open、又はExtraData受信
		return false;
	}
}
bool Demuxer::SeekTime(double timeMs, bool backwards, double& startpts)
{
	if(!m_fmtCtx || m_firstPts == AV_NOPTS_VALUE) {
		return false;
	}
	if (timeMs < 0)
		timeMs = 0;

	// 目標の0起点相対PTS（DVD_TIME_BASE単位 = マイクロ秒）
	int64_t relativePts = static_cast<int64_t>(timeMs) * 1000;
	
	// FFmpeg用の生PTSへ復元[0起点相対PTS] * [最小に記憶した生PTS（m_firstPts）]
	int64_t rawTargetPts = relativePts + m_firstPts;

	// ビデオストリームのインデクスを特定する
	int video_stream_idx = -1;
	for(unsigned int i = 0; i < m_fmtCtx->nb_streams; ++i)
	{
		if(m_fmtCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO)
		{
			video_stream_idx = i;
			break;
		}
	}
	int ret = -1;
	if(video_stream_idx != -1)
	{
		// ビデオストリームの time_base に合わせたタイムスタンプに変換
		AVStream* st = m_fmtCtx->streams[video_stream_idx];
		int64_t seekTargetStreamTime = av_rescale_q(rawTargetPts, {1, 1000000}, st->time_base);

		// ストリームインデクスを指定してシーク
		int flags = backwards ? AVSEEK_FLAG_BACKWARD : 0;
		m_timeout.Set(20000);
		ret = av_seek_frame(m_fmtCtx, video_stream_idx, seekTargetStreamTime, flags);
		m_timeout.SetInfinite();
	}
	else
	{
		// フォールバック（全体時間基準）
		int64_t seekTargetStreamTime = av_rescale_q(rawTargetPts, {1, 1000000}, AV_TIME_BASE_Q);
		m_timeout.Set(20000);
		ret = av_seek_frame(m_fmtCtx, -1, seekTargetStreamTime, AVSEEK_FLAG_BACKWARD);
		m_timeout.SetInfinite();
	}
	if(ret < 0)
		return false;

	// FFmpegデコーダー/内部バッファのフラッシュ
	avformat_flush(m_fmtCtx);

	// Kodi側のVideoPlayer内部バッファ同期用に、シーク後の「0起点相対PTS」をstartptsに返す
	startpts = static_cast<double>(relativePts);

	// シーク直後の描画安定化（最初のキーフレームまで音声/映像パケットを待機させるフラグ）
	m_waitingForKeyframe = true;

	return true;
}
