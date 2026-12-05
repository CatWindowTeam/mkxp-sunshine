#pragma once
#include <mruby.h>
#include <SDL3/SDL_stdinc.h>

enum CommonSymbol : Uint8{
	CSfont = 0,
	CSviewport,
	CSbitmap,
	CScolor,
	CSout_color,
	CStone,
	CSrect,
	CSsrc_rect,
	CStilemap,
	CStileset,
	CSautotiles,
	CSmap_data,
	CSflash_data,
	CSpriorities,
	CSwindowskin,
	CScontents,
	CScursor_rect,
	CSpath,
	CSarray,
	CSdefault_color,
	CSdefault_out_color,
	CSchildren,
	CS_mkxp_dispose_alias,
	CommonSymbolsMax
};

enum MrbException : Uint8{
	MrbExcRGSS = 0,
	MrbExcReset,
	MrbExcENOENT,
	MrbExcIO,
	MrbExcType,
	MrbExcArgument,
	MrbExcEngine,
	MrbExceptionsMax
};

struct MRBBindingData {
  struct RClass* shudownExc;
  struct RClass* exc[MrbExceptionsMax];
  mrb_sym symbols[CommonSymbolsMax];
};
