/*
** bitmap.cpp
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

#include <SDL3/SDL.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <algorithm>
#include "bitmap.h"
#include "quad.h"
#include "quadarray.h"
#include "transform.h"
#include "exception.h"
#include "config.h"
#include "sharedstate.h"
#include "texpool.h"
#include "filesystem.h"
#include "font.h"

#define GUARD_MEGA \
	{ \
		if(p->megaSurface)[[unlikely]] \
			throw Exception("Operation not supported for mega surfaces"); \
	}

#define OUTLINE_SIZE 1

/* Normalize (= ensure width and
 * height are positive) */
static IntRect normalizedRect(const IntRect &rect){
	IntRect norm = rect;
	if (norm.w < 0){
		norm.w = -norm.w;
		norm.x -= norm.w;
	}

	if (norm.h < 0){
		norm.h = -norm.h;
		norm.y -= norm.h;
	}

	return norm;
}

struct BitmapPrivate{
	Bitmap *self;
	IRender &render;
	RenderTarget target;
	Font *font;

	/* "Mega surfaces" are a hack to allow Tilesets to be used
	 * whose Bitmaps don't fit into a regular texture. They're
	 * kept in RAM and will throw an error if they're used in
	 * any context other than as Tilesets */
	SDL_Surface *megaSurface;

	/* A cached version of the bitmap in client memory, for
	 * getPixel calls. Is invalidated any time the bitmap
	 * is modified */
	SDL_Surface *surface;
	SDL_PixelFormatDetails* format;

	/* The 'tainted' area describes which parts of the
	 * bitmap are not cleared, ie. don't have 0 opacity.
	 * If we're blitting / drawing text to a cleared part
	 * with full opacity, we can disregard any old contents
	 * in the texture and blit to it directly, saving
	 * ourselves the expensive blending calculation */
	std::vector<IntRect> tainted;

	BitmapPrivate(Bitmap *self) : self(self), render(shState->render()), megaSurface(0), surface(0){
		format = (SDL_PixelFormatDetails*)SDL_GetPixelFormatDetails(SDL_PixelFormat::SDL_PIXELFORMAT_ABGR8888);
		font = &shState->defaultFont();
	}

	void allocSurface(){
		surface = SDL_CreateSurface(target.width, target.height, format->format);
	}

	void addTaintedArea(const IntRect &rect){
		IntRect norm = normalizedRect(rect);
		
		if (norm.w == 0 || norm.h == 0) return;
		
		std::vector<IntRect> newTainted;
		for (const IntRect& tRect : tainted) {
			// skip rect if new rect absorbed it
			if (norm.x <= tRect.x
			 && norm.y <= tRect.y
			 && norm.x + norm.w >= tRect.x + tRect.w
			 && norm.y + norm.h >= tRect.y + tRect.h)
				continue;
			
			// dont add new rect if other rect absorbed it
			if (tRect.x <= norm.x
			 && tRect.y <= norm.y
			 && tRect.x + tRect.w >= norm.x + norm.w
			 && tRect.y + tRect.h >= norm.y + norm.h)
				return;
			
			// trying to combine rects
			if (norm.x == tRect.x && norm.w == tRect.w) {
				if (norm.y + norm.h == tRect.y) {
					norm.h += tRect.h;
					continue;
				}
				if (tRect.y + tRect.h == norm.y) {
					norm.y = tRect.y;
					norm.h += tRect.h;
					continue;
				}
			}
			
			if (norm.y == tRect.y && norm.h == tRect.h) {
				if (norm.x + norm.w == tRect.x){
					norm.w += tRect.w;
					continue;
				}
				if (tRect.x + tRect.w == norm.x){
					norm.x = tRect.x;
					norm.w += tRect.w;
					continue;
				}
			}
		
			newTainted.push_back(tRect);
		}
	
		newTainted.push_back(norm);
		tainted = std::move(newTainted);
	}

	void substractTaintedArea(const IntRect &rect){
		if (!touchesTaintedArea(rect))
			return;

		std::vector<IntRect> newTainted;
		for (const IntRect& tRect : tainted){
			IntRect intersection;
			if (SDL_GetRectIntersection(&tRect, &rect, &intersection)){
				// left
				if (tRect.x < rect.x)
					newTainted.push_back(IntRect{tRect.x, tRect.y, rect.x - tRect.x, tRect.h});
				
				// right
				if (tRect.x + tRect.w > rect.x + rect.w){
					int x = rect.x + rect.w;
					newTainted.push_back(IntRect{x, tRect.y, tRect.x + tRect.w - x, tRect.h});
				}

				int startX = SDL_max(tRect.x, rect.x);
				int endX = SDL_min(tRect.x + tRect.w, rect.x + rect.w);
				int width = endX - startX;
				
				// top
				if (width > 0 && tRect.y < rect.y)
					newTainted.push_back(IntRect{startX, tRect.y, width, rect.y - tRect.y});
				
				// bottom
				if (width > 0 && tRect.y + tRect.h > rect.y + rect.h){
					int y = rect.y + rect.h;
					newTainted.push_back(IntRect{startX, y, width, tRect.y + tRect.h - y});
				}
			}
			else
				newTainted.push_back(tRect);
		}
		tainted = std::move(newTainted);
	}

	bool touchesTaintedArea(const IntRect &rect){
		for(const IntRect& t_rect : tainted)
			if(SDL_HasRectIntersection(&rect, &t_rect)) 
				return true;
		return false;
	}

	void bindTexture(){
		render.bindTexture(target.tex);
		render.setTexSize(Vec2i(target.width, target.height));
	}

	void bindTarget(){
		render.bindRenderTarget(target);
	}

	void pushSetViewport(){
		render.pushViewport(IntRect(0, 0, target.width, target.height));
		render.applyViewportProj();
	}

	void popViewport(){
		render.popViewport();
	}

	void blitQuad(Quad &quad){
		render.pushBlend(false);
		quad.draw();
		render.popBlend();
	}

	void fillRect(const IntRect &rect, const Vec4 &color) {
		bindTarget();

		render.pushScissorTest(true);
		render.pushScissorBox(normalizedRect(rect));
		render.pushClearColor(color);
		render.clear();
		render.popClearColor();
		render.popScissorBox();
		render.popScissorTest();
	}

	static void ensureFormat(SDL_Surface *&surf, SDL_PixelFormat format){
		if (surf->format == format)
			return;

		SDL_Surface *surfConv = SDL_ConvertSurface(surf, format);
		SDL_DestroySurface(surf);
		surf = surfConv;
	}

	void onModified(bool freeSurface = true){
		if (surface && freeSurface){
			SDL_DestroySurface(surface);
			surface = 0;
		}

		self->modified();
	}
};

struct BitmapOpenHandler : FileSystem::OpenHandler{
	SDL_Surface *surf;
	BitmapOpenHandler() : surf(0){}

	bool tryRead(SDL_IOStream* &ops, const char *ext){
		surf = IMG_LoadTyped_IO(ops, 1, ext);
		return surf != 0;
	}
};

Bitmap::Bitmap(const char *filename){
	BitmapOpenHandler handler;
	shState->fileSystem().openRead(handler, filename);
	SDL_Surface *imgSurf = handler.surf;
	if(!imgSurf) [[unlikely]]
		throw Exception("Error loading image '%s': %s", filename, SDL_GetError());

	p->ensureFormat(imgSurf, SDL_PIXELFORMAT_ABGR8888);
	if (imgSurf->w > shState->render().maxTextureSize() || imgSurf->h > shState->render().maxTextureSize()){
		/* Mega surface */
		p = new BitmapPrivate(this);
		p->megaSurface = imgSurf;
		SDL_SetSurfaceBlendMode(p->megaSurface, SDL_BLENDMODE_NONE);
	}else{
		/* Regular surface */
		RenderTarget tex;

		try{
			tex = shState->texPool().request(imgSurf->w, imgSurf->h);
		}catch(const Exception &e){
			SDL_DestroySurface(imgSurf);
			throw e;
		}

		p = new BitmapPrivate(this);
		p->target = tex;
		p->render.uploadTexture(p->target.tex, p->target.width, p->target.height, imgSurf->pixels);
		SDL_DestroySurface(imgSurf);
	}
	p->addTaintedArea(rect());
}

Bitmap::Bitmap(SDL_IOStream *src){
	SDL_Surface *imgSurf = IMG_Load_IO(src, false);
	p->ensureFormat(imgSurf, SDL_PIXELFORMAT_ABGR8888);
	if (imgSurf->w > shState->render().maxTextureSize() || imgSurf->h > shState->render().maxTextureSize()){
		/* Mega surface */
		p = new BitmapPrivate(this);
		p->megaSurface = imgSurf;
		SDL_SetSurfaceBlendMode(p->megaSurface, SDL_BLENDMODE_NONE);
	}else{
		/* Regular surface */
		RenderTarget tex;
		try{
			tex = shState->texPool().request(imgSurf->w, imgSurf->h);
		}catch(const Exception &e){
			SDL_DestroySurface(imgSurf);
			throw e;
		}

		p = new BitmapPrivate(this);
		p->target = tex;
		p->render.uploadTexture(p->target.tex, p->target.width, p->target.height, imgSurf->pixels);
		SDL_DestroySurface(imgSurf);
	}
	p->addTaintedArea(rect());
}

Bitmap::Bitmap(const int width, const int height){
	if(width <= 0 || height <= 0)[[unlikely]]
		throw Exception("failed to create bitmap"); 

	RenderTarget tex = shState->texPool().request(width, height);
	p = new BitmapPrivate(this);
	p->target = tex;
	clear();
}

Bitmap::Bitmap(const Bitmap &other){
	other.ensureNonMega();
	p = new BitmapPrivate(this);
	p->target = shState->texPool().request(other.width(), other.height());
	blt(0, 0, other, rect());
}

Bitmap::~Bitmap(){
	dispose();
}

int Bitmap::width() const{
	guardDisposed();
	if (p->megaSurface)
		return p->megaSurface->w;

	return p->target.width;
}

int Bitmap::height() const{
	guardDisposed();
	if (p->megaSurface)
		return p->megaSurface->h;

	return p->target.height;
}

IntRect Bitmap::rect() const{
	guardDisposed();
	return IntRect(0, 0, width(), height());
}

void Bitmap::blt(const int x, const int y, const Bitmap &source, IntRect rect, int opacity){
	if(source.isDisposed())
		return;

	// FIXME: RGSS allows the source rect to both lie outside
	// the bitmap rect and be inverted in both directions;
	// clamping only covers a subset of these cases (and
	// doesn't fix anything for a direct stretch_blt call).

	/* Clamp rect to source bitmap size */
	if(rect.x + rect.w > source.width())
		rect.w = source.width() - rect.x;

	if(rect.y + rect.h > source.height())
		rect.h = source.height() - rect.y;

	stretchBlt(IntRect(x, y, rect.w, rect.h), source, rect, opacity);
}

void Bitmap::stretchBlt(const IntRect &destRect, const Bitmap &source, const IntRect &sourceRect, int opacity) {
	guardDisposed();
	GUARD_MEGA;
	if (source.isDisposed())
		return;

	opacity = std::clamp(opacity, 0, 255);
	if (opacity == 0)
		return;

	SDL_Surface *srcSurf = source.megaSurface();
	if (srcSurf && conf.subImageFix){
		// Blit from software surface, for broken GL drivers
		Vec2i gpTexSize;
		shState->ensureTexSize(sourceRect.w, sourceRect.h, gpTexSize);
		TexHandle globalTex = shState->bindTex();

		p->render.uploadTextureRect(globalTex, 0, 0, sourceRect.w, sourceRect.h, srcSurf, sourceRect.x, sourceRect.y);

		p->render.useEffect(SHADER_simple);
		p->render.setTranslation(Vec2i());
		p->render.setTexSize(gpTexSize);

		p->pushSetViewport();
		p->bindTarget();

		Quad &quad = shState->gpQuad();
		quad.setTexRect(FloatRect(0, 0, sourceRect.w, sourceRect.h));
		quad.setPosRect(destRect);

		p->blitQuad(quad);
		p->popViewport();
		p->addTaintedArea(destRect);
		p->onModified();
		return;
	}else if (srcSurf){
		// Blit from software surface
		// Don't do transparent blits for now
		if (opacity < 255)
			source.ensureNonMega();

		SDL_Rect srcRect = sourceRect;
		SDL_Rect dstRect = destRect;
		SDL_Rect btmRect = { 0, 0, width(), height() };
		SDL_Rect bltRect;
		if (SDL_GetRectIntersection(&btmRect, &dstRect, &bltRect) != true)
			return;

		int bpp;
		Uint32 rMask, gMask, bMask, aMask;
		SDL_GetMasksForPixelFormat(SDL_PIXELFORMAT_ABGR8888, &bpp, &rMask, &gMask, &bMask, &aMask);
		SDL_Surface *blitTemp = SDL_CreateSurface(destRect.w, destRect.h, SDL_GetPixelFormatForMasks(bpp, rMask, gMask, bMask, aMask));

		SDL_BlitSurfaceScaled(srcSurf, &srcRect, blitTemp, NULL, SDL_ScaleMode::SDL_SCALEMODE_NEAREST);

		if (bltRect.w == dstRect.w && bltRect.h == dstRect.h){
			// Dest rectangle lies within bounding box
			p->render.uploadTextureRect(p->target.tex, destRect.x, destRect.y,
			                            destRect.w, destRect.h,
			                            blitTemp->pixels);
		}else{
			// Clipped blit
			p->render.uploadTextureRect(p->target.tex, bltRect.x, bltRect.y, bltRect.w, bltRect.h,
			                            blitTemp, bltRect.x - dstRect.x, bltRect.y - dstRect.y);
		}

		SDL_DestroySurface(blitTemp);
		p->onModified();
		return;
	}

	if (opacity == 255 && !p->touchesTaintedArea(destRect)){
		// Fast blit
		p->render.beginBlit(p->target);
		p->render.blitSource(source.p->target);
		p->render.blitRect(sourceRect, destRect);
		p->render.endBlit();
	}else{
		/* Fragment pipeline */
		float normOpacity = (float) opacity / 255.0f;

		RenderTarget &gpTex = shState->gpTexFBO(destRect.w, destRect.h);

		p->render.beginBlit(gpTex);
		p->render.blitSource(p->target);
		p->render.blitRect(destRect, Vec2i());
		p->render.endBlit();

		FloatRect bltSubRect((float) sourceRect.x / source.width(),
		                     (float) sourceRect.y / source.height(),
		                     ((float) source.width() / sourceRect.w) * ((float) destRect.w / gpTex.width),
		                     ((float) source.height() / sourceRect.h) * ((float) destRect.h / gpTex.height));

		p->render.useEffect(SHADER_blt);
		p->render.setEffectTexture(EffectTexture::Destination, gpTex.tex);
		p->render.setSubRect(bltSubRect);
		p->render.setOpacity(normOpacity);

		Quad &quad = shState->gpQuad();
		quad.setTexPosRect(sourceRect, destRect);
		quad.setColor(Vec4(1, 1, 1, normOpacity));

		source.p->bindTexture();
		p->bindTarget();
		p->pushSetViewport();
		p->blitQuad(quad);
		p->popViewport();
	}

	p->addTaintedArea(destRect);
	p->onModified();
}

void Bitmap::fillRect(const int x, const int y, const int width, const int height, const Vec4 &color) {
	fillRect(IntRect(x, y, width, height), color);
}

void Bitmap::fillRect(const IntRect &rect, const Vec4 &color){
	guardDisposed();
	GUARD_MEGA;
	p->fillRect(rect, color);
	if (color.w == 0)
		/* Clear op */
		p->substractTaintedArea(rect);
	else
		/* Fill op */
		p->addTaintedArea(rect);

	p->onModified();
}

void Bitmap::gradientFillRect(const int x, const int y, const int width, const int height, const Vec4 &color1, const Vec4 &color2, bool vertical) {
	gradientFillRect(IntRect(x, y, width, height), color1, color2, vertical);
}

void Bitmap::gradientFillRect(const IntRect &rect, const Vec4 &color1, const Vec4 &color2, bool vertical) {
	guardDisposed();
	GUARD_MEGA;

	p->render.useEffect(SHADER_simpleColor);
	p->render.setTranslation(Vec2i());

	Quad &quad = shState->gpQuad();
	if (vertical){
		quad.vert[0].color = color1;
		quad.vert[1].color = color1;
		quad.vert[2].color = color2;
		quad.vert[3].color = color2;
	}else{
		quad.vert[0].color = color1;
		quad.vert[3].color = color1;
		quad.vert[1].color = color2;
		quad.vert[2].color = color2;
	}

	quad.setPosRect(rect);
	p->bindTarget();
	p->pushSetViewport();
	p->blitQuad(quad);
	p->popViewport();
	p->addTaintedArea(rect);
	p->onModified();
}

void Bitmap::gradientFillRect(const int x, const int y, const int width, const int height, const Vec4 &color1, const Vec4 &color2, const Vec4 &color3, const Vec4 &color4) {
	gradientFillRect(IntRect(x, y, width, height), color1, color2);
}

void Bitmap::gradientFillRect(const IntRect &rect, const Vec4 &color1, const Vec4 &color2, const Vec4 &color3, const Vec4 &color4) {
	guardDisposed();
	GUARD_MEGA;

	p->render.useEffect(SHADER_simpleColor);
	p->render.setTranslation(Vec2i());

	Quad &quad = shState->gpQuad();

	quad.vert[0].color = color1;
	quad.vert[1].color = color2;
	quad.vert[2].color = color3;
	quad.vert[3].color = color4;

	quad.setPosRect(rect);

	p->bindTarget();
	p->pushSetViewport();
	p->blitQuad(quad);
	p->popViewport();
	p->addTaintedArea(rect);
	p->onModified();
}


void Bitmap::clearRect(const int x, const int y, const int width, const int height){
	clearRect(IntRect(x, y, width, height));
}

void Bitmap::clearRect(const IntRect &rect){
	guardDisposed();
	GUARD_MEGA;
	p->fillRect(rect, Vec4());
	p->onModified();
}

void Bitmap::blur(){
	guardDisposed();
	GUARD_MEGA;

	Quad &quad = shState->gpQuad();
	FloatRect rect(0, 0, width(), height());
	quad.setTexPosRect(rect, rect);

	RenderTarget auxTex = shState->texPool().request(width(), height());

	p->render.pushBlend(false);
	p->render.pushViewport(IntRect(0, 0, width(), height()));
	p->render.bindTexture(p->target.tex);
	p->render.bindRenderTarget(auxTex);
	p->render.useBlurPass(0);
	p->render.setTexSize(Vec2i(width(), height()));
	p->render.applyViewportProj();

	quad.draw();

	p->render.bindTexture(auxTex.tex);
	p->bindTarget();

	p->render.useBlurPass(1);
	p->render.setTexSize(Vec2i(width(), height()));
	p->render.applyViewportProj();

	quad.draw();

	p->render.popViewport();
	p->render.popBlend();

	shState->texPool().release(auxTex);

	p->onModified();
}

void Bitmap::radialBlur(int angle, int divisions){
	guardDisposed();
	GUARD_MEGA;

	angle     = std::clamp<int>(angle, 0, 359);
	divisions = std::clamp<int>(divisions, 2, 100);

	const int _width = width();
	const int _height = height();

	float angleStep = (float) angle / (divisions-1);
	float opacity   = 1.0f / divisions;
	float baseAngle = -((float) angle / 2);

	ColorQuadArray qArray;
	qArray.resize(5);

	std::vector<Vertex> &vert = qArray.vertices;

	int i = 0;

	/* Center */
	FloatRect texRect(0, 0, _width, _height);
	FloatRect posRect(0, 0, _width, _height);
	i += Quad::setTexPosRect(&vert[i*4], texRect, posRect);

	/* Upper */
	posRect = FloatRect(0, 0, _width, -_height);
	i += Quad::setTexPosRect(&vert[i*4], texRect, posRect);

	/* Lower */
	posRect = FloatRect(0, _height*2, _width, -_height);
	i += Quad::setTexPosRect(&vert[i*4], texRect, posRect);

	/* Left */
	posRect = FloatRect(0, 0, -_width, _height);
	i += Quad::setTexPosRect(&vert[i*4], texRect, posRect);

	/* Right */
	posRect = FloatRect(_width*2, 0, -_width, _height);

	i += Quad::setTexPosRect(&vert[i*4], texRect, posRect);
	for (int i = 0; i < 4*5; ++i)
		vert[i].color = Vec4(1, 1, 1, opacity);

	qArray.commit();

	RenderTarget newTex = shState->texPool().request(_width, _height);

	p->render.bindRenderTarget(newTex);
	p->render.pushClearColor(Vec4());
	p->render.clear();

	Transform trans;
	trans.setOrigin(Vec3(_width / 2.0f, _height / 2.0f, 0.0f));
	trans.setPosition(Vec3(_width / 2.0f, _height / 2.0f, 0.0f));

	p->render.pushBlendMode(BlendAddition);
	p->render.useEffect(SHADER_simpleMatrix);
	p->bindTexture();
	p->render.setTextureSmooth(p->target.tex, true);
	p->pushSetViewport();
	for (int i = 0; i < divisions; ++i){
		trans.setRotation(Vec3(0.0f, 0.0f, baseAngle + i*angleStep));
		p->render.setMatrix(trans.getMatrix());
		qArray.draw();
	}

	p->popViewport();
	p->render.setTextureSmooth(p->target.tex, false);
	p->render.popBlendMode();
	p->render.popClearColor();

	shState->texPool().release(p->target);
	p->target = newTex;
	p->onModified();
}

void Bitmap::clear(){
	guardDisposed();
	GUARD_MEGA;
	p->bindTarget();
	p->render.pushClearColor(Vec4());
	p->render.clear();
	p->render.popClearColor();
	p->tainted.clear();
	p->onModified();
}

static Uint32 &getPixelAt(SDL_Surface *surf, SDL_PixelFormatDetails *form, int x, int y){
	const size_t offset = x * form->bytes_per_pixel + y * surf->pitch;
	const Uint8 *bytes = (Uint8*) surf->pixels + offset;
	return *((Uint32*) bytes);
}

Color Bitmap::getPixel(const int x, const int y) const{
	guardDisposed();
	GUARD_MEGA;
	if (x < 0 || y < 0 || x >= width() || y >= height())
		return Vec4();

	if (!p->surface){
		p->allocSurface();
		p->render.readPixels(p->target, width(), height(), p->surface->pixels);
	}

	Uint32 pixel = getPixelAt(p->surface, p->format, x, y);

	return Color((pixel >> p->format->Rshift) & 0xFF,
	             (pixel >> p->format->Gshift) & 0xFF,
	             (pixel >> p->format->Bshift) & 0xFF,
	             (pixel >> p->format->Ashift) & 0xFF);
}

void Bitmap::setPixel(const int x, const int y, const Color &color){
	guardDisposed();
	GUARD_MEGA;
	if(x < 0 || y < 0 || x >= width() || y >= height()) {
		Error_Log("Invalid pixel position ", x, " ", y, " in bitmap ", width(), "x", height());
		return;
	}

	Uint8 pixel[] = {
		(Uint8)std::clamp<double>(color.red,   0, 255),
		(Uint8)std::clamp<double>(color.green, 0, 255),
		(Uint8)std::clamp<double>(color.blue,  0, 255),
		(Uint8)std::clamp<double>(color.alpha, 0, 255)
	};

	p->render.uploadTextureRect(p->target.tex, x, y, 1, 1, &pixel);
	p->addTaintedArea(IntRect(x, y, 1, 1));

	/* Setting just a single pixel is no reason to throw away the
	 * whole cached surface; we can just apply the same change */

	if (p->surface){
		Uint32 &surfPixel = getPixelAt(p->surface, p->format, x, y);
		surfPixel = SDL_MapSurfaceRGBA(p->surface, pixel[0], pixel[1], pixel[2], pixel[3]);
	}

	p->onModified(false);
}

void Bitmap::hueChange(const int hue){
	guardDisposed();
	GUARD_MEGA;
	if ((hue % 360) == 0)
		return;

	RenderTarget newTex = shState->texPool().request(width(), height());
	FloatRect texRect(rect());

	Quad &quad = shState->gpQuad();
	quad.setTexPosRect(texRect, texRect);
	quad.setColor(Vec4(1, 1, 1, 1));

	p->render.useEffect(SHADER_hue);
	/* Shader expects normalized value */
	p->render.setHueAdjust(Utils::wrapRange(hue, 0, 359) / 360.0f);

	p->render.bindRenderTarget(newTex);
	p->pushSetViewport();
	p->bindTexture();
	p->blitQuad(quad);
	p->popViewport();
	p->render.unbindTexture();
	shState->texPool().release(p->target);
	p->target = newTex;
	p->onModified();
}

void Bitmap::drawText(const int x, const int y, const int width, const int height, const char *str, Uint8 align) {
	drawText(IntRect(x, y, width, height), str, align);
}


static void applyShadow(SDL_Surface *&in, const SDL_PixelFormatDetails* fm, const SDL_Color &c){
	SDL_Surface *out = SDL_CreateSurface(in->w+1, in->h+1, SDL_GetPixelFormatForMasks(fm->bits_per_pixel, fm->Rmask, fm->Gmask, fm->Bmask, fm->Amask));

	const float fr = c.r / 255.0f;
	const float fg = c.g / 255.0f;
	const float fb = c.b / 255.0f;

	/* We allocate an output surface one pixel wider and higher than the input,
	 * (implicitly) blit a copy of the input with RGB values set to black into
	 * it with x/y offset by 1, then blend the input surface over it at origin
	 * (0,0) using the bitmap blit equation (see shader/bitmapBlit.frag) */

	for (int y = 0; y < in->h+1; ++y)
		for (int x = 0; x < in->w+1; ++x){
			/* src: input pixel, shd: shadow pixel */
			Uint32 src = 0, shd = 0;

			/* Output pixel location */
			Uint32 *outP = ((Uint32*) ((Uint8*) out->pixels + y*out->pitch)) + x;

			if (y < in->h && x < in->w)
				src = ((Uint32*) ((Uint8*) in->pixels + y*in->pitch))[x];

			if (y > 0 && x > 0)
				shd = ((Uint32*) ((Uint8*) in->pixels + (y-1)*in->pitch))[x-1];

			/* Set shadow pixel RGB values to 0 (black) */
			shd &= (Uint32)fm->Amask;

			if (x == 0 || y == 0){
				*outP = src;
				continue;
			}

			if (x == in->w || y == in->h){
				*outP = shd;
				continue;
			}

			/* Input and shadow alpha values */
			Uint8 srcA, shdA;
			srcA = (src & fm->Amask) >> fm->Ashift;
			shdA = (shd & fm->Amask) >> fm->Ashift;

			if (srcA == 255 || shdA == 0){
				*outP = src;
				continue;
			}

			if (srcA == 0 && shdA == 0){
				*outP = 0;
				continue;
			}

			float fSrcA = srcA / 255.0f;
			float fShdA = shdA / 255.0f;

			/* Because opacity == 1, co1 == fSrcA */
			float co2 = fShdA * (1.0f - fSrcA);
			/* Result alpha */
			float fa = fSrcA + co2;
			/* Temp value to simplify arithmetic below */
			float co3 = fSrcA / fa;

			/* Result colors */
			Uint8 r, g, b, a;

			r = std::clamp<float>(fr * co3, 0, 1) * 255.0f;
			g = std::clamp<float>(fg * co3, 0, 1) * 255.0f;
			b = std::clamp<float>(fb * co3, 0, 1) * 255.0f;
			a = std::clamp<float>(fa, 0, 1) * 255.0f;

			*outP = SDL_MapSurfaceRGBA(out, r, g, b, a);
		}

	/* Store new surface in the input pointer */
	SDL_DestroySurface(in);
	in = out;
}

void Bitmap::drawText(const IntRect &rect, const char *str, Uint8 align){
	guardDisposed();
	GUARD_MEGA;

	const size_t str_len = SDL_strlen(str);
	char *str_tmp = SDL_strdup(str);
	/* RMXP actually draws LF as a "missing gylph" box,
	 * but since we might have accidentally converted CRs
	 * to LFs when editing scripts on a Unix OS, treat them
	 * as white space too */
	for(size_t i = 0; i < str_len; ++i)
		if (str_tmp[i] == '\r' || str_tmp[i] == '\n')
			str_tmp[i] = ' ';

	if (*str_tmp == '\0')
		return;

	if (str_tmp[0] == ' ' && str_tmp[1] == '\0')
		return;

	TTF_Font *font = p->font->getSdlFont();
	const Color &fontColor = p->font->getColor();
	const Color &outColor = p->font->getOutColor();
	SDL_Color c = fontColor.toSDLColor();
	c.a = 255;

	float txtAlpha = fontColor.norm.w;

	SDL_Surface *txtSurf;
	txtSurf = TTF_RenderText_Blended(font, str_tmp, str_len, c);

	p->ensureFormat(txtSurf, SDL_PIXELFORMAT_ABGR8888);

	int rawTxtSurfH = txtSurf->h;
	if (p->font->getShadow())
		applyShadow(txtSurf, p->format, c);

	/* outline using TTF_Outline and blending it together with SDL_BlitSurface
	 * FIXME: outline is forced to have the same opacity as the font color */
	if (p->font->getOutline()){
		SDL_Color co = outColor.toSDLColor();
		co.a = 255;
		SDL_Surface *outline;
		/* set the next font render to render the outline */
		TTF_SetFontOutline(font, OUTLINE_SIZE);
		outline = TTF_RenderText_Blended(font, str_tmp, str_len, co);

		p->ensureFormat(outline, SDL_PIXELFORMAT_ABGR8888);
		SDL_Rect outRect = {OUTLINE_SIZE, OUTLINE_SIZE, txtSurf->w, txtSurf->h};

		SDL_SetSurfaceBlendMode(txtSurf, SDL_BLENDMODE_BLEND);
		SDL_BlitSurface(txtSurf, NULL, outline, &outRect);
		SDL_DestroySurface(txtSurf);
		txtSurf = outline;
		/* reset outline to 0 */
		TTF_SetFontOutline(font, 0);
	}

	int alignX = rect.x;

	switch(align){
		default:
		case Left :
			break;
		case Center :
			alignX += (rect.w - txtSurf->w) / 2;
			break;
		case Right :
			alignX += rect.w - txtSurf->w;
			break;
	}

	if (alignX < rect.x)
		alignX = rect.x;

	const int alignY = rect.y + (rect.h - rawTxtSurfH) / 2;
	float squeeze = (float) rect.w / txtSurf->w;

	if (squeeze > 1)
		squeeze = 1;

	FloatRect posRect(alignX, alignY, txtSurf->w * squeeze, txtSurf->h);

	Vec2i gpTexSize;
	shState->ensureTexSize(txtSurf->w, txtSurf->h, gpTexSize);

	bool fastBlit = false;
	if (fastBlit){
		if (squeeze == 1.0f && !conf.subImageFix){
			/* Even faster: upload directly to bitmap texture.
			 * We have to make sure the posRect lies within the texture
			 * boundaries or texSubImage will generate errors.
			 * If it partly lies outside bounds we have to upload
			 * the clipped visible part of it. */
			SDL_Rect btmRect;
			btmRect.x = btmRect.y = 0;
			btmRect.w = width();
			btmRect.h = height();

			SDL_Rect txtRect;
			txtRect.x = posRect.x;
			txtRect.y = posRect.y;
			txtRect.w = posRect.w;
			txtRect.h = posRect.h;

			SDL_Rect inters;

			/* If we have no intersection at all,
			 * there's nothing to upload to begin with */
			if (SDL_GetRectIntersection(&btmRect, &txtRect, &inters)){
				bool subImage = false;
				int subSrcX = 0, subSrcY = 0;
				if (inters.w != txtRect.w || inters.h != txtRect.h){
					/* Clip the text surface */
					subSrcX = inters.x - txtRect.x;
					subSrcY = inters.y - txtRect.y;
					subImage = true;

					posRect.x = inters.x;
					posRect.y = inters.y;
					posRect.w = inters.w;
					posRect.h = inters.h;
				}

				if (!subImage){
					p->render.uploadTextureRect(p->target.tex, posRect.x, posRect.y, posRect.w, posRect.h, txtSurf->pixels);
				}else{
					p->render.uploadTextureRect(p->target.tex, posRect.x, posRect.y, posRect.w, posRect.h, txtSurf, subSrcX, subSrcY);
				}
			}
		}else{
			/* Squeezing involved: need to use intermediary TexFBO */
			RenderTarget &gpTF = shState->gpTexFBO(txtSurf->w, txtSurf->h);
			p->render.uploadTextureRect(gpTF.tex, 0, 0, txtSurf->w, txtSurf->h, txtSurf->pixels);
			p->render.beginBlit(p->target);
			p->render.blitSource(gpTF);
			p->render.blitRect(IntRect(0, 0, txtSurf->w, txtSurf->h), posRect, true);
			p->render.endBlit();
		}
	}else{
		/* Aquire a partial copy of the destination
		 * buffer we're about to render to */
		RenderTarget &gpTex2 = shState->gpTexFBO(posRect.w, posRect.h);
		p->render.beginBlit(gpTex2);
		p->render.blitSource(p->target);
		p->render.blitRect(posRect, Vec2i());
		p->render.endBlit();

		//FloatRect bltRect(0, 0, (float) (gpTexSize.x * squeeze) / gpTex2.width, (float) gpTexSize.y / gpTex2.height);
		FloatRect bltRect(0, 0, (gpTexSize.x * squeeze) / gpTex2.width, (float) gpTexSize.y / gpTex2.height);

		p->render.useEffect(SHADER_blt);
		p->render.setTexSize(gpTexSize);
		p->render.setEffectTexture(EffectTexture::Destination, gpTex2.tex);
		p->render.setSubRect(bltRect);
		p->render.setOpacity(txtAlpha);

		TexHandle globalTex = shState->bindTex();
		p->render.uploadTextureRect(globalTex, 0, 0, txtSurf->w, txtSurf->h, txtSurf->pixels);
		p->render.setTextureSmooth(globalTex, true);

		Quad &quad = shState->gpQuad();
		quad.setTexRect(FloatRect(0, 0, txtSurf->w, txtSurf->h));
		quad.setPosRect(posRect);

		p->bindTarget();
		p->pushSetViewport();
		p->blitQuad(quad);
		p->popViewport();
	}

	SDL_DestroySurface(txtSurf);
	p->addTaintedArea(posRect);
	p->onModified();
}

/* http://www.lemoda.net/c/utf8-to-ucs2/index.html */
static Uint16 utf8_to_ucs2(const char *_input, const char **end_ptr){
	const unsigned char *input = reinterpret_cast<const unsigned char*>(_input);
	*end_ptr = _input;
	if (input[0] == 0)
		return -1;

	if (input[0] < 0x80){
		*end_ptr = _input + 1;
		return input[0];
	}

	if ((input[0] & 0xE0) == 0xE0){
		if (input[1] == 0 || input[2] == 0)
			return -1;
		*end_ptr = _input + 3;
		return (input[0] & 0x0F)<<12 |
		       (input[1] & 0x3F)<<6  |
		       (input[2] & 0x3F);
	}

	if ((input[0] & 0xC0) == 0xC0){
		if (input[1] == 0)
			return -1;
		*end_ptr = _input + 2;
		return (input[0] & 0x1F)<<6  |
		       (input[1] & 0x3F);
	}

	return -1;
}

IntRect Bitmap::textSize(const char *str){
	guardDisposed();
	GUARD_MEGA;
	int w = 0;
	int h = 0;
	char *str_tmp = SDL_strdup(str);
	const size_t str_len = SDL_strlen(str);
	TTF_Font *font = p->font->getSdlFont();

	/* RMXP actually draws LF as a "missing gylph" box,
	 * but since we might have accidentally converted CRs
	 * to LFs when editing scripts on a Unix OS, treat them
	 * as white space too */
	for(size_t i = 0; i < str_len; ++i)
		if(str_tmp[i] == '\r' || str_tmp[i] == '\n')
			str_tmp[i] = ' ';

	TTF_GetStringSize(font, str_tmp, str_len, &w, &h);

	/* If str is one character long, *endPtr == 0 */
	const char *endPtr;
	const Uint16 ucs2 = utf8_to_ucs2(str_tmp, &endPtr);

	/* For cursive characters, returning the advance
	 * as width yields better results */
	if (p->font->getItalic() && *endPtr == '\0')
		TTF_GetGlyphMetrics(font, ucs2, 0, 0, 0, 0, &w);

	return IntRect(0, 0, w, h);
}

DEF_ATTR_RD_SIMPLE(Bitmap, Font, Font&, *p->font)

void Bitmap::setFont(Font &value) {
	*p->font = value;
}

void Bitmap::setInitFont(Font *value) {
	p->font = value;
}

RenderTarget &Bitmap::getRenderTarget() {
	return p->target;
}

SDL_Surface *Bitmap::megaSurface() const {
	return p->megaSurface;
}

void Bitmap::ensureNonMega() const{
	if (isDisposed())
		return;

	GUARD_MEGA;
}

void Bitmap::callModified(){
	p->onModified();
}

void Bitmap::bindTex() {
	p->bindTexture();
}

void Bitmap::taintArea(const IntRect &rect) {
	p->addTaintedArea(rect);
}

void Bitmap::releaseResources(){
	if (p->megaSurface)
		SDL_DestroySurface(p->megaSurface);
	else
		shState->texPool().release(p->target);

	delete p;
}
