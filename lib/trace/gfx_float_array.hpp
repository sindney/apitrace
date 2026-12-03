#pragma once
#include "trace_model.hpp"
namespace trace {
// Same public trace::Array/Float model, with contiguous float nodes instead of
// one heap allocation per uniform component. Mixed arrays retain normal nodes.
class GfxFloatArray final : public Array {
public:
    std::vector<Float,gfxpool::Allocator<Float>> scalars;
    explicit GfxFloatArray(size_t count):Array(count),scalars(count,Float(0.0f)){
        for(size_t i=0;i<count;++i)values[i]=&scalars[i];
    }
    ~GfxFloatArray() override {
        for(size_t i=0;i<values.size();++i)if(values[i]!=&scalars[i])delete values[i];
        values.clear(); // Array's destructor must not delete inline scalar nodes.
    }
};
}
