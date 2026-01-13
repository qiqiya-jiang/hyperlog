#pragma once

#include <ratio>

namespace logger {
    template <class _Rep, class _Capacity = std::ratio<1>>
    class space;

    template <typename _ToSpace, typename _Rep, typename _Capacity>
    constexpr _ToSpace space_cast(const space<_Rep, _Capacity>& __d) {
        auto __r = __d.count() * std::ratio_divide<_Capacity, typename _ToSpace::period>::num /
                   std::ratio_divide<_Capacity, typename _ToSpace::period>::den;
        return _ToSpace(__r);
    }
}