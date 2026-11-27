#pragma once
#include "binding-utils.h"
#include "disposable-binding.h"

#define MRB_INT_VALUE(v) mrb_fixnum_value(v)
#define MRB_FLOAT_VALUE(v) mrb_float_value(mrb, v)
#define MRB_BOOL_VALUE(v) mrb_bool_value(v)

#define DEF_PROP(Klass, type, PropName, arg_t_s, arg_type, value_fun) \
	static mrb_value Klass##Get##PropName(mrb_state *mrb, mrb_value self){ \
		Klass *k = getPrivateData<Klass>(mrb, self, Klass##Type); \
		type value = 0; \
		GUARD_EXC( value = k->get##PropName(); ) \
		return value_fun(value); \
	} \
	static mrb_value Klass##Set##PropName(mrb_state *mrb, mrb_value self){ \
		Klass *k = getPrivateData<Klass>(mrb, self, Klass##Type); \
		arg_type value; \
		mrb_get_args(mrb, arg_t_s, &value); \
		GUARD_EXC( k->set##PropName(value); ) \
		return value_fun(value); \
	}

#define DEF_PROP_I(Klass, PropName) DEF_PROP(Klass, int, PropName, "i", mrb_int, MRB_INT_VALUE)
#define DEF_PROP_F(Klass, PropName) DEF_PROP(Klass, double, PropName, "f", mrb_float, MRB_FLOAT_VALUE)
#define DEF_PROP_B(Klass, PropName) DEF_PROP(Klass, bool, PropName, "b", mrb_bool, MRB_BOOL_VALUE)

#define DEF_PROP_OBJ_REF(Klass, PropKlass, PropName, prop_iv) \
	static mrb_value Klass##Get##PropName(mrb_state *mrb, mrb_value self){ \
		return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, prop_iv)); \
	} \
	static mrb_value Klass##Set##PropName(mrb_state *mrb, mrb_value self){ \
		Klass *k = getPrivateData<Klass>(mrb, self, Klass##Type); \
		mrb_value propObj; \
		mrb_get_args(mrb, "o", &propObj); \
		PropKlass *prop = 0; \
		if (!mrb_nil_p(propObj)) \
			prop = getPrivateData<PropKlass>(mrb, propObj, PropKlass##Type); \
		GUARD_EXC( k->set##PropName(prop); ) \
		mrb_iv_set(mrb, self, mrb_intern_lit(mrb, prop_iv), propObj); \
		return propObj; \
	}

#define DEF_PROP_OBJ_VAL(Klass, PropKlass, PropName, prop_iv) \
	static mrb_value Klass##Get##PropName(mrb_state *mrb, mrb_value self){ \
		checkDisposed<Klass>(mrb, self); \
		return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, prop_iv)); \
	} \
	static mrb_value Klass##Set##PropName(mrb_state *mrb, mrb_value self){ \
		Klass *k = getPrivateData<Klass>(mrb, self, Klass##Type); \
		mrb_value propObj; \
		mrb_get_args(mrb, "o", &propObj); \
		PropKlass *prop = getPrivateData<PropKlass>(mrb, propObj, PropKlass##Type); \
		GUARD_EXC( k->set##PropName(*prop); ) \
		return propObj; \
	}

#define INIT_PROP_BIND(Klass, PropName, prop_name_s) \
{ \
	mrb_define_method(mrb, klass, prop_name_s, Klass##Get##PropName, MRB_ARGS_NONE()); \
	mrb_define_method(mrb, klass, prop_name_s "=", Klass##Set##PropName, MRB_ARGS_REQ(1)); \
}
