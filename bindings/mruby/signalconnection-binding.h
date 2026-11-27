#pragma once
#include "signals/signalconnection.h"
#include "binding-utils.h"

struct RubyConnection{
	SignalConnection connection;

	void Disconnect();
	bool Connected();
};

extern const mrb_data_type rubyConnection_type;

mrb_value wrapRubyConnection(mrb_state *mrb, RubyConnection *conn, mrb_value proc);
