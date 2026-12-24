/*
** etc-internal.h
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
#include "util.h"
#include <algorithm>
#include <SDL3/SDL_rect.h>
#include <variant>

#ifndef PI
	constexpr float PI = 3.14159265358979323846f;
#endif 

struct Vec2{
	float x, y;
	Vec2() : x(0), y(0){}
	Vec2(float x, float y) : x(x), y(y){}

	bool operator==(const Vec2 &other) const{
		return x == other.x && y == other.y;
	}

	bool operator!=(const Vec2 &other) const{
		return !(*this == other);
	}

	Vec2 &operator+=(const Vec2 &value){
		x += value.x;
		y += value.y;
		return *this;
	}

	Vec2 &operator-=(const Vec2 &value){
		x -= value.x;
		y -= value.y;
		return *this;
	}

	Vec2 operator+(const Vec2 &value) const{
		return Vec2(x + value.x, y + value.y);
	}

	Vec2 operator-(const Vec2 &value) const{
		return Vec2(x - value.x, y - value.y);
	}

	template<typename T>
	Vec2 operator*(T value) const{
		return Vec2(x * value, y * value);
	}

	template<typename T>
	Vec2 operator/(T value) const{
		return Vec2(x / value, y / value);
	}

	Vec2 operator-() const{
		return Vec2(-x, -y);
	}

	Vec2 operator!() const{
		return Vec2(!x, !y);
	}
};

struct Vec3{
	float x, y, z;
	Vec3() : x(0), y(0), z(0){}
	Vec3(float x, float y, float z) : x(x), y(y), z(z){}

	bool operator==(const Vec3 &other) const{
		return (x == other.x && y == other.y && z == other.z);
	}

	bool operator!=(const Vec3 &other) const{
		return (x != other.x || y != other.y || z != other.z);
	}

	bool operator==(const float &other) const{
		return (x == other && y == other && z == other);
	}

	bool operator!=(const float &other) const{
		return (x != other || y != other || z != other);
	}
};

struct Vec4{
	float x, y, z, w;
	Vec4() : x(0), y(0), z(0), w(0){}
	Vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

	bool operator==(const Vec4 &other) const{
		return (x == other.x && y == other.y && z == other.z && w == other.w);
	}
	
	bool operator!=(const Vec4 &other) const{
		return (x != other.x && y != other.y && z != other.z && w != other.w);
	}

	bool xyzNotNull() const{
		return (x != 0.0f || y != 0.0f || z != 0.0f);
	}
};

struct Vec4i{
	int x, y, z, w;
	Vec4i() : x(0), y(0), z(0), w(0){}
	Vec4i(int x, int y, int z, int w) : x(x), y(y), z(z), w(w){}

	bool operator==(const Vec4i &other) const{
		return (x == other.x && y == other.y && z == other.z && w == other.w);
	}
};

struct Vec2i{
	int x, y;
	Vec2i() : x(0), y(0){}
	Vec2i(int x, int y) : x(x), y(y){}
	explicit Vec2i(int xy) : x(xy), y(xy){}
	Vec2i(Vec2 vec) : x(vec.x), y(vec.y){}

	bool operator==(const Vec2i &other) const{
		return x == other.x && y == other.y;
	}

	bool operator!=(const Vec2i &other) const{
		return !(*this == other);
	}

	Vec2i &operator+=(const Vec2i &value){
		x += value.x;
		y += value.y;
		return *this;
	}

	Vec2i &operator-=(const Vec2i &value){
		x -= value.x;
		y -= value.y;
		return *this;
	}

	Vec2i operator+(const Vec2i &value) const{
		return Vec2i(x + value.x, y + value.y);
	}

	Vec2i operator-(const Vec2i &value) const{
		return Vec2i(x - value.x, y - value.y);
	}

	template<typename T>
	Vec2i operator*(T value) const{
		return Vec2i(x * value, y * value);
	}

	template<typename T>
	Vec2i operator/(T value) const{
		return Vec2i(x / value, y / value);
	}

	Vec2i operator%(int value) const{
		return Vec2i(x % value, y % value);
	}

	Vec2i operator&(unsigned value) const{
		return Vec2i(x & value, y & value);
	}

	Vec2i operator-() const{
		return Vec2i(-x, -y);
	}

	Vec2i operator!() const{
		return Vec2i(!x, !y);
	}

	operator Vec2() const{
		return Vec2(x, y);
	}
};


struct Vec3i{
	int x, y, z;
	Vec3i() : x(0), y(0), z(0){}
	Vec3i(int x, int y, int z) : x(x), y(y), z(z){}
	Vec3i(const Vec3 &other) : x(other.x), y(other.y), z(other.z){}
	explicit Vec3i(int xyz) : x(xyz), y(xyz), z(xyz){}

	bool operator==(const Vec3i &other) const{
		return x == other.x && y == other.y && z == other.z;
	}

	bool operator!=(const Vec3i &other) const{
		return !(*this == other);
	}

	Vec3i &operator+=(const Vec3i &value){
		x += value.x;
		y += value.y;
		z += value.z;
		return *this;
	}

	Vec3i &operator-=(const Vec3i &value){
		x -= value.x;
		y -= value.y;
		z -= value.z;
		return *this;
	}

	Vec3i operator+(const Vec3i &value) const{
		return Vec3i(x + value.x, y + value.y, z + value.z);
	}

	Vec3i operator-(const Vec3i &value) const{
		return Vec3i(x - value.x, y - value.y, z - value.z);
	}

	template<typename T>
	Vec3i operator*(T value) const{
		return Vec3i(x * value, y * value, z * value);
	}

	template<typename T>
	Vec3i operator/(T value) const{
		return Vec3i(x / value, y / value, z / value);
	}

	Vec3i operator%(int value) const{
		return Vec3i(x % value, y % value, z % value);
	}

	Vec3i operator&(unsigned value) const{
		return Vec3i(x & value, y & value, z & value);
	}

	Vec3i operator-() const{
		return Vec3i(-x, -y, -z);
	}

	Vec3i operator!() const{
		return Vec3i(!x, !y, !z);
	}

	operator Vec3() const{
		return Vec3(x, y, z);
	}
};

struct IntRect : SDL_Rect{
	IntRect(){
		x = y = w = h = 0;
	}

	IntRect(int x, int y, int w, int h){
		this->x = x;
		this->y = y;
		this->w = w;
		this->h = h;
	}

	IntRect(const Vec2i &pos, const Vec2i &size){
		x = pos.x;
		y = pos.y;
		w = size.x;
		h = size.y;
	}

	bool operator==(const IntRect &other) const{
		return (x == other.x && y == other.y &&
		        w == other.w && h == other.h);
	}

	bool operator!=(const IntRect &other) const{
		return !(*this == other);
	}

	Vec2i pos() const{
		return Vec2i(x, y);
	}

	Vec2i size() const{
		return Vec2i(w, h);
	}

	void setPos(const Vec2i &value){
		x = value.x;
		y = value.y;
	}

	void setSize(const Vec2i &value){
		w = value.x;
		h = value.y;
	}

	bool encloses(const IntRect &o) const{
		return (x   <= o.x &&
		        y   <= o.y &&
		        x+w >= o.x+o.w &&
		        y+h >= o.y+o.h);
	}
};

struct StaticRect { float x, y, w, h; };

struct FloatRect{
	float x, y, w, h;
	FloatRect() : x(0), y(0), w(0), h(0){}
	FloatRect(float x, float y, float w, float h) : x(x), y(y), w(w), h(h){}
	FloatRect(const StaticRect &d) : x(d.x), y(d.y), w(d.w), h(d.h){}
	FloatRect(const IntRect &r) : x(r.x), y(r.y), w(r.w), h(r.h){}

	operator IntRect() const{
		return IntRect(x, y, w, h);
	}

	Vec2 topLeft() const { return Vec2(x, y); }
	Vec2 bottomLeft() const { return Vec2(x, y+h); }
	Vec2 topRight() const { return Vec2(x+w, y); }
	Vec2 bottomRight() const { return Vec2(x+w, y+h); }

	FloatRect wFlipped() const{
		return FloatRect(x+w, y, -w, h);
	}

	FloatRect hFlipped() const{
		return FloatRect(x, y+h, w, -h);
	}
};

/* Value between 0 and 255 with internal
 * normalized representation */
struct NormValue{
	float unNorm;
	float norm;
	NormValue() : unNorm(0), norm(0){}
	NormValue(float unNorm) : unNorm(unNorm), norm(unNorm / 255.0f){}

	void operator =(float value){
		unNorm = std::clamp(value, 0.0f, 255.0f);
		norm = unNorm / 255.0f;
	}

	bool operator ==(float value) const{
		return unNorm == std::clamp(value, 0.0f, 255.0f);
	}

	bool operator ==(int value) const{
                return unNorm == std::clamp(value, 0, 255);
        }

	operator float() const {
		return unNorm;
	}
};

struct TexHandle;
struct Matrix2x2;
struct Matrix2x3;
struct Matrix2x4;
struct Matrix3x2;
struct Matrix3x3;
struct Matrix3x4;
struct Matrix4x2;
struct Matrix4x3;
struct Matrix4x4;

using VariantValue = std::variant<
    bool,
    int,
    float,
	//double,
    Vec2,
    Vec2i,
    Vec3,
    Vec3i,
    Vec4,
    Vec4i,
    TexHandle,
    Matrix2x2,
    Matrix2x3,
    Matrix2x4,
    Matrix3x2,
    Matrix3x3,
    Matrix3x4,
    Matrix4x2,
    Matrix4x3,
    Matrix4x4
>;

// values ​​in this enum MUST be in exactly the same order as in the VariantValue
enum class VariantType : Sint8{
    Unknown = -1,
    Bool,
    Int,
    Float,
    //Double,
    Vec2,
    Vec2i,
    Vec3,
    Vec3i,
    Vec4,
    Vec4i,
    Texture2D,
    Matrix2x2,
    Matrix2x3,
    Matrix2x4,
    Matrix3x2,
    Matrix3x3,
    Matrix3x4,
    Matrix4x2,
    Matrix4x3,
    Matrix4x4,
};