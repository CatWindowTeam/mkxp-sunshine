#pragma once
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_platform_defines.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <string>
#include "etc-internal.h"
struct OneshotPrivate;
struct RGSSThreadData;

class Oneshot{
public:
	Oneshot(RGSSThreadData &threadData);
	~Oneshot();
	//msgbox type codes
	enum : Uint8{
		MSG_INFO,
		MSG_YESNO,
		MSG_WARN,
		MSG_ERR,
	};
	//Wallpaper style
	enum : Uint8{
		STYLE_NONE,
		STYLE_TILE,
		STYLE_CENTER,
		STYLE_STRETCH,
		STYLE_FIT,
		STYLE_FILL,
		STYLE_SPAN,
	};
	//Wallpaper gradient
	enum : Uint8{
		GRADIENT_NONE,
		GRADIENT_HORIZONTAL,
		GRADIENT_VERTICAL,
	};

	//Accessors
	const std::string &os() const;
	const std::string &lang() const;
	const std::string &userName() const;
	const std::string &savePath() const;
	const std::string &docsPath() const;
	const std::string &gamePath() const;
	const std::string &journal() const;
	const std::vector<Uint8> &obscuredMap() const;
	bool obscuredCleared() const;
	bool allowExit() const;
	bool exiting() const;
	//Mutators
	void setYesNo(const char *yes, const char *no);
	void setExiting(bool exiting);
	void setAllowExit(bool allowExit);
	void setObscuredUpdating(bool enabled);
	void updateObscuredSize(int winW, int winH);
	void updateObscured(int winX, int winY);
	void resetObscured();
	//Functions
	bool msgbox(int type, const char *body, const char *title);
	std::string textinput(const char* prompt, int char_limit, const char* fontName);
	//Dirty flag for obscured texture
	bool obscuredDirty;
	#ifdef SDL_PLATFORM_UNIX
		std::string desktopEnv;
	#endif
private:
	OneshotPrivate *p;
	RGSSThreadData &threadData;
};
