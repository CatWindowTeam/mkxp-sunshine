#include <mruby.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

struct MarshalReader{
	mrb_state *mrb;
	const unsigned char *p;
	const unsigned char *end;
	mrb_value objs;
	mrb_value syms;
};

static mrb_value readObject(MarshalReader &r);

static void marshalError(MarshalReader &r, const char *msg){
	mrb_state *mrb = r.mrb;
	mrb_raise(mrb, E_ARGUMENT_ERROR, msg);
}

static unsigned char readByte(MarshalReader &r){
	if (r.p >= r.end)
		marshalError(r, "marshal data too short");
	return *r.p++;
}

static int64_t readLong(MarshalReader &r){
	int c = (signed char)readByte(r);
	if (c == 0)
		return 0;

	if (c > 0){
		if (4 < c && c < 128)
			return c - 5;

		int64_t x = 0;
		for (int i = 0; i < c; ++i)
			x |= (int64_t)readByte(r) << (8 * i);
		return x;
	}

	if (-129 < c && c < -4)
		return c + 5;

	c = -c;
	int64_t x = -1;
	for (int i = 0; i < c; ++i){
		x &= ~((int64_t)0xff << (8 * i));
		x |= (int64_t)readByte(r) << (8 * i);
	}
	return x;
}

static const unsigned char *readBytes(MarshalReader &r, int64_t len){
	if (len < 0 || len > r.end - r.p)
		marshalError(r, "marshal data too short");
	const unsigned char *start = r.p;
	r.p += len;
	return start;
}

static void registerObject(MarshalReader &r, mrb_value v){
	mrb_ary_push(r.mrb, r.objs, v);
}

static mrb_sym readSymbolBody(MarshalReader &r){
	int64_t len = readLong(r);
	const unsigned char *s = readBytes(r, len);
	mrb_sym sym = mrb_intern(r.mrb, (const char*)s, (size_t)len);
	mrb_ary_push(r.mrb, r.syms, mrb_symbol_value(sym));
	return sym;
}

static mrb_sym readSymbol(MarshalReader &r){
	unsigned char type = readByte(r);
	if (type == ':')
		return readSymbolBody(r);

	if (type == ';'){
		int64_t idx = readLong(r);
		if (idx < 0 || idx >= RARRAY_LEN(r.syms))
			marshalError(r, "bad symbol");
		return mrb_symbol(mrb_ary_entry(r.syms, (mrb_int)idx));
	}

	if (type == 'I'){
		mrb_sym sym = readSymbol(r);
		int64_t n = readLong(r);
		for (int64_t i = 0; i < n; ++i){
			readSymbol(r);
			readObject(r);
		}
		return sym;
	}

	marshalError(r, "dump format error (symbol expected)");
	return 0;
}

static struct RClass *resolveClassPath(MarshalReader &r, const char *path, size_t len){
	mrb_state *mrb = r.mrb;
	struct RClass *cur = mrb->object_class;
	size_t start = 0;
	while (start <= len){
		size_t stop = start;
		while (stop < len && !(path[stop] == ':' && stop + 1 < len && path[stop + 1] == ':'))
			++stop;

		mrb_value c = mrb_const_get(mrb, mrb_obj_value(cur), mrb_intern(mrb, path + start, stop - start));
		if (mrb_type(c) != MRB_TT_CLASS && mrb_type(c) != MRB_TT_MODULE)
			marshalError(r, "dump format error (not a class or module)");
		cur = mrb_class_ptr(c);
		if (stop >= len)
			break;
		start = stop + 2;
	}
	return cur;
}

static struct RClass *readClassName(MarshalReader &r){
	mrb_sym sym = readSymbol(r);
	mrb_int len;
	const char *name = mrb_sym_name_len(r.mrb, sym, &len);
	return resolveClassPath(r, name, (size_t)len);
}

static void readIvars(MarshalReader &r, mrb_value obj, bool apply){
	int64_t n = readLong(r);
	for (int64_t i = 0; i < n; ++i){
		mrb_sym key = readSymbol(r);
		mrb_value v = readObject(r);
		if (!apply)
			continue;

		mrb_int len;
		const char *name = mrb_sym_name_len(r.mrb, key, &len);
		if (len > 0 && name[0] == '@' && mrb_type(obj) == MRB_TT_OBJECT)
			mrb_obj_iv_set(r.mrb, mrb_obj_ptr(obj), key, v);
	}
}

static mrb_value readUserDefined(MarshalReader &r, bool hasIvars){
	struct RClass *klass = readClassName(r);
	int64_t len = readLong(r);
	const unsigned char *s = readBytes(r, len);
	mrb_value data = mrb_str_new(r.mrb, (const char*)s, (mrb_int)len);
	if (hasIvars)
		readIvars(r, data, false);

	mrb_value obj = mrb_funcall_id(r.mrb, mrb_obj_value(klass), mrb_intern_lit(r.mrb, "_load"), 1, data);
	registerObject(r, obj);
	return obj;
}

static mrb_value readInstanceWrapped(MarshalReader &r){
	if (r.p < r.end && *r.p == 'u'){
		++r.p;
		return readUserDefined(r, true);
	}

	mrb_value obj = readObject(r);
	readIvars(r, obj, true);
	return obj;
}

static mrb_value readBignum(MarshalReader &r){
	unsigned char sign = readByte(r);
	int64_t words = readLong(r);
	const unsigned char *s = readBytes(r, words * 2);
	uint64_t v = 0;
	for (int64_t i = 0; i < words * 2; ++i){
		if (i < 8)
			v |= (uint64_t)s[i] << (8 * i);
		else if (s[i] != 0)
			marshalError(r, "bignum too big");
	}
	if (v > (uint64_t)INT64_MAX)
		marshalError(r, "bignum too big");

	int64_t signedValue = sign == '-' ? -(int64_t)v : (int64_t)v;
	mrb_value obj = mrb_int_value(r.mrb, (mrb_int)signedValue);
	registerObject(r, obj);
	return obj;
}

static mrb_value readFloat(MarshalReader &r){
	int64_t len = readLong(r);
	const unsigned char *s = readBytes(r, len);
	char buf[64];
	size_t n = 0;
	while (n < (size_t)len && s[n] != 0 && n < sizeof(buf) - 1){
		buf[n] = (char)s[n];
		++n;
	}
	buf[n] = 0;

	double d;
	if (strcmp(buf, "inf") == 0)
		d = HUGE_VAL;
	else if (strcmp(buf, "-inf") == 0)
		d = -HUGE_VAL;
	else if (strcmp(buf, "nan") == 0)
		d = strtod("nan", nullptr);
	else
		d = strtod(buf, nullptr);

	mrb_value obj = mrb_float_value(r.mrb, d);
	registerObject(r, obj);
	return obj;
}

static mrb_value readObject(MarshalReader &r){
	mrb_state *mrb = r.mrb;
	unsigned char type = readByte(r);

	switch (type){
	case '0':
		return mrb_nil_value();
	case 'T':
		return mrb_true_value();
	case 'F':
		return mrb_false_value();
	case 'i':
		return mrb_int_value(mrb, (mrb_int)readLong(r));
	case ':':
		return mrb_symbol_value(readSymbolBody(r));
	case ';':{
		r.p--;
		return mrb_symbol_value(readSymbol(r));
	}
	case '@':{
		int64_t idx = readLong(r);
		if (idx < 0 || idx >= RARRAY_LEN(r.objs))
			marshalError(r, "dump format error (unlinked)");
		return mrb_ary_entry(r.objs, (mrb_int)idx);
	}
	case 'I':
		return readInstanceWrapped(r);
	case 'f':
		return readFloat(r);
	case 'l':
		return readBignum(r);
	case '"':{
		int64_t len = readLong(r);
		const unsigned char *s = readBytes(r, len);
		mrb_value str = mrb_str_new(mrb, (const char*)s, (mrb_int)len);
		registerObject(r, str);
		return str;
	}
	case '[':{
		int64_t n = readLong(r);
		mrb_value ary = mrb_ary_new_capa(mrb, (mrb_int)n);
		registerObject(r, ary);
		for (int64_t i = 0; i < n; ++i){
			int ai = mrb_gc_arena_save(mrb);
			mrb_ary_push(mrb, ary, readObject(r));
			mrb_gc_arena_restore(mrb, ai);
		}
		return ary;
	}
	case '{':
	case '}':{
		int64_t n = readLong(r);
		mrb_value hash = mrb_hash_new_capa(mrb, (mrb_int)n);
		registerObject(r, hash);
		for (int64_t i = 0; i < n; ++i){
			int ai = mrb_gc_arena_save(mrb);
			mrb_value key = readObject(r);
			mrb_value val = readObject(r);
			mrb_hash_set(mrb, hash, key, val);
			mrb_gc_arena_restore(mrb, ai);
		}
		if (type == '}'){
			mrb_value def = readObject(r);
			mrb_funcall_id(mrb, hash, mrb_intern_lit(mrb, "default="), 1, def);
		}
		return hash;
	}
	case 'o':{
		struct RClass *klass = readClassName(r);
		mrb_value obj = mrb_obj_value(mrb_obj_alloc(mrb, MRB_TT_OBJECT, klass));
		registerObject(r, obj);
		int64_t n = readLong(r);
		for (int64_t i = 0; i < n; ++i){
			int ai = mrb_gc_arena_save(mrb);
			mrb_sym key = readSymbol(r);
			mrb_value v = readObject(r);
			mrb_obj_iv_set(mrb, mrb_obj_ptr(obj), key, v);
			mrb_gc_arena_restore(mrb, ai);
		}
		return obj;
	}
	case 'u':
		return readUserDefined(r, false);
	case 'U':{
		struct RClass *klass = readClassName(r);
		mrb_value obj = mrb_obj_value(mrb_obj_alloc(mrb, MRB_TT_OBJECT, klass));
		registerObject(r, obj);
		mrb_value data = readObject(r);
		mrb_funcall_id(mrb, obj, mrb_intern_lit(mrb, "marshal_load"), 1, data);
		return obj;
	}
	case 'e':{
		readClassName(r);
		return readObject(r);
	}
	case 'C':{
		readClassName(r);
		return readObject(r);
	}
	case 'c':
	case 'm':
	case 'M':{
		int64_t len = readLong(r);
		const unsigned char *s = readBytes(r, len);
		struct RClass *klass = resolveClassPath(r, (const char*)s, (size_t)len);
		mrb_value obj = mrb_obj_value(klass);
		registerObject(r, obj);
		return obj;
	}
	default:
		mrb_raisef(mrb, E_ARGUMENT_ERROR, "unsupported marshal type '%c'", (char)type);
	}
	return mrb_nil_value();
}

static mrb_value marshalLoad(mrb_state *mrb, mrb_value self){
	const char *data;
	mrb_int len;
	mrb_get_args(mrb, "s", &data, &len);

	MarshalReader r;
	r.mrb = mrb;
	r.p = (const unsigned char*)data;
	r.end = r.p + len;

	unsigned char major = readByte(r);
	unsigned char minor = readByte(r);
	if (major != 4 || minor > 8)
		mrb_raise(mrb, E_TYPE_ERROR, "incompatible marshal file format");

	mrb_sym objsSym = mrb_intern_lit(mrb, "__load_objs");
	mrb_sym symsSym = mrb_intern_lit(mrb, "__load_syms");
	r.objs = mrb_ary_new(mrb);
	r.syms = mrb_ary_new(mrb);
	mrb_iv_set(mrb, self, objsSym, r.objs);
	mrb_iv_set(mrb, self, symsSym, r.syms);

	mrb_value result = readObject(r);

	mrb_iv_set(mrb, self, objsSym, mrb_nil_value());
	mrb_iv_set(mrb, self, symsSym, mrb_nil_value());
	return result;
}

void MarshalBindingInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Marshal");
	mrb_define_module_function(mrb, module, "load", marshalLoad, MRB_ARGS_REQ(1));
}
