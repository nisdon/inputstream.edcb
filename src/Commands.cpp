/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "Commands.h"

#include <kodi/Filesystem.h>

#include <codecvt>

CSendCtrlCmd CCommands::m_cmdctrl;

void CCommands::InitForTcp(std::string nw_addr)
{
	m_cmdctrl.SetSendMode(true);

	const size_t sep = nw_addr.find_last_of(":");
	std::string _port = nw_addr.substr(sep + 1);
	std::string _addr = nw_addr.substr(0, sep);

	int port = (unsigned int)stoi(_port, nullptr, 10);
	std::wstring addr = std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(_addr.c_str());
	m_cmdctrl.SetNWSetting(addr, port);
	m_cmdctrl.SetConnectTimeOut(3 * 1000);
}
int CCommands::PlayTvChannel(unsigned long long ch_id, int tuner_id, int mode, bool check)
{
	unsigned int onid = ch_id >> 32;
	unsigned int tsid = (ch_id >> 16) & 0xffff;
	unsigned int sid = ch_id & 0xffff;
	
	SET_CH_INFO ch_info;
	ch_info.useSID = check;
	ch_info.useBonCh = TRUE;
	ch_info.ONID = onid;
	ch_info.TSID = tsid;
	ch_info.SID = sid;
	ch_info.space = tuner_id;
	ch_info.ch = mode;

	int processId;
	if(CMD_SUCCESS != m_cmdctrl.SendNwTVSetCh2(ch_info, &processId))
	{
		return -1;
	}
	return processId;
}
int CCommands::StopTvChannel(int tuner_id)
{
	return m_cmdctrl.SendNwTVClose2(tuner_id);
}
int CCommands::OpenRelayView(int process)
{
	if(CMD_SUCCESS != m_cmdctrl.SendRelayView(process))
		return -1;

	return 0;
}
int CCommands::ReadRelayView(char* buf, int len)
{
	return m_cmdctrl.ReadRelay(buf, len);
}
int CCommands::SendResumePotition(int position, int duration)
{
	std::wstring ip = L"127.0.0.1";
	unsigned int port = 19830;
	std::string str_position(std::to_string(position));
	std::string str_duration(std::to_string(duration));
	
	return m_cmdctrl.SendCharStream(ip, port, 5 * 1000, "{\"position\":" + str_position + ",\"duration\":" + str_duration + "}");
}
