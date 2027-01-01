/*
** bitmap.h
**
** This file is part of mkxp.
**
** Copyright (C) 2013 Jonas Kulla <Nyocurio@gmail.com>
**
** mkxp is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 2 of the License, or
** (at your option) any later version.
**
** mkxp is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with mkxp.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once
#include "disposable.h"
#include "etc-internal.h"
#include "etc.h"
#include "logger.h"
#include "signals/signal.h"
class Font;
struct RenderTarget;
struct SDL_Surface;

struct BitmapPrivate;
// FIXME make this class use proper RGSS classes again
class Bitmap : public Disposable{
	public:
		Bitmap(const char *filename);
		Bitmap(SDL_IOStream *src);
		Bitmap(const int width, const int height);
		/* Clone constructor */
		Bitmap(const Bitmap &other);
		~Bitmap();
		int width()  const;
		int height() const;
		IntRect rect() const;
		void blt(const int x, const int y, const Bitmap &source, IntRect rect, int opacity = 255);
		void stretchBlt(const IntRect &destRect, const Bitmap &source, const IntRect &sourceRect, int opacity = 255);
		void fillRect(const int x, const int y, const int width, const int height, const Vec4 &color);
		void fillRect(const IntRect &rect, const Vec4 &color);
		void gradientFillRect(const int x, const int y, const int width, const int height, const Vec4 &color1, const Vec4 &color2, bool vertical = false);
		void gradientFillRect(const IntRect &rect, const Vec4 &color1, const Vec4 &color2, bool vertical = false);
		void gradientFillRect(const int x, const int y, const int width, const int height, const Vec4 &color1, const Vec4 &color2, const Vec4 &color3, const Vec4 &color4);
		void gradientFillRect(const IntRect &rect, const Vec4 &color1, const Vec4 &color2, const Vec4 &color3, const Vec4 &color4);
		void clearRect(const int x, const int y, const int width, const int height);
		void clearRect(const IntRect &rect);
		void blur();
		void radialBlur(int angle, int divisions);
		void clear();
		Color getPixel(const int x, const int y) const;
		void setPixel(const int x, const int y, const Color &color);
		void hueChange(const int hue);
	
		enum TextAlign : Uint8 {
			Left = 0,
			Center = 1,
			Right = 2
		};
	
		void drawText(const int x, const int y, const int width, const int height, const char *str, Uint8 align = Left);
		void drawText(const IntRect &rect, const char *str, Uint8 align = Left);
		IntRect textSize(const char *str);
		DECL_ATTR(Font, Font&)
		/* Sets initial reference without copying by value,
		 * use at construction */
		void setInitFont(Font *value);
		/* <internal> */
		RenderTarget &getRenderTarget();
		SDL_Surface *megaSurface() const;
		void ensureNonMega() const;
		void callModified();
		/* Binds the backing texture and sets the correct
		 * texture size uniform in shader */
		void bindTex();
		/* Adds 'rect' to tainted area */
		void taintArea(const IntRect &rect);
		Signal<void()> modified;
	private:
		void releaseResources();
		const char *klassName() const { return "bitmap"; }
		BitmapPrivate *p;
};
