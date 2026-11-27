#include "etc.h"
#include "binding-types.h"
#include "serializable-binding.h"

DEF_TYPE(Color);
DEF_TYPE(Tone);
DEF_TYPE(Rect);

#define ATTR_RW(Klass, Attr, arg_type, arg_t_s, value_fun) \
	static mrb_value Klass##Get##Attr(mrb_state *mrb, mrb_value self){ \
		Klass *p = getPrivateData<Klass>(mrb, self, Klass##Type); \
		return value_fun(p->get##Attr()); \
	} \
	static mrb_value Klass##Set##Attr(mrb_state *mrb, mrb_value self){ \
		Klass *p = getPrivateData<Klass>(mrb, self, Klass##Type); \
		arg_type arg; \
		mrb_get_args(mrb, arg_t_s, &arg); \
		p->set##Attr(arg); \
		return mrb_nil_value(); \
	}

#define FLOAT_VALUE(v) mrb_float_value(mrb, v)
#define INT_VALUE(v) mrb_fixnum_value(v)

ATTR_RW(Color, Red, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Color, Green, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Color, Blue, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Color, Alpha, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Tone, Red, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Tone, Green, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Tone, Blue, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Tone, Gray, mrb_float, "f", FLOAT_VALUE)
ATTR_RW(Rect, X, mrb_int, "i", INT_VALUE)
ATTR_RW(Rect, Y, mrb_int, "i", INT_VALUE)
ATTR_RW(Rect, Width, mrb_int, "i", INT_VALUE)
ATTR_RW(Rect, Height, mrb_int, "i", INT_VALUE)

#define EQUAL_FUN(Klass) \
	static mrb_value Klass##Equal(mrb_state *mrb, mrb_value self){ \
		Klass *p = getPrivateData<Klass>(mrb, self, Klass##Type); \
		mrb_value otherObj; \
		mrb_get_args(mrb, "o", &otherObj); \
		if (!mrb_data_check_get_ptr(mrb, otherObj, &Klass##Type)) \
			return mrb_false_value(); \
		Klass *other = getPrivateData<Klass>(mrb, otherObj, Klass##Type); \
		return mrb_bool_value(*p == *other); \
	}

EQUAL_FUN(Color)
EQUAL_FUN(Tone)
EQUAL_FUN(Rect)

#define INIT_FUN(Klass, param_type, param_t_s, last_param_def) \
	static mrb_value Klass##Initialize(mrb_state *mrb, mrb_value self){ \
		Klass *k; \
		if (mrb_get_argc(mrb) == 0){ \
			k = new Klass(); \
		}else{ \
			param_type p1, p2, p3, p4 = last_param_def; \
			mrb_get_args(mrb, param_t_s, &p1, &p2, &p3, &p4); \
			k = new Klass(p1, p2, p3, p4); \
		} \
		setPrivateData(self, k, Klass##Type); \
		return self; \
	}

INIT_FUN(Color, mrb_float, "fff|f", 255)
INIT_FUN(Tone, mrb_float, "fff|f", 0)
INIT_FUN(Rect, mrb_int, "iiii", 0)

#define SET_FUN(Klass, param_type, param_t_s, last_param_def) \
	static mrb_value Klass##Set(mrb_state *mrb, mrb_value self){ \
		Klass *k = getPrivateData<Klass>(mrb, self, Klass##Type); \
		if (mrb_get_argc(mrb) == 1){ \
			mrb_value otherObj; \
			mrb_get_args(mrb, "o", &otherObj); \
			*k = *getPrivateData<Klass>(mrb, otherObj, Klass##Type); \
		}else{ \
			param_type p1, p2, p3, p4 = last_param_def; \
			mrb_get_args(mrb, param_t_s, &p1, &p2, &p3, &p4); \
			k->set(p1, p2, p3, p4); \
		} \
		return self; \
	}

SET_FUN(Color, mrb_float, "fff|f", 255)
SET_FUN(Tone, mrb_float, "fff|f", 0)
SET_FUN(Rect, mrb_int, "iiii", 0)

static mrb_value rectEmpty(mrb_state *mrb, mrb_value self){
	getPrivateData<Rect>(mrb, self, RectType)->empty();
	return self;
}

static mrb_value ColorStringify(mrb_state *mrb, mrb_value self){
	Color *c = getPrivateData<Color>(mrb, self, ColorType);
	char buf[128];
	SDL_snprintf(buf, sizeof(buf), "(%f, %f, %f, %f)", c->red, c->green, c->blue, c->alpha);
	return mrb_str_new_cstr(mrb, buf);
}

static mrb_value ToneStringify(mrb_state *mrb, mrb_value self){
	Tone *t = getPrivateData<Tone>(mrb, self, ToneType);
	char buf[128];
	SDL_snprintf(buf, sizeof(buf), "(%f, %f, %f, %f)", t->red, t->green, t->blue, t->gray);
	return mrb_str_new_cstr(mrb, buf);
}

static mrb_value RectStringify(mrb_state *mrb, mrb_value self){
	Rect *r = getPrivateData<Rect>(mrb, self, RectType);
	char buf[128];
	SDL_snprintf(buf, sizeof(buf), "(%d, %d, %d, %d)", r->x, r->y, r->width, r->height);
	return mrb_str_new_cstr(mrb, buf);
}

#define INIT_BIND(Klass) \
{ \
	klass = defineDataClass(mrb, #Klass); \
	serializableBindingInit<Klass, &Klass##Type>(mrb, klass); \
	mrb_define_method(mrb, klass, "initialize", Klass##Initialize, MRB_ARGS_OPT(4)); \
	mrb_define_method(mrb, klass, "initialize_copy", (initializeCopy<Klass, &Klass##Type>), MRB_ARGS_REQ(1)); \
	mrb_define_method(mrb, klass, "set", Klass##Set, MRB_ARGS_ARG(1, 3)); \
	mrb_define_method(mrb, klass, "==", Klass##Equal, MRB_ARGS_REQ(1)); \
	mrb_define_method(mrb, klass, "===", Klass##Equal, MRB_ARGS_REQ(1)); \
	mrb_define_method(mrb, klass, "eql?", Klass##Equal, MRB_ARGS_REQ(1)); \
	mrb_define_method(mrb, klass, "to_s", Klass##Stringify, MRB_ARGS_NONE()); \
	mrb_define_method(mrb, klass, "inspect", Klass##Stringify, MRB_ARGS_NONE()); \
}

#define ATTR_BIND(Klass, Attr, attr) \
{ \
	mrb_define_method(mrb, klass, #attr, Klass##Get##Attr, MRB_ARGS_NONE()); \
	mrb_define_method(mrb, klass, #attr "=", Klass##Set##Attr, MRB_ARGS_REQ(1)); \
}

void etcBindingInit(mrb_state *mrb){
	struct RClass *klass;
	INIT_BIND(Color);
	ATTR_BIND(Color, Red, red);
	ATTR_BIND(Color, Green, green);
	ATTR_BIND(Color, Blue, blue);
	ATTR_BIND(Color, Alpha, alpha);
	INIT_BIND(Tone);
	ATTR_BIND(Tone, Red, red);
	ATTR_BIND(Tone, Green, green);
	ATTR_BIND(Tone, Blue, blue);
	ATTR_BIND(Tone, Gray, gray);
	INIT_BIND(Rect);
	ATTR_BIND(Rect, X, x);
	ATTR_BIND(Rect, Y, y);
	ATTR_BIND(Rect, Width, width);
	ATTR_BIND(Rect, Height, height);
	mrb_define_method(mrb, klass, "empty", rectEmpty, MRB_ARGS_NONE());
}
