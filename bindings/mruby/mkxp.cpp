#include "logger.h"
#include "sharedstate.h"
#include "eventthread.h"
#include "meow.h"
#include <mruby.h>
#include <string>

namespace {
  static mrb_value mrb_puts(mrb_state* mrb, mrb_value) {
    const char* str;
    mrb_get_args(mrb, "z", &str);
    Log(str);
    return mrb_nil_value();
  }

  static void putsValue(mrb_state *mrb, mrb_value v, std::string &out) {
    if (mrb_array_p(v)) {
      for (mrb_int i = 0; i < RARRAY_LEN(v); ++i)
        putsValue(mrb, mrb_ary_entry(v, i), out);
      return;
    }

    mrb_value str = mrb_obj_as_string(mrb, v);
    out.append(RSTRING_PTR(str), RSTRING_LEN(str));
    out.push_back('\n');
  }

  static mrb_value kernel_puts(mrb_state *mrb, mrb_value) {
    mrb_value *argv;
    mrb_int argc;
    mrb_get_args(mrb, "*", &argv, &argc);

    std::string out;
    if (argc == 0)
      out.push_back('\n');
    for (mrb_int i = 0; i < argc; ++i)
      putsValue(mrb, argv[i], out);

    out.pop_back();
    Log(out);
    return mrb_nil_value();
  }

  static mrb_value kernel_print(mrb_state *mrb, mrb_value) {
    mrb_value *argv;
    mrb_int argc;
    mrb_get_args(mrb, "*", &argv, &argc);

    std::string out;
    for (mrb_int i = 0; i < argc; ++i) {
      mrb_value str = mrb_obj_as_string(mrb, argv[i]);
      out.append(RSTRING_PTR(str), RSTRING_LEN(str));
    }

    shState->eThread().showMessageBox(out.c_str());
    return mrb_nil_value();
  }

  static mrb_value kernel_p(mrb_state *mrb, mrb_value) {
    mrb_value *argv;
    mrb_int argc;
    mrb_get_args(mrb, "*", &argv, &argc);

    for (mrb_int i = 0; i < argc; ++i) {
      mrb_value str = mrb_inspect(mrb, argv[i]);
      Log(std::string(RSTRING_PTR(str), RSTRING_LEN(str)));
    }

    if (argc == 0)
      return mrb_nil_value();
    if (argc == 1)
      return argv[0];
    return mrb_ary_new_from_values(mrb, argc, argv);
  }

  static mrb_value lerp(mrb_state *mrb, mrb_value self){
    mrb_float a, b, t;
    mrb_get_args(mrb, "fff", &a, &b, &t);
    return mrb_float_value(mrb, a + (b - a) * t);
  }
}

void mkxpBindingInit(mrb_state *mrb) {
  auto mkxp = mrb_define_module(mrb, "MKXP");
  mrb_define_module_function(mrb, mkxp, "puts", mrb_puts, MRB_ARGS_REQ(1));
  mrb_define_method(mrb, mrb->kernel_module, "puts", kernel_puts, MRB_ARGS_ANY());
  mrb_define_method(mrb, mrb->kernel_module, "print", kernel_print, MRB_ARGS_ANY());
  mrb_define_method(mrb, mrb->kernel_module, "p", kernel_p, MRB_ARGS_ANY());
  mrb_define_method(mrb, mrb->kernel_module, "lerp", lerp, MRB_ARGS_REQ(3));
}
