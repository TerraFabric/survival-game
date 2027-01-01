#pragma once

#include "vox/network/Connection.h"

#include <bit>
#include <cmath>
#include <concepts>
#include <entt/core/hashed_string.hpp>
#include <functional>
#include <glm/glm.hpp>
#include <map>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <optional>

namespace vox
{
    // A message is a struct with a name and a list of what travels:
    //
    //     struct ChopTree
    //     {
    //         static constexpr const char *name = "ChopTree";
    //         int tree = 0;
    //         float strength = 1;
    //         void Fields(auto &fields) { fields(tree, strength); }
    //     };
    //
    // A field can be a number, bool, enum, string, glm vector, a std::vector or std::optional of those,
    // or a struct that has Fields itself.
    template <typename T>
    concept Message = requires { { T::name } -> std::convertible_to<const char *>; };

    // The number of a message on the way. Made from its name, so it is the same for every compiler.
    template <Message T>
    constexpr std::uint32_t messageNumber = entt::hashed_string::value(T::name);

    // Turns values into bytes.
    class Writer
    {
    public:
        template <typename... T>
        void operator()(const T&... values)
        {
            (Write(values), ...);
        }

        Bytes bytes;

    private:
        template <typename T>
        void Write(const T& value)
        {
            if constexpr (std::is_enum_v<T>)
                Write(static_cast<std::underlying_type_t<T>>(value));
            else if constexpr (std::is_same_v<T, bool>)
                Write(static_cast<std::uint8_t>(value));
            else if constexpr (std::is_same_v<T, float>)
                Write(std::bit_cast<std::uint32_t>(value));
            else if constexpr (std::is_same_v<T, double>)
                Write(std::bit_cast<std::uint64_t>(value));
            else if constexpr (std::is_integral_v<T>)
            {
                static_assert(!std::is_same_v<T, long> || sizeof(long) == 8, "Use int or std::int64_t, a long has another size on Linux.");
                const auto bits = static_cast<std::make_unsigned_t<T>>(value);
                for (std::size_t i = 0; i < sizeof(T); ++i) // the smallest part first, on every computer
                    bytes.push_back(static_cast<std::byte>(bits >> (8 * i) & 0xFF));
            }
            else
            {
                T copy = value; // Fields can't be const, because it is also used to read
                copy.Fields(*this);
            }
        }

        void Write(const std::string& value)
        {
            Write(static_cast<std::uint32_t>(value.size()));
            for (char letter : value) Write(letter);
        }

        template <typename T>
        void Write(const std::vector<T>& values)
        {
            Write(static_cast<std::uint32_t>(values.size()));
            for (const T& value : values) Write(value);
        }

        template <typename T>
        void Write(const std::optional<T>& value)
        {
            Write(value.has_value());
            if (value) Write(*value);
        }

        template <int size, typename T>
        void Write(const glm::vec<size, T>& value)
        {
            for (int i = 0; i < size; ++i) Write(value[i]);
        }
    };

    // The way back. It never trusts the bytes, because anyone can send us anything.
    class Reader
    {
    public:
        explicit Reader(const Bytes& bytes) : m_Bytes(bytes) {}

        template <typename... T>
        void operator()(T&... values)
        {
            (Read(values), ...);
        }

        // Was everything there, and nothing more?
        bool IsValid() const { return !m_Failed && m_Place == m_Bytes.size(); }

    private:
        std::size_t GetLeft() const { return m_Bytes.size() - m_Place; }

        template <typename T>
        void Read(T& value)
        {
            if constexpr (std::is_enum_v<T>) // can be a number that is not in the enum
                value = static_cast<T>(ReadAs<std::underlying_type_t<T>>());
            else if constexpr (std::is_same_v<T, bool>)
                value = ReadAs<std::uint8_t>() != 0;
            else if constexpr (std::is_floating_point_v<T>)
            {
                static_assert(sizeof(T) == 4 || sizeof(T) == 8);
                value = std::bit_cast<T>(ReadAs<std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>>());
                if (!std::isfinite(value)) // infinite or not a number: it would spread to everything we calculate with it
                {
                    m_Failed = true;
                    value = 0;
                }
            }
            else if constexpr (std::is_integral_v<T>)
            {
                std::make_unsigned_t<T> bits = 0;
                if (GetLeft() < sizeof(T))
                    m_Failed = true;
                else
                    for (std::size_t i = 0; i < sizeof(T); ++i)
                        bits |= static_cast<std::make_unsigned_t<T>>(static_cast<std::make_unsigned_t<T>>(m_Bytes[m_Place++]) << (8 * i));
                value = static_cast<T>(bits);
            }
            else
                value.Fields(*this);
        }

        template <typename T>
        T ReadAs()
        {
            T value{};
            Read(value);
            return value;
        }

        // How many are in a list. Each takes at least a byte, so there can't be more than bytes.
        std::uint32_t ReadCount()
        {
            const auto count = ReadAs<std::uint32_t>();
            if (count <= GetLeft()) return count;
            m_Failed = true;
            return 0;
        }

        void Read(std::string& value)
        {
            value.resize(ReadCount());
            for (char& letter : value) Read(letter);
        }

        template <typename T>
        void Read(std::vector<T>& values)
        {
            const std::uint32_t count = ReadCount();
            values.clear();
            for (std::uint32_t i = 0; i < count && !m_Failed; ++i)
                values.push_back(ReadAs<T>());
        }

        template <typename T>
        void Read(std::optional<T>& value)
        {
            value.reset();
            if (ReadAs<bool>()) value = ReadAs<T>();
        }

        template <int size, typename T>
        void Read(glm::vec<size, T>& value)
        {
            for (int i = 0; i < size; ++i) Read(value[i]);
        }

        const Bytes& m_Bytes;
        std::size_t m_Place = 0;
        bool m_Failed = false;
    };

    template <Message T>
    Bytes ToBytes(const T& message)
    {
        Writer writer;
        writer(messageNumber<T>, message);
        if (writer.bytes.size() > Connection::largestMessage)
            throw std::length_error(std::string("The message is too large: ") + T::name);
        return std::move(writer.bytes);
    }

    // Which function gets which message. From: what the function gets before the message.
    template <typename... From>
    class MessageHandlers
    {
    public:
        template <Message T>
        void Add(std::function<void(From..., const T&)> handler)
        {
            const bool added = m_Handlers.emplace(messageNumber<T>, [handler = std::move(handler)](From... from, Reader& reader) {
                                             T message;
                                             reader(message);
                                             if (reader.IsValid()) handler(from..., message);
                                             return reader.IsValid();
                                         })
                                   .second;
            if (!added) throw std::logic_error(std::string("There are two functions for the message ") + T::name + ", or two messages with this name");
        }

        // False if the bytes are not a message that we know.
        bool Handle(const Bytes& bytes, From... from) const
        {
            Reader reader(bytes);
            std::uint32_t number = 0;
            reader(number);
            const auto found = m_Handlers.find(number);
            return found != m_Handlers.end() && found->second(from..., reader);
        }

    private:
        std::map<std::uint32_t, std::function<bool(From..., Reader&)>> m_Handlers;
    };
}
