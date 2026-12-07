#ifndef RTXMC_GLM_INCLUDES_HPP
#define RTXMC_GLM_INCLUDES_HPP

// Include this header anywhere you want to use GLM, instead of several GLM
// headers one by one.
//
// GLM_FORCE_CTOR_INIT and GLM_ENABLE_EXPERIMENTAL are defined for the whole
// project in CMakeLists.txt: they must be the same in every .cpp file, so they
// can't be #defined here. (The template's GLM_FORCE_RADIANS is gone too: modern
// GLM always works in radians.)

#include <glm/glm.hpp>                  // vec2/3/4, ivec*, mat3/4, dot, cross, normalize, ...
#include <glm/gtc/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale, glm::perspective, glm::lookAt
#include <glm/gtc/type_ptr.hpp>         // glm::value_ptr
#include <glm/gtx/string_cast.hpp>      // glm::to_string (handy for printing vectors)

#endif // RTXMC_GLM_INCLUDES_HPP
