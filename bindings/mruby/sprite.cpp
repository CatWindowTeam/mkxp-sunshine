#include "sprite.h"
#include "property-binding.h"
#include "flashable-binding.h"
#include "viewportelement-binding.h"
#include "binding-types.h"

DEF_TYPE(Sprite);

static mrb_value spriteInitialize(mrb_state *mrb, mrb_value self){
	Sprite *s = viewportElementInitialize<Sprite>(mrb, self);
	setPrivateData(self, s, SpriteType);

	s->initDynAttribs();
	wrapProperty(mrb, self, &s->getSrcRect(), "src_rect", RectType);
	wrapProperty(mrb, self, &s->getColor(), "color", ColorType);
	wrapProperty(mrb, self, &s->getTone(), "tone", ToneType);
	wrapProperty(mrb, self, &s->getModulate(), "modulate", ColorType);
	return self;
}

DEF_PROP_OBJ_REF(Sprite, Bitmap, Bitmap, "bitmap")
DEF_PROP_OBJ_VAL(Sprite, Rect, SrcRect, "src_rect")
DEF_PROP_OBJ_VAL(Sprite, Color, Color, "color")
DEF_PROP_OBJ_VAL(Sprite, Tone, Tone, "tone")
DEF_PROP_OBJ_VAL(Sprite, Color, Modulate, "modulate")

DEF_PROP_I(Sprite, BushDepth)
DEF_PROP_I(Sprite, BushOpacity)
DEF_PROP_I(Sprite, BlendType)
DEF_PROP_I(Sprite, WaveAmp)
DEF_PROP_I(Sprite, WaveLength)
DEF_PROP_I(Sprite, WaveSpeed)
DEF_PROP_F(Sprite, WavePhase)
DEF_PROP_I(Sprite, Shader)
DEF_PROP_F(Sprite, Opacity)
DEF_PROP_F(Sprite, X)
DEF_PROP_F(Sprite, Y)
DEF_PROP_F(Sprite, Z)
DEF_PROP_F(Sprite, OriginX)
DEF_PROP_F(Sprite, OriginY)
DEF_PROP_F(Sprite, OriginZ)
DEF_PROP_F(Sprite, ScaleX)
DEF_PROP_F(Sprite, ScaleY)
DEF_PROP_F(Sprite, RotationX)
DEF_PROP_F(Sprite, RotationY)
DEF_PROP_F(Sprite, RotationZ)
DEF_PROP_B(Sprite, MirrorX)
DEF_PROP_B(Sprite, MirrorY)
DEF_PROP_B(Sprite, Obscured)
DEF_PROP_B(Sprite, PerspectiveMode)

static mrb_value SpriteGetSmooth(mrb_state *mrb, mrb_value self){
	Sprite *k = getPrivateData<Sprite>(mrb, self, SpriteType);
	return mrb_bool_value(k->smooth);
}

static mrb_value SpriteSetSmooth(mrb_state *mrb, mrb_value self){
	Sprite *k = getPrivateData<Sprite>(mrb, self, SpriteType);
	mrb_bool value;
	mrb_get_args(mrb, "b", &value);
	k->smooth = value;
	return mrb_bool_value(value);
}

static mrb_value spriteWidth(mrb_state *mrb, mrb_value self){
	Sprite *s = getPrivateData<Sprite>(mrb, self, SpriteType);
	int value = 0;
	MRUBY_EXCEPTION_HANDLE( value = s->getWidth(); )
	return mrb_fixnum_value(value);
}

static mrb_value spriteHeight(mrb_state *mrb, mrb_value self){
	Sprite *s = getPrivateData<Sprite>(mrb, self, SpriteType);
	int value = 0;
	MRUBY_EXCEPTION_HANDLE( value = s->getHeight(); );
	return mrb_fixnum_value(value);
}

void spriteBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Sprite");

	disposableBindingInit<Sprite>(mrb, klass);
	flashableBindingInit<Sprite, &SpriteType>(mrb, klass);
	viewportElementBindingInit<Sprite, &SpriteType>(mrb, klass);

	mrb_define_method(mrb, klass, "initialize", spriteInitialize, MRB_ARGS_OPT(1));

	INIT_PROP_BIND( Sprite, Bitmap,          "bitmap"       );
	INIT_PROP_BIND( Sprite, SrcRect,         "src_rect"     );
	INIT_PROP_BIND( Sprite, X,               "x"            );
	INIT_PROP_BIND( Sprite, Y,               "y"            );
	INIT_PROP_BIND( Sprite, Z,               "z"            );
	INIT_PROP_BIND( Sprite, OriginX,         "origin_x"     );
	INIT_PROP_BIND( Sprite, OriginY,         "origin_y"     );
	INIT_PROP_BIND( Sprite, OriginZ,         "origin_z"     );
	INIT_PROP_BIND( Sprite, ScaleX,          "scale_x"      );
	INIT_PROP_BIND( Sprite, ScaleY,          "scale_y"      );
	INIT_PROP_BIND( Sprite, MirrorX,         "mirror_x"     );
	INIT_PROP_BIND( Sprite, MirrorY,         "mirror_y"     );
	INIT_PROP_BIND( Sprite, BushDepth,       "bush_depth"   );
	INIT_PROP_BIND( Sprite, Opacity,         "opacity"      );
	INIT_PROP_BIND( Sprite, BlendType,       "blend_type"   );
	INIT_PROP_BIND( Sprite, Color,           "color"        );
	INIT_PROP_BIND( Sprite, Tone,            "tone"         );
	INIT_PROP_BIND( Sprite, Modulate,        "modulate"     );
	INIT_PROP_BIND( Sprite, Obscured,        "obscured"     );
	INIT_PROP_BIND( Sprite, Shader,          "shader"       );
	INIT_PROP_BIND( Sprite, Smooth,          "smooth"       );
	INIT_PROP_BIND( Sprite, PerspectiveMode, "perspective"  );
	INIT_PROP_BIND( Sprite, RotationX,       "rot_x"        );
	INIT_PROP_BIND( Sprite, RotationY,       "rot_y"        );
	INIT_PROP_BIND( Sprite, RotationZ,       "rot_z"        );
	INIT_PROP_BIND( Sprite, BushOpacity,     "bush_opacity" );
	INIT_PROP_BIND( Sprite, WaveAmp,         "wave_amp"     );
	INIT_PROP_BIND( Sprite, WaveLength,      "wave_length"  );
	INIT_PROP_BIND( Sprite, WaveSpeed,       "wave_speed"   );
	INIT_PROP_BIND( Sprite, WavePhase,       "wave_phase"   );

	mrb_define_method(mrb, klass, "width", spriteWidth, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "height", spriteHeight, MRB_ARGS_NONE());
}
