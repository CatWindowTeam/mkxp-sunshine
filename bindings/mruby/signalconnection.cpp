#include "signalconnection-binding.h"

void RubyConnection::Disconnect(){
	connection.Disconnect();
}

bool RubyConnection::Connected(){
	return connection.Connected();
}

static void rubyConnection_free(mrb_state *mrb, void *ptr){
	RubyConnection *conn = static_cast<RubyConnection*>(ptr);
	conn->Disconnect();
	delete conn;
}

const mrb_data_type rubyConnection_type = { "RubyConnection", rubyConnection_free };

mrb_value wrapRubyConnection(mrb_state *mrb, RubyConnection *conn, mrb_value proc){
	mrb_value obj = wrapObject(mrb, conn, rubyConnection_type);
	mrb_iv_set(mrb, obj, mrb_intern_lit(mrb, "proc"), proc);
	return obj;
}

static mrb_value rubyConnectionDisconnect(mrb_state *mrb, mrb_value self){
	getPrivateData<RubyConnection>(mrb, self, rubyConnection_type)->Disconnect();
	return mrb_nil_value();
}

static mrb_value rubyConnectionConnected(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(getPrivateData<RubyConnection>(mrb, self, rubyConnection_type)->Connected());
}

void SignalConnectionBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "RubyConnection");
	mrb_define_method(mrb, klass, "disconnect", rubyConnectionDisconnect, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "connected", rubyConnectionConnected, MRB_ARGS_NONE());
}
