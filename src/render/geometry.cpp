#include "geometry.h"

namespace Render{
    Geometry::Geometry(const Attribute* attribs, size_t count, Usage usage) : usage(usage) {
        init(attribs, count);
    }

    Geometry::~Geometry(){
        delete[] attributes;
    }

    Geometry::Geometry(const Attribute* attribs, size_t count, float w, float h) {
        init(attribs, count);
        vertices.reserve(4);
        indices.reserve(12);
    }

    void Geometry::init(const Attribute* attribs, size_t count){
        attributes = new Attribute[count];
        std::copy(attribs, attribs + count, attributes);
        attributeCount = count;
    }
}