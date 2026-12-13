#pragma once
#include "Engine/Math/Point3.hpp"
#include "Engine/Math/GeometryMath.hpp"

namespace CLX
{
    
    template<typename T>
    class Arrow3 final
    {

        constexpr Arrow3(const Point3<T>& start, const Point3<T>& end, const Radius<T>& thickness)
            : mStart(start), mEnd(end), mThickness(thickness)
        {
        }
    public:

        constexpr Arrow3() = default;

        [[nodiscard]] static constexpr Arrow3 FromStartAndEndAndThickness(const Point3<T>& start, const Point3<T>& end, const Radius<T>& thickness) noexcept
        {
            return Arrow3(start, end, thickness);
        }

        [[nodiscard]] static constexpr Arrow3 FromStartAndEnd(const Point3<T>& start, const Point3<T>& end) noexcept
        {
            return Arrow3(start, end, Radius<T>(1));
        }

        [[nodiscard]] constexpr Point3<T>& Start() noexcept
        {
            return mStart;
        }

        [[nodiscard]] constexpr const Point3<T>& Start() const noexcept
        {
            return mStart;
        }

        [[nodiscard]] constexpr Point3<T>& End() noexcept
        {
            return mEnd;
        }

        [[nodiscard]] constexpr const Point3<T>& End() const noexcept
        {
            return mEnd;
        }

        [[nodiscard]] constexpr Radius<T>& Thickness() noexcept
        {
            return mThickness;
        }

        [[nodiscard]] constexpr const Radius<T>& Thickness() const noexcept
        {
            return mThickness;
        }

    private:

        Point3<T> mStart = Point3<T>::Zero();
        Point3<T> mEnd = Point3<T>(0, 0, 1);
        Radius<T> mThickness = Radius<T>(1);
    };

    using Arrow3f = Arrow3<float>;
    using Arrow3d = Arrow3<double>;
}