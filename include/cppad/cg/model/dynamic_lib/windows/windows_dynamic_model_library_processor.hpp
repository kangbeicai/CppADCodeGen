#ifndef CPPAD_CG_WINDOWS_C_LANG_COMPILE_DYNAMIC_HELPER_INCLUDED
#define CPPAD_CG_WINDOWS_C_LANG_COMPILE_DYNAMIC_HELPER_INCLUDED
/* --------------------------------------------------------------------------
 *  CppADCodeGen: C++ Algorithmic Differentiation with Source Code Generation
 *
 *  CppADCodeGen is distributed under multiple licenses:
 *
 *   - Eclipse Public License Version 1.0 (EPL1), and
 *   - GNU General Public License Version 3 (GPL3).
 * ----------------------------------------------------------------------------
 */

#if CPPAD_CG_SYSTEM_WIN

namespace CppAD {
namespace cg {

template<class Base>
std::unique_ptr<DynamicLib<Base>> DynamicModelLibraryProcessor<Base>::loadDynamicLibrary() {
    std::unique_ptr<DynamicLib<Base>> lib;
    lib.reset(new WindowsDynamicLib<Base>(_libraryName + system::SystemInfo<>::DYNAMIC_LIB_EXTENSION));
    return lib;
}

} // END cg namespace
} // END CppAD namespace

#endif
#endif
