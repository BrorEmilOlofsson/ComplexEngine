#pragma once
#include <concepts>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <optional>

namespace clxstd
{

    class control_block final
    {
        template<typename T>
        friend class value_observer;

        template<typename T>
        friend class tracked_value;
    public:

        control_block() = default;

        [[nodiscard]] uint32_t total_count() const noexcept
        {
            return (uint32_t)m_has_strong_ref + m_weak_count;
        }

        [[nodiscard]] uint32_t weak_count() const noexcept
        {
            return m_weak_count;
        }

        [[nodiscard]] constexpr bool has_strong_ref() const noexcept
        {
            return m_has_strong_ref;
        }

        void decrement_weak_count() noexcept
        {
            --m_weak_count;
        }

        void increment_weak_count() noexcept
        {
            ++m_weak_count;
        }

        void deactivate_strong_ref() noexcept
        {
            m_has_strong_ref = false;
        }

    private:

        uint32_t m_weak_count = 0;
        bool m_has_strong_ref = true;

    };

    template<typename T>
    class tracked_value final
    {
    public:

        using value_type = T;
        using pointer = T*;
        using const_pointer = const T*;

    private:

        template<typename U>
        friend class value_observer;

        constexpr tracked_value(T* object, control_block* control_block)
            : m_object(object)
            , m_control_block(control_block)
        {}

    public:

        constexpr tracked_value()
            : m_object(new T())
            , m_control_block(new control_block())
        {}

        constexpr ~tracked_value()
        {
            release();
        }

        constexpr tracked_value(const tracked_value& other)
            : m_object(other.m_object != nullptr ? new T(*other.m_object) : nullptr)
            , m_control_block(other.m_object != nullptr ? new control_block() : nullptr)
        {}

        constexpr tracked_value(tracked_value&& other) noexcept
            : m_object(std::exchange(other.m_object, nullptr))
            , m_control_block(std::exchange(other.m_control_block, nullptr))
        {}

        constexpr tracked_value& operator=(const tracked_value& other)
        {
            if (this != &other)
            {
                release();
                m_object = new T(*other.m_object);
                m_control_block = new control_block();
            }
            return *this;
        }

        constexpr tracked_value& operator=(tracked_value&& other) noexcept
        {
            if (this != &other)
            {
                release();
                m_object = std::exchange(other.m_object, nullptr);
                m_control_block = std::exchange(other.m_control_block, nullptr);
            }
            return *this;
        }

        constexpr tracked_value(T&& other)
            : m_object(new T(std::move(other)))
            , m_control_block(new control_block())
        {}

        template<typename... Args> requires std::constructible_from<T, Args...>
        [[nodiscard]] static constexpr tracked_value<T> make(Args&&... args)
        {
            T* object = new T(std::forward<Args>(args)...);
            return tracked_value<T>(object, new control_block());
        }

        [[nodiscard]] constexpr bool valueless_after_move() const
        {
            return m_object == nullptr;
        }

        [[nodiscard]] constexpr T& operator*()
        {
            return *m_object;
        }

        [[nodiscard]] constexpr const T& operator*() const
        {
            return *m_object;
        }

        [[nodiscard]] constexpr T* operator->()
        {
            return m_object;
        }

        [[nodiscard]] constexpr const T* operator->() const
        {
            return m_object;
        }

        void swap(tracked_value& other) noexcept
        {
            std::swap(m_object, other.m_object);
            std::swap(m_control_block, other.m_control_block);
        }

    private:

        constexpr void release()
        {
            auto* block = std::exchange(m_control_block, nullptr);
            if (!block)
            {
                return;
            }

            block->deactivate_strong_ref();

            if (block->weak_count() == 0)
            {
                delete block;
            }

            T* object = std::exchange(m_object, nullptr);
            delete object;
        }

    private:

        T* m_object = nullptr;
        control_block* m_control_block = nullptr;

    };

    template<typename T>
    class value_observer final
    {
    public:

        constexpr value_observer() = default;

        constexpr value_observer(const tracked_value<T>& other)
            : m_object(other.m_object)
            , m_control_block(other.m_control_block)
        {
            if (m_control_block)
            {
                m_control_block->increment_weak_count();
            }
        }

        constexpr ~value_observer()
        {
            if (m_control_block)
            {
                m_control_block->decrement_weak_count();
                if (m_control_block->total_count() == 0)
                {
                    delete m_control_block;
                }
            }
        }

        constexpr value_observer(const value_observer& other)
            : m_object(other.m_object)
            , m_control_block(other.m_control_block)
        {
            if (m_control_block)
            {
                m_control_block->increment_weak_count();
            }
        }

        constexpr value_observer(value_observer&& other) noexcept
            : m_object(std::exchange(other.m_object, nullptr))
            , m_control_block(std::exchange(other.m_control_block, nullptr))
        {}

        constexpr value_observer& operator=(const value_observer& other)
        {
            auto copy = other;
            swap(copy);
            return *this;
        }

        constexpr value_observer& operator=(value_observer&& other) noexcept
        {
            if (this != &other)
            {
                swap(other);
            }
            return *this;
        }

        [[nodiscard]] constexpr T* try_get() noexcept
        {
            if (expired())
            {
                return nullptr;
            }
            return m_object;
        }

        [[nodiscard]] constexpr const T* try_get() const noexcept
        {
            if (expired())
            {
                return nullptr;
            }
            return m_object;
        }

        [[nodiscard]] constexpr bool expired() const noexcept
        {
            return m_control_block == nullptr || !m_control_block->has_strong_ref();
        }

        [[nodiscard]] constexpr bool operator==(std::nullptr_t) const
        {
            return expired();
        }

        void swap(value_observer& other) noexcept
        {
            std::swap(m_object, other.m_object);
            std::swap(m_control_block, other.m_control_block);
        }

    private:

        T* m_object = nullptr;
        control_block* m_control_block = nullptr;
    };
}
