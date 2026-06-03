/**
 *
 * @brief Custom terrain source file.
 * @author Ivan Sancho, ESAT 2022-23
 * @subject Graphic Programming
 *
 */

#include "geometry_custom_terrain.h"
#include "ESAT/math.h"
#include <cmath>
#include "EDK3/dev/gpumanager.h"
#include "Perlin/SimplexNoise.h"
#include "ESAT/time.h"
#include "dev/custom_gpu_manager.h"

#include <stdlib.h>
#include <time.h>
#include "../deps/KFS_Math/include/vec2.h"
#include "../deps/KFS_Math/include/vec3.h"


namespace EDK3 {

TerrainCustom::TerrainCustom() {
    is_initialized_ = false;
    num_rows_ = 0;
    num_cols_ = 0;
}

TerrainCustom::TerrainCustom(const TerrainCustom& other) {
    elements_buffer = other.elements_buffer;
    order_buffer = other.order_buffer;
    is_initialized_ = other.is_initialized_;
    num_rows_ = other.num_rows_;
    num_cols_ = other.num_cols_;
}

TerrainCustom& TerrainCustom::operator=(const TerrainCustom& other) {
    elements_buffer = other.elements_buffer;
    order_buffer = other.order_buffer;
    is_initialized_ = other.is_initialized_;
    num_rows_ = other.num_rows_;
    num_cols_ = other.num_cols_;
    return *this;
}

TerrainCustom::TerrainCustom(TerrainCustom&& other) {
    elements_buffer = other.elements_buffer;
    order_buffer = other.order_buffer;
    is_initialized_ = other.is_initialized_;
    other.elements_buffer.release();
    other.order_buffer.release();
    other.is_initialized_ = false;
    other.num_rows_ = 0;
    other.num_cols_ = 0;
}

TerrainCustom::~TerrainCustom() {
    elements_buffer.release();
    order_buffer.release();
    is_initialized_ = false;
}

float generateRealisticTerrain(float x, float y, int octaves = 4, float persistence = 0.5f, float frequency = 0.05f, float amplitude = 10.0f, float heightOffset = 0.0f, float scale = 1.0f) {
    float total = 0.0f;
    float maxAmplitude = 0.0f;
    float currentAmplitude = amplitude;
    float currentFrequency = frequency;

    for (int i = 0; i < octaves; ++i) {
        float noiseValue = SimplexNoise::noise(x * currentFrequency, y * currentFrequency);
        total += noiseValue * currentAmplitude;
        currentFrequency *= 2.0f;
        maxAmplitude += currentAmplitude;
        currentAmplitude *= persistence;
    }

    // Normalizamos el valor de total para que quede en el rango [0, 1]
    total = (total / maxAmplitude) * scale + heightOffset;

    return total;
}


//float TerrainCustom::generateWaterHeight(float x, float y) {
//    const float WATER_LEVEL = 0.0f;
//    const float WAVE_HEIGHT = 0.15f;
//    const float WAVE_SCALE = 0.05f;
//
//    // Simple wave pattern
//    float wave1 = sin(x * WAVE_SCALE + water_time_);
//    float wave2 = cos(y * WAVE_SCALE * 0.7f + water_time_ * 1.3f);
//    return WATER_LEVEL + (wave1 + wave2) * 0.5f * WAVE_HEIGHT;
//}

// Smoothstep function
float smoothstep(float edge0, float edge1, float x) {
    float t = (x - edge0) / (edge1 - edge0);
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

// Helper functions
float mix(float a, float b, float t) {
    return a * (1.0f - t) + b * t;
}

float max(float a, float b) {
    return (a > b) ? a : b;
}

// Main island generation function with proper water transition
float generateIslandTerrain(float x, float y,
    float islandRadius = 100.0f,
    float beachWidth = 15.0f,
    float residentialWidth = 1.0f,
    float flatCenterRadius = 0.0f,
    float maxHeight = 2.0f,
    float minHeight = -1.0f) {
    // Calculate distance from center
    float distance = std::sqrt(x * x + y * y);

    // Base terrain with multiple octaves (includes underwater terrain)
    float baseHeight = generateRealisticTerrain(x, y, 6, 0.5f, 0.03f, maxHeight, minHeight, 1.0f);

    // Island mask (circular shape with smooth edges)
    float islandMask = 1.0f - smoothstep(islandRadius - beachWidth, islandRadius, distance);

    // Zone height modifiers - only applied within island area
    float zoneHeight = baseHeight;

    if (distance <= islandRadius) {  // Only modify heights inside island radius
        // Residential zone (flatter area)
        if (distance <= islandRadius - beachWidth) {
            // Calculate shore-to-center progression (0.0 at beach start, 1.0 at center)
            float shoreToCenter = 1.0f - (distance / (islandRadius - beachWidth));

            // Get terrain noise (-1 to 1 range)
            float terrainNoise = generateRealisticTerrain(x, y);

            // Base height curve - adjust these values to control the rise:
            float minShoreHeight = 0.3f * maxHeight;  // Height at beach start
            float maxCenterHeight = 0.8f * maxHeight; // Height at center

            // Cubic curve for smooth acceleration (ease-in)
            float heightCurve = shoreToCenter * shoreToCenter * shoreToCenter;

            // Base height increases toward center
            float baseHeight = minShoreHeight +
                (maxCenterHeight - minShoreHeight) * heightCurve;

            // Apply noise with increasing intensity toward center
            float noiseIntensity = 0.1f + 0.2f * shoreToCenter; // Noise gets stronger inland
            float terrainHeight = baseHeight + (noiseIntensity * maxHeight * terrainNoise);

            // Blend with flat center if needed
            if (distance < flatCenterRadius + residentialWidth) {
                float blendFactor = smoothstep(flatCenterRadius,
                    flatCenterRadius + residentialWidth,
                    distance);
                zoneHeight = mix(maxCenterHeight, terrainHeight, blendFactor);
            }
            else {
                zoneHeight = terrainHeight;
            }

            // Ensure we don't go below minimum height
            zoneHeight = max(zoneHeight, minShoreHeight);
        }
        // Beach zone (transition to water)
        else {
            float beachFactor = (distance - (islandRadius - beachWidth)) / beachWidth;
            zoneHeight = maxHeight * 0.3f * (1.0f - beachFactor);
        }
    }

    // Blend island terrain with underwater terrain
    return (zoneHeight * islandMask) + (baseHeight * (1.0f - islandMask));
}



void TerrainCustom::init(const int num_cols, const int num_rows, const float height_mult,
    const float size, const bool is_centered, const bool is_water) {
    //CHECK IF INITIALIZED
    if (is_initialized_) return;
    is_initialized_ = true;
    num_cols_ = num_cols;
    num_rows_ = num_rows;

    // Demand graphic resources to the GPUManager.
    EDK3::dev::GPUManager& GPU = *EDK3::dev::GPUManager::Instance();

    EDK3::dev::CustomGPUManager::Instance()->newBuffer(&elements_buffer);
    EDK3::dev::CustomGPUManager::Instance()->newBuffer(&order_buffer);

    float hsize = size * 0.5f;

    KFS::Vec2 saved_uvs[4] = {
        { 0.0f, 0.0f }, // Bottom left
        { 1.0f, 0.0f }, // Bottom right
        { 1.0f, 1.0f }, // Top right
        { 0.0f, 1.0f }, // Top Left
    };

    struct Element {
        KFS::Vec3 pos, normal;
        KFS::Vec2 uv;
    };

    EDK3::scoped_array<Element> elements;
    elements.alloc(sizeof(Element) * (num_cols_ + 1) * (num_rows_ + 1));

    EDK3::scoped_array<KFS::Vec3> elements_to_send;
    elements.alloc(sizeof(KFS::Vec3)* (num_cols_ + 1)* (num_rows_ + 1));

    EDK3::scoped_array<unsigned short int> order;
    order.alloc(sizeof(unsigned short int) * num_cols_ * num_rows_ * 6);

    int iterator_value = 0;
    int order_iterator_value = 0;

    if (is_water) {

    }

    for (int i = 0; i < num_rows_ + 1; i++) {
        for (int j = 0; j < num_cols_ + 1; j++) {
            float x, y;

            if (is_centered) {
                x = (float)(j - num_cols_ / 2);
                y = (float)(i - num_rows_ / 2);
            }
            else {
                x = (float)(j);
                y = (float)(i);
            }
           
            float height_value = is_water ? height_mult * 0.0001f : generateIslandTerrain(x, y) * height_mult;

            elements[iterator_value].pos = { x * hsize, height_value,y * hsize };
            elements[iterator_value].uv = saved_uvs[iterator_value % 4];

            KFS::Vec3 left, right, up, down;

            left = { (x - 1) * hsize, generateIslandTerrain(x - 1, y) * height_mult, y * hsize };
            right = { (x + 1) * hsize, generateIslandTerrain(x + 1, y) * height_mult, y * hsize };
            up = { x * hsize, generateIslandTerrain(x, y - 1) * height_mult, (y - 1) * hsize };
            down = { x * hsize, generateIslandTerrain(x, y + 1) * height_mult, (y + 1) * hsize };

            left.substract(elements[iterator_value].pos);
            left.normalize();
            right.substract(elements[iterator_value].pos);
            right.normalize();
            up.substract(elements[iterator_value].pos);
            up.normalize();
            down.substract(elements[iterator_value].pos);
            down.normalize();

            KFS::Vec3 right_h = right;
            KFS::Vec3 left_h = left;
            KFS::Vec3 up_h = up;
            KFS::Vec3 down_h = down;

            right_h.crossProduct(up);
            up_h.crossProduct(left);
            left_h.crossProduct(down);
            down_h.crossProduct(right);

            right_h.add(up_h);
            right_h.add(left_h);
            right_h.add(down_h);
            right_h.normalize();

            KFS::Vec3 norm = right_h;
            elements[iterator_value].normal = norm;
            iterator_value++;
        }
    }

    for (int i = 0; i < num_rows_; i++) {
        for (int j = 0; j < num_cols_; j++) {
            order[order_iterator_value++] = i * (num_cols_ + 1) + j;
            order[order_iterator_value++] = (i + 1) * (num_cols_ + 1) + j;
            order[order_iterator_value++] = (i + 1) * (num_cols_ + 1) + (j + 1);
            order[order_iterator_value++] = i * (num_cols_ + 1) + j;
            order[order_iterator_value++] = (i + 1) * (num_cols_ + 1) + (j + 1);
            order[order_iterator_value++] = i * (num_cols_ + 1) + (j + 1);
        }
    }

    // Calculate the correct size of the element buffer
    const int currenElementstSize = sizeof(Element) * (num_cols_ + 1) * (num_rows_ + 1);
    elements_buffer->init(currenElementstSize);
    elements_buffer->uploadData(&elements[0].pos.x_, currenElementstSize, 0);

    // Calculate the correct size of the order buffer
    const int currentOrderSize = sizeof(unsigned short int) * num_cols_ * num_rows_ * 6;
    order_buffer->init(currentOrderSize);
    order_buffer->uploadData(&order[0], currentOrderSize, 0);

    elements.release();
    order.release();
}

bool TerrainCustom::bindAttribute(const Attribute a,
                               unsigned int where_to_bind_attribute) const {
  //TODO
  //EDK3::dev::GPUManager::Instance()->enableVertexAttribute
    EDK3::dev::GPUManager& GPU = *EDK3::dev::GPUManager::Instance();
    
 
  switch (a)
    {
        case EDK3::Attribute::A_POSITION:
            GPU.enableVertexAttribute(elements_buffer.get(), where_to_bind_attribute, 
                EDK3::Type::T_FLOAT_3, false, sizeof(float) * 3 * 0, sizeof(float) * 8);
            break;
        case EDK3::Attribute::A_NORMAL:
            GPU.enableVertexAttribute(elements_buffer.get(), where_to_bind_attribute,
                EDK3::Type::T_FLOAT_3, false, sizeof(float) * 3 * 1, sizeof(float) * 8);
            break;
        case EDK3::Attribute::A_UV:
            GPU.enableVertexAttribute(elements_buffer.get(), where_to_bind_attribute,
                EDK3::Type::T_FLOAT_2, false, sizeof(float) * 3 * 2, sizeof(float) * 8);
            break;
    default:
        return false; break;
    }

  return true;
}

void TerrainCustom::render() const {
  //TODO

    auto* custom_gpu = dynamic_cast<EDK3::dev::CustomGPUManager*>(EDK3::dev::GPUManager::Instance());
    // 6 vertices * 1 face
    custom_gpu->drawElements(custom_gpu->draw_mode_, sizeof(unsigned short int) * num_cols_ * num_rows_ * 6, order_buffer.get(), EDK3::Type::T_USHORT_1, 0);
}

} //EDK3
