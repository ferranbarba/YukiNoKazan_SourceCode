/**
 *
 * @brief Custom cube source file.
 * @author Ivan Sancho, ESAT 2022-23
 * @subject Graphic Programming
 *
 */

#include "geometry_custom_cube.h"
#include "ESAT/math.h"
#include "EDK3/dev/gpumanager.h"
#include "../deps/KFS_Math/include/vec2.h"
#include "../deps/KFS_Math/include/vec3.h"
#include "dev/custom_gpu_manager.h"

namespace EDK3 {

    //IMPORTANT!!!
    //TODO constructors, destructor and =operator here!!!

    CubeCustom::CubeCustom() {
        is_initialized_ = false;
    }

    CubeCustom::CubeCustom(const CubeCustom& other) {
        elements_buffer = other.elements_buffer;
        order_buffer = other.order_buffer;
        is_initialized_ = other.is_initialized_;
        is_skybox_ = other.is_skybox_;
    }

    CubeCustom& CubeCustom::operator=(const CubeCustom& other) {
        elements_buffer = other.elements_buffer;
        order_buffer = other.order_buffer;
        is_initialized_ = other.is_initialized_;
        is_skybox_ = other.is_skybox_;
        return *this;
    }

    CubeCustom::CubeCustom(CubeCustom&& other) {
        elements_buffer = other.elements_buffer;
        order_buffer = other.order_buffer;
        is_initialized_ = other.is_initialized_;
        is_skybox_ = other.is_skybox_;
        other.elements_buffer.release();
        other.order_buffer.release();
        other.is_initialized_ = false;
    }

    CubeCustom::~CubeCustom() {
        elements_buffer.release();
        order_buffer.release();
    }

    void CubeCustom::init8v(const float cube_size, const bool isSkybox) {
        //CHECK IF INITIALZED
        if (is_initialized_) return;
        is_initialized_ = true;

        is_skybox_ = isSkybox;
        //Demand graphic resources to the GPUManager.
        EDK3::dev::CustomGPUManager::Instance()->newBuffer(&elements_buffer);
        EDK3::dev::CustomGPUManager::Instance()->newBuffer(&order_buffer);

        float hsize = cube_size * 0.5f;

        //****** Positions:
        KFS::Vec3 positions[8] = {
            {+hsize, +hsize, +hsize},
            {+hsize, -hsize, +hsize},
            {-hsize, -hsize, +hsize},
            {-hsize, +hsize, +hsize},

            {+hsize, +hsize, -hsize},
            {+hsize, -hsize, -hsize},
            {-hsize, -hsize, -hsize},
            {-hsize, +hsize, -hsize},
        };

        //****** Normals:
        KFS::Vec3 normals[8] = {
               {  1.0f,  1.0f,  1.0f },
               {  1.0f, -1.0f,  1.0f },
               { -1.0f, -1.0f,  1.0f },
               { -1.0f,  1.0f,  1.0f },
               {  1.0f,  1.0f, -1.0f },
               {  1.0f, -1.0f, -1.0f },
               { -1.0f, -1.0f, -1.0f },
               { -1.0f,  1.0f, -1.0f },
        };

        //****** UVs:
        KFS::Vec2 uvs[8] = {
               { 1.0f, 1.0f }, // V�rtice 1
               { 1.0f, 0.0f }, // V�rtice 2
               { 0.0f, 0.0f }, // V�rtice 3
               { 0.0f, 1.0f }, // V�rtice 4
               { 1.0f, 1.0f }, // V�rtice 5
               { 1.0f, 0.0f }, // V�rtice 6
               { 0.0f, 0.0f }, // V�rtice 7
               { 0.0f, 1.0f }  // V�rtice 8
        };

        //****** Upload data:
        //TODO initialize and upload data to the "elements_buffer".  

        // Invert normals and optionally UVs if the cube is meant to face inward
        //if (isLookingIn) {
        //    for (int i = 0; i < 8; ++i) {
        //        normals[i] *= -1.0f;
        //        uvs[i].x_ = 1.0f - uvs[i].x_;
        //        // uvs[i].y_ = 1.0f - uvs[i].y_; // Habilítalo solo si es necesario
        //    }
        //}
        
        struct Element {
            KFS::Vec3 pos, normal;
            KFS::Vec2 uv;
            //KFS::Vec4 color;
        };

        Element elements[8];

        for (int i = 0; i < 8; i++) {
            elements[i].pos = positions[i];
            elements[i].normal = normals[i];
            elements[i].uv = uvs[i];
            //elements[i].color = colors[i];
        }

        const int currenElementstSize = sizeof(elements);
        elements_buffer->init(currenElementstSize);
        elements_buffer->uploadData(&elements[0].pos.x_, currenElementstSize, 0);

        //****** Upload order:
        //TODO initialize and upload data to the "order_buffer".
        //Remember to order triangles in counter clockwise direction!!
        //6 vertices per face * 1 faces * sizeof(short int)

        unsigned short int order[] = {
          2, 1, 0,
          0, 3, 2,
          5, 6, 4,
          6, 7, 4,
          5, 4, 1,
          4, 0, 1,
          6, 2, 7,
          2, 3, 7,
          5, 1, 2,
          2, 6, 5,
          0, 4, 7,
          7, 3, 0
        };

        const int currentOrderSize = sizeof(order);
        order_buffer->init(currentOrderSize);

        order_buffer->uploadData(&order[0], currentOrderSize, 0);
    }

    void CubeCustom::init24v(const float cube_size, const bool isSkybox) {
        //CHECK IF INITIALZED
        if (is_initialized_) return;
        is_initialized_ = true;

        //Demand graphic resources to the GPUManager.
        EDK3::dev::CustomGPUManager::Instance()->newBuffer(&elements_buffer);
        EDK3::dev::CustomGPUManager::Instance()->newBuffer(&order_buffer);

        float hsize = cube_size * 0.5f;

        //****** Positions:
        KFS::Vec3 positions[24] = {
            // Front face
            {  hsize,  hsize, hsize },   // 0
            {  hsize, -hsize, hsize },  // 1
            { -hsize, -hsize, hsize }, // 2
            { -hsize,  hsize, hsize },  // 3

            // Back face
            {  hsize,  hsize, -hsize },  // 4
            {  hsize, -hsize, -hsize }, // 5
            { -hsize, -hsize, -hsize },// 6
            { -hsize,  hsize, -hsize }, // 7

            // Left face
            {  hsize,  hsize, hsize },  // 8
            {  hsize, -hsize, hsize }, // 9
            {  hsize, -hsize, -hsize },// 10
            {  hsize,  hsize, -hsize }, // 11

            // Right face
            { -hsize, -hsize,  hsize },   // 12
            { -hsize,  hsize,  hsize },  // 13
            { -hsize,  hsize, -hsize }, // 14
            { -hsize, -hsize, -hsize },  // 15

            // Top face
            {  hsize,  hsize,  hsize },   // 16
            { -hsize,  hsize,  hsize },  // 17
            { -hsize,  hsize, -hsize }, // 18
            {  hsize,  hsize, -hsize },  // 19

            // Bottom face
            {  hsize, -hsize,  hsize },  // 20
            { -hsize, -hsize,  hsize }, // 21
            { -hsize, -hsize, -hsize },// 22
            {  hsize, -hsize, -hsize }, // 23
        };

        //****** Normals:
        KFS::Vec3 normals[24] = {
            { 0.0f, 0.0f, 1.0f },  // Vertex 0, 1, 2, 3
            { 0.0f, 0.0f, 1.0f },  // Vertex 0, 1, 2, 3
            { 0.0f, 0.0f, 1.0f },  // Vertex 0, 1, 2, 3
            { 0.0f, 0.0f, 1.0f },  // Vertex 0, 1, 2, 3

            { 0.0f, 0.0f, -1.0f }, // Vertex 4, 5, 6, 7
            { 0.0f, 0.0f, -1.0f }, // Vertex 4, 5, 6, 7
            { 0.0f, 0.0f, -1.0f }, // Vertex 4, 5, 6, 7
            { 0.0f, 0.0f, -1.0f }, // Vertex 4, 5, 6, 7

            { -1.0f, 0.0f, 0.0f }, // Vertex 8, 9, 10, 11
            { -1.0f, 0.0f, 0.0f }, // Vertex 8, 9, 10, 11
            { -1.0f, 0.0f, 0.0f }, // Vertex 8, 9, 10, 11
            { -1.0f, 0.0f, 0.0f }, // Vertex 8, 9, 10, 11

            { 1.0f, 0.0f, 0.0f },  // Vertex 12, 13, 14, 15
            { 1.0f, 0.0f, 0.0f },  // Vertex 12, 13, 14, 15
            { 1.0f, 0.0f, 0.0f },  // Vertex 12, 13, 14, 15
            { 1.0f, 0.0f, 0.0f },  // Vertex 12, 13, 14, 15

            { 0.0f, 1.0f, 0.0f },  // Vertex 16, 17, 18, 19
            { 0.0f, 1.0f, 0.0f },  // Vertex 16, 17, 18, 19
            { 0.0f, 1.0f, 0.0f },  // Vertex 16, 17, 18, 19
            { 0.0f, 1.0f, 0.0f },  // Vertex 16, 17, 18, 19

            { 0.0f, -1.0f, 0.0f }, // Vertex 20, 21, 22, 23
            { 0.0f, -1.0f, 0.0f }, // Vertex 20, 21, 22, 23
            { 0.0f, -1.0f, 0.0f }, // Vertex 20, 21, 22, 23
            { 0.0f, -1.0f, 0.0f }, // Vertex 20, 21, 22, 23
        };

        //****** UVs:
        KFS::Vec2 uvs[24] = {
            // Front face
            {1.0f, 1.0f}, // top-left → was (0,0)
            {1.0f, 0.0f}, // top-right
            {0.0f, 0.0f}, // bottom-right
            {0.0f, 1.0f}, // bottom-left

            // Back face
            {1.0f, 1.0f},
            {1.0f, 0.0f},
            {0.0f, 0.0f},
            {0.0f, 1.0f},

            // Right face
            {1.0f, 1.0f},
            {1.0f, 0.0f},
            {0.0f, 0.0f},
            {0.0f, 1.0f},

            // Left face
            {1.0f, 1.0f},
            {1.0f, 0.0f},
            {0.0f, 0.0f},
            {0.0f, 1.0f},

            // Top face
            {1.0f, 1.0f},
            {1.0f, 0.0f},
            {0.0f, 0.0f},
            {0.0f, 1.0f},

            // Bottom face
            {1.0f, 1.0f},
            {1.0f, 0.0f},
            {0.0f, 0.0f},
            {0.0f, 1.0f}
        };

        //****** Upload data:
        //TODO initialize and upload data to the "elements_buffer".  

        // Invertir normales y orden de triángulos si se mira desde dentro
        if (isSkybox) {
            for (int i = 0; i < 24; ++i) {
                normals[i] *= -1.0f;
                uvs[i].x_ = 1.0f - uvs[i].x_;
                // uvs[i].y_ = 1.0f - uvs[i].y_;  // Descomenta si las texturas verticales están al revés
            }
        }

        struct Element {
            KFS::Vec3 pos, normal;
            KFS::Vec2 uv;
            //KFS::Vec4 color;
        };

        Element elements[24];

        for (int i = 0; i < 24; i++) {
            elements[i].pos = positions[i];
            elements[i].normal = normals[i];
            elements[i].uv = uvs[i];
            //elements[i].color = colors[i];
        }

        const int currenElementstSize = sizeof(elements);
        elements_buffer->init(currenElementstSize);
        elements_buffer->uploadData(&elements[0].pos.x_, currenElementstSize, 0);

        //****** Upload order:
        //TODO initialize and upload data to the "order_buffer".
        //Remember to order triangles in counter clockwise direction!!
        //6 vertices per face * 1 faces * sizeof(short int)

        unsigned short int order[] = {
            2, 1, 0,
            0, 3, 2,
            4, 5, 6,
            6, 7, 4,
            10, 11, 9,
            11, 8, 9,
            15, 12, 14,
            12, 13, 14,
            16, 19, 18,
            18, 17, 16,
            23, 20, 21,
            21, 22, 23,
        };


        // Invertir winding order (cada triángulo: A,B,C → C,B,A)
        if(isSkybox) {
            for (int i = 0; i < sizeof(order) / sizeof(order[0]); i += 3) {
                std::swap(order[i], order[i + 2]);
            }
        }

        const int currentOrderSize = sizeof(order);
        order_buffer->init(currentOrderSize);

        order_buffer->uploadData(&order[0], currentOrderSize, 0);
    }

    bool CubeCustom::bindAttribute(const Attribute a,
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

    void CubeCustom::render() const {

        auto* custom_gpu = dynamic_cast<EDK3::dev::CustomGPUManager*>(EDK3::dev::GPUManager::Instance());

        if (is_skybox_) {
            glFrontFace(GL_CW);  // cambiar la dirección del winding
            custom_gpu->enableCullFaces(EDK3::dev::CustomGPUManager::kFace_Front);
            custom_gpu->enableDepthTest(EDK3::dev::CustomGPUManager::kCompareFunc_LessOrEqual);
            custom_gpu->drawElements(custom_gpu->draw_mode_, 6 * 6, order_buffer.get(), EDK3::Type::T_USHORT_1, 0);
            custom_gpu->enableDepthTest(EDK3::dev::CustomGPUManager::kCompareFunc_Less);
            custom_gpu->enableCullFaces(EDK3::dev::CustomGPUManager::kFace_Back);
            glFrontFace(GL_CCW);
        }
        else {
            custom_gpu->drawElements(custom_gpu->draw_mode_, 6 * 6, order_buffer.get(), EDK3::Type::T_USHORT_1, 0);
        }
        
    }

} //EDK3
