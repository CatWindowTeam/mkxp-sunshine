#pragma once
#include <mruby.h>
#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "data.h"
#include "exception.h"

#define DECL_TYPE(Klass) extern const mrb_data_type Klass##Type

#define DEF_TYPE_CUSTOMNAME_AND_FREE(Klass, Name, Free) \
  const mrb_data_type Klass##Type = { Name, Free }

#define DEF_TYPE_CUSTOMNAME(Klass, Name) \
  DEF_TYPE_CUSTOMNAME_AND_FREE(Klass, Name, freeInstance<Klass>)

#define DEF_TYPE(Klass) DEF_TYPE_CUSTOMNAME(Klass, #Klass)

inline MRBBindingData* getMrbData(mrb_state *mrb){
  return static_cast<MRBBindingData*>(mrb->ud);
}

template <class C>
static void freeInstance(mrb_state *mrb, void *inst){
  delete static_cast<C*>(inst);
}

inline struct RClass *defineDataClass(mrb_state *mrb, const char *name){
  struct RClass *klass = mrb_define_class(mrb, name, mrb->object_class);
  MRB_SET_INSTANCE_TT(klass, MRB_TT_CDATA);
  return klass;
}

inline void setPrivateData(mrb_value self, void *p, const mrb_data_type &type){
  mrb_data_init(self, p, &type);
}

template <class C>
inline C *getPrivateData(mrb_state *mrb, mrb_value self, const mrb_data_type &type){
  C *c = static_cast<C *>(mrb_data_get_ptr(mrb, self, &type));
  if (!c)
    mrb_raise(mrb, E_RUNTIME_ERROR, "No instance data for variable (missing call to super?)");
  return c;
}

inline mrb_value wrapObject(mrb_state *mrb, void *p, const mrb_data_type &type, mrb_value underKlass){
  mrb_value klass = mrb_const_get(mrb, underKlass, mrb_intern_cstr(mrb, type.struct_name));
  return mrb_obj_value(mrb_data_object_alloc(mrb, mrb_class_ptr(klass), p, &type));
}

inline mrb_value wrapObject(mrb_state *mrb, void *p, const mrb_data_type &type){
  return wrapObject(mrb, p, type, mrb_obj_value(mrb->object_class));
}

inline mrb_value wrapProperty(mrb_state *mrb, mrb_value self, void *prop, const char *iv, const mrb_data_type &type){
  mrb_value propObj = wrapObject(mrb, prop, type);
  mrb_iv_set(mrb, self, mrb_intern_cstr(mrb, iv), propObj);
  return propObj;
}

inline const char *getStringArg(mrb_state *mrb, mrb_value value){
  if (!mrb_string_p(value) && mrb_respond_to(mrb, value, mrb_intern_lit(mrb, "to_str")))
    value = mrb_funcall(mrb, value, "to_str", 0);
  return mrb_string_value_cstr(mrb, &value);
}

inline void raiseMrbExc(mrb_state *mrb, const Exception &exc){
  static const MrbException map[] = {
    MrbExcRGSS,
    MrbExcENOENT,
    MrbExcIO,
    MrbExcMKXP,
    MrbExcType,
    MrbExcArgument,
    MrbExcPHYSFS,
    MrbExcSDL,
    MrbExcMKXP
  };
  mrb_raise(mrb, getMrbData(mrb)->exc[map[exc.type]], exc.msg.c_str());
}

#define GUARD_EXC(code) \
{ \
  bool guardFailed = false; \
  Exception guardExc(Exception::MKXPError, "%s", ""); \
  try { code } catch (const Exception &e) { guardExc = e; guardFailed = true; } \
  if (guardFailed) \
    raiseMrbExc(mrb, guardExc); \
}

template <class C, const mrb_data_type *Type>
static mrb_value initializeCopy(mrb_state *mrb, mrb_value self){
  mrb_value origObj;
  mrb_get_args(mrb, "o", &origObj);
  C *orig = getPrivateData<C>(mrb, origObj, *Type);
  C *copy = nullptr;
  GUARD_EXC( copy = new C(*orig); )
  setPrivateData(self, copy, *Type);
  return self;
}
