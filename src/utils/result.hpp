#ifndef SRC_UTILS_RESULT_HPP_
#define SRC_UTILS_RESULT_HPP_

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <utility>

#include "exit_codes.hpp"

namespace utils {
struct None{};

template<class T> struct Ok {
    T value;

    Ok() {}
    Ok(T val) : value(std::move(val)) {}
};
template<class E> struct Err {
    E error;

    Err() {}
    Err(E err) : error(std::move(err)) {}
};

template<class T, class E = ExitCode>
class Result {
 public:
    using value_type = T;
    using error_type = E;

    explicit
    Result(T& t)  : is_ok_(true)  { data_.t = T(t); }

    explicit
    Result(T&& t) : is_ok_(true)  { data_.t = T(std::move(t)); }

    explicit
    Result(E&  e) : is_ok_(false) { data_.e = E(e); }

    explicit
    Result(E&& e) : is_ok_(false) { data_.e = E(std::move(e)); }

    Result(const Ok<T>&   t) : is_ok_(true)  { data_.t = T(t.value); }
    Result(const Err<E>&  e) : is_ok_(false) { data_.e = E(e.error); }
    Result(Ok<T>&&  t) : is_ok_(true)  { ::new (&data_) T(std::move(t.value)); }
    Result(Err<E>&& e) : is_ok_(false) { ::new (&data_) E(std::move(e.error)); }

    ~Result() noexcept {}

    /**
     * @brief Returns the contained success value.
     * 
     * @return value_type& 
     */
    [[nodiscard]]
    T
    unwrap() noexcept {
        if (is_ok_) return data_.t;
        std::exit(static_cast<int>(ExitCode::ErrorBadUnwrap));
    }

    /**
     * @brief Returns the success value or the provided alternative.
     * 
     * @param alt 
     * @return value_type& 
     */
    [[nodiscard]]
    T
    unwrap_or(T alt) noexcept { return is_ok_ ? data_.t : alt; }

    /**
     * @brief Returns the contained success value.
     *
     * Terminates if the result is an error, printing the provided message.
     * 
     * @param msg: the message to print on failure.
     * @return value_type& 
     */
    T
    expect(const char* msg) && noexcept {
        if (is_ok_) return std::move(data_.t);

        printf("%s\n", msg);
        exit(-1);
    }

    const T& expect(const char* msg) const & noexcept {
        if(is_ok_) return data_.t;

        printf("%s\n", msg);
        exit(-1);
    }

    bool
    is_ok() const noexcept { return is_ok_; }

    bool
    is_err() const noexcept { return !is_ok_; }

    Result<T, None>
    ok() noexcept { return is_ok_ ? Ok(data_.t) : Err<None>{}; }

 private:
    union Data {T t; E e; Data() {} ~Data() {}} data_;
    bool is_ok_ = false;
};
}  // namespace utils
#endif  // SRC_UTILS_RESULT_HPP_
