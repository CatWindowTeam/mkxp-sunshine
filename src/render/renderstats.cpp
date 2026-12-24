#include "renderstats.h"
#include "config.h"
#include "logger.h"
#include "render/irender.h"
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_stdinc.h>

namespace Render{
	RenderStats renderStats;
	
	static Uint64 lastSwapEnd = 0;
	static Uint64 swapStart = 0;
	static Uint64 workNs = 0;
	static Uint64 swapNs = 0;
	static Uint64 windowStart = 0;
	static Uint32 frames = 0;
	static Uint64 totalDraws = 0;
	static Uint64 totalVertices = 0;
	static Uint64 totalUploads = 0;
	static Uint64 totalUploadBytes = 0;
	
	void renderStatsBeginSwap(){
		if(!conf.renderStats)
			return;
	
		swapStart = SDL_GetTicksNS();
		if(lastSwapEnd)
			workNs += swapStart - lastSwapEnd;
	}
	
	void renderStatsEndSwap(){
		if (!conf.renderStats)
			return;
	
		const Uint64 now = SDL_GetTicksNS();
		swapNs += now - swapStart;
		lastSwapEnd = now;
	
		++frames;
		totalDraws += renderStats.drawCalls;
		totalVertices += renderStats.vertices;
		totalUploads += renderStats.uploads;
		totalUploadBytes += renderStats.uploadBytes;
		renderStats = RenderStats();
	
		if(!windowStart)
			windowStart = now;
	
		if(now - windowStart < 1000000000ull)
			return;
	
		const double f = frames;
		Log("FPS ", (int)(f * 1e9 / (now - windowStart)),
			" draw calls ", (int)(totalDraws / f),
			" verts ", (int)(totalVertices / f),
			" uploads ", totalUploads / f,
			" CPU ", totalUploadBytes / f / 1024,
			" swap ", swapNs / f / 1e6,
			" work ", workNs / f / 1e6);
	
		windowStart = now;
		frames = 0;
		workNs = swapNs = 0;
		totalDraws = totalVertices = totalUploads = totalUploadBytes = 0;
	}
}