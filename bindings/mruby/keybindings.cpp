#include "keybindings-binding.h"

static void sourceDesc_free(mrb_state *mrb, void *ptr){
	delete static_cast<SourceDesc*>(ptr);
}

const mrb_data_type sourceDesc_type = { "SourceDesc", sourceDesc_free };

static mrb_value wrapSource(mrb_state *mrb, mrb_value klass, SourceDesc *s){
	return mrb_obj_value(mrb_data_object_alloc(mrb, mrb_class_ptr(klass), s, &sourceDesc_type));
}

static mrb_value rb_source_key(mrb_state *mrb, mrb_value klass){
	mrb_int scan;
	mrb_get_args(mrb, "i", &scan);
	SourceDesc *s = new SourceDesc();
	s->type = Key;
	s->d.scan = static_cast<SDL_Scancode>(scan);
	return wrapSource(mrb, klass, s);
}

static mrb_value rb_source_caxis(mrb_state *mrb, mrb_value klass){
	mrb_int axis, dir;
	mrb_get_args(mrb, "ii", &axis, &dir);
	SourceDesc *s = new SourceDesc();
	s->type = CAxis;
	s->d.ja.axis = axis;
	s->d.ja.dir = static_cast<AxisDir>(dir);
	return wrapSource(mrb, klass, s);
}

static mrb_value rb_source_cbutton(mrb_state *mrb, mrb_value klass){
	mrb_int button;
	mrb_get_args(mrb, "i", &button);
	SourceDesc *s = new SourceDesc();
	s->type = CButton;
	s->d.jb = button;
	return wrapSource(mrb, klass, s);
}

static mrb_value rb_source_jaxis(mrb_state *mrb, mrb_value klass){
	mrb_int axis, dir;
	mrb_get_args(mrb, "ii", &axis, &dir);
	SourceDesc *s = new SourceDesc();
	s->type = JAxis;
	s->d.ja.axis = axis;
	s->d.ja.dir = static_cast<AxisDir>(dir);
	return wrapSource(mrb, klass, s);
}

static mrb_value rb_source_jhat(mrb_state *mrb, mrb_value klass){
	mrb_int hat, pos;
	mrb_get_args(mrb, "ii", &hat, &pos);
	SourceDesc *s = new SourceDesc();
	s->type = JHat;
	s->d.jh.hat = hat;
	s->d.jh.pos = pos;
	return wrapSource(mrb, klass, s);
}

static mrb_value rb_source_jbutton(mrb_state *mrb, mrb_value klass){
	mrb_int button;
	mrb_get_args(mrb, "i", &button);
	SourceDesc *s = new SourceDesc();
	s->type = JButton;
	s->d.jb = button;
	return wrapSource(mrb, klass, s);
}

#define SOURCE_DESC SourceDesc *src = getPrivateData<SourceDesc>(mrb, self, sourceDesc_type);

static mrb_value rb_source_type(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	return mrb_fixnum_value(src->type);
}

static mrb_value rb_source_scancode(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	if (src->type == Key)
		return mrb_fixnum_value(src->d.scan);
	return mrb_nil_value();
}

static mrb_value rb_source_button(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	if (src->type == CButton || src->type == JButton)
		return mrb_fixnum_value(src->d.jb);
	return mrb_nil_value();
}

static mrb_value rb_source_axis(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	if (src->type == CAxis || src->type == JAxis)
		return mrb_fixnum_value(src->d.ja.axis);
	return mrb_nil_value();
}

static mrb_value rb_source_dir(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	if (src->type == CAxis || src->type == JAxis)
		return mrb_fixnum_value(src->d.ja.dir);
	return mrb_nil_value();
}

static mrb_value rb_source_hat(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	if (src->type == JHat)
		return mrb_fixnum_value(src->d.jh.hat);
	return mrb_nil_value();
}

static mrb_value rb_source_pos(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	if (src->type == JHat)
		return mrb_fixnum_value(src->d.jh.pos);
	return mrb_nil_value();
}

static mrb_value rb_source_marshal_dump(mrb_state *mrb, mrb_value self){
	SOURCE_DESC
	mrb_value arr = mrb_ary_new(mrb);
	mrb_ary_push(mrb, arr, mrb_fixnum_value(src->type));

	switch (src->type){
		case Key:
			mrb_ary_push(mrb, arr, mrb_fixnum_value(src->d.scan));
			break;
		case CButton:
		case JButton:
			mrb_ary_push(mrb, arr, mrb_fixnum_value(src->d.jb));
			break;
		case CAxis:
		case JAxis:
			mrb_ary_push(mrb, arr, mrb_fixnum_value(src->d.ja.axis));
			mrb_ary_push(mrb, arr, mrb_fixnum_value(src->d.ja.dir));
			break;
		case JHat:
			mrb_ary_push(mrb, arr, mrb_fixnum_value(src->d.jh.hat));
			mrb_ary_push(mrb, arr, mrb_fixnum_value(src->d.jh.pos));
			break;
		default:
			break;
	}

	return arr;
}

static mrb_int integerEntry(mrb_state *mrb, mrb_value array, mrb_int index){
	return mrb_integer(mrb_ensure_integer_type(mrb, mrb_ary_entry(array, index)));
}

static mrb_value rb_source_marshal_load(mrb_state *mrb, mrb_value self){
	mrb_value data;
	mrb_get_args(mrb, "A", &data);

	if (!DATA_PTR(self))
		setPrivateData(self, new SourceDesc(), sourceDesc_type);
	SOURCE_DESC
	src->type = static_cast<SourceType>(integerEntry(mrb, data, 0));

	switch (src->type){
		case Key:
			src->d.scan = static_cast<SDL_Scancode>(integerEntry(mrb, data, 1));
			break;
		case CButton:
		case JButton:
			src->d.jb = integerEntry(mrb, data, 1);
			break;
		case CAxis:
		case JAxis:
			src->d.ja.axis = integerEntry(mrb, data, 1);
			src->d.ja.dir = static_cast<AxisDir>(integerEntry(mrb, data, 2));
			break;
		case JHat:
			src->d.jh.hat = integerEntry(mrb, data, 1);
			src->d.jh.pos = integerEntry(mrb, data, 2);
			break;
		default:
			break;
	}

	return self;
}

void keybindingsBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "KeyBind");

	mrb_define_class_method(mrb, klass, "key", rb_source_key, MRB_ARGS_REQ(1));
	mrb_define_class_method(mrb, klass, "caxis", rb_source_caxis, MRB_ARGS_REQ(2));
	mrb_define_class_method(mrb, klass, "cbutton", rb_source_cbutton, MRB_ARGS_REQ(1));
	mrb_define_class_method(mrb, klass, "jaxis", rb_source_jaxis, MRB_ARGS_REQ(2));
	mrb_define_class_method(mrb, klass, "jhat", rb_source_jhat, MRB_ARGS_REQ(2));
	mrb_define_class_method(mrb, klass, "jbutton", rb_source_jbutton, MRB_ARGS_REQ(1));

	mrb_define_method(mrb, klass, "type", rb_source_type, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "scancode", rb_source_scancode, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "button", rb_source_button, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "axis", rb_source_axis, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "dir", rb_source_dir, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "hat", rb_source_hat, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "pos", rb_source_pos, MRB_ARGS_NONE());

	mrb_define_method(mrb, klass, "marshal_dump", rb_source_marshal_dump, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "marshal_load", rb_source_marshal_load, MRB_ARGS_REQ(1));

	mrb_define_const(mrb, klass, "Negative", mrb_fixnum_value(Negative));
	mrb_define_const(mrb, klass, "Positive", mrb_fixnum_value(Positive));

	struct RClass *type = mrb_define_module_under(mrb, klass, "Type");
	mrb_define_const(mrb, type, "Invalid", mrb_fixnum_value(Invalid));
	mrb_define_const(mrb, type, "Key", mrb_fixnum_value(Key));
	mrb_define_const(mrb, type, "CButton", mrb_fixnum_value(CButton));
	mrb_define_const(mrb, type, "CAxis", mrb_fixnum_value(CAxis));
	mrb_define_const(mrb, type, "JButton", mrb_fixnum_value(JButton));
	mrb_define_const(mrb, type, "JAxis", mrb_fixnum_value(JAxis));
	mrb_define_const(mrb, type, "JHat", mrb_fixnum_value(JHat));
}
