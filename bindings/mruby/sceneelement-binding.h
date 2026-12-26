#pragma once
#include "scene.h"
#include "binding-utils.h"

template<class C, const mrb_data_type *Type>
static mrb_value sceneElementGetOrder(mrb_state *mrb, mrb_value self){
	SceneElement *se = getPrivateData<C>(mrb, self, *Type);
	int value = 0;
	MRUBY_EXCEPTION_HANDLE( value = se->getOrder(); );
	return mrb_fixnum_value(value);
}

template<class C, const mrb_data_type *Type>
static mrb_value sceneElementSetOrder(mrb_state *mrb, mrb_value self){
	SceneElement *se = getPrivateData<C>(mrb, self, *Type);
	mrb_int order;
	mrb_get_args(mrb, "i", &order);
	MRUBY_EXCEPTION_HANDLE( se->setOrder(order); );
	return mrb_fixnum_value(order);
}

template<class C, const mrb_data_type *Type>
static mrb_value sceneElementGetVisible(mrb_state *mrb, mrb_value self){
	SceneElement *se = getPrivateData<C>(mrb, self, *Type);
	bool value = false;
	MRUBY_EXCEPTION_HANDLE( value = se->getVisible(); );
	return mrb_bool_value(value);
}

template<class C, const mrb_data_type *Type>
static mrb_value sceneElementSetVisible(mrb_state *mrb, mrb_value self){
	SceneElement *se = getPrivateData<C>(mrb, self, *Type);
	mrb_bool visible;
	mrb_get_args(mrb, "b", &visible);
	MRUBY_EXCEPTION_HANDLE( se->setVisible(visible); );
	return mrb_bool_value(visible);
}

template<class C, const mrb_data_type *Type>
void sceneElementBindingInit(mrb_state *mrb, struct RClass *klass){
	mrb_define_method(mrb, klass, "order", sceneElementGetOrder<C, Type>, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "order=", sceneElementSetOrder<C, Type>, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "visible", sceneElementGetVisible<C, Type>, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "visible=", sceneElementSetVisible<C, Type>, MRB_ARGS_REQ(1));
}
