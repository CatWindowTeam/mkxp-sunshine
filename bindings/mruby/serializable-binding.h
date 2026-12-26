#pragma once
#include "serializable.h"
#include "binding-utils.h"

template<class C, const mrb_data_type *Type>
static mrb_value serializableDump(mrb_state *mrb, mrb_value self){
	C *s = getPrivateData<C>(mrb, self, *Type);
	mrb_value data = mrb_str_new(mrb, nullptr, s->serialSize());
	MRUBY_EXCEPTION_HANDLE( s->serialize(RSTRING_PTR(data)); );
	return data;
}

template<class C, const mrb_data_type *Type>
static mrb_value serializableLoad(mrb_state *mrb, mrb_value klass){
	const char *data;
	mrb_int len;
	mrb_get_args(mrb, "s", &data, &len);
	C *c = nullptr;
	c = C::deserialize(data, len);
	return mrb_obj_value(mrb_data_object_alloc(mrb, mrb_class_ptr(klass), c, Type));
}

template<class C, const mrb_data_type *Type>
void serializableBindingInit(mrb_state *mrb, struct RClass *klass){
	mrb_define_method(mrb, klass, "_dump", serializableDump<C, Type>, MRB_ARGS_OPT(1));
	mrb_define_class_method(mrb, klass, "_load", serializableLoad<C, Type>, MRB_ARGS_REQ(1));
}
