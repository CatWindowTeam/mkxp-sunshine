#include <algorithm>
#include "table.h"
#include "binding-types.h"
#include "serializable-binding.h"

DEF_TYPE(Table);

static int clampTableSize(mrb_int v){
	return std::max<mrb_int>(0, v);
}

static void parseTableSizes(mrb_state *mrb, int *x, int *y, int *z){
	mrb_int xs = 0, ys = 1, zs = 1;
	mrb_get_args(mrb, "i|ii", &xs, &ys, &zs);
	*x = clampTableSize(xs);
	*y = clampTableSize(ys);
	*z = clampTableSize(zs);
}

static mrb_value tableInitialize(mrb_state *mrb, mrb_value self){
	int x, y, z;
	parseTableSizes(mrb, &x, &y, &z);
	setPrivateData(self, new Table(x, y, z), TableType);
	return self;
}

static mrb_value tableResize(mrb_state *mrb, mrb_value self){
	Table *t = getPrivateData<Table>(mrb, self, TableType);
	int x, y, z;
	parseTableSizes(mrb, &x, &y, &z);
	t->resize(x, y, z);
	return mrb_nil_value();
}

static mrb_value tableXSize(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(getPrivateData<Table>(mrb, self, TableType)->xSize());
}

static mrb_value tableYSize(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(getPrivateData<Table>(mrb, self, TableType)->ySize());
}

static mrb_value tableZSize(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(getPrivateData<Table>(mrb, self, TableType)->zSize());
}

static mrb_value tableGetAt(mrb_state *mrb, mrb_value self){
	Table *t = getPrivateData<Table>(mrb, self, TableType);
	mrb_int x, y = 0, z = 0;
	mrb_get_args(mrb, "i|ii", &x, &y, &z);

	if (x < 0 || x >= t->xSize()
	||  y < 0 || y >= t->ySize()
	||  z < 0 || z >= t->zSize())
		return mrb_nil_value();

	return mrb_fixnum_value(t->get(x, y, z));
}

static mrb_value tableSetAt(mrb_state *mrb, mrb_value self){
	Table *t = getPrivateData<Table>(mrb, self, TableType);
	mrb_value *argv;
	mrb_int argc;
	mrb_get_args(mrb, "*", &argv, &argc);

	if (argc < 2 || argc > 4)
		mrb_raisef(mrb, E_ARGUMENT_ERROR, "wrong number of arguments (given %i, expected 2..4)", argc);

	mrb_int pos[3] = {0, 0, 0};
	for (mrb_int i = 0; i < argc - 1; ++i)
		pos[i] = mrb_as_int(mrb, argv[i]);
	mrb_int value = mrb_as_int(mrb, argv[argc - 1]);

	t->set(value, pos[0], pos[1], pos[2]);
	return argv[argc - 1];
}

void tableBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Table");
	serializableBindingInit<Table, &TableType>(mrb, klass);
	mrb_define_method(mrb, klass, "initialize", tableInitialize, MRB_ARGS_ARG(1, 2));
	mrb_define_method(mrb, klass, "initialize_copy", initializeCopy<Table, &TableType>, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "resize", tableResize, MRB_ARGS_ARG(1, 2));
	mrb_define_method(mrb, klass, "xsize", tableXSize, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "ysize", tableYSize, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "zsize", tableZSize, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "[]", tableGetAt, MRB_ARGS_ARG(1, 2));
	mrb_define_method(mrb, klass, "[]=", tableSetAt, MRB_ARGS_ANY());
}
