/*
 *  Copyright (C) 2026 nisdon
 *  This file is part of inputstream.edcb
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "stdafx.h"
#include <SendCtrlCmd.h>

class CCommands
{
private:
	static CSendCtrlCmd m_cmdctrl;
public:
	static constexpr int TVMODE_UDP = 1;
	static constexpr int TVMODE_TCP = 2;

	static void InitForTcp(std::string nw_addr);
	static int PlayTvChannel(unsigned long long ch_id, int tuner_id, int mode, bool check=true);
	static int StopTvChannel(int tuner_id);
	static int OpenRelayView(int process);
	static int ReadRelayView(char* buf, int len);
	static int SendResumePotition(int position, int duration);
};
