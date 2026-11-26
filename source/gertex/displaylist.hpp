#ifndef DISPLAYLIST_HPP
#define DISPLAYLIST_HPP

#include <algorithm>
#include <vector>
#include <stdexcept>
#include <cstdint>
#include <cstring>
#include <new>
#include <ogc/gx.h>
#include <util/unaligned.hpp>

namespace gertex
{
    template <typename T>
    struct DisplayListObject
    {
        std::vector<T> vertices{};
        uint8_t primitive = 0;
    };

    template <typename T>
    class DisplayList
    {
    private:
        std::vector<DisplayListObject<T>> objects;
        size_t attribute_size;

    public:
        DisplayList(size_t attribute_size = sizeof(T)) : attribute_size(attribute_size)
        {
        }

        virtual void begin(uint8_t primitive, uint16_t expected_vertices)
        {
            if (!objects.empty() && objects.back().vertices.empty())
            {
                // Replace existing
                objects.back().primitive = primitive;
                objects.back().vertices.reserve(expected_vertices);
            }
            else
            {
                // Append a new one
                objects.emplace_back(DisplayListObject<T>{.primitive = primitive});
                objects.back().vertices.reserve(expected_vertices);
            }
        }

        virtual void put(const T &t)
        {
            if (objects.empty())
                throw std::overflow_error("No active display list.");

            if (objects.back().vertices.size() >= 65535)
                throw std::overflow_error("Display list overflow");

            objects.back().vertices.push_back(t);
        }

        virtual bool empty()
        {
            return objects.empty() || objects.front().vertices.empty();
        }

        // Returns the minimum amount of memory required to build this display list
        virtual size_t size()
        {
            size_t s = 0;
            for (DisplayListObject<T> &object : objects)
            {
                if (object.vertices.empty())
                    break;

                s += (attribute_size * object.vertices.size()) + 3;
            }
            return s;
        }

        virtual size_t aligned_size()
        {
            if (empty())
                return 0;

            return (size() + 32 + 31) & ~31;
        }

        virtual uint8_t *build()
        {
            uint8_t *new_buffer = new (std::align_val_t(32)) uint8_t[aligned_size()]();
            uint8_t *to = new_buffer;
            for (const DisplayListObject<T> &object : objects)
            {
                if (object.vertices.empty())
                    break;

                uint8_t primitive = object.primitive;
                uint16_t sz = object.vertices.size();
                size_t copy_len = sz * sizeof(T);

                std::memcpy(to, &primitive, 1);
                std::memcpy(to + 1, &sz, 2);

                std::memcpy(to + 3, &object.vertices[0], copy_len);
                to += 3 + copy_len;
            }

            return new_buffer;
        }

        virtual void execute()
        {
            for (const DisplayListObject<T> &object : objects)
            {
                if (object.vertices.empty())
                    break;
                uint8_t primitive = object.primitive;
                uint16_t sz = object.vertices.size();
                size_t copy_len = sz * sizeof(T);

                GX_Begin(primitive, 0, sz);

                const uint8_t *from = reinterpret_cast<const uint8_t *>(&object.vertices[0]);
                for (size_t i = 0; i < copy_len; i++)
                {
                    wgPipe->U8 = *(from++);
                }
            }
        }

        virtual ~DisplayList() = default;
    };
} // namespace gertex

#endif