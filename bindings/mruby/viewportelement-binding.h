#pragma once
#include "viewport.h"
#include "sharedstate.h"
#include "binding-utils.h"
#include "binding-types.h"
#include "sceneelement-binding.h"
#include "disposable-binding.h"

template<class C, const mrb_data_type *Type>
static mrb_value viewportElementGetViewport(mrb_state *mrb, mrb_value self){
	checkDisposed<C>(mrb, self);
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "viewport"));
}

template<class C, const mrb_data_type *Type>
static mrb_value viewportElementSetViewport(mrb_state *mrb, mrb_value self){
	ViewportElement *ve = getPrivateData<C>(mrb, self, *Type);
	mrb_value viewportObj;
	mrb_get_args(mrb, "o", &viewportObj);
	Viewport *viewport = 0;
	if (!mrb_nil_p(viewportObj))
		viewport = getPrivateData<Viewport>(mrb, viewportObj, ViewportType);

	MRUBY_EXCEPTION_HANDLE( ve->setViewport(viewport); );
	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "viewport"), viewportObj);
	return viewportObj;
}

template<class C>
static C *viewportElementInitialize(mrb_state *mrb, mrb_value self){
	mrb_value viewportObj = mrb_nil_value();
	Viewport *viewport = 0;
	mrb_get_args(mrb, "|o", &viewportObj);
	if (!mrb_nil_p(viewportObj)){
		viewport = getPrivateData<Viewport>(mrb, viewportObj, ViewportType);
		disposableAddChild(mrb, viewportObj, self);
	}

	C *ve = new C(viewport);
	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "viewport"), viewportObj);
	return ve;
}

template<class C, const mrb_data_type *Type>
void viewportElementBindingInit(mrb_state *mrb, struct RClass *klass){
	sceneElementBindingInit<C, Type>(mrb, klass);
	mrb_define_method(mrb, klass, "viewport", viewportElementGetViewport<C, Type>, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "viewport=", viewportElementSetViewport<C, Type>, MRB_ARGS_REQ(1));
}
