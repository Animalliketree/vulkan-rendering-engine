#ifndef SRC_GRAPHICS_MESH_TYPES_HPP_
#define SRC_GRAPHICS_MESH_TYPES_HPP_

#include <cstdint>
#include <vector>
#include <volk.h>

#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float3.hpp>

#include <type_traits>

namespace utils {
template<class _Tm>
struct is_mesh : std::false_type {};

template<class _Tm>
constexpr bool is_mesh_v = is_mesh<_Tm>::value;

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 uv;

    static constexpr VkVertexInputBindingDescription get_binding_description() {
        return {0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    }

    static constexpr std::array<VkVertexInputAttributeDescription, 3> get_attribute_description() {
        return {{
            {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos)},
            {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
            {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)}}};
    }
};

struct SharedVertex {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

struct Voxel { glm::vec3 color; };

template<uint16_t size_x, uint16_t size_y, uint16_t size_z>
struct VoxelGrid {
    Voxel data[size_x * size_y * size_z];  // 0b...zyxzyx

    Voxel& at(uint16_t x, uint16_t y, uint16_t z) noexcept {
        return data[x + y * size_x + z * size_x * size_y];
    }
};

/**
 * @brief A voxel data structure that stores a 512-bit mask, an array pointer, and voxel data for
 * the level of detail.
 *
 */
struct Brickmap {
    uint8_t mask[64];
    VkDeviceAddress array_pointer;
    Voxel lod_voxel;
};

template<>
struct is_mesh<SharedVertex> : std::true_type {};

template<uint16_t X, uint16_t Y, uint16_t Z>
struct is_mesh<VoxelGrid<X, Y, Z>> : std::true_type {};

template<>
struct is_mesh<Brickmap> : std::true_type {};
}  // namespace graphics

#endif  // SRC_GRAPHICS_MESH_TYPES_HPP_
