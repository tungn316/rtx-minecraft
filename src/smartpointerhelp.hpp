#ifndef RTXMC_SMARTPOINTERHELP_HPP
#define RTXMC_SMARTPOINTERHELP_HPP

#include <memory>
#include <utility>

// Shorthands for smart pointers, kept from the template:
//
//   uPtr<Chunk> c = MkU<Chunk>(x, z);
//   is the same as
//   std::unique_ptr<Chunk> c = std::make_unique<Chunk>(x, z);
//
// The template used #define macros for these; these are a type alias and a
// function instead, so they behave like normal C++ (namespaces, error messages).

template <typename T>
using uPtr = std::unique_ptr<T>;

template <typename T>
using sPtr = std::shared_ptr<T>;

template <typename T, typename... ARGS>
uPtr<T> MkU(ARGS&&... args)
{
    return std::make_unique<T>(std::forward<ARGS>(args)...);
}

template <typename T, typename... ARGS>
sPtr<T> MkS(ARGS&&... args)
{
    return std::make_shared<T>(std::forward<ARGS>(args)...);
}

#endif // RTXMC_SMARTPOINTERHELP_HPP
