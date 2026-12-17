// ===========================================================================
// Ranges_07_CustomViewImplementation.cpp
// ===========================================================================

#include <algorithm>
#include <iostream>
#include <print>
#include <ranges>
#include <vector>

namespace my {

    // A view that yields every element of the underlying range twice:
    // 1 2 3  ->  1 1 2 2 3 3

    template <std::ranges::view TView>
        requires std::ranges::forward_range<TView>
    class twice_view : public std::ranges::view_interface<twice_view<TView>>
    {
    private:
        TView m_base{};

        class iterator
        {
        private:
            std::ranges::iterator_t<TView> m_current{};
            bool m_second{ false };   // are we at the second copy?

        public:
            using iterator_concept = std::forward_iterator_tag;
            using value_type = std::ranges::range_value_t<TView>;
            using difference_type = std::ranges::range_difference_t<TView>;

            iterator() = default;

            constexpr explicit iterator(std::ranges::iterator_t<TView> current)
                : m_current{ std::move(current) }
            {}

            constexpr const std::ranges::iterator_t<TView>& base() const { return m_current; }

            constexpr decltype(auto) operator*() const { return *m_current; }

            constexpr iterator& operator++()
            {
                if (m_second) {
                    ++m_current;
                }
                m_second = !m_second;
                return *this;
            }

            constexpr iterator operator++(int)
            {
                iterator old{ *this };
                ++*this;
                return old;
            }

            constexpr bool operator==(const iterator&) const = default;
        };

        // needed if begin and end of the underlying range have different types
        class sentinel
        {
        private:
            std::ranges::sentinel_t<TView> m_end{};

        public:
            sentinel() = default;
            constexpr explicit sentinel(std::ranges::sentinel_t<TView> end)
                : m_end{ std::move(end) } {}

            friend constexpr bool operator==(const iterator& it, const sentinel& s)
            {
                return it.base() == s.m_end;
            }
        };

    public:
        twice_view() requires std::default_initializable<TView> = default;

        constexpr explicit twice_view(TView base) : m_base{ std::move(base) } {}

        constexpr iterator begin() { return iterator{ std::ranges::begin(m_base) }; }

        constexpr auto end()
        {
            if constexpr (std::ranges::common_range<TView>) {
                return iterator{ std::ranges::end(m_base) };
            }
            else {
                return sentinel{ std::ranges::end(m_base) };
            }
        }

        constexpr auto size() requires std::ranges::sized_range<TView>
        {
            return 2 * std::ranges::size(m_base);
        }
    };

    // deduction guide: containers get wrapped in a view (ref_view or owning_view)
    template <typename R>
    twice_view(R&&) -> twice_view<std::views::all_t<R>>;

    // range adaptor object: enables  range | my::twice  (C++23)
    struct twice_adaptor : std::ranges::range_adaptor_closure<twice_adaptor>
    {
        template <std::ranges::viewable_range R>
            requires std::ranges::forward_range<R>
        constexpr auto operator()(R&& range) const
        {
            // explicit template argument: otherwise applying 'twice' to a twice_view
            // would just copy it instead of nesting it
            return twice_view<std::views::all_t<R>>{ std::views::all(std::forward<R>(range)) };
        }
    };

    inline constexpr twice_adaptor twice{};

} // namespace my

// compile time test
static_assert(std::ranges::equal(
    std::views::iota(1, 4) | my::twice,
    std::array{ 1, 1, 2, 2, 3, 3 }));

void ranges_07_custom_view_implementation_01()
{
    std::vector<int> numbers{ 1, 2, 3, 4, 5 };

    // 1) simple usage
    for (int n : numbers | my::twice) {
        std::print("{} ", n);
    }
    std::println("");

    // 2) combined with standard views
    auto pipeline = numbers
        | std::views::filter([](int n) { return n % 2 != 0; })
        | my::twice
        | std::views::transform([](int n) { return n * 10; });

    for (int n : pipeline) {
        std::print("{} ", n);
    }
    std::println("");

    // 3) infinite range: begin and end have different types
    for (int n : std::views::iota(1) | my::twice | std::views::take(7)) {
        std::print("{} ", n);
    }
    std::println("");

    // 4) size() and the members inherited from view_interface
    auto view = numbers | my::twice;
    std::println("size: {}, front: {}, empty: {}", view.size(), view.front(), view.empty());

    // 5) nesting
    for (int n : std::views::iota(1, 3) | my::twice | my::twice) {
        std::print("{} ", n);
    }
    std::println("");

    static_assert(std::ranges::forward_range<decltype(view)>);
    static_assert(std::ranges::view<decltype(view)>);
}

void ranges_07_custom_view_implementation_02()
{
    std::vector<int> numbers{ 1, 2, 3, 4, 5 };

    auto view = numbers 
        | std::views::transform([](int n) { return std::views::repeat(n, 2); })
        | std::views::join;

    for (int n : view) {
        std::print("{} ", n);
    }
    std::println("");
}

void ranges_07_custom_view_implementation()
{
    ranges_07_custom_view_implementation_01();
    ranges_07_custom_view_implementation_02();
}

// ===========================================================================
// End-of-File
// ===========================================================================
