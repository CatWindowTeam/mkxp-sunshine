#include "viewport.h"
#include "property-binding.h"
#include "flashable-binding.h"
#include "sceneelement-binding.h"
#include "binding-types.h"

DEF_TYPE(Viewport);

static mrb_value viewportInitialize(mrb_state *mrb, mrb_value self){
	Viewport *v;
	mrb_int argc = mrb_get_argc(mrb);

	if (argc == 0){
		v = new Viewport();
	}else if (argc == 1){
		mrb_value rectObj;
		mrb_get_args(mrb, "o", &rectObj);
		Rect *rect = getPrivateData<Rect>(mrb, rectObj, RectType);
		v = new Viewport(rect);
	}else{
		mrb_int x, y, width, height;
		mrb_get_args(mrb, "iiii", &x, &y, &width, &height);
		v = new Viewport(x, y, width, height);
	}

	setPrivateData(self, v, ViewportType);

	v->initDynAttribs();
	wrapProperty(mrb, self, &v->getRect(), "rect", RectType);
	wrapProperty(mrb, self, &v->getColor(), "color", ColorType);
	wrapProperty(mrb, self, &v->getTone(), "tone", ToneType);

	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "elements"), mrb_ary_new(mrb));
	return self;
}

DEF_PROP_OBJ_VAL(Viewport, Rect, Rect, "rect")
DEF_PROP_OBJ_VAL(Viewport, Color, Color, "color")
DEF_PROP_OBJ_VAL(Viewport, Tone, Tone, "tone")

DEF_PROP_F(Viewport, OriginX)
DEF_PROP_F(Viewport, OriginY)
DEF_PROP_F(Viewport, OriginZ)
DEF_PROP_F(Viewport, ScaleX)
DEF_PROP_F(Viewport, ScaleY)
DEF_PROP_F(Viewport, RotationX)
DEF_PROP_F(Viewport, RotationY)
DEF_PROP_F(Viewport, RotationZ)

void viewportBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Viewport");
	disposableBindingInit<Viewport>(mrb, klass);
	flashableBindingInit<Viewport, &ViewportType>(mrb, klass);
	sceneElementBindingInit<Viewport, &ViewportType>(mrb, klass);
	mrb_define_method(mrb, klass, "initialize", viewportInitialize, MRB_ARGS_OPT(4));

	INIT_PROP_BIND( Viewport, Rect,      "rect"     );
	INIT_PROP_BIND( Viewport, OriginX,   "origin_x" );
	INIT_PROP_BIND( Viewport, OriginY,   "origin_y" );
	INIT_PROP_BIND( Viewport, OriginZ,   "origin_z" );
	INIT_PROP_BIND( Viewport, ScaleX,    "scale_x"  );
	INIT_PROP_BIND( Viewport, ScaleY,    "scale_y"  );
	INIT_PROP_BIND( Viewport, RotationX, "rot_x"    );
	INIT_PROP_BIND( Viewport, RotationY, "rot_y"    );
	INIT_PROP_BIND( Viewport, RotationZ, "rot_z"    );
	INIT_PROP_BIND( Viewport, Color,     "color"    );
	INIT_PROP_BIND( Viewport, Tone,      "tone"     );
}
