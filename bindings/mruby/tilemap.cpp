#include "tilemap.h"
#include "viewport.h"
#include "bitmap.h"
#include "table.h"
#include "property-binding.h"
#include "binding-types.h"

DEF_TYPE_CUSTOMNAME_AND_FREE(TilemapAutotiles, "TilemapAutotiles", nullptr);
DEF_TYPE(Tilemap);

static mrb_value tilemapAutotilesSet(mrb_state *mrb, mrb_value self){
	Tilemap::Autotiles *a = getPrivateData<Tilemap::Autotiles>(mrb, self, TilemapAutotilesType);
	mrb_int i;
	mrb_value bitmapObj;
	mrb_get_args(mrb, "io", &i, &bitmapObj);
	Bitmap *bitmap = getPrivateData<Bitmap>(mrb, bitmapObj, BitmapType);
	a->set(i, bitmap);
	mrb_value ary = mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "array"));
	mrb_ary_set(mrb, ary, i, bitmapObj);
	return self;
}

static mrb_value tilemapAutotilesGet(mrb_state *mrb, mrb_value self){
	mrb_int i;
	mrb_get_args(mrb, "i", &i);
	if (i < 0 || i > 6)
		return mrb_nil_value();

	mrb_value ary = mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "array"));
	return mrb_ary_entry(ary, i);
}

static mrb_value tilemapInitialize(mrb_state *mrb, mrb_value self){
	mrb_value viewportObj = mrb_nil_value();
	Viewport *viewport = 0;
	mrb_get_args(mrb, "|o", &viewportObj);
	if (!mrb_nil_p(viewportObj))
		viewport = getPrivateData<Viewport>(mrb, viewportObj, ViewportType);

	Tilemap *t = new Tilemap(viewport);
	setPrivateData(self, t, TilemapType);
	mrb_iv_set(mrb, self, mrb_intern_lit(mrb, "viewport"), viewportObj);
	mrb_value autotilesObj = wrapProperty(mrb, self, &t->getAutotiles(), "autotiles", TilemapAutotilesType);
	mrb_value ary = mrb_ary_new_capa(mrb, 7);
	for (int i = 0; i < 7; ++i)
		mrb_ary_push(mrb, ary, mrb_nil_value());

	mrb_iv_set(mrb, autotilesObj, mrb_intern_lit(mrb, "array"), ary);
	mrb_iv_set(mrb, autotilesObj, mrb_intern_lit(mrb, "tilemap"), self);
	return self;
}

static mrb_value tilemapGetAutotiles(mrb_state *mrb, mrb_value self){
	checkDisposed<Tilemap>(mrb, self);
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "autotiles"));
}

static mrb_value tilemapUpdate(mrb_state *mrb, mrb_value self){
	getPrivateData<Tilemap>(mrb, self, TilemapType)->update();
	return mrb_nil_value();
}

static mrb_value tilemapGetViewport(mrb_state *mrb, mrb_value self){
	checkDisposed<Tilemap>(mrb, self);
	return mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "viewport"));
}

DEF_PROP_OBJ_REF(Tilemap, Bitmap, Tileset, "tileset")
DEF_PROP_OBJ_REF(Tilemap, Table, MapData, "map_data")
DEF_PROP_OBJ_REF(Tilemap, Table, FlashData, "flash_data")
DEF_PROP_OBJ_REF(Tilemap, Table, Priorities, "priorities")
DEF_PROP_B(Tilemap, Visible)
DEF_PROP_B(Tilemap, BetterWater)
DEF_PROP_B(Tilemap, Wrapping)
DEF_PROP_F(Tilemap, OX)
DEF_PROP_F(Tilemap, OY)

void tilemapBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "TilemapAutotiles");
	mrb_define_method(mrb, klass, "[]=", tilemapAutotilesSet, MRB_ARGS_REQ(2));
	mrb_define_method(mrb, klass, "[]", tilemapAutotilesGet, MRB_ARGS_REQ(1));

	klass = defineDataClass(mrb, "Tilemap");
	disposableBindingInit<Tilemap>(mrb, klass);
	mrb_define_method(mrb, klass, "initialize", tilemapInitialize, MRB_ARGS_OPT(1));
	mrb_define_method(mrb, klass, "autotiles", tilemapGetAutotiles, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "update", tilemapUpdate, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "viewport", tilemapGetViewport, MRB_ARGS_NONE());
	INIT_PROP_BIND( Tilemap, Tileset,     "tileset"      );
	INIT_PROP_BIND( Tilemap, MapData,     "map_data"     );
	INIT_PROP_BIND( Tilemap, FlashData,   "flash_data"   );
	INIT_PROP_BIND( Tilemap, Priorities,  "priorities"   );
	INIT_PROP_BIND( Tilemap, Visible,     "visible"      );
	INIT_PROP_BIND( Tilemap, BetterWater, "better_water" );
	INIT_PROP_BIND( Tilemap, Wrapping,    "wrapping"     );
	INIT_PROP_BIND( Tilemap, OX,          "origin_x"     );
	INIT_PROP_BIND( Tilemap, OY,          "origin_y"     );
}
