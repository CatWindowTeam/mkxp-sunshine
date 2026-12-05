#include <SDL3/SDL_platform_defines.h>
#include "window.h"
#include "property-binding.h"
#include "viewportelement-binding.h"
#include "binding-types.h"

#ifdef SDL_PLATFORM_ANDROID
	#include "sharedstate.h"
	#include "input.h"
	#include "eventthread.h"

	static void androidHandleSelectableClick(mrb_state *mrb, mrb_value self, Window *w){
		mrb_value itemMax = mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "@item_max"));
		mrb_value columnMax = mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "@column_max"));
		mrb_value active = mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "@active"));

		if (!mrb_integer_p(itemMax) || !mrb_integer_p(columnMax) || !mrb_test(active))
			return;

		if (!EventThread::leftClickEdge())
			return;

		int itemMaxI = mrb_integer(itemMax);
		int columnMaxI = mrb_integer(columnMax);
		if (itemMaxI <= 0 || columnMaxI <= 0)
			return;

		int wx = w->getX(), wy = w->getY();
		int ww = w->getWidth(), wh = w->getHeight();
		int oy = w->getOY();
		int mx = shState->input().mouseX();
		int my = shState->input().mouseY();

		if (mx < wx || mx >= wx + ww || my < wy || my >= wy + wh)
			return;

		int cursorWidth = ww / columnMaxI - 32;
		if (cursorWidth <= 0)
			return;

		int lx = mx - wx - 16;
		int ly = my - wy - 16 + oy;
		if (lx < 0 || ly < 0)
			return;

		int col = lx / (cursorWidth + 32);
		int row = ly / 32;
		int clickIndex = row * columnMaxI + col;

		if (col < 0 || col >= columnMaxI || clickIndex < 0 || clickIndex >= itemMaxI)
			return;

		mrb_value curIndex = mrb_iv_get(mrb, self, mrb_intern_lit(mrb, "@index"));
		if (!mrb_integer_p(curIndex) || mrb_integer(curIndex) != clickIndex){
			mrb_value arg = mrb_fixnum_value(clickIndex);
			mrb_funcall_argv(mrb, self, mrb_intern_lit(mrb, "index="), 1, &arg);
		}
	}
#endif

DEF_TYPE(Window);

static mrb_value windowInitialize(mrb_state *mrb, mrb_value self){
	Window *w = viewportElementInitialize<Window>(mrb, self);
	setPrivateData(self, w, WindowType);
	w->initDynAttribs();
	wrapProperty(mrb, self, &w->getCursorRect(), "cursor_rect", RectType);
	return self;
}

static mrb_value windowUpdate(mrb_state *mrb, mrb_value self){
	Window *w = getPrivateData<Window>(mrb, self, WindowType);
	w->update();
	#ifdef SDL_PLATFORM_ANDROID
		androidHandleSelectableClick(mrb, self, w);
	#endif
	return mrb_nil_value();
}

DEF_PROP_OBJ_REF(Window, Bitmap, Windowskin, "windowskin")
DEF_PROP_OBJ_REF(Window, Bitmap, Contents, "contents")
DEF_PROP_OBJ_VAL(Window, Rect, CursorRect, "cursor_rect")

DEF_PROP_B(Window, Stretch)
DEF_PROP_B(Window, Active)
DEF_PROP_B(Window, Pause)
DEF_PROP_I(Window, X)
DEF_PROP_I(Window, Y)
DEF_PROP_I(Window, Width)
DEF_PROP_I(Window, Height)
DEF_PROP_I(Window, OX)
DEF_PROP_I(Window, OY)
DEF_PROP_I(Window, Opacity)
DEF_PROP_I(Window, BackOpacity)
DEF_PROP_I(Window, ContentsOpacity)

void windowBindingInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Window");

	disposableBindingInit<Window>(mrb, klass);
	viewportElementBindingInit<Window, &WindowType>(mrb, klass);

	mrb_define_method(mrb, klass, "initialize", windowInitialize, MRB_ARGS_OPT(1));
	mrb_define_method(mrb, klass, "update", windowUpdate, MRB_ARGS_NONE());
	INIT_PROP_BIND( Window, Windowskin,      "windowskin"       );
	INIT_PROP_BIND( Window, Contents,        "contents"         );
	INIT_PROP_BIND( Window, Stretch,         "stretch"          );
	INIT_PROP_BIND( Window, CursorRect,      "cursor_rect"      );
	INIT_PROP_BIND( Window, Active,          "active"           );
	INIT_PROP_BIND( Window, Pause,           "pause"            );
	INIT_PROP_BIND( Window, X,               "x"                );
	INIT_PROP_BIND( Window, Y,               "y"                );
	INIT_PROP_BIND( Window, Width,           "width"            );
	INIT_PROP_BIND( Window, Height,          "height"           );
	INIT_PROP_BIND( Window, OX,              "origin_x"         );
	INIT_PROP_BIND( Window, OY,              "origin_y"         );
	INIT_PROP_BIND( Window, Opacity,         "opacity"          );
	INIT_PROP_BIND( Window, BackOpacity,     "back_opacity"     );
	INIT_PROP_BIND( Window, ContentsOpacity, "contents_opacity" );
}
