#include "lightmap.h"
#include "property-binding.h"
#include "flashable-binding.h"
#include "viewportelement-binding.h"
#include "binding-types.h"

DEF_TYPE(LightMap);

static mrb_value lightmapInitialize(mrb_state *mrb, mrb_value self){
	LightMap *s = viewportElementInitialize<LightMap>(mrb, self);
	setPrivateData(self, s, LightMapType);
	s->initDynAttribs();
	return self;
}

DEF_PROP_OBJ_REF(LightMap, Bitmap, WallMap, "wallmap")
DEF_PROP_I(LightMap, CameraX)
DEF_PROP_I(LightMap, CameraY)
DEF_PROP_I(LightMap, TilemapOffsetX)
DEF_PROP_I(LightMap, TilemapOffsetY)
DEF_PROP_I(LightMap, Scale)
DEF_PROP_B(LightMap, SnapToMap)

static mrb_value LightMapGetSmooth(mrb_state *mrb, mrb_value self){
	LightMap *k = getPrivateData<LightMap>(mrb, self, LightMapType);
	return mrb_bool_value(k->smooth);
}

static mrb_value LightMapSetSmooth(mrb_state *mrb, mrb_value self){
	LightMap *k = getPrivateData<LightMap>(mrb, self, LightMapType);
	mrb_bool value;
	mrb_get_args(mrb, "b", &value);
	k->smooth = value;
	return mrb_bool_value(value);
}

static mrb_value clearStaticSources(mrb_state *mrb, mrb_value self){
	getPrivateData<LightMap>(mrb, self, LightMapType)->clearStaticLightSources();
	return mrb_nil_value();
}

static mrb_value clearDynamicSources(mrb_state *mrb, mrb_value self){
	getPrivateData<LightMap>(mrb, self, LightMapType)->clearDynamicLightSources();
	return mrb_nil_value();
}

static LightSource readLightSource(mrb_state *mrb){
	mrb_float x, y, power, radius;
	mrb_value colorObj;
	mrb_get_args(mrb, "ffffo", &x, &y, &power, &radius, &colorObj);
	Color *color = getPrivateData<Color>(mrb, colorObj, ColorType);
	return LightSource(x, y, power, radius, *color);
}

static mrb_value addStaticSource(mrb_state *mrb, mrb_value self){
	LightMap *k = getPrivateData<LightMap>(mrb, self, LightMapType);
	k->addStaticLightSource(readLightSource(mrb));
	return mrb_nil_value();
}

static mrb_value addDynamicSource(mrb_state *mrb, mrb_value self){
	LightMap *k = getPrivateData<LightMap>(mrb, self, LightMapType);
	k->addDynamicLightSource(readLightSource(mrb));
	return mrb_nil_value();
}

static mrb_value removeStaticSource(mrb_state *mrb, mrb_value self){
	LightMap *k = getPrivateData<LightMap>(mrb, self, LightMapType);
	mrb_float x, y;
	mrb_get_args(mrb, "ff", &x, &y);
	k->removeStaticLightSource(x, y);
	return mrb_nil_value();
}

static mrb_value setAmbient(mrb_state *mrb, mrb_value self){
	LightMap *k = getPrivateData<LightMap>(mrb, self, LightMapType);
	mrb_float value;
	mrb_get_args(mrb, "f", &value);
	k->setAmbient(value);
	return mrb_nil_value();
}

void lightmapBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "LightMap");
	disposableBindingInit<LightMap>(mrb, klass);
	flashableBindingInit<LightMap, &LightMapType>(mrb, klass);
	viewportElementBindingInit<LightMap, &LightMapType>(mrb, klass);

	mrb_define_method(mrb, klass, "initialize", lightmapInitialize, MRB_ARGS_OPT(1));

	INIT_PROP_BIND( LightMap, WallMap,        "wallmap"          );
	INIT_PROP_BIND( LightMap, CameraX,        "camera_x"         );
	INIT_PROP_BIND( LightMap, CameraY,        "camera_y"         );
	INIT_PROP_BIND( LightMap, TilemapOffsetX, "tilemap_offset_x" );
	INIT_PROP_BIND( LightMap, TilemapOffsetY, "tilemap_offset_y" );
	INIT_PROP_BIND( LightMap, Scale,          "scale"            );
	INIT_PROP_BIND( LightMap, Smooth,         "smooth"           );
	INIT_PROP_BIND( LightMap, SnapToMap,      "snap_to_map"      );

	mrb_define_method(mrb, klass, "clear_static_sources", clearStaticSources, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "clear_dynamic_sources", clearDynamicSources, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "add_static_source", addStaticSource, MRB_ARGS_REQ(5));
	mrb_define_method(mrb, klass, "add_dynamic_source", addDynamicSource, MRB_ARGS_REQ(5));
	mrb_define_method(mrb, klass, "remove_static_source", removeStaticSource, MRB_ARGS_REQ(2));
	mrb_define_method(mrb, klass, "ambient=", setAmbient, MRB_ARGS_REQ(1));
}
