#pragma once

struct TexHandle{
	Uint32 id;
	
	explicit TexHandle(Uint32 id = 0) : id(id) {}
	bool valid() const {
		return id != 0;
	}
	bool operator==(const TexHandle &o) const { return id == o.id; }
	bool operator!=(const TexHandle &o) const { return id != o.id; }
};

struct FboHandle{
	Uint32 id;

	explicit FboHandle(Uint32 id = 0) : id(id) {}

	bool valid() const { return id != 0; }
	bool operator==(const FboHandle &o) const { return id == o.id; }
	bool operator!=(const FboHandle &o) const { return id != o.id; }
};

struct GeometryHandle{
	Uint32 id;

	explicit GeometryHandle(Uint32 id = 0) : id(id) {}

	bool valid() const { return id != 0; }
	bool operator==(const GeometryHandle &o) const { return id == o.id; }
	bool operator!=(const GeometryHandle &o) const { return id != o.id; }
};

struct RenderTarget{
	TexHandle tex;
	FboHandle fbo;
	int width, height;

	RenderTarget() : width(0), height(0) {}

	bool operator==(const RenderTarget &o) const { return tex == o.tex && fbo == o.fbo; }
};