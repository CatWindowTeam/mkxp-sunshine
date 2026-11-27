#include "bitmap.h"
#include "font.h"
#include "disposable-binding.h"
#include "binding-types.h"

DEF_TYPE(Bitmap);

static void bitmapInitProps(mrb_state *mrb, Bitmap *b, mrb_value self){
	struct RClass *fontKlass = mrb_class_get(mrb, "Font");
	mrb_value fontObj = mrb_obj_new(mrb, fontKlass, 0, nullptr);
	Font *font = getPrivateData<Font>(mrb, fontObj, FontType);
	b->setInitFont(font);
	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "font"), fontObj);
}

static mrb_value bitmapInitialize(mrb_state *mrb, mrb_value self){
	Bitmap *b = 0;
	if (mrb_get_argc(mrb) == 1){
		const char *filename;
		mrb_get_args(mrb, "z", &filename);
		GUARD_EXC( b = new Bitmap(filename); )
	}else{
		mrb_int width, height;
		mrb_get_args(mrb, "ii", &width, &height);
		GUARD_EXC( b = new Bitmap(width, height); )
	}

	setPrivateData(self, b, BitmapType);
	bitmapInitProps(mrb, b, self);
	return self;
}

static mrb_value bitmapWidth(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	int value = 0;
	GUARD_EXC( value = b->width(); )
	return mrb_fixnum_value(value);
}

static mrb_value bitmapHeight(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	int value = 0;
	GUARD_EXC( value = b->height(); )
	return mrb_fixnum_value(value);
}

static mrb_value bitmapRect(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	IntRect rect;
	GUARD_EXC( rect = b->rect(); )
	return wrapObject(mrb, new Rect(rect), RectType);
}

static mrb_value bitmapBlt(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_int x, y;
	mrb_int opacity = 255;
	mrb_value srcObj, srcRectObj;
	mrb_get_args(mrb, "iioo|i", &x, &y, &srcObj, &srcRectObj, &opacity);
	Bitmap *src = getPrivateData<Bitmap>(mrb, srcObj, BitmapType);
	Rect *srcRect = getPrivateData<Rect>(mrb, srcRectObj, RectType);
	GUARD_EXC( b->blt(x, y, *src, srcRect->toIntRect(), opacity); )
	return self;
}

static mrb_value bitmapStretchBlt(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_value destRectObj, srcObj, srcRectObj;
	mrb_int opacity = 255;
	mrb_get_args(mrb, "ooo|i", &destRectObj, &srcObj, &srcRectObj, &opacity);
	Bitmap *src = getPrivateData<Bitmap>(mrb, srcObj, BitmapType);
	Rect *destRect = getPrivateData<Rect>(mrb, destRectObj, RectType);
	Rect *srcRect = getPrivateData<Rect>(mrb, srcRectObj, RectType);
	GUARD_EXC( b->stretchBlt(destRect->toIntRect(), *src, srcRect->toIntRect(), opacity); )
	return self;
}

static mrb_value bitmapFillRect(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_value colorObj;

	if (mrb_get_argc(mrb) == 2){
		mrb_value rectObj;
		mrb_get_args(mrb, "oo", &rectObj, &colorObj);
		Rect *rect = getPrivateData<Rect>(mrb, rectObj, RectType);
		Color *color = getPrivateData<Color>(mrb, colorObj, ColorType);
		GUARD_EXC( b->fillRect(rect->toIntRect(), color->norm); )
	}else{
		mrb_int x, y, width, height;
		mrb_get_args(mrb, "iiiio", &x, &y, &width, &height, &colorObj);
		Color *color = getPrivateData<Color>(mrb, colorObj, ColorType);
		GUARD_EXC( b->fillRect(x, y, width, height, color->norm); )
	}
	return self;
}

static mrb_value bitmapClear(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	GUARD_EXC( b->clear(); )
	return self;
}

static mrb_value bitmapGetPixel(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_int x, y;
	mrb_get_args(mrb, "ii", &x, &y);
	Color value;
	GUARD_EXC( value = b->getPixel(x, y); )
	return wrapObject(mrb, new Color(value), ColorType);
}

static mrb_value bitmapSetPixel(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_int x, y;
	mrb_value colorObj;
	mrb_get_args(mrb, "iio", &x, &y, &colorObj);
	Color *color = getPrivateData<Color>(mrb, colorObj, ColorType);
	GUARD_EXC( b->setPixel(x, y, *color); )
	return self;
}

static mrb_value bitmapHueChange(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_int hue;
	mrb_get_args(mrb, "i", &hue);
	GUARD_EXC( b->hueChange(hue); )
	return self;
}

static mrb_value bitmapDrawText(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_value strObj;
	mrb_int align = Bitmap::Left;
	mrb_int argc = mrb_get_argc(mrb);

	if (argc == 2 || argc == 3){
		mrb_value rectObj;
		mrb_get_args(mrb, "oo|i", &rectObj, &strObj, &align);
		Rect *rect = getPrivateData<Rect>(mrb, rectObj, RectType);
		const char *str = getStringArg(mrb, strObj);
		GUARD_EXC( b->drawText(rect->toIntRect(), str, align); )
	}else{
		mrb_int x, y, width, height;
		mrb_get_args(mrb, "iiiio|i", &x, &y, &width, &height, &strObj, &align);
		const char *str = getStringArg(mrb, strObj);
		GUARD_EXC( b->drawText(x, y, width, height, str, align); )
	}
	return self;
}

static mrb_value bitmapTextSize(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_value strObj;
	mrb_get_args(mrb, "o", &strObj);
	const char *str = getStringArg(mrb, strObj);
	IntRect value;
	GUARD_EXC( value = b->textSize(str); )
	return wrapObject(mrb, new Rect(value), RectType);
}

static mrb_value bitmapGetFont(mrb_state *mrb, mrb_value self){
	checkDisposed<Bitmap>(mrb, self);
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "font"));
}

static mrb_value bitmapSetFont(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_value fontObj;
	mrb_get_args(mrb, "o", &fontObj);
	Font *font = getPrivateData<Font>(mrb, fontObj, FontType);
	GUARD_EXC( b->setFont(*font); )
	return fontObj;
}

static mrb_value bitmapGradientFillRect(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_value color1Obj, color2Obj, color3Obj, color4Obj;
	mrb_bool vertical = false;
	mrb_int argc = mrb_get_argc(mrb);

	if (argc == 3 || argc == 4){
		mrb_value rectObj;
		mrb_get_args(mrb, "ooo|b", &rectObj, &color1Obj, &color2Obj, &vertical);
		Rect *rect = getPrivateData<Rect>(mrb, rectObj, RectType);
		Color *color1 = getPrivateData<Color>(mrb, color1Obj, ColorType);
		Color *color2 = getPrivateData<Color>(mrb, color2Obj, ColorType);
		GUARD_EXC( b->gradientFillRect(rect->toIntRect(), color1->norm, color2->norm, vertical); )
	}else if (argc == 6 || argc == 7){
		mrb_int x, y, width, height;
		mrb_get_args(mrb, "iiiioo|b", &x, &y, &width, &height, &color1Obj, &color2Obj, &vertical);
		Color *color1 = getPrivateData<Color>(mrb, color1Obj, ColorType);
		Color *color2 = getPrivateData<Color>(mrb, color2Obj, ColorType);
		GUARD_EXC( b->gradientFillRect(x, y, width, height, color1->norm, color2->norm, vertical); )
	}else if (argc == 5){
		mrb_value rectObj;
		mrb_get_args(mrb, "ooooo", &rectObj, &color1Obj, &color2Obj, &color3Obj, &color4Obj);
		Rect *rect = getPrivateData<Rect>(mrb, rectObj, RectType);
		Color *color1 = getPrivateData<Color>(mrb, color1Obj, ColorType);
		Color *color2 = getPrivateData<Color>(mrb, color2Obj, ColorType);
		Color *color3 = getPrivateData<Color>(mrb, color3Obj, ColorType);
		Color *color4 = getPrivateData<Color>(mrb, color4Obj, ColorType);
		GUARD_EXC( b->gradientFillRect(rect->toIntRect(), color1->norm, color2->norm, color3->norm, color4->norm); )
	}else{
		mrb_int x, y, width, height;
		mrb_get_args(mrb, "iiiioooo", &x, &y, &width, &height, &color1Obj, &color2Obj, &color3Obj, &color4Obj);
		Color *color1 = getPrivateData<Color>(mrb, color1Obj, ColorType);
		Color *color2 = getPrivateData<Color>(mrb, color2Obj, ColorType);
		Color *color3 = getPrivateData<Color>(mrb, color3Obj, ColorType);
		Color *color4 = getPrivateData<Color>(mrb, color4Obj, ColorType);
		GUARD_EXC( b->gradientFillRect(x, y, width, height, color1->norm, color2->norm, color3->norm, color4->norm); )
	}
	return self;
}

static mrb_value bitmapClearRect(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	if (mrb_get_argc(mrb) == 1){
		mrb_value rectObj;
		mrb_get_args(mrb, "o", &rectObj);
		Rect *rect = getPrivateData<Rect>(mrb, rectObj, RectType);
		GUARD_EXC( b->clearRect(rect->toIntRect()); )
	}else{
		mrb_int x, y, width, height;
		mrb_get_args(mrb, "iiii", &x, &y, &width, &height);
		GUARD_EXC( b->clearRect(x, y, width, height); )
	}
	return self;
}

static mrb_value bitmapBlur(mrb_state *mrb, mrb_value self){
	getPrivateData<Bitmap>(mrb, self, BitmapType)->blur();
	return mrb_nil_value();
}

static mrb_value bitmapRadialBlur(mrb_state *mrb, mrb_value self){
	Bitmap *b = getPrivateData<Bitmap>(mrb, self, BitmapType);
	mrb_int angle, divisions;
	mrb_get_args(mrb, "ii", &angle, &divisions);
	b->radialBlur(angle, divisions);
	return mrb_nil_value();
}

static mrb_value bitmapInitializeCopy(mrb_state *mrb, mrb_value self){
	mrb_value origObj;
	mrb_get_args(mrb, "o", &origObj);
	Bitmap *orig = getPrivateData<Bitmap>(mrb, origObj, BitmapType);
	Bitmap *b = 0;
	GUARD_EXC( b = new Bitmap(*orig); )
	setPrivateData(self, b, BitmapType);
	bitmapInitProps(mrb, b, self);
	b->setFont(orig->getFont());
	return self;
}

void bitmapBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Bitmap");
	disposableBindingInit<Bitmap>(mrb, klass);
	mrb_define_method(mrb, klass, "initialize", bitmapInitialize, MRB_ARGS_ARG(1, 1));
	mrb_define_method(mrb, klass, "initialize_copy", bitmapInitializeCopy, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "width", bitmapWidth, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "height", bitmapHeight, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "rect", bitmapRect, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "blt", bitmapBlt, MRB_ARGS_ARG(4, 1));
	mrb_define_method(mrb, klass, "stretch_blt", bitmapStretchBlt, MRB_ARGS_ARG(3, 1));
	mrb_define_method(mrb, klass, "fill_rect", bitmapFillRect, MRB_ARGS_ARG(2, 3));
	mrb_define_method(mrb, klass, "clear", bitmapClear, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "get_pixel", bitmapGetPixel, MRB_ARGS_REQ(2));
	mrb_define_method(mrb, klass, "set_pixel", bitmapSetPixel, MRB_ARGS_REQ(3));
	mrb_define_method(mrb, klass, "hue_change", bitmapHueChange, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "draw_text", bitmapDrawText, MRB_ARGS_ARG(2, 5));
	mrb_define_method(mrb, klass, "text_size", bitmapTextSize, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "gradient_fill_rect", bitmapGradientFillRect, MRB_ARGS_ARG(3, 5));
	mrb_define_method(mrb, klass, "clear_rect", bitmapClearRect, MRB_ARGS_ARG(1, 3));
	mrb_define_method(mrb, klass, "blur", bitmapBlur, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "radial_blur", bitmapRadialBlur, MRB_ARGS_REQ(2));
	mrb_define_method(mrb, klass, "font", bitmapGetFont, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "font=", bitmapSetFont, MRB_ARGS_REQ(1));
}
