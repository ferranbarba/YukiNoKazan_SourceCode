/**
 *
 * @brief Custom surface source file.
 * @author Ivan Sancho, ESAT 2022-23
 * @subject Graphic Programming
 *
 */

#include "geometry_custom_surface.h"
#include "ESAT/math.h"
#include "EDK3/dev/gpumanager.h"
#include "Perlin/SimplexNoise.h"
#include <stdio.h>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "../deps/KFS_Math/include/vec2.h"
#include "../deps/KFS_Math/include/vec3.h"
#include "dev/custom_gpu_manager.h"

namespace EDK3 {
    SurfaceCustom::SurfaceCustom() {
        is_initialized_ = false;
        num_heights_ = 0.0f;
        num_revs_ = 0.0f;
    }

    SurfaceCustom::SurfaceCustom(const SurfaceCustom& other)
    {
        elements_buffer = other.elements_buffer;
        num_heights_ = other.num_heights_;
        num_revs_ = other.num_revs_;
        order_buffer = other.order_buffer;
        is_initialized_ = other.is_initialized_;
    }

    SurfaceCustom::SurfaceCustom(SurfaceCustom&& other)
    {
        elements_buffer = other.elements_buffer;
        order_buffer = other.order_buffer;
        num_heights_ = other.num_heights_;
        num_revs_ = other.num_revs_;
        is_initialized_ = other.is_initialized_;
        elements_buffer.release();
        order_buffer.release();
        other.is_initialized_ = false;
    }

    SurfaceCustom& SurfaceCustom::operator=(const SurfaceCustom& other) {
        if (this != &other) {
            elements_buffer = other.elements_buffer;
            order_buffer = other.order_buffer;
            num_heights_ = other.num_heights_;
            num_revs_ = other.num_revs_;
            is_initialized_ = other.is_initialized_;
        }
        return *this;
    }

    SurfaceCustom::~SurfaceCustom() {
        elements_buffer.release();
        order_buffer.release();
    }
    //IMPORTANT!!!
    //TODO constructors, destructor and =operator here!!!

    void SurfaceCustom::init(const float* surface_points,
        const int num_heights, const int num_revs, const float scale) {

        if (is_initialized_) return;
        is_initialized_ = true;
        EDK3::dev::GPUManager& GPU = *EDK3::dev::GPUManager::Instance();

        GPU.newBuffer(&elements_buffer);
        GPU.newBuffer(&order_buffer);

        struct Element {
            KFS::Vec3 pos, norm;
            KFS::Vec2 uv;
        };

        std::vector<Element> elements;

        float alpha = (3.14159265359f / num_heights);
        float omega = (3.14159265359f * 2.0f) / num_revs;

        for (int i = 0; i < num_heights; i++) {
            for (int j = 0; j <= num_revs; j++) {
                Element ele;

                float x_coords = surface_points[i * 2];  //coordenadas de los puntos de X
                float y_coords = surface_points[i * 2 + 1];  //coordenadas de los puntos de Y

                float radio = cosf(alpha * i - 1.57f);

                float angle = omega * j;

                float x = cosf(angle) * x_coords; //posicion de x con angulo y las coordenadas 
                float y = y_coords; //posicion de y directamente desde el coords 
                float z = sinf(angle) * x_coords; //posicion de z con angulo y las coordenadas 

                ele.pos = { x * scale, y * scale, z * scale };

                int next_i = (i + 1 < num_heights) ? i + 1 : i; //determina el siguiente o vuelve al principio (a esta linea la vi en una pagina random pero me gusto porque yo tenia un if)

                float x_next = surface_points[next_i * 2];  //calcula el siguiente en x
                float y_next = surface_points[next_i * 2 + 1];  //calcula el siguiente en y

                KFS::Vec3 tangent = { x_next - x_coords, y_next - y_coords, 0.0f }; //calculamos el vector tangente de la curva que vamos a dibujar 
                KFS::Vec3 normal = { tangent.y_, -tangent.x_, 0.0f }; //aca lo aplicamos en 2d

                //normalizamos
                float length = sqrt(normal.x_ * normal.x_ + normal.y_ * normal.y_);
                if (length > 0.0f) {
                    normal.x_ /= length;
                    normal.y_ /= length;
                }

                //hacemos que lo 2d se haga 3d con el cos y el sin
                ele.norm = { cosf(angle) * normal.x_, normal.y_, sinf(angle) * normal.x_ };

                ele.uv = { 1.0f - (float)j / num_revs, (float)i / (num_heights - 1) };

                elements.push_back(ele);
            }
        }

        const int kbuffersize = elements.size() * sizeof(Element);

        elements_buffer->init(kbuffersize);
        elements_buffer->uploadData(elements.data(), kbuffersize, 0);

        std::vector<unsigned int> indices;

        for (int i = 0; i < num_heights; i++) {
            for (int j = 0; j < num_revs; j++) {
                int top_left = i * (num_revs + 1) + j;
                int bottom_left = (i + 1) * (num_revs + 1) + j;
                int bottom_right = (i + 1) * (num_revs + 1) + (j + 1);
                int top_right = i * (num_revs + 1) + (j + 1);

                // First triangle
                indices.push_back(top_left);
                indices.push_back(bottom_left);
                indices.push_back(bottom_right);

                // Second triangle
                indices.push_back(top_left);
                indices.push_back(bottom_right);
                indices.push_back(top_right);
            }
        }

        num_index = indices.size();
        // Upload index data
        const int ibuffer_size = indices.size() * sizeof(unsigned int);
        order_buffer->init(ibuffer_size);
        order_buffer->uploadData(indices.data(), ibuffer_size, 0);
    }

    bool SurfaceCustom::bindAttribute(const Attribute a,
        unsigned int where_to_bind_attribute) const {

        EDK3::dev::GPUManager& GPU = *EDK3::dev::GPUManager::Instance();

        switch (a) {
        case EDK3::Attribute::A_POSITION:
            GPU.enableVertexAttribute(elements_buffer.get(), where_to_bind_attribute, EDK3::Type::T_FLOAT_3, false, sizeof(float) * 3 * 0, sizeof(float) * 8);
            break;
        case EDK3::Attribute::A_NORMAL:
            GPU.enableVertexAttribute(elements_buffer.get(), where_to_bind_attribute, EDK3::Type::T_FLOAT_3, false, sizeof(float) * 3 * 1, sizeof(float) * 8);
            break;
        case EDK3::Attribute::A_UV:
            GPU.enableVertexAttribute(elements_buffer.get(), where_to_bind_attribute, EDK3::Type::T_FLOAT_2, false, sizeof(float) * 3 * 2, sizeof(float) * 8);
            break;
        default:
            return false;
        }

        return true;
    }

    void SurfaceCustom::render() const {
        //TODO
        auto* custom_gpu = dynamic_cast<EDK3::dev::CustomGPUManager*>(EDK3::dev::GPUManager::Instance());
        custom_gpu->drawElements(custom_gpu->draw_mode_, num_index, order_buffer.get(), EDK3::Type::T_UINT, 0);
    }

} //EDK3