#include <string>
#include <vector>
#include "font.h"
#include "binding-types.h"
#include "sharedstate.h"

DEF_TYPE(Font);

static void collectStrings(mrb_state *mrb, mrb_value obj, std::vector<std::string> &out){
	if (mrb_string_p(obj)){
		out.push_back(std::string(RSTRING_PTR(obj), RSTRING_LEN(obj)));
	}else if (mrb_array_p(obj)){
		for (mrb_int i = 0; i < RARRAY_LEN(obj); ++i){
			mrb_value str = mrb_ary_entry(obj, i);
			if (!mrb_string_p(str))
				continue;
			out.push_back(std::string(RSTRING_PTR(str), RSTRING_LEN(str)));
		}
	}
}

static mrb_value fontDoesExist(mrb_state *mrb, mrb_value self){
	mrb_value nameObj;
	mrb_get_args(mrb, "o", &nameObj);
	const char *name = 0;
	if (mrb_string_p(nameObj))
		name = mrb_string_value_cstr(mrb, &nameObj);
	return mrb_bool_value(Font::doesExist(name));
}

static mrb_value fontInitialize(mrb_state *mrb, mrb_value self){
	mrb_value namesObj = mrb_nil_value();
	mrb_int size = 0;
	mrb_get_args(mrb, "|oi", &namesObj, &size);
	Font *f;
	if (mrb_nil_p(namesObj)){
		namesObj = mrb_iv_get(mrb, mrb_obj_value(mrb_obj_class(mrb, self)), mrb_intern_lit(mrb, "default_name"));
		f = new Font(0, size);
	}else{
		std::vector<std::string> names;
		collectStrings(mrb, namesObj, names);
		f = new Font(&names, size);
	}

	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "name"), namesObj);
	setPrivateData(self, f, FontType);

	f->initDynAttribs();
	wrapProperty(mrb, self, &f->getColor(), "color", ColorType);
	return self;
}

static mrb_value fontInitializeCopy(mrb_state *mrb, mrb_value self){
	mrb_value origObj;
	mrb_get_args(mrb, "o", &origObj);
	Font *orig = getPrivateData<Font>(mrb, origObj, FontType);
	Font *f = new Font(*orig);
	setPrivateData(self, f, FontType);

	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "name"), mrb_iv_get(mrb, origObj, mrb_intern_lit(mrb, "name")));
	f->initDynAttribs();
	wrapProperty(mrb, self, &f->getColor(), "color", ColorType);
	return self;
}

static mrb_value FontGetName(mrb_state *mrb, mrb_value self){
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "name"));
}

static mrb_value FontSetName(mrb_state *mrb, mrb_value self){
	Font *f = getPrivateData<Font>(mrb, self, FontType);
	mrb_value namesObj;
	mrb_get_args(mrb, "o", &namesObj);
	std::vector<std::string> names;
	collectStrings(mrb, namesObj, names);
	f->setName(names);
	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "name"), namesObj);
	return namesObj;
}

#define DEF_PROP_OBJ_VAL(Klass, PropKlass, PropName, prop_iv) \
	static mrb_value Klass##Get##PropName(mrb_state *mrb, mrb_value self){ \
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

#define INT_VALUE(v) mrb_fixnum_value(v)
#define BOOL_VALUE(v) mrb_bool_value(v)

DEF_PROP_OBJ_VAL(Font, Color, Color, "color")
DEF_PROP_OBJ_VAL(Font, Color, OutColor, "out_color")
DEF_PROP(Font, int, Size, "i", mrb_int, INT_VALUE)
DEF_PROP(Font, bool, Bold, "b", mrb_bool, BOOL_VALUE)
DEF_PROP(Font, bool, Italic, "b", mrb_bool, BOOL_VALUE)
DEF_PROP(Font, bool, Shadow, "b", mrb_bool, BOOL_VALUE)
DEF_PROP(Font, bool, Outline, "b", mrb_bool, BOOL_VALUE)

#define DEF_KLASS_PROP(Klass, type, PropName, arg_t_s, arg_type, value_fun) \
	static mrb_value Klass##Get##PropName(mrb_state *mrb, mrb_value self){ \
		return value_fun(Klass::get##PropName()); \
	} \
	static mrb_value Klass##Set##PropName(mrb_state *mrb, mrb_value self){ \
		arg_type value; \
		mrb_get_args(mrb, arg_t_s, &value); \
		Klass::set##PropName(value); \
		return value_fun(value); \
	}

DEF_KLASS_PROP(Font, int, DefaultSize, "i", mrb_int, INT_VALUE)
DEF_KLASS_PROP(Font, bool, DefaultBold, "b", mrb_bool, BOOL_VALUE)
DEF_KLASS_PROP(Font, bool, DefaultItalic, "b", mrb_bool, BOOL_VALUE)
DEF_KLASS_PROP(Font, bool, DefaultShadow, "b", mrb_bool, BOOL_VALUE)
DEF_KLASS_PROP(Font, bool, DefaultOutline, "b", mrb_bool, BOOL_VALUE)

static mrb_value FontGetDefaultOutColor(mrb_state *mrb, mrb_value self){
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "default_out_color"));
}

static mrb_value FontSetDefaultOutColor(mrb_state *mrb, mrb_value self){
	mrb_value colorObj;
	mrb_get_args(mrb, "o", &colorObj);
	Color *c = getPrivateData<Color>(mrb, colorObj, ColorType);
	Font::setDefaultOutColor(*c);
	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "default_out_color"), colorObj);
	return colorObj;
}

static mrb_value FontGetDefaultName(mrb_state *mrb, mrb_value self){
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "default_name"));
}

static mrb_value FontSetDefaultName(mrb_state *mrb, mrb_value self){
	mrb_value namesObj;
	mrb_get_args(mrb, "o", &namesObj);
	std::vector<std::string> names;
	collectStrings(mrb, namesObj, names);
	Font::setDefaultName(names, shState->fontState());
	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "default_name"), namesObj);
	return namesObj;
}

static mrb_value FontGetDefaultColor(mrb_state *mrb, mrb_value self){
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "default_color"));
}

static mrb_value FontSetDefaultColor(mrb_state *mrb, mrb_value self){
	mrb_value colorObj;
	mrb_get_args(mrb, "o", &colorObj);
	Color *c = getPrivateData<Color>(mrb, colorObj, ColorType);
	Font::setDefaultColor(*c);
	return colorObj;
}

#define PROP_BIND(Klass, PropName, prop_name_s) \
{ \
	mrb_define_method(mrb, klass, prop_name_s, Klass##Get##PropName, MRB_ARGS_NONE()); \
	mrb_define_method(mrb, klass, prop_name_s "=", Klass##Set##PropName, MRB_ARGS_REQ(1)); \
}

#define KLASS_PROP_BIND(Klass, PropName, prop_name_s) \
{ \
	mrb_define_class_method(mrb, klass, prop_name_s, Klass##Get##PropName, MRB_ARGS_NONE()); \
	mrb_define_class_method(mrb, klass, prop_name_s "=", Klass##Set##PropName, MRB_ARGS_REQ(1)); \
}

void fontBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Font");
	mrb_value klassObj = mrb_obj_value(klass);

	Font::initDefaultDynAttribs();
	wrapProperty(mrb, klassObj, &Font::getDefaultColor(), "default_color", ColorType);

	const std::vector<std::string> &defNames = Font::getInitialDefaultNames();
	mrb_value defNamesObj;
	if (defNames.size() == 1){
		defNamesObj = mrb_str_new_cstr(mrb, defNames[0].c_str());
	}else{
		defNamesObj = mrb_ary_new_capa(mrb, defNames.size());
		for (size_t i = 0; i < defNames.size(); ++i)
			mrb_ary_push(mrb, defNamesObj, mrb_str_new_cstr(mrb, defNames[i].c_str()));
	}
	mrb_iv_set(mrb, klassObj, mrb_intern_lit(mrb, "default_name"), defNamesObj);

	Color *defOutColor = new Color(Font::getDefaultOutColor());
	wrapProperty(mrb, klassObj, defOutColor, "default_out_color", ColorType);

	KLASS_PROP_BIND(Font, DefaultName, "default_name");
	KLASS_PROP_BIND(Font, DefaultSize, "default_size");
	KLASS_PROP_BIND(Font, DefaultBold, "default_bold");
	KLASS_PROP_BIND(Font, DefaultItalic, "default_italic");
	KLASS_PROP_BIND(Font, DefaultColor, "default_color");
	KLASS_PROP_BIND(Font, DefaultShadow, "default_shadow");
	KLASS_PROP_BIND(Font, DefaultOutline, "default_outline");
	KLASS_PROP_BIND(Font, DefaultOutColor, "default_out_color");

	mrb_define_class_method(mrb, klass, "exist?", fontDoesExist, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "initialize", fontInitialize, MRB_ARGS_OPT(2));
	mrb_define_method(mrb, klass, "initialize_copy", fontInitializeCopy, MRB_ARGS_REQ(1));

	PROP_BIND(Font, Name, "name");
	PROP_BIND(Font, Size, "size");
	PROP_BIND(Font, Bold, "bold");
	PROP_BIND(Font, Color, "color");
	PROP_BIND(Font, Italic, "italic");
	PROP_BIND(Font, Shadow, "shadow");
	PROP_BIND(Font, Outline, "outline");
	PROP_BIND(Font, OutColor, "out_color");
}
