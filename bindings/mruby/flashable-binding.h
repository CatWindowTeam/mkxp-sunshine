#pragma once
#include "flashable.h"
#include "binding-types.h"

template<class C, const mrb_data_type *Type>
static mrb_value flashableFlash(mrb_state *mrb, mrb_value self){
	Flashable *f = getPrivateData<C>(mrb, self, *Type);
	mrb_value colorObj;
	mrb_int duration;
	mrb_get_args(mrb, "oi", &colorObj, &duration);
	if (mrb_nil_p(colorObj)){
		f->flash(0, duration);
		return mrb_nil_value();
	}

	Color *color = getPrivateData<Color>(mrb, colorObj, ColorType);
	f->flash(&color->norm, duration);
	return mrb_nil_value();
}

template<class C, const mrb_data_type *Type>
static mrb_value flashableUpdate(mrb_state *mrb, mrb_value self){
	Flashable *f = getPrivateData<C>(mrb, self, *Type);
	f->update();
	return mrb_nil_value();
}

template<class C, const mrb_data_type *Type>
static void flashableBindingInit(mrb_state *mrb, struct RClass *klass){
	mrb_define_method(mrb, klass, "flash", flashableFlash<C, Type>, MRB_ARGS_REQ(2));
	mrb_define_method(mrb, klass, "update", flashableUpdate<C, Type>, MRB_ARGS_NONE());
}
