/*
** util.h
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
#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_iostream.h>
#include <string>
#include <algorithm>
#include <utility>
#include <functional>
#include <physfs.h>

namespace Utils{
	struct PairHash{
		template<typename T1, typename T2>
		std::size_t operator()(const std::pair<T1, T2>& value) const{
			const std::size_t h1 = std::hash<T1>{}(value.first);
			const std::size_t h2 = std::hash<T2>{}(value.second);
			return h1 ^ (h2 + static_cast<std::size_t>(0x9e3779b9) + (h1 << 6) + (h1 >> 2));
		}
	};

	struct AtomicFlag{
			AtomicFlag(){ clear(); }
			AtomicFlag(bool value){ SDL_SetAtomicInt(&atom, value ? 1 : 0); }
			void set(){ SDL_SetAtomicInt(&atom, 1); }
			void clear(){ SDL_SetAtomicInt(&atom, 0); }
			operator bool() const { return SDL_GetAtomicInt(&atom); }
		private:
			mutable SDL_AtomicInt atom;
	};

	static inline int wrapRange(int value, int min, int max){
		if (value >= min && value <= max)
			return value;
		while (value < min)
			value += (max - min);
	
		return value % (max - min);
	}

	static inline int findNextPow2(int start){
		int i = 1;
		while (i < start)
			i <<= 1;
	
		return i;
	}

	/* Reads the contents of the file at 'path' and
	 * appends them to 'out'. Returns false on failure */
	inline bool readFile(const char *path, std::string &out){
		PHYSFS_File *file = PHYSFS_openRead(path);
		if(!file){
			return false;
		}
		
		long long size = PHYSFS_fileLength(file);
		out.resize(size);
		PHYSFS_sint64 readSize = PHYSFS_readBytes(file, out.data(), out.size());
		PHYSFS_close(file);
		if(readSize != static_cast<PHYSFS_sint64>(out.size())){
			return false;
		}
		return true;
	}

	/* Check if [C]ontainer contains [V]alue */
	template<typename C, typename V>
	inline bool contains(const C &c, const V &v) {
		return std::find(c.begin(), c.end(), v) != c.end();
	}
}

#define ARRAY_SIZE(obj) (sizeof(obj) / sizeof((obj)[0]))
#define elementsN(obj) const size_t obj##N = ARRAY_SIZE(obj)

#define DECL_ATTR_DETAILED(name, type, keyword1, keyword2) \
	keyword1 type get##name() keyword2; \
	keyword1 void set##name(type value);

#define DECL_ATTR(name, type) DECL_ATTR_DETAILED(name, type, , const)
#define DECL_ATTR_VIRT(name, type) DECL_ATTR_DETAILED(name, type, virtual, const)
#define DECL_ATTR_STATIC(name, type) DECL_ATTR_DETAILED(name, type, static, )
#define DECL_ATTR_INLINE(name, type, loc) \
	type get##name() const { return loc; } \
	void set##name(type value) { loc = value; }

#define DEF_ATTR_RD_SIMPLE_DETAILED(klass, name, type, location, keyword1) \
	type klass :: get##name() keyword1 \
	{ \
		guardDisposed(); \
		return location; \
	}

#define DEF_ATTR_SIMPLE_DETAILED(klass, name, type, location, keyword1) \
	DEF_ATTR_RD_SIMPLE_DETAILED(klass, name, type, location, keyword1) \
	void klass :: set##name(type value) \
{ \
	guardDisposed(); \
	location = value; \
}

#define DEF_ATTR_RD_SIMPLE(klass, name, type, location) \
	DEF_ATTR_RD_SIMPLE_DETAILED(klass, name, type, location, const)
#define DEF_ATTR_SIMPLE(klass, name, type, location) \
	DEF_ATTR_SIMPLE_DETAILED(klass, name, type, location, const)

#define DEF_ATTR_SIMPLE_STATIC(klass, name, type, location) \
	DEF_ATTR_SIMPLE_DETAILED(klass, name, type, location, )
