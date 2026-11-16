#pragma once

#include <map>
#include <tuple>

// Native shader references keep vertex and fragment parameters separately.
class ShaderParameters {
public:
    void SetVertex(int entity, int slot, int index, float value) {
        vertex_[{entity, slot, index}] = value;
    }
    void SetFragment(int entity, int slot, int index, float value) {
        fragment_[{entity, slot, index}] = value;
    }
    float Vertex(int entity, int slot, int index) const {
        const auto it = vertex_.find({entity, slot, index});
        return it == vertex_.end() ? 0.0f : it->second;
    }
private:
    using Key = std::tuple<int, int, int>;
    std::map<Key, float> vertex_;
    std::map<Key, float> fragment_;
};
