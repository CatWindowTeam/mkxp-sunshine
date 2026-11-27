#include "plane.h"
#include "property-binding.h"
#include "viewportelement-binding.h"
#include "binding-types.h"

DEF_TYPE(Plane);

static mrb_value planeInitialize(mrb_state *mrb, mrb_value self){
	Plane *p = viewportElementInitialize<Plane>(mrb, self);
	setPrivateData(self, p, PlaneType);
	p->initDynAttribs();
	wrapProperty(mrb, self, &p->getSrcRect(), "src_rect", RectType);
	wrapProperty(mrb, self, &p->getColor(), "color", ColorType);
	wrapProperty(mrb, self, &p->getTone(), "tone", ToneType);
	return self;
}

DEF_PROP_OBJ_REF(Plane, Bitmap, Bitmap, "bitmap")
DEF_PROP_OBJ_VAL(Plane, Rect, SrcRect, "src_rect")
DEF_PROP_OBJ_VAL(Plane, Color, Color, "color")
DEF_PROP_OBJ_VAL(Plane, Tone, Tone, "tone")
DEF_PROP_I(Plane, OX)
DEF_PROP_I(Plane, OY)
DEF_PROP_I(Plane, Opacity)
DEF_PROP_I(Plane, BlendType)
DEF_PROP_I(Plane, Shader)
DEF_PROP_F(Plane, ScaleX)
DEF_PROP_F(Plane, ScaleY)

void planeBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Plane");
	disposableBindingInit<Plane>(mrb, klass);
	viewportElementBindingInit<Plane, &PlaneType>(mrb, klass);
	mrb_define_method(mrb, klass, "initialize", planeInitialize, MRB_ARGS_OPT(1));
	INIT_PROP_BIND( Plane, Bitmap,    "bitmap"     );
	INIT_PROP_BIND( Plane, SrcRect,   "src_rect"   );
	INIT_PROP_BIND( Plane, OX,        "origin_x"   );
	INIT_PROP_BIND( Plane, OY,        "origin_y"   );
	INIT_PROP_BIND( Plane, ScaleX,    "scale_x"    );
	INIT_PROP_BIND( Plane, ScaleY,    "scale_y"    );
	INIT_PROP_BIND( Plane, Opacity,   "opacity"    );
	INIT_PROP_BIND( Plane, BlendType, "blend_type" );
	INIT_PROP_BIND( Plane, Color,     "color"      );
	INIT_PROP_BIND( Plane, Tone,      "tone"       );
	INIT_PROP_BIND( Plane, Shader,    "shader"     );
}
