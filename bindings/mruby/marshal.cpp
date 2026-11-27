#include <mruby.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <unordered_map>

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
		enum mrb_vtype instanceType = MRB_INSTANCE_TT(klass);
		if (instanceType == 0)
			instanceType = MRB_TT_OBJECT;
		mrb_value obj = mrb_obj_value(mrb_obj_alloc(mrb, instanceType, klass));
		registerObject(r, obj);
		mrb_value data = readObject(r);
		mrb_funcall_id(mrb, obj, mrb_intern_lit(mrb, "marshal_load"), 1, data);
		return obj;
	}
	case 'S':{
		struct RClass *klass = readClassName(r);
		int64_t n = readLong(r);
		mrb_value values = mrb_ary_new_capa(mrb, (mrb_int)n);
		mrb_int index = RARRAY_LEN(r.objs);
		registerObject(r, mrb_nil_value());
		for (int64_t i = 0; i < n; ++i){
			readSymbol(r);
			mrb_ary_push(mrb, values, readObject(r));
		}
		mrb_value obj = mrb_funcall_argv(mrb, mrb_obj_value(klass), mrb_intern_lit(mrb, "new"), RARRAY_LEN(values), RARRAY_PTR(values));
		mrb_ary_set(mrb, r.objs, index, obj);
		return obj;
	}
	case '/':{
		int64_t len = readLong(r);
		const unsigned char *s = readBytes(r, len);
		mrb_value args[2];
		args[0] = mrb_str_new(mrb, (const char*)s, (mrb_int)len);
		args[1] = mrb_int_value(mrb, readByte(r));
		mrb_value obj = mrb_funcall_argv(mrb, mrb_obj_value(mrb_class_get(mrb, "Regexp")), mrb_intern_lit(mrb, "new"), 2, args);
		registerObject(r, obj);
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

static mrb_value loadFromBuffer(mrb_state *mrb, mrb_value self, const char *data, mrb_int len, mrb_int *consumed){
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
	mrb_value outerObjs = mrb_iv_get(mrb, self, objsSym);
	mrb_value outerSyms = mrb_iv_get(mrb, self, symsSym);
	r.objs = mrb_ary_new(mrb);
	r.syms = mrb_ary_new(mrb);
	mrb_iv_set(mrb, self, objsSym, r.objs);
	mrb_iv_set(mrb, self, symsSym, r.syms);

	mrb_value result = readObject(r);

	mrb_iv_set(mrb, self, objsSym, outerObjs);
	mrb_iv_set(mrb, self, symsSym, outerSyms);
	if (consumed)
		*consumed = (mrb_int)(r.p - (const unsigned char*)data);
	return result;
}

static mrb_value marshalLoad(mrb_state *mrb, mrb_value self){
	mrb_value source;
	mrb_get_args(mrb, "o", &source);
	if (mrb_string_p(source))
		return loadFromBuffer(mrb, self, RSTRING_PTR(source), RSTRING_LEN(source), nullptr);

	mrb_value start = mrb_funcall_id(mrb, source, mrb_intern_lit(mrb, "pos"), 0);
	mrb_value data = mrb_funcall_id(mrb, source, mrb_intern_lit(mrb, "read"), 0);
	if (!mrb_string_p(data))
		mrb_raise(mrb, E_TYPE_ERROR, "marshal source must be a String or an IO");

	mrb_int consumed = 0;
	mrb_value result = loadFromBuffer(mrb, self, RSTRING_PTR(data), RSTRING_LEN(data), &consumed);
	mrb_funcall_id(mrb, source, mrb_intern_lit(mrb, "seek"), 1, mrb_int_value(mrb, mrb_integer(start) + consumed));
	return result;
}

struct MarshalWriter{
	mrb_state *mrb;
	mrb_value out;
	mrb_value keepAlive;
	std::unordered_map<void*, mrb_int> objects;
	std::unordered_map<mrb_sym, mrb_int> symbols;
	mrb_int objectCount;
	int depth;
};

static void writeObject(MarshalWriter &w, mrb_value v);

static void writeRaw(MarshalWriter &w, const char *data, size_t len){
	mrb_str_cat(w.mrb, w.out, data, len);
}

static void writeByte(MarshalWriter &w, unsigned char c){
	writeRaw(w, (const char*)&c, 1);
}

static void writeLong(MarshalWriter &w, int64_t x){
	if (x == 0){
		writeByte(w, 0);
		return;
	}

	if (0 < x && x < 123){
		writeByte(w, (unsigned char)(x + 5));
		return;
	}

	if (-124 < x && x < 0){
		writeByte(w, (unsigned char)((x - 5) & 0xff));
		return;
	}

	unsigned char buf[9];
	int i = 1;
	for (; i < 9; ++i){
		buf[i] = (unsigned char)(x & 0xff);
		x >>= 8;
		if (x == 0){
			buf[0] = (unsigned char)i;
			break;
		}
		if (x == -1){
			buf[0] = (unsigned char)-i;
			break;
		}
	}
	writeRaw(w, (const char*)buf, (size_t)i + 1);
}

static void writeBytes(MarshalWriter &w, const char *data, size_t len){
	writeLong(w, (int64_t)len);
	writeRaw(w, data, len);
}

static void writeSymbol(MarshalWriter &w, mrb_sym sym){
	auto it = w.symbols.find(sym);
	if (it != w.symbols.end()){
		writeByte(w, ';');
		writeLong(w, it->second);
		return;
	}

	mrb_int index = (mrb_int)w.symbols.size();
	w.symbols.emplace(sym, index);
	mrb_int len;
	const char *name = mrb_sym_name_len(w.mrb, sym, &len);
	writeByte(w, ':');
	writeBytes(w, name, (size_t)len);
}

static void writeClassName(MarshalWriter &w, struct RClass *klass){
	mrb_state *mrb = w.mrb;
	const char *name = mrb_class_name(mrb, klass);
	if (!name || name[0] == '#')
		mrb_raise(mrb, E_TYPE_ERROR, "can't dump anonymous class");
	writeSymbol(w, mrb_intern_cstr(w.mrb, name));
}

static void rememberObject(MarshalWriter &w, mrb_value v){
	w.objects.emplace(mrb_ptr(v), w.objectCount++);
	mrb_ary_push(w.mrb, w.keepAlive, v);
}

static void writeInteger(MarshalWriter &w, mrb_int value){
	int64_t x = (int64_t)value;
	if (x >= -(INT64_C(1) << 30) && x < (INT64_C(1) << 30)){
		writeByte(w, 'i');
		writeLong(w, x);
		return;
	}

	uint64_t magnitude = x < 0 ? (uint64_t)-(x + 1) + 1 : (uint64_t)x;
	unsigned char buf[8];
	int len = 0;
	while (magnitude){
		buf[len++] = (unsigned char)(magnitude & 0xff);
		magnitude >>= 8;
	}
	if (len % 2)
		buf[len++] = 0;

	writeByte(w, 'l');
	writeByte(w, x < 0 ? '-' : '+');
	writeLong(w, len / 2);
	writeRaw(w, (const char*)buf, (size_t)len);
	++w.objectCount;
}

static void writeFloat(MarshalWriter &w, double d){
	char buf[64];
	if (isinf(d))
		snprintf(buf, sizeof(buf), "%s", d > 0 ? "inf" : "-inf");
	else if (isnan(d))
		snprintf(buf, sizeof(buf), "nan");
	else
		snprintf(buf, sizeof(buf), "%.17g", d);

	writeByte(w, 'f');
	writeBytes(w, buf, strlen(buf));
	++w.objectCount;
}

struct IvarList{
	mrb_value pairs;
};

static int collectIvar(mrb_state *mrb, mrb_sym sym, mrb_value value, void *data){
	IvarList *list = static_cast<IvarList*>(data);
	mrb_int len;
	const char *name = mrb_sym_name_len(mrb, sym, &len);
	if (len > 0 && name[0] == '@'){
		mrb_ary_push(mrb, list->pairs, mrb_symbol_value(sym));
		mrb_ary_push(mrb, list->pairs, value);
	}
	return 0;
}

static void writePlainObject(MarshalWriter &w, mrb_value v){
	IvarList list = { mrb_ary_new(w.mrb) };
	mrb_iv_foreach(w.mrb, v, collectIvar, &list);

	writeByte(w, 'o');
	writeClassName(w, mrb_obj_class(w.mrb, v));
	writeLong(w, RARRAY_LEN(list.pairs) / 2);
	for (mrb_int i = 0; i + 1 < RARRAY_LEN(list.pairs); i += 2){
		writeSymbol(w, mrb_symbol(mrb_ary_entry(list.pairs, i)));
		writeObject(w, mrb_ary_entry(list.pairs, i + 1));
	}
}

static void writeHash(MarshalWriter &w, mrb_value v){
	mrb_state *mrb = w.mrb;
	mrb_value def = mrb_funcall_id(mrb, v, mrb_intern_lit(mrb, "default"), 0);
	if (mrb_test(mrb_funcall_id(mrb, v, mrb_intern_lit(mrb, "default_proc"), 0)))
		mrb_raise(mrb, E_TYPE_ERROR, "can't dump hash with default proc");

	mrb_value keys = mrb_hash_keys(mrb, v);
	writeByte(w, mrb_nil_p(def) ? '{' : '}');
	writeLong(w, RARRAY_LEN(keys));
	for (mrb_int i = 0; i < RARRAY_LEN(keys); ++i){
		mrb_value key = mrb_ary_entry(keys, i);
		writeObject(w, key);
		writeObject(w, mrb_hash_get(mrb, v, key));
	}
	if (!mrb_nil_p(def))
		writeObject(w, def);
}

static void writeObject(MarshalWriter &w, mrb_value v){
	mrb_state *mrb = w.mrb;

	if (mrb_nil_p(v)){
		writeByte(w, '0');
		return;
	}
	if (mrb_true_p(v)){
		writeByte(w, 'T');
		return;
	}
	if (mrb_false_p(v)){
		writeByte(w, 'F');
		return;
	}
	if (mrb_symbol_p(v)){
		writeSymbol(w, mrb_symbol(v));
		return;
	}
	if (mrb_integer_p(v)){
		writeInteger(w, mrb_integer(v));
		return;
	}
	if (mrb_float_p(v)){
		writeFloat(w, (double)mrb_float(v));
		return;
	}

	auto link = w.objects.find(mrb_ptr(v));
	if (link != w.objects.end()){
		writeByte(w, '@');
		writeLong(w, link->second);
		return;
	}

	if (++w.depth > 1000)
		mrb_raise(mrb, E_ARGUMENT_ERROR, "exceed depth limit");

	int arena = mrb_gc_arena_save(mrb);

	if (mrb_respond_to(mrb, v, mrb_intern_lit(mrb, "marshal_dump"))){
		rememberObject(w, v);
		mrb_value data = mrb_funcall_id(mrb, v, mrb_intern_lit(mrb, "marshal_dump"), 0);
		mrb_ary_push(mrb, w.keepAlive, data);
		writeByte(w, 'U');
		writeClassName(w, mrb_obj_class(mrb, v));
		writeObject(w, data);
	}else if (mrb_respond_to(mrb, v, mrb_intern_lit(mrb, "_dump"))){
		mrb_value data = mrb_funcall_id(mrb, v, mrb_intern_lit(mrb, "_dump"), 1, mrb_int_value(mrb, -1));
		if (!mrb_string_p(data))
			mrb_raise(mrb, E_TYPE_ERROR, "_dump() must return string");
		writeByte(w, 'u');
		writeClassName(w, mrb_obj_class(mrb, v));
		writeBytes(w, RSTRING_PTR(data), (size_t)RSTRING_LEN(data));
		rememberObject(w, v);
	}else{
		switch (mrb_type(v)){
		case MRB_TT_STRING:
			rememberObject(w, v);
			writeByte(w, 'I');
			writeByte(w, '"');
			writeBytes(w, RSTRING_PTR(v), (size_t)RSTRING_LEN(v));
			writeLong(w, 1);
			writeSymbol(w, mrb_intern_lit(mrb, "E"));
			writeByte(w, 'T');
			break;
		case MRB_TT_ARRAY:
			rememberObject(w, v);
			writeByte(w, '[');
			writeLong(w, RARRAY_LEN(v));
			for (mrb_int i = 0; i < RARRAY_LEN(v); ++i)
				writeObject(w, mrb_ary_entry(v, i));
			break;
		case MRB_TT_HASH:
			rememberObject(w, v);
			writeHash(w, v);
			break;
		case MRB_TT_STRUCT:{
			rememberObject(w, v);
			mrb_value members = mrb_funcall_id(mrb, v, mrb_intern_lit(mrb, "members"), 0);
			writeByte(w, 'S');
			writeClassName(w, mrb_obj_class(mrb, v));
			writeLong(w, RARRAY_LEN(members));
			for (mrb_int i = 0; i < RARRAY_LEN(members); ++i){
				mrb_value member = mrb_ary_entry(members, i);
				writeSymbol(w, mrb_symbol(member));
				writeObject(w, mrb_funcall_id(mrb, v, mrb_symbol(member), 0));
			}
			break;
		}
		case MRB_TT_CLASS:
		case MRB_TT_MODULE:{
			rememberObject(w, v);
			const char *name = mrb_class_name(mrb, mrb_class_ptr(v));
			writeByte(w, mrb_type(v) == MRB_TT_CLASS ? 'c' : 'm');
			writeBytes(w, name, strlen(name));
			break;
		}
		case MRB_TT_OBJECT:
			rememberObject(w, v);
			writePlainObject(w, v);
			break;
		default:
			mrb_raisef(mrb, E_TYPE_ERROR, "no _dump_data is defined for class %C", mrb_obj_class(mrb, v));
		}
	}

	mrb_gc_arena_restore(mrb, arena);
	--w.depth;
}

static mrb_value marshalDump(mrb_state *mrb, mrb_value self){
	mrb_value obj;
	mrb_value port = mrb_nil_value();
	mrb_get_args(mrb, "o|o", &obj, &port);

	mrb_value result;
	{
		MarshalWriter w;
		w.mrb = mrb;
		w.out = mrb_str_new(mrb, "\x04\x08", 2);
		w.keepAlive = mrb_ary_new(mrb);
		w.objectCount = 0;
		w.depth = 0;
		writeObject(w, obj);
		result = w.out;
	}

	if (mrb_nil_p(port))
		return result;

	mrb_funcall_id(mrb, port, mrb_intern_lit(mrb, "write"), 1, result);
	return port;
}

void MarshalBindingInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Marshal");
	mrb_define_module_function(mrb, module, "load", marshalLoad, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "dump", marshalDump, MRB_ARGS_ARG(1, 1));
}
